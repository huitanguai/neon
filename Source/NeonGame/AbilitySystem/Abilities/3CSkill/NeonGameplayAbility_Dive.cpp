#include "NeonGameplayAbility_Dive.h"

// #include "AbilitySystem/Abilities/Tasks/NeonAbilityTask_PlayMontageWaitForEvent.h"

#include "AbilitySystem/Abilities/Tasks/NeonAbilityTask_PlayPredictionMontageWaitForEvent.h"

#include "AbilitySystem/TargetData/NeonGameplayAbilityTargetData_Dive.h"
#include "AbilitySystem/TargetData/NeonGameplayAbilityTargetData_Prone.h"
#include "Abilities/Tasks/AbilityTask_PlayMontageAndWait.h"
#include "Abilities/Tasks/AbilityTask_ApplyRootMotionConstantForce.h"
#include "AbilitySystem/Abilities/LyraGameplayAbility.h"
#include "Character/LyraCharacter.h"
#include "GameplayTagContainer.h"
#include "RootMotion/VMM_Library.h"
#include "Kismet/KismetMathLibrary.h"
#include "Character/LyraCharacterMovementComponent.h"
#include "Curves/CurveFloat.h"
#include "Character/LyraHealthComponent.h"
#include "RootMotion/VMM_Types.h"
#include "Character/NeonCharacterDefines.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "Tools/NeonGameplayGlobalGameSetting.h"
#include "Character/CharacterComponent/NeonHeroHitComponent.h"
#include "RootMotion/VMM_AnimInstance.h"
#include "Player/LyraPlayerState.h"
#include "AbilitySystem/LyraAbilitySystemComponent.h"
#include "Chooser.h"
#include "DrawDebugHelpers.h"
#include "LyraLogChannels.h"
#include "VisualLogger/VisualLogger.h"
#include "Tools/NeonLogSetting.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(NeonGameplayAbility_Dive)


UNeonGameplayAbility_Dive::UNeonGameplayAbility_Dive(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::LocalPredicted;

	LandEffectAttachSocket = TEXT("pelvis");

	FallDownArray.Add(300.f);
	FallDownArray.Add(600.f);
	FallDownArray.Add(900.f);
	FallDownArray.Add(1500.f);
}

void UNeonGameplayAbility_Dive::OnGiveAbility(const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilitySpec& Spec)
{
	Super::OnGiveAbility(ActorInfo, Spec);

	if (!DiveChooserTable.IsNull())
	{
		if (!DiveChooserTable.LoadSynchronous())
		{
			NEON_UE_LOG(this, LogNeonCharacterAbility, Warning, TEXT("Dive->OnGiveAbility %lld, DiveChooserTable.LoadSynchronous Failure"), GFrameCounter);
		}
	}
	else
	{
		NEON_UE_LOG(this, LogNeonCharacterAbility, Warning, TEXT("Dive->OnGiveAbility %lld, DiveChooserTable.IsNull"), GFrameCounter);
	}
}

bool UNeonGameplayAbility_Dive::CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayTagContainer* SourceTags, const FGameplayTagContainer* TargetTags, FGameplayTagContainer* OptionalRelevantTags) const
{
	if (UNeonGameplayGlobalGameSetting::IsEnableDebugNeonCharacter())
	{
		NEON_UE_LOG(this, LogNeonCharacterAbility, Log, TEXT("Dive->CanActivateAbility %lld"), GFrameCounter);
	}

	if (!ActorInfo || !ActorInfo->AvatarActor.IsValid())
	{
		return false;
	}

	ALyraCharacter* LyraCharacter = Cast<ALyraCharacter>(ActorInfo->AvatarActor.Get());
	if (!LyraCharacter)
	{
		return false;
	}

	ULyraHealthComponent* HealthComponent = ULyraHealthComponent::FindHealthComponent(LyraCharacter);
	if (!HealthComponent)
	{
		return false;
	}

	/*
	if (HealthComponent->GetEnergy() < CostEnergy)
	{
		return false;
	}
	*/

	if (!Super::CanActivateAbility(Handle, ActorInfo, SourceTags, TargetTags, OptionalRelevantTags))
	{
		NEON_UE_LOG(this, LogNeonCharacterAbility, Log, TEXT("Dive->Super::CanActivateAbility %lld"), GFrameCounter);
		return false;
	}

	if (LyraCharacter->IsLocallyControlled())
	{
		double CurPlatformTime = FPlatformTime::Seconds();

		// 匍匐结束多久之后的飞扑时间
		if (CurPlatformTime - LyraCharacter->GetDiveTimeAfterProneEnd() <= 0.f)
		{
			NEON_UE_LOG(this, LogNeonCharacterAbility, Log, TEXT("Dive->CanActivateAbility %lld, CurPlatformTime:%f, DiveTimeAfterProneEnd:%f, Diff:%f"), GFrameCounter, CurPlatformTime, LyraCharacter->GetDiveTimeAfterProneEnd(), (CurPlatformTime - LyraCharacter->GetDiveTimeAfterProneEnd()));
			return false;
		}

		// 飞扑结束时的冷却时间
		if ((CurPlatformTime - LyraCharacter->GetDiveEndTime()) < DiveCoolDownTime)
		{
			NEON_UE_LOG(this, LogNeonCharacterAbility, Log, TEXT("Dive->CanActivateAbility %lld, CurPlatformTime:%f, PreDiveEndTime:%f, Diff:%f"), GFrameCounter, CurPlatformTime, LyraCharacter->GetDiveEndTime(), (CurPlatformTime - LyraCharacter->GetDiveEndTime()));
			return false;
		}
	}
	
	return true;
}

bool UNeonGameplayAbility_Dive::ShouldAbilityRespondToEvent(const FGameplayAbilityActorInfo* ActorInfo, const FGameplayEventData* TriggerEventData) const
{
	if (UNeonGameplayGlobalGameSetting::IsEnableDebugNeonCharacter())
	{
		NEON_UE_LOG(this, LogNeonCharacterAbility, Log, TEXT("Dive->ShouldAbilityRespondToEvent %lld"), GFrameCounter);
	}

	if (nullptr == TriggerEventData)
	{
		return false;
	}

	if (!TriggerEventData->TargetData.IsValid(0))
	{
		return false;
	}

	
	const FNeonGameplayAbilityTargetData_Dive* DiveData = static_cast<const FNeonGameplayAbilityTargetData_Dive*>(TriggerEventData->TargetData.Get(0));
	if (nullptr == DiveData->AnimMontage)
	{
		NEON_UE_LOG(this, LogNeonCharacterAbility, Log, TEXT("Dive->ShouldAbilityRespondToEvent %lld, DiveData->AnimMontage is nullptr"), GFrameCounter);
		return false;
	}

	if (UKismetMathLibrary::Vector_IsNearlyZero(DiveData->Direction))
	{
		return false;
	}

	return Super::ShouldAbilityRespondToEvent(ActorInfo, TriggerEventData);
}


void UNeonGameplayAbility_Dive::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	do
	{
		if (UNeonGameplayGlobalGameSetting::IsEnableDebugNeonCharacter())
		{
			NEON_UE_LOG(this, LogNeonCharacterAbility, Log, TEXT("Dive->ActivateAbility1 %p, %lld, Net:%s"), GetLyraCharacterFromActorInfo(), GFrameCounter, GetWorld()->GetNetMode() == NM_DedicatedServer ? TEXT("Server") : TEXT("Client"));

#if ENABLE_VISUAL_LOG
			UE_VLOG(ActorInfo->AvatarActor.Get(), LogNeonBase, Log,
				TEXT("Dive->ActivateAbility1 %p, %lld, Net:%s"), GetLyraCharacterFromActorInfo(), GFrameCounter, GetWorld()->GetNetMode() == NM_DedicatedServer ? TEXT("Server") : TEXT("Client"));
#endif
		}

		if (!ActorInfo->AvatarActor.IsValid())
		{
			break;
		}

		if (nullptr == TriggerEventData)
		{
			break;
		}

		if (!TriggerEventData->TargetData.IsValid(0))
		{
			break;
		}

		ALyraCharacter* LyraCharacter = Cast<ALyraCharacter>(ActorInfo->AvatarActor.Get());
		if (nullptr == LyraCharacter)
		{
			break;
		}

		ULyraAbilitySystemComponent* LyraAbilitySystemComponent = LyraCharacter->GetLyraAbilitySystemComponent();
		if (nullptr == LyraAbilitySystemComponent)
		{
			break;
		}

		ULyraCharacterMovementComponent* LyraCharacterMovementComponent = Cast<ULyraCharacterMovementComponent>(LyraCharacter->GetCharacterMovement());
		if (nullptr == LyraCharacterMovementComponent)
		{
			break;
		}

		const FNeonGameplayAbilityTargetData_Dive* DiveData = static_cast<const FNeonGameplayAbilityTargetData_Dive*>(TriggerEventData->TargetData.Get(0));
		if (nullptr == DiveData->AnimMontage)
		{
			break;
		}

		if (UKismetMathLibrary::Vector_IsNearlyZero(DiveData->Direction))
		{
			break;
		}

		if (!K2_CommitAbility())
		{
			break;
		}

		ULyraHealthComponent* HealthComponent = ULyraHealthComponent::FindHealthComponent(LyraCharacter);
		if (!HealthComponent)
		{
			break;
		}

		if (LyraCharacter->GetLocalRole() == ROLE_Authority)
		{
			HealthComponent->AddEnergy(-CostEnergy);
		}

		LyraCharacterMovementComponent->DiveMaxSpeed = DiveMaxSpeed;
		LyraCharacterMovementComponent->WallCollisionPenetrate = 1;
		LyraCharacterMovementComponent->Velocity.Z = 0.f;

		float LastSpeed = LyraCharacterMovementComponent->GetLastUpdateVelocity().Size2D();
		float SpeedCoefficient = 1.f;
		if (nullptr != VCCurve)
		{
			SpeedCoefficient = VCCurve->GetFloatValue(LastSpeed);
		}

		LyraCharacter->StopAllMontage();
		this->StartDiveLocation = LyraCharacter->GetActorLocation();
		this->StartLandLocation = FVector::ZeroVector;
		this->EndLandLocation = FVector::ZeroVector;
		LyraCharacterMovementComponent->SetMovementMode(MOVE_Diving); 

		{
			FRotator ControlRotation = LyraCharacter->GetControlRotation();
			ControlRotation.Normalize();
			ControlRotation.Pitch = 0.f;
			//LyraCharacter->SetActorRotation(ControlRotation);
			
			// 设置旋转模式
			LyraCharacter->SetRotationMode4GameplayTag(DiveData->RotationMode4GameplayTag);
			LyraCharacter->GetNeonCharacterState().AddState(ENeonCharacterState::Dive);
			LyraCharacterMovementComponent->SetIgnoreRotationInput(true);

			if (DiveData->RotationMode4GameplayTag == UNeonGameplayGlobalGameSetting::GetLocomotionRotationModePivotal())
			{
				// LyraAbilitySystemComponent->AddLooseGameplayTag(UNeonGameplayGlobalGameSetting::GetStatusTagMovementDiveDisableRotationMode());
				LyraAbilitySystemComponent->AddLooseGameplayTag(UNeonGameplayGlobalGameSetting::GetStatusTagDiveBlockFire());
				
				FRotator ActorRotator = LyraCharacterMovementComponent->GetDesiredInputDirection();
				LyraCharacterMovementComponent->OnSetCharacterRotation(ActorRotator.Quaternion());
				bCurDiveIsTargeted = false;
			}
			else
			{
				// LyraAbilitySystemComponent->AddLooseGameplayTag(UNeonGameplayGlobalGameSetting::GetStatusTagMovementDiveDisableRotationMode());
				LyraCharacterMovementComponent->OnSetCharacterRotation(ControlRotation.Quaternion());
				bCurDiveIsTargeted = true;
			}
		}
		LyraCharacter->CharacterLocomotionStateUpdateDelegate.Broadcast(LyraCharacter);
		LyraCharacter->CharacterDiveStepEvent.AddUniqueDynamic(this, &ThisClass::OnCharacterDiveStepEvent);
		
		ClearAbilityTask();

		// 角色1P的技能的动作改成由1P来权威触发, 服务器只是决定是否能激活当前技能, 用于互斥逻辑, 一些判断逻辑, 验证逻辑
		if (GetWorld()->GetNetMode() != NM_DedicatedServer)
		{
			RotationModeTargetedDelegateHandle = LyraAbilitySystemComponent->RegisterGameplayTagEvent(UNeonGameplayGlobalGameSetting::GetLocomotionRotationModeTargeted(),
				EGameplayTagEventType::NewOrRemoved).AddUObject(this, &UNeonGameplayAbility_Dive::OnRotationModeGameplayTagNewOrRemovedCallback);

			DiveAnimMontage = DiveData->AnimMontage;
			LyraCharacter->SetStance4GameplayTag(UNeonGameplayGlobalGameSetting::GetLocomotionStanceDive());
			LyraCharacterMovementComponent->SetEnableDiveGravity(false);
			LyraCharacterMovementComponent->SetDive2FallInheritVelocity(DiveData->Direction * DefaultDive2FallHorizontalSpeed + FVector(0.f, 0.f, DefaultDive2FallGravitySpeed));

			// 播放飞扑开始蒙太奇
			if (!PlayDiveStart())
			{
				break;
			}

			// 开始音效
			LyraCharacter->PlayDiveEffects(LyraCharacterMovementComponent->CurrentFloor.HitResult, false, LandEffectAttachSocket, LandEffectTime, DiveStartAudioEvent);

			if (nullptr != LyraCharacter->GetMesh())
			{
				if (UAnimInstance* AnimInstance = LyraCharacter->GetMesh()->GetAnimInstance())
				{
					// 修改速率曲线, 暂时培训
					FAnimMontageInstance* AnimMontageInstance = AnimInstance->GetActiveInstanceForMontage(DiveData->AnimMontage);
					if (nullptr != AnimMontageInstance)
					{
						AnimMontageInstance->SetRootMotionTranslationScale(SpeedCoefficient);
					}

					for (FAnimMontageInstance* MontageInstance : AnimInstance->MontageInstances)
					{
						if (MontageInstance && MontageInstance != AnimMontageInstance)
						{
							MontageInstance->SetEnableVirtualRootMotion(false);
						}
					}
				}
			}

			IsTickOnBegin = true;
			IsTickEveryFrame = true;
			bMeshOffset = false;
			CharacterDiveStep = ECharacterDiveStep::DiveStart;
			FloorHitResult.Reset();
			DiveStartPlatformRuntime = FPlatformTime::Seconds();
			CurAnimationRuntime = 0.f;

			bDiveFallInheritSpeed = false;
			bDive2FallCheck = false;
		}
		else
		{
			IsTickOnBegin = false;
			IsTickEveryFrame = false;
		}

		
		if (UNeonGameplayGlobalGameSetting::IsEnableDebugNeonCharacter())
		{
			NEON_UE_LOG(this, LogNeonCharacterAbility, Log, TEXT("Dive->ActivateAbility2 %lld, Net:%s, ActorRotation:%s"), GFrameCounter, GetWorld()->GetNetMode() == NM_DedicatedServer ? TEXT("Server") : TEXT("Client"), *LyraCharacter->GetActorRotation().ToString());

#if ENABLE_VISUAL_LOG
			UE_VLOG(LyraCharacter, LogNeonBase, Log,
				TEXT("Dive->ActivateAbility2 %lld, Net:%s, ActorRotation:%s"), GFrameCounter, GetWorld()->GetNetMode() == NM_DedicatedServer ? TEXT("Server") : TEXT("Client"), *LyraCharacter->GetActorRotation().ToString());
#endif
		}

		Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);
		return;
	} while (0);
	

	DiveEndAbility();
}

