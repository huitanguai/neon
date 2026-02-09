// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonHellFireManagerComponent.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "AI/Spawn/PCG/NeonAISpawnLevelActor.h"
#include "Tools/NeonBlueprintFunctionLibrary.h"
#include "AbilitySystem/Abilities/Ultimate/NeonStageMissileDataAsset.h"

UNeonHellFireManagerComponent::UNeonHellFireManagerComponent(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	PrimaryComponentTick.bCanEverTick = false;
	PrimaryComponentTick.bStartWithTickEnabled = false;

	SetIsReplicatedByDefault(true);
}

void UNeonHellFireManagerComponent::BeginPlay()
{
	ensure(MissileConfig);
	
	Super::BeginPlay();
	// 监听事件
	ListenForSpawnHellFire();
}

void UNeonHellFireManagerComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UGameplayMessageSubsystem::HasInstance(this))
	{
		UGameplayMessageSubsystem& MessageSubsystem = UGameplayMessageSubsystem::Get(this);
		MessageSubsystem.UnregisterListener(LaunchEventHandle);
	}

	Super::EndPlay(EndPlayReason);
}

void UNeonHellFireManagerComponent::ListenForSpawnHellFire()
{
	// 只在服务器注册监听地狱火导弹发射事件
	if (UNeonBlueprintFunctionLibrary::IsDedicatedServerOrStandalone(this))
	{
		if (UGameplayMessageSubsystem::HasInstance(this))
		{
			UGameplayMessageSubsystem& MessageSubsystem = UGameplayMessageSubsystem::Get(this);
			LaunchEventHandle = MessageSubsystem.RegisterListener(MissileConfig->LaunchEventTag, this, &ThisClass::OnSpawnHellFire);
		}
	}
}

