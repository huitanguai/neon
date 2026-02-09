// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "PredictedActorSpawnComponent.generated.h"


class ANeonClientPredictedActorBase;

struct FNeonPredictedActorInfo
{
	/// The identifier. This is separate from the actor because we can create the ID first,
	/// then delay creating the client actor, so we need to know the *intended* ID
	uint32 ClientActorID = 0;

	/// The client predicted actor. Hopefully should be created before the server one replicates
	/// back to us, but in the case of a mis-prediction of lag, the server might send us the actor first
	TWeakObjectPtr<ANeonClientPredictedActorBase> PredictedActor;

	/// The server replicated actor. 
	TWeakObjectPtr<ANeonClientPredictedActorBase> ReplicatedActor;

	FTimerHandle SpawnTimerHandle;
};

UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class NEONGAME_API UPredictedActorSpawnComponent : public UActorComponent
{
	GENERATED_BODY()

public:	
	// Sets default values for this component's properties
	UPredictedActorSpawnComponent();

protected:
	// Called when the game starts
	virtual void BeginPlay() override;

public:	
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;



#pragma region PredictedActor
public:
	/**
	 * 
	 * @param PredictedActorClass 
	 * @param SpawnTransform 
	 * @param SpawnDelayPercentage [0.f, 1.f] When delay is 0.f, the actor will spawn immediately on client.
	 * When delay is 1.f, the actor will spawn on the client after a ping time.
	 */
	UFUNCTION(BlueprintCallable)
	void SpawnPredictedActor(TSubclassOf<ANeonClientPredictedActorBase> PredictedActorClass, const FTransform& SpawnTransform,
		float SpawnDelayPercentage = 0.f);
	
	UFUNCTION(Server, Reliable)
	void ServerSpawnPredictedActor(TSubclassOf<ANeonClientPredictedActorBase> PredictedActorClass, const FTransform& SpawnTransform, const uint32 ClientID, double
	                               ClientSpawnTime);
	
	uint32 GetPredictedActorID();
	void SetPredictedActor(uint32 ID, ANeonClientPredictedActorBase* PredictedActor);
	void SetPredictedActorReplicatedActor(uint32 ID, ANeonClientPredictedActorBase* ReplicatedActor);

	// Used when the replicated actor is destroyed or (hidden for visual effects) but the predicted actor is still in the scene.
	void DestroyPredictedActor(uint32 ID);

	// Used at the EndPlay of PredictedActor
	FORCEINLINE void CleanupPredictedActor(uint32 ID)
	{
		PredictedActorMap.Remove(ID);
	};

protected:
	// TODO pending implementation
	UFUNCTION(Client, Reliable)
	void ClientNotifyPredictedActorRejected(uint32 ClientID);

	// Spawn actor for both predicted actor and authorized actor
	void SpawnActor(TSubclassOf<ANeonClientPredictedActorBase> PredictedActorClass, const FTransform& SpawnTransform,
	                uint32 ClientID, FVector Direction, bool IsPredictedCopy, float DelayTime = 0.f);

private:
	uint32 NextPredictedActorID = 0;
	/// Client predicted actors that are owned locally, waiting for the server copy to match up with
	TMap<uint32, FNeonPredictedActorInfo> PredictedActorMap;
	
#pragma endregion PredictedActor
};
