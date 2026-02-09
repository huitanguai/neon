// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CommonActivatableWidget.h"
#include "GameplayTagContainer.h"
#include "InputTriggers.h"

#include "LyraActivatableWidget.generated.h"

class UEnhancedInputComponent;
class UInputAction;

struct FUIInputConfig;
struct FInputActionValue;



UENUM(BlueprintType)
enum class ELyraWidgetInputMode : uint8
{
	Default,
	GameAndMenu,
	Game,
	Menu
};


// An activatable widget that automatically drives the desired input config when activated
UCLASS(Abstract, Blueprintable)
class ULyraActivatableWidget : public UCommonActivatableWidget
{
	GENERATED_BODY()

public:
	ULyraActivatableWidget(const FObjectInitializer& ObjectInitializer);
	virtual void NativeOnInitialized() override;
public:
	
	//~UCommonActivatableWidget interface
	virtual TOptional<FUIInputConfig> GetDesiredInputConfig() const override;
	//~End of UCommonActivatableWidget interface

#if WITH_EDITOR
	virtual void ValidateCompiledWidgetTree(const UWidgetTree& BlueprintWidgetTree, class IWidgetCompilerLog& CompileLog) const override;
#endif

	//注册增强输入操作事件
	UFUNCTION(BlueprintCallable)
	int32 RegisterEnhancedInputAction(const UInputAction* Action, ETriggerEvent TriggerEvent);

	//取消注册增强输入操作事件
	UFUNCTION(BlueprintCallable)
	void UnRegisterEnhancedInputAction(int32 Handle);

	//触发强输入操作事件
	UFUNCTION(BlueprintImplementableEvent)
	void TriggerEnhancedInputAction(const UInputAction* Action, ETriggerEvent TriggerEvent);

	UFUNCTION()
	void OnEnhancedInputActionCallBack(const UInputAction* Action, ETriggerEvent TriggerEvent);

protected:
	virtual void HandleBackAction();

	UEnhancedInputComponent* GetEnhancedInputComponent();

protected:
	/** The desired input mode to use while this UI is activated, for example do you want key presses to still reach the game/player controller? */
	UPROPERTY(EditDefaultsOnly, Category = Input)
	ELyraWidgetInputMode InputConfig = ELyraWidgetInputMode::Default;

	/** The desired mouse behavior when the game gets input. */
	UPROPERTY(EditDefaultsOnly, Category = Input)
	EMouseCaptureMode GameMouseCaptureMode = EMouseCaptureMode::CapturePermanently;
};
