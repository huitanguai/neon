// Copyright 2021-2022 yeqing. All Rights Reserved.


#include "RootMotion/VMM_AnimInstance.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "AnimNotifyState_RootMotion.h"
#include "RootMotion/VMM_MontageLibrary.h"
#include "RootMotion/VMM_Character.h"
#include "RootMotion/VMM_LocomotionData.h"
#include "DataRegistrySubsystem.h"
#include "DrawDebugHelpers.h"
#include "LyraLogChannels.h"
#include "Components/SkeletalMeshComponent.h"
#include "Base/Components/NeonCharacterMovementComponentBase.h"
#include "RootMotionModifier.h"
#include "MotionWarpingComponent.h"
#include "VMM_CurveLibrary.h"
#include "VMM_GameplayAbility_Locomotion.h"
#include "Camera/CameraManager/NeonPlayerCameraManager.h"
#include "Character/LyraCharacter.h"
#include "Base/Character/NeonCharacterBase.h"
#include "Components/CapsuleComponent.h"
#include "Kismet/KismetMathLibrary.h"
#include "Tools/NeonBlueprintFunctionLibrary.h"
#include "Tools/NeonGameplayGlobalGameSetting.h"
#include "Weapons/NeonShootWeaponDataAsset.h"
#include "Weapons/NeonWeaponStateComponent.h"
#include "Weapons/NeonProjectileWeaponInstance.h"
#include "Kismet/KismetMathLibrary.h"
#include "VMM_Library.h"
#include "Animation/AnimSequence.h"
#include "Animation/BlendSpace.h"
#include "Animation/AnimNotifies/AnimNotifyState.h"
#include "Character/CharacterComponent/NeonHeroHitComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Kismet/KismetStringLibrary.h"
#include "Tools/MontageInterruptTool/MontageSlotInterruptDataAsset.h"
#include "VisualLogger/VisualLogger.h"
#include "Weapons/NeonGlobalWeaponSubsystem.h"
#include "Tools/NeonLogSetting.h"


UVMM_AnimInstance::UVMM_AnimInstance(const FObjectInitializer& ObjectInitializer)
 	: Super(ObjectInitializer)
	, bIsPreviousLayer(false)

	, bEnableAimOffset(true)
	, AimOffsetWeight(1.f)
	, DesiredAimOffsetWeight(1.f)
	, NormalizedOffsetBlendInput(FVector2D(0.5f, 0.f))
	, AimOffsetBlendInput(FVector2D(0.5f, 0.f))
	, AimOffsetInterpSpeed(20.f)
	, AimOffsetWeightInterpSpeed(5.f)

	, RotationYawOffsetRange(FVector2D(-45.f, 45.f))
	, RotationOffset(ForceInitToZero)
	, RotationOffsetAlpha(0.f)

	, StrideScale(1.f)
	//Stride Warpping 的向量的默认值是(0,1,0)
	, StrideDirection(FVector::RightVector)
	, MovingAccumulateTime(0.f)
	, bAllowCaculateMovingTime(false)
	, CacheMovementGaitMode(FGameplayTag::EmptyTag)

	, StrideWarpingAlpha(1.f)
	, FootIKAlpha(1.f)
	, SlopeOffsetAlpha(1.f)
{
	bNormalizedAimOffset = true;
	NormalizedOffsetMapping.bMapRange = true;
	NormalizedOffsetMapping.InRange = FInputRange(-180.f, 180.f);
	NormalizedOffsetMapping.OutRange = FInputRange(0.f, 1.f);

	SlopeClamp.bInterpResult = true;
	SlopeClamp.InterpSpeedIncreasing = 5.f;
	SlopeClamp.InterpSpeedDecreasing = 10.f;
	SlopeClamp.bMapRange = true;
	SlopeClamp.InRange = FInputRange(-30.f, 30.f);
	SlopeClamp.OutRange = FInputRange(-1.f, 1.f);

	LocomotionPose.SnapshotName = "LocomotionPose";
	
	if (FRichCurve* CurvePtr = SlopeRatioCurve.GetRichCurve())
	{
		CurvePtr->UpdateOrAddKey(0.f, 0.f);
		CurvePtr->UpdateOrAddKey(120.f, 1.f);
	}
}

#pragma region Owner
void UVMM_AnimInstance::NativeInitializeAnimation()
{
	Super::NativeInitializeAnimation();
	OnMontageStarted.AddUniqueDynamic(this, &UVMM_AnimInstance::OnMontageStartedCallback);
	OnMontageBlendingOut.AddUniqueDynamic(this, &UVMM_AnimInstance::OnMontageBlendingOutStarted);

	// Cache the character reference
	// ALyraCharacter -> ANeonCharacterBase 

	ANeonCharacterBase* theCharacterOwner = Cast<ANeonCharacterBase>(GetOwningActor());
	if (theCharacterOwner)
	{
		CharacterOwner = theCharacterOwner;
		CharacterMovementComp = Cast<UNeonCharacterMovementComponentBase>(theCharacterOwner->GetCharacterMovement());
		theCharacterOwner->CharacterStanceDelegate.AddUniqueDynamic(this, &ThisClass::OnStanceChanged);
		WarpingComponent = theCharacterOwner->MotionWarpingComponent;
		theCharacterOwner->MovementModeChangedDelegate.AddDynamic(this, &UVMM_AnimInstance::OnMovementModeChange);

		if (auto* LyraCharacter = Cast<ALyraCharacter>(theCharacterOwner))
		{
			LyraCharacter->OnWeaponStateComponentBeginPlay.AddUniqueDynamic(this, &UVMM_AnimInstance::OnWeaponComponentLoaded);
			LyraCharacter->GetNeonCharacterState().NeonCharacterStateChange.AddDynamic(this, &ThisClass::OnCharacterStateChangeEvent);
		}

		if (UAbilitySystemComponent* AbilityComponent = theCharacterOwner->GetAbilitySystemComponent())
		{
			RegisterStanceChangedEvent(AbilityComponent,theCharacterOwner);
			RegisterRotationModeChangedEvent(AbilityComponent, theCharacterOwner);
			RegisterMonitoredTags(AbilityComponent);
		}
	}

	if (CharacterMovementComp)
	{
		CharacterMovementComp->bUseVirtualRootMotion = true;
		CharacterMovementComp->bEnableTickCharacterPose = false;
	}

	if (UNeonGlobalWeaponSubsystem* WeaponSubsystem = UNeonGlobalWeaponSubsystem::Get(GetWorld()))
	{
		if (!WeaponSubsystem->OnAnyOneChangeMainHandEquipmentInstance.IsAlreadyBound(this, &UVMM_AnimInstance::UVMM_AnimInstance::OnEquipmengInstanceChanged))
		{
			WeaponSubsystem->OnAnyOneChangeMainHandEquipmentInstance.AddDynamic(this, &UVMM_AnimInstance::UVMM_AnimInstance::OnEquipmengInstanceChanged);
		}
	}

	// 初始化 MontageInterruptDataAsset（从继承链查找）
	InitializeMontageInterruptDataAsset();

#if 1 // In GAS_Locomotion
	if (theCharacterOwner && theCharacterOwner->GetLocalRole() != ROLE_SimulatedProxy)
	{
		if (theCharacterOwner->GetController())
		{
			return;
		}
	}

	// Initialize animation dataset
	SetAnimRegistryId(InitAnimRegistryId);

	// ===== 添加AnimLayerWeight调用栈跟踪日志 =====
	NEON_UE_LOG(CharacterOwner, LogNeonHeroVmmAnimLayer, Verbose, TEXT("初始化动画实例, 准备调用LerpAnimLayerWeight(1.f)"));
	// ===== 添加AnimLayerWeight调用栈跟踪日志结束 =====
	
	LerpAnimLayerWeight(1.f);
#endif 
}

void UVMM_AnimInstance::NativeUninitializeAnimation()
{
	Super::NativeUninitializeAnimation();

	WarpingComponent = nullptr;
	WeaponStateComponent = nullptr;
	
	if (UWorld* MyWorld = GetWorld())
	{
		if (ToggleAnimLayerTimerHandle.IsValid())
		{
			MyWorld->GetTimerManager().ClearTimer(ToggleAnimLayerTimerHandle);
		}
	}

	ANeonCharacterBase* theCharacterOwner = Cast<ANeonCharacterBase>(GetOwningActor());
	if (theCharacterOwner)
	{
		theCharacterOwner->MovementModeChangedDelegate.RemoveAll(this);
		theCharacterOwner->CharacterStanceDelegate.RemoveDynamic(this, &ThisClass::OnStanceChanged);
		if (auto* LyraCharacter = Cast<ALyraCharacter>(theCharacterOwner))
		{
			LyraCharacter->OnWeaponStateComponentBeginPlay.RemoveDynamic(this, &UVMM_AnimInstance::OnWeaponComponentLoaded);
			LyraCharacter->GetNeonCharacterState().NeonCharacterStateChange.RemoveDynamic(this, &ThisClass::OnCharacterStateChangeEvent);

		}
		if (auto* WeaponComp = theCharacterOwner->GetComponentByClass<UNeonWeaponStateComponent>())
		{
			WeaponComp->OnWeaponChanged.RemoveDynamic(this, &UVMM_AnimInstance::OnWeaponChanged);
		}

		if (UAbilitySystemComponent* AbilityComponent = theCharacterOwner->GetAbilitySystemComponent())
		{
			UnRegisterStanceChangedEvent(AbilityComponent,theCharacterOwner);
			UnRegisterRotationModeChangedEvent(AbilityComponent, theCharacterOwner);
			UnregisterMonitoredTags(AbilityComponent);
		}
	}

	// Clear all delegates
	LocomotionDataDelegate.Clear();
}

void UVMM_AnimInstance::OnMontageStartedCallback(UAnimMontage* MontageToPlay)
{
	if (!MontageToPlay)
	{
		return;
	}
	
	UE_VLOG(CharacterOwner, LogNeonVMM, Verbose, TEXT("%llu, %hs(1), Role: %s, RemoteRole: %s, Owner: %s, Montage: %s")
		, GFrameCounter, __FUNCTION__
		, *UEnum::GetValueAsString(CharacterOwner ? CharacterOwner->GetLocalRole() : ROLE_None)
		, *UEnum::GetValueAsString(CharacterOwner ? CharacterOwner->GetRemoteRole() : ROLE_None)
		, *GetNameSafe(CharacterOwner)
		, *GetNameSafe(MontageToPlay));
	
	FAnimMontageInstance* NewInstance = ActiveMontagesMap.FindRef(MontageToPlay);
	if (!NewInstance)
	{
		return;
	}
	
	UE_VLOG(this, LogNeonVMM, Verbose, TEXT("%llu, %hs(2), Role: %s, RemoteRole: %s, Owner: %s, Montage: %s(%d)")
	, GFrameCounter, __FUNCTION__
	, *UEnum::GetValueAsString(CharacterOwner ? CharacterOwner->GetLocalRole() : ROLE_None)
	, *UEnum::GetValueAsString(CharacterOwner ? CharacterOwner->GetRemoteRole() : ROLE_None)
	, *GetNameSafe(CharacterOwner)
	, *GetNameSafe(MontageToPlay), NewInstance->GetInstanceID());
	
	// Add data to list
	MontagesRecord.Add(NewInstance->GetInstanceID(), GFrameCounter);

	// Get montage position
	const float MontageTime = NewInstance->GetPosition();

	// @yeqing.unreal 1081 BEGIN
	auto OnHandleInitialNotifies = [&](UAnimSequenceBase* InAnimAsset, const TArray<FAnimNotifyEvent>& InNotifies)
	{
		for (const FAnimNotifyEvent& NotifyEvent : InNotifies)
		{
			// 仅首帧范围区间才触发
			if (!FMath::IsWithinInclusive(MontageTime, NotifyEvent.GetTriggerTime() - UE_KINDA_SMALL_NUMBER, NotifyEvent.GetEndTriggerTime() + UE_KINDA_SMALL_NUMBER))
			{
				continue;	
			}
		
			// TODO: 现在没有需求，后续再看是否需要
			// if (UAnimNotify* Notify = NotifyEvent.Notify)
			// {
			// 	if (Notify->OnMontagePredict(GetOwningComponent(), InAnimAsset, FAnimNotifyEventReference(&NotifyEvent, this)))
			// 	{
			// 		MontagesPredictionNotifies.FindOrAdd(NewInstance->GetInstanceID()).Add(&NotifyEvent);
			// 	}
			// }
			
			if (auto* NotifyState = Cast<UAnimNotifyStatePredict>(NotifyEvent.NotifyStateClass))
			{
				if (NotifyState->OnMontagePredict(GetOwningComponent(), InAnimAsset, 0.f, FAnimNotifyEventReference(&NotifyEvent, this)))
				{
					AddMontagePredictionKey(InAnimAsset, &NotifyEvent);
					NEON_UE_LOG(CharacterOwner, LogNeonVMM, Verbose, TEXT("%llu, MontageStart::AddPredictNotify, Role: %s, RemoteRole: %s, Owner: %s, Montage: %s(%d), Notify: %s, MontageTime: %f, NotifyTime: %f, NotifyEndTime: %f")
					, GFrameCounter
					, *UEnum::GetValueAsString(CharacterOwner ? CharacterOwner->GetLocalRole() : ROLE_None)
					, *UEnum::GetValueAsString(CharacterOwner ? CharacterOwner->GetRemoteRole() : ROLE_None)
					, *GetNameSafe(CharacterOwner)
					, *GetNameSafe(MontageToPlay), NewInstance->GetInstanceID()
					, *GetNameSafe(NotifyEvent.Notify)
					, MontageTime
					, NotifyEvent.GetTriggerTime()
					, NotifyEvent.GetEndTriggerTime());
			}
		}
		}

		//xc 添加安全检查，防止编辑器工具下空指针访问
		#if ENABLE_VISUAL_LOG
		if (CharacterOwner && CharacterOwner->GetAbilitySystemComponent())
		{
			UAbilitySystemComponent* ASC = CharacterOwner->GetAbilitySystemComponent();
			if (ASC && MontageToPlay)
			{

				NEON_UE_LOG(CharacterOwner, LogNeonVMM, Verbose, TEXT("%hs, Montage: %s(%d), BlockInputCount: %d"),
				__FUNCTION__,
				*GetNameSafe(MontageToPlay), NewInstance->GetInstanceID(),
				ASC->GetTagCount(FGameplayTag::RequestGameplayTag((TEXT("AnimTag.Block.Input"))))
				);
			}
		}
		#endif
	};

	// Handle initial notifies
	OnHandleInitialNotifies(MontageToPlay, MontageToPlay->Notifies);

	// Handle slot anim tracks
	for (const FSlotAnimationTrack& SlotTrack : MontageToPlay->SlotAnimTracks)
	{
		if (const FAnimSegment* AnimSegment = SlotTrack.AnimTrack.GetSegmentAtTime(MontageTime))
		{
			if (UAnimSequenceBase* AnimAsset = AnimSegment->GetAnimReference())
			{
				OnHandleInitialNotifies(AnimAsset, AnimAsset->Notifies);
			}
		}
	}
	// @yeqing.unreal 1081 END
}

static TAutoConsoleVariable<bool> CVarVMM_VerifyMontageInstance(TEXT("a.AnimInstance.VerifyMontageInstance"), false, TEXT(""));

