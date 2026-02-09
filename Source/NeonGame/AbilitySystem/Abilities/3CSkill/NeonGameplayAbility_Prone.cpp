#include "NeonGameplayAbility_Prone.h"

#include "AbilitySystem/Abilities/Tasks/NeonAbilityTask_PlayMontageWaitForEvent.h"
#include "Abilities/Tasks/AbilityTask_PlayMontageAndWait.h"
#include "AbilitySystem/Abilities/LyraGameplayAbility.h"
#include "Character/LyraCharacter.h"
#include "GameplayTagContainer.h"
#include "RootMotion/VMM_Library.h"
#include "Kismet/KismetMathLibrary.h"
#include "Character/LyraCharacterMovementComponent.h"
#include "Character/LyraHealthComponent.h"
#include "Character/NeonCharacterDefines.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/CapsuleComponent.h"
#include "Tools/NeonGameplayGlobalGameSetting.h"
#include "AbilitySystem/LyraAbilitySystemComponent.h"
#include "RootMotion/VMM_AnimInstance.h"
#include "AbilitySystem/TargetData/NeonGameplayAbilityTargetData_Prone.h"
#include "AbilitySystem/TargetData/NeonGameplayAbilityTargetData_Input.h"
#include "Engine/World.h"
#include "RootMotion/VMM_MontageLibrary.h"
#include "Tools/NeonBlueprintFunctionLibrary.h"
#include "VisualLogger/VisualLogger.h"
#include "LyraLogChannels.h"
#include "Tools/NeonLogSetting.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(NeonGameplayAbility_Prone)


UNeonGameplayAbility_Prone::UNeonGameplayAbility_Prone(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::LocalPredicted;
}

void UNeonGameplayAbility_Prone::StartTick()
{
	FTimerManagerTimerParameters TimerManagerTimerParameters;
	TimerManagerTimerParameters.bLoop = true;
	TimerManagerTimerParameters.bMaxOncePerFrame = true;
	TimerManagerTimerParameters.FirstDelay = -1.f;

	GetWorld()->GetTimerManager().SetTimer(TimerHandle, [this]
		{
			OnTick(FApp::GetDeltaTime());
		}, 0.001f, TimerManagerTimerParameters);
}

bool UNeonGameplayAbility_Prone::CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayTagContainer* SourceTags, const FGameplayTagContainer* TargetTags, FGameplayTagContainer* OptionalRelevantTags) const
{
	return Super::CanActivateAbility(Handle, ActorInfo, SourceTags, TargetTags, OptionalRelevantTags);
	// return false;
}

bool UNeonGameplayAbility_Prone::ShouldAbilityRespondToEvent(const FGameplayAbilityActorInfo* ActorInfo, const FGameplayEventData* TriggerEventData) const
{
	return Super::ShouldAbilityRespondToEvent(ActorInfo, TriggerEventData);
}

