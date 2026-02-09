// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "LyraPlayerState.h"
#include "NeonPlayerState.generated.h"


/**
 * ANeonPlayerState
 *
 *	Base player state class used by this project.
 */
UCLASS(Config = Game)
class NEONGAME_API ANeonPlayerState : public ALyraPlayerState
{
	GENERATED_BODY()

public:
	ANeonPlayerState(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

	virtual void Tick(float DeltaTime) override;
	//~AActor interface
	virtual void PreInitializeComponents() override;
	virtual void PostInitializeComponents() override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	//~End of AActor interface

};
