// Copyright Epic Games, Inc. All Rights Reserved.

#include "NeonGameplayAbility_LookMouseOrStick.h"
#include "GameplayTagContainer.h"
#include "AbilitySystem/Abilities/LyraGameplayAbility.h"
#include "AbilitySystem/TargetData/NeonGameplayAbilityTargetData_LookMouseOrStick.h"
#include "Character/LyraCharacter.h"
#include "Player/LyraPlayerController.h"
#include "Character/LyraCharacterMovementComponent.h"
#include "RootMotion/VMM_Library.h"
#include "Kismet/KismetMathLibrary.h"
#include "Character/CharacterComponent/Camera/NeonCameraDataComponent.h"
#include "Character/CharacterComponent/Camera/NeonCameraData.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(NeonGameplayAbility_LookMouseOrStick)


UNeonGameplayAbility_LookMouseOrStick::UNeonGameplayAbility_LookMouseOrStick(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::LocalOnly;
}

bool UNeonGameplayAbility_LookMouseOrStick::CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayTagContainer* SourceTags, const FGameplayTagContainer* TargetTags, FGameplayTagContainer* OptionalRelevantTags) const
{
	return Super::CanActivateAbility(Handle, ActorInfo, SourceTags, TargetTags, OptionalRelevantTags);
}

void UNeonGameplayAbility_LookMouseOrStick::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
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

		UNeonCameraDataComponent* CameraDataComp = LyraCharacter->FindComponentByClass<UNeonCameraDataComponent>();
		if (nullptr == CameraDataComp)
		{
			break;
		}
		
		const FNeonGameplayAbilityTargetData_LookMouseOrStick* LookMouseOrStick = static_cast<const FNeonGameplayAbilityTargetData_LookMouseOrStick*>(TriggerEventData->TargetData.Get(0));
		FVector2D Value(LookMouseOrStick->InputMove.X, LookMouseOrStick->InputMove.Y);
		
		float YawValue = Value.X;
		float PitchValue = Value.Y;

		if (const FNeonCameraData* CameraData = CameraDataComp->GetCurrentCameraData())
		{
			if (Value.X != 0.0f && CameraData->GamepadYawCurve)
			{
				const float AbsYaw = FMath::Abs(Value.X);
				const float MappedAbsYaw = CameraData->GamepadYawCurve->GetFloatValue(AbsYaw);
				YawValue = MappedAbsYaw * FMath::Sign(Value.X);
			}

			if (Value.Y != 0.0f && CameraData->GamepadPitchCurve)
			{
				const float AbsPitch = FMath::Abs(Value.Y);
				const float MappedAbsPitch = CameraData->GamepadPitchCurve->GetFloatValue(AbsPitch);
				PitchValue = MappedAbsPitch * FMath::Sign(Value.Y);
			}
		}
		
		if (YawValue != 0.0f)
		{
			LyraCharacter->AddControllerYawInput(YawValue);
		}

		if (PitchValue != 0.0f)
		{
			LyraCharacter->AddControllerPitchInput(PitchValue);
		}
	} while (0);


	K2_EndAbility();
}

void UNeonGameplayAbility_LookMouseOrStick::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}