void UVMM_AnimInstance::OnMontageBlendingOutStarted(UAnimMontage* MontageToPlay, bool bInterrupted)
{
	UE_VLOG(this, LogNeonVMM, Verbose, TEXT("%llu, %hs(1), Role: %s, RemoteRole: %s, Owner: %s, Montage: %s")
		, GFrameCounter, __FUNCTION__
		, *UEnum::GetValueAsString(CharacterOwner ? CharacterOwner->GetLocalRole() : ROLE_None)
		, *UEnum::GetValueAsString(CharacterOwner ? CharacterOwner->GetRemoteRole() : ROLE_None)
		, *GetNameSafe(CharacterOwner)
		, *GetNameSafe(MontageToPlay));
	
	FAnimMontageInstance* MontageInstance = UVMM_MontageLibrary::GetMontageInstance(this, MontageToPlay);
	if (!MontageInstance)
	{
		return;
	}

	uint64 StartFrame = 0;
	if (!MontagesRecord.RemoveAndCopyValue(MontageInstance->GetInstanceID(), StartFrame))
	{
		StartFrame = GFrameCounter;
	}
	const uint64 PlayingFrame = GFrameCounter - StartFrame;

#if WITH_EDITOR
	if (PlayingFrame <= 1 && CVarVMM_VerifyMontageInstance.GetValueOnAnyThread())
	{
		check(0);
	}
#endif

	UE_VLOG(this, LogNeonVMM, Verbose, TEXT("%llu, %hs(2), Role: %s, RemoteRole: %s, Owner: %s, Montage: %s(%d), PlayingFrame: %llu")
		, GFrameCounter, __FUNCTION__
		, *UEnum::GetValueAsString(CharacterOwner ? CharacterOwner->GetLocalRole() : ROLE_None)
		, *UEnum::GetValueAsString(CharacterOwner ? CharacterOwner->GetRemoteRole() : ROLE_None)
		, *GetNameSafe(CharacterOwner)
		, *GetNameSafe(MontageToPlay), MontageInstance->GetInstanceID(), PlayingFrame);
	
	TArray<const FAnimNotifyEvent*> PredictionNotifies;
	MontagesPredictionNotifies.RemoveAndCopyValue(MontageInstance->GetInstanceID(), PredictionNotifies);
	if (PredictionNotifies.IsEmpty())
	{
		return;
	}
	
	for (const FAnimNotifyEvent* NotifyEvent : PredictionNotifies)
	{
		if (!NotifyEvent)
		{
			continue;
		}
		
		// TODO: 现在没有需求，后续再看是否需要
		// if (UAnimNotify* Notify = NotifyEvent->Notify)
		// {
		// 	Notify->OnMontagePredictFailed(GetOwningComponent(), MontageToPlay, FAnimNotifyEventReference(NotifyEvent, this));
		// }
		
		if (auto* NotifyState = Cast<UAnimNotifyStatePredict>(NotifyEvent->NotifyStateClass))
		{
			NotifyState->OnMontagePredictFailed(GetOwningComponent(), MontageToPlay, 0.f, FAnimNotifyEventReference(NotifyEvent, this));
			UE_VLOG(this, LogNeonVMM, Verbose, TEXT("%llu(Predict), %hs, Role: %s, RemoteRole: %s, Owner: %s, Montage: %s(%d), Notify: %s, MontageTime: %f, NotifyTime: %f, NotifyEndTime: %f")
								, GFrameCounter, __FUNCTION__
								, *UEnum::GetValueAsString(CharacterOwner ? CharacterOwner->GetLocalRole() : ROLE_None)
								, *UEnum::GetValueAsString(CharacterOwner ? CharacterOwner->GetRemoteRole() : ROLE_None)
								, *GetNameSafe(CharacterOwner)
								, *GetNameSafe(MontageToPlay), MontageInstance->GetInstanceID()
								, *GetNameSafe(NotifyEvent->Notify)
								, MontageInstance->GetPosition()
								, NotifyEvent->GetTriggerTime()
								, NotifyEvent->GetEndTriggerTime());
			
		}
	}

	//xc 添加安全检查，防止编辑器工具下空指针访问
	#if ENABLE_VISUAL_LOG
	if (CharacterOwner && CharacterOwner->GetAbilitySystemComponent())
	{
		UAbilitySystemComponent* ASC = CharacterOwner->GetAbilitySystemComponent();
		if (ASC && MontageToPlay)
		{
			UE_VLOG(this, LogNeonVMM, Verbose, TEXT("%hs, Montage: %s(%d), BlockInputCount: %d"),
				__FUNCTION__,
				*GetNameSafe(MontageToPlay), MontageInstance->GetInstanceID(),
				ASC->GetTagCount(FGameplayTag::RequestGameplayTag((TEXT("AnimTag.Block.Input"))))
				);
		}
	}
	#endif
}

void UVMM_AnimInstance::AddMontagePredictionKey(UAnimSequenceBase* InAnimAsset,
	const struct FAnimNotifyEvent* InNotifyEvent)
{
	if (!InAnimAsset || !InNotifyEvent)
	{
		return;
	}
	
	FAnimMontageInstance* MontageInstance;

	if (InAnimAsset->IsA(UAnimMontage::StaticClass()))
	{
		MontageInstance = UVMM_MontageLibrary::GetMontageInstance(this, Cast<UAnimMontage>(InAnimAsset));
	}
	else
	{
		MontageInstance = UVMM_MontageLibrary::GetMontageInstanceForFirstAsset(this, InAnimAsset);
	}

	if (!MontageInstance)
	{
		return;
	}
	
	const int32 MontageInstanceID = MontageInstance->GetInstanceID();
	TArray<const struct FAnimNotifyEvent*>& PredictionNotifies = MontagesPredictionNotifies.FindOrAdd(MontageInstanceID);

	// 确保NotifyEvent不会重复添加
	if (!PredictionNotifies.Contains(InNotifyEvent))
	{
		PredictionNotifies.Add(InNotifyEvent);
		UE_VLOG(this, LogNeonVMM, Verbose, TEXT("%llu, %hs(1), Role: %s, RemoteRole: %s, Owner: %s, Montage: %s(%d), MontageTime: %f")
							, GFrameCounter, __FUNCTION__
							, *UEnum::GetValueAsString(CharacterOwner ? CharacterOwner->GetLocalRole() : ROLE_None)
							, *UEnum::GetValueAsString(CharacterOwner ? CharacterOwner->GetRemoteRole() : ROLE_None)
							, *GetNameSafe(CharacterOwner)
							, *GetNameSafe(MontageInstance->Montage), MontageInstance->GetInstanceID()
							, MontageInstance->GetPosition());
	}
	UE_VLOG(this, LogNeonVMM, Verbose, TEXT("%llu, %hs(2), Role: %s, RemoteRole: %s, Owner: %s, Montage: %s(%d), MontageTime: %f")
							, GFrameCounter, __FUNCTION__
							, *UEnum::GetValueAsString(CharacterOwner ? CharacterOwner->GetLocalRole() : ROLE_None)
							, *UEnum::GetValueAsString(CharacterOwner ? CharacterOwner->GetRemoteRole() : ROLE_None)
							, *GetNameSafe(CharacterOwner)
							, *GetNameSafe(MontageInstance->Montage), MontageInstance->GetInstanceID()
							, MontageInstance->GetPosition());
}

bool UVMM_AnimInstance::RemoveMontagePredictionKey(UAnimSequenceBase* InAnimAsset, const FAnimNotifyEvent* InNotifyEvent)
{
	if (!InAnimAsset || !InNotifyEvent)
	{
		return false;
	}
	
	FAnimMontageInstance* MontageInstance;

	if (InAnimAsset->IsA(UAnimMontage::StaticClass()))
	{
		MontageInstance = UVMM_MontageLibrary::GetMontageInstance(this, Cast<UAnimMontage>(InAnimAsset));
	}
	else
	{
		MontageInstance = UVMM_MontageLibrary::GetMontageInstanceForFirstAsset(this, InAnimAsset);
	}

	if (!MontageInstance)
	{
		return false;
	}
	
	const int32 MontageInstanceID = MontageInstance->GetInstanceID();
	if (!MontagesPredictionNotifies.Contains(MontageInstanceID))
	{
		return false;	
	}
	
	TArray<const FAnimNotifyEvent*>& PredictionNotifies = MontagesPredictionNotifies.FindChecked(MontageInstance->GetInstanceID());
	if (PredictionNotifies.IsEmpty())
	{
		return false;
	}
	
	for (int i = PredictionNotifies.Num() - 1; i >= 0; --i)
	{
		if (PredictionNotifies[i] == InNotifyEvent)
		{
			PredictionNotifies.RemoveAt(i, EAllowShrinking::Yes);
			return true;
		}
	}
	
	return false;
}

static TAutoConsoleVariable<bool> CVarVMM_DebugMontageInstance(TEXT("a.AnimInstance.Debug.Montage"), false, TEXT(""));

void UVMM_AnimInstance::OnSkillAimOffsetTagChanged(const FGameplayTag InTag, int32 InTagCount)
{
	if (InTagCount > 0)
	{
		// 在映射表中查找对应的AO资源
		if (TObjectPtr<UBlendSpace>* FoundAO = SkillAimOffsetMap.Find(InTag))
		{
			CachedActiveSkillAimOffset = *FoundAO;
		}
	}
	else
	{
		CachedActiveSkillAimOffset = nullptr;
	}
}

void UVMM_AnimInstance::RegisterSkillAimOffset(FGameplayTag InTag, UBlendSpace* InAimOffset)
{
	if (!InTag.IsValid() || !InAimOffset)
	{
		return;
	}
	SkillAimOffsetMap.Add(InTag, InAimOffset);
	if (CharacterOwner)
	{
		if (UAbilitySystemComponent* ASC = CharacterOwner->GetAbilitySystemComponent())
		{
			ASC->RegisterGameplayTagEvent(InTag, EGameplayTagEventType::NewOrRemoved).AddUObject(this, &UVMM_AnimInstance::OnSkillAimOffsetTagChanged);
		}
	}
}

void UVMM_AnimInstance::UnregisterSkillAimOffset(FGameplayTag InTag)
{
	if (!InTag.IsValid())
	{
		return;
	}
	SkillAimOffsetMap.Remove(InTag);
	if (CharacterOwner)
	{
		if (UAbilitySystemComponent* ASC = CharacterOwner->GetAbilitySystemComponent())
		{
			ASC->RegisterGameplayTagEvent(InTag, EGameplayTagEventType::NewOrRemoved).RemoveAll(this);
		}
	}
}



void UVMM_AnimInstance::OnCharacterStateChangeEvent(ENeonCharacterState State, bool bValue)
{
	if (State == ENeonCharacterState::PreFire && bValue)
	{
		bAnimatedPreFire.Key = GFrameCounter;
		bAnimatedPreFire.Value = true;
	}
}

void UVMM_AnimInstance::NativeThreadSafeUpdateAnimation(float InDeltaSeconds)
{
	Super::NativeThreadSafeUpdateAnimation(InDeltaSeconds);
	//NEON_UE_LOG(CharacterOwner, LogNeonVMM, Warning, TEXT("%d, %hs"), GFrameCounter, __FUNCTION__);

	// Check the owner is valid
	if (!CharacterOwner || !CharacterMovementComp)
	{
		return;
	}
	//NEON_UE_LOG(CharacterOwner, LogNeonVMM, Warning, TEXT("%d, %hs, DeltaTime: %f"), GFrameCounter, __FUNCTION__, InDeltaSeconds);

	if (CVarVMM_DebugMontageInstance.GetValueOnAnyThread())
	{
		UVMM_MontageLibrary::DebugMontageInstances(this);
	}

#if WITH_EDITOR
	if (bEditOverlayOffset)
	{
		if (UNeonShootWeaponDataAsset* WeaponData = GetActiveWeaponData())
		{
			bEnableOverlayPose = WeaponData->bEnableOverlayPose;
			OverlayPoses = WeaponData->OverlayPoses;
		}
	}
#endif
	
	UpdateOverlayPose(InDeltaSeconds);
	
	// Calculate view rotation
	CalculateViewRotation(InDeltaSeconds);

	// Update thread safe data
	CalculateRotationOffset(InDeltaSeconds);

	// Update StrideScale and StrideDirection from movement component
	StrideScale = CharacterMovementComp->StrideScale;

	// Direction Calculation Get velocity from CMC and convert to component space
	const FVector WorldVelocity = CharacterMovementComp->Velocity;

	if (WorldVelocity.SizeSquared() > KINDA_SMALL_NUMBER)
	{
		if (USkeletalMeshComponent* SkeletalMeshComp = GetSkelMeshComponent())
		{
			// Use component transform to convert world to component space
			// const FVector ComponentSpaceVelocity = SkeletalMeshComp->GetComponentTransform().InverseTransformVector(WorldVelocity);
			const FVector ComponentSpaceVelocity = SkeletalMeshComp->GetComponentTransform().GetRotation().UnrotateVector(WorldVelocity);
			StrideDirection = ComponentSpaceVelocity.GetSafeNormal();
		}
	}
	
	AccelerationOffset = SlopeClamp.ApplyTo(CharacterMovementComp->CurrentSlopeAngle, InDeltaSeconds);
	
	// Get current slope angle
	CurrentSlopeAngle = CharacterMovementComp->CurrentSlopeAngle;

	// Calculate Moving Accumulate Time
	CaculateMovingAccumulateTime(InDeltaSeconds);

	// Calculate Stride Warping
	CalculateStrideWarping(InDeltaSeconds);

	// Calculate FootIK
	CalculateFootIK(InDeltaSeconds);

	// CalculateSlopeOffset
	CalculateSlopeOffset(InDeltaSeconds);

	// 重置过去瞬时状态
	if (bAnimatedPreFire.Key < GFrameCounter)
	{ 
		bAnimatedPreFire.Value = false;
	}
}

void UVMM_AnimInstance::NativePostEvaluateAnimation()
{
	Super::NativePostEvaluateAnimation();
	
	bForceFootPinningReset = false;
}

static TAutoConsoleVariable<float> CVarVMM_EnableMontageDynamicRate(TEXT("a.AnimInstance.MontageDynamicRateWeight"), 1.f, TEXT(""));

void UVMM_AnimInstance::Montage_Advance(float InDeltaSeconds)
{
	const float GlobalRateCurveWeight = CVarVMM_EnableMontageDynamicRate.GetValueOnAnyThread();
	const float PlayRateScale = CharacterMovementComp ? CharacterMovementComp->RateScale : 1.f;
	const float MaxSpeed = CharacterMovementComp ? CharacterMovementComp->GetMaxSpeed() : 0.f;

	// 动态缩放动画缩放倍率
	for (int32 InstanceIndex = 0; InstanceIndex < MontageInstances.Num(); InstanceIndex++)
	{
		FAnimMontageInstance* const MontageInstance = MontageInstances[InstanceIndex];
		if (!MontageInstance || !MontageInstance->IsValid())
		{
			continue;
		}

		const float MontagePos = MontageInstance->GetPosition();

		// 动态缩放速率曲线
		if (GlobalRateCurveWeight > 0.f)
		{
			bool bHasCurve = false;
			static FName DynamicRateCurveName = "DynamicRate";
			const float CurveValue = UVMM_CurveLibrary::GetCurveValueFromMontage(MontageInstance->Montage, DynamicRateCurveName, MontagePos, bHasCurve);
			if (bHasCurve)
			{
				MontageInstance->SetPlayRate(FMath::Lerp(1.f, CurveValue, GlobalRateCurveWeight));
			}
		}

		bool bResetPlayRate = true;

		// 检查是否有MaxSpeed曲线来判断是否需要进行速度缩放
		bool bHasCurve = false;
		static FName MaxSpeedCurveName = "MaxSpeed";
		const float AnimatedMaxSpeed = UVMM_CurveLibrary::GetCurveValueFromMontage(MontageInstance->Montage, MaxSpeedCurveName, MontagePos, bHasCurve);
		if (MaxSpeed > 0.f && bHasCurve && AnimatedMaxSpeed > 1.f)
		{
			// 预测蒙太奇当帧发生的位移大小
			FTransform RootMotion = MontageInstance->Montage->ExtractRootMotionFromTrackRange(MontagePos, MontagePos + InDeltaSeconds, FAnimExtractContext());
			// 只在非跳跃状态应用步幅缩放
			if (LocomotionStatus != ELocomotionStatus::JUMPSTART &&
				LocomotionStatus != ELocomotionStatus::JUMPLAND &&
				LocomotionStatus != ELocomotionStatus::JUMPMOBILELAND&&
				LocomotionStatus != ELocomotionStatus::JUMPFALLING &&
			    LocomotionStatus != ELocomotionStatus::JUMPPREDICTLAND)
			{
				MontageInstance->SetRootMotionTranslationScale(StrideScale);
			}
			// 应用缩放到RootMotion
			RootMotion.ScaleTranslation(MontageInstance->RootMotionTranslationScale);
			const FVector RootMotionTranslation = RootMotion.GetTranslation();

			// 如果有位移且PlayRateScale不为1，进行PlayRate缩放
			if (!RootMotionTranslation.IsNearlyZero() && !FMath::IsNearlyEqual(PlayRateScale, 1.f))
			{
				// Use PlayRateScale specifically for PlayRate adjustment
				const float RateScale = FMath::Max(0.01f, PlayRateScale);
				if (!MontageInstance->DynamicPlayRate.IsSet())
				{
					MontageInstance->DynamicPlayRate = MontageInstance->GetPlayRate();
				}
				MontageInstance->SetPlayRate(MontageInstance->DynamicPlayRate.GetValue() * RateScale);
				bResetPlayRate = false;
			}
		}

		if (bResetPlayRate && MontageInstance->DynamicPlayRate.IsSet())
		{
			MontageInstance->SetPlayRate(MontageInstance->DynamicPlayRate.GetValue());
			MontageInstance->DynamicPlayRate.Reset();
		}

		/*	NEON_UE_LOG(CharacterOwner, LogNeonVMM, Warning, TEXT("%d, %hs, Role: %s, Montage: %s, Pos: %f"), GFrameCounter, __FUNCTION__
		, *UVMM_Library::GetRoleName(GetOwningActor()), *GetNameSafe(MontageInstance->Montage), MontageInstance->GetPosition());*/
	}

	Super::Montage_Advance(InDeltaSeconds);
	NEON_UE_LOG(CharacterOwner, LogNeonVMM, Verbose, TEXT("蒙太奇推进"));

	if (CharacterOwner && (CharacterMovementComp->IsEnableClientPredictMove() || CharacterOwner->IsLocallyControlled()) && CharacterMovementComp)
	{
		CharacterMovementComp->SetRootMotionParams(InDeltaSeconds, VirtualRootMotion);
	}
	VirtualRootMotion = FRootMotionMovementParams();
}

