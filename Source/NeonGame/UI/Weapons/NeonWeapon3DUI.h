// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

//#include "CommonActivatableWidget.h"
#include "GameplayTagContainer.h"
#include "Blueprint/UserWidget.h"
#include "Curves/CurveVector.h"
#include "CommonTextBlock.h"
#include "Components/ProgressBar.h"
#include "Engine/DataTable.h"
#include "NeonWeapon3DUI.generated.h"

class AActor;
class ALyraCharacter;
class ULyraCameraComponent;
class UNeonWeaponStateComponent;
class UNeonShootWeaponInstance;
class ULyraWeaponInstance;


USTRUCT(BlueprintType)
struct FWeapon3DUIData : public FTableRowBase
{
	GENERATED_BODY()
	/// 道具ID
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 WeaponItemID{ 0 };

	/// 描述
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FText Display;

	// 颜色变化值1
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 ColorChangeValue1{0};

	// 颜色变化值2
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 ColorChangeValue2{0};

	// 颜色变化值3
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 ColorChangeValue3{0};

	// 闪烁变化值
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 FlashValue{0};

};

UCLASS(Blueprintable)
class UNeonWeapon3DUI : public UUserWidget
{
	GENERATED_BODY()

public:
	UNeonWeapon3DUI(const FObjectInitializer& ObjectInitializer);

	virtual void NativeOnInitialized() override;

	virtual void NativeConstruct()override;

	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	
	virtual void NativeDestruct() override;

	UFUNCTION(BlueprintCallable, BlueprintImplementableEvent)
	void OnShowColor1();

	UFUNCTION(BlueprintCallable, BlueprintImplementableEvent)
	void OnShowColor2();

	UFUNCTION(BlueprintCallable, BlueprintImplementableEvent)
	void OnShowColor3();

	UFUNCTION(BlueprintCallable, BlueprintImplementableEvent)
	void OnLowValueFlash();

	UFUNCTION(BlueprintCallable, BlueprintImplementableEvent)
	void OnLowAmmo();

	UFUNCTION(BlueprintCallable, BlueprintImplementableEvent)
	void OnOutLowAmmo();
protected:
	// 平滑过渡时间
	UPROPERTY(EditAnywhere, Category = "Param")
	float SmoothSpeed{1.f};

	float bSmoothAdd{ 1.f };

	UPROPERTY(BlueprintReadWrite, meta = (BindWidgetOptional))
	TObjectPtr<UCommonTextBlock> TxtNumPresent{ nullptr };

	UPROPERTY(BlueprintReadWrite, meta = (BindWidgetOptional))
	TObjectPtr<UCommonTextBlock> TxtNumMax{ nullptr };

	UPROPERTY(BlueprintReadWrite, meta = (BindWidgetOptional))
	TObjectPtr<UProgressBar> BarMain{ nullptr };

private:
	//注册武器热量改变事件
	void RegisterHeatValueChangeEvent(UNeonWeaponStateComponent* WeaponStateComponent);

	//改变颜色
	void ChangeWeapon3DUIColor(UNeonShootWeaponInstance* WeaponInstance);

	UFUNCTION()
	void OnHeatValueChangeEvent(UNeonShootWeaponInstance* WeaponInstance);

	UFUNCTION()
	void OnWeaponChangedEvent(ULyraWeaponInstance* OldWeaponInstance, ULyraWeaponInstance* NewWeaponInstance);

	void HandleWeapon3DUIDataLoaded(const FWeapon3DUIData* Weapon3DUIData);

	void SetColorChangeValue();

	bool HasHeatValueChangeEvent{ false };

	//是否处于平滑国过渡
	bool bHeatValueSmoothing{ false };

	//开始进度
	float HeatValueStartPercent{ 0.f };
	
	//目标进度
	float HeatValueTargetPercent{0.f};

	//当前进度
	float HeatValueCurPercent{ 0.f };

	int32 ColorChangeValue1{ 0 };
	int32 ColorChangeValue2{ 0 };
	int32 ColorChangeValue3{ 0 };
	int32 FlashValue{ 0 };
	bool IsLowAmmoing{ false };
};
