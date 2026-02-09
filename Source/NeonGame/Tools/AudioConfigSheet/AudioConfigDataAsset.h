// Copyright 2025-2026 LuoYiyan . All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "AudioConfigDataAsset.generated.h"


class UAnimNotify;

/**
 * 怪物音频配置项
 */
USTRUCT(BlueprintType)
struct NEONGAME_API FMonsterAudioMapping
{
	GENERATED_BODY()

	FMonsterAudioMapping()
	{
		MonsterPrefix = TEXT("");
		AnimNotifyClass = nullptr;
	}

	/** 怪物前缀 (如: MB001, MB002) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Monster Config")
	FString MonsterPrefix;

	/** 对应的AnimNotify类 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Monster Config", meta = (AllowAbstract = "false"))
	TSoftClassPtr<UAnimNotify> AnimNotifyClass;
};

/**
 * 怪物音频配置数据资产
 */
UCLASS(BlueprintType, Blueprintable)
class NEONGAME_API UAudioConfigDataAsset : public UDataAsset
{
	GENERATED_BODY()
	
public:
	UAudioConfigDataAsset()
	{
		// 构造函数初始化
	}

	/** 怪物音频映射表 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Monster Audio Config", meta = (TitleProperty = "MonsterPrefix"))
	TArray<FMonsterAudioMapping> MonsterAudioMappings;
	
	/**
	 * 根据动画名字获取对应的AnimNotify类
	 * @param AnimationName 动画名字
	 * @return AnimNotify类的软引用，如果未找到则返回nullptr
	 */
	TSoftClassPtr<UAnimNotify> GetAnimNotifyClassByAnimationName(const FString& AnimationName) const;
};
