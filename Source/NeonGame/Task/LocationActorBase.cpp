// Fill out your copyright notice in the Description page of Project Settings.

#include "Task/LocationActorBase.h"
#include "LocationActorSubsystem.h"
#include "Engine/World.h"

// Sets default values
ALocationActorBase::ALocationActorBase()
{
	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;
	LocationRegisterComponent = CreateDefaultSubobject<ULocationActorRegisterComponent>(
		TEXT("LocationRegisterComponent"));
}

int32 ALocationActorBase::GetActorLocationId() const
{
	return ActorId;
}

int64 ALocationActorBase::GetActorLocationInstanceId() const
{
	return LocationRegisterComponent->GetActorLocationInstanceId();
}

void ALocationActorBase::SetLocationId(int32 NewLocationId)
{
	ActorId = NewLocationId;
}

bool ALocationActorBase::ResetLocationId(int32 NewLocationId)
{
	return LocationRegisterComponent->ResetLocationId(NewLocationId);
}

// Called when the game starts or when spawned
void ALocationActorBase::BeginPlay()
{
	Super::BeginPlay();
}

void ALocationActorBase::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Super::EndPlay(EndPlayReason);
}

// Called every frame
void ALocationActorBase::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
}