void UVMM_AnimInstance::OnMontageInstanceStopped(FAnimMontageInstance& StoppedMontageInstance)
{
	Super::OnMontageInstanceStopped(StoppedMontageInstance);

	// if (StoppedMontageInstance.Montage->GetName().Contains("Run_F_Jump"))
	// {
	// 	check(0);
	// }

#if WITH_EDITOR && 0
	uint64 StartFrame = 0;
	MontagesRecord.RemoveAndCopyValue(StoppedMontageInstance.Montage, StartFrame);
	const uint64 PlayingFrame = GFrameCounter - StartFrame;
	/*if (PlayingFrame <= 2)
	{
		check(0);
	}*/

	NEON_UE_LOG(CharacterOwner, LogNeonVMM, Warning, TEXT("%d, %hs, Role: %s, RemoteRole: %s, Owner: %s, Montage: %s, PlayingFrame: %d"), GFrameCounter, __FUNCTION__
		, *UEnum::GetValueAsString(CharacterOwner ? CharacterOwner->GetLocalRole() : ROLE_None)
		, *UEnum::GetValueAsString(CharacterOwner ? CharacterOwner->GetRemoteRole() : ROLE_None)
		, *GetNameSafe(CharacterOwner)
		, *GetNameSafe(StoppedMontageInstance.Montage), PlayingFrame);
#endif // WITH_EDITOR
}

void UVMM_AnimInstance::ProcessVirtualRootMotion(float DeltaSeconds, FAnimMontageInstance* MontageInstance, FTransform& OutRootTransform)
{
	check(MontageInstance && MontageInstance->IsValid());

	const FName SlotName = MontageInstance->Montage->SlotAnimTracks[0].SlotName;
	const bool bUseDynamicMontageSlotWeight = LowerBodySlotData.SlotsName.Contains(SlotName);
	
	const float AnimWeight = MontageInstance->GetWeight();
	const float SlotNodeWeight = GetSlotNodeGlobalWeight(SlotName);
	const float EffectiveSlotWeight = GetEffectiveSlotWeight(SlotName);
	const float RootMotionSlotWeight = bUseDynamicMontageSlotWeight ? EffectiveSlotWeight : SlotNodeWeight;
	const float RootMotionInstanceWeight = MontageInstance->IsEnableMotionWeightBlend() ? AnimWeight * RootMotionSlotWeight : 1.f;

	// // 临时测试
	// if (CharacterOwner && CharacterOwner->IsLocallyControlled() && bUseDynamicMontageSlotWeight && !FAnimWeight::IsFullWeight(SlotNodeWeight))
	// {
	// 	NEON_UE_LOG(CharacterOwner, LogNeonVMM, Warning, TEXT("测试日志：%llu, %hs, Role: %s, Montage: %s, Pos: %f, SlotName: %s, SlotWeight: %f, EffectiveSlotWeight: (%d)%f"), GFrameCounter, __FUNCTION__
	// 	, *UVMM_Library::GetRoleName(GetOwningActor()), *GetNameSafe(MontageInstance->Montage), MontageInstance->GetPosition(), *SlotName.ToString()
	// 	, SlotNodeWeight, bUseDynamicMontageSlotWeight ? 1 : 0, EffectiveSlotWeight);
	// }

	OutRootTransform.SetRotation(FQuat::Slerp(FQuat::Identity, OutRootTransform.GetRotation(), RootMotionInstanceWeight));
	OutRootTransform.SetTranslation(UKismetMathLibrary::VLerp(FVector::ZeroVector, OutRootTransform.GetTranslation(), RootMotionInstanceWeight));
	OutRootTransform.SetScale3D(FVector::OneVector);

	if (!WarpingComponent || !MontageInstance->IsEnableRootMotionWarp())
	{
		return;
	}

	if (OutRootTransform.Equals(FTransform::Identity, UE_KINDA_SMALL_NUMBER))
	{
		return;
	}

	FMotionWarpingUpdateContext WarpingContext;
	WarpingContext.DeltaSeconds = DeltaSeconds;
	WarpingContext.Animation = MontageInstance->Montage;
	WarpingContext.CurrentPosition = MontageInstance->GetPosition();
	WarpingContext.PreviousPosition = MontageInstance->GetPreviousPosition();
	WarpingContext.Weight = MontageInstance->GetWeight();
	WarpingContext.PlayRate = MontageInstance->Montage->RateScale * MontageInstance->GetPlayRate();
	OutRootTransform = WarpingComponent->ProcessRootMotionPreConvertToWorld(OutRootTransform, DeltaSeconds, &WarpingContext);
}

void UVMM_AnimInstance::OnMovementModeChange(ACharacter* Character, EMovementMode PrevMovementMode,
	uint8 PreviousCustomMode)
{
}

void UVMM_AnimInstance::OnWeaponComponentLoaded(UNeonWeaponStateComponent* InWeaponStateComponent)
{
	// 缓存 WeaponStateComponent 在回调也缓存这个组件
	WeaponStateComponent = InWeaponStateComponent;
	
	if (InWeaponStateComponent)
	{
		InWeaponStateComponent->OnWeaponChanged.AddUniqueDynamic(this, &UVMM_AnimInstance::OnWeaponChanged);
	}
	else
	{
		bEnableOverlayPose = false;
		OverlayPoses.Empty();
	}
}

void UVMM_AnimInstance::OnWeaponChanged(ULyraWeaponInstance* OldWeaponInstance, ULyraWeaponInstance* NewWeaponInstance)
{
	if (NewWeaponInstance)
	{
		if (auto* WeaponData = Cast<UNeonWeaponDataAsset>(NewWeaponInstance->GetWeaponData()))
		{
			bEnableIK = WeaponData->bEnableIK;
			bEnableOverlayPose = WeaponData->bEnableOverlayPose;
			OverlayPoses = WeaponData->OverlayPoses;
			return;
		}
	}

	bEnableOverlayPose = false;
	OverlayPoses.Empty();
}

void UVMM_AnimInstance::OnEquipmengInstanceChanged(ALyraCharacter* Character,
	ULyraEquipmentInstance* OldEquipmentInstance, ULyraEquipmentInstance* NewEquipmentInstance)
{
	if (NewEquipmentInstance)
	{
		// Record Data Change Type
		DataChangedType = ELocomotionDataChangedType::FromWeaponChanged;

		// Update Locomotion Data
		UpdateLocomotionData();
	}
}
#pragma endregion


#pragma region Eye
FVector UVMM_AnimInstance::GetEyeLocation() const
{
	check(GetOwningComponent());
	return GetOwningComponent() ? GetOwningComponent()->GetSocketLocation(GetEyeSocketName()) : FVector::ZeroVector;
}
#pragma endregion


#pragma region Data
FRotator UVMM_AnimInstance::GetRootRotation_Implementation() const
{
	if (DesiredCharacterRotation.IsSet())
	{
		return DesiredCharacterRotation.GetValue();
	}
	return CharacterOwner ? CharacterOwner->GetActorRotation() : FRotator::ZeroRotator;
}

bool UVMM_AnimInstance::InitializeAnimRegistryId()
{
	return SetAnimRegistryId(InitAnimRegistryId);
}

bool UVMM_AnimInstance::SetAnimRegistryId(const FDataRegistryId& InRegistryId)
{
#if 0
	// Check the registry id is valid
	if (AnimRegistryId == InRegistryId)
	{
		return;
	}
#endif

	// Cache the new animation registry id
	AnimRegistryId = InRegistryId;

	// Check the data registry system is valid
	UDataRegistrySubsystem* theDataRegistrySubsystem = UDataRegistrySubsystem::Get();
	if (theDataRegistrySubsystem == nullptr)
	{
		NEON_UE_LOG(CharacterOwner, LogNeonVMM, Warning, TEXT("UVMM_AnimInstance::SetAnimRegistryId, Invalid data registry system: %s"), *InRegistryId.ToString());
		return false;
	}

	// Check the animation style dataset is valid
	const FMotionAnimDataset* theAnimDataset = theDataRegistrySubsystem->GetCachedItem<FMotionAnimDataset>(InRegistryId);
	if (theAnimDataset == nullptr)
	{
		NEON_UE_LOG(CharacterOwner, LogNeonVMM, Warning, TEXT("UVMM_AnimInstance::SetAnimRegistryId, Invalid animation data: %s"), *InRegistryId.ToString());
		return false;
	}

	

	// Cache the animation dataset
	AnimDataset = *theAnimDataset;

	// Update locomotion data
	return UpdateLocomotionData();
}

bool UVMM_AnimInstance::UpdateLocomotionData()
{
	// Check the movement or ability /*component is valid
	if (!CharacterMovementComp)
	{
		return false;
	}

	// 创建标签容器
	FGameplayTagContainer MatchingTags = CharacterOwner->GetLocomotionTags();

	// 查找匹配的动画数据
	FLocomotionAnimData* LocomotionAnimData = nullptr;
	for (FLocomotionAnimData& LocomotionAnimDataset : AnimDataset.LocomotionAnimDataset)
	{

		// 跳过无效查询
		if (LocomotionAnimDataset.TagQuery.IsEmpty())
		{
			continue;
		}
		
		if (LocomotionAnimDataset.TagQuery.Matches(MatchingTags))
		{
			LocomotionAnimData = &LocomotionAnimDataset;
			
			if (LocomotionAnimDataset.AnimConfig)
			{
				LocomotionAnimDataset.AnimConfig->AnimationChooser = LocomotionAnimDataset.AnimTable;
			}
			break;
		}
	}

	// 验证找到的动画数据
	if (!LocomotionAnimData || !LocomotionAnimData->AnimConfig)
	{
		// NEON_UE_LOG(CharacterOwner, LogNeonVMM, Verbose, TEXT("未找到匹配的动画数据: 姿态=%s, 旋转模式=%s"), *theStanceTag.ToString(), *RotationModeTag.ToString());
		return false;
	}

	// Check the new data is valid
	if (LocomotionAnimData->AnimConfig == GetLocomotionData())
	{
		return false;
	}

	// Refresh the locomotion data
	SetLocomotionData(LocomotionAnimData->AnimConfig);

	// Return the result
	return true;
}

bool UVMM_AnimInstance::UpdateLocomotionDataWithPredictedTags(const FGameplayTagContainer& PredictedTags)
{
	if (!CharacterMovementComp)
	{
		NEON_UE_LOG(CharacterOwner, LogNeonVMM, Warning, TEXT("UpdateLocomotionDataWithPredictedTags - CharacterMovementComp为空"));
		return false;
	}

	if (PredictedTags.IsEmpty())
	{
		NEON_UE_LOG(CharacterOwner, LogNeonVMM, Warning, TEXT("UpdateLocomotionDataWithPredictedTags - PredictedTags为空"));
		return false;
	}

	// 查找匹配的动画数据（使用传入的 PredictedTags）
	FLocomotionAnimData* LocomotionAnimData = nullptr;
	for (FLocomotionAnimData& LocomotionAnimDataset : AnimDataset.LocomotionAnimDataset)
	{
		// 跳过无效查询
		if (LocomotionAnimDataset.TagQuery.IsEmpty())
		{
			continue;
		}
		
		if (LocomotionAnimDataset.TagQuery.Matches(PredictedTags))
		{
			LocomotionAnimData = &LocomotionAnimDataset;
			
			if (LocomotionAnimDataset.AnimConfig)
			{
				LocomotionAnimDataset.AnimConfig->AnimationChooser = LocomotionAnimDataset.AnimTable;
			}
			break;
		}
	}

	// 验证找到的动画数据
	if (!LocomotionAnimData || !LocomotionAnimData->AnimConfig)
	{
		NEON_UE_LOG(CharacterOwner, LogNeonVMM, Verbose, 
			TEXT("UpdateLocomotionDataWithPredictedTags - 未找到匹配的动画数据, Tags:%s"), 
			*PredictedTags.ToStringSimple());
		return false;
	}

	// 检查是否需要切换数据
	if (LocomotionAnimData->AnimConfig == GetLocomotionData())
	{
		NEON_UE_LOG(CharacterOwner, LogNeonVMM, Verbose, 
			TEXT("UpdateLocomotionDataWithPredictedTags - LocomotionData未变化:%s"), 
			*GetNameSafe(LocomotionAnimData->AnimConfig));
		return false;
	}

	// 刷新 LocomotionData
	NEON_UE_LOG(CharacterOwner, LogNeonHeroVmmAnimLayer, Verbose, 
		TEXT("[UpdateLocomotionDataWithPredictedTags] 切换LocomotionData: %s -> %s, 使用预测Tags:%s"),
		*GetNameSafe(GetLocomotionData()),
		*GetNameSafe(LocomotionAnimData->AnimConfig),
		*PredictedTags.ToStringSimple());

	SetLocomotionData(LocomotionAnimData->AnimConfig);

	return true;
}

void UVMM_AnimInstance::SetLocomotionData(const UVMM_LocomotionData* InData)
{
	// ===== 添加AnimLayerWeight调用栈跟踪日志 =====
	NEON_UE_LOG(CharacterOwner, LogNeonHeroVmmAnimLayer, Verbose, TEXT("[新数据:%s, bIsPrevious:%d, 当前权重:%.3f"),
		*GetNameSafe(InData),
		bIsPreviousLayer ? 1 : 0,
		AnimLayerWeight);
	// ===== 添加AnimLayerWeight调用栈跟踪日志结束 =====
	
	NEON_UE_LOG(CharacterOwner, LogNeonVMM, Verbose, TEXT("%llu, %hs, Data: %s, Role: %s, Start: %f, Target: %f, Current: %f, Previous: %s"), GFrameCounter, __FUNCTION__, *GetNameSafe(InData)
	, *UVMM_Library::GetRoleName(TryGetPawnOwner()),TargetAnimLayerWeightRange.X, TargetAnimLayerWeightRange.Y, AnimLayerWeight
	, *UKismetStringLibrary::Conv_BoolToString(bIsPreviousLayer));
	ToggleAnimLayer();

	// Cache the data asset
	if (bIsPreviousLayer)
	{
		PreviousLocomotionData = InData;
		PreviousBasPose = GetDynamicBasePose(InData, DefaultDynamicAimOffsetSlotName);
		PreviousAimOffset = GetDynamicAimOffset(InData, DefaultDynamicAimOffsetSlotName);

		// ===== 添加AnimLayerWeight调用栈跟踪日志 =====
		NEON_UE_LOG(CharacterOwner, LogNeonHeroVmmAnimLayer, Verbose, TEXT("设置Previous层, 数据:%s, 基础姿态:%s, 瞄准偏移:%s"),
			*GetNameSafe(InData),
			*GetNameSafe(PreviousBasPose),
			*GetNameSafe(PreviousAimOffset));
		// ===== 添加AnimLayerWeight调用栈跟踪日志结束 =====
	}
	else
	{
		FutureLocomotionData = InData;
		FutureBasePose = GetDynamicBasePose(InData, DefaultDynamicAimOffsetSlotName);
		FutureAimOffset = GetDynamicAimOffset(InData, DefaultDynamicAimOffsetSlotName);

		// ===== 添加AnimLayerWeight调用栈跟踪日志 =====
		NEON_UE_LOG(CharacterOwner, LogNeonHeroVmmAnimLayer, Verbose, TEXT("设置Future层, 数据:%s, 基础姿态:%s, 瞄准偏移:%s"),
			*GetNameSafe(InData),
			*GetNameSafe(FutureBasePose),
			*GetNameSafe(FutureAimOffset));
		// ===== 添加AnimLayerWeight调用栈跟踪日志结束 =====
	}
	
	// Call delegate
	if (LocomotionDataDelegate.IsBound())
	{
		LocomotionDataDelegate.Broadcast(InData);
	}
}

