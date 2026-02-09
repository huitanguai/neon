// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonTaskDestroyableActorBase.h"

#include "Components/PrimitiveComponent.h"

ANeonTaskDestroyableActorBase::ANeonTaskDestroyableActorBase()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	NeonTaskItemActorComponent = CreateDefaultSubobject<UNeonTaskItemActorComponent>(
		TEXT("NeonTaskItemActorComponent"));
}

int32 ANeonTaskDestroyableActorBase::GetActorLocationId() const
{
	return ActorId;
}

int64 ANeonTaskDestroyableActorBase::GetActorLocationInstanceId() const
{
	return NeonTaskItemActorComponent->GetActorLocationInstanceId();
}

void ANeonTaskDestroyableActorBase::SetLocationId(int32 NewLocationId)
{
	ActorId = NewLocationId;
}

bool ANeonTaskDestroyableActorBase::ResetLocationId(int32 NewLocationId)
{
	return NeonTaskItemActorComponent->ResetLocationId(NewLocationId);
}

FGuid ANeonTaskDestroyableActorBase::GetOuterLevelInstanceOwnerTaskActorGuid() const
{
	return INeonTaskItemActorInterface::GetOuterLevelInstanceOwnerTaskActorGuid();
}

ETaskItemState ANeonTaskDestroyableActorBase::GetTaskItemState() const
{
	return INeonTaskItemActorInterface::GetTaskItemState();
}

void ANeonTaskDestroyableActorBase::SetTaskItemState(ETaskItemState NewState)
{
	INeonTaskItemActorInterface::SetTaskItemState(NewState);
}

int32 ANeonTaskDestroyableActorBase::GetOwnerSpawnerActorId() const
{
	return INeonTaskItemActorInterface::GetOwnerSpawnerActorId();
}

void ANeonTaskDestroyableActorBase::SetOwnerSpawnerActorId(int32 NewID)
{
	INeonTaskItemActorInterface::SetOwnerSpawnerActorId(NewID);
}

void ANeonTaskDestroyableActorBase::BeginPlay()
{
	Super::BeginPlay();
	if (bUseMeshCollision)
	{
		PrimitiveComponent->SetCollisionProfileName(TEXT("NoCollision"));
	}
}


