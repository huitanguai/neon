// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/EngineTypes.h"
#include "Engine/GameInstance.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Internationalization/StringTableRegistry.h"
#include "NeonL10NFunctionLibrary.generated.h"


/**
 * 多语言本地化相关的蓝图接口
 */
UCLASS(Blueprintable)
class NEONGAME_API UNeonL10NFunctionLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Neon|L10N", Meta = (ToolTip = "获取ID对应的词条", ReturnDisplayName = "词条"))
	static FText GetCodeText(const FString &TextID);

	
};

