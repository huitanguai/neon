// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonLogicFootStepComponent.h"
#include "AkAudioEvent.h"
#include "AkGameplayStatics.h"
#include "AI/Subsystem/NeonAIStimulusSubsystem.h"
#include "Audio/NeonLogicFootStepData.h"
#include "Base/Components/NeonCharacterMovementComponentBase.h"
#include "Character/LyraCharacter.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Perception/AISense_Hearing.h"
#include "Tools/NeonBlueprintFunctionLibrary.h"
#include "Tools/NeonGameplayGlobalGameSetting.h"


UNeonLogicFootStepComponent::UNeonLogicFootStepComponent(const FObjectInitializer& ObjectInitializer):
	Super(ObjectInitializer), AccumulatedTime(0)
{
	PrimaryComponentTick.bCanEverTick = true;
}

void UNeonLogicFootStepComponent::BeginPlay()
{
	Super::BeginPlay();
	CharacterPtr = Cast<ALyraCharacter>(GetOwner());
}

bool UNeonLogicFootStepComponent::CheckFootStepCondition() const
{
	return CharacterPtr->GetVelocity().Size2D() > 0.0f &&
		!CharacterPtr->HasAnyMatchingGameplayTags(FootStepData->TagsToBlock);
}

void UNeonLogicFootStepComponent::TickComponent(float DeltaTime, ELevelTick TickType,
                                                FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (!CharacterPtr.IsValid() || !FootStepData || !CharacterPtr->GetCharacterMovement())
	{
		return;
	}

	float Speed = CharacterPtr->GetVelocity().Size2D();
	const FGameplayTag& CurrentGaitGameplayTag = CharacterPtr->GetCurrentGaitGameplayTag();

	float CurrentStepInterval;

	if (CurrentGaitGameplayTag == UNeonGameplayGlobalGameSetting::GetLocomotionGaitModeWalk())
	{
		CurrentStepInterval = FootStepData->WalkStepInterval;
	}
	else if (CurrentGaitGameplayTag == UNeonGameplayGlobalGameSetting::GetLocomotionGaitModeRun())
	{
		CurrentStepInterval = FootStepData->RunStepInterval;
	}
	else if (CurrentGaitGameplayTag == UNeonGameplayGlobalGameSetting::GetLocomotionGaitModeSprint())
	{
		CurrentStepInterval = FootStepData->SprintStepInterval;
	}
	else
	{
		return;
	}
	
	/*/switch (Gait)
	{
		// Calculate interval and speed matching
	case 0:
		CurrentStepInterval = FootStepData->WalkStepInterval;
		break;
	case 1:
		CurrentStepInterval = FootStepData->RunStepInterval;
		break;
	case 2:
		CurrentStepInterval = FootStepData->SprintStepInterval;
		break;
	default:
		return;
	}
	*/

	if (CheckFootStepCondition())
	{
		AccumulatedTime += DeltaTime;

		if (AccumulatedTime >= CurrentStepInterval)
		{
			PlayFootstepSound();
			AccumulatedTime = 0.f;

			if (UNeonAIStimulusSubsystem* StimulusSubsystem = GetWorld()->GetSubsystem<UNeonAIStimulusSubsystem>())
			{
				StimulusSubsystem->OnReceivedFootStepEvent(CharacterPtr.Get());
			}
		}
	}
	else
	{
		AccumulatedTime = 0.0f;
	}
}

void UNeonLogicFootStepComponent::PlayFootstepSound()
{
	if (!CharacterPtr.IsValid()) return;
	UNeonCharacterMovementComponentBase* CharacterMovement = Cast<UNeonCharacterMovementComponentBase>(CharacterPtr->GetCharacterMovement());
	if (!CharacterMovement) return;
	UPhysicalMaterial* PhysicalMaterial = CharacterMovement -> GetCurrentPhysicsMaterial();
	EPhysicalSurface SurfaceType = SurfaceType_Default;
	if (PhysicalMaterial)
	{
		SurfaceType = PhysicalMaterial -> SurfaceType;
	}
}
