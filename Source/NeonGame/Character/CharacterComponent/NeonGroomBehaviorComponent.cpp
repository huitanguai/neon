// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonGroomBehaviorComponent.h"

#include "GroomComponent.h"
#include "Character/LyraCharacter.h"
#include "Components/SkeletalMeshComponent.h"

UNeonGroomBehaviorComponent::UNeonGroomBehaviorComponent(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer), CharacterPtr(nullptr)
{
	PrimaryComponentTick.bCanEverTick = true;
}

void UNeonGroomBehaviorComponent::BeginPlay()
{
	Super::BeginPlay();
	CharacterPtr = Cast<ALyraCharacter>(GetOwner());
}

void UNeonGroomBehaviorComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (CharacterPtr.IsValid() && CharacterPtr->GetMesh() && CharacterPtr->GroomHair && CharacterPtr->GroomHair->GroomAsset)
	{
		if (CharacterPtr->GetMesh()->bBlendPhysics)
		{
			CharacterPtr->GroomHair->SetEnableSimulation(false);
		}
		else
		{
			CharacterPtr->GroomHair->SetEnableSimulation(true);
		}
	}
}

