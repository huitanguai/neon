// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonAIAnimNotifyState_Ragdoll.h"
#include "Base/Hit/NeonHitCommon.h"
#include "Animation/AnimSequenceBase.h"
#include "Components/SkeletalMeshComponent.h"
#include "Base/Hit/HitReactionComponent.h"
#include "Base/Hit/NeonDismemberPart.h"

void UNeonAIAnimNotifyState_Ragdoll::NotifyBegin(USkeletalMeshComponent* MeshComp,
	UAnimSequenceBase* Animation,
	float TotalDuration,
	const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyBegin(MeshComp, Animation, TotalDuration, EventReference);

	if (MeshComp && MeshComp->GetOwner())
	{
		if (ANeonDismemberPart* DismemberPart = Cast<ANeonDismemberPart>(MeshComp->GetOwner()))
		{// 如果是断肢，则特殊处理
			DismemberPart->HandleDeathAnimNotify();
		}

		if (UHitReactionComponent* HitReactionComponent = UNeonHitCommon::GetHitReactionComponent(MeshComp->GetOwner()))
		{
			HitReactionComponent->HandleDeathAnimNotify();
		}
	}
}