void UNeonGameplayAbility_Prone::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	const FNeonGameplayAbilityTargetData_Prone* ProneData = static_cast<const FNeonGameplayAbilityTargetData_Prone*>(TriggerEventData->TargetData.Get(0));
	if (nullptr == ProneData)
	{
		NEON_UE_LOG(this, LogNeonCharacterAbility, Log, TEXT("ZLF->Prone::ActivateAbility, ProneData is nullptr"));

		return;
	}

	ALyraCharacter* LyraCharacter = Cast<ALyraCharacter>(ActorInfo->AvatarActor.Get());
	if (nullptr == LyraCharacter)
	{
		return;
	}

	ULyraCharacterMovementComponent* LyraCharacterMovementComponent = Cast<ULyraCharacterMovementComponent>(LyraCharacter->GetCharacterMovement());
	if (nullptr == LyraCharacterMovementComponent)
	{
		return;
	}

	ULyraAbilitySystemComponent* LyraAbilitySystemComponent = LyraCharacter->GetLyraAbilitySystemComponent();
	if (nullptr != LyraAbilitySystemComponent && GetWorld()->GetNetMode() != NM_DedicatedServer)
	{
		LyraAbilitySystemComponent->AddLooseGameplayTag(UNeonGameplayGlobalGameSetting::GetCameraTagProne());
		FVector2D Value = LyraCharacter->GetLastInputMove();
		FGameplayEventData NewEventData;
		FGameplayAbilityTargetDataHandle TargetData = FNeonGameplayAbilityTargetData_Input::MakeTargetDataHandle(
			FVector(Value.X, Value.Y, 0.f), EInputActionValueType::Axis2D, false);
		NewEventData.TargetData = TargetData;
		SendGameplayEvent(UNeonGameplayGlobalGameSetting::GetTriggerTagMove(), NewEventData);
	}

	LyraCharacter->CharacterDiveStepEvent.AddUniqueDynamic(this, &ThisClass::OnCharacterDiveStepEvent);
	LyraCharacter->CharacterInputTagEvent.AddUniqueDynamic(this, &ThisClass::OnCharacterInputTagEvent);

	LyraCharacter->SetGait4GameplayTag(UNeonGameplayGlobalGameSetting::GetLocomotionGaitModeWalk());

	LyraCharacter->GetNeonCharacterState().AddState(ENeonCharacterState::Prone);
	LyraCharacter->SetStance4GameplayTag(UNeonGameplayGlobalGameSetting::GetLocomotionStanceProne());

#if ENABLE_VISUAL_LOG
	if (UNeonGameplayGlobalGameSetting::IsEnableDebugNeonCharacter())
	{
		UE_VLOG(LyraCharacter, LogNeonBase, Log, TEXT("Ability_Prone::ActivateAbility, GFrameCounter:%lld ->\n"
			"GaitMode-->LastGaitGameplayTag:%s, CurrentGaitGameplayTag:%s, DesiredGaitGameplayTag:%s\n"
			"RotationMode-->LastRotationModeGameplayTag:%s, CurrentRotationModeGameplayTag:%s, DesiredRotationModeGameplayTag:%s\n"
			"Stance-->LastStanceGameplayTag:%s, CurrentStanceGameplayTag:%s, DesiredStanceGameplayTag:%s\n"
		),
			GFrameCounter,
			*LyraCharacter->GetLastGaitGameplayTag().ToString(), *LyraCharacter->GetCurrentGaitGameplayTag().ToString(), *LyraCharacter->GetDesiredGaitGameplayTag().ToString(),
			*LyraCharacter->GetLastRotationModeGameplayTag().ToString(), *LyraCharacter->GetCurrentRotationModeGameplayTag().ToString(), *LyraCharacter->GetDesiredRotationModeGameplayTag().ToString(),
			*LyraCharacter->GetLastStanceGameplayTag().ToString(), *LyraCharacter->GetCurrentStanceGameplayTag().ToString(), *LyraCharacter->GetDesiredStanceGameplayTag().ToString()
		);
	}
#endif
	
	if (ProneData->bIsDive2Prone)
	{
		LyraCharacterMovementComponent->SetIgnoreRotationInput(true);
		// 广播飞扑落地
		// LyraCharacterMovementComponent->OnDiveLanded.Broadcast();
	}

	CurGettingUpTime = 0.f;
	bStartGettingUp = false;

	IsTickOnBegin = true;
	IsTickEveryFrame = true;

	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);
}

void UNeonGameplayAbility_Prone::OnCharacterDiveStepEvent(AActor* Actor, ECharacterDiveStep DiveStep)
{
	ALyraCharacter* LyraCharacter = GetLyraCharacterFromActorInfo();
	if (nullptr == LyraCharacter)
	{
		return;
	}

	ULyraCharacterMovementComponent* LyraCharacterMovementComponent = Cast<ULyraCharacterMovementComponent>(LyraCharacter->GetCharacterMovement());
	if (nullptr == LyraCharacterMovementComponent)
	{
		return;
	}

	switch (DiveStep)
	{
	case ECharacterDiveStep::Dive2ProneStandANBlockTargeted:
		break;
	}
}

