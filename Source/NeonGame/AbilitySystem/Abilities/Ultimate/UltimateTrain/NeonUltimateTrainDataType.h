// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "NeonUltimateTrainDataType.generated.h"

class UNeonUltimateLaunchPolicyBase;
/**
 * 
 */

#define ULTIMATEPOLICYSTATECHANGEEVENTTAG ("Event.Skill.Ultimate.AnyPolicyStateChange")
#define STATUS_MONITOR_CHANGE_MESSAGE_TAG ("MessageTag.Hud.StatusMonitorChangeMessage")

UENUM(BlueprintType)
enum class EUltimateLaunchPolicyStateType : uint8
{
	None,
	ReadyToActive,
	OnLaunch,
	LaunchComplete,
	Recycle,
	Completed
};

USTRUCT(BlueprintType)
struct FUltimateLaunchPolicyStateEventData
{
	GENERATED_BODY()
public:
	UPROPERTY(BlueprintReadOnly)
	TObjectPtr<UNeonUltimateLaunchPolicyBase> Instance;
	UPROPERTY(BlueprintReadOnly)
	EUltimateLaunchPolicyStateType NewState;
};