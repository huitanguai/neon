// Fill out your copyright notice in the Description page of Project Settings.


#include "Task/TaskAIItemBase.h"
#include "GameplayMessageRuntime/Public/GameFramework/GameplayMessageSubsystem.h"
#include "StateTreeTypes.h"
#include "LevelInstance/LevelInstanceActor.h"
#include "NeonTaskLevelInstance.h"
#include "Net/UnrealNetwork.h"
#include "Tools/NeonBlueprintFunctionLibrary.h"


ATaskAIItemBase::ATaskAIItemBase()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	NeonTaskItemActorComponent = CreateDefaultSubobject<UNeonTaskItemActorComponent>(
		TEXT("NeonTaskItemActorComponent"));
}

int32 ATaskAIItemBase::GetActorLocationId() const
{
	return ActorId;
}

int64 ATaskAIItemBase::GetActorLocationInstanceId() const
{
	return NeonTaskItemActorComponent->GetActorLocationInstanceId();
}

void ATaskAIItemBase::SetLocationId(int32 NewLocationId)
{
	ActorId = NewLocationId;
}

bool ATaskAIItemBase::ResetLocationId(int32 NewLocationId)
{
	return NeonTaskItemActorComponent->ResetLocationId(NewLocationId);
}

void ATaskAIItemBase::BeginPlay()
{
	Super::BeginPlay();
}

FGuid ATaskAIItemBase::GetOuterLevelInstanceOwnerTaskActorGuid() const
{
	return NeonTaskItemActorComponent->GetOuterLevelInstanceOwnerTaskActorGuid();
}

ETaskItemState ATaskAIItemBase::GetTaskItemState() const
{
	return NeonTaskItemActorComponent->GetTaskItemState();
}

void ATaskAIItemBase::SetTaskItemState(ETaskItemState NewState)
{
	NeonTaskItemActorComponent->SetTaskItemState(NewState);
}

int32 ATaskAIItemBase::GetOwnerSpawnerActorId() const
{
	return NeonTaskItemActorComponent->GetOwnerSpawnerActorId();
}

void ATaskAIItemBase::SetOwnerSpawnerActorId(int32 NewID)
{
	NeonTaskItemActorComponent->SetOwnerSpawnerActorId(NewID);
}

FNeonDamageResult ATaskAIItemBase::ReceiveDamage(const FNeonDamageContext& DamageContext)
{
	FNeonDamageResult Result = OnReceiveDamage(DamageContext);
	return Result;
}

void ATaskAIItemBase::SetTeamId(const FGenericTeamId& NewTeamID)
{
	this->SetGenericTeamId(NewTeamID);
}

FGenericTeamId ATaskAIItemBase::GetTeamId()
{
	return this->GetGenericTeamId();
}

bool ATaskAIItemBase::IsAlive() const
{
	return IsActorAlive();
}




