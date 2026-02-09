// Copyright Epic Games, Inc. All Rights Reserved.

#include "LyraActivatableWidget.h"

#include "Editor/WidgetCompilerLog.h"
#include "Input/CommonUIInputTypes.h"
#include "EnhancedInputComponent.h"
#include "InputAction.h"
#include "InputActionValue.h"
#include "ICommonInputModule.h"
#include "ICommonUIModule.h"
#include "CommonUIExtensions.h"
#include "GameFramework/GameplayMessageSubsystem.h"
#include "UI/Subsystem/LyraUIManagerSubsystem.h"
#include "Character/LyraCharacter.h"
#include "LyraLogChannels.h"
#include "Tools/NeonLogSetting.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(LyraActivatableWidget)

#define LOCTEXT_NAMESPACE "Lyra"

ULyraActivatableWidget::ULyraActivatableWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
}

void ULyraActivatableWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	FBindUIActionArgs BindActionArgs = FBindUIActionArgs(ICommonInputModule::GetSettings().GetEnhancedInputBackAction(), false, FSimpleDelegate::CreateUObject(this, &ThisClass::HandleBackAction));
	BindActionArgs.bConsumeInput = false;
	RegisterUIActionBinding(BindActionArgs);
}

TOptional<FUIInputConfig> ULyraActivatableWidget::GetDesiredInputConfig() const
{
	switch (InputConfig)
	{
	case ELyraWidgetInputMode::GameAndMenu:
		return FUIInputConfig(ECommonInputMode::All, GameMouseCaptureMode);
	case ELyraWidgetInputMode::Game:
		return FUIInputConfig(ECommonInputMode::Game, GameMouseCaptureMode);
	case ELyraWidgetInputMode::Menu:
		return FUIInputConfig(ECommonInputMode::Menu, EMouseCaptureMode::NoCapture);
	case ELyraWidgetInputMode::Default:
	default:
		return TOptional<FUIInputConfig>();
	}
}

#if WITH_EDITOR

void ULyraActivatableWidget::ValidateCompiledWidgetTree(const UWidgetTree& BlueprintWidgetTree, class IWidgetCompilerLog& CompileLog) const
{
	Super::ValidateCompiledWidgetTree(BlueprintWidgetTree, CompileLog);

	if (!GetClass()->IsFunctionImplementedInScript(GET_FUNCTION_NAME_CHECKED(ULyraActivatableWidget, BP_GetDesiredFocusTarget)))
	{
		if (GetParentNativeClass(GetClass()) == ULyraActivatableWidget::StaticClass())
		{
			CompileLog.Warning(LOCTEXT("ValidateGetDesiredFocusTarget_Warning", "GetDesiredFocusTarget wasn't implemented, you're going to have trouble using gamepads on this screen."));
		}
		else
		{
			//TODO - Note for now, because we can't guarantee it isn't implemented in a native subclass of this one.
			CompileLog.Note(LOCTEXT("ValidateGetDesiredFocusTarget_Note", "GetDesiredFocusTarget wasn't implemented, you're going to have trouble using gamepads on this screen.  If it was implemented in the native base class you can ignore this message."));
		}
	}
}
#endif

void ULyraActivatableWidget::HandleBackAction()
{
	ULyraUIManagerSubsystem* UIManagerSubsystem = ULyraUIManagerSubsystem::Get(GetOwningPlayer());
	if (IsValid(UIManagerSubsystem))
	{
		UIManagerSubsystem->RemoveContentFromLayer(this);
		//广播UI关闭事件
		FNeonUIStateInfo State;
		State.StateTag = FGameplayTag::RequestGameplayTag(FName(TEXT("Event.UI.CommonBack")));
		State.Widget = this;
		
		UGameplayMessageSubsystem& MessageSubsystem = UGameplayMessageSubsystem::Get(GetOwningPlayer());
		MessageSubsystem.BroadcastMessage(FGameplayTag::RequestGameplayTag(FName(TEXT("Event.UI.CommonBack"))),State);
	}
}

int32 ULyraActivatableWidget::RegisterEnhancedInputAction(const UInputAction* Action, ETriggerEvent TriggerEvent)
{
	UEnhancedInputComponent* EIC = GetEnhancedInputComponent();
	if (!IsValid(EIC)) return -1;
	FEnhancedInputActionEventBinding &Bind = EIC->BindAction(Action, TriggerEvent, this, &ThisClass::OnEnhancedInputActionCallBack, Action, TriggerEvent);
	return Bind.GetHandle();
}

void ULyraActivatableWidget::UnRegisterEnhancedInputAction(int32 Handle)
{
	UEnhancedInputComponent* EIC = GetEnhancedInputComponent();
	if (!IsValid(EIC)) return;
	EIC->RemoveBindingByHandle(Handle);
}


void ULyraActivatableWidget::OnEnhancedInputActionCallBack(const UInputAction* Action, ETriggerEvent TriggerEvent)
{
	TriggerEnhancedInputAction(Action, TriggerEvent);
}

UEnhancedInputComponent* ULyraActivatableWidget::GetEnhancedInputComponent()
{
	APlayerController* PlayerController = Cast<APlayerController>(GetOwningPlayer());
	if (!IsValid(PlayerController))return nullptr;
	if (!IsValid(PlayerController->InputComponent))
	{
		NEON_UE_LOG(this, LogNeonBase, Log, TEXT("ULyraActivatableWidget::GetEnhancedInputComponent, PlayerController->InputComponent is nullptr!!!!"));
		return nullptr;
	}
	UEnhancedInputComponent* PIC = Cast<UEnhancedInputComponent>(PlayerController->InputComponent);
	return PIC;
	//ALyraCharacter* LyraCharacter = Cast<ALyraCharacter>(PlayerController->GetPawn());
	//if (!IsValid(LyraCharacter)) return nullptr; // 先检查LyraCharacter有效性
	//if (!IsValid(LyraCharacter->InputComponent))// 再检查InputComponent
	//{
	//	NEON_UE_LOG(this, LogNeonBase, Log, TEXT("ULyraActivatableWidget::GetEnhancedInputComponent, LyraCharacter->InputComponent is nullptr!!!!"));
	//	return nullptr;
	//}
	//UEnhancedInputComponent* IC = Cast<UEnhancedInputComponent>(LyraCharacter->InputComponent);
	//return IC;
}

#undef LOCTEXT_NAMESPACE
