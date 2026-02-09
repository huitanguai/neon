// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "NeonWeaponWidgetBase.h"
#include "Components/TextBlock.h"
#include "NeonWepaonContinuKillTips.generated.h"

class UAkAudioEvent;
class UCanvasPanel;
/**
 * 
 */
UCLASS()
class UNeonWepaonContinuKillTips : public UNeonWeaponWidgetBase
{
	GENERATED_BODY()

protected:
	UPROPERTY(BlueprintReadWrite,meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> NmbText;

	UPROPERTY(Transient,BlueprintReadWrite,meta = (BindWidgetAnimOptional))
	TObjectPtr<UWidgetAnimation> Animationkill;

	UPROPERTY(Transient,BlueprintReadWrite,meta = (BindWidgetAnimOptional))
	TObjectPtr<UWidgetAnimation> Animationreaction;

	UPROPERTY(Transient,BlueprintReadWrite,meta = (BindWidgetAnimOptional))
	TObjectPtr<UWidgetAnimation> Animationdisappear;

	UPROPERTY(BlueprintReadWrite,meta = (BindWidgetOptional))
	TObjectPtr<UCanvasPanel> MainPanel;

	//出现音效
	UPROPERTY(EditDefaultsOnly, Category = "ContinueKill")
	TObjectPtr<UAkAudioEvent> ContinueKillShowAudio = nullptr;
public:
	UFUNCTION(Blueprintable,BlueprintNativeEvent)
	void SetKillText(int32 KillCount);

	UFUNCTION(Blueprintable,BlueprintNativeEvent)
	void PlayShowAnimation();

	UFUNCTION(Blueprintable,BlueprintNativeEvent)
	void PlaySetTextAnimation();

	UFUNCTION(Blueprintable,BlueprintNativeEvent)
	bool PlayDisappearAnimation();

	UFUNCTION(Blueprintable,BlueprintNativeEvent)
	void CheckStopAnimationWhenShow();
};
