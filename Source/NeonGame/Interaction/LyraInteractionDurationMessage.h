// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "NativeGameplayTags.h"
#include "LyraInteractionDurationMessage.generated.h"

UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_INTERACTION_DURATION_MESSAGE);

enum class EGameplayCooldownReductionType : uint8;
class APlayerController;

USTRUCT(BlueprintType)
struct FLyraInteractionDurationMessage
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintReadWrite)
	TObjectPtr<AActor> Instigator = nullptr;
	
	UPROPERTY(BlueprintReadWrite)
	float Duration = 0;
	
	UPROPERTY(BlueprintReadWrite)
	float ElapsedTime = 0;
};

/** 技能冷却事件 */
USTRUCT(BlueprintType)
struct FNeonSkillCooldownDurationMessage
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintReadWrite)
	TObjectPtr<AActor> Instigator = nullptr;

	UPROPERTY(BlueprintReadWrite)
	float Duration = 0;

	UPROPERTY(BlueprintReadWrite)
	FGameplayTag AbilityTag = FGameplayTag::EmptyTag;

	UPROPERTY(BlueprintReadWrite)
	FGameplayTag CooldownDurationMessageTag;

	UPROPERTY(BlueprintReadWrite)
	int32 CurrentChargeTimes = 0;

	// Controller for cooldown event during character respawn
	UPROPERTY(BlueprintReadWrite)
	TObjectPtr<APlayerController> PlayerController = nullptr;
	
	UPROPERTY(BlueprintReadWrite)
	float ReductionValue = 0;

	UPROPERTY(BlueprintReadWrite)
	EGameplayCooldownReductionType ReductionType;
};