const FGameplayTag UVMM_AnimInstance::GetCurrentGait() const
{
	return CharacterOwner ? CharacterOwner->GetCurrentGaitGameplayTag() : FGameplayTag::EmptyTag;
}

UAnimSequence* UVMM_AnimInstance::GetFutureBasePose() const
{
	UAnimSequence* BasePose = nullptr;
	if (FutureBasePose)
	{
		BasePose = FutureBasePose;
		NEON_UE_LOG(CharacterOwner, LogNeonHeroVmmData, Verbose, TEXT("使用FutureBasePose: %s"), 
			*GetNameSafe(BasePose));
	}
	else
	{
		BasePose = FutureLocomotionData == NULL ? nullptr : FutureLocomotionData->BasePose;
		NEON_UE_LOG(CharacterOwner, LogNeonHeroVmmData, Verbose, TEXT("使用FutureLocomotionData的BasePose: %s"), 
			*GetNameSafe(BasePose));
	}
	return BasePose;
}

UBlendSpace* UVMM_AnimInstance::GetFutureAimOffset() const
{
	if (FutureAimOffset)
	{
		NEON_UE_LOG(CharacterOwner, LogNeonHeroVmmData, Verbose, TEXT("使用FutureAimOffset: %s"), 
			*GetNameSafe(FutureAimOffset));
		return FutureAimOffset;
	}

	// 优先级：激活的技能AO（通过Tag回调缓存）> LocomotionData的AO
	if (CachedActiveSkillAimOffset)
	{
		NEON_UE_LOG(CharacterOwner, LogNeonHeroVmmData, Verbose, TEXT("使用缓存的技能AimOffset: %s"), 
			*GetNameSafe(CachedActiveSkillAimOffset));
		return CachedActiveSkillAimOffset;
	}

	UBlendSpace* LocomotionAimOffset = FutureLocomotionData == NULL ? nullptr : FutureLocomotionData->GetAimOffsetAsset();
	NEON_UE_LOG(CharacterOwner, LogNeonHeroVmmData, Verbose, TEXT("使用FutureLocomotionData的AimOffset: %s"), 
		*GetNameSafe(LocomotionAimOffset));
	
	return LocomotionAimOffset;
}

void UVMM_AnimInstance::SetCustomBasePose(UAnimSequence* BasePose)
{
	if (!bIsPreviousLayer)
	{
		PreviousBasPose = BasePose;
	}
	else
	{
		FutureBasePose = BasePose;
	}
}

void UVMM_AnimInstance::SetCustomAimOffset(UBlendSpace* AimOffset)
{
	FutureAimOffset = AimOffset;
	PreviousAimOffset = AimOffset;
	CalculateViewRotation(FLT_MAX, true);
}

UBlendSpace* UVMM_AnimInstance::GetFutureOverlayAimOffset() const
{
	if (FutureAimOffset)
	{
		NEON_UE_LOG(CharacterOwner, LogNeonHeroVmmData, Verbose, TEXT("使用FutureAimOffset: %s"), 
			*GetNameSafe(FutureAimOffset));
		return FutureAimOffset;
	}

	// 优先级：技能AO > OverlayPose AO > 默认AO
	if (CachedActiveSkillAimOffset)
	{
		NEON_UE_LOG(CharacterOwner, LogNeonHeroVmmData, Verbose, TEXT("使用缓存的技能AimOffset: %s"), 
			*GetNameSafe(CachedActiveSkillAimOffset));
		return CachedActiveSkillAimOffset;
	}

	if (auto* Data = OverlayPoses.Find(GetFutureBasePose()))
	{
		if (Data->AimOffset)
		{
			NEON_UE_LOG(CharacterOwner, LogNeonHeroVmmData, Verbose, TEXT("FutureBasePose: %s, 使用OverlayPose的AimOffset: %s"), 
				*GetNameSafe(GetFutureBasePose())
				, *GetNameSafe(Data->AimOffset));
			return Data->AimOffset;
		}
	}
	
	UBlendSpace* FallbackAimOffset = GetFutureAimOffset();
	NEON_UE_LOG(CharacterOwner, LogNeonHeroVmmData, Verbose, TEXT("使用GetFutureAimOffset作为后备: %s"), 
		*GetNameSafe(FallbackAimOffset));
	
	return FallbackAimOffset;
}

float UVMM_AnimInstance::GetFutureOverlayMotionWeight() const
{
	if (auto* Data = OverlayPoses.Find(GetFutureBasePose()))
	{
		return 1.f - Data->MotionWeight;
	}
	return 1.f;
}

UBlendSpace* UVMM_AnimInstance::GetFutureRotationOffset() const
{
	/*return FutureLocomotionData == NULL ? nullptr : FutureLocomotionData->GetRotationOffsetAsset(GetGaitAxisRange());*/
	return FutureLocomotionData == NULL ? nullptr : FutureLocomotionData->GetRotationOffsetAsset(GetCurrentGait());
}

UBlendSpace* UVMM_AnimInstance::GetFutureSlopeOffset() const
{
	return FutureLocomotionData == NULL ? nullptr : FutureLocomotionData->GetSlopeOffsetAsset(GetCurrentGait());
}

UAnimSequence* UVMM_AnimInstance::GetCurrentBasePose() const
{
	return bIsPreviousLayer ? GetPreviousBasePose() : GetFutureBasePose();
}

UAnimSequence* UVMM_AnimInstance::GetPreviousBasePose() const
{
	UAnimSequence* BasePose = nullptr;
	if (PreviousBasPose)
	{
		BasePose = PreviousBasPose;
		NEON_UE_LOG(CharacterOwner, LogNeonHeroVmmData, Verbose, TEXT("使用PreviousBasePose: %s"), 
			*GetNameSafe(BasePose));
	}
	else
	{
		BasePose = PreviousLocomotionData == NULL ? nullptr : PreviousLocomotionData->BasePose;
		NEON_UE_LOG(CharacterOwner, LogNeonHeroVmmData, Verbose, TEXT("使用PreviousLocomotionData的BasePose: %s"), 
			*GetNameSafe(BasePose));
	}
	return BasePose;
}

UBlendSpace* UVMM_AnimInstance::GetPreviousBasePoseSpace() const
{
	return PreviousLocomotionData == NULL ? nullptr : PreviousLocomotionData->BasePoseSpace;
}

UBlendSpace* UVMM_AnimInstance::GetFutureBasePoseSpace() const
{
	return FutureLocomotionData == NULL ? nullptr : FutureLocomotionData->BasePoseSpace;
}

bool UVMM_AnimInstance::HasFutureBasePoseSpace() const
{
	return FutureLocomotionData == NULL ? false : FutureLocomotionData->BasePoseSpace != nullptr;
}

bool UVMM_AnimInstance::HasPreviousBasePoseSpace() const
{
	return PreviousLocomotionData == NULL ? false : PreviousLocomotionData->BasePoseSpace != nullptr;
}

UBlendSpace* UVMM_AnimInstance::GetPreviousAimOffset() const
{
	if (PreviousAimOffset)
	{
		NEON_UE_LOG(CharacterOwner, LogNeonHeroVmmData, Verbose, TEXT("使用PreviousAimOffset: %s"), 
			*GetNameSafe(PreviousAimOffset));
		return PreviousAimOffset;
	}

	// 优先级：激活的技能AO（通过Tag回调缓存）> LocomotionData的AO
	if (CachedActiveSkillAimOffset)
	{
		NEON_UE_LOG(CharacterOwner, LogNeonHeroVmmData, Verbose, TEXT("使用缓存的技能AimOffset: %s"), 
			*GetNameSafe(CachedActiveSkillAimOffset));
		return CachedActiveSkillAimOffset;
	}

	UBlendSpace* LocomotionAimOffset = PreviousLocomotionData == NULL ? nullptr : PreviousLocomotionData->GetAimOffsetAsset();
	NEON_UE_LOG(CharacterOwner, LogNeonHeroVmmData, Verbose, TEXT("使用PreviousLocomotionData的AimOffset: %s"), 
		*GetNameSafe(LocomotionAimOffset));
	
	return LocomotionAimOffset;
}

float UVMM_AnimInstance::GetPreviousOverlayMotionWeight() const
{
	if (auto* Data = OverlayPoses.Find(GetPreviousBasePose()))
	{
		return 1.f - Data->MotionWeight;
	}
	return 1.f;
}

UBlendSpace* UVMM_AnimInstance::GetPreviousOverlayAimOffset() const
{
	if (PreviousAimOffset)
	{
		NEON_UE_LOG(CharacterOwner, LogNeonHeroVmmData, Verbose, TEXT("使用PreviousAimOffset: %s"), 
			*GetNameSafe(PreviousAimOffset));
		return PreviousAimOffset;
	}

	// 优先级：技能AO > OverlayPose AO > 默认AO
	if (CachedActiveSkillAimOffset)
	{
		NEON_UE_LOG(CharacterOwner, LogNeonHeroVmmData, Verbose, TEXT("使用缓存的技能AimOffset: %s"), 
			*GetNameSafe(CachedActiveSkillAimOffset));
		return CachedActiveSkillAimOffset;
	}

	if (auto* Data = OverlayPoses.Find(GetPreviousBasePose()))
	{
		if (Data->AimOffset)
		{
			NEON_UE_LOG(CharacterOwner, LogNeonHeroVmmData, Verbose, TEXT("PreviousBasePose: %s, 使用OverlayPose的AimOffset: %s"), 
				*GetNameSafe(GetPreviousBasePose())
				, *GetNameSafe(Data->AimOffset));
			return Data->AimOffset;
		}
	}
	
	UBlendSpace* FallbackAimOffset = GetPreviousAimOffset();
	NEON_UE_LOG(CharacterOwner, LogNeonHeroVmmData, Verbose, TEXT("使用GetPreviousAimOffset作为后备: %s"), 
		*GetNameSafe(FallbackAimOffset));
	
	return FallbackAimOffset;
}

FAnimMontageInstance* UVMM_AnimInstance::GetActiveInstanceForSlotName(FName SlotName) const
{
	// Start from end, as most recent instances are added at the end of the queue.
	int32 const NumInstances = MontageInstances.Num();
	for (int32 InstanceIndex = NumInstances - 1; InstanceIndex >= 0; InstanceIndex--)
	{
		FAnimMontageInstance* MontageInstance = MontageInstances[InstanceIndex];
		if (MontageInstance && MontageInstance->IsActive() && MontageInstance->Montage->IsValidSlot(SlotName))
		{
			return MontageInstance;
		}
	}

	return NULL;
}

UAnimSequence* UVMM_AnimInstance::GetDynamicBasePose(const UVMM_LocomotionData* Data, FName SlotName) const
{
	if (Data)
	{
		if (FAnimMontageInstance* MontageInstance = GetActiveInstanceForSlotName(SlotName))
		{
			if (UAnimSequence* DynamicPose = Data->DynamicBasePoses.FindRef(MontageInstance->Montage))
			{
				NEON_UE_LOG(CharacterOwner, LogNeonHeroVmmData, Verbose, TEXT("插槽名称: %s, 蒙太奇: %s, 找到动态BasePose: %s"), 
					*SlotName.ToString()
					, *GetNameSafe(MontageInstance->Montage)
					, *GetNameSafe(DynamicPose));
				return DynamicPose;
			}
		}
	}
	
	NEON_UE_LOG(CharacterOwner, LogNeonHeroVmmData, Verbose, TEXT("插槽名称: %s, 未找到动态BasePose"), 
		*SlotName.ToString());
	
	return nullptr;
}

UBlendSpace* UVMM_AnimInstance::GetDynamicAimOffset(const UVMM_LocomotionData* Data, FName SlotName) const
{
	if (Data)
	{
		if (FAnimMontageInstance* MontageInstance = GetActiveInstanceForSlotName(SlotName))
		{
			if (UBlendSpace* NewDynamicAimOffset = Data->DynamicAimOffsets.FindRef(MontageInstance->Montage))
			{
				NEON_UE_LOG(CharacterOwner, LogNeonHeroVmmData, Verbose, TEXT("插槽名称: %s, 蒙太奇: %s, 找到动态AimOffset: %s"), 
					*SlotName.ToString()
					, *GetNameSafe(MontageInstance->Montage)
					, *GetNameSafe(NewDynamicAimOffset));
				return NewDynamicAimOffset;
			}
		}
	}
	
	NEON_UE_LOG(CharacterOwner, LogNeonHeroVmmData, Verbose, TEXT("插槽名称: %s, 未找到动态AimOffset"), 
		*SlotName.ToString());
	
	return nullptr;
}

UBlendSpace* UVMM_AnimInstance::GetPreviousRotationOffset() const
{
	/*return PreviousLocomotionData == NULL ? nullptr : PreviousLocomotionData->GetRotationOffsetAsset(GetGaitAxisRange());*/
	return PreviousLocomotionData == NULL ? nullptr : PreviousLocomotionData->GetRotationOffsetAsset(GetCurrentGait());
}

UBlendSpace* UVMM_AnimInstance::GetPreviousSlopeOffset() const
{
	return PreviousLocomotionData == NULL ? nullptr : PreviousLocomotionData->GetSlopeOffsetAsset(GetCurrentGait());
}
#pragma endregion


#pragma region State
void UVMM_AnimInstance::OnStanceChanged(ACharacter* InCharacter)
{
	// Record Data Change Type
	DataChangedType = ELocomotionDataChangedType::FromStanceChanged;
	UpdateLocomotionData();
}

void UVMM_AnimInstance::OnStanceChangedEventCallback(const FGameplayTag InTag, int32 InTagCount)
{
	ANeonCharacterBase* Character = Cast<ANeonCharacterBase>(GetOwningActor());
	if (!Character)
	{
		return;
	}
	
	if (Character->GetLocalRole() != ROLE_SimulatedProxy)
	{
		return;
	}
	
	OnStanceChanged(nullptr);
}

void UVMM_AnimInstance::RegisterStanceChangedEvent(UAbilitySystemComponent* InAbilityComponent,
	ANeonCharacterBase* InCharacter)
{
	// 检查Ability系统组件有效性
    if (!InAbilityComponent)
    {
        NEON_UE_LOG(CharacterOwner, LogNeonVMM, Error, TEXT("UVMM_AnimInstance::RegisterStanceChangedEvent - 传入的AbilityComponent或CMC为空"));
        return;
    }

	// 检查角色实例有效性
    if (!InCharacter)
    {
        NEON_UE_LOG(CharacterOwner, LogNeonVMM, Error, TEXT("UVMM_AnimInstance::RegisterStanceChangedEvent - CharacterBase为空"));
        return;
    }

	// 获取角色的姿态标签列表
    const TArray<FGameplayTag>& StanceTags = InCharacter->GetStanceGameplayTags();
    if (StanceTags.IsEmpty())
    {
        NEON_UE_LOG(CharacterOwner, LogNeonVMM, Warning, TEXT("UVMM_AnimInstance::RegisterStanceChangedEvent - 姿态标签列表为空"));
        return;
    }

	// 移除已注册但不在当前姿态标签列表中的事件绑定
	if (!RegisteredGameplayTagsEventHandles.IsEmpty())
	{
		TArray<FGameplayTag> TagsToRemove;

		for (const auto& TagHandlePair : RegisteredGameplayTagsEventHandles)
		{
			if (!StanceTags.Contains(TagHandlePair.Key))
			{
				InAbilityComponent->RegisterGameplayTagEvent(TagHandlePair.Key).Remove(TagHandlePair.Value);
				TagsToRemove.Add(TagHandlePair.Key);
			}
		}

		// 清理已移除的标签记录
		for (const FGameplayTag& Tag : TagsToRemove)
		{
			RegisteredGameplayTagsEventHandles.Remove(Tag);
		}
	}
	
	// 为当前姿态标签注册新的事件回调
    for (const FGameplayTag& StanceTag : StanceTags) 
    {
    	// 跳过无效标签，避免注册空标签导致的异常
        if (!StanceTag.IsValid())
        {
            NEON_UE_LOG(CharacterOwner, LogNeonVMM, Warning, TEXT("UVMM_AnimInstance::RegisterStanceChangedEvent - 无效的姿态标签"));
            continue;
        }

    	// 如果标签已注册则跳过，避免重复绑定
    	if (RegisteredGameplayTagsEventHandles.Contains(StanceTag))
    	{
    		continue;
    	}

    	// 绑定姿态变化回调
        FOnGameplayEffectTagCountChanged::FDelegate StanceDelegate;
        StanceDelegate.BindUObject(this, &UVMM_AnimInstance::OnStanceChangedEventCallback);

    	// 注册事件并存储句柄
        FDelegateHandle StanceDelegateHandle = InAbilityComponent->RegisterGameplayTagEvent(StanceTag).Add(StanceDelegate);
        
        // 检查句柄有效性
        if (StanceDelegateHandle.IsValid())
        {
            RegisteredGameplayTagsEventHandles.Add(StanceTag, StanceDelegateHandle);
        }
        else
        {
            NEON_UE_LOG(CharacterOwner, LogNeonVMM, Warning, TEXT("UVMM_AnimInstance::RegisterStanceChangedEvent - 无法为标签 %s 注册事件"), *StanceTag.ToString());
        }
    }
}

