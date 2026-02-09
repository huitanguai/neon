// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

//#include "CommonActivatableWidget.h"
#include "GameplayTagContainer.h"
#include "Blueprint/UserWidget.h"
#include "Curves/CurveVector.h"
#include "CommonNumericTextBlock.h"
#include "Components/CanvasPanel.h"
#include "GameFramework/GameplayMessageSubsystem.h"
#include "NeonBulletAmountHud.generated.h"

class AActor;
class ALyraCharacter;
class ULyraCameraComponent;
class FDelegateHandle;
class ULyraWeaponInstance;
class UNeonShootWeaponInstance;
class UNeonWeaponStateComponent;
struct FLyraInventoryChangeMessage;

UCLASS(Blueprintable)
class UNeonBulletAmountHud : public UUserWidget
{
	GENERATED_BODY()

public:
	UNeonBulletAmountHud(const FObjectInitializer& ObjectInitializer);

	virtual void NativeOnInitialized() override;

	virtual void NativeConstruct()override;

	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	
	virtual void NativeDestruct() override;

	UFUNCTION()
	void OnAffectTagChange(const FGameplayTag Tag, int32 IsAdd);

	//注册tag事件
	void RegisterBulletAmountHudTagEvent();

	UFUNCTION(BlueprintCallable, BlueprintImplementableEvent)
	void OnAffectTagChangeEvent(const FGameplayTag Tag, bool IsShow);

	// 肩射偏移
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Param")
	FVector2D ShoulderShotOffset{0.f, 0.f};
	// 备弹为0时的颜色
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Param")
	FSlateColor LowSpareAmmoColor;

	FGameplayMessageListenerHandle InventoryStackEventHandle;
	void OnInventoryStackChanged(FGameplayTag Channel, const FLyraInventoryChangeMessage& Payload);

protected:
	UFUNCTION()
	void OnPossessedPawnChanged(APawn* OldPawn, APawn* NewPawn);
	//死亡开始事件
	UFUNCTION()
	void OnDeathStartedEvent(AActor* OwningActor);

	//设置开始位置
	UFUNCTION(BlueprintCallable)
	void SetStartPos();

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UCommonNumericTextBlock> Amount{ nullptr };

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UCommonNumericTextBlock> MaxAmount{ nullptr };

	UPROPERTY(BlueprintReadWrite, meta = (BindWidgetOptional))
	TObjectPtr<UCanvasPanel> CanvasPanel{ nullptr };

private:
	UFUNCTION()
	void OnWeaponChangedEvent(ULyraWeaponInstance* OldWeaponInstance, ULyraWeaponInstance* NewWeaponInstance);

	UFUNCTION()
	void OnWeaponReloadDoneEvent(UNeonShootWeaponInstance* WeaponInstance, int32 LeftBulletNum, int32 SpareBulletNum);

	UFUNCTION()
	void OnWeaponShootEvent(UNeonShootWeaponInstance* WeaponInstance);

	UFUNCTION()
	void OnWeaponInstigatorSetEvent(UNeonShootWeaponInstance* WeaponInstance);

	UFUNCTION()
	void OnCharacterWeaponStateComponentInitEvent(ALyraCharacter* Character, UNeonWeaponStateComponent* WeaponStateComponent);
	
	void RegisterWeaponStateComponentgEvent(UNeonWeaponStateComponent* WeaponStateComponent);

	void RefreshAmmoValue(UNeonShootWeaponInstance* ShootWeaponInstance);

	void SetAmmoValue(int32 MagazineAmmoNum, int32 SpareAmmoNum);

	void ChangeSpareAmmoColor(int32 SpareAmmo);

	FDelegateHandle ADSTagHandle;
	FDelegateHandle GunFireHandle;
	int32 PreAmount{ 0 };
	FWidgetTransform InitTransform;
	bool HasEvent{ false };
	bool IsAiming{ false };
	bool IsLow{ false };
	FSlateColor NormalSpareAmmoColor;
};