void UNeonGameplayAbility_Prone::OnCharacterInputTagEvent(ACharacter* Character, FGameplayTag InputTag)
{
	if (InputTag == UNeonGameplayGlobalGameSetting::GetInputTagObstacleCrossing())
	{
		bProne2LandOver = true;
	}
}

void UNeonGameplayAbility_Prone::OnMontageBlendOut(FGameplayTag EventTag, FGameplayEventData EventData)
{
	K2_EndAbility();
}

bool UNeonGameplayAbility_Prone::OnTick(float DeltaTime)
{
	bool bResult = Super::OnTick(DeltaTime);
	ALyraCharacter* LyraCharacter = GetLyraCharacterFromActorInfo();
	if (nullptr == LyraCharacter)
	{
		return bResult;
	}

	ULyraCharacterMovementComponent* LyraCharacterMovementComponent = Cast<ULyraCharacterMovementComponent>(LyraCharacter->GetCharacterMovement());
	if (nullptr == LyraCharacterMovementComponent)
	{
		return bResult;
	}

	const FNeonGameplayAbilityTargetData_Prone* ProneData = static_cast<const FNeonGameplayAbilityTargetData_Prone*>(CurrentEventData.TargetData.Get(0));
	if (nullptr == ProneData)
	{
		return bResult;
	}
	
	if (ProneData->bIsDive2Prone)
	{
		// 开始起身
		if (bStartGettingUp)
		{
			// CurGettingUpTime += DeltaTime;
#if ENABLE_VISUAL_LOG
			if (UNeonGameplayGlobalGameSetting::IsEnableDebugNeonCharacter())
			{
				UE_VLOG(LyraCharacter, LogNeonBase, Log, TEXT("Ability_Prone::OnTick, GFrameCounter:%lld, bStartGettingUp=true, HoldGun=%d->\n"
					"GaitMode-->LastGaitGameplayTag:%s, CurrentGaitGameplayTag:%s, DesiredGaitGameplayTag:%s\n"
					"RotationMode-->LastRotationModeGameplayTag:%s, CurrentRotationModeGameplayTag:%s, DesiredRotationModeGameplayTag:%s\n"
					"Stance-->LastStanceGameplayTag:%s, CurrentStanceGameplayTag:%s, DesiredStanceGameplayTag:%s\n"
				),
					GFrameCounter, LyraCharacter->GetNeonCharacterState().bHoldGun,
					*LyraCharacter->GetLastGaitGameplayTag().ToString(), *LyraCharacter->GetCurrentGaitGameplayTag().ToString(), *LyraCharacter->GetDesiredGaitGameplayTag().ToString(),
					*LyraCharacter->GetLastRotationModeGameplayTag().ToString(), *LyraCharacter->GetCurrentRotationModeGameplayTag().ToString(), *LyraCharacter->GetDesiredRotationModeGameplayTag().ToString(),
					*LyraCharacter->GetLastStanceGameplayTag().ToString(), *LyraCharacter->GetCurrentStanceGameplayTag().ToString(), *LyraCharacter->GetDesiredStanceGameplayTag().ToString()
				);
			}
#endif

			if (FPlatformTime::Seconds() - CurGettingUpTime >= GettingUpUntilEndTime)
			{
				K2_EndAbility();
			}
		}
		else
		{
			// 临时修改作为功能版使用
			if (!UseProneMove)
			{
				if (bProne2LandOver || (LyraCharacterMovementComponent->HasValidPlayerInput()/* && !LyraCharacter->GetNeonCharacterState().bHoldGun*/))
				{
					// 匍匐有输入, 尝试起身
					OnTickCheckProne2Stand(LyraCharacter);
				}
			}
		}
	}
	return bResult;
}

