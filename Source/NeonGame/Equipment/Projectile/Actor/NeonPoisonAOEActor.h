// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "NeonAOEActorBase.h"
#include "Buff/BuffItem/NeonBuffBase.h"
#include "AkAudioEvent.h"
#include "NeonPoisonAOEActor.generated.h"

class UNeonBuffManagerSubsystem;

UCLASS()
class NEONGAME_API ANeonPoisonAOEActor : public ANeonAOEActorBase
{
	GENERATED_BODY()
	
public:	
	ANeonPoisonAOEActor();

	virtual void InitAOE(const FNeonAOEInitParamsBase& InitParams) override;

protected:
	virtual void ApplyAOEEffect() override;

protected:
	UPROPERTY(EditDefaultsOnly, Category="AOE")
	TArray<FBuffConfig> BuffConfigs;
};