void UVMM_AnimInstance::UnRegisterStanceChangedEvent(UAbilitySystemComponent* InAbilityComponent,
	ANeonCharacterBase* InCharacter)
{
	// 检查Ability系统组件有效性
	if (!InAbilityComponent)
	{
		NEON_UE_LOG(CharacterOwner, LogNeonVMM, Error, TEXT("UVMM_AnimInstance::UnRegisterStanceChangedEvent - 传入的AbilityComponent或CMC为空"));
		return;
	}

	// 检查角色实例有效性
	if (!InCharacter)
	{
		NEON_UE_LOG(CharacterOwner, LogNeonVMM, Error, TEXT("UVMM_AnimInstance::UnRegisterStanceChangedEvent - CharacterBase为空"));
		return;
	}

	// 如果没有已注册的句柄，提前退出避免无效操作
	if (RegisteredGameplayTagsEventHandles.Num() == 0)
	{
		NEON_UE_LOG(CharacterOwner, LogNeonVMM, Verbose, TEXT("%s - 没有需要注销的姿态事件句柄"), *GetFullName());
		return;
	}

	// 获取角色的姿态标签列表
	const TArray<FGameplayTag>& StanceTags = InCharacter->GetStanceGameplayTags();
	if (StanceTags.IsEmpty())
	{
		NEON_UE_LOG(CharacterOwner, LogNeonVMM, Warning, TEXT("UVMM_AnimInstance::UnRegisterStanceChangedEvent - 姿态标签列表为空"));
		return;
	}

	// 注销并清理所有相关的事件委托
	for (const FGameplayTag& StanceTag : StanceTags)
	{
		// 跳过无效标签，避免处理错误
		if (!StanceTag.IsValid())
		{
			NEON_UE_LOG(CharacterOwner, LogNeonVMM, Warning, TEXT("UVMM_AnimInstance::UnRegisterStanceChangedEvent: 无效的姿态标签"));
			continue;
		}

		// 查找并验证已存在的句柄
		FDelegateHandle* HandlePtr = RegisteredGameplayTagsEventHandles.Find(StanceTag);
		if (!HandlePtr || !HandlePtr->IsValid())
		{
			NEON_UE_LOG(CharacterOwner, LogNeonVMM, Warning, TEXT("UVMM_GameplayAbility_Locomotion::UnRegisterStanceChangedEvent: 标签 %s 没有有效句柄"), *StanceTag.ToString());
			continue;
		}

		// 注销游戏性标签事件
		InAbilityComponent->UnregisterGameplayTagEvent(*HandlePtr, StanceTag, EGameplayTagEventType::NewOrRemoved);
        
		// 从跟踪映射中移除句柄
		RegisteredGameplayTagsEventHandles.Remove(StanceTag);
	}
}

void UVMM_AnimInstance::OnRotationModeChangedEventCallback(const FGameplayTag InTag, int32 InTagCount)
{
	// 触发快速插值状态 - 旋转模式通过Tag改变检测到 后续需要迭代
	bRotationModeJustChanged = true;
	RotationModeChangedTimer = 0.0f;
}

void UVMM_AnimInstance::RegisterRotationModeChangedEvent(UAbilitySystemComponent* InAbilityComponent,
	ANeonCharacterBase* InCharacter)
{
	// 检查Ability系统组件有效性
	if (!InAbilityComponent)
	{
		NEON_UE_LOG(CharacterOwner, LogNeonVMM, Error, TEXT("UVMM_AnimInstance::RegisterRotationModeChangedEvent - AbilityComponent为空"));
		return;
	}

	// 检查角色实例有效性
	if (!InCharacter)
	{
		NEON_UE_LOG(CharacterOwner, LogNeonVMM, Error, TEXT("UVMM_AnimInstance::RegisterRotationModeChangedEvent - Character为空"));
		return;
	}

	// 获取角色的旋转模式标签列表
	const TArray<FGameplayTag>& RotationModeTags = InCharacter->GetRotationModeGameplayTags();
	if (RotationModeTags.IsEmpty())
	{
		NEON_UE_LOG(CharacterOwner, LogNeonVMM, Warning, TEXT("UVMM_AnimInstance::RegisterRotationModeChangedEvent - 旋转模式标签列表为空"));
		return;
	}

	// 移除已注册但不在当前旋转模式标签列表中的事件绑定
	if (!RegisteredRotationModeTagsEventHandles.IsEmpty())
	{
		TArray<FGameplayTag> TagsToRemove;

		for (const auto& TagHandlePair : RegisteredRotationModeTagsEventHandles)
		{
			if (!RotationModeTags.Contains(TagHandlePair.Key))
			{
				InAbilityComponent->RegisterGameplayTagEvent(TagHandlePair.Key).Remove(TagHandlePair.Value);
				TagsToRemove.Add(TagHandlePair.Key);
			}
		}

		// 清理已移除的标签记录
		for (const FGameplayTag& Tag : TagsToRemove)
		{
			RegisteredRotationModeTagsEventHandles.Remove(Tag);
		}
	}

	// 为当前旋转模式标签注册新的事件回调
	for (const FGameplayTag& RotationModeTag : RotationModeTags)
	{
		// 跳过无效标签，避免注册空标签导致的异常
		if (!RotationModeTag.IsValid())
		{
			NEON_UE_LOG(CharacterOwner, LogNeonVMM, Warning, TEXT("UVMM_AnimInstance::RegisterRotationModeChangedEvent - 无效的旋转模式标签"));
			continue;
		}

		// 如果标签已注册则跳过，避免重复绑定
		if (RegisteredRotationModeTagsEventHandles.Contains(RotationModeTag))
		{
			continue;
		}

		// 绑定旋转模式变化回调
		FOnGameplayEffectTagCountChanged::FDelegate RotationModeDelegate;
		RotationModeDelegate.BindUObject(this, &UVMM_AnimInstance::OnRotationModeChangedEventCallback);

		// 注册事件并存储句柄
		FDelegateHandle RotationModeDelegateHandle = InAbilityComponent->RegisterGameplayTagEvent(RotationModeTag).Add(RotationModeDelegate);

		// 检查句柄有效性
		if (RotationModeDelegateHandle.IsValid())
		{
			RegisteredRotationModeTagsEventHandles.Add(RotationModeTag, RotationModeDelegateHandle);
			NEON_UE_LOG(CharacterOwner, LogNeonVMM, Verbose, TEXT("UVMM_AnimInstance::RegisterRotationModeChangedEvent - 成功注册旋转模式标签: %s"), *RotationModeTag.ToString());
		}
		else
		{
			NEON_UE_LOG(CharacterOwner, LogNeonVMM, Warning, TEXT("UVMM_AnimInstance::RegisterRotationModeChangedEvent - 无法为标签 %s 注册事件"), *RotationModeTag.ToString());
		}
	}
}

void UVMM_AnimInstance::UnRegisterRotationModeChangedEvent(UAbilitySystemComponent* InAbilityComponent,
	ANeonCharacterBase* InCharacter)
{
	// 检查Ability系统组件有效性
	if (!InAbilityComponent)
	{
		NEON_UE_LOG(CharacterOwner, LogNeonVMM, Error, TEXT("UVMM_AnimInstance::UnRegisterRotationModeChangedEvent - AbilityComponent为空"));
		return;
	}

	// 检查角色实例有效性
	if (!InCharacter)
	{
		NEON_UE_LOG(CharacterOwner, LogNeonVMM, Error, TEXT("UVMM_AnimInstance::UnRegisterRotationModeChangedEvent - Character为空"));
		return;
	}

	// 如果没有已注册的句柄，提前退出避免无效操作
	if (RegisteredRotationModeTagsEventHandles.Num() == 0)
	{
		NEON_UE_LOG(CharacterOwner, LogNeonVMM, Verbose, TEXT("%s - 没有需要注销的旋转模式事件句柄"), *GetFullName());
		return;
	}

	// 获取角色的旋转模式标签列表
	const TArray<FGameplayTag>& RotationModeTags = InCharacter->GetRotationModeGameplayTags();
	if (RotationModeTags.IsEmpty())
	{
		NEON_UE_LOG(CharacterOwner, LogNeonVMM, Warning, TEXT("UVMM_AnimInstance::UnRegisterRotationModeChangedEvent - 旋转模式标签列表为空"));
		return;
	}

	// 注销并清理所有相关的事件委托
	for (const FGameplayTag& RotationModeTag : RotationModeTags)
	{
		// 跳过无效标签，避免处理错误
		if (!RotationModeTag.IsValid())
		{
			NEON_UE_LOG(CharacterOwner, LogNeonVMM, Warning, TEXT("UVMM_AnimInstance::UnRegisterRotationModeChangedEvent - 无效的旋转模式标签"));
			continue;
		}

		// 查找并验证已存在的句柄
		FDelegateHandle* HandlePtr = RegisteredRotationModeTagsEventHandles.Find(RotationModeTag);
		if (!HandlePtr || !HandlePtr->IsValid())
		{
			NEON_UE_LOG(CharacterOwner, LogNeonVMM, Warning, TEXT("UVMM_AnimInstance::UnRegisterRotationModeChangedEvent - 标签 %s 没有有效句柄"), *RotationModeTag.ToString());
			continue;
		}

		// 注销游戏性标签事件
		InAbilityComponent->UnregisterGameplayTagEvent(*HandlePtr, RotationModeTag, EGameplayTagEventType::NewOrRemoved);

		// 从跟踪映射中移除句柄
		RegisteredRotationModeTagsEventHandles.Remove(RotationModeTag);
	}
}

void UVMM_AnimInstance::RegisterMonitoredTags(UAbilitySystemComponent* ASC)
{
	if (!ASC)
	{
		return;
	}
	
	UnregisterMonitoredTags(ASC);

	for (const FGameplayTag& Tag : MonitoredTags)
	{
		if (!Tag.IsValid() || TagEventHandles.Contains(Tag)) continue;

		// 创建Tag计数变化的委托并绑定回调
		FOnGameplayEffectTagCountChanged::FDelegate TagCountDelegate;
		TagCountDelegate.BindUObject(this, &UVMM_AnimInstance::OnMonitoredTagCountChanged);
		
		// 注册Tag事件监听
		FDelegateHandle Handle = ASC->RegisterGameplayTagEvent(Tag).Add(TagCountDelegate);
		if (!Handle.IsValid()) continue;

		// 缓存事件句柄和初始状态
		TagEventHandles.Add(Tag, Handle);
		bool bHasTag = ASC->HasMatchingGameplayTag(Tag);
		
		CachedTagStates.Add(Tag, bHasTag);
	}
}

void UVMM_AnimInstance::UnregisterMonitoredTags(UAbilitySystemComponent* ASC)
{
	if (!ASC)
	{
		return;
	}

	// 注销所有Tag事件
	for (const auto& Pair : TagEventHandles)
	{
		if (Pair.Value.IsValid() && Pair.Key.IsValid())
		{
			ASC->UnregisterGameplayTagEvent(Pair.Value, Pair.Key, EGameplayTagEventType::NewOrRemoved);
		}
	}

	TagEventHandles.Empty();
	CachedTagStates.Empty();
}

void UVMM_AnimInstance::OnMonitoredTagCountChanged(const FGameplayTag Tag, int32 NewCount)
{
	// NewCount: Tag的引用计数，>0表示Tag存在，==0表示已移除
	if (bool* State = CachedTagStates.Find(Tag))
	{
		*State = (NewCount > 0);
	}
}

bool UVMM_AnimInstance::HasMonitoredTag(const FGameplayTag& Tag) const
{
	const bool* State = CachedTagStates.Find(Tag);
	return State ? *State : false;
}

#pragma endregion


#pragma region Pose Layer
void UVMM_AnimInstance::SetFirstPersonMode(bool InState)
{
	bIsFirstPerson = InState;
	K2_SetFirstPersonMode(InState);
}
#pragma endregion


#pragma region Animation Layer
void UVMM_AnimInstance::ToggleAnimLayer()
{
	bIsPreviousLayer = ~bIsPreviousLayer;

	ENetRole LocalRole = CharacterOwner ? CharacterOwner->GetLocalRole() : ROLE_None;

	// ===== 添加AnimLayerWeight调用栈跟踪日志 =====
	NEON_UE_LOG(CharacterOwner, LogNeonHeroVmmAnimLayer, Verbose, TEXT("角色Role:%s, bIsPreviousLayer:%d, 当前权重AnimLayerWeight:%.3f"),
		*UEnum::GetValueAsString(LocalRole),
		bIsPreviousLayer ? 1 : 0,
		AnimLayerWeight);
	// ===== 添加AnimLayerWeight调用栈跟踪日志结束 =====
	
	if (TargetAnimLayerWeightRange.Y > 0.f)
	{
		TargetAnimLayerWeightRange.X = AnimLayerWeight;

		// 确保模拟端有正确的流转值
		if (LocalRole == ROLE_SimulatedProxy)
		{
			if (FMath::IsNearlyEqual(AnimLayerWeight, 0.f))
			{
				TargetAnimLayerWeightRange.X = 1.f;
			}
		}
		
		TargetAnimLayerWeightRange.Y = 0.f;
	}
	else
	{
		TargetAnimLayerWeightRange.X = AnimLayerWeight;

		// 确保模拟端有正确的流转值
		if (LocalRole == ROLE_SimulatedProxy)
		{
			if (FMath::IsNearlyEqual(AnimLayerWeight, 1.f))
			{
				TargetAnimLayerWeightRange.X = 0.f;
			}
		}
		
		TargetAnimLayerWeightRange.Y = 1.f;
	}

	// ===== 添加AnimLayerWeight调用栈跟踪日志 =====
	NEON_UE_LOG(CharacterOwner, LogNeonHeroVmmAnimLayer, Verbose, TEXT("AnimLayerWeight权重范围设置 - 起始权重:%.3f -> 目标权重:%.3f"),
		TargetAnimLayerWeightRange.X,
		TargetAnimLayerWeightRange.Y);
	// ===== 添加AnimLayerWeight调用栈跟踪日志结束 =====
	
	if (UWorld* MyWorld = GetWorld())
	{
		TWeakObjectPtr<UVMM_AnimInstance> WeakThis = this;
		// 定时器回调（0.2 秒后执行）
		GetWorld()->GetTimerManager().SetTimer(ToggleAnimLayerTimerHandle, [WeakThis]
			{
				// 如果权重还停留在起始值，说明没有完成切换，强制完成
				if (WeakThis.IsValid() && FMath::IsNearlyEqual(WeakThis->AnimLayerWeight, WeakThis->TargetAnimLayerWeightRange.X))
				{
					// ===== 添加AnimLayerWeight调用栈跟踪日志 =====
					NEON_UE_LOG(WeakThis->CharacterOwner, LogNeonHeroVmmAnimLayer, Verbose, TEXT("保底定时器0.2秒后回调，强制设置Alpha值为1 - 当前权重:%.3f, 起始权重(%.3f), 目标权重:%.3f"),
						WeakThis->AnimLayerWeight,
						WeakThis->TargetAnimLayerWeightRange.X,
						WeakThis->TargetAnimLayerWeightRange.Y);
					// ===== 添加AnimLayerWeight调用栈跟踪日志结束 =====
					
					WeakThis->LerpAnimLayerWeight(1.f);
				}

			}, 0.2f, false);
	}

	NEON_UE_LOG(CharacterOwner, LogNeonVMM, Verbose, TEXT("%llu, %hs, Role: %s, Start: %.2f, Target: %.2f, Current: %.2f"), GFrameCounter, __FUNCTION__
	, *UVMM_Library::GetRoleName(TryGetPawnOwner()), TargetAnimLayerWeightRange.X, TargetAnimLayerWeightRange.Y, AnimLayerWeight);
}


