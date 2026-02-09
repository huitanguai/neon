// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotifyState.h"
#include "Engine/EngineTypes.h"

#include "Base/Hit/NeonHitCommon.h"

#include "NeonAnimNotifyState_HideBone.generated.h"

USTRUCT()
struct FBoneCollisionRestoreInfo
{
	GENERATED_BODY()

	UPROPERTY()
	FName BoneName;

	UPROPERTY()
	TEnumAsByte<ECollisionEnabled::Type> OriginalCollisionEnabled;

	UPROPERTY()
	bool bOriginalHidden;
};


/**
 *  隐藏骨骼并关闭碰撞
 */
UCLASS(meta = (DisplayName = "Hide Bone and Disable Collision (Custom)"))
class NEONGAME_API UNeonAnimNotifyState_HideBone : public UAnimNotifyState
{
	GENERATED_BODY()
public:
	/** 要隐藏的骨骼列表 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HideBone")
	TArray<FName> BoneNames;

	/** 结束时是否恢复骨骼显示和碰撞 (如果为false，则会直接删除骨骼对应的物理碰撞) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HideBone")
	bool bRestoreOnEnd = false;
private:
	/** 保存原始状态 */
	UPROPERTY(Transient)
	TArray<FBoneCollisionRestoreInfo> RestoreInfos;

	// 【美术新方案】配置部位部位时要触发的材质MaskID变化
	UPROPERTY(EditAnywhere, Category = "HideBone")
	TArray<FMaterialMaskConfigInfo> MaterialMaskConfigInfos;

public:
	virtual void NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration, const FAnimNotifyEventReference& EventReference) override;
	virtual void NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference) override;
	
	
};
