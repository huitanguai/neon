// Copyright Epic Games, Inc. All Rights Reserved.

#include "NeonGameplayAbility_Ragdoll.h"
#include "AbilitySystemComponent.h"
#include "TimerManager.h"
#include "AbilitySystem/LyraAbilitySystemComponent.h"
#include "AbilitySystem/Abilities/Tasks/NeonAbilityTask_PlayMontageWaitForEvent.h"
#include "AbilitySystem/TargetData/NeonGameplayAbilityTargetData_Input.h"
#include "Base/Components/NeonCharacterMovementComponentBase.h"
#include "Character/LyraCharacter.h"
#include "Components/SkeletalMeshComponent.h"
#include "Character/CharacterComponent/NeonHeroHitComponent.h"
#include "Engine/World.h"
#include "Kismet/KismetMathLibrary.h"
#include "RootMotion/VMM_Library.h"
#include "Tools/NeonGameplayGlobalGameSetting.h"
#include "Tools/NeonLogSetting.h"

UNeonGameplayAbility_Ragdoll::UNeonGameplayAbility_Ragdoll()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::LocalPredicted;
	IsTickEveryFrame = true;
	IsTickOnBegin = true;
}

void UNeonGameplayAbility_Ragdoll::StopRagdollAndGetup()
{
	if (!CurrentCharacter.IsValid() || !HitComponent.IsValid())
	{
		EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, true);
		return;
	}

	bIsRagdoll = false;
	HitComponent->StopRagdoll();
	CurrentCharacter->SetRotationMode4GameplayTag(UNeonGameplayGlobalGameSetting::GetLocomotionRotationModePivotal());


	// CurrentCharacter->SetCharacterRotationMode(ECharacterRotationMode::Pivotal);
	if (UNeonCharacterMovementComponentBase* LyraCharacterMovementComponent = Cast<UNeonCharacterMovementComponentBase>(CurrentCharacter->GetCharacterMovement()))
	{
		LyraCharacterMovementComponent->SetMovementMode(MOVE_Walking);
		LyraCharacterMovementComponent->ForceStopMovement();
	}

	UAnimMontage* GetUpMontage = HitComponent->SelectGetUpMontage();

	if (GetUpMontage && CurrentCharacter->NeonHeroHitComponent->HitConfig && !CurrentCharacter->IsDowned())
	{
		float MontageLength = GetUpMontage->GetPlayLength() * CurrentCharacter->NeonHeroHitComponent->HitConfig->RagdollGetupPercentage;

		UNeonAbilityTask_PlayMontageWaitForEvent* Task = UNeonAbilityTask_PlayMontageWaitForEvent::PlayMontageAndWaitForEvent(
			this,
			NAME_None,
			GetUpMontage,
			FGameplayTagContainer(),
			1.0f
		);

		Task->OnCompleted.AddDynamic(this, &UNeonGameplayAbility_Ragdoll::OnMontageCompleted);
		Task->OnBlendOut.AddDynamic(this, &UNeonGameplayAbility_Ragdoll::OnMontageBlendOut);
		Task->OnCancelled.AddDynamic(this, &UNeonGameplayAbility_Ragdoll::OnMontageCancelled);
		Task->OnInterrupted.AddDynamic(this, &UNeonGameplayAbility_Ragdoll::OnMontageInterrupted);
		Task->Activate();

		FTimerHandle GetUpTimerHandle;
		GetWorld()->GetTimerManager().SetTimer(GetUpTimerHandle, this, &UNeonGameplayAbility_Ragdoll::EndAbilityAfterGetUp, MontageLength, false);
	}
	else
	{
		EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, false);
	}
}

bool UNeonGameplayAbility_Ragdoll::OnTick(float DeltaTime)
{
	bool Result = Super::OnTick(DeltaTime);

	if (!CurrentCharacter.IsValid())
	{
		EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, true);
		return false;
	}

	if (!HitComponent.IsValid() || !HitComponent->HitConfig)
	{
		return false;
	}

	USkeletalMeshComponent* Mesh = CurrentCharacter->GetMesh();
	if (!Mesh)
	{
		EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, true);
		return false;
	}

	if (!bIsRagdoll)
	{
		return false;
	}

	CurrentTime += DeltaTime;

	if (CurrentTime >= HitComponent->HitConfig->MaxRagdollDuration)
	{
		StopRagdollAndGetup();
		return false;
	}

	if (!bStartedChecking && CurrentTime >= HitComponent->HitConfig->InitialDelay)
	{
		bStartedChecking = true;
	}

	if (bStartedChecking && CurrentCharacter->NeonHeroHitComponent && CurrentCharacter->NeonHeroHitComponent->HitConfig && CurrentCharacter->IsLocallyControlled())
	{
		FVector BoneVelocity = Mesh->GetPhysicsLinearVelocity(FName("pelvis"));

		if (BoneVelocity.Size() < CurrentCharacter->NeonHeroHitComponent->HitConfig->RagdollStopSpeed)
		{
			StopRagdollAndGetup();
			return false;
		}
	}

	return Result;
}