void UNeonGameplayAbility_Dive::OnRotationModeGameplayTagNewOrRemovedCallback(const FGameplayTag InTag, int32 NewCount)
{
	// OnRotationModeGameplayTagNewOrRemovedCallback只在客户端注册
	ALyraCharacter* LyraCharacter = GetLyraCharacterFromActorInfo();
	if (nullptr == LyraCharacter)
	{
		return;
	}

	ULyraAbilitySystemComponent* LyraAbilitySystemComponent = LyraCharacter->GetLyraAbilitySystemComponent();
	if (nullptr == LyraAbilitySystemComponent)
	{
		return;
	}

	ALyraPlayerState* LyraPlayerState = Cast<ALyraPlayerState>(LyraCharacter->GetPlayerState());
	if (nullptr == LyraPlayerState)
	{
		return ;
	}

	ULyraCharacterMovementComponent* LyraCharacterMovementComponent = Cast<ULyraCharacterMovementComponent>(LyraCharacter->GetCharacterMovement());
	if (nullptr == LyraCharacterMovementComponent)
	{
		return;
	}

	if (InTag == UNeonGameplayGlobalGameSetting::GetLocomotionRotationModeTargeted() && NewCount > 0)
	{
		// LyraAbilitySystemComponent->AddLooseGameplayTag(UNeonGameplayGlobalGameSetting::GetStatusTagMovementDiveDisableRotationMode());
		if (CharacterDiveStep == ECharacterDiveStep::DiveStart)
		{
			const FNeonGameplayAbilityTargetData_Dive* DiveData = static_cast<const FNeonGameplayAbilityTargetData_Dive*>(CurrentEventData.TargetData.Get(0));
			if (nullptr == DiveData)
			{
				return;
			}

			if (bCurDiveIsTargeted)
			{
				return;
			}
			bCurDiveIsTargeted = true;

			if (nullptr != LyraCharacter->GetMesh() && nullptr != LyraCharacter->GetMesh()->GetAnimInstance())
			{			
				if (UNeonGameplayGlobalGameSetting::IsEnableDebugNeonCharacter())
				{
					NEON_UE_LOG(this, LogNeonCharacterAbility, Log, TEXT("Dive->OnRotationModeGameplayTagNewOrRemovedCallback->1, %lld, ActorRotation:%s"), GFrameCounter, *LyraCharacter->GetActorRotation().ToString());

#if ENABLE_VISUAL_LOG
					UE_VLOG(LyraCharacter, LogNeonBase, Log,
						TEXT("Dive->OnRotationModeGameplayTagNewOrRemovedCallback->1, %lld, ActorRotation:%s"), GFrameCounter, *LyraCharacter->GetActorRotation().ToString());
#endif
				}
				PlayPivotal2Targeted();
			}
			else
			{
				NEON_UE_LOG(this, LogNeonCharacterAbility, Warning, TEXT("Dive->OnRotationModeGameplayTagNewOrRemovedCallback, Mesh Or AnimInstance is Nullptr"));
			}
		}
	}
}

bool UNeonGameplayAbility_Dive::OnTick(float DeltaTime)
{
	bool bResult = Super::OnTick(DeltaTime);

	ALyraCharacter* LyraCharacter = GetLyraCharacterFromActorInfo();
	if (nullptr == LyraCharacter || !LyraCharacter->GetCapsuleComponent() || !LyraCharacter->GetMesh())
	{
		DiveEndAbility();
		return bResult;
	}

	ULyraAbilitySystemComponent* LyraAbilitySystemComponent = LyraCharacter->GetLyraAbilitySystemComponent();
	if (nullptr == LyraAbilitySystemComponent)
	{
		DiveEndAbility();
		return bResult;
	}

	ULyraCharacterMovementComponent* LyraCharacterMovementComponent = Cast<ULyraCharacterMovementComponent>(LyraCharacter->GetCharacterMovement());
	if (nullptr == LyraCharacterMovementComponent)
	{
		DiveEndAbility();
		return bResult;
	}

	const FNeonGameplayAbilityTargetData_Dive* DiveData = static_cast<const FNeonGameplayAbilityTargetData_Dive*>(CurrentEventData.TargetData.Get(0));
	if (nullptr == DiveData)
	{
		DiveEndAbility();
		return bResult;
	}
	
	if (bLerpWeight)
	{
		if (UVMM_AnimInstance* VMMAnimInstance = Cast<UVMM_AnimInstance>(LyraCharacter->GetMesh()->GetAnimInstance()))
		{
			const float SmoothSpeed = (LyraCharacter->GetNeonCharacterState().bPreFire || LyraCharacter->GetNeonCharacterState().bGunFire || LyraCharacter->GetNeonCharacterState().bHoldGun) ? DiveToCombatTargetedSpeed : DiveToTargetedSpeed;
			LerpWeight = FMath::FInterpTo(LerpWeight, 1.f, DeltaTime, SmoothSpeed);

			// ===== 添加AnimLayerWeight调用栈跟踪日志 =====
			NEON_UE_LOG(LyraCharacter, LogNeonHeroVmmAnimLayer, Verbose, TEXT("[动画层权重追踪] Dive::OnTick插值更新 - LerpWeight:%.3f -> 目标:1.0, SmoothSpeed:%.3f, DeltaTime:%.3f, 战斗状态:%d, 准备调用LerpAnimLayerWeight"),
				LerpWeight,
				SmoothSpeed,
				DeltaTime,
				(LyraCharacter->GetNeonCharacterState().bPreFire || LyraCharacter->GetNeonCharacterState().bGunFire || LyraCharacter->GetNeonCharacterState().bHoldGun) ? 1 : 0);
			// ===== 添加AnimLayerWeight调用栈跟踪日志结束 =====
			
			VMMAnimInstance->LerpAnimLayerWeight(LerpWeight);
			VMMAnimInstance->OverrideCurveValue("AimOffsetWeight", LerpWeight);

			if (FAnimWeight::IsFullWeight(LerpWeight))
			{
				// ===== 添加AnimLayerWeight调用栈跟踪日志 =====
				NEON_UE_LOG(LyraCharacter, LogNeonHeroVmmAnimLayer, Verbose, TEXT("[动画层权重追踪] Dive::OnTick插值完成 - LerpWeight已达到满权重1.0, 停止插值"));
				// ===== 添加AnimLayerWeight调用栈跟踪日志结束 =====
				
				LerpWeight = 0.f;
				bLerpWeight = false;
			}
			
		}
	}

	{
		OnTickDiveCollision(DeltaTime);
	}

	if (UNeonGameplayGlobalGameSetting::IsEnableDebugNeonCharacter())
	{
		FString Message = FString::Printf(TEXT("Dive->Tick->CharacterDiveStep:%d, ActorRotator:%s, DiffHeight:%f, CurAnimationRuntime:%f;\nRotationMode4GameplayTag:%s, InputDirection:%d, AngleDirection:%d, AnimMontage:%s\n"
			"CurrentGaitGameplayTag:%s, CurrentRotationModeGameplayTag:%s, CurrentStanceGameplayTag:%s"),
			(int32)CharacterDiveStep, *LyraCharacter->GetActorRotation().ToString(), DiffHeight, CurAnimationRuntime,
			*DiveData->RotationMode4GameplayTag.ToString(), (int32)DiveData->InputDirection, (int32)DiveData->AngleDirection, *DiveData->AnimMontage->GetName(),
			*LyraCharacter->GetCurrentGaitGameplayTag().ToString(), *LyraCharacter->GetCurrentRotationModeGameplayTag().ToString(), *LyraCharacter->GetCurrentStanceGameplayTag().ToString()
		);

#if ENABLE_VISUAL_LOG
		UE_VLOG(LyraCharacter, LogNeonBase, Log,
			TEXT("Dive->Tick->%lld, ActorRotation:%s"), GFrameCounter, *Message);
#endif

#if ENABLE_DRAW_DEBUG
#if WITH_EDITOR
		int32 MessageID = 1;
		GEngine->AddOnScreenDebugMessage(MessageID, -1.f, FColor::Green, Message);
#endif
#endif
		NEON_UE_LOG(this, LogNeonCharacterAbility, Log, TEXT("%s"), *Message);
	}
	
	{
		double CurPlatformRuntime = FPlatformTime::Seconds();
		double DiveDeltaTime = CurPlatformRuntime - DiveStartPlatformRuntime;

		// 优先使用动画时间
		if (UAnimInstance* AnimInstance = LyraCharacter->GetMesh()->GetAnimInstance())
		{
			if (FAnimMontageInstance* AnimMontageInstance = AnimInstance->GetActiveInstanceForMontage(DiveAnimMontage))
			{
				// 飞扑过程可能会出现动画切换
				CurAnimationRuntime = AnimMontageInstance->GetPosition();
			}
			else
			{
				// 保底时间
				CurAnimationRuntime += DeltaTime;
			}
		}

		// 超过动画过渡时间才允许让轴向飞扑切换为靶向
		if (CurAnimationRuntime >= EnableRotationModeTargetedTime)
		{
			LyraAbilitySystemComponent->SetLooseGameplayTagCount(UNeonGameplayGlobalGameSetting::GetStatusTagDiveBlockFire(), 0);

			if (!LyraCharacter->GetNeonCharacterState().bHoldGun)
			{
				// LyraAbilitySystemComponent->SetLooseGameplayTagCount(UNeonGameplayGlobalGameSetting::GetStatusTagMovementDiveDisableRotationMode(), 0);
			}
		}

		// FindFloorTime是保底时间检测跌落, bDive2FallCheck是蒙太奇动画通知开始检测
		// 通常FindFloorTime > 蒙太奇动画冬至bDive2FallCheck, 因为FindFloorTime是保底时间
		if (CurAnimationRuntime >= FindFloorTime || bDive2FallCheck)
		{
			switch (CharacterDiveStep)
			{
				// 新的飞扑方案只需要预测检测Falling/地面
			case ECharacterDiveStep::DiveStart:
			case ECharacterDiveStep::Dive2Fall:
				OnTickDiveRuntime(DeltaTime);
				break;
			default:
				break;
			}
		}
	}
	return bResult;
}

