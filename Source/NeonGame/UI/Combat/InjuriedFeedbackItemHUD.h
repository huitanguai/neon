// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

//#include "CommonActivatableWidget.h"
#include "Blueprint/UserWidget.h"
#include "InjuriedFeedbackItemHUD.generated.h"

class AActor;
class ALyraCharacter;


struct FCameraPostProcessHUDPlayerBeHurtMessage;

UCLASS(Blueprintable)
class UInjuriedFeedbackItemHUD : public UUserWidget
{
	GENERATED_BODY()

public:
	UInjuriedFeedbackItemHUD(const FObjectInitializer& ObjectInitializer);
	
	UPROPERTY(BlueprintReadWrite, meta=(BindWidgetAnimOptional), Transient)
	TObjectPtr<UWidgetAnimation> AnimStart{nullptr};
	
	UPROPERTY(BlueprintReadWrite, meta=(BindWidgetAnimOptional), Transient)
	TObjectPtr<UWidgetAnimation> AnimOut{nullptr};
};