void UVMM_AnimInstance::LerpAnimLayerWeight(float Alpha)
{
	// ===== 添加插值前状态日志 =====
	float OldWeight = AnimLayerWeight;
	// ===== 日志添加结束 =====
	
	if (UWorld* MyWorld = GetWorld())
	{
		MyWorld->GetTimerManager().ClearTimer(ToggleAnimLayerTimerHandle);
	}

	AnimLayerWeight = FMath::Lerp(TargetAnimLayerWeightRange.X, TargetAnimLayerWeightRange.Y, Alpha);

	// ===== 添加AnimLayerWeight调用栈跟踪日志 =====
	NEON_UE_LOG(CharacterOwner, LogNeonHeroVmmAnimLayer, Verbose, TEXT("角色:%s, Alpha:%.2f, 权重范围: %.2f->%.2f, 当前权重:%.2f, 旧权重:%.2f "),
		*UVMM_Library::GetRoleName(TryGetPawnOwner()),
		Alpha,
		TargetAnimLayerWeightRange.X,
		TargetAnimLayerWeightRange.Y,
		AnimLayerWeight,
		OldWeight);
	// ===== 添加AnimLayerWeight调用栈跟踪日志结束 =====
}

void UVMM_AnimInstance::PredictAnimLayerWeight()
{
	// ===== 添加AnimLayerWeight调用栈跟踪日志 =====
	NEON_UE_LOG(CharacterOwner, LogNeonHeroVmmAnimLayer, Verbose, TEXT("角色Role:%s, 当前权重:%.3f"),
		*UVMM_Library::GetRoleName(TryGetPawnOwner()),
		AnimLayerWeight);

	// ===== 添加AnimLayerWeight调用栈跟踪日志结束 =====
	
	if (UWorld* MyWorld = GetWorld())
	{
		MyWorld->GetTimerManager().ClearTimer(ToggleAnimLayerTimerHandle);
	}
	LerpAnimLayerWeight(0.f);
}

bool UVMM_AnimInstance::IsFullAnimLayerWeight() const
{
	return FMath::IsNearlyEqual(AnimLayerWeight, TargetAnimLayerWeightRange.Y);
}

bool UVMM_AnimInstance::IsMoving() const
{
	if (!CharacterMovementComp)
	{
		return false;
	}

	if (CharacterMovementComp->HasPlayerInput() || CharacterMovementComp->IsVerticalMoving() || CharacterMovementComp->IsHorizontalMoving())
	{
		return true;
	}

	return false;
}

bool UVMM_AnimInstance::HasMovingInput() const
{
	if (!CharacterMovementComp)
	{
		return false;
	}

	if (CharacterMovementComp->HasPlayerInput() )
	{
		return true;
	}

	return false;
}

float UVMM_AnimInstance::GetPreviousLayerWeight() const
{
	return AnimLayerWeight;
}

float UVMM_AnimInstance::GetAimPreviousLayerWeight() const
{
	float Result = AimOffsetPreviousLayerWeight.IsSet() ? AimOffsetPreviousLayerWeight.GetValue() : GetPreviousLayerWeight();
	NEON_UE_LOG(CharacterOwner, LogNeonHeroVmmData, Verbose, TEXT("AimOffsetPreviousLayerWeight已设置: %s, 结果: %f"), 
		AimOffsetPreviousLayerWeight.IsSet() ? TEXT("是") : TEXT("否"), Result);
	
	return Result;
}

float UVMM_AnimInstance::GetOverlayPreviousLayerWeight() const
{	
	float Result = OverlayPreviousLayerWeight.IsSet() ? OverlayPreviousLayerWeight.GetValue() : GetPreviousLayerWeight();
	NEON_UE_LOG(CharacterOwner, LogNeonHeroVmmData, Verbose, TEXT("OverlayPreviousLayerWeight已设置: %s, 结果: %f"), 
		OverlayPreviousLayerWeight.IsSet() ? TEXT("是") : TEXT("否"), Result);
	
	return Result;
}

float UVMM_AnimInstance::GetPostAOLayerWeight() const
{
	return CachedActiveSkillAimOffset != nullptr ? 1.0f:0.0f;
}

bool UVMM_AnimInstance::IsHoldingGrenade() const
{	
	return HasMonitoredTag(GrenadeTag);
}

#pragma endregion


#pragma region Lower Body Layer
void UVMM_AnimInstance::SetLowerBodyMontage(UAnimMontage* InMontage)
{
	LowerBodyMontage = InMontage;
}

void UVMM_AnimInstance::SetLowerBodyLockMontage(UAnimMontage* InMontage)
{
	LowerBodyLockMontage = InMontage;
}

bool UVMM_AnimInstance::IsLowerBodyLayerMontage(UAnimMontage* InMontage) const
{
	check(InMontage);

	// Each every slot animation track
	for (FSlotAnimationTrack& theSlotTrack : InMontage->SlotAnimTracks)
	{
		// Check the desired slot name is valid
		if (LowerBodySlotData.SlotsName.Contains(theSlotTrack.SlotName))
		{
			return true;
		}
	}

	// Failed
	return false;
}

bool UVMM_AnimInstance::IsLowerBodyLayerMontageSlot(const TArray<FName>& InSlotsName) const
{
	// Each every slot animation track
	for (const FName& theSlotName : InSlotsName)
	{
		// Check the desired slot name is valid
		if (LowerBodySlotData.SlotsName.Contains(theSlotName))
		{
			return true;
		}
	}

	// Failed
	return false;
}

bool UVMM_AnimInstance::IsPlayingLowerBodyMontage(const bool InActiveMontage)
{
	return UVMM_MontageLibrary::GetMontageIsPlaying(this, LowerBodyMontage);
}
#pragma endregion


#pragma region Upper Body Layer
void UVMM_AnimInstance::SetUpperBodyMontage(UAnimMontage* InMontage)
{
	UpperBodyMontage = InMontage;
}

void UVMM_AnimInstance::SetUpperIgnoreBodyMontage(UAnimMontage* InMontage)
{
	UpperIgnoreBodyMontage = InMontage;
}

bool UVMM_AnimInstance::IsUpperBodyLayerMontage(UAnimMontage* InMontage) const
{
	check(InMontage);

	// Each every slot animation track
	for (FSlotAnimationTrack& theSlotTrack : InMontage->SlotAnimTracks)
	{
		// Check the desired slot name is valid
		if (UpperBodySlotData.SlotsName.Contains(theSlotTrack.SlotName))
		{
			return true;
		}
	}

	// Failed
	return false;
}

bool UVMM_AnimInstance::IsUpperBodyLayerMontageSlot(const TArray<FName>& InSlotsName) const
{
	// Each every slot animation track
	for (const FName& theSlotName : InSlotsName)
	{
		// Check the desired slot name is valid
		if (UpperBodySlotData.SlotsName.Contains(theSlotName))
		{
			return true;
		}
	}

	// Failed
	return false;
}

bool UVMM_AnimInstance::IsPlayingUpperBodyMontage(const bool InActiveMontage)
{
	return UVMM_MontageLibrary::GetMontageIsPlaying(this, UpperBodyMontage);
}

bool UVMM_AnimInstance::UseUpperLayer()
{
	if (!IsMoving())
	{
		return false;
	}

	for (const FName& SlotName : UpperBodySlotData.SlotsName)
	{
		if (IsSlotActive(SlotName))
		{
			return true;
		}
	}

	return false;
}

bool UVMM_AnimInstance::UseMovingUpperLayer()
{
	if (!IsMoving())
	{
		return false;
	}

	if (UpperBodySlotData.SlotsName.IsEmpty())
	{
		return true;
	}

	for (const FAnimMontageInstance* MontageInstance : MontageInstances)
	{
		if (!MontageInstance || !MontageInstance->IsValid())
		{
			continue;
		}
		
		for (const FName& SlotName : UpperBodySlotData.SlotsName)
		{
			if (MontageInstance->Montage->IsValidSlot(SlotName))
			{
				return true;
			}
		}
	}
	
	return false;
}

#pragma endregion


#pragma region Whole Body Layer
void UVMM_AnimInstance::SetWholeBodyMontage(UAnimMontage* InMontage)
{
	WholeBodyMontage = InMontage;
}

bool UVMM_AnimInstance::IsWholeBodyLayerMontage(UAnimMontage* InMontage) const
{
	check(InMontage);

	// Each every slot animation track
	for (FSlotAnimationTrack& theSlotTrack : InMontage->SlotAnimTracks)
	{
		// Check the desired slot name is valid
		if (WholeBodySlotData.SlotsName.Contains(theSlotTrack.SlotName))
		{
			return true;
		}
	}

	// Failed
	return false;
}

bool UVMM_AnimInstance::IsWholeBodyLayerMontageSlot(const TArray<FName>& InSlotsName) const
{
	// Each every slot animation track
	for (const FName& theSlotName : InSlotsName)
	{
		// Check the desired slot name is valid
		if (WholeBodySlotData.SlotsName.Contains(theSlotName))
		{
			return true;
		}
	}

	// Failed
	return false;
}

bool UVMM_AnimInstance::IsPlayingWholeBodyMontage(const bool InActiveMontage)
{
	return UVMM_MontageLibrary::GetMontageIsPlaying(this, WholeBodyMontage);
}
#pragma endregion


#pragma region View

UNeonShootWeaponDataAsset* UVMM_AnimInstance::GetActiveWeaponData() const
{
	if (!WeaponStateComponent)
	{
		return nullptr;
	}

	ULyraWeaponInstance* ShootWeaponInstance = WeaponStateComponent->GetActiveEquipItemInstance();
	if (!ShootWeaponInstance)
	{
		return nullptr;
	}

	return Cast<UNeonShootWeaponDataAsset>(ShootWeaponInstance->GetWeaponData());
}

bool UVMM_AnimInstance::ResetAimOffsetToDirection(EAngleDirection AngleDirection)
{
	const FRotator LookingRotation = CharacterOwner->GetLookingRotation();

	FRotator theEyeRotation = (LookingRotation - CharacterOwner->GetActorRotation());
	theEyeRotation.Normalize();

	const float Angle = theEyeRotation.Yaw;
	const float DeltaAngle = UKismetMathLibrary::NormalizedDeltaRotator(FRotator(0.f, AimOffsetBlendInput.X, 0.f), FRotator(0.f, Angle, 0.f)).Yaw;

	if (FMath::IsNearlyZero(DeltaAngle, 1.f) || !GetAimOffset())
	{
		DesiredLookingRotation.Reset();
		DesiredAimOffsetSpeed.Reset();
		return true;
	}

	// Set desired AO speed (TODO: make this configurable)
	DesiredAimOffsetSpeed = 10.f;
	DesiredLookingRotation = UKismetMathLibrary::ComposeRotators(CharacterOwner->GetActorRotation(), FRotator(0.f, Angle, 0.f));

	return false;
}

EInputDirection UVMM_AnimInstance::GetPoseDirection() const
{
	if (!CharacterOwner)
	{
		return EInputDirection::Forward;
	}
	
	const FRotator LookingRotation = CharacterOwner->GetLookingRotation();
	
	// Get character view rotation
	FRotator theEyeRotation = FRotator::ZeroRotator;
	theEyeRotation = (LookingRotation - CharacterOwner->GetActorRotation());
	theEyeRotation.Normalize();
	const FFloatRange InputRange = FFloatRange::Inclusive(theEyeRotation.Yaw, theEyeRotation.Yaw);

	const UAnimSequence* CurrentPose = GetCurrentBasePose();

	if (const UVMM_LocomotionData* CurrentData = GetLocomotionData())
	{
		if (const FPronePoseDirectionData* DirectionData = CurrentData->DynamicBasePosesDirection.Find(CurrentPose))
		{
			for (const auto& [InputDirection, AngleRanges] : DirectionData->PoseDirectionMap)
			{
				for (const FFloatRange& AngleRange : AngleRanges.Angles)
				{
					if (AngleRange.Overlaps(InputRange))
					{
						return InputDirection;
					}
				}
			}
		}
	}

	return EInputDirection::Forward;
}

#pragma endregion


#pragma region Rotation
float UVMM_AnimInstance::GetRotationOffsetAlpha()
{
	// Check the movement is valid
	check(CharacterOwner && CharacterMovementComp);

	// Define the base alpha value
	float theAlpha = 0.f;

	// Check the rotation input state
	if (CharacterMovementComp->IsUpdateRotationIgnored())
	{
		return theAlpha;
	}

	if (CharacterOwner->IsTargetedRotationMode4GameplayTag())
	{
		return theAlpha;
	}

	// Interp max alpha
	const float theSpeed = CharacterMovementComp->Velocity.Size();
	if (CharacterMovementComp->HasPlayerInput() || theSpeed > 0.f)
	{
		theAlpha = FMath::GetMappedRangeValueClamped(FVector2D(0.f, 100.f), FVector2D(0.f, 1.f), theSpeed);
	}

	if (CharacterMovementComp->LastRootMotionRotation.IsSet())
	{
		theAlpha = 0.f;
	}

	// Calculate the animation source weight
	if (GetLocomotionData())
	{
		const float theAnimAlpha = GetLocomotionData()->GetRotationOffsetAlpha(GetCurrentGait());
		theAlpha *= theAnimAlpha;
	}

	// Return the result
	return theAlpha;
}

void UVMM_AnimInstance::CalculateRotationOffset(const float& InDeltaSeconds)
{
	// Calculate the rotation offset alpha
	const float theDesiredAlpha = GetRotationOffsetAlpha();

	// Interp the alpha
	if (theDesiredAlpha >= RotationOffsetAlpha)
	{
		RotationOffsetAlpha = FMath::FInterpTo(RotationOffsetAlpha, theDesiredAlpha, InDeltaSeconds, 5.f);
	}
	else
	{
		RotationOffsetAlpha = FMath::FInterpConstantTo(RotationOffsetAlpha, theDesiredAlpha, InDeltaSeconds, 5.f);
	}

#if 1
	// Check the alpha is valid
	if (!FAnimWeight::IsRelevant(RotationOffsetAlpha))
	{
		RotationOffset = FVector2D::ZeroVector;
		return;
	}
#endif

	// Define the desired rotation offset
	FVector2D theDesiredRotationOffset = RotationOffset;

	// Get character view rotation
	FRotator theCharacterEyeRotation = (CharacterOwner->GetLookingRotation() - CharacterOwner->GetActorRotation());
	theCharacterEyeRotation.Normalize();

	// Get the input rotation
	const FRotator theInputRotation = CharacterMovementComp->GetAdjustMovementRotation();

	// Calculate the input rotation angle
	theCharacterEyeRotation = (FQuat(theInputRotation) * FQuat(theCharacterEyeRotation)).Rotator();

	// Calculate the yaw angle offset in two frame
	const float theYawDeltaSinceLastUpdate = CharacterOwner->GetActorRotation().Yaw - LastCharacterRotation.Yaw;
	const float theAbstheYawDeltaSinceLastUpdate = FMath::Abs(theYawDeltaSinceLastUpdate);
	LastCharacterRotation = CharacterOwner->GetActorRotation();

	// Check the circle angle weight
	if (theAbstheYawDeltaSinceLastUpdate <= KINDA_SMALL_NUMBER)
	{
		theDesiredRotationOffset.X = 0.f;
	}
	else if (theAbstheYawDeltaSinceLastUpdate > FMath::Abs(theCharacterEyeRotation.Yaw))
	{
		theDesiredRotationOffset.X = theYawDeltaSinceLastUpdate * 2.5f;
	}
	else if (theAbstheYawDeltaSinceLastUpdate <= 0.5f)
	{
		theDesiredRotationOffset.X = theYawDeltaSinceLastUpdate;
	}
	else
	{
		theDesiredRotationOffset.X = theCharacterEyeRotation.Yaw;
	}

	// Clamp the rotation offset
	theDesiredRotationOffset.X = FMath::Clamp(theDesiredRotationOffset.X, RotationYawOffsetRange.X, RotationYawOffsetRange.Y);

	// Get the movement cardinal direction type
	const ECardinalDirection& theCardinalDirection = CharacterMovementComp->GetAdjustMovementCardinalDirection();

	// Calculate the rotation direction
	switch (theCardinalDirection)
	{
	case ECardinalDirection::Left:
		theDesiredRotationOffset.X *= (theDesiredRotationOffset.X > 0.f ? -0.5f : -0.25f);
		break;

	case ECardinalDirection::Right:
		theDesiredRotationOffset.X *= (theDesiredRotationOffset.X >= 0.f ? 0.1f : 0.5f);
		break;

	case ECardinalDirection::Backward:
		theDesiredRotationOffset.X *= -1.f;
		break;
	}

	// Define the abs value
	const float pA = FMath::Abs(RotationOffset.X);
	const float pB = FMath::Abs(theDesiredRotationOffset.X);

	// Clamp the circle angle
	theDesiredRotationOffset.X = pB <= 0.1f ? 0.f : theDesiredRotationOffset.X;

	// Smooth very low value
	const float theTolerance = 10.f;
	if (false/*pB < pA && ((pA < theTolerance && pB < theTolerance) || (pA > theTolerance && pB < theTolerance))*/)
	{
		RotationOffset.X = FMath::FInterpTo(RotationOffset.X, theDesiredRotationOffset.X, InDeltaSeconds, 5.f);
	}
	else
	{
		//RotationOffset.X = theDesiredRotationOffset.X;
		const float theInterpSpeed = FMath::Abs(theDesiredRotationOffset.X) >= FMath::Abs(RotationOffset.X) ? 8.f : 2.5f;
		RotationOffset.X = FMath::FInterpTo(RotationOffset.X, theDesiredRotationOffset.X, InDeltaSeconds, theInterpSpeed);
	}

#if 0
	FString theDebugString = FString::Printf(TEXT("AnimInstance, Eye: %f, LastUpdate; %f, Offset: %f")
		, theCharacterEyeRotation.Yaw, theYawDeltaSinceLastUpdate, RotationOffset.X);
	UKismetSystemLibrary::PrintString(this, theDebugString, true, true, FLinearColor::Green, 0.f);
#endif
}

