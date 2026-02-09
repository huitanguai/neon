// Copyright Epic Games, Inc. All Rights Reserved.

#include "LyraInputComponent.h"

//#include "UnLua.h"
#include "EnhancedInputSubsystems.h"
#include "Player/LyraLocalPlayer.h"
#include "Settings/LyraSettingsLocal.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(LyraInputComponent)

class ULyraInputConfig;

ULyraInputComponent::ULyraInputComponent(const FObjectInitializer& ObjectInitializer)
{
}

void ULyraInputComponent::AddInputMappings(const ULyraInputConfig* InputConfig, UEnhancedInputLocalPlayerSubsystem* InputSubsystem) const
{
	check(InputConfig);
	check(InputSubsystem);

	// Here you can handle any custom logic to add something from your input config if required
}

void ULyraInputComponent::RemoveInputMappings(const ULyraInputConfig* InputConfig, UEnhancedInputLocalPlayerSubsystem* InputSubsystem) const
{
	check(InputConfig);
	check(InputSubsystem);

	// Here you can handle any custom logic to remove input mappings that you may have added above
}

void ULyraInputComponent::RemoveBinds(TArray<uint32>& BindHandles)
{
	for (uint32 Handle : BindHandles)
	{
		RemoveBindingByHandle(Handle);
	}
	BindHandles.Reset();
}

void ULyraInputComponent::RemoveNativeActionBindings(const FGameplayTag& InputTag)
{
	if (TArray<uint32>* Handles = InputTag2Handles.Find(InputTag))
	{
		for (uint32 Handle : *Handles)
		{
			RemoveBindingByHandle(Handle);
		}
		InputTag2Handles.Remove(InputTag);
	}
}

int32 ULyraInputComponent::LuaBindAction(const UInputAction* Action, ETriggerEvent TriggerEvent)
{
	FEnhancedInputActionEventBinding& ActionEventBinding = BindAction(Action, TriggerEvent, this, &ULyraInputComponent::OnLuaBindActionBack, Action, TriggerEvent);
	return ActionEventBinding.GetHandle();
}

void ULyraInputComponent::OnLuaBindActionBack(const UInputAction* Action, ETriggerEvent TriggerEvent)
{
	//UnLua::CallTableFunc(UnLua::GetState(), "CppCallLua", "EventToLua", "EVENT_OnLuaBindAction", Action, TriggerEvent);
}
void ULyraInputComponent::LuaRemoveBind(int32 Handle)
{
	RemoveBindingByHandle(Handle);
}
