// Copyright Epic Games, Inc. All Rights Reserved.
#include "NeonLobbyCharacter.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(NeonLobbyCharacter)

void ANeonLobbyCharacter::PreInitializeComponents()
{
	Super::PreInitializeComponents();
}

void ANeonLobbyCharacter::BeginPlay()
{
	Super::BeginPlay();
}

void ANeonLobbyCharacter::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Super::EndPlay(EndPlayReason);
}

UActorComponent* ANeonLobbyCharacter::GetComponentByName(FString Name) const
{
	for (UActorComponent* Component : GetComponents())
	{
		if (Component && Component->GetName()== Name)
		{
			return Component;
		}
	}
	return nullptr;
}