void UVMM_AnimInstance::SimulateRootMotion(float DeltaSeconds, const FTransform& LocalRootMotionTransform)
{
	if (!CharacterMovementComp)
	{
		return;
	}

	if (true)
	{
		CharacterMovementComp->SimulateRootMotion(DeltaSeconds, LocalRootMotionTransform);
		return;
	}

	// Convert Local Space Root Motion to world space. Do it right before used by physics to make sure we use up to date transforms, as translation is relative to rotation.
	const FTransform WorldSpaceRootMotionTransform = CharacterMovementComp->ConvertLocalRootMotionToWorld(LocalRootMotionTransform, DeltaSeconds);

	// Compute root motion velocity to be used by physics
	const FVector AnimRootMotionVelocity = CharacterMovementComp->CalcAnimRootMotionVelocity(WorldSpaceRootMotionTransform.GetTranslation(), DeltaSeconds, CharacterMovementComp->Velocity);
	const FVector NewVelocity = CharacterMovementComp->ConstrainAnimRootMotionVelocity(AnimRootMotionVelocity, CharacterMovementComp->Velocity);

	const float ScaleValue = NewVelocity.Size() / CharacterMovementComp->GetMaxSpeed();

	CharacterMovementComp->AddInputVector(NewVelocity.GetSafeNormal());

	// Apply Root Motion rotation after movement is complete.
	const FQuat RootMotionRotationQuat = WorldSpaceRootMotionTransform.GetRotation();
	if (!RootMotionRotationQuat.IsIdentity())
	{
		//const FQuat NewActorRotationQuat = RootMotionRotationQuat * UpdatedComponent->GetComponentQuat();
		//MoveUpdatedComponent(FVector::ZeroVector, NewActorRotationQuat, true);
	}
}
#pragma endregion


#pragma region Overlay
const FWeaponOverlayPoseData* UVMM_AnimInstance::GetOverlayPoseData() const
{
	const UAnimSequence* BasePose = GetBasePose();
	
	// 如果当前BasePose有对应的动态BasePose，就用动态BasePose来查找OverlayPose
	if (const UAnimSequence* DynamicBasePose = DynamicOverlayBasePoses.FindRef(BasePose))
	{
		NEON_UE_LOG(CharacterOwner, LogNeonHeroVmmData, Verbose, TEXT("找到动态BasePose映射: %s -> %s"), 
			*GetNameSafe(BasePose)
			, *GetNameSafe(DynamicBasePose));
		BasePose = DynamicBasePose;
	}
	
	const FWeaponOverlayPoseData* Result = OverlayPoses.Find(BasePose);
	NEON_UE_LOG(CharacterOwner, LogNeonHeroVmmData, Verbose, TEXT("BasePose: %s, 查找OverlayPoseData结果: %s"), 
		*GetNameSafe(BasePose)
		, Result ? TEXT("成功") : TEXT("失败"));
	
	return Result;
}

bool UVMM_AnimInstance::IsEnableOverlayPose() const
{
	const auto bEnabled = bEnableOverlayPose // 武器DA启用了bEnableOverlayPose
		&& GetOverlayPose() != nullptr; // 武器DA配置了OverlayPose

	return bEnabled;
}

UBlendSpace* UVMM_AnimInstance::GetOverlayAimOffset() const
{
	UBlendSpace* NewDynamicAimOffset = GetDynamicAimOffset(GetLocomotionData(), DefaultDynamicAimOffsetSlotName);
	if (NewDynamicAimOffset)
	{
		NEON_UE_LOG(CharacterOwner, LogNeonHeroVmmData, Verbose, TEXT("使用动态AimOffset: %s"), 
			*NewDynamicAimOffset->GetName());
		return NewDynamicAimOffset;
	}

	// 优先级：技能AO > OverlayPose AO
	if (CachedActiveSkillAimOffset)
	{
		NEON_UE_LOG(CharacterOwner, LogNeonHeroVmmData, Verbose, TEXT("使用技能AimOffset: %s"), 
			*GetNameSafe(CachedActiveSkillAimOffset));
		return CachedActiveSkillAimOffset;
	}

	if (auto* Data = OverlayPoses.Find(GetBasePose()))
	{
		NEON_UE_LOG(CharacterOwner, LogNeonHeroVmmData, Verbose, TEXT("BasePose: %s, 使用OverlayPose的AimOffset: %s"), 
			*GetNameSafe(GetBasePose())
			, *GetNameSafe(Data->AimOffset));
		return Data->AimOffset;
	}
	
	NEON_UE_LOG(CharacterOwner, LogNeonHeroVmmData, Verbose, TEXT("未找到OverlayAimOffset, BasePose: %s"), 
		*GetNameSafe(GetBasePose()));
	
	return nullptr;
}

const FName UVMM_AnimInstance::GetPreivousOverlayPoseMaskName() const
{
	if (auto* Data = OverlayPoses.Find(GetPreviousBasePose()))
	{
		return Data->BlendMaskName;
	}
	return TEXT("OverlayPose_Rlx");
}

const float UVMM_AnimInstance::GetPreivousOverlayPoseCopyMotionWeight() const
{
	if (auto* Data = OverlayPoses.Find(GetPreviousBasePose()))
	{
		return Data->BlendMaskName == TEXT("OverlayPose_Hand");
	}
	return 0.f;
}

const FWeaponOverlayPoseData& UVMM_AnimInstance::GetFutureOverlayPoseData() const
{
	if (auto* Data = OverlayPoses.Find(GetFutureBasePose()))
	{
		NEON_UE_LOG(CharacterOwner, LogNeonHeroVmmData, Verbose, TEXT("FutureBasePose: %s, 找到OverlayPoseData, OverlayPose: %s, AimOffset: %s"), 
			*GetNameSafe(GetFutureBasePose())
			, *GetNameSafe(Data->OverlayPose)
			, *GetNameSafe(Data->AimOffset));
		return *Data;
	}
	
	NEON_UE_LOG(CharacterOwner, LogNeonHeroVmmData, Verbose, TEXT("FutureBasePose: %s, 使用默认OverlayPoseData"), 
		*GetNameSafe(GetFutureBasePose()));
	
	return DefaultOverlayPoseData;
}

const FWeaponOverlayPoseData& UVMM_AnimInstance::GetPreviousOverlayPoseData() const
{
	if (auto* Data = OverlayPoses.Find(GetPreviousBasePose()))
	{
		NEON_UE_LOG(CharacterOwner, LogNeonHeroVmmData, Verbose, TEXT("PreviousBasePose: %s, 找到OverlayPoseData, OverlayPose: %s, AimOffset: %s"), 
			*GetNameSafe(GetPreviousBasePose())
			, *GetNameSafe(Data->OverlayPose)
			, *GetNameSafe(Data->AimOffset));
		return *Data;
	}
	
	NEON_UE_LOG(CharacterOwner, LogNeonHeroVmmData, Verbose, TEXT("PreviousBasePose: %s, 使用默认OverlayPoseData"), 
		*GetNameSafe(GetPreviousBasePose()));
	
	return DefaultOverlayPoseData;
}

FVector UVMM_AnimInstance::GetFutureOverlayPoseOffset() const
{
	if (auto* Data = OverlayPoses.Find(GetFutureBasePose()))
	{
		return Data->TranslationOffset + UKismetMathLibrary::VLerp(FVector::ZeroVector, Data->HipTranslationOffset, HipStateWeight);
	}
	return DefaultOverlayPoseData.TranslationOffset;
}

FVector UVMM_AnimInstance::GetPreviousOverlayPoseOffset() const
{
	if (auto* Data = OverlayPoses.Find(GetPreviousBasePose()))
	{
		return Data->TranslationOffset + UKismetMathLibrary::VLerp(FVector::ZeroVector, Data->HipTranslationOffset, HipStateWeight);
	}
	return DefaultOverlayPoseData.TranslationOffset;
}

void UVMM_AnimInstance::UpdateOverlayPose(const float InDeltaSeconds)
{
	// 这里主要控制的是OverlayPose的源头，需要保证满足允许开启条件和OverlayPose有效时才启用
	if (IsEnableOverlayPose())
	{
		if (GetCurveValue(OverlayPoseWeightName, OverlayPoseWeight))
		{
			NEON_UE_LOG(CharacterOwner, LogNeonVMM, Verbose, TEXT("%llu, %hs, Role: %s, OverlayPoseWeightName： %s, OverlayPoseWeight: %f, IsEnableOverlayPose: %s"), 
			   GFrameCounter,
			   __FUNCTION__,
			   *UVMM_Library::GetRoleName(TryGetPawnOwner()),
			   *UKismetStringLibrary::Conv_NameToString(OverlayPoseWeightName),
			   OverlayPoseWeight,
			   *UKismetStringLibrary::Conv_BoolToString(IsEnableOverlayPose()));
		}
	}
	else
	{
		OverlayPoseWeight = 0.f;
	}
	
}

void UVMM_AnimInstance::SetOverlayPreviousLayerWeight(float Weight)
{
	NEON_UE_LOG(CharacterOwner, LogNeonHeroVmmData, Verbose, TEXT("设置OverlayPreviousLayerWeight: %f, AimOffsetPreviousLayerWeight: %f"), 
		Weight
		, Weight);
	
	OverlayPreviousLayerWeight = Weight;
	AimOffsetPreviousLayerWeight = Weight;
}

void UVMM_AnimInstance::StartOverlayPreviousLayerWeight()
{
	++bUpdateLayerWeight;
	NEON_UE_LOG(CharacterOwner, LogNeonHeroVmmData, Verbose, TEXT("开始更新LayerWeight, 计数: %d"), 
	bUpdateLayerWeight);
}

void UVMM_AnimInstance::ClearOverlayPreviousLayerWeight()
{
	--bUpdateLayerWeight;
	NEON_UE_LOG(CharacterOwner, LogNeonHeroVmmData, Verbose, TEXT("清除OverlayPreviousLayerWeight, 计数: %d"), 
	bUpdateLayerWeight);

	// ===== 添加AnimLayerWeight调用栈跟踪日志 =====
	NEON_UE_LOG(CharacterOwner, LogNeonHeroVmmAnimLayer, Verbose, TEXT("[动画层权重追踪] ClearOverlayPreviousLayerWeight - 准备调用LerpAnimLayerWeight(1.f), 重置到满权重"));
	// ===== 添加AnimLayerWeight调用栈跟踪日志结束 =====
	
	LerpAnimLayerWeight(1.f);
	// OverlayPreviousLayerWeight.Reset();
	// AimOffsetPreviousLayerWeight.Reset();
}

FPoseSnapshot& UVMM_AnimInstance::SnapshotFinalRagdollPose()
{
	// Save a snapshot of the current ragdoll pose for use in animation graph to blend out of the ragdoll.

	SnapshotPose(RagdollPose);

	return RagdollPose;
}

const FName UVMM_AnimInstance::GetOverlayPoseMaskName() const
{
	if (auto* Data = GetOverlayPoseData())
	{
		NEON_UE_LOG(CharacterOwner, LogNeonHeroVmmData, Verbose, TEXT("混合遮罩名称: %s"), 
			*Data->BlendMaskName.ToString());
		return Data->BlendMaskName;
	}
	
	NEON_UE_LOG(CharacterOwner, LogNeonHeroVmmData, Verbose, TEXT("未找到OverlayPoseData, 返回NAME_None"));
	
	return NAME_None;
}

const UAnimSequence* UVMM_AnimInstance::GetOverlayPose() const
{
	if (auto* Data = GetOverlayPoseData())
	{
		NEON_UE_LOG(CharacterOwner, LogNeonHeroVmmData, Verbose, TEXT("找到OverlayPose: %s"), 
			*GetNameSafe(Data->OverlayPose));
		return Data->OverlayPose;
	}
	
	NEON_UE_LOG(CharacterOwner, LogNeonHeroVmmData, Verbose, TEXT("未找到OverlayPose"));
	
	return nullptr;
}
#pragma endregion

#pragma region Montage Interrupt

void UVMM_AnimInstance::InitializeMontageInterruptDataAsset()
{
	// 如果已经配置了，直接使用
	if (MontageInterruptDataAsset)
	{
		return;
	}

	// 在继承链中查找父类的配置
		if (UClass* CurrentClass = GetClass())
		{
			UClass* ParentClass = CurrentClass->GetSuperClass();
			while (ParentClass && ParentClass != UAnimInstance::StaticClass())
			{
			if (const UVMM_AnimInstance* ParentCDO = Cast<UVMM_AnimInstance>(ParentClass->GetDefaultObject()))
				{
					if (ParentCDO->MontageInterruptDataAsset)
					{
					// 从父类继承配置
					MontageInterruptDataAsset = ParentCDO->MontageInterruptDataAsset;
					return;
					}
				}
				ParentClass = ParentClass->GetSuperClass();
			}
		}
}

