// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonControllableCharacterMovementComponent.h"

#include "GameFramework/Character.h"


// Sets default values for this component's properties
UNeonControllableCharacterMovementComponent::UNeonControllableCharacterMovementComponent(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	
}

void UNeonControllableCharacterMovementComponent::CalcVelocity(float DeltaTime, float Friction, bool bFluid, float BrakingDeceleration)
{
	UCharacterMovementComponent::CalcVelocity(DeltaTime, Friction, bFluid, BrakingDeceleration);
}

