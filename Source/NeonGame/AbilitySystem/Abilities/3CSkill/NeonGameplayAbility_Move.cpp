// Copyright Epic Games, Inc. All Rights Reserved.

#include "NeonGameplayAbility_Move.h"
#include "GameplayTagContainer.h"
#include "AbilitySystem/Abilities/LyraGameplayAbility.h"
#include "AbilitySystem/TargetData/NeonGameplayAbilityTargetData_Input.h"
#include "Character/LyraCharacter.h"
#include "Player/LyraPlayerController.h"
#include "Character/LyraCharacterMovementComponent.h"
#include "RootMotion/VMM_Library.h"
#include "Kismet/KismetMathLibrary.h"
#include "AbilitySystem/LyraAbilitySystemComponent.h"
#include "Engine/World.h"
#include "Tools/NeonLogSetting.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(NeonGameplayAbility_Move)


UNeonGameplayAbility_Move::UNeonGameplayAbility_Move(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::LocalOnly;
}

bool UNeonGameplayAbility_Move::CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayTagContainer* SourceTags, const FGameplayTagContainer* TargetTags, FGameplayTagContainer* OptionalRelevantTags) const
{
	return Super::CanActivateAbility(Handle, ActorInfo, SourceTags, TargetTags, OptionalRelevantTags);
}

void UNeonGameplayAbility_Move::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);

	do 
	{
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

		ALyraPlayerController* LyraController = LyraCharacter ? LyraCharacter->GetLyraPlayerController() : nullptr;
		if (nullptr != LyraController)
		{
			LyraController->SetIsAutoRunning(false);
		}

		UNeonCharacterMovementComponentBase* NeonCharacterMovementComponentBase = Cast<UNeonCharacterMovementComponentBase>(LyraCharacter->GetCharacterMovement());
		if (nullptr == NeonCharacterMovementComponentBase)
		{
			break;
		}

		const FNeonGameplayAbilityTargetData_Input* InputData = static_cast<const FNeonGameplayAbilityTargetData_Input*>(TriggerEventData->TargetData.Get(0));

		// InputData->InputMove
		FVector2D Value(InputData->InputMove.X, InputData->InputMove.Y);
		if (InputData->bStop)
		{
			Value.X = 0.f;
			Value.Y = 0.f;
		}
		else if (NeonCharacterMovementComponentBase->IsRescueDownedInputMode())
		{
			if (Value.Y < 0.0f)
			{
				Value.X = 0.0f;
				Value.Y = -Value.Y;
			}
			else
			{
				Value.X = 0.0f;
				Value.Y = 0.0f;
			}
		}
		LyraCharacter->SetLastInputMove(Value);
		NeonCharacterMovementComponentBase->SetMovementInput(!Value.IsNearlyZero());
		
		ULyraAbilitySystemComponent* LyraASC = GetLyraAbilitySystemComponentFromActorInfo();
		if (nullptr == LyraASC)
		{
			break;
		}

		if (Value.IsNearlyZero(0.0001))
		{
			NeonCharacterMovementComponentBase->StopMovement();
		}
		else
		{
			double InAngle = UKismetMathLibrary::DegAtan2(Value.X, Value.Y);

			EInputDirection InputDirection = UVMM_Library::GetInputDirectionType(InAngle, AngleTolerance);

			if (bDebug)
			{
				NEON_UE_LOG(this, LogNeonCharacterAbility, Log, TEXT("UNeonGameplayAbility_Move::ActivateAbility, GFrameCounter:%lld InputDirection:%d, XY:(%f,%f)"), GFrameCounter, InputDirection, Value.X, Value.Y);
			}
			
			NeonCharacterMovementComponentBase->StartMovement(InputDirection);
		}
	} while (0);


	K2_EndAbility();
}

void UNeonGameplayAbility_Move::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

void UNeonGameplayAbility_Move::OnGiveAbility(const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilitySpec& Spec)
{
	Super::OnGiveAbility(ActorInfo, Spec);

	if (nullptr != ActorInfo && ActorInfo->AbilitySystemComponent.IsValid())
	{
		if (BlockTag.IsValid())
		{
			// FDelegateHandle EventTagHandle = ActorInfo->AbilitySystemComponent->RegisterGameplayTagEvent(BlockTag, EGameplayTagEventType::NewOrRemoved).AddUObject(this, &UNeonGameplayAbility_Move::OnGameplayTagNewOrRemovedCallback);
			ActorInfo->AbilitySystemComponent->RegisterGameplayTagEvent(BlockTag, EGameplayTagEventType::NewOrRemoved).AddUObject(this, &UNeonGameplayAbility_Move::OnGameplayTagNewOrRemovedCallback);
		}
	}
}

void UNeonGameplayAbility_Move::OnGameplayTagNewOrRemovedCallback(const FGameplayTag InTag, int32 NewCount)
{
	if (nullptr != GetWorld() && (GetWorld()->GetNetMode() == NM_Client || GetWorld()->GetNetMode() == NM_Standalone))
	{
	}
}

