// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Chooser.h"
#include "Camera/CameraShakeBase.h"
#include "Character/NeonCharacterDefines.h"
#include "Components/ActorComponent.h"
#include "Weapons/NeonWeaponDataAsset.h"
#include "NeonCameraDataComponent.generated.h"

struct FRepDamageInfo;
class ACharacter;
class UNeonHitCameraConfig;
class ULyraHealthSet;
class UNeonCharacterMovementComponentBase;
class UNeonShootWeaponDataAsset;
class UNeonCameraMode;
class ALyraCharacter;
class UCameraModifier;
struct FNeonCameraData;
struct FModifierData;
class IPawnStateInterface;
class UNeonCameraStateDataAsset;
class UCanvas;
class AHUD;
class FAutoConsoleCommand;
class UCameraRigAsset;
class UCameraAsset;
class UDataTable;

UCLASS(Blueprintable, BlueprintType, ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class NEONGAME_API UNeonCameraDataComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UNeonCameraDataComponent();

	UPROPERTY(EditDefaultsOnly, Category = "Camera")
	TObjectPtr<UNeonCameraStateDataAsset> CameraStateData;

	UPROPERTY(EditDefaultsOnly, Category = "Camera")
	TObjectPtr<UNeonHitCameraConfig> HitConfig;

	UPROPERTY(EditDefaultsOnly, Category = "Camera Modifier")
	TObjectPtr<UDataTable> CameraStateTable;

	UFUNCTION(BlueprintCallable)
	TSubclassOf<UNeonCameraMode> FindCameraModeForState();

	FORCEINLINE FNeonCameraData* GetCurrentCameraData() const
	{
		return CurrentCameraData;
	}

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	void UpdateCameraState();

	UFUNCTION()
	void OnDamageReceived(const FRepDamageInfo& DamageInfo);

	TSubclassOf<UCameraShakeBase> EvaluateCameraShakeFromHitFilter(const UChooserTable* InCameraShakeChooser, FNeonHitFilter& InHitFilter, FNeonHitOutputFilter& InOutFilter);

public:
	virtual void TickComponent(float DeltaTime, ELevelTick TickType,
	                           FActorComponentTickFunction* ThisTickFunction) override;

private:
	UPROPERTY()
	TObjectPtr<ALyraCharacter> OwnerCharacter;

	UPROPERTY()
	TObjectPtr<const ULyraHealthSet> HealthSet;

	UNeonWeaponDataAsset* GetActiveWeaponData() const;

	UPROPERTY()
	TObjectPtr<UNeonCharacterMovementComponentBase> MovementComponent;

	UPROPERTY()
	TObjectPtr<UCameraRigAsset> CurrentCameraRig;

	UPROPERTY()
	TSubclassOf<UNeonCameraMode> CurrentCameraMode;

	FNeonCameraData* CurrentCameraData;

	UPROPERTY()
	FGameplayTag CurrentActiveCameraTag;

	EHeroHitDirection CalculateHitDirection(const FVector& HitLocation);


#pragma region DrawDebug
	bool bShowDebugGrid;
	FDelegateHandle OnDrawDebugDelegateHandle;
	static FAutoConsoleCommand* DebugGridCommand;

	UFUNCTION()
	void DrawDebugGrid(AHUD* HUD, UCanvas* Canvas) const;
#pragma endregion
};