void UVMM_AnimInstance::StopAllMontagesByGroupName(FName InGroupName, const FMontageBlendSettings& BlendOutSettings, const UAnimMontage* NewMontage)
{
	if (!CharacterOwner)
	{
		NEON_UE_LOG(CharacterOwner, LogNeonVMM, Error, TEXT("退出原因：角色实例无效"));
		return;
	}
	
	// 没有配置数据资产或新蒙太奇时使用原版逻辑
	if (!MontageInterruptDataAsset || !NewMontage)
	{
		Super::StopAllMontagesByGroupName(InGroupName, BlendOutSettings);
		return;
	}

	// 获取新蒙太奇的插槽信息
	TArray<FName> NewMontageSlots;
	if (NewMontage)
	{
		for (const FSlotAnimationTrack& Track : NewMontage->SlotAnimTracks)
		{
			NewMontageSlots.AddUnique(Track.SlotName);
		}
	}
	// 遍历所有正在播放的蒙太奇实例，应用自定义打断规则
	for (int32 InstanceIndex = MontageInstances.Num() - 1; InstanceIndex >= 0; InstanceIndex--)
	{
		FAnimMontageInstance* MontageInstance = MontageInstances[InstanceIndex];
		if (!MontageInstance || !MontageInstance->Montage)
		{
			continue;
		}

		UAnimMontage* ExistingMontage = MontageInstance->Montage;
		FName ExistingGroupName = ExistingMontage->GetGroupName();
		TArray<FName> ExistingMontageSlots;
		if (ExistingMontage)
		{
			for (const FSlotAnimationTrack& Track : ExistingMontage->SlotAnimTracks)
			{
				//遍历所有的当前的蒙太奇的插槽名称并不重复添加到总插槽数组ExistingMontageSlots中
				ExistingMontageSlots.AddUnique(Track.SlotName);
			}
		}

		// 核心打断逻辑：优先检查自定义规则，无规则时使用默认行为
		bool bHasCustomRule = false;
		bool bShouldInterrupt = false;
		// 检查所有插槽组合的自定义规则
		for (const FName& NewSlot : NewMontageSlots)
		{
			for (const FName& ExistingSlot : ExistingMontageSlots)
			{
				if (MontageInterruptDataAsset->HasCustomRule(NewSlot, ExistingSlot))
				{
					bHasCustomRule = true;
					bShouldInterrupt = MontageInterruptDataAsset->ShouldSlotInterrupt(NewSlot, ExistingSlot);
					break;
				}
			}
			if (bHasCustomRule)
			{
				break;
			}
		}
		// 只有没有自定义规则时才走默认规则
		if (!bHasCustomRule)
		{
			if (ExistingGroupName == InGroupName)
			{
				bShouldInterrupt = true;
			}
			else
			{
				bShouldInterrupt = false;
			}
		}
		// 执行打断决策
		if (bShouldInterrupt)
		{
			NEON_UE_LOG(CharacterOwner, LogNeonVMM, Verbose, TEXT("[MontageInterrupt] Stopping montage: %s"), *GetNameSafe(ExistingMontage));
			MontageInstance->Stop(BlendOutSettings, true);
			// 安全检查，防止AnimInstance已反初始化时继续后续逻辑
			if (!IsInitialized())
			{
				NEON_UE_LOG(CharacterOwner, LogNeonVMM, Warning, TEXT("[MontageInterrupt] AnimInstance is no longer initialized, returning early"));
				return;
			}
		}
		else
		{
		// 	NEON_UE_LOG(CharacterOwner, LogNeonVMM, Verbose, TEXT("[MontageInterrupt] Keeping montage: %s"), *GetNameSafe(ExistingMontage));
	}
	}
}

float UVMM_AnimInstance::GetEffectiveSlotWeight(FName InSlotName) const
{
	if (!MontageInterruptDataAsset)
	{
		return 1.0f;
	}

	float TotalOverrideWeight = 0.0f;
	for (const FAnimMontageInstance* MontageInstance : MontageInstances)
	{
		if (!MontageInstance || !MontageInstance->Montage || !MontageInstance->IsPlaying())
		{
			continue;
		}
		
		TArray<FName> PlayingSlots;
		for (const FSlotAnimationTrack& Track : MontageInstance->Montage->SlotAnimTracks)
		{
			PlayingSlots.AddUnique(Track.SlotName);
		}

		for (const FName& PlayingSlot : PlayingSlots)
		{
			if (PlayingSlot == InSlotName)
			{
				continue;
			}
			
			if (MontageInterruptDataAsset->ShouldSlotInterrupt(PlayingSlot, InSlotName))
			{
				// 使用蒙太奇实例的权重，而不是用 GetSlotNodeGlobalWeight() 返回 AnimGraph 中 Slot 节点的全局权重
				TotalOverrideWeight += MontageInstance->GetWeight();
				if (TotalOverrideWeight >= 1.0f)
				{
					return 0.0f;
				}
				break;
			}
		}
	}
	return FMath::Clamp(1.0f - TotalOverrideWeight, 0.0f, 1.0f);
}

#pragma endregion

#pragma region Locomotion

void UVMM_AnimInstance::CaculateMovingAccumulateTime(float InDeltaTime)
{
	if (bAllowCaculateMovingTime)
	{
		MovingAccumulateTime += InDeltaTime;
	}
}

void UVMM_AnimInstance::SetMovingAccumulateTime(float InTime)
{
	MovingAccumulateTime = InTime; 
}

void UVMM_AnimInstance::SetAllowCaculateMovingTime(bool InValue)
{
	bAllowCaculateMovingTime = InValue;
}

void UVMM_AnimInstance::SetMovementGaitMode(const FGameplayTag& InGaitMode)
{
	CacheMovementGaitMode = InGaitMode;
}

void UVMM_AnimInstance::SetLocomotionStatus(ELocomotionStatus InStatus)
{
	LocomotionStatus = InStatus;
}

// void UAnimNotifyState_UpdateAimOffsetWeight::NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
// 	float TotalDuration, const FAnimNotifyEventReference& EventReference)
// {
// 	if (!MeshComp)
// 	{
// 		return;
// 	}
// 	
// 	if (auto* AnimInstance = Cast<UVMM_AnimInstance>(MeshComp->GetAnimInstance()))
// 	{
// 		AnimInstance->SetIgnoreSmoothAimOffset(true);
// 	}
// }
//
// void UAnimNotifyState_UpdateAimOffsetWeight::NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
// 	const FAnimNotifyEventReference& EventReference)
// {
// 	if (!MeshComp)
// 	{
// 		return;
// 	}
// 	
// 	if (auto* AnimInstance = Cast<UVMM_AnimInstance>(MeshComp->GetAnimInstance()))
// 	{
// 		AnimInstance->SetIgnoreSmoothAimOffset(true);
// 	}
// }

void UVMM_AnimInstance::PredictSnapshotPose(FPoseSnapshot& Snapshot, const USkeletalMeshComponent* SkeletalMeshComponent, const FRotator NewRootRotation)
{
	const USkeletalMesh* SkelMesh = SkeletalMeshComponent ? SkeletalMeshComponent->GetSkeletalMeshAsset() : nullptr;
	if (!SkelMesh)
	{
		return;
	}
	const TArray<FTransform>& ComponentSpaceTMs = SkeletalMeshComponent->GetComponentSpaceTransforms();
	const FReferenceSkeleton& RefSkeleton = SkelMesh->GetRefSkeleton();
	const TArray<FTransform>& RefPoseSpaceBaseTMs = RefSkeleton.GetRefBonePose();

	Snapshot.SkeletalMeshName = SkelMesh->GetFName();

	const int32 NumSpaceBases = ComponentSpaceTMs.Num();
	Snapshot.LocalTransforms.Reset(NumSpaceBases);
	Snapshot.LocalTransforms.AddUninitialized(NumSpaceBases);
	Snapshot.BoneNames.Reset(NumSpaceBases);
	Snapshot.BoneNames.AddUninitialized(NumSpaceBases);

	//Set root bone which is always evaluated.
	Snapshot.LocalTransforms[0] = ComponentSpaceTMs[0];
	Snapshot.BoneNames[0] = RefSkeleton.GetBoneName(0);

	int32 CurrentRequiredBone = 1;
	for (int32 ComponentSpaceIdx = 1; ComponentSpaceIdx < NumSpaceBases; ++ComponentSpaceIdx)
	{
		Snapshot.BoneNames[ComponentSpaceIdx] = RefSkeleton.GetBoneName(ComponentSpaceIdx);

		const bool bBoneHasEvaluated = SkeletalMeshComponent->FillComponentSpaceTransformsRequiredBones.IsValidIndex(CurrentRequiredBone) && ComponentSpaceIdx == SkeletalMeshComponent->FillComponentSpaceTransformsRequiredBones[CurrentRequiredBone];
		const int32 ParentIndex = RefSkeleton.GetParentIndex(ComponentSpaceIdx);
		ensureMsgf(ParentIndex != INDEX_NONE, TEXT("Getting an invalid parent bone for bone %d, but this should not be possible since this is not the root bone!"), ComponentSpaceIdx);

		FTransform ParentTransform = ComponentSpaceTMs[ParentIndex];
		if (ParentIndex == 0)
		{
			ParentTransform.SetRotation(NewRootRotation.Quaternion() * ParentTransform.GetRotation());
		}

		const FTransform& ChildTransform = ComponentSpaceTMs[ComponentSpaceIdx];
		Snapshot.LocalTransforms[ComponentSpaceIdx] = bBoneHasEvaluated ? ChildTransform.GetRelativeTransform(ParentTransform) : RefPoseSpaceBaseTMs[ComponentSpaceIdx];

		if (bBoneHasEvaluated)
		{
			CurrentRequiredBone++;
		}
	}

	Snapshot.bIsValid = true;
}

float UVMM_AnimInstance::GetStrideWarpingAlpha() const
{
	return StrideWarpingAlpha;
}

void UVMM_AnimInstance::CalculateStrideWarping(const float InDeltaSeconds)
{
	float StrideWarpingAlphaCurveValue = 0.f;
	if (GetCurveValue(StrideWarpingAlphaName, StrideWarpingAlphaCurveValue))
	{
		StrideWarpingAlpha = StrideWarpingAlphaCurveValue;
	}
}

float UVMM_AnimInstance::GetFootIKAlpha() const
{
	return FootIKAlpha;
}

void UVMM_AnimInstance::EvaluateFootIKState()
{
	bool bEnabled = CharacterMovementComp && CharacterMovementComp->IsMovingOnGround();
	
	// 当前仅站立和蹲伏使用IK
	if (bEnabled && CharacterOwner)
	{
		bEnabled = CharacterOwner->GetCurrentStanceGameplayTag() == UNeonGameplayGlobalGameSetting::GetLocomotionStanceStand()
		|| CharacterOwner->GetCurrentStanceGameplayTag() == UNeonGameplayGlobalGameSetting::GetLocomotionStanceCrouch();
	}
	
	// Get FootIKAlpha from curve
	if (GetCurveValueWithDefault(FootIKAlphaName, 0.f, FootIKAlpha))
	{
		// If FootIKAlpha is not full weight, then disable FootIK
		if (bEnabled && !FAnimWeight::IsFullWeight(FootIKAlpha))
		{
			bEnabled = false;
		}
	}
	
	bEnableFootPinning = bEnabled;
	bEnableFootSlopeWarping = bEnabled;
}

void UVMM_AnimInstance::CalculateFootIK(const float InDeltaSeconds)
{
	if (!CharacterMovementComp)
	{
		return;
	}
	
	EvaluateFootIKState();
	FloorNormal = CharacterMovementComp->CurrentFloor.HitResult.ImpactNormal;

	//float FootIKAlphaCurveValue = 0.f;
	// 	if (GetCurveValue(FootIKAlphaName, FootIKAlphaCurveValue))
	// 	{
	// 		FootIKAlpha = FootIKAlphaCurveValue;
	// 	}
}

float UVMM_AnimInstance::GetSlopeOffsetAlpha() const
{
	return SlopeOffsetAlpha;
}

void UVMM_AnimInstance::CalculateSlopeOffset(const float InDeltaSeconds)
{
	float SlopeOffsetAlphaCurveValue = 0.f;
	if (GetCurveValue(SlopeOffsetAlphaName, SlopeOffsetAlphaCurveValue))
	{
		SlopeOffsetAlpha = SlopeOffsetAlphaCurveValue;
	}
		
	// 根据当前的移动速度计算出坡度的衰减比例
	if (const FRichCurve* SlopeCurve = SlopeRatioCurve.GetRichCurveConst())
	{
		if (SlopeCurve->HasAnyData())
		{
			const float Speed2D = CharacterMovementComp->Velocity.Size2D();
			const float TargetRatio = SlopeCurve->Eval(Speed2D);
			CurrentSlopeRatio = FMath::FInterpTo(CurrentSlopeRatio, TargetRatio, InDeltaSeconds, SlopeRatioSmoothSpeed);
			SlopeOffsetAlpha *= CurrentSlopeRatio;
		}
	}
}

float UVMM_AnimInstance::GetDynamicIdlePlayRate() const
{
	return DynamicIdlePlayRate;
}

void UVMM_AnimInstance::CalculateViewRotation(const float InDeltaSeconds, bool bForceUpdate)
{
}
#pragma endregion

#pragma region Helper Functions
FTransform UVMM_AnimInstance::GetBoneTransformFromAnim(const UAnimSequenceBase* Animation, float Time, FName BoneName)
{
	// 1. 安全检查
	if (!Animation || BoneName.IsNone())
	{
		return FTransform::Identity;
	}

	// 2. 获取当前的骨骼容器 (BoneContainer)
	const FBoneContainer& BoneContainer = GetRequiredBones();
    
	// 3. 准备 Pose 容器
	FCompactPose OutPose;
	OutPose.SetBoneContainer(&BoneContainer);
    
	FBlendedCurve OutCurve;
	OutCurve.InitFrom(BoneContainer);
    
	UE::Anim::FStackAttributeContainer Attributes;
	FAnimationPoseData PoseData(OutPose, OutCurve, Attributes);

	// 4. 设置提取上下文 (ExtractContext)
	FAnimExtractContext ExtractContext;
	ExtractContext.CurrentTime = Time;
	// 如果需要更精确，可以开启这些：
	// ExtractContext.bExtractRootMotion = false;

	// 5. 从动画中提取 Local Space Pose
	Animation->GetAnimationPose(PoseData, ExtractContext);

	// 6. 将 Local Space 转换为 Component Space
	FCSPose<FCompactPose> CSPose;
	CSPose.InitPose(OutPose);

	// 7. 获取骨骼索引并提取 Transform
	// 先通过名称找到骨骼在 Skeleton 中的 ID，再转为 CompactPoseIndex
	int32 MeshIndex = BoneContainer.GetReferenceSkeleton().FindBoneIndex(BoneName);
	FCompactPoseBoneIndex CompactIndex = BoneContainer.GetCompactPoseIndexFromSkeletonIndex(MeshIndex);

	if (CompactIndex.IsValid())
	{
		return CSPose.GetComponentSpaceTransform(CompactIndex);
	}

	return FTransform::Identity;
	// USkeleton* Skeleton = Animation->GetSkeleton(); //WeaponData->PreviewSkeletalMesh->GetSkeleton();
	// const FReferenceSkeleton& RefSkel =
	// 	Skeleton->GetReferenceSkeleton();
	// TArray<FBoneIndexType> RequiredBones;
	// RequiredBones.Reserve(RefSkel.GetNum());
	//
	// for (int32 i = 0; i < RefSkel.GetNum(); ++i)
	// {
	// 	RequiredBones.Add(i);
	// }
	// FBoneContainer TempBoneContainer(
	// 	RequiredBones,
	// 	FCurveEvaluationOption(false),
	// 	*Skeleton
	// );
	// int32 SI_Hand_R = RefSkel.FindBoneIndex(Overlay_Hand_R_BoneName);
	// FAnimExtractContext ExtractContext(0.f, false);
	// FTransform AimRightHandTransform = FTransform::Identity;
	//
	// FCompactPose BasePose;
	// BasePose.SetBoneContainer(&TempBoneContainer);
	// FBlendedCurve Curve;
	// UE::Anim::FStackAttributeContainer Attributes;
	// FAnimationPoseData PoseData(BasePose, Curve, Attributes);
	// BaseAnimKey->GetAnimationPose(PoseData, ExtractContext);
	// FCSPose<FCompactPose> CSPose;
	// CSPose.InitPose(BasePose);
	// FCompactPoseBoneIndex CI_Hand_R = TempBoneContainer.GetCompactPoseIndexFromSkeletonIndex(BoneName);
	// if (CI_Hand_R.IsValid())
	// {
	// 	AimRightHandTransform = CSPose.GetComponentSpaceTransform(CI_Hand_R);
	// }
}

UVMM_GameplayAbility_Locomotion* UVMM_AnimInstance::GetLocomotionAbility()
{
	// 如果缓存有效，直接返回
	if (CachedLocomotionAbility.IsValid())
	{
		return CachedLocomotionAbility.Get();
	}

	if (!CharacterOwner) return nullptr;
	UAbilitySystemComponent* ASC = CharacterOwner->GetAbilitySystemComponent();
	if (!ASC) return nullptr;

	// 遍历可激活技能规范
	for (const FGameplayAbilitySpec& Spec : ASC->GetActivatableAbilities())
	{
		// 直接根据类进行判断
		if (Spec.Ability && Spec.Ability->IsA(UVMM_GameplayAbility_Locomotion::StaticClass()))
		{
			CachedLocomotionAbility = Cast<UVMM_GameplayAbility_Locomotion>(Spec.GetPrimaryInstance());
			return CachedLocomotionAbility.Get();
		}
	}
	return nullptr;
}

UAnimMontage* UVMM_AnimInstance::GetLocomotionMontage()
{
	if (!GetLocomotionAbility())
	{
		return nullptr;
	}
	return  GetLocomotionAbility()->GetLocomotionMontage();

}
#pragma endregion
