// Copyright Epic Games, Inc. All Rights Reserved.


#include "NeonItemInteractBase.h"

#include "Engine/World.h"
#include "Engine/NetDriver.h"
#include "Net/UnrealNetwork.h"
#include "Item/ItemManagerSubsystem.h"


#include UE_INLINE_GENERATED_CPP_BY_NAME(NeonItemInteractBase)


// Sets default values
ANeonItemInteractBase::ANeonItemInteractBase()
{
}

// Called when the game starts or when spawned
void ANeonItemInteractBase::BeginPlay()
{
	Super::BeginPlay();
	ENetMode TNetMode = GetNetMode();
	if (TNetMode < ENetMode::NM_Client)
	{
		UItemManagerSubsystem* ItemManagerSubsystem = UItemManagerSubsystem::Get(this);
		if (IsValid(ItemManagerSubsystem))
		{
			ItemInstanceIndex = ItemManagerSubsystem->GeneratorInstanceIndex();
			ItemManagerSubsystem->AddItemInst(ItemInstanceIndex, this);
		}
	}
}

void ANeonItemInteractBase::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Super::EndPlay(EndPlayReason);
	UItemManagerSubsystem* ItemManagerSubsystem = UItemManagerSubsystem::Get(this);
	if (IsValid(ItemManagerSubsystem))
	{
		ItemManagerSubsystem->RemoveItemInst(ItemInstanceIndex);
	}
}


ECheckInteractResult ANeonItemInteractBase::CheckOverlap(AActor* OtherActor)
{
	return ECheckInteractResult::None;
}

void ANeonItemInteractBase::OnVisibleOverlapBegin(AActor* OtherActor)
{

}

void ANeonItemInteractBase::OnVisibleOverlapEnd(AActor* OtherActor)
{

}

bool ANeonItemInteractBase::OnInteractOverlapBegin(AActor* OtherActor)
{
	return false;
}

void ANeonItemInteractBase::OnInteractOverlapEnd(AActor* OtherActor)
{

}


void ANeonItemInteractBase::OnRep_ItemInstanceIndex()
{
	UItemManagerSubsystem* ItemManagerSubsystem = UItemManagerSubsystem::Get(this);
	if (!IsValid(ItemManagerSubsystem)) return;
	ItemManagerSubsystem->AddItemInst(ItemInstanceIndex, this);
}


void ANeonItemInteractBase::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ThisClass, ItemInstanceIndex);
}



float ANeonItemInteractBase::GetBorderSize()
{
	return 10.f;
}

float ANeonItemInteractBase::GetVisibleRadius()
{
	return 0.0f;
}

void ANeonItemInteractBase::GetAngleCosineValueRange(float Lowvalue, float Upvalue)
{
	Upvalue = 2.f;
	Lowvalue = -2.f;
}

UItemInteractDataBase* ANeonItemInteractBase::GetItemInteractData(int64 PlayerUID, int32 ConfigID)
{
	return nullptr;
}

int64 ANeonItemInteractBase::GetInstanceIndex()
{
	return int64(ItemInstanceIndex);
}
