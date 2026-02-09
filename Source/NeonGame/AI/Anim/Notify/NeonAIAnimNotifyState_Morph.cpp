// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonAIAnimNotifyState_Morph.h"
#include "Animation/AnimSequenceBase.h"
#include "Components/SkeletalMeshComponent.h"
#include "Base/Hit/HitReactionComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Tools/NeonLogSetting.h"

void UNeonAIAnimNotifyState_Morph::NotifyBegin(USkeletalMeshComponent* MeshComp,
	UAnimSequenceBase* Animation,
	float TotalDuration,
	const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyBegin(MeshComp, Animation, TotalDuration, EventReference);
	if(MeshComp == nullptr)
		return;
	AActor* Owner = MeshComp->GetOwner();
	if(Owner == nullptr)
		return;
	if (Owner->GetNetMode() != ENetMode::NM_DedicatedServer)
	{
		if (bUseHitConfigByBoneName)
		{// 直接通过受击组件进行设置
			if (UHitReactionComponent* HitReactionComponent = UNeonHitCommon::GetHitReactionComponent(MeshComp->GetOwner()))
			{
				for (const FName& BoneSocket : BoneSockets)
				{
					HitReactionComponent->SetMorphTargetFromBoneName(BoneSocket);
				}
			}
		}
		else
		{
			TArray<TObjectPtr<UMaterialInstanceDynamic>> ExplosiveMaterials;
			int32 MaterialCount = MeshComp->GetNumMaterials();
			for (int32 MaterialIndex = 0; MaterialIndex < MaterialCount; MaterialIndex++)
			{// 先收集要变动的材质
				if(ExplosionParameterIdentification.IsNone() || MaterialMaskSimpleInfos.IsEmpty())
					break;

				UMaterialInterface* Material = MeshComp->GetMaterial(MaterialIndex);
				if (!Material)
				{
					NEON_UE_LOG(this, LogNeonHitReaction, Warning, TEXT("[UNeonAIAnimNotifyState_Morph] Invalid Material at index %d"), MaterialIndex);
					continue;
				}
				bool bCreateMID = false;
				UMaterialInstanceDynamic* MID = Cast<UMaterialInstanceDynamic>(Material);
				if (!MID)
				{
					MID = UMaterialInstanceDynamic::Create(Material, this);
					bCreateMID = true;
				}
				if (!MID)
				{
					NEON_UE_LOG(this, LogNeonHitReaction, Warning, TEXT("[UNeonAIAnimNotifyState_Morph] Failed to create Dynamic Material for index %d"), MaterialIndex);
					continue;
				}
				// 检查动态材质实例是否有EnableExplosionWound参数
				bool bEnableExplosionWound = false;
				float MaterialParameterValue = 0.0f;
				if (MID->GetScalarParameterValue(ExplosionParameterIdentification, MaterialParameterValue))
				{// 能获取到特殊的标志参数
					bEnableExplosionWound = true;
				}
				if (!bEnableExplosionWound)
				{
					// 如果EnableExplosionWound不为true，跳过处理这个材质
					continue;
				}
				// 创建动态材质实例
				if (bCreateMID)
				{
					MeshComp->SetMaterial(MaterialIndex, MID);
				}
				ExplosiveMaterials.Add(MID);
			}

			// TargetMorph对象变化
			for (const FMorphSimpleInfo& MorphSimpleInfo : MorphSimpleInfos)
			{
				MeshComp->SetMorphTarget(MorphSimpleInfo.TargetMorphName, MorphSimpleInfo.TargetMorphWeight);
			}
			// 材质MaskID改变
			for (UMaterialInstanceDynamic* MaterialInstanceDynamic : ExplosiveMaterials)
			{
				if (MaterialInstanceDynamic)
				{
					// 设置材质标量参数
					for (const FMaterialMaskSimpleInfo& MaterialMaskSimpleInfo : MaterialMaskSimpleInfos)
					{
						MaterialInstanceDynamic->SetScalarParameterValue(MaterialMaskSimpleInfo.TargetMaterialMaskIDName, MaterialMaskSimpleInfo.TargetMaterialMaskIDWeight);
					}
				}
			}
		}
	}
}