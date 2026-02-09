// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "AbilitySystem/Abilities/Ultimate/NeonBeaconData.h"
#include "Components/PawnComponent.h"
#include "GameFramework/GameplayMessageSubsystem.h"
#include "NeonHellFireManagerComponent.generated.h"

class UNeonStageMissileDataAsset;
class UNiagaraComponent;
class UNiagaraSystem;

UCLASS(Blueprintable, meta=(BlueprintSpawnableComponent))
class NEONGAME_API UNeonHellFireManagerComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UNeonHellFireManagerComponent(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

	UFUNCTION(BlueprintPure, Category = "FindComp")
	static UNeonHellFireManagerComponent* FindHellFireMgrComponent(const AActor* Actor) { return (Actor ? Actor->FindComponentByClass<UNeonHellFireManagerComponent>() : nullptr); }
	
	void ListenForSpawnHellFire();

	UFUNCTION(BlueprintCallable,BlueprintImplementableEvent)
	void OnSpawnHellFire(FGameplayTag Channel, const FMissileLaunchEvent& Payload);

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

public:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Config")
	TObjectPtr<UNeonStageMissileDataAsset> MissileConfig;

	FGameplayMessageListenerHandle LaunchEventHandle;
};
