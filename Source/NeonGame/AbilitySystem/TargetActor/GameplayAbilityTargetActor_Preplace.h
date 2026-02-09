// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Abilities/GameplayAbilityTargetActor_GroundTrace.h"
#include "GameplayAbilityTargetActor_Preplace.generated.h"

UCLASS()
class NEONGAME_API AGameplayAbilityTargetActor_Preplace : public AGameplayAbilityTargetActor_GroundTrace
{
	GENERATED_BODY()

public:
	virtual void Tick(float DeltaSeconds) override;

	
	virtual void ConfirmTargetingAndContinue() override;
};
