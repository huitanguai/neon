// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonAbilityLogicHelperPawnComponent.h"

#include "AkGameplayStatics.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "Engine/World.h"
#include "TimerManager.h"


// Sets default values for this component's properties
UNeonAbilityLogicHelperPawnComponent::UNeonAbilityLogicHelperPawnComponent(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	SetIsReplicatedByDefault(true);
	
	bAutoRegister = true;
	bAutoActivate = true;
	bWantsInitializeComponent = true;

	PrimaryComponentTick.bStartWithTickEnabled = true;
	PrimaryComponentTick.bCanEverTick = true;
}

void UNeonAbilityLogicHelperPawnComponent::StartChainedExplosions(UNiagaraSystem* ExplosionEffect, FVector ExplosionLocation, FVector ExplosionDirection, float AttackStartOffset, float ExplosionStep, float ExplosionScaleRate, float ExplosionOffset, float ExplosionRightOffset, float ExplosionInterval)
{
	const FVector ActorLocation = GetOwner()->GetActorLocation();
	// 计算玩家位置与爆炸位置的距离
	const float Distance = FVector::Dist(ActorLocation, ExplosionLocation);
	const int32 ExplosionCount = FMath::FloorToInt((Distance - AttackStartOffset) / ExplosionStep);
	
	ChainedExplosionTimerDelegate = FTimerDelegate::CreateUObject(this, &UNeonAbilityLogicHelperPawnComponent::OnChainedExplosionTimerElapsed, ExplosionEffect, ExplosionLocation, ExplosionDirection, ExplosionCount, ExplosionStep, ExplosionScaleRate, ExplosionOffset, ExplosionRightOffset, ExplosionInterval);
	GetWorld()->GetTimerManager().SetTimer(ChainedExplosionTimerHandle, ChainedExplosionTimerDelegate, ExplosionInterval, false);
}

void UNeonAbilityLogicHelperPawnComponent::OnChainedExplosionTimerElapsed(UNiagaraSystem* NiagaraSystem, FVector ExplosionLocation, FVector ExplosionDirection, int32 ExplosionCount, float ExplosionStep, float ExplosionScaleRate, float ExplosionOffset, float ExplosionRightOffset, float ExplosionInterval)
{
	// 在爆炸位置基础上添加随机偏移
	const float RandomRightOffsetX = FMath::FRandRange(0, ExplosionOffset);
	const FVector RightVector = FVector::CrossProduct(ExplosionDirection, FVector::UpVector).GetSafeNormal();
	// ExplosionLocation是导爆索头位置, 它是左手发射的, 所以右侧爆炸位置要加上偏移, 左侧爆炸位置不加偏移
	const FVector RightExplosionOffsetVector = RightVector * (RandomRightOffsetX + ExplosionRightOffset);
	const FVector LeftExplosionOffsetVector = -RightVector * RandomRightOffsetX;
	ExplosionLocation += ExplosionDirection * ExplosionStep;
	const FVector RightExplosionLocation = ExplosionLocation + RightExplosionOffsetVector;
	const FVector LeftExplosionLocation = ExplosionLocation + LeftExplosionOffsetVector;
	UNiagaraComponent* RightExplosionEffect = UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, NiagaraSystem, RightExplosionLocation);
	UNiagaraComponent* LeftExplosionEffect = UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, NiagaraSystem, LeftExplosionLocation);
	LeftExplosionEffect->SetVariableFloat(TEXT("Scale_rate"), ExplosionScaleRate);
	RightExplosionEffect->SetVariableFloat(TEXT("Scale_rate"), ExplosionScaleRate);
	
	const int32 NextCount = ExplosionCount - 1;
	// 用ExplosionLocation和ActorLocation计算距离, 决定是否继续触发下一个爆炸, 因为加上偏移后可能会超出范围
	if (NextCount > 0)
	{
		ChainedExplosionTimerDelegate = FTimerDelegate::CreateUObject(this, &UNeonAbilityLogicHelperPawnComponent::OnChainedExplosionTimerElapsed, NiagaraSystem, ExplosionLocation, ExplosionDirection, NextCount, ExplosionStep, ExplosionScaleRate, ExplosionOffset, ExplosionRightOffset, ExplosionInterval);
		GetWorld()->GetTimerManager().SetTimer(ChainedExplosionTimerHandle, ChainedExplosionTimerDelegate, ExplosionInterval, false);
	}
	else
	{
		ChainedExplosionTimerHandle.Invalidate();
		ChainedExplosionTimerDelegate.Unbind();
	}
}

