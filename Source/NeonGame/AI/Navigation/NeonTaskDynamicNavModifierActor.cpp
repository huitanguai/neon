#include "NeonTaskDynamicNavModifierActor.h"

ANeonTaskDynamicNavModifierActor::ANeonTaskDynamicNavModifierActor()
{
	NeonTaskItemActorComponent = CreateDefaultSubobject<UNeonTaskItemActorComponent>(TEXT("NeonTaskItemActorComponent"));
}

int32 ANeonTaskDynamicNavModifierActor::GetActorLocationId() const
{
	return ActorId;
}

int64 ANeonTaskDynamicNavModifierActor::GetActorLocationInstanceId() const
{
	return NeonTaskItemActorComponent->GetActorLocationInstanceId();
}

void ANeonTaskDynamicNavModifierActor::SetLocationId(int32 NewLocationId)
{
	ActorId = NewLocationId;
}

bool ANeonTaskDynamicNavModifierActor::ResetLocationId(int32 NewLocationId)
{
	return NeonTaskItemActorComponent->ResetLocationId(NewLocationId);
}

FGuid ANeonTaskDynamicNavModifierActor::GetOuterLevelInstanceOwnerTaskActorGuid() const
{
	return NeonTaskItemActorComponent->GetOuterLevelInstanceOwnerTaskActorGuid();
}

ETaskItemState ANeonTaskDynamicNavModifierActor::GetTaskItemState() const
{
	return NeonTaskItemActorComponent->GetTaskItemState();
}

void ANeonTaskDynamicNavModifierActor::SetTaskItemState(ETaskItemState NewState)
{
	NeonTaskItemActorComponent->SetTaskItemState(NewState);
}

int32 ANeonTaskDynamicNavModifierActor::GetOwnerSpawnerActorId() const
{
	return NeonTaskItemActorComponent->GetOwnerSpawnerActorId();
}

void ANeonTaskDynamicNavModifierActor::SetOwnerSpawnerActorId(int32 NewID)
{
	NeonTaskItemActorComponent->SetOwnerSpawnerActorId(NewID);
}