void UNeonGameplayAbility_Dive::OnTickDiveCollision(float DeltaTime)
{
	if (bMeshOffset)
	{
		return;
	}

	ALyraCharacter* LyraCharacter = GetLyraCharacterFromActorInfo();
	if (nullptr == LyraCharacter || !LyraCharacter->GetCapsuleComponent() || !LyraCharacter->GetMesh())
	{
		DiveEndAbility();
		return;
	}

	ULyraAbilitySystemComponent* LyraAbilitySystemComponent = LyraCharacter->GetLyraAbilitySystemComponent();
	if (nullptr == LyraAbilitySystemComponent)
	{
		DiveEndAbility();
		return;
	}

	ULyraCharacterMovementComponent* LyraCharacterMovementComponent = Cast<ULyraCharacterMovementComponent>(LyraCharacter->GetCharacterMovement());
	if (nullptr == LyraCharacterMovementComponent)
	{
		DiveEndAbility();
		return;
	}

	const FNeonGameplayAbilityTargetData_Dive* DiveData = static_cast<const FNeonGameplayAbilityTargetData_Dive*>(CurrentEventData.TargetData.Get(0));
	if (nullptr == DiveData)
	{
		DiveEndAbility();
		return;
	}

	FRotator ControlRotator = LyraCharacter->GetControlRotation();
	FVector Direction = DiveData->Direction;
	FRotator InputRotator = Direction.Rotation();
	FRotator DeltaRotator = UKismetMathLibrary::NormalizedDeltaRotator(ControlRotator, InputRotator);
	float Yaw = FMath::Abs(DeltaRotator.Yaw);

	EInputDirection InputDirection = EInputDirection::Forward;
	if (DeltaRotator.Yaw > 0)
	{
		if (DeltaRotator.Yaw <= 67.5f)
		{
			InputDirection = EInputDirection::Forward;
		}
		else if (DeltaRotator.Yaw <= 157.5)
		{
			InputDirection = EInputDirection::Left;

		}
		else
		{
			InputDirection = EInputDirection::Backward;
		}
	}
	else
	{
		if (Yaw <= 67.5f)
		{
			InputDirection = EInputDirection::Forward;
		}
		else if (Yaw <= 157.5f)
		{
			InputDirection = EInputDirection::Right;
		}
		else
		{
			InputDirection = EInputDirection::Backward;
		}
	}

	ECollisionChannel TraceChannel = ECC_Visibility;
	TArray<AActor*> ActorsToIgnore;
	ActorsToIgnore.Add(LyraCharacter);
	EDrawDebugTrace::Type TraceType = (bDebug ? EDrawDebugTrace::ForDuration : EDrawDebugTrace::None);
	FHitResult OutHit;

	FRotator R = Direction.Rotation();
	R.Pitch = 0.f;
	R.Roll = 0.f;
	R.Normalize();

	FVector ActorLocation = LyraCharacter->GetActorLocation();
	FVector CheckLocation = ActorLocation + R.Vector() * CollisionCheckDistance;

	if (UKismetSystemLibrary::SphereTraceSingle(GetWorld(), ActorLocation, CheckLocation, 35.f, UEngineTypes::ConvertToTraceType(TraceChannel), false, ActorsToIgnore, TraceType, OutHit, true, FLinearColor::Blue, FLinearColor::Red))
	{
		if (OutHit.bBlockingHit)
		{
			FString InputDirectionStr("INVALID");
			FVector OldMeshRelativeLocation = LyraCharacter->GetMesh()->GetRelativeLocation();
			FVector NewMeshRelativeLocation = FVector::ZeroVector;
			switch (InputDirection)
			{
			case EInputDirection::Forward:
			{
				NewMeshRelativeLocation.X = CollisionHorizontaMeshOffset.X;
				InputDirectionStr = "Forward";
			}
			break;
			case EInputDirection::Left:
			{
				NewMeshRelativeLocation.Y -= CollisionHorizontaMeshOffset.Y;
				InputDirectionStr = "Left";
			}
			break;
			case EInputDirection::Right:
			{
				NewMeshRelativeLocation.Y = CollisionHorizontaMeshOffset.Y;
				InputDirectionStr = "Right";
			}
			break;
			case EInputDirection::Backward:
			{
				NewMeshRelativeLocation.X -= CollisionHorizontaMeshOffset.X;
				InputDirectionStr = "Backward";
			}
			break;
			default:
				break;
			}
			// FString InputDirectionStr = UVMM_Library::GetInputDirectionString(InputDirection);
			// NEON_UE_LOG(this, LogNeonCharacterAbility, Log, TEXT("UNeonGameplayAbility_Dive::OnTick SphereTraceSingle %lld, InputDirection:%s, NewMeshRelativeLocation:%s"), GFrameCounter, *InputDirectionStr, *NewMeshRelativeLocation.ToString());

			NewMeshRelativeLocation.Z = OldMeshRelativeLocation.Z;
			LyraCharacter->GetMesh()->SetRelativeLocation(NewMeshRelativeLocation);
			LyraCharacter->SetDiveCollisionHorizontaMeshOffset(NewMeshRelativeLocation);

			bMeshOffset = true;
		}
	}
}

void UNeonGameplayAbility_Dive::OnCharacterDiveStepEvent(AActor* Actor, ECharacterDiveStep DiveStep)
{
	ALyraCharacter* LyraCharacter = Cast<ALyraCharacter>(Actor);
	if (nullptr == LyraCharacter)
	{
		return;
	}

	if (UNeonGameplayGlobalGameSetting::IsEnableDebugNeonCharacter())
	{
		NEON_UE_LOG(this, LogNeonCharacterAbility, Log, TEXT("Dive->OnCharacterDiveStepEvent DiveStep:%d, %lld, Net:%s"), DiveStep, GFrameCounter, GetWorld()->GetNetMode() == NM_DedicatedServer ? TEXT("Server") : TEXT("Client"));
#if ENABLE_VISUAL_LOG
		UE_VLOG(LyraCharacter, LogNeonBase, Log,
			TEXT("Dive->OnCharacterDiveStepEvent DiveStep:%d, %lld, Net:%s"), DiveStep, GFrameCounter, GetWorld()->GetNetMode() == NM_DedicatedServer ? TEXT("Server") : TEXT("Client"));
#endif
	}

	ALyraPlayerState* LyraPlayerState = LyraCharacter->GetLyraPlayerState();
	if (nullptr == LyraPlayerState)
	{
		return;
	}

	ULyraCharacterMovementComponent* LyraCharacterMovementComponent = Cast<ULyraCharacterMovementComponent>(LyraCharacter->GetCharacterMovement());
	if (nullptr == LyraCharacterMovementComponent)
	{
		return;
	}

	{
		// 飞扑使用新方案
		if (DiveStep == ECharacterDiveStep::Dive2Land)
		{
			LyraCharacter->SetStance4GameplayTag(UNeonGameplayGlobalGameSetting::GetLocomotionStanceProne());

			if (nullptr != LyraCharacter->GetMesh())
			{
				if (UVMM_AnimInstance* VMMAnimInstance = Cast<UVMM_AnimInstance>(LyraCharacter->GetMesh()->GetAnimInstance()))
				{
					VMMAnimInstance->PredictAnimLayerWeight();
				}
			}
		}
		else if (DiveStep == ECharacterDiveStep::Dive2Fall)
		{
			// 兼容老飞扑
			bDive2FallCheck = true;
			LyraCharacterMovementComponent->SetEnableDiveGravity(true);
		}
		else if (DiveStep == ECharacterDiveStep::DiveANStartFindFloor)
		{
			bDive2FallCheck = true;
			LyraCharacterMovementComponent->SetEnableDiveGravity(true);
		}
		else if (DiveStep == ECharacterDiveStep::DiveFallInheritSpeed)
		{
			// 飞扑落下继承速度事件, 事件是动画通知的Tick触发, 继承一次
			if (bDiveFallInheritSpeed)
			{
				return;
			}

			bDiveFallInheritSpeed = true;
			
			FVector LastRootMotionVelocity = LyraCharacterMovementComponent->GetLastRootMotionVelocity();
			if (LastRootMotionVelocity.Size2D() >= DefaultDive2FallHorizontalSpeed)
			{
				if (FMath::Abs(LastRootMotionVelocity.Z) < FMath::Abs(Dive2FallInheritMinGravitySpeed))
				{
					LastRootMotionVelocity.Z = -FMath::Abs(Dive2FallInheritMinGravitySpeed);
				}
			}
			LyraCharacterMovementComponent->SetDive2FallInheritVelocity(LastRootMotionVelocity);

			if (UNeonGameplayGlobalGameSetting::IsEnableDebugNeonCharacter())
			{
				NEON_UE_LOG(this, LogNeonCharacterAbility, Log, TEXT("Dive->OnCharacterDiveStepEvent DiveStep:%d, %lld, DiveFallInheritSpeed, LastRootMotionVelocity:%s"), DiveStep, GFrameCounter, *LastRootMotionVelocity.ToString());
#if ENABLE_VISUAL_LOG
				UE_VLOG(LyraCharacter, LogNeonBase, Log,
					TEXT("Dive->OnCharacterDiveStepEvent DiveStep:%d, %lld, DiveFallInheritSpeed, LastRootMotionVelocity:%s"), DiveStep, GFrameCounter, *LastRootMotionVelocity.ToString());
#endif
			}
		}
		else if (DiveStep == ECharacterDiveStep::DiveANGotoFalling)
		{
			// 进入跌落
			if (UNeonGameplayGlobalGameSetting::IsEnableDebugNeonCharacter())
			{
				NEON_UE_LOG(this, LogNeonCharacterAbility, Log, TEXT("Dive->OnCharacterDiveStepEvent DiveANGotoFalling %lld, StartActorLocation:%s, OutActorLocation:%s, DiffHeight:%f "),
					GFrameCounter, *StartDiveLocation.ToString(), *LyraCharacter->GetActorLocation().ToString(), StartDiveLocation.Z - LyraCharacter->GetActorLocation().Z);

#if ENABLE_VISUAL_LOG
				UE_VLOG(LyraCharacter, LogNeonBase, Log,
					TEXT("Dive->OnCharacterDiveStepEvent DiveANGotoFalling %lld, StartActorLocation:%s, OutActorLocation:%s, DiffHeight:%f "),
					GFrameCounter, *StartDiveLocation.ToString(), *LyraCharacter->GetActorLocation().ToString(), StartDiveLocation.Z - LyraCharacter->GetActorLocation().Z);
#endif
			}

			SendGameplayEventDive2Ragdoll(FloorHitResult);
			return;

			// PlayDive2Fall();
		}
		else if (DiveStep == ECharacterDiveStep::Dive2ProneStand)
		{
			if (!LyraCharacter->IsLocallyControlled())
			{
				return;
			}

			if (LyraCharacter->GetNeonCharacterState().DiveStep != (int)ECharacterDiveStep::Fall2Land)
			{
				return;
			}

			const FNeonGameplayAbilityTargetData_Dive* DiveData = static_cast<const FNeonGameplayAbilityTargetData_Dive*>(CurrentEventData.TargetData.Get(0));
			if (nullptr == DiveData)
			{
				DiveEndAbility();
				return;
			}

			// 在这个事件下有输入, 立刻进入匍匐起身
			if (!LyraCharacterMovementComponent->HasValidPlayerInput())
			{
				return;
			}

			DiveEndAbility(true);

			FNeonGameplayAbilityTargetData_Prone* ProneData = new FNeonGameplayAbilityTargetData_Prone();

			FGameplayEventData NewEventData;
			FGameplayAbilityTargetDataHandle TargetData;;
			TargetData.Add(ProneData);
			NewEventData.TargetData = TargetData;

			ProneData->bIsDive2Prone = true;
			ProneData->DiveAngleDirection = DiveData->AngleDirection;
			ProneData->DiveInputDirection = DiveData->InputDirection;
			ProneData->bProne2LandOver = true;
			ProneData->AnimMontage = DiveAnimMontage;

			SendGameplayEvent(UNeonGameplayGlobalGameSetting::GetTriggerTagProne(), NewEventData);
			return;
		}
	}
}

