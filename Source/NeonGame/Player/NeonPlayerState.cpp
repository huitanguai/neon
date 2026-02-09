// Copyright Epic Games, Inc. All Rights Reserved.

#include "NeonPlayerState.h"

ANeonPlayerState::ANeonPlayerState(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	
}

void ANeonPlayerState::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
}

void ANeonPlayerState::PreInitializeComponents()
{
	Super::PreInitializeComponents();
}

void ANeonPlayerState::PostInitializeComponents()
{
	Super::PostInitializeComponents();
}

void ANeonPlayerState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
}