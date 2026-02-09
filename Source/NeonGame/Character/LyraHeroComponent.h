// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "Components/GameFrameworkInitStateInterface.h"
#include "Components/PawnComponent.h"
#include "GameFeatures/GameFeatureAction_AddInputContextMapping.h"
#include "GameplayAbilitySpecHandle.h"
#include "CharacterComponent/Camera/NeonCameraData.h"
#include "LyraHeroComponent.generated.h"

namespace EEndPlayReason { enum Type : int; }
struct FLoadedMappableConfigPair;
struct FMappableConfigPair;

class UGameFrameworkComponentManager;
class UInputComponent;
class ULyraCameraMode;
class ULyraInputConfig;
class UObject;
struct FActorInitStateChangedParams;
struct FFrame;
struct FGameplayTag;
struct FInputActionValue;
struct FInputActionInstance;
class UInputAction;
class ULyraInputComponent;

USTRUCT(BlueprintType)
struct FGMPanelMessage
{
	GENERATED_BODY()
};

/**
 * Component that sets up input and camera handling for player controlled pawns (or bots that simulate players).
 * This depends on a PawnExtensionComponent to coordinate initialization.
 */
UCLASS(Blueprintable, Meta=(BlueprintSpawnableComponent))
class NEONGAME_API ULyraHeroComponent : public UPawnComponent, public IGameFrameworkInitStateInterface
{
	GENERATED_BODY()

public:

	ULyraHeroComponent(const FObjectInitializer& ObjectInitializer);

	/** Returns the hero component if one exists on the specified actor. */
	UFUNCTION(BlueprintPure, Category = "Lyra|Hero")
	static ULyraHeroComponent* FindHeroComponent(const AActor* Actor) { return (Actor ? Actor->FindComponentByClass<ULyraHeroComponent>() : nullptr); }
	
	/** Adds mode-specific input config */
	void AddAdditionalInputConfig(const ULyraInputConfig* InputConfig);

	/** Removes a mode-specific input config if it has been added */
	void RemoveAdditionalInputConfig(const ULyraInputConfig* InputConfig);

	/** True if this is controlled by a real player and has progressed far enough in initialization where additional input bindings can be added */
	bool IsReadyToBindInputs() const;
	
	/** The name of the extension event sent via UGameFrameworkComponentManager when ability inputs are ready to bind */
	static const FName NAME_BindInputsNow;

	/** The name of this component-implemented feature */
	static const FName NAME_ActorFeatureName;

	//~ Begin IGameFrameworkInitStateInterface interface
	virtual FName GetFeatureName() const override { return NAME_ActorFeatureName; }
	virtual bool CanChangeInitState(UGameFrameworkComponentManager* Manager, FGameplayTag CurrentState, FGameplayTag DesiredState) const override;
	virtual void HandleChangeInitState(UGameFrameworkComponentManager* Manager, FGameplayTag CurrentState, FGameplayTag DesiredState) override;
	virtual void OnActorInitStateChanged(const FActorInitStateChangedParams& Params) override;
	virtual void CheckDefaultInitialization() override;
	//~ End IGameFrameworkInitStateInterface interface

	// 支持TopDown模式外部调用
	virtual void InitializePlayerInput(UInputComponent* PlayerInputComponent);

protected:

	virtual void OnRegister() override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

#pragma region InteractDevice
public:
	/** Adds Interact Device input config */
	void AddInteractDeviceInputConfig(const ULyraInputConfig* InputConfig);

	/** Removes a Interact Device input config if it has been added */
	void RemoveInteractDeviceInputConfig(const ULyraInputConfig* InputConfig);
#pragma endregion

public:
	virtual void Input_MoveEx(const FInputActionInstance& InputActionInstance, FGameplayTag InputTag);
	virtual void Input_LookMouseOrStickEx(const FInputActionInstance& InputActionInstance, FGameplayTag InputTag);
	virtual void Input_AbilityInputTagTriggered(const FInputActionInstance& InputActionInstance, FGameplayTag InputTag);
	virtual void Input_AbilityInputTagStarted(const FInputActionInstance& InputActionInstance, FGameplayTag InputTag);
	virtual void Input_AbilityInputTagOngoing(const FInputActionInstance& InputActionInstance, FGameplayTag InputTag);
	virtual void Input_AbilityInputTagCanceled(const FInputActionInstance& InputActionInstance, FGameplayTag InputTag);
	virtual void Input_AbilityInputTagCompleted(const FInputActionInstance& InputActionInstance, FGameplayTag InputTag);
	
	virtual void Input_TopDownMove(const FInputActionInstance& InputActionInstance, FGameplayTag InputTag);
	
	virtual void Input_GMPanel(const FInputActionInstance& InputActionInstance, FGameplayTag InputTag);
	
	virtual void Input_BugReport(const FInputActionInstance& InputActionInstance, FGameplayTag InputTag);
	virtual void Input_MonsterInfoReportWithLog(const FInputActionInstance& InputActionInstance, FGameplayTag InputTag);
	
	virtual void Input_InteractDeviceTriggered(const FInputActionInstance& InputActionInstance, FGameplayTag InputTag);
	virtual void Input_InteractDeviceStarted(const FInputActionInstance& InputActionInstance, FGameplayTag InputTag);
	virtual void Input_InteractDeviceOngoing(const FInputActionInstance& InputActionInstance, FGameplayTag InputTag);
	virtual void Input_InteractDeviceCanceled(const FInputActionInstance& InputActionInstance, FGameplayTag InputTag);
	virtual void Input_InteractDeviceCompleted(const FInputActionInstance& InputActionInstance, FGameplayTag InputTag);

	UPROPERTY(EditAnywhere)
	TArray<FInputMappingContextAndPriority> DefaultInputMappings;
protected:

	/** True when player input bindings have been applied, will never be true for non - players */
	bool bReadyToBindInputs;

public:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	TObjectPtr<UInputAction> InputActionSprintHold = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	TObjectPtr<UInputAction> InputActionSprintPress = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	bool bDebug = false;
	
	UFUNCTION()
	void OnCharacterStandEvent(AActor* Actor);
};
