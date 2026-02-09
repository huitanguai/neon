// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

//#include "CommonActivatableWidget.h"
#include "GameplayTagContainer.h"
#include "Blueprint/UserWidget.h"
#include "Curves/CurveVector.h"
#include "CommonNumericTextBlock.h"
#include "Components/Overlay.h"
#include "CommonTextBlock.h"
#include "InputActionValue.h"
#include "NeonItemWheelHud.generated.h"

class AActor;
class ALyraCharacter;
class ULyraCameraComponent;
class UInputAction;
class UInputMappingContext;


UCLASS(Blueprintable)
class UNeonItemWheelHud : public UUserWidget
{
	GENERATED_BODY()

public:
	UNeonItemWheelHud(const FObjectInitializer& ObjectInitializer);

	virtual void NativeOnInitialized() override;

	virtual void NativeConstruct()override;

	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	
	virtual void NativeDestruct() override;


	// 打开轮盘
	UFUNCTION(BlueprintCallable)
	void OpenWheelHud();

	// 关闭轮盘
	UFUNCTION(BlueprintCallable)
	void CloseWheelHud();

	UFUNCTION()
	void OnMouseInput(const FInputActionValue& ActionValue);

	UFUNCTION()
	void OnStickInput(const FInputActionValue& ActionValue);

	//旋转选择
	void RotationWheelSelect(const FInputActionValue& ActionValue);

	void ShowSelectItemName();
protected:
	// 轮盘输入映射上下文
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputMappingContext> WheelHudIMappingContext{nullptr};

	// 轮盘输入映射上下文的优先级
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
	int32 InputMapPriority{1};

	// 鼠标操作行为
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> MouseAction{ nullptr };

	// 摇杆操作行为
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> StickAction{ nullptr };

	// 鼠标最小触发值
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
	float MouseMinTriggerValue{ 0.1 };

	// 摇杆最小触发值
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
	float StickMinTriggerValue{ 0.05 };

	// 轮盘物品格子数量
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Wheel")
	int32 WheelItemAmount{ 6 };

	//选择器
	UPROPERTY(BlueprintReadWrite, meta = (BindWidgetOptional))
	TObjectPtr<UOverlay> FrameRingSelect{ nullptr };

	//选择的道具名字
	UPROPERTY(BlueprintReadWrite, meta = (BindWidgetOptional))
	TObjectPtr<UCommonTextBlock> SelectItemName{ nullptr };
	

	UPROPERTY(BlueprintReadOnly, Category = "Wheel")
	int32 CurIndex{ 0 };

private:

	UPROPERTY()
	TArray<uint32> ActionBindHandles;

};
