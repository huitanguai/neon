// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "CommonUserWidget.h"
#include "GameplayTagContainer.h"
#include "NeonWeaponWidgetBase.h"
#include "Components/Image.h"
#include "UI/Weapons/CircumferenceMarkerWidget.h"
#include "NeonReticleWidgetBase.generated.h"

class ANeonCharacterBase;
class UNeonShootWeaponDataAsset;
class UNeonWeaponStateComponent;
class UNeonShootWeaponInstance;
class ULyraInventoryItemInstance;
class ULyraWeaponInstance;
/**
 * 
 */
UCLASS()
class UNeonReticleWidgetBase : public UNeonWeaponWidgetBase
{
	GENERATED_BODY()

public:
	UNeonReticleWidgetBase(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

	UFUNCTION(BlueprintImplementableEvent)
	void OnWeaponInitialized();

	virtual void InitializeFromWeapon(ULyraWeaponInstance* InWeapon) override;

	virtual void NativeConstruct() override;
	
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	virtual void NativeDestruct() override;

	float GetCurrentReticleRaidus();

	UFUNCTION()
	void UpdateTargetCirclePredictLocation(UNeonShootWeaponInstance* Weapon,FVector& Location);

	UFUNCTION(BlueprintNativeEvent)
	void OnPlayerControllerInput(const float& DeltaYaw,const float& DeltaPitch);
protected:
	UPROPERTY()
	float CurrentPoseStateRate = 1.0f;
	UFUNCTION(BlueprintCallable, BlueprintPure,BlueprintNativeEvent)
	float GetCrossHairRateByCharacterState();

	//当前移动带来的半径增量
	UPROPERTY()
	float CurrentInputRateRadiusAdd = 0.f;

	UFUNCTION(BlueprintNativeEvent)
	void InputRateRecovery(float DeltaTime);

	UFUNCTION(BlueprintNativeEvent)
	void StateExraAddRadiusUpdate(float DeltaTime);
	
	UFUNCTION(BlueprintCallable,BlueprintNativeEvent)
	void OnWeaponShoot(UNeonShootWeaponInstance* Weapon);

	float GetAllRate();

	float GetAllExtraAdd();

	// 移动导致的额外半径当前值（插值用）
	UPROPERTY()
	float CurrentMoveExtraAdd = 0.0f;

	// 开火导致的额外半径当前值（插值用）
	UPROPERTY()
	float CurrentFireExtraAdd = 0.0f;

	UPROPERTY()
	bool bFireExtraStateHold = false;

	UPROPERTY()
	float FireExtraStateHoldTimer = 0.f;
	
	UFUNCTION(BlueprintNativeEvent)
	bool GetCharacterIsIdle();

	UFUNCTION(BlueprintNativeEvent)
	bool GetCharacterIsFiring();

	

	FVector2D OriPosition = FVector2D::ZeroVector;
	FVector2D TargetDotOriPosition = FVector2D::ZeroVector;
	bool bIsOffset = false;
	float CheckOffsetHoldTimer = 0.f;
	float CheckTargetDotVisibilityTimer = 0.f;

	//lerp
	// 当前准心目标位置
	FVector2D CurrentTargetPosition;
	// 起始位置
	FVector2D LerpStartPosition;
	// Lerp开始时间
	float LerpStartTime = 0.0f;
	// Lerp总时间
	float LerpTotalTime = 0.0f;
	// 是否正在Lerp
	bool bIsLerping = false;
	//lerp --- end
	
	UFUNCTION(BlueprintCallable,BlueprintNativeEvent)
	void OnWeaponPredictHit(UNeonShootWeaponInstance* Weapon,FHitResult& HitResult);
	UFUNCTION(BlueprintNativeEvent)
	void CheckOffsetMaxHoldTime(float DeltaTime);
	UFUNCTION(BlueprintNativeEvent)
	void ResetOffset();
	UFUNCTION(BlueprintNativeEvent)
	void LerpPredictHitPosition(float DeltaTime);
	UFUNCTION(BlueprintCallable,BlueprintNativeEvent)
	void UpdatePredictInner(UNeonShootWeaponInstance* Weapon,FVector& Location);

	UFUNCTION(BlueprintNativeEvent)
	void EnsureRadiusCoversTargetDot(float DeltaTime);

	UFUNCTION(BlueprintCallable,BlueprintNativeEvent)
	void OnWeaponStopFire(UNeonShootWeaponInstance* Weapon);

	UFUNCTION(BlueprintCallable,BlueprintNativeEvent)
	void OnAimTargetChange(ANeonCharacterBase* AimTarget);

	UFUNCTION(BlueprintCallable,BlueprintNativeEvent)
	void OnHitTarget(UNeonShootWeaponInstance* HitWeaponInstance,AActor* HitCharacter);

	UFUNCTION(BlueprintCallable,BlueprintNativeEvent)
	void OnKillTarget(UNeonShootWeaponInstance* HitWeaponInstance,AActor* HitCharacter);

	UFUNCTION(BlueprintCallable,BlueprintNativeEvent)
	void ReplayAnimation(UWidgetAnimation* Animation);

	UFUNCTION(BlueprintCallable,BlueprintNativeEvent)
	void RefreshAimTarget();

	UPROPERTY(BlueprintReadWrite,meta = (BindWidgetOptional))
	TObjectPtr<UCircumferenceMarkerWidget> CrossHairs;

	UPROPERTY(BlueprintReadWrite,meta = (BindWidgetOptional))
	TObjectPtr<UCircumferenceMarkerWidget> Hit_Elimaination;

	UPROPERTY(BlueprintReadWrite,meta = (BindWidgetOptional))
	TObjectPtr<UCircumferenceMarkerWidget> Kill_Elimaination;

	UPROPERTY(Transient,BlueprintReadWrite,meta = (BindWidgetAnimOptional))
	TObjectPtr<UWidgetAnimation> AnimOnHit;

	UPROPERTY(Transient,BlueprintReadWrite,meta = (BindWidgetAnimOptional))
	TObjectPtr<UWidgetAnimation> AnimOnKill;

	UPROPERTY(BlueprintReadWrite,meta = (BindWidgetOptional))
	TObjectPtr<UWidget> TargetDot;
	
	UPROPERTY(BlueprintReadWrite,meta = (BindWidgetOptional))
	TObjectPtr<UWidget> TargetDotPredictCircle;

	// 动态设置
	UPROPERTY(BlueprintReadWrite)
	FLinearColor CrossHairsColor = FLinearColor(1,1,1,1);
	
	float GetCrossHairIncreaseSpeed(UNeonShootWeaponDataAsset* ShootWeaponDataAsset);
	float GetCrossHairDecreaseSpeed(UNeonShootWeaponDataAsset* ShootWeaponDataAsset);
	float GetCrossHairMinRadius(UNeonShootWeaponDataAsset* ShootWeaponDataAsset);
	float GetCrossHairMaxRadius(UNeonShootWeaponDataAsset* ShootWeaponDataAsset);
};
