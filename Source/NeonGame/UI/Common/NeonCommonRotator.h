// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "CommonRotator.h"
#include "NeonCommonRotator.generated.h"

/**
 * 
 */
UCLASS()
class NEONGAME_API UNeonCommonRotator : public UCommonRotator
{
	GENERATED_BODY()
	
public:
	UFUNCTION(BlueprintCallable)
	void SetSelectedOptionByText(const FText& InTextOption);
};
