// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "EnhancedInputComponent.h"
#include "LyraInputConfig.h"

#include "LyraInputComponent.generated.h"

class UEnhancedInputLocalPlayerSubsystem;
class UInputAction;
class UObject;


/**
 * ULyraInputComponent
 *
 *	Component used to manage input mappings and bindings using an input config data asset.
 */
UCLASS(Config = Input)
class ULyraInputComponent : public UEnhancedInputComponent
{
	GENERATED_BODY()

public:

	ULyraInputComponent(const FObjectInitializer& ObjectInitializer);

	void AddInputMappings(const ULyraInputConfig* InputConfig, UEnhancedInputLocalPlayerSubsystem* InputSubsystem) const;
	void RemoveInputMappings(const ULyraInputConfig* InputConfig, UEnhancedInputLocalPlayerSubsystem* InputSubsystem) const;

	// BindNativeAction -> BindNativeActionEx 
	template<class UserClass, typename FuncType>
	void BindNativeAction(const ULyraInputConfig* InputConfig, const FGameplayTag& InputTag, ETriggerEvent TriggerEvent, UserClass* Object, FuncType Func, bool bLogIfNotFound);

	template<class UserClass, typename FuncType>
	void BindNativeActionEx(const ULyraInputConfig* InputConfig, const FGameplayTag& InputTag, ETriggerEvent TriggerEvent, UserClass* Object, FuncType Func, bool bLogIfNotFound);

	// BindAbilityActions -> BindTriggeredAndCompletedFuncAbilityActions
	// template<class UserClass, typename PressedFuncType, typename ReleasedFuncType>
	// void BindAbilityActions(const ULyraInputConfig* InputConfig, UserClass* Object, PressedFuncType PressedFunc, ReleasedFuncType ReleasedFunc, TArray<uint32>& BindHandles);

	template<class UserClass, typename PressedFuncType, typename ReleasedFuncType>
		void BindTriggeredAndCompletedFuncAbilityActions(const ULyraInputConfig* InputConfig, UserClass* Object, PressedFuncType TriggeredFunc, ReleasedFuncType CompletedFunc, TArray<uint32>& BindHandles);

	template<class UserClass, typename PressedFuncType, typename ReleasedFuncType>
	void BindSingleNativeAction(const ULyraInputConfig* InputConfig, const FGameplayTag& InputTag,  UserClass* Object, PressedFuncType TriggeredFunc, ReleasedFuncType CompletedFunc, TArray<uint32>& BindHandles);
	
	template<class UserClass, typename FuncType>
	void BindAllAbilityActions(const ULyraInputConfig* InputConfig, UserClass* Object, FuncType TriggeredFunc, FuncType StartedFunc, FuncType OngoingFunc,
			FuncType CanceledFunc, FuncType CompletedFunc, TArray<uint32>& BindHandles);

	template<class UserClass, typename FuncType>
	void BindAllInputActions(const ULyraInputConfig* InputConfig, UserClass* Object, FuncType TriggeredFunc, FuncType StartedFunc, FuncType OngoingFunc,
		FuncType CanceledFunc, FuncType CompletedFunc, TArray<uint32>& BindHandles);

	void RemoveBinds(TArray<uint32>& BindHandles);
	
	void RemoveNativeActionBindings(const FGameplayTag& InputTag);
	
	TMap<FGameplayTag, TArray<uint32>> InputTag2Handles;

	UFUNCTION(BlueprintCallable)
	int32 LuaBindAction(const UInputAction* Action, ETriggerEvent TriggerEvent);

	void OnLuaBindActionBack(const UInputAction* Action, ETriggerEvent TriggerEvent);

	UFUNCTION(BlueprintCallable)
	void LuaRemoveBind(int32 Handle);
};


template<class UserClass, typename FuncType>
void ULyraInputComponent::BindNativeAction(const ULyraInputConfig* InputConfig, const FGameplayTag& InputTag, ETriggerEvent TriggerEvent, UserClass* Object, FuncType Func, bool bLogIfNotFound)
{
	check(InputConfig);
	if (const UInputAction* IA = InputConfig->FindNativeInputActionForTag(InputTag, bLogIfNotFound))
	{
		UE_LOG(LogTemp, Log, TEXT("ULyraInputComponent::BindNativeAction, Tag:%s, IA:%s, Obj:%s"), *(InputTag.GetTagName().ToString()), *(IA->GetName()), *(Object->GetName()));
		InputTag2Handles.FindOrAdd(InputTag).Add(BindAction(IA, TriggerEvent, Object, Func).GetHandle());
	}
}

