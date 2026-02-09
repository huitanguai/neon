// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "Engine/DataAsset.h"
#include "InteractActionDataAsset.generated.h"

class UInteractActionDefinition;

UCLASS(BlueprintType, Blueprintable)
class NEONGAME_API UInteractActionDataAsset : public UDataAsset
{
    GENERATED_BODY()

public:
    UInteractActionDataAsset();

    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    TSubclassOf<UInteractActionDefinition> InteractActionDefinition;
};
