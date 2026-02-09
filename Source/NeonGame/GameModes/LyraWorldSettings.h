// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "GameFramework/WorldSettings.h"
#include "Base/NeonGameTypes.h"
#include "LyraWorldSettings.generated.h"

class ULyraExperienceDefinition;
class UNeonAISpawnPatrolPartySettingData;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnModeMapDifficultChange, int32, ModeMapDifficultID);

// Datalayer难度配置
USTRUCT(Blueprintable)
struct FDatalayerRuntimeLoadInfo
{
	GENERATED_BODY()

	// 玩法难度等级
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	EGameDifficultyLevel DifficultyLevel = EGameDifficultyLevel::Difficulty1;

	// 要额外加载的Datalayer
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TArray<TObjectPtr<UDataLayerAsset>> DataLayerAssetsToLoad;

	// 要额外卸载的Datalayer
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TArray<TObjectPtr<UDataLayerAsset>> DataLayerAssetsToUnload;

	// FindByKey/IndexOfByKey 便于在TArray查找
	inline bool operator==(EGameDifficultyLevel InDifficultyLevel) const
	{
		return DifficultyLevel == InDifficultyLevel;
	}
};

/**
 * The default world settings object, used primarily to set the default gameplay experience to use when playing on this map
 */
UCLASS()
class NEONGAME_API ALyraWorldSettings : public AWorldSettings
{
	GENERATED_BODY()

public:

	ALyraWorldSettings(const FObjectInitializer& ObjectInitializer);

#if WITH_EDITOR
	virtual void CheckForErrors() override;
#endif

public:
	// Returns the default experience to use when a server opens this map if it is not overridden by the user-facing experience
	FPrimaryAssetId GetDefaultGameplayExperience() const;

	UFUNCTION(BlueprintCallable)
	int32 GetModeMapDifficultID();

	UFUNCTION(BlueprintCallable)
	void SetModeMapDifficultID(int32 NewID);

protected:
	// The default experience to use when a server opens this map if it is not overridden by the user-facing experience
	UPROPERTY(EditDefaultsOnly, Category=GameMode)
	TSoftClassPtr<ULyraExperienceDefinition> DefaultGameplayExperience;

public:

#if WITH_EDITORONLY_DATA
	// Is this level part of a front-end or other standalone experience?
	// When set, the net mode will be forced to Standalone when you hit Play in the editor
	UPROPERTY(EditDefaultsOnly, Category=PIE)
	bool ForceStandaloneNetMode = false;
#endif

#pragma region DataLayer
	// 根据难度动态加载Datalayer相关配置
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "GameMode|Difficulty")
	TArray<FDatalayerRuntimeLoadInfo> DatalayerRuntimeLoadInfos;

	// 默认的玩法难度等级，【玩法难度覆盖关系：命令行参数>ini配置文件>此默认配置】
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "GameMode|Difficulty")
	EGameDifficultyLevel DefaultDifficultyLevel = EGameDifficultyLevel::Difficulty1;
	
#pragma endregion

#pragma region Spawnable
	// 根据难度动态加载Datalayer相关配置
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "GameMode|Spawn Event")
	TArray<TObjectPtr<UNeonAISpawnPatrolPartySettingData>> SpawnPatrolSettingDatas;
#pragma endregion

	// 默认的任务线ID，【覆盖关系：命令行参数>此默认配置】
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "GameMode|Task")
    int32 TaskLevelId = INDEX_NONE;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "GameMode|Task", meta = (DisplayName = "禁止入侵事件刷怪"))
	bool DisableInvasionEvnet = false;//#67961 【刷怪】入侵事件 - 在世界场景设置提供一个开关快捷配置。默认不开启

#if WITH_EDITOR
	UFUNCTION(CallInEditor, Category = "GameMode|Task", meta = (DisplayName = "停止所有入侵事件技能"))
	void StopTriggerInvasionAbility();
#endif

protected:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GameMode|PCG")
	int32 ModeMapDifficultID = 0;

	UPROPERTY(BlueprintAssignable)
	FOnModeMapDifficultChange OnModeMapDifficultChangeDelegate;
};
