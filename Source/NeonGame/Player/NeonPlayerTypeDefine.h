// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "Engine/DataAsset.h"
#include "Engine/EngineTypes.h"
#include "UObject/ObjectMacros.h"
#include "NeonPlayerTypeDefine.generated.h"


UENUM(Blueprintable)
enum class EParachuteState:uint8
{
	PS_None = 0,		// 
	PS_GnglIder,	// 滑翔阶段
	PS_Opening,		// 减速阶段
	PS_Landing,		// 落地状态
};