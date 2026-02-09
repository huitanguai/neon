// Fill out your copyright notice in the Description page of Project Settings.


#include "OtherActors/WPStreamingSourceActor.h"
#include "Components/WorldPartitionStreamingSourceComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"
#include "TimerManager.h"

// Sets default values
AWPStreamingSourceActor::AWPStreamingSourceActor()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	bOnlyRelevantToOwner = true;
	PrimaryActorTick.bCanEverTick = true;
	bAlwaysRelevant = true;
	bReplicates = true;
	USceneComponent* SceneRootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	AddOwnedComponent(SceneRootComponent);
	SetRootComponent(SceneRootComponent);
	WPStreamingSourceComponent = CreateDefaultSubobject<UWorldPartitionStreamingSourceComponent>(TEXT("WorldPartitionStreamingSource"));

}

void AWPStreamingSourceActor::SetIsBlockLoading(bool IsBlock)
{
	bBlock = IsBlock;
}

// Called when the game starts or when spawned
void AWPStreamingSourceActor::BeginPlay()
{
	Super::BeginPlay();
	if (GetWorld())
	{
		// If running as a dedicated server, disable tick, clients/standalone keep tick enabled.
		if (GetWorld()->IsNetMode(NM_DedicatedServer))
		{
			SetActorTickEnabled(false);
		}
		else
		{
			if (bBlock)
			{
				SetActorTickEnabled(false);
				GetWorld()->GetTimerManager().SetTimerForNextTick(this, &ThisClass::BlockLoadLevel);
				UE_LOG(LogTemp, Warning, TEXT("AWPStreamingSourceActor::BeginPlay Block WP Stream Start at Location %s"), *GetActorLocation().ToString());
			}
			else
			{
				SetActorTickEnabled(true);
				UE_LOG(LogTemp, Warning, TEXT("AWPStreamingSourceActor::BeginPlay WP Stream Start at Location %s"), *GetActorLocation().ToString());
			}
		}
	}	
}

void AWPStreamingSourceActor::BlockLoadLevel()
{
	GetWorld()->BlockTillLevelStreamingCompleted();
	OnStreamLoadCompolete();
}

void AWPStreamingSourceActor::ServerStreamingComplete_Implementation()
{
	OnWPStreamingComplete.Broadcast(GetActorLocation());
	SetLifeSpan(3.0f);
	UE_LOG(LogTemp, Warning, TEXT("AWPStreamingSourceActor::ServerStreamingComplete_Implementation WP Stream End"));

}

// Called every frame
void AWPStreamingSourceActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (WPStreamingSourceComponent->IsStreamingCompleted())
	{
		OnStreamLoadCompolete();
	}
}

void AWPStreamingSourceActor::OnStreamLoadCompolete()
{
	if (!HasAuthority())
	{
		ServerStreamingComplete();
	}
	else
	{
		OnWPStreamingComplete.Broadcast(GetActorLocation());
		SetLifeSpan(3.0f);
	}
	SetActorTickEnabled(false);
}

