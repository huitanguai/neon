// Fill out your copyright notice in the Description page of Project Settings.


#include "AI/Mass/NeonMassAICommon.h"

#include "NeonMassAIActorSpawnerSubsystem.h"

DEFINE_LOG_CATEGORY(LogNeonMassAI);

// void FNeonAIVisualizationParameters::ComputeCachedValues() const
// {
// 	CachedRepresentationActorManagement = RepresentationActorManagementClass.GetDefaultObject();
// 	if (!ensure(CachedRepresentationActorManagement))
// 	{
// 	CachedRepresentationActorManagement = UMassRepresentationActorManagement::StaticClass()->GetDefaultObject<UMassRepresentationActorManagement>();
// 	}
// }

namespace UE::NeonMassAI
{
TSubclassOf<UMassActorSpawnerSubsystem> DetermineActorSpawnerSubsystemClass(const UWorld& World)
{
	if (World.GetNetMode() == NM_Client)
	{
		return UNeonMassAIClientActorSpawnerSubsystem::StaticClass();
	}
	return UNeonMassAIServerActorSpawnerSubsystem::StaticClass();
}

UNeonMassAIServerActorSpawnerSubsystem* GetServerActorsSpawnerSubsystem(const UWorld& World)
{
	return Cast<UNeonMassAIServerActorSpawnerSubsystem>(World.GetSubsystemBase(UNeonMassAIServerActorSpawnerSubsystem::StaticClass()));
}

UNeonMassAIClientActorSpawnerSubsystem* GetClientActorsSpawnerSubsystem(const UWorld& World)
{
	return Cast<UNeonMassAIClientActorSpawnerSubsystem>(World.GetSubsystemBase(UNeonMassAIClientActorSpawnerSubsystem::StaticClass()));
}

UMassActorSpawnerSubsystem* GetActorSpawnerSubsystem(const UWorld& World)
{
	if (World.GetNetMode() == NM_Client)
	{
		return GetClientActorsSpawnerSubsystem(World);
	}
	return GetServerActorsSpawnerSubsystem(World);
}
}

bool UNeonMassAIBlueprintLibrary::IsValidEntityHandle(FMassEntityHandle Handle)
{
		return Handle.IsValid();
}

FString UNeonMassAIBlueprintLibrary::GetEntityHandleDebugString(FMassEntityHandle Handle)
{
	return Handle.DebugGetDescription();
}

bool UNeonMassAIBlueprintLibrary::IsEntityHandleEqual(const FMassEntityHandle& Handle1, const FMassEntityHandle& Handle2)
{
	return Handle1 == Handle2;
}
