// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonAITerritorySubsystem.h"
#include "NeonAITerritoryActor.h"
#include "AI/NeonAILog.h"
#include "Tools/NeonLogSetting.h"

void UNeonAITerritorySubsystem::Deinitialize()
{
	Super::Deinitialize();
}

void UNeonAITerritorySubsystem::RegisterTerritoryActorToSubsystem(ANeonAITerritoryActor* TerritoryActor)
{
	if (!IsValid(TerritoryActor))
	{
		NEON_UE_LOG(this, LogNeonAIEnvironment, Warning, TEXT("TerritoryActor is invalid!"));
		return;
	}

	if (!TerritoryActor->TerritoryConfig.TerritoryID.IsValid())
	{
		NEON_UE_LOG(this, LogNeonAIEnvironment, Warning, TEXT("%s TerritoryID is invalid!"), *TerritoryActor->GetActorNameOrLabel());
		return;
	}

	if (TerritoryActorMap.Contains(TerritoryActor->TerritoryConfig.TerritoryID))
	{
		NEON_UE_LOG(this, LogNeonAIEnvironment, Log, TEXT("%s Duplicate ID or duplicate registration. TerritoryID = %s"), *TerritoryActor->GetActorNameOrLabel(), *TerritoryActor->TerritoryConfig.TerritoryID.ToString());
		return;
	}
	
	TerritoryActorMap.Add(TerritoryActor->TerritoryConfig.TerritoryID, TerritoryActor);
}

void UNeonAITerritorySubsystem::UnRegisterTerritoryActorToSubsystem(ANeonAITerritoryActor* TerritoryActor)
{
	if (!IsValid(TerritoryActor))
	{
		return;
	}
	
	TerritoryActorMap.Remove(TerritoryActor->TerritoryConfig.TerritoryID);
}

void UNeonAITerritorySubsystem::RegisterTerritoryAffiliatedActorToSubsystem(const FGameplayTag& TerritoryID, AActor* InActor)
{
	if (!IsValid(InActor))
	{
		NEON_UE_LOG(this, LogNeonAIEnvironment, Warning, TEXT("InActor is invalid!"));
		return;
	}

	if (!TerritoryID.IsValid())
	{
		NEON_UE_LOG(this, LogNeonAIEnvironment, Warning, TEXT("%s TerritoryID is invalid! "), *InActor->GetActorNameOrLabel());
		return;
	}
	
	FTerritoryAffiliatedActorData* ActorData = TerritoryAffiliatedActorDataMap.Find(TerritoryID);
	
	if (ActorData == nullptr)
	{
		TerritoryAffiliatedActorDataMap.FindOrAdd(TerritoryID).TerritoryAffiliatedActors.Add(InActor);
		return;
	}
	
	if (ActorData->TerritoryAffiliatedActors.Contains(InActor))
	{
		NEON_UE_LOG(this, LogNeonAIEnvironment, Log, TEXT("%s Duplicate ID or duplicate registration. TerritoryID = %s"), *InActor->GetActorNameOrLabel(), *TerritoryID.ToString());
		return;
	}
	
	ActorData->TerritoryAffiliatedActors.Add(InActor);
}

void UNeonAITerritorySubsystem::UnRegisterTerritoryAffiliatedActorToSubsystem(const FGameplayTag& TerritoryID, AActor* InActor)
{
	if (!IsValid(InActor))
	{
		NEON_UE_LOG(this, LogNeonAIEnvironment, Warning, TEXT("InActor is invalid!"));
		return;
	}

	if (!TerritoryID.IsValid())
	{
		NEON_UE_LOG(this, LogNeonAIEnvironment, Warning, TEXT("%s TerritoryID is invalid! "), *InActor->GetActorNameOrLabel());
		return;
	}
	
	FTerritoryAffiliatedActorData* ActorData = TerritoryAffiliatedActorDataMap.Find(TerritoryID);
	
	if (ActorData == nullptr)
	{
		return;
	}
	
	ActorData->TerritoryAffiliatedActors.Remove(InActor);
	
	if (ActorData->TerritoryAffiliatedActors.Num() == 0)
	{
		TerritoryAffiliatedActorDataMap.Remove(TerritoryID);
	}
}

TArray<AActor*> UNeonAITerritorySubsystem::GetTerritoryAffiliatedActors(const FGameplayTag& TerritoryID) const
{
	if (const FTerritoryAffiliatedActorData* ActorData = TerritoryAffiliatedActorDataMap.Find(TerritoryID))
	{
		return ActorData->TerritoryAffiliatedActors;
	}
	
	return TArray<AActor*>();
}

bool UNeonAITerritorySubsystem::InTerritory(const FGameplayTag& TerritoryID, AActor* TargetActor) const
{
	if (ANeonAITerritoryActor* AITerritoryActor = FindTerritoryActor(TerritoryID))
	{
		return AITerritoryActor->InTerritory(TargetActor);
	}

	return false;
}

bool UNeonAITerritorySubsystem::InLeashTerritory(const FGameplayTag& TerritoryID, AActor* TargetActor) const
{
	if (ANeonAITerritoryActor* AITerritoryActor = FindTerritoryActor(TerritoryID))
	{
		return AITerritoryActor->InLeashTerritory(TargetActor);
	}

	return false;
}

ANeonAITerritoryActor* UNeonAITerritorySubsystem::FindTerritoryActor(const FGameplayTag& TerritoryID) const
{
	if (const TObjectPtr<ANeonAITerritoryActor>* ActorPtr = TerritoryActorMap.Find(TerritoryID))
	{
		return ActorPtr->Get();
	}

	return nullptr;
}

FNeonAITerritoryConfig UNeonAITerritorySubsystem::FindTerritoryConfig(const FGameplayTag& TerritoryID) const
{
	if (const TObjectPtr<ANeonAITerritoryActor>* ActorPtr = TerritoryActorMap.Find(TerritoryID))
	{
		if (IsValid(ActorPtr->Get()))
		{
			return ActorPtr->Get()->TerritoryConfig;
		}
	}

	return FNeonAITerritoryConfig();
}

UNeonAITerritorySubsystem* UNeonAITerritorySubsystem::GetAITerritorySubsystem(const UObject* WorldObject)
{
	return UNeonAITerritorySubsystem::Get(WorldObject);
}

UNeonAITerritorySubsystem* UNeonAITerritorySubsystem::Get(const UObject* WorldObject)
{
	if (!IsValid(WorldObject))
	{
		return nullptr;
	}

	if (!IsValid(WorldObject->GetWorld()))
	{
		return nullptr;
	}
	
	return WorldObject->GetWorld()->GetSubsystem<UNeonAITerritorySubsystem>();
}