void UNeonGameplayAbility_Ragdoll::ActivateAbility(const FGameplayAbilitySpecHandle Handle,
                                                   const FGameplayAbilityActorInfo* ActorInfo,
                                                   const FGameplayAbilityActivationInfo ActivationInfo,
                                                   const FGameplayEventData* TriggerEventData)
{
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);

	CurrentCharacter = GetLyraCharacterFromActorInfo();
	HitComponent = CurrentCharacter.IsValid() ? CurrentCharacter->FindComponentByClass<UNeonHeroHitComponent>() : nullptr;
	if (!HitComponent.IsValid() || !TriggerEventData || !HitComponent->HitConfig)
	{
		NEON_UE_LOG(this, LogNeonCharacterAbility, Warning,
		       TEXT("UNeonGameplayAbility_Ragdoll: Missing Character, HitComponent, or TriggerEventData."));
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	CurrentCharacter->SetStance4GameplayTag(UNeonGameplayGlobalGameSetting::GetLocomotionStanceStand());

	// 禁止旋转输入
	if (UNeonCharacterMovementComponentBase* MovComp = Cast<UNeonCharacterMovementComponentBase>(CurrentCharacter->GetCharacterMovement()))
	{
		MovComp->SetIgnoreRotationInput(true);
	}

	// 添加阻止射击/技能的标签
	if (ULyraAbilitySystemComponent* ASC = CurrentCharacter->GetLyraAbilitySystemComponent())
	{
		ASC->AddLooseGameplayTag(UNeonGameplayGlobalGameSetting::GetStatusTagDiveBlockFire()); // 复用飞扑的阻止开火Tag
		ASC->AddLooseGameplayTag(UNeonGameplayGlobalGameSetting::GetStatusTagMovementDiveDisableRotationMode());
	}

	const FNeonGameplayAbilityTargetData_Ragdoll* RagdollData = nullptr;
	if (TriggerEventData->TargetData.IsValid(0))
	{
		RagdollData = static_cast<const FNeonGameplayAbilityTargetData_Ragdoll*>(TriggerEventData->TargetData.Get(0));
	}

	if (!RagdollData)
	{
		NEON_UE_LOG(this, LogNeonCharacterAbility, Warning, TEXT("UNeonGameplayAbility_Ragdoll: Invalid RagdollData."));
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}
	CurrentTime = 0.0f;
	bStartedChecking = false;
	CurrentCharacter->SetRotationMode4GameplayTag(UNeonGameplayGlobalGameSetting::GetLocomotionRotationModePivotal());
	float ClampedStrength = FMath::Min(RagdollData->HitImpulseStrength, HitComponent->HitConfig->MaxRagdollStrength);
	HitComponent->StartRagdoll(RagdollData->HitDirection, ClampedStrength);
	bIsRagdoll = true;
}

bool UNeonGameplayAbility_Ragdoll::CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayTagContainer* SourceTags,
                                                      const FGameplayTagContainer* TargetTags, FGameplayTagContainer* OptionalRelevantTags) const
{
	auto Character = GetLyraCharacterFromActorInfo();
	UNeonHeroHitComponent* HeroHitComponent =
		Character ? Character->FindComponentByClass<UNeonHeroHitComponent>() : nullptr;
	if (!HeroHitComponent)
	{
		return false;
	}

	if (!HeroHitComponent->IsRagdollingAllowedToStart())
	{
		return false;
	}
	return Super::CanActivateAbility(Handle, ActorInfo, SourceTags, TargetTags, OptionalRelevantTags);
}

void UNeonGameplayAbility_Ragdoll::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,
                                              bool bReplicateEndAbility, bool bWasCancelled)
{
	if (CurrentCharacter.IsValid())
	{
		CurrentCharacter->CharacterStanceDelegate.Broadcast(CurrentCharacter.Get());
		// 恢复旋转输入
		if (UNeonCharacterMovementComponentBase* MovComp = Cast<UNeonCharacterMovementComponentBase>(CurrentCharacter->GetCharacterMovement()))
		{
			MovComp->SetIgnoreRotationInput(false);
		}

		if (ULyraAbilitySystemComponent* ASC = CurrentCharacter->GetLyraAbilitySystemComponent())
		{
			// 移除限制Tag
			ASC->SetLooseGameplayTagCount(UNeonGameplayGlobalGameSetting::GetStatusTagDiveBlockFire(), 0);
			ASC->SetLooseGameplayTagCount(UNeonGameplayGlobalGameSetting::GetStatusTagMovementDiveDisableRotationMode(), 0);
		}

		if (UNeonCharacterMovementComponentBase* MovComp = Cast<UNeonCharacterMovementComponentBase>(CurrentCharacter->GetCharacterMovement()))
		{

			MovComp->SetIgnoreRotationInput(false);

			FVector2D LastInput = CurrentCharacter->GetLastInputMove();
			if (!LastInput.IsNearlyZero(0.001f))
			{
				double InAngle = UKismetMathLibrary::DegAtan2(LastInput.X, LastInput.Y);
				EInputDirection InputDirection = UVMM_Library::GetInputDirectionType(InAngle, 22.5f);
				FRotator ControlRotation = CurrentCharacter->GetControlRotation();
				MovComp->EmptyMovementDirection();
				MovComp->ResponseInputDirection(InputDirection, ControlRotation);
			}
		}
	}

	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

void UNeonGameplayAbility_Ragdoll::OnMontageCompleted(FGameplayTag EventTag, FGameplayEventData EventData)
{
	EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, false);
}

void UNeonGameplayAbility_Ragdoll::OnMontageBlendOut(FGameplayTag EventTag, FGameplayEventData EventData)
{
	EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, false);
}

void UNeonGameplayAbility_Ragdoll::OnMontageCancelled(FGameplayTag EventTag, FGameplayEventData EventData)
{
	EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, true);
}

void UNeonGameplayAbility_Ragdoll::OnMontageInterrupted(FGameplayTag EventTag, FGameplayEventData EventData)
{
	EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, true);
}

void UNeonGameplayAbility_Ragdoll::EndAbilityAfterGetUp()
{
	EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, false);
}
