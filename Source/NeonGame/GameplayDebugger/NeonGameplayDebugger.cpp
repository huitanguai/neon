// Copyright Epic Games, Inc. All Rights Reserved.

#include "NeonGameplayDebugger.h"
#include "GameplayDebugger.h"
#include "GameplayDebuggerCategory_NeonAIHatred.h"
#include "GameplayDebuggerCategory_NeonAICharacter.h"

static void RegisterGameplayDebugger()
{
#if WITH_GAMEPLAY_DEBUGGER
    IGameplayDebugger& GameplayDebuggerModule = IGameplayDebugger::Get();
    
    // 注册NeonAIHatred调试器类别，使用FGameplayDebuggerCategory_NeonAIHatred
    GameplayDebuggerModule.RegisterCategory("NeonAIHatred", IGameplayDebugger::FOnGetCategory::CreateStatic(&FGameplayDebuggerCategory_NeonAIHatred::MakeInstance));
    GameplayDebuggerModule.RegisterCategory("NeonAICharacter", IGameplayDebugger::FOnGetCategory::CreateStatic(&FGameplayDebuggerCategory_NeonAICharacter::MakeInstance));
    GameplayDebuggerModule.NotifyCategoriesChanged();
#endif // WITH_GAMEPLAY_DEBUGGER
}

static void UnregisterGameplayDebugger()
{
#if WITH_GAMEPLAY_DEBUGGER
    IGameplayDebugger& GameplayDebuggerModule = IGameplayDebugger::Get();

    GameplayDebuggerModule.UnregisterCategory("NeonAIHatred");
    GameplayDebuggerModule.UnregisterCategory("NeonAICharacter");
    GameplayDebuggerModule.NotifyCategoriesChanged();
#endif
}

void FNeonGameplayDebugger::InitializeGameplayDebugger()
{
    RegisterGameplayDebugger();
}

void FNeonGameplayDebugger::ShutdownGameplayDebugger()
{
    UnregisterGameplayDebugger();
} 
