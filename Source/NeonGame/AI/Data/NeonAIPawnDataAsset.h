#pragma once

#include "AI/NeonAIConfigAsset.h"
#include "NeonAIPawnDataAsset.generated.h"
class UAkAudioEvent;

UCLASS()
class NEONGAME_API UNeonAIPawnData : public UNeonAIPrimaryDataAsset
{
	GENERATED_BODY()

public:
	virtual void ApplyConfig(AActor* InActor) override;

	virtual void PostLoad() override;

	// 动画选择表
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (ShowInnerProperties))
	TObjectPtr<UChooserTable> AnimChooserTable;

	// TODO: 迁移到动画选择总表中
	// 出生动画选择表 
	UPROPERTY(EditAnywhere, Category = "Born", meta = (DisplayName = "出生动画选择表"))
	TObjectPtr<UChooserTable> SpawnAnimationChooser = nullptr;

	UPROPERTY(EditDefaultsOnly, Category = "Born")
	TArray<FNeonAIBornMontageConfig> BornMontages{};

	UPROPERTY(EditDefaultsOnly, Category = "Born")
	float BornMontagePlayRate = 1.f;

	UPROPERTY(EditDefaultsOnly, Category = "Death")
	FNeonAIInjuredConditionQueryDefinition InjuredToDeathCondition{};

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Injured")
	TArray<FNeonAILimbInjuredAnimStateCalcConfig> InjuredAnimTransitions;

	UPROPERTY(EditDefaultsOnly, Category = "Team")
	FGenericTeamId TeamID = 120;

	UPROPERTY(EditDefaultsOnly, Category = "Size")
	ENeonMonsterSizeType MonsterSizeType = ENeonMonsterSizeType::Medium;

	// Jump Montage
	UPROPERTY(EditDefaultsOnly, Category = "Jump")
	TSoftObjectPtr<class UAnimMontage> JumpMontageAsset;

	// TODO: 迁移到新的行为配置表中，暂时放在这里
	// 默认的行为树距离计算方法
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Behavior")
	ENeonAIDistanceCalculateMethod DefaultBehaviorDistanceCalculateMethod = ENeonAIDistanceCalculateMethod::IgnoreCapsuleRadius;
	
	// 角色视觉位置的基础高度，默认值与Pawn相同
	UPROPERTY(EditDefaultsOnly, Category = "View")
	float BaseEyeHeight = 64.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Sound", DisplayName ="进入战斗状态音效")
	TArray<TSoftObjectPtr<UAkAudioEvent>> EnterBattleSounds;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Sound", DisplayName = "进入警戒状态音效" )
	TArray<TSoftObjectPtr<UAkAudioEvent>> EnterAlertSounds;
	
};