void UNeonGameplayAbility_Prone::OnTickCheckProne2Stand(AActor* Actor)
{
	ALyraCharacter* LyraCharacter = GetLyraCharacterFromActorInfo();
	if (nullptr == LyraCharacter)
	{
		K2_EndAbility();
		return;
	}

	ALyraPlayerState* LyraPlayerState = LyraCharacter->GetLyraPlayerState();
	if (nullptr == LyraPlayerState)
	{
		K2_EndAbility();
		return;
	}

	ULyraAbilitySystemComponent* LyraAbilitySystemComponent = LyraCharacter->GetLyraAbilitySystemComponent();
	if (nullptr == LyraAbilitySystemComponent)
	{
		K2_EndAbility();
		return;
	}

	ULyraCharacterMovementComponent* LyraCharacterMovementComponent = Cast<ULyraCharacterMovementComponent>(LyraCharacter->GetCharacterMovement());
	if (nullptr == LyraCharacterMovementComponent)
	{
		K2_EndAbility();
		return;
	}

	bProne2LandOver = true;

	//LyraCharacterMovementComponent->SetIgnoreRotationInput(false);
	const FNeonGameplayAbilityTargetData_Prone* ProneData = static_cast<const FNeonGameplayAbilityTargetData_Prone*>(CurrentEventData.TargetData.Get(0));
	if (nullptr != ProneData && ProneData->bIsDive2Prone)
	{
		LyraCharacterMovementComponent->bCanPerformRotation = false;
		// 等待AO归位
		if (UVMM_AnimInstance* VMMAnimInstance = Cast<UVMM_AnimInstance>(LyraCharacter->GetMesh()->GetAnimInstance()))
		{
			/*
			if (!VMMAnimInstance->ResetAimOffsetToDirection(ProneData->DiveAngleDirection))
			{
				return;
			}
			*/

			VMMAnimInstance->AnimatedDirection = VMMAnimInstance->GetPoseDirection();

			// Cache current animation pose
			{
				FPoseSnapshot& NewPose = VMMAnimInstance->AddPoseSnapshot(VMMAnimInstance->LocomotionPose.SnapshotName);
				const FRotator theDesiredRotation = FRotator(0.f, VMMAnimInstance->AimOffsetBlendInput.X, 0.f);
				UVMM_AnimInstance::PredictSnapshotPose(NewPose, VMMAnimInstance->GetOwningComponent(), theDesiredRotation);
				//UE_VLOG_UELOG(VMMAnimInstance, LogTemp, Verbose, TEXT("%llu, Snapshot Pose"), GFrameCounter);
			}

			if (FAnimMontageInstance* DiveMontageInstance = UVMM_MontageLibrary::GetMontageInstance(VMMAnimInstance, ProneData->AnimMontage))
			{
				DiveMontageInstance->Stop(FAlphaBlend(0.f), false);	
			}
		}

		LyraCharacterMovementComponent->bCanPerformRotation.Reset();
		bProne2LandOver = false;
		bStartGettingUp = true;
		CurGettingUpTime = FPlatformTime::Seconds();
		LyraCharacterMovementComponent->ResetIgnoreRotationUpdated();


		if (!(LyraCharacter->GetNeonCharacterState().bHoldGun || LyraCharacter->GetNeonCharacterState().bSkillADS))
		{
			LyraCharacter->SetRotationMode4GameplayTag(UNeonGameplayGlobalGameSetting::GetLocomotionRotationModePivotal());
			LyraCharacter->SetGait4GameplayTag(UNeonGameplayGlobalGameSetting::GetLocomotionGaitModeRun());
		}

		LyraCharacterMovementComponent->SetMovementMode(MOVE_Walking);
		LyraCharacter->SetStance4GameplayTag(UNeonGameplayGlobalGameSetting::GetLocomotionStanceStand());
		// K2_EndAbility();

#if ENABLE_VISUAL_LOG
		if (UNeonGameplayGlobalGameSetting::IsEnableDebugNeonCharacter())
		{
			UE_VLOG(LyraCharacter, LogNeonBase, Log, TEXT("Ability_Prone::OnTickCheckProne2Stand, GFrameCounter:%lld, bHoldGun=%d ->\n"
				"GaitMode-->LastGaitGameplayTag:%s, CurrentGaitGameplayTag:%s, DesiredGaitGameplayTag:%s\n"
				"RotationMode-->LastRotationModeGameplayTag:%s, CurrentRotationModeGameplayTag:%s, DesiredRotationModeGameplayTag:%s\n"
				"Stance-->LastStanceGameplayTag:%s, CurrentStanceGameplayTag:%s, DesiredStanceGameplayTag:%s\n"
			),
				GFrameCounter, LyraCharacter->GetNeonCharacterState().bHoldGun,
				*LyraCharacter->GetLastGaitGameplayTag().ToString(), *LyraCharacter->GetCurrentGaitGameplayTag().ToString(), *LyraCharacter->GetDesiredGaitGameplayTag().ToString(),
				*LyraCharacter->GetLastRotationModeGameplayTag().ToString(), *LyraCharacter->GetCurrentRotationModeGameplayTag().ToString(), *LyraCharacter->GetDesiredRotationModeGameplayTag().ToString(),
				*LyraCharacter->GetLastStanceGameplayTag().ToString(), *LyraCharacter->GetCurrentStanceGameplayTag().ToString(), *LyraCharacter->GetDesiredStanceGameplayTag().ToString()
			);
		}
#endif
	}

	return;
}

