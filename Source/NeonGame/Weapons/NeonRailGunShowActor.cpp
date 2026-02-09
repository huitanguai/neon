// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonRailGunShowActor.h"
#include "Animation/AnimMontage.h"
#include "Components/SkeletalMeshComponent.h"
#include "Equipment/LyraEquipmentInstance.h"

void ANeonRailGunShowActor::StopAllAnimationInner(float InBlendOutTime)
{

	if (!IsValid(ShowSkeletalMesh)) return;

	const bool bHasValidAnimClass = ShowSkeletalMesh->GetAnimationMode() == EAnimationMode::AnimationBlueprint 
								   && ShowSkeletalMesh->GetAnimClass() != nullptr;

	if (bHasValidAnimClass)
	{
		// 使用AnimInstance停止所有Montage
		if (UAnimInstance* AnimInstance = ShowSkeletalMesh->GetAnimInstance())
		{
			AnimInstance -> StopAllMontages(InBlendOutTime);
		}
	}
	if (OwnEquipmentInstance)
	{
		if (OwnEquipmentInstance -> GetIsEquipped())
		{
			OwnEquipmentInstance -> PlayShowActorHoldEquipMontage();
		}
		else
		{
			OwnEquipmentInstance -> PlayShowActorHoldUnEquipMontage();
		}
				
	}
}
