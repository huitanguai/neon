// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "DataRegistryId.h"
#include "Abilities/GameplayAbilityTargetActor_Trace.h"
#include "GameplayAbilityTargetActor_UltSingleLineTrace.generated.h"

UCLASS(Abstract, Blueprintable)
class NEONGAME_API AGameplayAbilityTargetActor_UltSingleLineTrace : public AGameplayAbilityTargetActor_Trace
{
	GENERATED_UCLASS_BODY()

public:
	virtual void Tick(float DeltaSeconds) override;
	virtual FHitResult PerformTrace(AActor* InSourceActor) override;
	virtual bool IsConfirmTargetingAllowed() override;
	
public:
	/** 信标注册表ID */
	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category="Config")
	FDataRegistryId RegistryId;
};