template<class UserClass, typename FuncType>
void ULyraInputComponent::BindNativeActionEx(const ULyraInputConfig* InputConfig, const FGameplayTag& InputTag, ETriggerEvent TriggerEvent, UserClass* Object, FuncType Func, bool bLogIfNotFound)
{
	check(InputConfig);
	if (const UInputAction* IA = InputConfig->FindNativeInputActionForTag(InputTag, bLogIfNotFound))
	{
		UE_LOG(LogTemp, Log, TEXT("ULyraInputComponent::BindNativeActionEx, Tag:%s, IA:%s, Obj:%s"), *(InputTag.GetTagName().ToString()), *(IA->GetName()), *(Object->GetName()));
		InputTag2Handles.FindOrAdd(InputTag).Add(BindAction(IA, TriggerEvent, Object, Func, InputTag).GetHandle());
	}
}


template<class UserClass, typename PressedFuncType, typename ReleasedFuncType>
void ULyraInputComponent::BindTriggeredAndCompletedFuncAbilityActions(const ULyraInputConfig* InputConfig, UserClass* Object, PressedFuncType TriggeredFunc, ReleasedFuncType CompletedFunc, TArray<uint32>& BindHandles)
{
	check(InputConfig);

	for (const FLyraInputAction& Action : InputConfig->AbilityInputActions)
	{
		if (Action.InputAction && Action.InputTag.IsValid())
		{
			if (TriggeredFunc)
			{
				uint32 Handle = BindAction(Action.InputAction, Action.TriggeredEvent, Object, TriggeredFunc, Action.InputTag).GetHandle();
				InputTag2Handles.FindOrAdd(Action.InputTag).Add(Handle);
				BindHandles.Add(Handle);
			}
			
			if (CompletedFunc)
			{
				uint32 Handle = BindAction(Action.InputAction, Action.CompletedEvent, Object, CompletedFunc, Action.InputTag).GetHandle();
				InputTag2Handles.FindOrAdd(Action.InputTag).Add(Handle);
				BindHandles.Add(Handle);
			}
		}
	}
}

template <class UserClass, typename PressedFuncType, typename ReleasedFuncType>
void ULyraInputComponent::BindSingleNativeAction(const ULyraInputConfig* InputConfig, const FGameplayTag& InputTag,
	UserClass* Object, PressedFuncType TriggeredFunc, ReleasedFuncType CompletedFunc, TArray<uint32>& BindHandles)
{
	check(InputConfig);

	for (const FLyraInputAction& Action : InputConfig->AbilityInputActions)
	{
		if (Action.InputAction && Action.InputTag.IsValid() && Action.InputTag.MatchesTagExact(InputTag))
		{
			if (TriggeredFunc)
			{
				uint32 Handle = BindAction(Action.InputAction, Action.TriggeredEvent, Object, TriggeredFunc, Action.InputTag).GetHandle();
				InputTag2Handles.FindOrAdd(InputTag).Add(Handle);
				BindHandles.Add(Handle);
			}
			
			if (CompletedFunc)
			{
				uint32 Handle = BindAction(Action.InputAction, Action.CompletedEvent, Object, CompletedFunc, Action.InputTag).GetHandle();
				InputTag2Handles.FindOrAdd(InputTag).Add(Handle);
				BindHandles.Add(Handle);
			}
		}
	}
}


