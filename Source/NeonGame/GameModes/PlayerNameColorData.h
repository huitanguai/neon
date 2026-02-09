// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once
#include "Engine/DataTable.h"
#include "Math/Color.h"
#include "PlayerNameColorData.generated.h"



USTRUCT(BlueprintType)
struct FPlayerNameColorData : public FTableRowBase
{
	GENERATED_BODY()

	/// 玩家名字颜色
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FLinearColor PlayerNameColor;

};