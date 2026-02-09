// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once
#include "ModularCharacter.h"

#include "NeonLobbyCharacter.generated.h"

class AModularCharacter;

UCLASS(Config = Game, Meta = (ShortTooltip = "The base Lobby character pawn class used by this project."))
class NEONGAME_API ANeonLobbyCharacter : public AModularCharacter
{
	GENERATED_BODY()

public:
	virtual void PreInitializeComponents() override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UFUNCTION(BlueprintCallable, Category = "Actor", meta = (ComponentClass = "/Script/Engine.ActorComponent"), meta = (DeterminesOutputType = "ComponentClass"))
	UActorComponent* GetComponentByName(FString Name) const;
};
