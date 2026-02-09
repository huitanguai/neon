// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotifyState.h"
#include "Base/Hit/NeonHitCommon.h"
#include "NeonAIAnimNotifyState_Morph.generated.h"

/**
 * 
 */
UCLASS()
class NEONGAME_API UNeonAIAnimNotifyState_Morph : public UAnimNotifyState
{
	GENERATED_BODY()
public:
	virtual void NotifyBegin(USkeletalMeshComponent* MeshComp,
		UAnimSequenceBase* Animation,
		float TotalDuration,
		const FAnimNotifyEventReference& EventReference) override;
protected:
	// 是否复用HitReaction配置中的爆炸受击Morph变化配置，如果复用，可以只用配置对应的骨骼名，简化配置；如果不复用，可以自行设置对应的MorphTarget和材质变化
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Morph")
	bool bUseHitConfigByBoneName = true;

	// 支持多个Socket骨骼根据配置发生变化
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Morph", meta = (EditCondition = "bUseHitConfigByBoneName", EditConditionHides = true))
	TArray<FName> BoneSockets;

	// 支持多个Morph作为一个整体配置
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Morph", meta = (EditCondition = "!bUseHitConfigByBoneName", EditConditionHides = true))
	TArray<FMorphSimpleInfo> MorphSimpleInfos;

	// 支持同时配置多个材质ID变化
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Morph", meta = (EditCondition = "!bUseHitConfigByBoneName", EditConditionHides = true))
	TArray<FMaterialMaskSimpleInfo> MaterialMaskSimpleInfos;

	// 材质标识参数
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Morph", meta = (EditCondition = "!bUseHitConfigByBoneName", EditConditionHides = true))
	FName ExplosionParameterIdentification = FName("ProgressID_01");
};
