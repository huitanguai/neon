// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

//#include "CommonActivatableWidget.h"
#include "GameplayTagContainer.h"
#include "Curves/CurveFloat.h"
#include "Components/CanvasPanel.h"
#include "UI/IndicatorSystem/IndicatorUserWidget.h"
#include "NeonItemInteractUI.generated.h"

class AActor;
class ALyraCharacter;
class ULyraCameraComponent;
class ANeonItemInteractBase;
class UCurveFloat;

UCLASS(Blueprintable)
class UNeonItemInteractUI : public UIndicatorUserWidget
{
	GENERATED_BODY()

public:
	UNeonItemInteractUI(const FObjectInitializer& ObjectInitializer);


	virtual void NativeOnInitialized() override;

	virtual void NativeConstruct()override;

	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	virtual void NativeDestruct() override;

public:

	UFUNCTION(BlueprintCallable, BlueprintNativeEvent)
	void ShowInteract();

	UFUNCTION(BlueprintCallable, BlueprintNativeEvent)
	void HideInteract();
	
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent)
	void ShowIcon();
	
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent)
	void HideIcon();

	UFUNCTION(BlueprintCallable, BlueprintImplementableEvent)
	void EndIcon();

	UFUNCTION(BlueprintCallable, BlueprintNativeEvent)
	void ShowNearIcon();

	UFUNCTION(BlueprintCallable, BlueprintNativeEvent)
	void HideNearIcon();

	UFUNCTION(BlueprintCallable, BlueprintNativeEvent)
	void ShowFarIcon();

	UFUNCTION(BlueprintCallable, BlueprintNativeEvent)
	void HideFarIcon();
	
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent)
	void ChangeIcon(int32 ItemID, bool IsFull, ANeonItemInteractBase* NewItemInteract);

	void InitRichCurve();

	UFUNCTION(BlueprintCallable)
	void SetIsCustomTick(bool value);

	bool IsCustomTick{ false };

	UFUNCTION(BlueprintCallable)
	void SetIsChangeFarNear(bool value);

	bool IsChangeFarNear{ true };

	UPROPERTY(BlueprintReadWrite)
	bool IsFar{ true };

	UPROPERTY(BlueprintReadWrite)
	FVector UISourcePos;

	/** 缓存曲线指针*/
	FRichCurve* CacheCurve;

	//初始变化
	FWidgetTransform InitTransform;

	// 距离缩放曲线
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Config")
	FRuntimeFloatCurve ScaleByDistCurve;

	// 摄像机Yaw值变化后，切变恢复的时间
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Config")
	float ShowIconDist{ 200 };
};
