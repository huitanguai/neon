// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonGameplayAbility_Jump.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "Base/Components/NeonCharacterMovementComponentBase.h"
#include "Base/Components/NeonJumpDataAsset.h"
#include "Character/LyraCharacter.h"
#include "Character/LyraHealthComponent.h"
#include "Tools/NeonLogSetting.h"

bool UNeonGameplayAbility_Jump::CanActivateAbility(const FGameplayAbilitySpecHandle Handle,
                                                   const FGameplayAbilityActorInfo* ActorInfo,
                                                   const FGameplayTagContainer* SourceTags,
                                                   const FGameplayTagContainer* TargetTags,
                                                   FGameplayTagContainer* OptionalRelevantTags) const
{
	if (!ActorInfo || !ActorInfo->AvatarActor.IsValid())
	{
		return false;
	}


	if (!Super::CanActivateAbility(Handle, ActorInfo, SourceTags, TargetTags, OptionalRelevantTags))
	{
		return false;
	}

	ALyraCharacter* LyraCharacter = Cast<ALyraCharacter>(ActorInfo->AvatarActor.Get());
	if (LyraCharacter)
	{
		if (LyraCharacter->IsTargetedRotationMode4GameplayTag() && LyraCharacter->IsLocallyControlled())
		{
			return false;
		}

		UNeonCharacterMovementComponentBase* MovementComp = Cast<UNeonCharacterMovementComponentBase>(LyraCharacter->GetCharacterMovement());
		if (!MovementComp)
		{
			return false;
		}
		if (!MovementComp->IsMovingOnGround())
		{
			return false;
		}
		if (!LyraCharacter->CanJump())
		{
			return false;
		}
	}

	// 判断体力是否足够
	ULyraHealthComponent* HealthComponent = ULyraHealthComponent::FindHealthComponent(LyraCharacter);
	if (nullptr == HealthComponent)
	{
		return false;
	}

	if (HealthComponent->GetEnergy() < CostEnergy)
	{
  		HealthComponent->OnEnergyCostFail.Broadcast(HealthComponent, HealthComponent->GetEnergy(), CostEnergy, nullptr);
		return false;
	}

	UNeonCharacterMovementComponentBase* CharacterMovementComponent = Cast<UNeonCharacterMovementComponentBase>(LyraCharacter->GetCharacterMovement());
	if (CharacterMovementComponent && LyraCharacter && CharacterMovementComponent->JumpDataAsset)
	{
		float CurrentTime = LyraCharacter->GetWorld()->GetTimeSeconds();
		float TimeSinceLanded = CurrentTime - LyraCharacter->LastLandedTime;

		NEON_UE_LOG(this, LogNeonCharacterAbility, Log, TEXT("Jump Check - Current Time: %.2f, Last Landed: %.2f, Time Since Landed: %.2f, Cooldown Time: %.2f"),
		       CurrentTime,
		       LyraCharacter->LastLandedTime,
		       TimeSinceLanded,
		       CharacterMovementComponent->JumpDataAsset->JumpCooldownTime);

		if (CharacterMovementComponent->JumpDataAsset->JumpCooldownTime > TimeSinceLanded)
		{
			NEON_UE_LOG(this, LogNeonCharacterAbility, Warning, TEXT("Jump Check - Jump on Cooldown!"));
			return false;
		}
	}

	return true;
}

void UNeonGameplayAbility_Jump::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
                                                const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);
	auto LyraCharacter = GetLyraCharacterFromActorInfo();
	if (!LyraCharacter)
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
		return;
	}

	UNeonCharacterMovementComponentBase* CharacterMovementComponent = Cast<UNeonCharacterMovementComponentBase>(LyraCharacter->GetCharacterMovement());
	if (nullptr != CharacterMovementComponent)
	{
		CharacterMovementComponent->ClearJumpState();
	}
	
	bInJumpingMode = false;
	bEnergyConsumed = false;
	if (LyraCharacter->IsLocallyControlled())
	{
		LyraCharacter->Jump();
	}

	LyraCharacter->MovementModeChangedDelegate.AddUniqueDynamic(this, &UNeonGameplayAbility_Jump::OnMovementModeChange);
}

void UNeonGameplayAbility_Jump::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,
                                           bool bReplicateEndAbility, bool bWasCancelled)
{
	auto LyraCharacter = GetLyraCharacterFromActorInfo();
	if (!LyraCharacter)
	{
		return;
	}

	LyraCharacter->MovementModeChangedDelegate.RemoveDynamic(this, &UNeonGameplayAbility_Jump::OnMovementModeChange);
	
	if (UNeonCharacterMovementComponentBase* CharacterMovementComponent = Cast<UNeonCharacterMovementComponentBase>(LyraCharacter->GetCharacterMovement()))
	{
		if (CharacterMovementComponent->MovementMode == MOVE_Jumping)
		{
			CharacterMovementComponent->ExitJumping(0.f, 0.f);
		}
		CharacterMovementComponent->ClearJumpState();
	}
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

void UNeonGameplayAbility_Jump::OnMovementModeChange(ACharacter* InCharacter, EMovementMode PrevMovementMode, uint8 PreviousCustomMode)
{
	FString MovementModeString = TEXT("Unknown");
	FString PrevMovementModeString = TEXT("Unknown");

	const UEnum* MovementEnum = StaticEnum<EMovementMode>();

	if (MovementEnum)
	{
		PrevMovementModeString = MovementEnum->GetNameStringByValue(static_cast<int64>(PrevMovementMode));
	}

	if (InCharacter)
	{
		ALyraCharacter* LC = Cast<ALyraCharacter>(InCharacter);
		if (LC && LC->IsTargetedRotationMode4GameplayTag() && LC->IsLocallyControlled())
		{
			EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, true);
			return;
		}
		UNeonCharacterMovementComponentBase* CharacterMovementComponent = Cast<UNeonCharacterMovementComponentBase>(InCharacter->GetCharacterMovement());
		if (CharacterMovementComponent && MovementEnum)
		{
			EMovementMode CurrentMovementMode = CharacterMovementComponent->MovementMode;
			MovementModeString = MovementEnum->GetNameStringByValue(static_cast<int64>(CurrentMovementMode));
			const TCHAR* AuthorityStr = InCharacter->HasAuthority() ? TEXT("Server") : TEXT("Client");
			if (CurrentMovementMode == MOVE_Jumping && !bInJumpingMode)
			{
				bInJumpingMode = true;
				ULyraHealthComponent* HealthComponent = ULyraHealthComponent::FindHealthComponent(Cast<ALyraCharacter>(InCharacter));
				if (HealthComponent && InCharacter->GetLocalRole() == ROLE_Authority && !bEnergyConsumed)
				{
					HealthComponent->AddEnergy(-CostEnergy);
					bEnergyConsumed = true;
				}
			}
			if (PrevMovementMode == MOVE_Jumping)
			{
				NEON_UE_LOG(this, LogNeonCharacterAbility, Warning, TEXT("[%s] Jump exit. PrevMovementMode: %s, CurrentMovementMode: %s"),
				       AuthorityStr, *PrevMovementModeString, *MovementModeString);
				EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, false);
			}
		}
	}
	else
	{
		NEON_UE_LOG(this, LogNeonCharacterAbility, Warning, TEXT("OnMovementModeChange called but InCharacter is null. PrevMovementMode: %s"), *PrevMovementModeString);
	}
}
