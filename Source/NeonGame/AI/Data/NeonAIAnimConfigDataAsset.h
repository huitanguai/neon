#pragma once

#include "AI/NeonAICommon.h"
#include "RootMotion/VMM_Types.h"
#include "NeonAIAnimConfigDataAsset.generated.h"

// 动画蒙太奇选择表筛选参数
USTRUCT(BlueprintType)
struct FNeonAIAnimMontageChooserFilterParams
{
	GENERATED_BODY()

	// 动画蒙太奇选择类型
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Context")
	ENeonAIAnimMontageChooserType AnimMontageChooserType = ENeonAIAnimMontageChooserType::Default;

	// 单个选择类型下的细分筛选参数
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Context")
	FGameplayTagContainer FilterTags;

	// 角色旋转模式
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Context", meta = (Categories = "Monster.RotationMode"))
	FGameplayTag CharacterRotationMode = FGameplayTag::RequestGameplayTag("Monster.RotationMode.Pivotal");
	
	// 角色步态
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Context", meta = (Categories = "Monster.Gait"))
	FGameplayTag CharacterGait = FGameplayTag::RequestGameplayTag("Monster.Gait.Walk");

	// 角色姿态
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Context", meta = (Categories = "Monster.Stance"))
	FGameplayTag CharacterStance = FGameplayTag::RequestGameplayTag("Monster.Stance.Rlx01");
	
	// 生成类型
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Context")
	ENeonAISpawnType SpawnType = ENeonAISpawnType::Default;

	// 角色肢体受伤状态
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Context")
	ENeonAILimbInjuredFlags CharacterLimbInjuredFlags = ENeonAILimbInjuredFlags::None;

	// 所有者对象
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Owner")
	TObjectPtr<UObject> Owner = nullptr;
};

// 动画蒙太奇选择输出结构体
USTRUCT(BlueprintType)
struct FNeonAIAnimMontagePlaybackParams
{
	GENERATED_BODY()

	// 动画播放速率
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Animation")
	float PlayRate = 1.0f;
	
	// 动画播放的Section信息
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Animation")
	FName StartSectionName = NAME_None;
	
	// 是否在服务器端也执行
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Animation")
	bool IsServerInclude = true;
	
	// 无参构造函数
	FNeonAIAnimMontagePlaybackParams()
		:PlayRate(1.0f)
		,StartSectionName(NAME_None)
		,IsServerInclude(true)
	{
	}
	//含参构造函数
	FNeonAIAnimMontagePlaybackParams(float InPlayRate, FName InStartSection = NAME_None, bool InIsServerInclude = true)
		:PlayRate(InPlayRate)
		,StartSectionName(InStartSection)
		,IsServerInclude(InIsServerInclude)
	{
	}
	bool IsValid() const
	{
		return PlayRate>0.0f;
	}
	void Reset()
	{
		PlayRate = 1.0f;
		StartSectionName = NAME_None;
		IsServerInclude	= true;
	}
};