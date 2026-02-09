// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonGameplayAbility_Sprint.h"
#include "Character/LyraCharacter.h"
#include "AbilitySystem/LyraAbilitySystemComponent.h"
#include "Character/LyraHealthComponent.h"
#include "Tools/NeonGameplayGlobalGameSetting.h"
#include "Engine/World.h"
#include "Components/SkeletalMeshComponent.h"

bool UNeonGameplayAbility_Sprint::CanActivateAbility(const FGameplayAbilitySpecHandle Handle,
                                                     const FGameplayAbilityActorInfo* ActorInfo,
                                                     const FGameplayTagContainer* SourceTags,
                                                     const FGameplayTagContainer* TargetTags,
                                                     FGameplayTagContainer* OptionalRelevantTags) const
{
	ULyraAbilitySystemComponent* LyraAbilitySystemComponent = GetLyraAbilitySystemComponentFromActorInfo();
	if (nullptr == LyraAbilitySystemComponent)
	{
		return false;
	}

	FGameplayAbilitySpec* GameplayAbilitySpec = LyraAbilitySystemComponent->FindAbilitySpecFromHandle(Handle);
	if (nullptr == GameplayAbilitySpec)
	{
		return false;
	}
	
	const UNeonGameplayGlobalGameSetting* NeonGameplayGlobalGameSetting = GetDefault<UNeonGameplayGlobalGameSetting>(UNeonGameplayGlobalGameSetting::StaticClass());
	if (nullptr == NeonGameplayGlobalGameSetting)
	{
		return false;
	}

	ALyraCharacter* LyraCharacter = Cast<ALyraCharacter>(ActorInfo->AvatarActor.Get());
	if (nullptr == LyraCharacter)
	{
		return false;
	}

	if (GetWorld()->GetNetMode() == NM_Client || GetWorld()->GetNetMode() == NM_Standalone)
	{
		/*if (!GameplayAbilitySpec->InputRelease)
		{
			return false;
		}
		*/
	}
	
	if (!Super::CanActivateAbility(Handle, ActorInfo, SourceTags, TargetTags, OptionalRelevantTags))
	{
		return false;
	}

	return true;
}

void UNeonGameplayAbility_Sprint::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo,
	const FGameplayEventData* TriggerEventData)
{
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);

	ALyraCharacter* LyraCharacter = Cast<ALyraCharacter>(ActorInfo->AvatarActor.Get());
	if (nullptr == LyraCharacter)
	{
		return;
	}

	ULyraAbilitySystemComponent* LyraAbilitySystemComponent = GetLyraAbilitySystemComponentFromActorInfo();
	if (nullptr == LyraAbilitySystemComponent)
	{
		return;
	}

	FGameplayAbilitySpec* GameplayAbilitySpec = LyraAbilitySystemComponent->FindAbilitySpecFromHandle(Handle);
	if (nullptr == GameplayAbilitySpec)
	{
		return;
	}

	// if (nullptr != GetWorld() && GetWorld()->GetNetMode() != NM_DedicatedServer)
	{
		LyraCharacter->GetNeonCharacterState().AddState(ENeonCharacterState::Sprint);
		GameplayAbilitySpec->InputRelease = false;
	}
	
}


void UNeonGameplayAbility_Sprint::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility,
	bool bWasCancelled)
{
	// if (nullptr != GetWorld() && GetWorld()->GetNetMode() != NM_DedicatedServer)
	{
		ALyraCharacter* LyraCharacter = Cast<ALyraCharacter>(ActorInfo->AvatarActor.Get());
		if (nullptr != LyraCharacter)
		{
			LyraCharacter->GetNeonCharacterState().RemoveState(ENeonCharacterState::Sprint);
		}
	}

	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

void UNeonGameplayAbility_Sprint::OnInputRelease()
{
	ALyraCharacter* LyraCharacter = GetLyraCharacterFromActorInfo();
	if (nullptr != LyraCharacter)
	{
		LyraCharacter->GetNeonCharacterState().bInputReleaseSprint = false;
	}
}

bool UNeonGameplayAbility_Sprint::CheckCost(const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo, FGameplayTagContainer* OptionalRelevantTags) const
{
	const bool bSuccess = Super::CheckCost(Handle, ActorInfo, OptionalRelevantTags);
	if (!bSuccess)
	{
		if (ULyraHealthComponent* LyraHealthComponent = ULyraHealthComponent::FindHealthComponent(GetAvatarActorFromActorInfo()))
		{
			LyraHealthComponent->OnEnergyCostFail.Broadcast(LyraHealthComponent, LyraHealthComponent->GetEnergy(), 0.f, nullptr);

		}
	}
	return bSuccess;
}
