// Fill out your copyright notice in the Description page of Project Settings.


#include "AbilitySystem/Abilities/Hero/Hero1002/Base/PredictedActorSpawnComponent.h"

#include "LyraLogChannels.h"
#include "NeonClientPredictedActorBase.h"
#include "TimerManager.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"


UPredictedActorSpawnComponent::UPredictedActorSpawnComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}


void UPredictedActorSpawnComponent::BeginPlay()
{
	Super::BeginPlay();
}

void UPredictedActorSpawnComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
}


#pragma region PredictedActor
void UPredictedActorSpawnComponent::SpawnActor(TSubclassOf<ANeonClientPredictedActorBase> PredictedActorClass,
                                               const FTransform& SpawnTransform, uint32 ClientID, FVector Direction, bool IsPredictedCopy, float DelayTime)
{	
	ANeonClientPredictedActorBase* PredictedActor = GetWorld()->SpawnActorDeferred<ANeonClientPredictedActorBase>(PredictedActorClass, SpawnTransform, GetOwner(),
		Cast<APawn>(GetOwner()), ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn);
		
	PredictedActor->SetIdentifier(ClientID);
	// Locally spawned predicted actor
	PredictedActor->SetIsPredictedCopy(IsPredictedCopy);

	if (!IsPredictedCopy)
	{
		FTransform ServerPredictedSpawnTransform;
		PredictedActor->GetPredictedTransform(SpawnTransform, ServerPredictedSpawnTransform, DelayTime);
		PredictedActor->FinishSpawning(ServerPredictedSpawnTransform);
	} else
	{
		PredictedActor->FinishSpawning(SpawnTransform);
	}
		
	
	PredictedActor->InitializeActorAfterSpawn(Direction);
}

void UPredictedActorSpawnComponent::SpawnPredictedActor(TSubclassOf<ANeonClientPredictedActorBase> PredictedActorClass, const FTransform& SpawnTransform, float
                                                        SpawnDelayPercentage)
{
	// Server calls no prediction then, TODO the local predicted ability will be called in the server
	if (GetOwner()->HasAuthority())
	{
		// ServerSpawnPredictedActor(PredictedActorClass, SpawnTransform, 0, GameState->GetServerWorldTimeSeconds() + SpawnDelay);
	
		return;
	}
	
	if (SpawnDelayPercentage < 0 || SpawnDelayPercentage > 1)
	{
		return;
	}

	APlayerController* PC = GetWorld()->GetFirstPlayerController();
	if (!PC) 
	{
		UE_LOG(LogLyra, Error, TEXT("PlayerController Missing in PredictedActorSpawnComponent"));
		return;
	}

	APlayerState* PS = PC->PlayerState;
	if (!PS)
	{
		UE_LOG(LogLyra, Error, TEXT("PlayerState Missing in PredictedActorSpawnComponent"));
		return;
	}

	AGameStateBase* GameState = GetWorld()->GetGameState();

	if (!GameState)
	{
		UE_LOG(LogLyra, Error, TEXT("GameState Missing in PredictedActorSpawnComponent"));
		return;
	}

	// Find the spawn delay according to ping
	float SpawnDelay = PS->GetPingInMilliseconds() / 1000.f * SpawnDelayPercentage;
	uint32 ClientID = GetPredictedActorID();
	FNeonPredictedActorInfo* ActorInfo = PredictedActorMap.Find(ClientID);
	if (SpawnDelay == 0.f)
	{
		SpawnActor(PredictedActorClass, SpawnTransform, ClientID, FVector::ForwardVector, true);
	} else
	{
		GetWorld()->GetTimerManager().SetTimer(
		ActorInfo->SpawnTimerHandle,
		[this, PredictedActorClass, SpawnTransform, ClientID]()
			{
				SpawnActor(PredictedActorClass, SpawnTransform, ClientID, FVector::ForwardVector, true);

				// Invalidate timer
				FNeonPredictedActorInfo* Info = PredictedActorMap.Find(ClientID);
				if (Info)
				{
					Info->SpawnTimerHandle.Invalidate();
				}
			},
		SpawnDelay,
		false
		);
		}
	

	// Server Spawn with prediction TODO Fast forward to the designated predicted transform
	ServerSpawnPredictedActor(PredictedActorClass, SpawnTransform, ClientID, GameState->GetServerWorldTimeSeconds() + SpawnDelay);
}

