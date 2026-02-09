// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotify.h"
#include "NeonAnimNotify_StateSwitch.generated.h"

/**
 * 
 */


UCLASS()
class NEONGAME_API UNeonAnimNotify_ExitGrenadeAimState : public UAnimNotify
{
	GENERATED_BODY()
	UNeonAnimNotify_ExitGrenadeAimState();
	virtual void NotifyBegin(class UAnimInstance* AnimInstance);
	virtual void Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference) override;
	virtual void NotifyEnd(class UAnimInstance* AnimInstance);
};
