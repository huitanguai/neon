// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "AbilitySystem/Abilities/Ultimate/UltimateTrain/NeonTrainBase.h"
#include "UltimateLaunchInstanceBase.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnUltimateInstanceComplete,const AActor*,Instance);

UCLASS()
class NEONGAME_API AUltimateLaunchInstanceBase : public AActor
{
	GENERATED_BODY()

public:
	// Sets default values for this actor's properties
	AUltimateLaunchInstanceBase();
	virtual void GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const override;
	// Called every frame
	virtual void Tick(float DeltaTime) override;
	
	UFUNCTION(BlueprintCallable)
	void InitInstanceData(FTrainLaunchPolicyInstanceHandle NewPolicyInstanceHandle,int32 Index);
	
	UFUNCTION(BlueprintCallable)
	int32 GetLaunchIndex(){return LaunchIndex;}
	
	UFUNCTION(BlueprintCallable)
	void LaunchComplete(){OnUltimateInstanceComplete.Broadcast(this);}
protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;
	
	UFUNCTION()
	void OnRep_PolicyInstanceHandle();

public:
	UPROPERTY(BlueprintAssignable)
	FOnUltimateInstanceComplete OnUltimateInstanceComplete;
protected:
	UPROPERTY(ReplicatedUsing = OnRep_PolicyInstanceHandle)
	FTrainLaunchPolicyInstanceHandle PolicyInstanceHandle;
	UPROPERTY(Replicated)
	int32 LaunchIndex = -1;
	
	
};
