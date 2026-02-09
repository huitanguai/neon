// Fill out your copyright notice in the Description page of Project Settings.

#include "Character/CharacterComponent/NeonInputBufferComponent.h"

#include "AbilitySystem/LyraAbilitySystemComponent.h"
#include "GameFramework/Pawn.h"

UNeonInputBufferComponent::UNeonInputBufferComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}

void UNeonInputBufferComponent::InitializeWithAbilitySystem(ULyraAbilitySystemComponent* InASC)
{
	AbilitySystemComponent = InASC;
	if (!AbilitySystemComponent.IsValid())
	{
		return;
	}

	if (BlockingTagToListen.IsValid())
	{
		TagChangedDelegateHandle = AbilitySystemComponent->RegisterGameplayTagEvent(
			BlockingTagToListen, EGameplayTagEventType::NewOrRemoved)
			.AddUObject(this, &ThisClass::OnBlockingTagChanged);
	}
}

void UNeonInputBufferComponent::UninitializeFromAbilitySystem()
{
	UnregisterBlockingTagDelegate();
	AbilitySystemComponent.Reset();
	CurrentBufferedAbilityHandle = FGameplayAbilitySpecHandle();
}

void UNeonInputBufferComponent::BufferAbilityInput(FGameplayAbilitySpecHandle NewHandle)
{
	if (!NewHandle.IsValid() || !AbilitySystemComponent.IsValid())
	{
		return;
	}

	CurrentBufferedAbilityHandle = NewHandle;

	APawn* OwnerPawn = Cast<APawn>(GetOwner());
	if (OwnerPawn && OwnerPawn->IsLocallyControlled() && !OwnerPawn->HasAuthority())
	{
		FGameplayAbilitySpec* Spec = AbilitySystemComponent->FindAbilitySpecFromHandle(NewHandle);
		if (Spec && Spec->Ability)
		{
			Server_SendBufferedInput(Spec->Ability->GetClass());
		}
	}
}

void UNeonInputBufferComponent::BufferAbilityInputByClass(TSubclassOf<UGameplayAbility> AbilityClass)
{
	if (!AbilityClass || !AbilitySystemComponent.IsValid())
	{
		return;
	}

	const FGameplayAbilitySpecHandle Handle = FindAbilitySpecHandleByClass(AbilityClass);
	if (Handle.IsValid())
	{
		BufferAbilityInput(Handle);
	}
}

bool UNeonInputBufferComponent::Server_SendBufferedInput_Validate(TSubclassOf<UGameplayAbility> AbilityClassToActivate)
{
	return AbilityClassToActivate != nullptr;
}

void UNeonInputBufferComponent::Server_SendBufferedInput_Implementation(TSubclassOf<UGameplayAbility> AbilityClassToActivate)
{
	if (!AbilityClassToActivate || !AbilitySystemComponent.IsValid())
	{
		return;
	}

	const FGameplayAbilitySpecHandle ServerSideHandle = FindAbilitySpecHandleByClass(AbilityClassToActivate);
	if (ServerSideHandle.IsValid())
	{
		CurrentBufferedAbilityHandle = ServerSideHandle;
	}
}

FGameplayAbilitySpecHandle UNeonInputBufferComponent::FindAbilitySpecHandleByClass(TSubclassOf<UGameplayAbility> AbilityClass) const
{
	if (AbilitySystemComponent.IsValid() && AbilityClass)
	{
		for (const FGameplayAbilitySpec& Spec : AbilitySystemComponent->GetActivatableAbilities())
		{
			if (Spec.Ability && Spec.Ability->GetClass() == AbilityClass)
			{
				return Spec.Handle;
			}
		}
	}

	return FGameplayAbilitySpecHandle();
}

void UNeonInputBufferComponent::OnBlockingTagChanged(const FGameplayTag Tag, int32 NewCount)
{
	if (NewCount == 0)
	{
		TryActivateBufferedAbility();
	}
}

void UNeonInputBufferComponent::TryActivateBufferedAbility()
{
	if (!AbilitySystemComponent.IsValid())
	{
		return;
	}

	if (AbilitySystemComponent->HasMatchingGameplayTag(BlockingTagToListen))
	{
		return;
	}

	if (CurrentBufferedAbilityHandle.IsValid())
	{
		AbilitySystemComponent->TryActivateAbility(CurrentBufferedAbilityHandle);
		CurrentBufferedAbilityHandle = FGameplayAbilitySpecHandle();
	}
}

void UNeonInputBufferComponent::UnregisterBlockingTagDelegate()
{
	if (AbilitySystemComponent.IsValid() && TagChangedDelegateHandle.IsValid())
	{
		AbilitySystemComponent->UnregisterGameplayTagEvent(
			TagChangedDelegateHandle, BlockingTagToListen, EGameplayTagEventType::NewOrRemoved);
		TagChangedDelegateHandle.Reset();
	}
}

