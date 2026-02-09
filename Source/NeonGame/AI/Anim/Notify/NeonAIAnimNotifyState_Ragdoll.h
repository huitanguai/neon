// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotifyState.h"
#include "NeonAIAnimNotifyState_Ragdoll.generated.h"

/**
 * AI 进入Ragdoll的状态通知
 */
UCLASS()
class NEONGAME_API UNeonAIAnimNotifyState_Ragdoll : public UAnimNotifyState
{
	GENERATED_BODY()
	
public:
	virtual void NotifyBegin(USkeletalMeshComponent* MeshComp,
		UAnimSequenceBase* Animation,
		float TotalDuration,
		const FAnimNotifyEventReference& EventReference) override;
};
