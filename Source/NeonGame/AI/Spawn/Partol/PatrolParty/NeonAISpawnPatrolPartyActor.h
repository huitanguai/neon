// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Volume.h"
//#include "NeonAISpawnableInterface.h"
//#include "NeonAISpawnFeedInterface.h"
#include "GameplayTagContainer.h"
#include "Components/SplineComponent.h"
#include "Curves/CurveFloat.h"
#include "Engine/DataTable.h"
#include "AI/Spawn/NeonAISpawnSubsystem.h"
#include "AI/Spawn/POI/NeonAIProcessPOIActor.h"
#include "AI/Data/DataAsset/NeonAngelscriptDataAsset.h"
#include "NeonAISpawnPatrolPartyActor.generated.h"

class ACharacter;
class ANeonAICharacter;
struct FNeonAISpawnResult;

UCLASS(Blueprintable, Abstract, MinimalAPI)
class UNeonAISpawnPatrolPartyData : public UNeonAngelscriptDataAsset
{
	GENERATED_BODY()
public:


};

UCLASS(Blueprintable, Abstract, MinimalAPI)
class UNeonAISpawnPatrolPartySettingData : public UPrimaryDataAsset
{
	GENERATED_BODY()
public:
};

USTRUCT(BlueprintType)
struct NEONGAME_API FArrayActor
{
	GENERATED_BODY()
public:

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn")
	TArray<TObjectPtr<AActor>> Actors;
};

UCLASS(Blueprintable, ClassGroup = AI, config = NeonAI)
class NEONGAME_API ANeonAISpawnPatrolPartyActor : public AActor//, public INeonAISpawnableInterface, public INeonAISpawnFeedInterface
{
	GENERATED_BODY()

public:

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn")
	TObjectPtr<UNeonAIProcessModifierFunction> PatrolCountModifier;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn")
	TObjectPtr<UNeonAIProcessModifierFunction> TimeIntervalModifier;


	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn")
	TObjectPtr<ANeonAICharacter> TestNeonAICharacter;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn")
	TSubclassOf<ANeonAICharacter> TestNeonAICharacter2;

public:
	ANeonAISpawnPatrolPartyActor();

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

public:

	virtual void PostLoad() override;

	// Called every frame
	virtual void Tick(float DeltaTime) override;

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Spawn", meta = (WorldContext = "WorldContextObject"))
	void SetPause(bool bPause);

public:

	//bool TestUpdateSpawnCapacity(const FPatrolSpawnData& SpawnData, bool bUpdateValue);

	//不应该把玩家数量缓存起来, 每次获取的时候都要重新计算
	UFUNCTION(BlueprintCallable, Category = "Spawn")
	int32 GetModifierPlayerCount(int32 ModifierCount = 0x7fffffff);

	UFUNCTION(BlueprintCallable, Category = "Spawn")
	TArray<AActor*> GetInvailPlayers() const;

	UFUNCTION(BlueprintCallable, Category = "Spawn")
	TArray<FArrayActor> GroupActorsByDistance(const TArray<AActor*>& Actors, float MaxDistance);
private:

	void DealTrackablePatrol(float DeltaTime);
	void CheckAICharacter(float DeltaTime);
};