void UNeonGameplayAbility_Dive::OnTickDiveRuntime(float DeltaTime)
{
	ALyraCharacter* LyraCharacter = GetLyraCharacterFromActorInfo();
	if (nullptr == LyraCharacter || nullptr == LyraCharacter->GetCapsuleComponent())
	{
		DiveEndAbility();
		return;
	}

	if (UNeonGameplayGlobalGameSetting::IsEnableDebugNeonCharacter())
	{
		NEON_UE_LOG(this, LogNeonCharacterAbility, Log, TEXT("Dive->OnTickDiveRuntime %lld, Net:%s, ActorLocation:%s"), GFrameCounter, GetWorld()->GetNetMode() == NM_DedicatedServer ? TEXT("Server") : TEXT("Client"), *LyraCharacter->GetActorLocation().ToString());

#if ENABLE_VISUAL_LOG
		UE_VLOG(LyraCharacter, LogNeonBase, Log,
			TEXT("Dive->OnTickDiveRuntime %lld, Net:%s, ActorLocation:%s"), GFrameCounter, GetWorld()->GetNetMode() == NM_DedicatedServer ? TEXT("Server") : TEXT("Client"), *LyraCharacter->GetActorLocation().ToString());
#endif
	}

	ALyraPlayerState* LyraPlayerState = LyraCharacter->GetLyraPlayerState();
	if (nullptr == LyraPlayerState)
	{
		DiveEndAbility();
		return;
	}

	ULyraCharacterMovementComponent* LyraCharacterMovementComponent = Cast<ULyraCharacterMovementComponent>(LyraCharacter->GetCharacterMovement());
	if (nullptr == LyraCharacterMovementComponent)
	{
		DiveEndAbility();
		return;
	}

	const FNeonGameplayAbilityTargetData_Dive* DiveData = static_cast<const FNeonGameplayAbilityTargetData_Dive*>(CurrentEventData.TargetData.Get(0));
	if (nullptr == DiveData)
	{
		DiveEndAbility();
		return;
	}

	FVector ActorLocation = LyraCharacter->GetActorLocation();
	float CurrentDiffHeight = StartDiveLocation.Z - ActorLocation.Z;
	float CapsuleHalfHeight = LyraCharacter->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();

	FHitResult TmpHitResult(1.f);
	FVector TmpFloorLocation = FVector::ZeroVector;
	bool bDive2Floor = false;
	if (LyraCharacter->NeonFindFloor(TmpFloorLocation, 0, TmpHitResult))
	{
		if (ActorLocation.Z - TmpFloorLocation.Z <= Dive2FloorHeight)
		{
			bDive2Floor = true;
		}
	}
	else
	{
		// 当地面不可行走, 判断是否检测到block
		if (TmpHitResult.bBlockingHit)
		{
			if (ActorLocation.Z - (TmpHitResult.ImpactPoint.Z + CapsuleHalfHeight) <= Dive2FloorHeight)
			{
				bDive2Floor = true;
			}

		}
	}

	if (!bDive2Floor)
	{
		if (nullptr != FallHeight2AngleCurve)
		{
			float RollAngle = FallHeight2AngleCurve->GetFloatValue(CurrentDiffHeight);
			if (nullptr != LyraCharacter->GetMesh())
			{
				FRotator MeshRelativeRotation = LyraCharacter->GetMesh()->GetRelativeRotation();
				MeshRelativeRotation.Roll = RollAngle;
				LyraCharacter->GetMesh()->SetRelativeRotation(MeshRelativeRotation);
			}
		}
	}

	if (CurrentDiffHeight <= FallDownArray[0])
	{
		if (UNeonGameplayGlobalGameSetting::IsEnableDebugNeonCharacter())
		{
			NEON_UE_LOG(this, LogNeonCharacterAbility, Log, TEXT("Dive->OnTickDiveRuntime CurrentDiffHeight <= FallDownArray[0] %lld, Net:%s"),
				GFrameCounter, GetWorld()->GetNetMode() == NM_DedicatedServer ? TEXT("Server") : TEXT("Client"));

#if ENABLE_VISUAL_LOG
			UE_VLOG(LyraCharacter, LogNeonBase, Log,
				TEXT("Dive->OnTickDiveRuntime CurrentDiffHeight <= FallDownArray[0] %lld, Net:%s"),
				GFrameCounter, GetWorld()->GetNetMode() == NM_DedicatedServer ? TEXT("Server") : TEXT("Client"));
#endif
		}

		if (bDive2Floor)
		{
			// 理论上最后会找到地面
			if (UNeonGameplayGlobalGameSetting::IsEnableDebugNeonCharacter())
			{
				NEON_UE_LOG(this, LogNeonCharacterAbility, Log, TEXT("Dive->OnTickDiveRuntime DiffHeight <= FallDownArray[0] %lld, Net:%s, ActorLocation:%s, TmpFloorLocation:%s"),
					GFrameCounter, GetWorld()->GetNetMode() == NM_DedicatedServer ? TEXT("Server") : TEXT("Client"), *StartDiveLocation.ToString(), *TmpFloorLocation.ToString());

#if ENABLE_VISUAL_LOG
				UE_VLOG(LyraCharacter, LogNeonBase, Log,
					TEXT("Dive->OnTickDiveRuntime DiffHeight <= FallDownArray[0] %lld, Net:%s, ActorLocation:%s, TmpFloorLocation:%s"),
					GFrameCounter, GetWorld()->GetNetMode() == NM_DedicatedServer ? TEXT("Server") : TEXT("Client"), * StartDiveLocation.ToString(), * TmpFloorLocation.ToString());
#endif
			}

			LyraCharacter->PlayDiveEffects(TmpHitResult, true, LandEffectAttachSocket, LandEffectTime, Dive2LandAudioEvent);
			// 广播飞扑落地
			LyraCharacterMovementComponent->OnDiveLanded.Broadcast();

			// 飞扑状态切换, 接落地动画
			PlayFall2Land();
			return;
		}
		else if (CurrentDiffHeight < 0.f)
		{
			// 当飞扑先进入Fall, 又上坡导致当前高度小于
			NEON_UE_LOG(this, LogNeonCharacterAbility, Warning, TEXT("Dive->OnTickDiveRuntime, CurrentDiffHeight < 0.f"));
		}
	}
	else if (CurrentDiffHeight <= FallDownArray[1])
	{
		if (UNeonGameplayGlobalGameSetting::IsEnableDebugNeonCharacter())
		{
			NEON_UE_LOG(this, LogNeonCharacterAbility, Log, TEXT("Dive->OnTickDiveRuntime CurrentDiffHeight <= FallDownArray[2] %lld, Net:%s"),
				GFrameCounter, GetWorld()->GetNetMode() == NM_DedicatedServer ? TEXT("Server") : TEXT("Client"));

#if ENABLE_VISUAL_LOG
			UE_VLOG(LyraCharacter, LogNeonBase, Log,
				TEXT("Dive->OnTickDiveRuntime CurrentDiffHeight <= FallDownArray[2] %lld, Net:%s"),
				GFrameCounter, GetWorld()->GetNetMode() == NM_DedicatedServer ? TEXT("Server") : TEXT("Client"));
#endif
		}

		// 如果是前向的, 要接翻滚
		if (bDive2Floor)
		{
			// 广播飞扑落地
			LyraCharacterMovementComponent->OnDiveLanded.Broadcast();

			if (UNeonGameplayGlobalGameSetting::IsEnableDebugNeonCharacter())
			{
				NEON_UE_LOG(this, LogNeonCharacterAbility, Log, TEXT("Dive->OnTickDiveRuntime CurrentDiffHeight <= FallDownArray[1] %lld, Net:%s, ActorLocation:%s, TmpFloorLocation:%s"),
					GFrameCounter, GetWorld()->GetNetMode() == NM_DedicatedServer ? TEXT("Server") : TEXT("Client"), *ActorLocation.ToString(), *TmpFloorLocation.ToString());

#if ENABLE_VISUAL_LOG
				UE_VLOG(LyraCharacter, LogNeonBase, Log,
					TEXT("Dive->OnTickDiveRuntime CurrentDiffHeight <= FallDownArray[1] %lld, Net:%s, ActorLocation:%s, TmpFloorLocation:%s"),
					GFrameCounter, GetWorld()->GetNetMode() == NM_DedicatedServer ? TEXT("Server") : TEXT("Client"), * ActorLocation.ToString(), * TmpFloorLocation.ToString());
#endif
			}

			LyraCharacter->PlayDiveEffects(TmpHitResult, true, LandEffectAttachSocket, LandEffectTime, Dive2LandAudioEvent);
			// 广播飞扑落地
			LyraCharacterMovementComponent->OnDiveLanded.Broadcast();

			if (DiveData->AngleDirection == EAngleDirection::ForwardLF || DiveData->AngleDirection == EAngleDirection::ForwardRF)
			{
				if (TmpHitResult.bBlockingHit && false)
				{
					// 接翻滚
					// DiveEndAbility(true)
					return;
				}
			}

			// 飞扑状态切换, 接落地动画
			PlayFall2Land();
			return;
		}
	}
	else if (CurrentDiffHeight <= FallDownArray[2])
	{
		if (UNeonGameplayGlobalGameSetting::IsEnableDebugNeonCharacter())
		{
			NEON_UE_LOG(this, LogNeonCharacterAbility, Log, TEXT("Dive->OnTickDiveRuntime CurrentDiffHeight <= FallDownArray[2] %lld, Net:%s, "), GFrameCounter, GetWorld()->GetNetMode() == NM_DedicatedServer ? TEXT("Server") : TEXT("Client"));
#if ENABLE_VISUAL_LOG
			UE_VLOG(LyraCharacter, LogNeonBase, Log,
				TEXT("Dive->OnTickDiveRuntime CurrentDiffHeight <= FallDownArray[2] %lld, Net:%s, "), GFrameCounter, GetWorld()->GetNetMode() == NM_DedicatedServer ? TEXT("Server") : TEXT("Client"));
#endif
		}

		// 飞扑落下到布娃娃
		if (bDive2Floor)
		{
			if (GetWorld()->GetNetMode() != NM_DedicatedServer)
			{
				if (TmpHitResult.bBlockingHit)
				{
					if (UNeonGameplayGlobalGameSetting::IsEnableDebugNeonCharacter())
					{
						NEON_UE_LOG(this, LogNeonCharacterAbility, Log, TEXT("Dive->OnTickDiveRuntime CurrentDiffHeight <= FallDownArray[2] %lld, Net:%s, ActorLocation:%s, TmpFloorLocation:%s"),
							GFrameCounter, GetWorld()->GetNetMode() == NM_DedicatedServer ? TEXT("Server") : TEXT("Client"), *ActorLocation.ToString(), *TmpFloorLocation.ToString());

#if ENABLE_VISUAL_LOG
						UE_VLOG(LyraCharacter, LogNeonBase, Log,
							TEXT("Dive->OnTickDiveRuntime CurrentDiffHeight <= FallDownArray[2] %lld, Net:%s, ActorLocation:%s, TmpFloorLocation:%s"),
							GFrameCounter, GetWorld()->GetNetMode() == NM_DedicatedServer ? TEXT("Server") : TEXT("Client"), * ActorLocation.ToString(), * TmpFloorLocation.ToString());
#endif
					}
					// 广播飞扑落地
					LyraCharacterMovementComponent->OnDiveLanded.Broadcast();

					LyraCharacter->PlayDiveEffects(TmpHitResult, true, LandEffectAttachSocket, LandEffectTime, Dive2LandAudioEvent);

					// 接布娃娃
					SendGameplayEventDive2Ragdoll(FloorHitResult);
					return;
				}
			}
		}

	}
	else
	{
		if (UNeonGameplayGlobalGameSetting::IsEnableDebugNeonCharacter())
		{
			NEON_UE_LOG(this, LogNeonCharacterAbility, Log, TEXT("Dive->OnTickDiveRuntime CurrentDiffHeight > FallDownArray[2] %lld, Net:%s, "), GFrameCounter, GetWorld()->GetNetMode() == NM_DedicatedServer ? TEXT("Server") : TEXT("Client"));

#if ENABLE_VISUAL_LOG
			UE_VLOG(LyraCharacter, LogNeonBase, Log,
				TEXT("Dive->OnTickDiveRuntime CurrentDiffHeight > FallDownArray[2] %lld, Net:%s, "), GFrameCounter, GetWorld()->GetNetMode() == NM_DedicatedServer ? TEXT("Server") : TEXT("Client"));
#endif
		}

		// 飞扑落下到死亡, 死亡逻辑接UNeonGameplayAbility_FallDamage那边的死亡流程
		// 所以这里先继续调用布娃娃逻辑
		DiveEndAbility();
		if (bDive2Floor)
		{ 
			if (GetWorld()->GetNetMode() != NM_DedicatedServer)
			{
				if (TmpHitResult.bBlockingHit)
				{
					if (UNeonGameplayGlobalGameSetting::IsEnableDebugNeonCharacter())
					{
						NEON_UE_LOG(this, LogNeonCharacterAbility, Log, TEXT("Dive->OnTickDive2Fall CurrentDiffHeight > FallDownArray[2] %lld, Net:%s, ActorLocation:%s, TmpFloorLocation:%s"),
							GFrameCounter, GetWorld()->GetNetMode() == NM_DedicatedServer ? TEXT("Server") : TEXT("Client"), *ActorLocation.ToString(), *TmpFloorLocation.ToString());

#if ENABLE_VISUAL_LOG
						UE_VLOG(LyraCharacter, LogNeonBase, Log,
							TEXT("Dive->OnTickDive2Fall CurrentDiffHeight > FallDownArray[2] %lld, Net:%s, ActorLocation:%s, TmpFloorLocation:%s"),
							GFrameCounter, GetWorld()->GetNetMode() == NM_DedicatedServer ? TEXT("Server") : TEXT("Client"), * ActorLocation.ToString(), * TmpFloorLocation.ToString());
#endif
					}
					// 广播飞扑落地
					LyraCharacterMovementComponent->OnDiveLanded.Broadcast();
					LyraCharacter->PlayDiveEffects(TmpHitResult, true, LandEffectAttachSocket, LandEffectTime, Dive2LandAudioEvent);

					// 接布娃娃
					SendGameplayEventDive2Ragdoll(FloorHitResult);
					return;
				}
			}
		}
	}
}

