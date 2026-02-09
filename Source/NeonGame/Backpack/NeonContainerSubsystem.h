// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "ItemContainer.h"
#include "ScriptSystem/ScriptSystemBase.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "NeonContainerSubsystem.generated.h"

class UItem;
/**
 * 
 */
UCLASS()
class NEONGAME_API UNeonContainerSubsystem : public UScriptSystemBase
{
	GENERATED_BODY()

public:

	virtual void OnNativeInited() {};
	virtual void OnNativeTick(float DeltaTimeSec) {};
	virtual void OnNativeDestroy() {};
	
	UFUNCTION(BlueprintCallable)
	void SortItemList(UItemContainer* ItemContainer);
};