template<class UserClass, typename FuncType>
void ULyraInputComponent::BindAllAbilityActions(const ULyraInputConfig* InputConfig, UserClass* Object, FuncType TriggeredFunc, FuncType StartedFunc, FuncType OngoingFunc,
		FuncType CanceledFunc, FuncType CompletedFunc, TArray<uint32>& BindHandles)
{
	check(InputConfig);

	for (const FLyraInputAction& Action : InputConfig->AbilityInputActions)
	{
		if (Action.InputAction && Action.InputTag.IsValid())
		{
			if (TriggeredFunc && Action.TriggeredEvent == ETriggerEvent::Triggered)
			{
				uint32 Handle = BindAction(Action.InputAction, Action.TriggeredEvent, Object, TriggeredFunc, Action.InputTag).GetHandle();
				InputTag2Handles.FindOrAdd(Action.InputTag).Add(Handle);
				BindHandles.Add(Handle);
			}
			
			if (StartedFunc && Action.StartedEvent == ETriggerEvent::Started)
			{
				uint32 Handle = BindAction(Action.InputAction, Action.StartedEvent, Object, StartedFunc, Action.InputTag).GetHandle();
				InputTag2Handles.FindOrAdd(Action.InputTag).Add(Handle);
				BindHandles.Add(Handle);
			}

			if (OngoingFunc && Action.OngoingEvent == ETriggerEvent::Ongoing)
			{
				uint32 Handle = BindAction(Action.InputAction, Action.OngoingEvent, Object, OngoingFunc, Action.InputTag).GetHandle();
				InputTag2Handles.FindOrAdd(Action.InputTag).Add(Handle);
				BindHandles.Add(Handle);
			}

			if (CanceledFunc && Action.CanceledEvent == ETriggerEvent::Canceled)
			{
				uint32 Handle = BindAction(Action.InputAction, Action.CanceledEvent, Object, CanceledFunc, Action.InputTag).GetHandle();
				InputTag2Handles.FindOrAdd(Action.InputTag).Add(Handle);
				BindHandles.Add(Handle);
			}

			if (CompletedFunc && Action.CompletedEvent == ETriggerEvent::Completed)
			{
				uint32 Handle = BindAction(Action.InputAction, Action.CompletedEvent, Object, CompletedFunc, Action.InputTag).GetHandle();
				InputTag2Handles.FindOrAdd(Action.InputTag).Add(Handle);
				BindHandles.Add(Handle);
			}
		}
	}
}

template<class UserClass, typename FuncType>
inline void ULyraInputComponent::BindAllInputActions(const ULyraInputConfig* InputConfig, UserClass* Object, FuncType TriggeredFunc, FuncType StartedFunc, FuncType OngoingFunc, FuncType CanceledFunc, FuncType CompletedFunc, TArray<uint32>& BindHandles)
{
	check(InputConfig);

	for (const FLyraInputAction& Action : InputConfig->NativeInputActions)
	{
		if (Action.InputAction && Action.InputTag.IsValid())
		{
			if (TriggeredFunc && Action.TriggeredEvent == ETriggerEvent::Triggered)
			{
				uint32 Handle = BindAction(Action.InputAction, Action.TriggeredEvent, Object, TriggeredFunc, Action.InputTag).GetHandle();
				InputTag2Handles.FindOrAdd(Action.InputTag).Add(Handle);
				BindHandles.Add(Handle);
			}

			if (StartedFunc && Action.StartedEvent == ETriggerEvent::Started)
			{
				uint32 Handle = BindAction(Action.InputAction, Action.StartedEvent, Object, StartedFunc, Action.InputTag).GetHandle();
				InputTag2Handles.FindOrAdd(Action.InputTag).Add(Handle);
				BindHandles.Add(Handle);
			}

			if (OngoingFunc && Action.OngoingEvent == ETriggerEvent::Ongoing)
			{
				uint32 Handle = BindAction(Action.InputAction, Action.OngoingEvent, Object, OngoingFunc, Action.InputTag).GetHandle();
				InputTag2Handles.FindOrAdd(Action.InputTag).Add(Handle);
				BindHandles.Add(Handle);
			}

			if (CanceledFunc && Action.CanceledEvent == ETriggerEvent::Canceled)
			{
				uint32 Handle = BindAction(Action.InputAction, Action.CanceledEvent, Object, CanceledFunc, Action.InputTag).GetHandle();
				InputTag2Handles.FindOrAdd(Action.InputTag).Add(Handle);
				BindHandles.Add(Handle);
			}

			if (CompletedFunc && Action.CompletedEvent == ETriggerEvent::Completed)
			{
				uint32 Handle = BindAction(Action.InputAction, Action.CompletedEvent, Object, CompletedFunc, Action.InputTag).GetHandle();
				InputTag2Handles.FindOrAdd(Action.InputTag).Add(Handle);
				BindHandles.Add(Handle);
			}
		}
	}
}