void UNeonGameplayAbility_Dive::PlayDive2FloorEffects(FHitResult& HitResult)
{
	ALyraCharacter* LyraCharacter = GetLyraCharacterFromActorInfo();
	if (nullptr == LyraCharacter)
	{
		return;
	}
	
	const FNeonGameplayAbilityTargetData_Dive* DiveData = static_cast<const FNeonGameplayAbilityTargetData_Dive*>(CurrentEventData.TargetData.Get(0));
	if (nullptr == DiveData)
	{
		return;
	}

	FVector Dive2LandLocation = HitResult.ImpactPoint;
	FRotator DiveRotator = DiveData->Direction.Rotation();
	DiveRotator.Pitch = 0.f;
	DiveRotator.Roll = 0.f;
	DiveRotator.Normalize();
	Dive2LandLocation += DiveRotator.Vector() * LandAudioLocationOffset;
	HitResult.ImpactPoint = Dive2LandLocation;

	LyraCharacter->PlayDiveEffects(HitResult, true, LandEffectAttachSocket, LandEffectTime, Dive2LandAudioEvent);
}

bool UNeonGameplayAbility_Dive::PlayDiveStart()
{
	const FNeonGameplayAbilityTargetData_Dive* DiveData = static_cast<const FNeonGameplayAbilityTargetData_Dive*>(CurrentEventData.TargetData.Get(0));
	if (nullptr == DiveData)
	{
		NEON_UE_LOG(this, LogNeonCharacterAbility, Warning, TEXT("Dive->PlayDiveStart, DiveData == nullptr"));
		return false;
	}
	
	ALyraCharacter* LyraCharacter = GetLyraCharacterFromActorInfo();
    if (!LyraCharacter)
    {
    	NEON_UE_LOG(this, LogNeonCharacterAbility, Warning, TEXT("Dive->PlayDiveStart, LyraCharacter == nullptr"));
    	return false;
    }

	FGameplayTagContainer EventTags;
	UNeonAbilityTask_PlayPredictionMontageWaitForEvent* AbilityTask_PlayMontageAndWait = UNeonAbilityTask_PlayPredictionMontageWaitForEvent::PlayMontageAndWaitForEvent(this, FName(TEXT("CharacterDiveStart")), DiveData->AnimMontage, EventTags, MontagePlayRate);
	AbilityTaskDiveStart = AbilityTask_PlayMontageAndWait;

	// @muchen
	FPredictionMontageInfo& MontageInfo = AbilityTask_PlayMontageAndWait->GetMontageInfo_Mutable();
	
	// 原本的基础播放参数
	MontageInfo.PlayRate = MontagePlayRate;
	MontageInfo.bNetStopAll = true;

	// 设置 Gameplay Tags,确保 UpdateLocomotionData 能正确工作, 这里的设置参考ActivateAbility函数
	MontageInfo.GaitGameplayTag = LyraCharacter->GetCurrentGaitGameplayTag();
	MontageInfo.RotationModeGameplayTag = DiveData->RotationMode4GameplayTag; 
	MontageInfo.StanceGameplayTag = UNeonGameplayGlobalGameSetting::GetLocomotionStanceDive(); 
	
	NEON_UE_LOG(this, LogNeonCharacterAbility, Verbose, 
		TEXT("Dive->PlayDiveStart - MontageInfo: LocalID=%d, Montage=%s, Gait=%s, RotationMode=%s, Stance=%s"),
		MontageInfo.LocalID,
		*GetNameSafe(MontageInfo.AnimMontage),
		*MontageInfo.GaitGameplayTag.ToString(),
		*MontageInfo.RotationModeGameplayTag.ToString(),
		*MontageInfo.StanceGameplayTag.ToString());

	AbilityTask_PlayMontageAndWait->OnCompleted.AddDynamic(this, &UNeonGameplayAbility_Dive::OnDiveStartMontageBlendOut);
	AbilityTask_PlayMontageAndWait->OnBlendOut.AddDynamic(this, &UNeonGameplayAbility_Dive::OnDiveStartMontageBlendOut);
	AbilityTask_PlayMontageAndWait->OnCancelled.AddDynamic(this, &UNeonGameplayAbility_Dive::OnDiveStartMontageBlendOut);
	AbilityTask_PlayMontageAndWait->OnInterrupted.AddDynamic(this, &UNeonGameplayAbility_Dive::OnDiveStartMontageBlendOut);


	AbilityTask_PlayMontageAndWait->Activate();

	return true;
}

bool UNeonGameplayAbility_Dive::PlayDive2Fall()
{
	ALyraCharacter* LyraCharacter = GetLyraCharacterFromActorInfo();
	if (nullptr == LyraCharacter)
	{
		NEON_UE_LOG(this, LogNeonCharacterAbility, Warning, TEXT("Dive->PlayDive2Fall, LyraCharacter == nullptr"));
		DiveEndAbility();
		return false;
	}

	ULyraCharacterMovementComponent* LyraCharacterMovementComponent = Cast<ULyraCharacterMovementComponent>(LyraCharacter->GetCharacterMovement());
	if (nullptr == LyraCharacterMovementComponent)
	{
		NEON_UE_LOG(this, LogNeonCharacterAbility, Warning, TEXT("Dive->PlayDive2Fall, LyraCharacterMovementComponent == nullptr"));
		DiveEndAbility();
		return false;
	}

	const FNeonGameplayAbilityTargetData_Dive* DiveData = static_cast<const FNeonGameplayAbilityTargetData_Dive*>(CurrentEventData.TargetData.Get(0));
	if (nullptr == DiveData)
	{
		NEON_UE_LOG(this, LogNeonCharacterAbility, Warning, TEXT("Dive->PlayDive2Fall, DiveData == nullptr"));
		DiveEndAbility();
		return false;
	}

	CharacterDiveStep = ECharacterDiveStep::Dive2Fall;
	LyraCharacter->GetNeonCharacterState().DiveStep = (int32)CharacterDiveStep;
	LyraCharacterMovementComponent->SetEnableDiveGravity(true);

	UAnimMontage* OutAnimMontage = nullptr;
	FDiveInputFilter DiveInputFilter;

	DiveInputFilter.HeroID = bUseDefaultHeroID ? DefaultHeroID : LyraCharacter->GetLyraPlayerState()->GetRealHeroID();
	DiveInputFilter.AngleDirection = LyraCharacter->IsPivotalRotationMode4GameplayTag() ? EAngleDirection::ForwardLF : DiveData->AngleDirection;
	DiveInputFilter.RotationMode.AddTag(LyraCharacter->GetCurrentRotationModeGameplayTag());
	DiveInputFilter.PivotalDiveStart2Targeted = false;
	DiveInputFilter.CharacterDiveStep = CharacterDiveStep;

	FDiveOutputFilter DiveOutputFilter;
	OutAnimMontage = EvaluateDiveMontage(DiveInputFilter, DiveOutputFilter, LyraCharacter);

	if (nullptr == OutAnimMontage)
	{
		NEON_UE_LOG(this, LogNeonCharacterAbility, Warning, TEXT("Dive->OnDiveStartMontageBlendOut, bUseDiveChooserTable, OutAnimMontage Failure, DiveInputFilter:%s"), *DiveInputFilter.ToString());
		DiveEndAbility();
		return false;
	}

	ClearAbilityTask();

	FGameplayTagContainer EventTags;
	UNeonAbilityTask_PlayPredictionMontageWaitForEvent* AbilityTask_PlayMontageAndWait
		= UNeonAbilityTask_PlayPredictionMontageWaitForEvent::PlayMontageAndWaitForEvent(this, FName(TEXT("CharacterDive2Fall")), OutAnimMontage, EventTags, MontagePlayRate);
	AbilityTask_PlayMontageAndWait->GetMontageInfo_Mutable().PlayRate = MontagePlayRate;

	AbilityTaskDive2Fall = AbilityTask_PlayMontageAndWait;
	AbilityTask_PlayMontageAndWait->OnCompleted.AddDynamic(this, &UNeonGameplayAbility_Dive::OnDive2FallMontageBlendOut);
	AbilityTask_PlayMontageAndWait->OnBlendOut.AddDynamic(this, &UNeonGameplayAbility_Dive::OnDive2FallMontageBlendOut);
	AbilityTask_PlayMontageAndWait->OnCancelled.AddDynamic(this, &UNeonGameplayAbility_Dive::OnDive2FallMontageBlendOut);
	AbilityTask_PlayMontageAndWait->OnInterrupted.AddDynamic(this, &UNeonGameplayAbility_Dive::OnDive2FallMontageBlendOut);
	AbilityTask_PlayMontageAndWait->Activate();
	return true;
}

