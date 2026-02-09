// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "CommonUserWidget.h"
#include "PrimaryGameLayout.h"
#include "NeonPrimaryGameLayout.generated.h"


class ULyraExperienceDefinition;

struct FGameplayTag;
/**
 * 
 */
UCLASS()
class NEONGAME_API UNeonPrimaryGameLayout : public UPrimaryGameLayout
{
	GENERATED_BODY()

public:
	virtual void NativeOnInitialized() override;

	virtual void NativeConstruct() override;

	void CreatContainerInLayers(const FGameplayTag& LayerID, int32 ZOrder);


	///找到最高的可挂载子Widget的Widget
	UPanelWidget* FindHighestPanelWidget();
};
