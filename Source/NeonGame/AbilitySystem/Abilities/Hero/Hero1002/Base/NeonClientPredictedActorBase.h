// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include <AK/SoundEngine/Common/AkTypes.h>

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "NeonClientPredictedActorBase.generated.h"

class UAkComponent;
class UNiagaraComponent;
class UAkAudioEvent;
class UNiagaraSystem;
class ANeonClientPredictedActorBase;

// The predicted actor will be marked with 
UCLASS(Abstract)
class NEONGAME_API ANeonClientPredictedActorBase : public AActor
{
	GENERATED_BODY()
	
public:	
	ANeonClientPredictedActorBase();

	virtual void Tick(float DeltaTime) override;

	// Called in actor spawn component
	void LinkReplicatedWithPredicted(ANeonClientPredictedActorBase* PredictedActor);

	UFUNCTION(BlueprintNativeEvent)
	void UpdateFromFollowedActor(ANeonClientPredictedActorBase* FollowedActor, float DeltaTime);

	// Base implementation: no predicted transform, override it
	UFUNCTION(BlueprintNativeEvent)
	void GetPredictedTransform(const FTransform& InTransform, FTransform& OutTransform, float DelayTime);

	// A function that is called after the actor spawned both in client and server. Suppose the actor(projectile)
	// is moving align with its actor rotation, need overriden
	virtual void InitializeActorAfterSpawn(FVector Direction);

	// Check whether server authorized actor can be spawned in the server
	virtual bool CanSpawnAuthorizedActor();


public:
	// Set true when the actor is spawned in the local client
	void SetIsPredictedCopy(const bool isPredicted) { bIsPredictedCopy = isPredicted; }
	void SetIdentifier(const uint32 InClientID) { ClientActorID = InClientID; }
	void SetAkComponent(UAkComponent* InAkComponent) { AkComponent = InAkComponent; }

protected:
	virtual void BeginPlay() override;
	
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	virtual void GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const override;

	bool ShouldSpawnEffect() const;
	virtual void SetPredictedEffect(UNiagaraSystem* NiagaraEffect, FVector Scale = FVector(1));
	virtual void SetPredictedSound(UAkAudioEvent* AkAudio);

	UPROPERTY()
	TArray<TObjectPtr<UNiagaraComponent>> NiagaraComponents;

	// Only Create and attach to component if predicted sound is used
	UPROPERTY()
	TObjectPtr<UAkComponent> AkComponent;
	
	UPROPERTY()
	TArray<int32> SoundPlayingIDs;

protected:
	UPROPERTY(Replicated)
	bool bIsPredictedCopy = false;

	UPROPERTY(Replicated)
	uint32 ClientActorID = -1;
	
	FTimerHandle DelaySpawnHandle;

	// Smaller the value, smoother the interp speed of predicted actor and replicated actor
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Config|Prediction", Meta = (ClampMin = "0.0"))
	float PredictedActorInterpSpeed = 5.f;

	void DeactivateNiagaraAndSound();

	bool IsLocallyOwned() const;
	
private:
	void FollowReplicatedActor(ANeonClientPredictedActorBase* ReplicatedActor) { FollowedServerActor = ReplicatedActor; }

	TWeakObjectPtr<ANeonClientPredictedActorBase> FollowedServerActor;
	
};