bool UNeonGameplayAbility_Dive::PlayFall2Land()
{
	ALyraCharacter* LyraCharacter = GetLyraCharacterFromActorInfo();
	if (nullptr == LyraCharacter)
	{
		NEON_UE_LOG(this, LogNeonCharacterAbility, Warning, TEXT("Dive->PlayFall2Land, LyraCharacter == nullptr"));
		DiveEndAbility();
		return false;
	}

	const FNeonGameplayAbilityTargetData_Dive* DiveData = static_cast<const FNeonGameplayAbilityTargetData_Dive*>(CurrentEventData.TargetData.Get(0));
	if (nullptr == DiveData)
	{
		NEON_UE_LOG(this, LogNeonCharacterAbility, Warning, TEXT("Dive->PlayFall2Land, DiveData == nullptr"));
		DiveEndAbility();
		return false;
	}

	StartLandLocation = LyraCharacter->GetActorLocation();
	if (UNeonGameplayGlobalGameSetting::IsEnableDebugNeonCharacter())
	{
		NEON_UE_LOG(this, LogNeonCharacterAbility, Log, TEXT("Dive->PlayFall2Land, Start->Land, %lld, Distance:%f, ActorLocation:%s"), GFrameCounter, (StartDiveLocation - StartLandLocation).Size2D(), *StartLandLocation.ToString());

#if ENABLE_VISUAL_LOG
		UE_VLOG(LyraCharacter, LogNeonBase, Log,
			TEXT("Dive->PlayFall2Land, Start->Land, %lld, Distance:%f, ActorLocation:%s"), GFrameCounter, (StartDiveLocation - StartLandLocation).Size2D(), *StartLandLocation.ToString());
#endif
	}

	// 飞扑状态切换, 接落地动画
	CharacterDiveStep = ECharacterDiveStep::Fall2Land;
	LyraCharacter->GetNeonCharacterState().DiveStep = (int32)CharacterDiveStep;

	UAnimMontage* OutAnimMontage = nullptr;

	FDiveInputFilter DiveInputFilter;
	DiveInputFilter.HeroID = bUseDefaultHeroID ? DefaultHeroID : LyraCharacter->GetLyraPlayerState()->GetRealHeroID();
	DiveInputFilter.AngleDirection = DiveData->RotationMode4GameplayTag == UNeonGameplayGlobalGameSetting::GetLocomotionRotationModePivotal() ? EAngleDirection::ForwardLF : DiveData->AngleDirection;
	DiveInputFilter.RotationMode.AddTag(LyraCharacter->GetCurrentRotationModeGameplayTag());
	DiveInputFilter.PivotalDiveStart2Targeted = false;
	DiveInputFilter.CharacterDiveStep = CharacterDiveStep;

	FDiveOutputFilter DiveOutputFilter;
	OutAnimMontage = EvaluateDiveMontage(DiveInputFilter, DiveOutputFilter, LyraCharacter);

	if (nullptr == OutAnimMontage)
	{
		NEON_UE_LOG(this, LogNeonCharacterAbility, Warning, TEXT("Dive->PlayFall2Land, OutAnimMontage Failure, DiveInputFilter:%s"), *DiveInputFilter.ToString());
		DiveEndAbility();
		return false;
	}

	ClearAbilityTask();

	DiveAnimMontage = OutAnimMontage;

	FGameplayTagContainer EventTags;
	UNeonAbilityTask_PlayPredictionMontageWaitForEvent* AbilityTask_PlayMontageAndWait
		= UNeonAbilityTask_PlayPredictionMontageWaitForEvent::PlayMontageAndWaitForEvent(this, FName(TEXT("CharacterDive2Fall")), OutAnimMontage, EventTags, MontagePlayRate);
	AbilityTask_PlayMontageAndWait->GetMontageInfo_Mutable().PlayRate = MontagePlayRate;

	AbilityTaskDive2Fall = AbilityTask_PlayMontageAndWait;
	AbilityTask_PlayMontageAndWait->OnCompleted.AddDynamic(this, &UNeonGameplayAbility_Dive::OnDiveFall2LandBlendOut);
	AbilityTask_PlayMontageAndWait->OnBlendOut.AddDynamic(this, &UNeonGameplayAbility_Dive::OnDiveFall2LandBlendOut);
	AbilityTask_PlayMontageAndWait->OnCancelled.AddDynamic(this, &UNeonGameplayAbility_Dive::OnDiveFall2LandBlendOut);
	AbilityTask_PlayMontageAndWait->OnInterrupted.AddDynamic(this, &UNeonGameplayAbility_Dive::OnDiveFall2LandBlendOut);
	AbilityTask_PlayMontageAndWait->Activate();

	return true;
}

bool UNeonGameplayAbility_Dive::PlayPivotal2Targeted()
{
	ALyraCharacter* LyraCharacter = GetLyraCharacterFromActorInfo();
	if (nullptr == LyraCharacter)
	{
		NEON_UE_LOG(this, LogNeonCharacterAbility, Warning, TEXT("Dive->PlayPivotal2Targeted, LyraCharacter == nullptr"));
		return false;
	}

	ALyraPlayerState* LyraPlayerState = Cast<ALyraPlayerState>(LyraCharacter->GetPlayerState());
	if (nullptr == LyraPlayerState)
	{
		NEON_UE_LOG(this, LogNeonCharacterAbility, Warning, TEXT("Dive->PlayPivotal2Targeted, LyraPlayerState == nullptr"));
		return false;
	}

	const FNeonGameplayAbilityTargetData_Dive* DiveData = static_cast<const FNeonGameplayAbilityTargetData_Dive*>(CurrentEventData.TargetData.Get(0));
	if (nullptr == DiveData)
	{
		NEON_UE_LOG(this, LogNeonCharacterAbility, Warning, TEXT("Dive->PlayPivotal2Targeted, DiveData == nullptr"));
		return false;
	}

	int32 RealHeroID = LyraPlayerState->GetRealHeroID();
	UAnimMontage* OutAnimMontage = nullptr;
	FDiveInputFilter DiveInputFilter;

	DiveInputFilter.HeroID = bUseDefaultHeroID ? DefaultHeroID : LyraCharacter->GetLyraPlayerState()->GetRealHeroID();
	DiveInputFilter.AngleDirection = EAngleDirection::ForwardLF;
	DiveInputFilter.RotationMode.AddTag(LyraCharacter->GetCurrentRotationModeGameplayTag());
	DiveInputFilter.PivotalDiveStart2Targeted = true;
	DiveInputFilter.CharacterDiveStep = CharacterDiveStep;

	FDiveOutputFilter DiveOutputFilter;
	OutAnimMontage = EvaluateDiveMontage(DiveInputFilter, DiveOutputFilter, LyraCharacter);

	if (nullptr == OutAnimMontage)
	{
		NEON_UE_LOG(this, LogNeonCharacterAbility, Warning, TEXT("Dive->PlayPivotal2Targeted, OutAnimMontage Failure, DiveInputFilter:%s"), *DiveInputFilter.ToString());
		return false;
	}
	
	FAnimMontageInstance* AnimMontageInstance = LyraCharacter->GetMesh()->GetAnimInstance()->GetActiveInstanceForMontage(DiveData->AnimMontage);
	if (nullptr != AnimMontageInstance)
	{
		LerpWeight = 0.f;
		bLerpWeight = true;

		// 要先删除原来蒙太奇的委托
		ClearAbilityTask();

		DiveAnimMontage = OutAnimMontage;
		FGameplayTagContainer EventTags;
		UNeonAbilityTask_PlayPredictionMontageWaitForEvent* AbilityTask_PlayMontageAndWait
			= UNeonAbilityTask_PlayPredictionMontageWaitForEvent::PlayMontageAndWaitForEvent(this, FName(TEXT("CharacterDivePivotal2Targeted")), 
				OutAnimMontage, EventTags, MontagePlayRate, NAME_None, true, 1.0f, AnimMontageInstance->GetPosition());

		// 设置 MontageInfo
		FPredictionMontageInfo& MontageInfo = AbilityTask_PlayMontageAndWait->GetMontageInfo_Mutable();
		MontageInfo.PlayRate = MontagePlayRate;
		MontageInfo.Position = AnimMontageInstance->GetPosition();

		// 设置 Gameplay Tags
		MontageInfo.GaitGameplayTag = LyraCharacter->GetCurrentGaitGameplayTag();
		MontageInfo.RotationModeGameplayTag = UNeonGameplayGlobalGameSetting::GetLocomotionRotationModeTargeted(); 
		MontageInfo.StanceGameplayTag = UNeonGameplayGlobalGameSetting::GetLocomotionStanceDive();
		
		AbilityTaskDivePivotal2Targeted = AbilityTask_PlayMontageAndWait;
		AbilityTask_PlayMontageAndWait->OnCompleted.AddDynamic(this, &UNeonGameplayAbility_Dive::OnDivePivotal2TargetedBlendOut);
		AbilityTask_PlayMontageAndWait->OnBlendOut.AddDynamic(this, &UNeonGameplayAbility_Dive::OnDivePivotal2TargetedBlendOut);
		AbilityTask_PlayMontageAndWait->OnCancelled.AddDynamic(this, &UNeonGameplayAbility_Dive::OnDivePivotal2TargetedBlendOut);
		AbilityTask_PlayMontageAndWait->OnInterrupted.AddDynamic(this, &UNeonGameplayAbility_Dive::OnDivePivotal2TargetedBlendOut);
		AbilityTask_PlayMontageAndWait->Activate();

		if (UNeonGameplayGlobalGameSetting::IsEnableDebugNeonCharacter())
		{
			NEON_UE_LOG(this, LogNeonCharacterAbility, Log, TEXT("Dive->PlayPivotal2Targeted, %lld, ActorLocation:%s, OutAnimMontage:%s"), GFrameCounter, *LyraCharacter->GetActorLocation().ToString(), *OutAnimMontage->GetName());

#if ENABLE_VISUAL_LOG
			UE_VLOG(LyraCharacter, LogNeonBase, Log,
				TEXT("Dive->PlayPivotal2Targeted, %lld, ActorLocation:%s, OutAnimMontage:%s"), GFrameCounter, *LyraCharacter->GetActorLocation().ToString(), *OutAnimMontage->GetName());
#endif
		}
		return true;
	}
	else
	{
		NEON_UE_LOG(this, LogNeonCharacterAbility, Warning, TEXT("Dive->PlayPivotal2Targeted, AnimMontageInstance AnimMontage:%s is not find ......"), *DiveData->AnimMontage->GetName());
		return false;
	}
}

