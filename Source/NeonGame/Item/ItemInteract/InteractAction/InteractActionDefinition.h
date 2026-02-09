// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once
#include "UObject/Object.h"
#include "InteractActionDefinition.generated.h"



class UInteractActions;

UCLASS(Blueprintable, EditInlineNew)
class NEONGAME_API UInteractActionDefinition : public UObject
{
	GENERATED_BODY()

public:

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Instanced, Category = Display, meta = (DisplayName = "配置"))
	TMap<int32, TObjectPtr<UInteractActions>> Configs;
};