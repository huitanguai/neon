#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "AI/NeonAICommon.h"
#include "Engine/DataAsset.h"
#include "Engine/DeveloperSettings.h"
#include "NeonAIDeliverySettings.generated.h"

class UFXSystemAsset;
class UNeonAIModifierBase;
class UDataTable;
class UNeonAIDeliverySpawnerBase;
class UAkAudioEvent;
class UCameraShakeBase;
enum class EGameDifficultyLevel : uint8;

UCLASS(BlueprintType)
class UNeonAIDeliveryConfigAsset : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, Category="Spawner")
	TArray<TObjectPtr<UNeonAIDeliverySpawnerBase>> DeliverySpawners;
};

USTRUCT(BlueprintType)
struct FNeonAIInvasionEventConfig
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category="Event")
	FGameplayTag EventTag = FGameplayTag::RequestGameplayTag(TEXT("Event.AI.Invasion"), false);

	// 初始冷却时间
	UPROPERTY(EditAnywhere, Category="Event")
	float InitialCooldown = 10.f;

private:
	//间隔冷却时间
	UPROPERTY(EditAnywhere, Category="Event", meta=(ClampMin="0", UIMin="0"))
	FVector2D EventCooldown = FVector2D(60.f, 60.f);

	UPROPERTY(EditAnywhere, Category="Event", Instanced)
	TObjectPtr<UNeonAIModifierBase> CoolDownModifier;
	
public:
	float GetEventCooldown(const int32 AxisValue) const
	{
		const float MinCooldown = FMath::Min(EventCooldown.X, EventCooldown.Y);
		const float MaxCooldown = FMath::Max(EventCooldown.X, EventCooldown.Y);
		const float RandomCooldown = FMath::RandRange(MinCooldown, MaxCooldown);
		return CoolDownModifier ? CoolDownModifier->ModifyValue(AxisValue, RandomCooldown) : RandomCooldown;
	}

	UPROPERTY(EditAnywhere, Category="Trigger", meta=(Categories="Event"))
	FGameplayTag TriggerGATag = FGameplayTag::RequestGameplayTag(TEXT("Event.AI.Invasion.Trigger"), false);

	UPROPERTY(EditAnywhere, Category="Trigger")
	FVector2D InvasionEventTriggerRange = FVector2D(500.f, 1000.f);

private:
	UPROPERTY(EditAnywhere, Category="Trigger")
	int32 MaxTryTimes = 2;

	UPROPERTY(EditAnywhere, Category="Trigger", Instanced)
	TObjectPtr<UNeonAIModifierBase> TryTimesModifier;

public:
	int32 GetMaxTryTimes(const int32 AxisValue) const
	{
		return TryTimesModifier? TryTimesModifier->ModifyValue(AxisValue, MaxTryTimes) : MaxTryTimes;
	}

private:
	UPROPERTY(EditAnywhere, Category="Trigger")
	float TriggerDelay = 2.f;

	UPROPERTY(EditAnywhere, Category="Trigger", Instanced)
	TObjectPtr<UNeonAIModifierBase> TriggerDelayModifier;

	UPROPERTY(EditAnywhere, Category="Trigger")
	float TriggerFailedCooldown = 20.f;

	UPROPERTY(EditAnywhere, Category="Trigger", Instanced)
	TObjectPtr<UNeonAIModifierBase> TriggerFailedModifier;

public:
	float GetTriggerDelay(const int32 AxisValue) const
	{
		return TriggerDelayModifier? TriggerDelayModifier->ModifyValue(AxisValue, TriggerDelay) : TriggerDelay;
	}
	
	float GetTriggerFailedCooldown(const int32 AxisValue) const
	{
		return TriggerFailedModifier? TriggerFailedModifier->ModifyValue(AxisValue, TriggerFailedCooldown) : TriggerFailedCooldown;
	}

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Particle Effect")
	TSoftObjectPtr<UFXSystemAsset> CenterPointEffect;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Particle Effect")
	TSoftObjectPtr<UFXSystemAsset> PreCenterPointEffect;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Particle Effect")
	float EffectResidualTime = 3.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Particle Effect")
	FVector EffectScale = FVector::OneVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="CameraShake")
	TSubclassOf<UCameraShakeBase> CameraShakeClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="CameraShake")
	float CameraShakeInnerRadius = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="CameraShake")
	float CameraShakeOuterRadius = 2500.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="CameraShake")
	float CameraShakeFallOff = 0.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Audio")
	TSoftObjectPtr<UAkAudioEvent> StartAudioEvent = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Audio")
	TSoftObjectPtr<UAkAudioEvent> LoopAudioEvent = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Audio")
	TSoftObjectPtr<UAkAudioEvent> EndAudioEvent = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Audio")
	TSoftObjectPtr<UAkAudioEvent> PreCenterPointAudioEvent = nullptr;
};

UCLASS(BlueprintType)
class UNeonAIInvasionEventConfigAsset : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, Category = "Config", meta = (EditCondition = "!bUseDifficultyConfigDataTable", EditConditionHides))
	TMap<EGameDifficultyLevel, FNeonAIInvasionEventConfig> InvasionEventConfigs;

	UPROPERTY(EditAnywhere, Category = "Config", DisplayName = "入侵事件触发相关配置", meta = (EditCondition = "bUseDifficultyConfigDataTable", EditConditionHides, ShowOnlyInnerProperties))
	FNeonAIInvasionEventConfig DefaultInvasionEventConfig;

	UPROPERTY(EditAnywhere, Category = "Config", DisplayName = "是否使用难度配置数据表格")
	uint8 bUseDifficultyConfigDataTable : 1 = false;

	//#69789 【刷怪】入侵事件 - 提供音频接口
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio")
	TSoftObjectPtr<UAkAudioEvent> PlayInvasionEvent = nullptr;
	//#69789 【刷怪】入侵事件 - 提供音频接口
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio")
	TSoftObjectPtr<UAkAudioEvent> StopInvasionEvent = nullptr;
};

// TODO: 迁移
UCLASS(BlueprintType, Config=NeonAI, DefaultConfig, DisplayName="NeonAI Delivery")
class UNeonAIDeliverySettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category="NeonAISettings")
	static const UNeonAIDeliverySettings* Get() { return GetDefault<UNeonAIDeliverySettings>(); }

	UPROPERTY(EditAnywhere, Category="Delivery", Config)
	TMap<EGameDifficultyLevel, TSoftObjectPtr<UNeonAIDeliveryConfigAsset>> DifficultyDeliveryConfigs;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Delivery", Config)
	TSoftObjectPtr<UNeonAIInvasionEventConfigAsset> InvasionEventConfig;
};
