#pragma once

#include "CoreMinimal.h"
#include "DataRegistryId.h"
#include "GameplayTagContainer.h"
#include "Engine/DeveloperSettings.h"
#include "Hatred/NeonAIHatredCommon.h"
#include "RootMotion/VMM_Types.h"
#include "UObject/SoftObjectPath.h"
#include "NeonAISettings.generated.h"

#define GET_NEON_AI_SETTINGS_VAR(a) (GetDefault<UNeonAISettings>()->a)

struct FNeonAIDifficultyConfigTableRow;

UCLASS(Abstract, config = NeonAI, DefaultConfig, CollapseCategories, Blueprintable)
class UNeonAIModuleSettings : public UObject
{
	GENERATED_BODY()

protected:
	virtual void PostInitProperties() override;
};

UCLASS(config=NeonAI, defaultconfig, DisplayName="Neon AI", AutoExpandCategories=("NeonAI"),Blueprintable)
class NEONGAME_API UNeonAISettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	static const UNeonAISettings& Get() { return *GetDefault<UNeonAISettings>(); }

	UFUNCTION(BlueprintCallable)
	static const UNeonAISettings* GetPtr() { return GetDefault<UNeonAISettings>(); }
	
public:
	UPROPERTY(VisibleAnywhere, Category = "ModuleSettings", NoClear, EditFixedSize, meta = (EditInline, DisplayPriority = 0))
	TMap<FName, TObjectPtr<UNeonAIModuleSettings>> ModuleSettings;

	UPROPERTY(EditAnywhere, Category="Hatred|Bucket", config)
	bool bEnableHatredBucket = true;
	
	UPROPERTY(EditAnywhere, Category="Hatred|Bucket", config)
	float BroadcastLimitTime = 10.f;

	UPROPERTY(EditAnywhere, Category="Stimulus", config, meta=(Categories="AI.Stimulus"))
	FGameplayTag StimulusObserveAllTag;

	// 伤害感知 suppress 标签，带有该标签的伤害感知将不会被触发
	UPROPERTY(EditAnywhere, Category="Stimulus|Damage", config, meta=(Categories="Event.Damage"))
	FGameplayTagContainer SuppressDamageStimulusTags;

	// 伤害广播 suppress 标签，带有该标签的伤害广播分数将不会计算
	UPROPERTY(EditAnywhere, Category="Stimulus|Damage", config, meta=(Categories="Event.Damage"))
	FGameplayTagContainer SuppressDamageBroadcastTags;

	// 武器开火感知 suppress 标签，带有该标签的武器开火感知将不会被触发
	UPROPERTY(EditAnywhere, Category="Stimulus|Sound", config, meta=(Categories="Status"))
	FGameplayTagContainer SuppressWeaponFireStimulusTags;

	UPROPERTY(EditAnywhere, Category="Stimulus|Sound", config, meta=(Categories="AI.Stimulus.Sound"))
	FGameplayTag WeaponFireTag;
	
	UPROPERTY(EditAnywhere, Category="Stimulus|Sound", config, meta = (ClampMin = 0.f, ClampMax = 1.f, UIMin = 0.f, UIMax = 1.f))
	float WeaponFireEventSendInterval = 0.5f;

	UPROPERTY(EditAnywhere, Category="Stimulus|Sound", config, meta = (ClampMin = 0.f, ClampMax = 10.f, UIMin = 0.f, UIMax = 5.f))
	float WeaponFireSoundLoudness = 1.5f;

	UPROPERTY(EditAnywhere, Category="Stimulus|Sound", config, meta = (ClampMin = 0.f, ClampMax = 30000.f, UIMin = 0.f, UIMax = 10000.f))
	float WeaponFireSoundRange = 5000.f;

	// 根据速度阈值配置，应当遵循数组中的速度阈值依次上升
	UPROPERTY(EditAnywhere, Category="Stimulus|Sound", config)
	TArray<FNeonAISoundStimulusInfo_FootStep> FootStepStimulusInfoList;
		
	// AI 感知信息阻挡Tag，带有该Tag的感知信息将会被Block，对应仇恨分数全部为0
	UPROPERTY(EditAnywhere, Category="Perception", config, meta=(Categories="AI.Perception.Modify"))
	FGameplayTag AIPerceptionModify_BlockTag;

	// 玩家的能力对感知的影响
	UPROPERTY(EditAnywhere, Category="Perception", config)
	TArray<FNeonAIPlayerAbilityAffectPerceptionInfo> PlayerAbilityAffectPerceptionInfoList;

	UPROPERTY(EditAnywhere, Category = "Injured", config)
	TMap<FGameplayTag, ENeonAILimbInjuredFlags> InjuredTagToFlags;

	// 准备替换InjuredGameplayTag，额外维护一个映射，确保转换后都是正确Tag
	UPROPERTY(EditAnywhere, Category = "Injured", config)
	TMap<ENeonAILimbInjuredFlags, FGameplayTag> InjuredFlagsToTag;
	
	UPROPERTY(EditAnywhere, Category="Navigation|Reached", config)
	TMap<ENeonMonsterSizeType, FVector2D> MonsterExtraAcceptanceRadiusAndHeightMap;

	// 寻路时停止行为是否要完整执行
	UPROPERTY(EditAnywhere, Category="Navigation", config)
	bool bPathFollowingShouldStopCompletely = true;

	// 寻路认为完整停下的时间
	UPROPERTY(EditAnywhere, Category="Navigation", config)
	float PathFollowingStopTime = 0.2f;

	// 寻路聚焦点前向偏移值
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Navigation", Config, meta=(ClampMin="0.0"))
	float FocalPointDistance = 10.f;
	
	// 寻路聚焦点前向偏移值，根据怪物大小类型进行配置
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Navigation", Config, meta=(ClampMin="0.0"))
	TMap<ENeonMonsterSizeType, float> FocalPointDistanceMap;

	// 寻路时停止行为延迟帧数，用于避免在寻路时立即停止导致的反复停步
	UPROPERTY(EditAnywhere, Category="Navigation", config)
	int32 StopMovementDelayFrame = 1;

	// 角色配置注册表
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, GlobalConfig, Category = "Character Config")
	FDataRegistryType RegistryType_Character;
	//怪物距离目标点的距离，对于旋转角度的乘数，一般来说越近越大，所有怪物共用一个，方便整体改动，自己怪物可以特殊配置进行覆盖（可以实现，但是没需求，先不实现）
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, GlobalConfig, Category = "Character Config")
	FRuntimeFloatCurve RotateRateMultiplier_DistanceMapping;

	// 怪物难度配置注册表
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, GlobalConfig, Category = "Difficulty Config")
	FDataRegistryType RegistryType_Difficulty;

	// 关卡配置注册表
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, GlobalConfig, Category = "Level Config")
	FDataRegistryType RegistryType_Level;

	//等级修正表
	UPROPERTY(EditAnywhere, BlueprintReadOnly, GlobalConfig, Category = "Level Modifier")
	FDataRegistryType RegistryType_LevelModifier;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Editor Config", config)
	TArray<TSubclassOf<UNeonAIPrimaryDataAsset>> EditorCharacterSupportConfigClasses;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Editor Config", config)
	TArray<TSubclassOf<UNeonAIPrimaryDataAsset>> EditorControllerSupportConfigClasses;

	// GameplayTags Settings 外的本地 Tag 数据表配置列表（仅 NeonGame 定义的 RowStruct 生效）
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="GameplayTags", config, meta = (AllowedClasses = "/Script/Engine.DataTable"))
	TArray<FSoftObjectPath> GameplayTagTables;

	// 地面碰撞通道
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Collision", config)
	TEnumAsByte<ECollisionChannel> GroundCollisionChannel = ECC_Visibility;

	// AI角色碰撞通道
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Collision", config)
	TEnumAsByte<ECollisionChannel> AIPawnCollisionChannel = ECC_Pawn;

	// 怪物卡住达到该时长后，进入更小间隔的调试日志输出
	UPROPERTY(EditAnywhere, Category="Debug|AI", config, meta=(ClampMin="0.0", UIMin="0.0"))
	float MonsterStuckLogTime = 10.f;

public:
	void RegisterModuleSettings(UNeonAIModuleSettings& SettingsCDO);
};
