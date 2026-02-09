// Fill out your copyright notice in the Description page of Project Settings.


#include "Base/Events/NeonAnimNotifyState_HideBone.h"
#include "Components/SkeletalMeshComponent.h"
#include "PhysicsEngine/BodyInstance.h"
#include "Base/Hit/HitReactionComponent.h"

void UNeonAnimNotifyState_HideBone::NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration, const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyBegin(MeshComp, Animation, TotalDuration, EventReference);

	RestoreInfos.Empty();

	if (!MeshComp)
	{
		return;
	}

	for (const FName& BoneName : BoneNames)
	{
		const int32 BoneIndex = MeshComp->GetBoneIndex(BoneName);
		if (BoneIndex == INDEX_NONE)
		{
			continue; // 无效骨骼名
		}

		if (bRestoreOnEnd)
		{// 后面需要恢复，不能直接删除物体体
			// 获取对应的 body instance（从物理资产中）
			FBodyInstance* BodyInstance = MeshComp->GetBodyInstance(BoneName);
			FBoneCollisionRestoreInfo Info;
			Info.BoneName = BoneName;
			if (BodyInstance)
			{// 禁用物理体碰撞
				Info.OriginalCollisionEnabled = BodyInstance->GetCollisionEnabled();
				BodyInstance->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			}
			else
			{
				Info.OriginalCollisionEnabled = ECollisionEnabled::NoCollision;
			}

			// 保存原始可见性
			Info.bOriginalHidden = MeshComp->IsBoneHiddenByName(BoneName);

			RestoreInfos.Add(Info);

			// 隐藏骨骼
			MeshComp->HideBone(BoneIndex, EPhysBodyOp::PBO_None);
		}
		else
		{
			// 隐藏骨骼
			MeshComp->HideBone(BoneIndex, EPhysBodyOp::PBO_Term);
			MeshComp->BreakConstraint(FVector(0), FVector(0), BoneName);
		}

		if (UHitReactionComponent* HitReactionComponent = UNeonHitCommon::GetHitReactionComponent(MeshComp->GetOwner()))
		{
			HitReactionComponent->HideBoneFromAnimNotify(BoneName, MaterialMaskConfigInfos);
		}
	}
}

void UNeonAnimNotifyState_HideBone::NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyEnd(MeshComp, Animation, EventReference);

	if (!MeshComp || !bRestoreOnEnd)
	{
		return;
	}

	for (const FBoneCollisionRestoreInfo& Info : RestoreInfos)
	{
		const int32 BoneIndex = MeshComp->GetBoneIndex(Info.BoneName);
		if (BoneIndex == INDEX_NONE)
		{
			continue;
		}

		// 恢复可见性
		if (Info.bOriginalHidden)
		{
			MeshComp->HideBone(BoneIndex, EPhysBodyOp::PBO_None);
		}
		else
		{
			MeshComp->UnHideBone(BoneIndex);
			if (UHitReactionComponent* HitReactionComponent = UNeonHitCommon::GetHitReactionComponent(MeshComp->GetOwner()))
			{
				HitReactionComponent->UnHideBoneFromAnimNotify(Info.BoneName);
			}
		}

		// 恢复物理体碰撞
		if (FBodyInstance* BodyInstance = MeshComp->GetBodyInstance(Info.BoneName))
		{
			BodyInstance->SetCollisionEnabled(Info.OriginalCollisionEnabled);
		}
	}
	RestoreInfos.Empty();
}


