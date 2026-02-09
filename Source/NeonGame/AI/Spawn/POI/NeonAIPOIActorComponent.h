// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "NeonAIPOIActorComponent.generated.h"

struct FEnemySpawnData;
class UNeonAISpawnEntryState;
class UNeonAIProcessPOI;
class ANeonAIBasePOIActor;
class ANeonAISpawnPoint;
class ANeonAISpawnArea;
class ANeonAISpawnTroop;
class INeonAISpawnableInterface;

UCLASS(BlueprintType, /*Blueprintable,*/ ClassGroup = AI/*, meta = (BlueprintSpawnableComponent)*/)
class NEONGAME_API UNeonAIPOIActorComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	//记录当前刷怪的POIActor，也可以从Entry的Outer获取
	UPROPERTY(BlueprintReadWrite, Category = "Spawn")
	TObjectPtr<ANeonAIBasePOIActor> POIActor;

	//记录当前刷怪的Entry，仅仅蓝图访问引用，用于做一些回调比如动画通知等获取当前
	UPROPERTY(BlueprintReadWrite, Category = "Spawn")
	TObjectPtr<UNeonAISpawnEntryState> EntryState;

	//记录当前刷怪的Entry，仅仅蓝图访问引用，用于做一些回调比如动画通知等获取当前
	UPROPERTY(BlueprintReadWrite, Category = "Spawn")
	TObjectPtr<UNeonAIProcessPOI> ProcessPOI;

	////
	//UPROPERTY(BlueprintReadOnly, Category = "Spawn")
	//FEnemySpawnData SelectEnemySpawnData;

	//记录当前刷怪的点位、区域、路径
	UPROPERTY(BlueprintReadWrite, Category = "Spawn")
	TScriptInterface<INeonAISpawnableInterface> SpawnableActor;

	UPROPERTY(BlueprintReadWrite, Category = "Spawn")
	TObjectPtr<AActor> SpawnableActorObject;

public:	
	// Sets default values for this component's properties
	UNeonAIPOIActorComponent();

	UFUNCTION(BlueprintCallable, Category = "Spawn")
	virtual void OnNeonAIRequestSupport();

	virtual FString InfoToString();

protected:
	// Called when the game starts
	virtual void BeginPlay() override;

	virtual void OnRegister() override;

	virtual void OnUnregister() override;

public:	
	// Called every frame
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

		
	
};