void UNeonGameplayAbility_Prone::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
	ALyraCharacter* LyraCharacter = Cast<ALyraCharacter>(ActorInfo->AvatarActor.Get());
	if (nullptr == LyraCharacter)
	{
		return;
	}

	ULyraCharacterMovementComponent* LyraCharacterMovementComponent = Cast<ULyraCharacterMovementComponent>(LyraCharacter->GetCharacterMovement());
	if (nullptr == LyraCharacterMovementComponent)
	{
		return;
	}

	ALyraCharacter* DefaultLyraCharacter = Cast<ALyraCharacter>(LyraCharacter->GetClass()->GetDefaultObject());
	if (nullptr != DefaultLyraCharacter && nullptr != DefaultLyraCharacter->GetMesh())
	{
		USkeletalMeshComponent* SkeletalMeshComponent = LyraCharacter->GetMesh();
		if (nullptr != SkeletalMeshComponent)
		{
			SkeletalMeshComponent->SetRelativeRotation(DefaultLyraCharacter->GetMesh()->GetRelativeRotation());
			SkeletalMeshComponent->SetRelativeLocation(DefaultLyraCharacter->GetMesh()->GetRelativeLocation());
		}
	}

	// 退出匍匐
	ULyraAbilitySystemComponent* LyraAbilitySystemComponent = LyraCharacter->GetLyraAbilitySystemComponent();
	if (nullptr != LyraAbilitySystemComponent && GetWorld()->GetNetMode() != NM_DedicatedServer)
	{
		// 删除匍匐镜头
		LyraAbilitySystemComponent->SetLooseGameplayTagCount(UNeonGameplayGlobalGameSetting::GetCameraTagProne(), 0);
		LyraAbilitySystemComponent->SetLooseGameplayTagCount(UNeonBlueprintFunctionLibrary::GetCurrentWeaponAimingTag(LyraCharacter, ENeonCharacterState::Dive), 0);
		LyraAbilitySystemComponent->SetLooseGameplayTagCount(UNeonGameplayGlobalGameSetting::GetStatusTagProne2StandBlockFire(), 0);
	}

	LyraCharacterMovementComponent->SetMovementMode(MOVE_Walking);

	// 设置旋转模式
	if (LyraCharacter->GetNeonCharacterState().bHoldGun || LyraCharacter->GetNeonCharacterState().bSkillADS)
	{
		LyraCharacter->SetRotationMode4GameplayTag(UNeonGameplayGlobalGameSetting::GetLocomotionRotationModeTargeted());
		LyraCharacter->SetGait4GameplayTag(UNeonGameplayGlobalGameSetting::GetLocomotionGaitModeWalk());
	}
	else
	{
		LyraCharacter->SetRotationMode4GameplayTag(UNeonGameplayGlobalGameSetting::GetLocomotionRotationModePivotal());
		LyraCharacter->SetGait4GameplayTag(UNeonGameplayGlobalGameSetting::GetLocomotionGaitModeRun());
	}


	// 设置姿态
	LyraCharacter->SetStance4GameplayTag(UNeonGameplayGlobalGameSetting::GetLocomotionStanceStand());

	LyraCharacter->CharacterDiveStepEvent.RemoveDynamic(this, &ThisClass::OnCharacterDiveStepEvent);
	LyraCharacter->CharacterInputTagEvent.RemoveDynamic(this, &ThisClass::OnCharacterInputTagEvent);
	LyraCharacter->GetNeonCharacterState().RemoveState(ENeonCharacterState::Prone);
	// 设置匍匐结束后可以飞扑的时间
	LyraCharacter->SetDiveTimeAfterProneEnd(FPlatformTime::Seconds() + DiveIntervalTimeAfterProneEnd);

