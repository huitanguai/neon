// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"

/**
 * NeonGame的GameplayDebugger初始化辅助类
 */
class FNeonGameplayDebugger
{
public:
    /** 在模块启动时初始化GameplayDebugger组件 */
    static void InitializeGameplayDebugger();

    static void ShutdownGameplayDebugger();
}; 