// Fill out your copyright notice in the Description page of Project Settings.


#include "AbilitySystem/Abilities/NeonGameplayAbility_Range.h"

#include "AbilitySystemComponent.h"
#include "DrawDebugHelpers.h"
#include "TimerManager.h"
#include "AI/NeonAIBlueprintLibrary.h"
#include "AI/Character/NeonAICharacter.h"
#include "AI/Character/NeonAIController.h"
#include "AI/Component/NeonAIHatredComponent.h"
#include "Base/Character/NeonCharacterBase.h"
#include "Base/Components/NeonCharacterMovementComponentBase.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "Equipment/Projectile/NeonProjectileBase.h"
#include "GameFramework/Character.h"
#include "Tools/NeonBlueprintFunctionLibrary.h"


UNeonGameplayAbility_Range::UNeonGameplayAbility_Range(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::LocalPredicted;
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
}

void UNeonGameplayAbility_Range::CalculateProjectileSolution(FProjectileCalculationParams& CalculationParams, FProjectileSolution& OutProjectileSolution, const FVector StartLocation, const FVector EndLocation)
{
	CalculationParams.StartLocation = StartLocation;
	CalculationParams.TargetLocation = EndLocation;

	UNeonBlueprintFunctionLibrary::CalculateProjectileSolution(OutProjectileSolution, CalculationParams);
}


FTransform UNeonGameplayAbility_Range::GetTransformFromSocket() const
{
	if (const auto Character = Cast<ACharacter>(GetAvatarActorFromActorInfo()))
	{
		if (const auto Mesh = Character->GetMesh())
		{
			if (Mesh->DoesSocketExist(SpawnSocket))
			{
				return Mesh->GetSocketTransform(SpawnSocket);
			}
		}
	}
	return FTransform();
}

bool UNeonGameplayAbility_Range::HasMatchingGameplayTag_AS(FGameplayTag TagToCheck) const
{
	if (auto ASC = GetAbilitySystemComponentFromActorInfo())
	{
		return ASC->HasMatchingGameplayTag(TagToCheck);
	}
	return false;
}
bool UNeonGameplayAbility_Range::VMM_SetCharacterRotation_AS(FRotator Rotation)
{
	if (auto Character = Cast<ANeonCharacterBase>(GetAvatarActorFromActorInfo()))
	{
		if (auto MovementComp = Cast<UNeonCharacterMovementComponentBase>(Character->GetCharacterMovement()))
		{
			return MovementComp->OnSetCharacterRotation(Rotation.Quaternion());
		}
	}
	return false;
}

float UNeonGameplayAbility_Range::FixedTurn(float CurrentYaw, float TargetYaw, float DeltaYaw)
{
	return FMath::FixedTurn(CurrentYaw, TargetYaw, DeltaYaw);
}