#if ENABLE_VISUAL_LOG
	if (UNeonGameplayGlobalGameSetting::IsEnableDebugNeonCharacter())
	{
		UE_VLOG(LyraCharacter, LogNeonBase, Log, TEXT("Ability_Prone::EndAbility, GFrameCounter:%lld, bHoldGun=%d ->\n"
			"GaitMode-->LastGaitGameplayTag:%s, CurrentGaitGameplayTag:%s, DesiredGaitGameplayTag:%s\n"
			"RotationMode-->LastRotationModeGameplayTag:%s, CurrentRotationModeGameplayTag:%s, DesiredRotationModeGameplayTag:%s\n"
			"Stance-->LastStanceGameplayTag:%s, CurrentStanceGameplayTag:%s, DesiredStanceGameplayTag:%s\n"
		),
			GFrameCounter, LyraCharacter->GetNeonCharacterState().bHoldGun,
			*LyraCharacter->GetLastGaitGameplayTag().ToString(), *LyraCharacter->GetCurrentGaitGameplayTag().ToString(), *LyraCharacter->GetDesiredGaitGameplayTag().ToString(),
			*LyraCharacter->GetLastRotationModeGameplayTag().ToString(), *LyraCharacter->GetCurrentRotationModeGameplayTag().ToString(), *LyraCharacter->GetDesiredRotationModeGameplayTag().ToString(),
			*LyraCharacter->GetLastStanceGameplayTag().ToString(), *LyraCharacter->GetCurrentStanceGameplayTag().ToString(), *LyraCharacter->GetDesiredStanceGameplayTag().ToString()
		);
	}
#endif

	/*LyraCharacterMovementComponent->ResponseMovementDirectionChanged();
	*/
	// 尝试移动
	FVector2D Value = LyraCharacter->GetLastInputMove();
	FGameplayEventData NewEventData;
	FGameplayAbilityTargetDataHandle TargetData = FNeonGameplayAbilityTargetData_Input::MakeTargetDataHandle(
	FVector(Value.X, Value.Y, 0.f), EInputActionValueType::Axis2D, false);
	NewEventData.TargetData = TargetData;
	SendGameplayEvent(UNeonGameplayGlobalGameSetting::GetTriggerTagMove(), NewEventData);
}

void UNeonGameplayAbility_Prone::EnableProneCapsuleCollisionComponent(bool bEnable)
{
	ALyraCharacter* LyraCharacter = GetLyraCharacterFromActorInfo();
	if (nullptr == LyraCharacter)
	{
		return;
	}

	if (LyraCharacter->GetProneCapsuleCollisionComponent())
	{
		if (bEnable)
		{
			LyraCharacter->GetProneCapsuleCollisionComponent()->SetCollisionProfileName(FName(TEXT("BlockAll")));
			LyraCharacter->GetProneCapsuleCollisionComponent()->SetCollisionObjectType(ECollisionChannel::ECC_Pawn);
			LyraCharacter->GetProneCapsuleCollisionComponent()->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
			LyraCharacter->GetProneCapsuleCollisionComponent()->Activate();
			LyraCharacter->GetProneCapsuleCollisionComponent()->SetRelativeLocation(FVector(0, 0, 0));
	
		}
		else
		{
			LyraCharacter->GetProneCapsuleCollisionComponent()->SetRelativeLocation(FVector(0, 0, -ProneHalfHeight));
			LyraCharacter->GetProneCapsuleCollisionComponent()->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
			LyraCharacter->GetProneCapsuleCollisionComponent()->Deactivate();
		}
	}
}