void UNeonGameplayAbility_Dive::SendGameplayEventDive2Ragdoll(FHitResult& HitResult)
{
	if (nullptr != GetWorld() && GetWorld()->GetNetMode() != NM_DedicatedServer)
	{
		DiveEndAbility();

		ALyraCharacter* LyraCharacter = GetLyraCharacterFromActorInfo();
		if (nullptr != LyraCharacter)
		{
			// 接布娃娃
			CharacterDiveStep = ECharacterDiveStep::Dive2Ragdoll;
			LyraCharacter->GetNeonCharacterState().DiveStep = (int32)CharacterDiveStep;

			FGameplayEventData NewEventData;
			FVector CharacterLocation = LyraCharacter->GetActorLocation();

			float HitImpulseStrength = 2000.f;
			if (nullptr != RagDollStrengthCurve)
			{
				HitImpulseStrength = RagDollStrengthCurve->GetFloatValue(CharacterLocation.Z - StartDiveLocation.Z);
			}
			FGameplayAbilityTargetDataHandle TargetData = FNeonGameplayAbilityTargetData_Ragdoll::MakeTargetDataHandle(FloorHitResult.ImpactNormal, HitImpulseStrength);
			NewEventData.TargetData = TargetData;

			FGameplayTag RagdollTriggerTag = FGameplayTag::RequestGameplayTag(FName("TriggerTag.Ability.Neon.Ragdoll"));
			SendGameplayEvent(RagdollTriggerTag, NewEventData);
		}
	}
}

void UNeonGameplayAbility_Dive::OnDiveStartMontageBlendOut(FGameplayTag EventTag, FGameplayEventData EventData)
{
	ALyraCharacter* LyraCharacter = GetLyraCharacterFromActorInfo();
	if (nullptr == LyraCharacter)
	{
		NEON_UE_LOG(this, LogNeonCharacterAbility, Log, TEXT("Dive->OnDiveStartMontageBlendOut LyraCharacter == nullptr"));
		DiveEndAbility();
		return;
	}

	if (UNeonGameplayGlobalGameSetting::IsEnableDebugNeonCharacter())
	{
		NEON_UE_LOG(this, LogNeonCharacterAbility, Log, TEXT("Dive->OnDiveStartMontageBlendOut %lld, StartActorLocation:%s, OutActorLocation:%s, DiffHeight:%f "), 
			GFrameCounter, *StartDiveLocation.ToString(), *LyraCharacter->GetActorLocation().ToString(), StartDiveLocation.Z - LyraCharacter->GetActorLocation().Z);

#if ENABLE_VISUAL_LOG
		UE_VLOG(LyraCharacter, LogNeonBase, Log,
			TEXT("Dive->OnDiveStartMontageBlendOut %lld, StartActorLocation:%s, OutActorLocation:%s, DiffHeight:%f "),
			GFrameCounter, *StartDiveLocation.ToString(), *LyraCharacter->GetActorLocation().ToString(), StartDiveLocation.Z - LyraCharacter->GetActorLocation().Z);
#endif
	}

	// 新方案: 因为动画现在包含了Falling，飞扑动画结束直接播放布娃娃
	SendGameplayEventDive2Ragdoll(FloorHitResult);
	return;

	// 老方案: 飞扑蒙太奇都播放完毕了还没有找到地面, 就先切换到跌落状态, 走跌落流程
	/*
	PlayDive2Fall();
	return;
	*/
}

void UNeonGameplayAbility_Dive::OnDivePivotal2TargetedBlendOut(FGameplayTag EventTag, FGameplayEventData EventData)
{
	ALyraCharacter* LyraCharacter = GetLyraCharacterFromActorInfo();
	if (nullptr == LyraCharacter)
	{
		return;
	}

	if (UNeonGameplayGlobalGameSetting::IsEnableDebugNeonCharacter())
	{
		NEON_UE_LOG(this, LogNeonCharacterAbility, Log, TEXT("Dive->OnDivePivotal2TargetedBlendOut %lld, Net:%s"), GFrameCounter, GetWorld()->GetNetMode() == NM_DedicatedServer ? TEXT("Server") : TEXT("Client"));

#if ENABLE_VISUAL_LOG
		UE_VLOG(LyraCharacter, LogNeonBase, Log,
			TEXT("Dive->OnDivePivotal2TargetedBlendOut %lld, Net:%s"), GFrameCounter, GetWorld()->GetNetMode() == NM_DedicatedServer ? TEXT("Server") : TEXT("Client"));
#endif
	}

	{
		// 新方案飞扑蒙太奇都播放完毕了还没有找到地面, 就先切换到跌落状态, 走跌落流程
		SendGameplayEventDive2Ragdoll(FloorHitResult);
		return;
	}
}

void UNeonGameplayAbility_Dive::OnDiveFall2LandBlendOut(FGameplayTag EventTag, FGameplayEventData EventData)
{
	ALyraCharacter* LyraCharacter = GetLyraCharacterFromActorInfo();
	if (nullptr == LyraCharacter)
	{
		return;
	}

	EndLandLocation = LyraCharacter->GetActorLocation();
	if (UNeonGameplayGlobalGameSetting::IsEnableDebugNeonCharacter())
	{
		NEON_UE_LOG(this, LogNeonCharacterAbility, Log, TEXT("Dive->OnDiveFall2LandBlendOut %lld, Net:%s, Diff, Land->LandOut, Distance:%f"), 
			GFrameCounter, GetWorld()->GetNetMode() == NM_DedicatedServer ? TEXT("Server") : TEXT("Client"), (EndLandLocation - StartLandLocation).Size2D());

#if ENABLE_VISUAL_LOG
		UE_VLOG(LyraCharacter, LogNeonBase, Log,
			TEXT("Dive->OnDiveFall2LandBlendOut %lld, Net:%s, Diff, Land->LandOut, Distance:%f"), 
			GFrameCounter, GetWorld()->GetNetMode() == NM_DedicatedServer ? TEXT("Server") : TEXT("Client"), (EndLandLocation - StartLandLocation).Size2D());
#endif
	}

	// 1.飞扑蒙太奇直接播放完成
	// 2.飞扑轴向转靶向蒙太奇播放完成
	// 3.沿着地面贴地飞扑
	// 4.飞扑落下状态在一定高度到达地面
	// 这几种情况都是到达地面, 要进入匍匐
	if (CharacterDiveStep == ECharacterDiveStep::Fall2Land)
	{
		if (UNeonGameplayGlobalGameSetting::IsEnableDebugNeonCharacter())
		{
			NEON_UE_LOG(this, LogNeonCharacterAbility, Log, TEXT("Dive->OnDiveFall2LandBlendOut %lld, Net:%s, CharacterDiveStep:%d"),
				GFrameCounter, GetWorld()->GetNetMode() == NM_DedicatedServer ? TEXT("Server") : TEXT("Client"), CharacterDiveStep);

#if ENABLE_VISUAL_LOG
			UE_VLOG(LyraCharacter, LogNeonBase, Log,
				TEXT("Dive->OnDiveFall2LandBlendOut %lld, Net:%s, CharacterDiveStep:%d"),
				GFrameCounter, GetWorld()->GetNetMode() == NM_DedicatedServer ? TEXT("Server") : TEXT("Client"), CharacterDiveStep);
#endif

		}
		const FNeonGameplayAbilityTargetData_Dive* DiveData = static_cast<const FNeonGameplayAbilityTargetData_Dive*>(CurrentEventData.TargetData.Get(0));
		if (nullptr == DiveData)
		{
			DiveEndAbility();
			return;
		}

		DiveEndAbility(true);

		FNeonGameplayAbilityTargetData_Prone* ProneData = new FNeonGameplayAbilityTargetData_Prone();

		FGameplayEventData NewEventData;
		FGameplayAbilityTargetDataHandle TargetData;;
		TargetData.Add(ProneData);
		NewEventData.TargetData = TargetData;

		ProneData->bIsDive2Prone = true;
		ProneData->DiveAngleDirection = DiveData->AngleDirection;
		ProneData->DiveInputDirection = DiveData->InputDirection;
		ProneData->AnimMontage = DiveAnimMontage;

		SendGameplayEvent(UNeonGameplayGlobalGameSetting::GetTriggerTagProne(), NewEventData);
		return;
	}
}

void UNeonGameplayAbility_Dive::OnDive2FallMontageBlendOut(FGameplayTag EventTag, FGameplayEventData EventData)
{
	ALyraCharacter* LyraCharacter = GetLyraCharacterFromActorInfo();
	if (nullptr == LyraCharacter)
	{
		DiveEndAbility();
		return;
	}

	if (UNeonGameplayGlobalGameSetting::IsEnableDebugNeonCharacter())
	{
		NEON_UE_LOG(this, LogNeonCharacterAbility, Log, TEXT("Dive->OnDive2FallMontageBlendOut %lld, Net:%s"), GFrameCounter, GetWorld()->GetNetMode() == NM_DedicatedServer ? TEXT("Server") : TEXT("Client"));

#if ENABLE_VISUAL_LOG
		UE_VLOG(LyraCharacter, LogNeonBase, Log,
			TEXT("Dive->OnDive2FallMontageBlendOut %lld, Net:%s"), GFrameCounter, GetWorld()->GetNetMode() == NM_DedicatedServer ? TEXT("Server") : TEXT("Client"));

#endif
	}
}