void UPredictedActorSpawnComponent::ServerSpawnPredictedActor_Implementation(
	TSubclassOf<ANeonClientPredictedActorBase> PredictedActorClass, const FTransform& SpawnTransform, const uint32 ClientID, double
	ClientSpawnTime)
{
	if (!GetOwner()->HasAuthority())
	{
		return;
	}
	
	ANeonClientPredictedActorBase* PredictedActor = GetWorld()->SpawnActorDeferred<ANeonClientPredictedActorBase>(PredictedActorClass, SpawnTransform, GetOwner(),
	Cast<APawn>(GetOwner()), ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn);

	AGameStateBase* GameState = GetWorld()->GetGameState();

	if (!GameState)
	{
		UE_LOG(LogLyra, Error, TEXT("GameState Missing in PredictedActorSpawnComponent"));
		return;
	}
	
	if (!PredictedActor || !PredictedActor->CanSpawnAuthorizedActor())
	{
		// Spawn failed
		ClientNotifyPredictedActorRejected(ClientID);
		return;
	}
	
	FTransform ServerPredictedSpawnTransform;
	// Delay Time could be negative if the latency is 0, TODO
	float ClientDelayTime = FMath::Max(GameState->GetServerWorldTimeSeconds() - ClientSpawnTime, 0.005f);
	PredictedActor->GetPredictedTransform(SpawnTransform, ServerPredictedSpawnTransform, ClientDelayTime);

	// SpawnActor(PredictedActorClass, SpawnTransform, ClientID, FVector::ForwardVector, false, GameState->GetServerWorldTimeSeconds() - ClientSpawnTime);
	
	PredictedActor->SetIdentifier(ClientID);
	// Non predicted actor
	PredictedActor->SetIsPredictedCopy(false);
	// TODO: Actor data should be set with a struct
	
	PredictedActor->FinishSpawning(ServerPredictedSpawnTransform);
	PredictedActor->InitializeActorAfterSpawn(FVector::ForwardVector);
}

uint32 UPredictedActorSpawnComponent::GetPredictedActorID()
{
	// TODO Debug: for different client, what will happen?
	const uint32 NewID = NextPredictedActorID++;
	//PredictedActors.Add(FNeonPredictedActorInfo( { NewID }) );
	PredictedActorMap.Add(NewID, FNeonPredictedActorInfo( { NewID }));
	return NewID;
}

void UPredictedActorSpawnComponent::SetPredictedActor(uint32 ID, ANeonClientPredictedActorBase* PredictedActor)
{
	if (auto pInfo = PredictedActorMap.Find(ID))
	{
		check (!pInfo->PredictedActor.IsValid());
		pInfo->PredictedActor = PredictedActor;

		// If both are valid, link up
		if (pInfo->PredictedActor.IsValid() && pInfo->ReplicatedActor.IsValid())
		{
			pInfo->ReplicatedActor->LinkReplicatedWithPredicted(pInfo->PredictedActor.Get());
		}
	}
}

void UPredictedActorSpawnComponent::SetPredictedActorReplicatedActor(uint32 ID, ANeonClientPredictedActorBase* ReplicatedActor)
{
	if (auto pInfo = PredictedActorMap.Find(ID))
	{
		check (!pInfo->ReplicatedActor.IsValid());
		pInfo->ReplicatedActor = ReplicatedActor;

		// If both are valid, link up
		if (pInfo->PredictedActor.IsValid() && pInfo->ReplicatedActor.IsValid())
		{
			pInfo->ReplicatedActor->LinkReplicatedWithPredicted(pInfo->PredictedActor.Get());
		}
	}
}

void UPredictedActorSpawnComponent::DestroyPredictedActor(uint32 ID)
{
	if (auto FNeonPredictedActorInfo = PredictedActorMap.Find(ID))
	{
		// Destroy the predicted actor if it exists
		if (FNeonPredictedActorInfo->PredictedActor.IsValid())
		{
			FNeonPredictedActorInfo->PredictedActor.Get()->Destroy();
		}
	}
	// The PredictedActor's EndPlay will handle clear up
	// PredictedActorMap.Remove(ID);
}

void UPredictedActorSpawnComponent::ClientNotifyPredictedActorRejected_Implementation(uint32 ClientID)
{
	if(auto* pInfo = PredictedActorMap.Find(ClientID))
	{
		if (pInfo->PredictedActor.IsValid())
		{
			if (ANeonClientPredictedActorBase* ActorToDestroy = pInfo->PredictedActor.Get())
			{
				ActorToDestroy->Destroy();
				UE_LOG(LogLyra, Log, TEXT("Destroyed local predicted actor, ID=%d"), ClientID);
			}
		}
		
		PredictedActorMap.Remove(ClientID);
	}
	else
	{
		UE_LOG(LogLyra, Warning, TEXT("Predicted Actor ID %d not found when attempting client-side rejection cleanup"), ClientID);
	}
	
}
#pragma endregion
