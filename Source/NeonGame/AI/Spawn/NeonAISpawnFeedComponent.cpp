// Fill out your copyright notice in the Description page of Project Settings.


#include "AI/Spawn/NeonAISpawnFeedComponent.h"

#include "Engine/World.h"
#include "Net/UnrealNetwork.h"

// Sets default values for this component's properties
UNeonAISpawnFeedComponent::UNeonAISpawnFeedComponent()
{
	// Set this component to be initialized when the game starts, and to be ticked every frame.  You can turn these features
	// off to improve performance if you don't need them.
	PrimaryComponentTick.bCanEverTick = true;

	SetIsReplicatedByDefault(true);
	// ...
}


// Called when the game starts
void UNeonAISpawnFeedComponent::BeginPlay()
{
	Super::BeginPlay();


	//auto LocalWorld = GetWorld();
	//if (LocalWorld)
	//{
	//	UpdateFeedingCapacity = LocalWorld->GetTimeSeconds();
	//}

	// ...
}

void UNeonAISpawnFeedComponent::SetKeepFeeding(bool bIsKeepFeedingNew)
{
	if (IsNetSimulating())
	{
		return;
	}
	const bool bKeepFeedingEqual = bIsKeepFeeding != bIsKeepFeedingNew;
	bIsKeepFeeding = bIsKeepFeedingNew;

	// 非专用服务器就调用
	if (!IsNetMode(ENetMode::NM_DedicatedServer))
	{
		if (bKeepFeedingEqual)
		{
			OnRep_RepNotifyKeepFeedingChange();
		}
	}
}


// Called every frame
void UNeonAISpawnFeedComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	// ...
	if (FeedingCapacity > 0)
	{
		FeedingCapacity -= DeltaTime;
		if (FeedingCapacity < 0)
		{
			FeedingCapacity = 0;
		}
	}
	SetKeepFeeding(FeedingCapacity > 0);
}

void UNeonAISpawnFeedComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UNeonAISpawnFeedComponent, bIsKeepFeeding); // 同步变量
}

void UNeonAISpawnFeedComponent::DoUpdateFeedingCapacity()
{
	if (IsNetSimulating())
	{
		return;
	}
	auto LocalWorld = GetWorld();
	if (LocalWorld)
	{
		if(bUseIntervalCheck)
		{
			double TimeSeconds = LocalWorld->GetTimeSeconds();
			float LocalInterval = (float)(TimeSeconds - UpdateFeedingCapacity);
			if (LocalInterval >= UpdateFeedingCapacityInterval)
			{
				UpdateFeedingCapacity = TimeSeconds;

				FeedingCapacity += LocalInterval;
				if (FeedingCapacity > KeepFeedingCapacity)
				{
					FeedingCapacity = KeepFeedingCapacity;
				}
				SetKeepFeeding(FeedingCapacity > 0);
			}
		}
		else
		{
			FeedingCapacity = KeepFeedingCapacity;
			SetKeepFeeding(FeedingCapacity > 0);
		}
	}
	else
	{
		//打一系列log出来
	}
}



void UNeonAISpawnFeedComponent::OnRep_RepNotifyKeepFeedingChange()
{
	OnKeepFeedingChangeEvent.Broadcast(this->GetOwner(), bIsKeepFeeding);
}

#if WITH_EDITOR

void UNeonAISpawnFeedComponent::CheckAssets(bool IsPostLoad)
{
	KeepFeedingCapacity = FMath::Max(KeepFeedingCapacity, UpdateFeedingCapacityInterval);
}

void UNeonAISpawnFeedComponent::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	CheckAssets();
}

#endif //WITH_EDITOR
