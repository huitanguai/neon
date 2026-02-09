// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonAISpawnPatrolPartyActor.h"

#include "Kismet/GameplayStatics.h"
#include "EngineUtils.h"
#include "GameFramework/GameModeBase.h"
#include "AI/Spawn/POI/NeonAISpawnPOIActor.h"
#include "AI/Character/NeonAICharacter.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "GameModes/LyraWorldSettings.h"
#include "Kismet/GameplayStatics.h"
#include "NavMesh/RecastNavMesh.h"
#include "NavigationSystem.h"
#include "NavFilters/NavigationQueryFilter.h"
#include "DrawDebugHelpers.h"
#include "AI/NeonAILog.h"
#include "Components/BillboardComponent.h"
#include "GameFramework/PawnMovementComponent.h"
#include "Engine/Texture2D.h"
#include "UObject/ConstructorHelpers.h"
#include "AI/Spawn/NeonAISpawnFeedComponent.h"
#include "TimerManager.h"


ANeonAISpawnPatrolPartyActor::ANeonAISpawnPatrolPartyActor()
{
	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;
	//bReplicates = true;
}

void ANeonAISpawnPatrolPartyActor::BeginPlay()
{
	Super::BeginPlay();

}

void ANeonAISpawnPatrolPartyActor::PostLoad()
{
	Super::PostLoad();
#if WITH_EDITOR
	if (!IsRunningCommandlet())
	{
	}
#endif //WITH_EDITOR
}

void ANeonAISpawnPatrolPartyActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
}

void ANeonAISpawnPatrolPartyActor::SetPause_Implementation(bool bPause)
{
	//this->bIsPause = bPause;
}


int32 ANeonAISpawnPatrolPartyActor::GetModifierPlayerCount(int32 ModifierCount)
{
	UWorld* World = GetWorld();
	if (World)
	{
		if (AGameModeBase* LocalGameMode = World->GetAuthGameMode())
		{
			return FMath::Min(ModifierCount, LocalGameMode->GetNumPlayers())/* - 1*/;
		}
	}
	return 1;
	//return INDEX_NONE;
}

TArray<AActor*> ANeonAISpawnPatrolPartyActor::GetInvailPlayers() const
{
	TArray<AActor*> LocalInvailPlayer;
	UWorld* World = GetWorld();
	if (World)
	{
		for (auto It = World->GetPlayerControllerIterator(); It; It++)
		{
			APlayerController* LocalController = It->Get();
			APawn* LocalCharacter = LocalController ? LocalController->GetPawn() : nullptr;
			if (LocalCharacter)
			{
				LocalInvailPlayer.Add(LocalCharacter);
			}
		}
	}
	return LocalInvailPlayer;
}

TArray<FArrayActor> ANeonAISpawnPatrolPartyActor::GroupActorsByDistance(const TArray<AActor*>& Actors, float MaxDistance)
{
	TArray<FArrayActor> Groups;
	const float MaxDistanceSquared = MaxDistance * MaxDistance;

	for (AActor* Actor : Actors)
	{
		bool bAdded = false;
		const FVector ActorLocation = Actor->GetActorLocation();

		// 检查现有组
		for (FArrayActor& Group : Groups)
		{
			for (AActor* GroupMember : Group.Actors)
			{
				if (FVector::DistSquared(ActorLocation, GroupMember->GetActorLocation()) <= MaxDistanceSquared)
				{
					Group.Actors.Add(Actor);
					bAdded = true;
					break;
				}
			}
			if (bAdded) 
			{
				break;
			}
		}

		// 新建组
		if (!bAdded)
		{
			FArrayActor NewGroup;
			NewGroup.Actors.Add(Actor);
			Groups.Add(NewGroup);
		}
	}

	return Groups;
}
