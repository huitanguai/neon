// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "CppCallAsBase.h"
#include "DsCppCallAs.generated.h"

/**
 * 
 */
UCLASS(Abstract, Transient, BlueprintType, NotPlaceable)
class NEONGAME_API UDsCppCallAs : public UCppCallAsBase
{
	GENERATED_BODY()
	
public:
	UFUNCTION(BlueprintImplementableEvent)
	void ZYTestInDs();
};
