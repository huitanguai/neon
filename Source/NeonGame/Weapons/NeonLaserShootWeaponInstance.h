// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "NeonShootWeaponInstance.h"
#include "NeonLaserShootWeaponInstance.generated.h"

/**
 * 激光武器
 */
UCLASS()
class UNeonLaserShootWeaponInstance : public UNeonShootWeaponInstance
{
	GENERATED_BODY()

protected:
	virtual void OnStartFire() override;
	virtual void OnStopFire() override;
	virtual void Tick(float DeltaSeconds) override;

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	int32 ContinueLaserSoundID = -1;
	
	float UpLoadTimer = 0.f;
	UFUNCTION(BlueprintNativeEvent)
	void UpdateContinueLaserFX(float DeltaSeconds);

	UFUNCTION(BlueprintNativeEvent)
	void ReleaseLaserFX();

	UPROPERTY()
	TObjectPtr<UFXSystemComponent> ContinueLaserFX;

	UFUNCTION(Server,Unreliable)
	void UpLoadLaserEndLocationToServer(FVector EndLocation);

	UPROPERTY(Transient, ReplicatedUsing = OnRep_LaserEndLocation)
	FVector LaserEndLocation;

	void SetLaserEndLocation(FVector& Location);

	UFUNCTION(BlueprintNativeEvent)
	void OnRep_LaserEndLocation();

	UFUNCTION(BlueprintNativeEvent)
	void CreateLaser();

	UFUNCTION(BlueprintNativeEvent)
	void UpdateLaserEndLocation(FVector& Location);

	virtual void SegementFireLastShootInner() override;
};
