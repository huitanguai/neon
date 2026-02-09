// Fill out your copyright notice in the Description page of Project Settings.


#include "LyraMiasmaBuffExecution.h"

#include "AbilitySystemComponent.h"
#include "Buff/NeonBuffManagerSubsystem.h"
#include "Buff/BuffItem/NeonBuffBase.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"

void ULyraMiasmaBuffExecution::Execute_Implementation(const FGameplayEffectCustomExecutionParameters& ExecutionParams,
                                                      FGameplayEffectCustomExecutionOutput& OutExecutionOutput) const
{
	Super::Execute_Implementation(ExecutionParams, OutExecutionOutput);
	AActor* Player = ExecutionParams.GetTargetAbilitySystemComponent()->GetOwner();
	if(!IsValid(Player)) return;
	APawn* PC = Cast<APawn>(Player);
	if(!IsValid(PC)) return;
	UNeonBuffManagerSubsystem* BuffManager = UNeonBuffManagerSubsystem::Get(Player->GetWorld());
	if (IsValid(BuffManager))
	{
		FBuffContext RemoveContext;
		BuffManager->RemoveBuff(PC, ENeonBuffType::Miasma, RemoveContext);
	}
}
