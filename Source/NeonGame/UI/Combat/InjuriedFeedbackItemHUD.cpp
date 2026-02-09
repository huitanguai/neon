// Copyright Epic Games, Inc. All Rights Reserved.

#include "InjuriedFeedbackItemHUD.h"
#include "Layout/Geometry.h"
#include "GameFramework/Actor.h"
#include "Engine/Engine.h"
#include "AbilitySystemComponent.h"
#include "Character/LyraCharacter.h"
#include "Character/LyraHealthComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Tools/NeonGameplayGlobalGameSetting.h"
#include "Animation/WidgetAnimation.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(InjuriedFeedbackItemHUD)


UInjuriedFeedbackItemHUD::UInjuriedFeedbackItemHUD(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{

}
