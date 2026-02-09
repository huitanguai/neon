// Fill out your copyright notice in the Description page of Project Settings.


#include "Task/TaskCannonBase.h"
#include "GameplayMessageRuntime/Public/GameFramework/GameplayMessageSubsystem.h"
#include "StateTreeTypes.h"
#include "LevelInstance/LevelInstanceActor.h"
#include "NeonTaskLevelInstance.h"
#include "Net/UnrealNetwork.h"
#include "Tools/NeonBlueprintFunctionLibrary.h"


ATaskCannonBase::ATaskCannonBase()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	NeonTaskItemActorComponent = CreateDefaultSubobject<UNeonTaskItemActorComponent>(
		TEXT("NeonTaskItemActorComponent"));
}

int32 ATaskCannonBase::GetActorLocationId() const
{
	return ActorId;
}

int64 ATaskCannonBase::GetActorLocationInstanceId() const
{
	return NeonTaskItemActorComponent->GetActorLocationInstanceId();
}

void ATaskCannonBase::SetLocationId(int32 NewLocationId)
{
	ActorId = NewLocationId;
}

bool ATaskCannonBase::ResetLocationId(int32 NewLocationId)
{
	return NeonTaskItemActorComponent->ResetLocationId(NewLocationId);
}

void ATaskCannonBase::BeginPlay()
{
	Super::BeginPlay();
}

FGuid ATaskCannonBase::GetOuterLevelInstanceOwnerTaskActorGuid() const
{
	return NeonTaskItemActorComponent->GetOuterLevelInstanceOwnerTaskActorGuid();
}

ETaskItemState ATaskCannonBase::GetTaskItemState() const
{
	return NeonTaskItemActorComponent->GetTaskItemState();
}

void ATaskCannonBase::SetTaskItemState(ETaskItemState NewState)
{
	NeonTaskItemActorComponent->SetTaskItemState(NewState);
}

int32 ATaskCannonBase::GetOwnerSpawnerActorId() const
{
	return NeonTaskItemActorComponent->GetOwnerSpawnerActorId();
}

void ATaskCannonBase::SetOwnerSpawnerActorId(int32 NewID)
{
	NeonTaskItemActorComponent->SetOwnerSpawnerActorId(NewID);
}