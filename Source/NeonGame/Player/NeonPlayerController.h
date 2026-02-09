// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "LyraPlayerController.h"
#include "NeonPlayerController.generated.h"

class UCharacterInputComponent;


DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnCombatStateChanged, bool, bNewInCombat);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnInputKeyDelegate, FKey, InKey, EInputEvent, InInputEvent);

/**
 * ANeonPlayerController
 *	The base player controller class used by this project.
 */
UCLASS(Config = Game, Meta = (ShortTooltip = "The base player controller class used by this project."))
class NEONGAME_API ANeonPlayerController : public ALyraPlayerController
{
	GENERATED_BODY()

public:
	ANeonPlayerController(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

	//~AActor interface
	virtual void PreInitializeComponents() override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	//~End of AActor interface
	
	//~AController interface
	virtual void OnPossess(APawn* InPawn) override;
	virtual void OnUnPossess() override;
	//~End of AController interface

	virtual bool InputKey(const FInputKeyEventArgs& Params) override;

	FRotator GetControlRotationByPawn(APawn* InPawn) const;
	
	UPROPERTY(BlueprintReadWrite)
	FOnInputKeyDelegate OnInputKeyDelegate;
};