void UNeonGameplayAbility_Dive::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	if (!IsEndAbilityValid(Handle, ActorInfo))
	{
		return;
	}

	if (UNeonGameplayGlobalGameSetting::IsEnableDebugNeonCharacter())
	{
		NEON_UE_LOG(this, LogNeonCharacterAbility, Log, TEXT("Dive->EndAbility %p, %lld, Net:%s"), GetLyraCharacterFromActorInfo(), GFrameCounter, GetWorld()->GetNetMode() == NM_DedicatedServer ? TEXT("Server") : TEXT("Client"));

#if ENABLE_VISUAL_LOG
		UE_VLOG(GetLyraCharacterFromActorInfo(), LogNeonBase, Log,
			TEXT("Dive->EndAbility %p, %lld, Net:%s"), GetLyraCharacterFromActorInfo(), GFrameCounter, GetWorld()->GetNetMode() == NM_DedicatedServer ? TEXT("Server") : TEXT("Client"));

#endif
	}

	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);

	ClearAbilityTask();
	
	ALyraCharacter* LyraCharacter = GetLyraCharacterFromActorInfo();
	if (nullptr != LyraCharacter)
	{
		LyraCharacter->SetDiveEndTime(FPlatformTime::Seconds());

		USkeletalMeshComponent* SkeletalMeshComponent = LyraCharacter->GetMesh();
		if (nullptr != SkeletalMeshComponent)
		{
			ALyraCharacter* DefaultLyraCharacter = Cast<ALyraCharacter>(LyraCharacter->GetClass()->GetDefaultObject());
			if (nullptr != DefaultLyraCharacter && nullptr != DefaultLyraCharacter->GetMesh())
			{
				SkeletalMeshComponent->SetRelativeRotation(DefaultLyraCharacter->GetMesh()->GetRelativeRotation());
			}
			LyraCharacter->SetDiveCollisionHorizontaMeshOffset(SkeletalMeshComponent->GetRelativeLocation());
		}
		
		FNeonCharacterState& NeonCharacterState = LyraCharacter->GetNeonCharacterState();
		ULyraCharacterMovementComponent* LyraCharacterMovementComponent = Cast<ULyraCharacterMovementComponent>(LyraCharacter->GetCharacterMovement());
		ULyraAbilitySystemComponent* LyraAbilitySystemComponent = LyraCharacter->GetLyraAbilitySystemComponent();
		if (nullptr != LyraAbilitySystemComponent)
		{
			LyraAbilitySystemComponent->UnregisterGameplayTagEvent(RotationModeTargetedDelegateHandle, UNeonGameplayGlobalGameSetting::GetLocomotionRotationModeTargeted(), EGameplayTagEventType::NewOrRemoved);

			LyraAbilitySystemComponent->SetLooseGameplayTagCount(UNeonGameplayGlobalGameSetting::GetStatusTagMovementDive(), 0);
			LyraAbilitySystemComponent->SetLooseGameplayTagCount(UNeonGameplayGlobalGameSetting::GetStatusTagMovementDiveDisableRotationMode(), 0);
			LyraAbilitySystemComponent->SetLooseGameplayTagCount(UNeonGameplayGlobalGameSetting::GetStatusTagDiveBlockFire(), 0);
		}
		LyraCharacterMovementComponent->WallCollisionPenetrate = 0;
		LyraCharacter->CharacterDiveStepEvent.RemoveDynamic(this, &ThisClass::OnCharacterDiveStepEvent);
		NeonCharacterState.RemoveState(ENeonCharacterState::Dive);
		LyraCharacterMovementComponent->SetMovementMode(MOVE_Walking);

		
		// 如果是中断的, 进入了匍匐, 要交给匍匐的逻辑去处理问题
		if (bWasCancelled 
			&& (NeonCharacterState.DiveStep == (int32)ECharacterDiveStep::DiveStart 
			|| NeonCharacterState.DiveStep == (int32)ECharacterDiveStep::Dive2Land
			|| NeonCharacterState.DiveStep == (int32)ECharacterDiveStep::Fall2Land))
		{
			// 飞扑接匍匐了, 逻辑交给匍匐去处理
			LyraCharacter->SetStance4GameplayTag(UNeonGameplayGlobalGameSetting::GetLocomotionStanceProne());
		}
		else
		{
			ALyraCharacter* DefaultLyraCharacter = Cast<ALyraCharacter>(LyraCharacter->GetClass()->GetDefaultObject());
			if (nullptr != DefaultLyraCharacter && nullptr != DefaultLyraCharacter->GetMesh())
			{
				SkeletalMeshComponent->SetRelativeRotation(DefaultLyraCharacter->GetMesh()->GetRelativeRotation());
				SkeletalMeshComponent->SetRelativeLocation(DefaultLyraCharacter->GetMesh()->GetRelativeLocation());
			}

			LyraCharacterMovementComponent->SetIgnoreRotationInput(false);
			NeonCharacterState.DiveStep = 0;

			LyraCharacter->SetStance4GameplayTag(UNeonGameplayGlobalGameSetting::GetLocomotionStanceStand());
			if (NeonCharacterState.bHoldGun)
			{
				LyraCharacter->SetRotationMode4GameplayTag(UNeonGameplayGlobalGameSetting::GetLocomotionRotationModeTargeted());
			}
			else
			{
				FVector2D Value = LyraCharacter->GetLastInputMove();
				if (Value.IsNearlyZero(0.0001))
				{

				}
				else
				{
					double InAngle = UKismetMathLibrary::DegAtan2(Value.X, Value.Y);
					EInputDirection InputDirection = UVMM_Library::GetInputDirectionType(InAngle, 22.5f);
					LyraCharacterMovementComponent->InputDirection = InputDirection;
				}
				LyraCharacter->SetRotationMode4GameplayTag(UNeonGameplayGlobalGameSetting::GetLocomotionRotationModePivotal());
			}

			if (NeonCharacterState.bHoldGun)
			{
				LyraCharacter->SetGait4GameplayTag(UNeonGameplayGlobalGameSetting::GetLocomotionGaitModeWalk());
			}
			else
			{
				LyraCharacter->SetGait4GameplayTag(UNeonGameplayGlobalGameSetting::GetLocomotionGaitModeRun());
			}
		}
		
		LyraCharacter->ForceNetUpdate();
	}
}

void UNeonGameplayAbility_Dive::ClearAbilityTask()
{
	if (nullptr != AbilityTaskDiveStart)
	{
		AbilityTaskDiveStart->UnbindAllDelegate();
		AbilityTaskDiveStart = nullptr;
	}

	if (nullptr != AbilityTaskDive2Fall)
	{
		AbilityTaskDive2Fall->UnbindAllDelegate();
		AbilityTaskDive2Fall = nullptr;
	}

	if (nullptr != AbilityTaskDivePivotal2Targeted)
	{
		AbilityTaskDivePivotal2Targeted->UnbindAllDelegate();
		AbilityTaskDivePivotal2Targeted = nullptr;
	}

	if (nullptr != AbilityTaskFall2Land)
	{
		AbilityTaskFall2Land->UnbindAllDelegate();
		AbilityTaskFall2Land = nullptr;
	}
}


void UNeonGameplayAbility_Dive::DiveEndAbility(bool bWasCancelled)
{
	if (UNeonGameplayGlobalGameSetting::IsEnableDebugNeonCharacter())
	{
		NEON_UE_LOG(this, LogNeonCharacterAbility, Log, TEXT("Dive->DiveEndAbility %lld, Net:%s"), GFrameCounter, GetWorld()->GetNetMode() == NM_DedicatedServer ? TEXT("Server") : TEXT("Client"));
	}
	
	if (nullptr != GetWorld() && GetWorld()->GetNetMode() == NM_DedicatedServer)
	{
		K2_EndAbilityLocally();
	}
	else
	{
		if (bWasCancelled)
		{
			K2_CancelAbility();
		}
		else
		{
			K2_EndAbility();
		}
	}
}

bool UNeonGameplayAbility_Dive::SelectAngleDirection2Montage(ALyraCharacter* LyraCharacter, FNeonGameplayAbilityTargetData_Dive& DiveData)
{
	if (nullptr == LyraCharacter)
	{
		return false;
	}

	ULyraCharacterMovementComponent* LyraCharacterMovementComponent = Cast<ULyraCharacterMovementComponent>(LyraCharacter->GetCharacterMovement());
	if (nullptr == LyraCharacterMovementComponent)
	{
		return false;
	}

	ALyraPlayerState* LyraPlayerState = Cast<ALyraPlayerState>(LyraCharacter->GetPlayerState());
	if (nullptr == LyraPlayerState)
	{
		return false;
	}

	int32 RealHeroID = LyraPlayerState->GetRealHeroID();
	FVector2D Value = LyraCharacter->GetLastInputMove();

	double InAngle = UKismetMathLibrary::DegAtan2(Value.X, Value.Y);
	EInputDirection InputDirection = UVMM_Library::GetInputDirectionType(InAngle, AngleTolerance);
	const EAngleDirection AngleDirection = UVMM_Library::ConvertToAngleDirection(InputDirection, LyraCharacterMovementComponent->GetMovementRotation());

	TObjectPtr<UAnimMontage> OutAnimMontage = nullptr;
	float FallFloorTime = 1.3f;

	// if (bUseDiveChooserTable)
	{
		if (!DiveChooserTable.IsNull() && nullptr != DiveChooserTable.LoadSynchronous())
		{
			FDiveInputFilter DiveInputFilter;

			DiveInputFilter.HeroID = bUseDefaultHeroID ? DefaultHeroID : LyraCharacter->GetLyraPlayerState()->GetRealHeroID();
			DiveInputFilter.AngleDirection = LyraCharacter->IsPivotalRotationMode4GameplayTag() ? EAngleDirection::ForwardLF : AngleDirection;
			DiveInputFilter.RotationMode.AddTag(LyraCharacter->GetCurrentRotationModeGameplayTag());
			DiveInputFilter.PivotalDiveStart2Targeted = false;
			DiveInputFilter.CharacterDiveStep = ECharacterDiveStep::DiveStart;

			FDiveOutputFilter DiveOutputFilter;
			OutAnimMontage = EvaluateDiveMontage(DiveInputFilter, DiveOutputFilter, LyraCharacter);

			if (nullptr == OutAnimMontage)
			{
				NEON_UE_LOG(this, LogNeonCharacterAbility, Warning, TEXT("Dive->SelectAngleDirection2Montage, bUseDiveChooserTable, OutAnimMontage Failure, DiveInputFilter:%s"), *DiveInputFilter.ToString());
				return false;
			}

			FallFloorTime = DiveOutputFilter.FallFloorTime;
		}
		else
		{
			NEON_UE_LOG(this, LogNeonCharacterAbility, Warning, TEXT("Dive->SelectAngleDirection2Montage, bUseDiveChooserTable DiveChooserTable.IsNull()"));
			return false;
		}
	}

	FRotator ControlRotator = LyraCharacter->GetControlRotation();
	ControlRotator.Normalize();
	FVector ControlVector = ControlRotator.Vector();
	FVector2D LastMovementInput = LyraCharacter->GetLastInputMove();
	const FVector ForwardDir = FRotationMatrix(FRotator(0.f, ControlRotator.Yaw, 0.f)).GetUnitAxis(EAxis::X);
	const FVector RightDir = FRotationMatrix(FRotator(0.f, ControlRotator.Yaw, 0.f)).GetUnitAxis(EAxis::Y);
	FVector LastMovementInputVector = (ForwardDir * LastMovementInput.Y + RightDir * LastMovementInput.X).GetSafeNormal();
	LastMovementInputVector.Normalize();

	DiveData.AngleDirection = AngleDirection;
	DiveData.AnimMontage = OutAnimMontage;
	DiveData.bHasInput = LyraCharacterMovementComponent->HasPlayerInput();
	DiveData.Direction = ControlVector;
	DiveData.InputDirection = InputDirection;
	DiveData.FindFloorTime = FallFloorTime;
	DiveData.RotationMode4GameplayTag = LyraCharacter->GetCurrentRotationModeGameplayTag();;

	if (DiveData.bHasInput)
	{
		DiveData.Direction = LastMovementInputVector;
	}
	else
	{
		DiveData.Direction = LyraCharacter->GetActorForwardVector();
		DiveData.Direction.Z = 0;
		DiveData.Direction.Normalize();
	}

	return true;
}

bool UNeonGameplayAbility_Dive::SelectDiveMontage(ALyraCharacter* LyraCharacter, FNeonGameplayAbilityTargetData_Dive& DiveData)
{
	return SelectAngleDirection2Montage(LyraCharacter, DiveData);
}

UAnimMontage* UNeonGameplayAbility_Dive::EvaluateDiveMontage(FDiveInputFilter& InDiveInputFilter, FDiveOutputFilter& InDiveOutputFilter, ALyraCharacter* LyraCharacter)
{
	if (!DiveChooserTable)
	{
		return nullptr;
	}

	FChooserEvaluationContext EvaluationContext;
	EvaluationContext.AddStructParam(InDiveInputFilter);
	EvaluationContext.AddStructParam(InDiveOutputFilter);
	if (nullptr != LyraCharacter)
	{
		EvaluationContext.AddObjectParam(LyraCharacter);
	}

	UObject* Result = nullptr;
	UChooserTable::EvaluateChooser(EvaluationContext, DiveChooserTable.LoadSynchronous(),
		FObjectChooserBase::FObjectChooserIteratorCallback::CreateLambda([&Result](UObject* InResult)
			{
				if (InResult && (InResult->IsA(UAnimationAsset::StaticClass())))
				{
					Result = InResult;
					return FObjectChooserBase::EIteratorStatus::Stop;
				}
				return FObjectChooserBase::EIteratorStatus::Continue;
			}));

	return Cast<UAnimMontage>(Result);
}