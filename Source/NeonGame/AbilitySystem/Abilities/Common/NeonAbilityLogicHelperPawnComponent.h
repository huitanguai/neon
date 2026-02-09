// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "TimerManager.h"
#include "Character/LyraCharacter.h"
#include "Components/PawnComponent.h"
#include "Player/LyraPlayerController.h"
#include "NeonAbilityLogicHelperPawnComponent.generated.h"

class UNiagaraSystem;

UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class NEONGAME_API UNeonAbilityLogicHelperPawnComponent : public UPawnComponent
{
	GENERATED_BODY()

public:
	UNeonAbilityLogicHelperPawnComponent(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

	static UNeonAbilityLogicHelperPawnComponent* FindNeonAbilityLogicHelperPawnComponent(AActor* Actor)
	{
		if (Actor->IsValidLowLevel())
		{
			const ALyraCharacter* LyraCharacter = Cast<ALyraCharacter>(Actor);
			return IsValid(LyraCharacter) ? Cast<UNeonAbilityLogicHelperPawnComponent>(LyraCharacter->GetComponentByClass(StaticClass())) : nullptr;
		}
		return nullptr;
	}

#pragma region ChargeAttack
public:
	UFUNCTION(BlueprintCallable)
	void StartChainedExplosions(UNiagaraSystem* ExplosionEffect, FVector ExplosionLocation, FVector ExplosionDirection, float AttackStartOffset, float ExplosionStep, float ExplosionScaleRate, float ExplosionOffset, float ExplosionRightOffset, float ExplosionInterval);

	void OnChainedExplosionTimerElapsed(UNiagaraSystem* NiagaraSystem, FVector ExplosionLocation, FVector ExplosionDirection, int32 ExplosionCount, float ExplosionStep, float ExplosionScaleRate, float ExplosionOffset, float ExplosionRightOffset, float ExplosionInterval);

private:
	FTimerDelegate ChainedExplosionTimerDelegate;
	FTimerHandle ChainedExplosionTimerHandle;
#pragma endregion 
};
