#include "NeonGameplayEventBase.h"

#include "Base/Components/NeonGameplayEventComponent.h"
#include "Engine/BlueprintGeneratedClass.h"
#include "Engine/Engine.h"
#include "Engine/NetDriver.h"
#include "Net/UnrealNetwork.h"
#include "Net/Core/PushModel/PushModel.h"

UNeonGameplayEventBase::UNeonGameplayEventBase()
{
}

void UNeonGameplayEventBase::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	UObject::GetLifetimeReplicatedProps(OutLifetimeProps);

	FDoRepLifetimeParams SharedParams;
	SharedParams.bIsPushBased = true;

	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, EventTag, SharedParams);
	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, TriggerActor, SharedParams);
	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, TriggerLocation, SharedParams);
	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, InstigatorActor, SharedParams);
	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, InstigatorLocation, SharedParams);
	
	if (const UBlueprintGeneratedClass* BPClass = Cast<UBlueprintGeneratedClass>(GetClass()))
	{
		BPClass->GetLifetimeBlueprintReplicationList(OutLifetimeProps);
	}
}

UWorld* UNeonGameplayEventBase::GetWorld() const
{
	if (HasAllFlags(RF_ClassDefaultObject))
	{
		return nullptr;
	}
	return GetOuter()->GetWorld();
}

bool UNeonGameplayEventBase::IsSupportedForNetworking() const
{
	return true;
}

int UNeonGameplayEventBase::GetFunctionCallspace(UFunction* Function, FFrame* Stack)
{
	if (HasAnyFlags(RF_ClassDefaultObject) || !IsSupportedForNetworking())
	{
		return GEngine->GetGlobalFunctionCallspace(Function, this, Stack);
	}
	check(GetOuter() != nullptr);
	return GetOuter()->GetFunctionCallspace(Function, Stack);
}

bool UNeonGameplayEventBase::CallRemoteFunction(UFunction* Function, void* Params, FOutParmRec* OutParams, FFrame* Stack)
{
	check(!HasAnyFlags(RF_ClassDefaultObject));

	AActor *Owner = GetOwningActor();
	if (UNetDriver *NetDriver = Owner->GetNetDriver())
	{
		NetDriver->ProcessRemoteFunction(Owner, Function, Params, OutParams, Stack, this);
		return true;
	}
	return false;
}

void UNeonGameplayEventBase::BeginDestroy()
{
	UObject::BeginDestroy();
}

AActor* UNeonGameplayEventBase::GetOwningActor() const
{
	return GetTypedOuter<AActor>();
}

bool UNeonGameplayEventBase::HasAuthority() const
{
	return GetOwningActor() ? GetOwningActor()->HasAuthority() : false;
}

void UNeonGameplayEventBase::MarkDirty() const
{
	MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, EventTag, this);
	MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, TriggerActor, this);
	MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, TriggerLocation, this);
	MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, InstigatorActor, this);
	MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, InstigatorLocation, this);
}

void UNeonGameplayEventBase::TickEvent(float DeltaTime)
{
	BP_TickEvent(DeltaTime);
}

FString UNeonGameplayEventBase::GetDebugString() const
{
	return FString::Printf(TEXT("Event(%s) Handle(%s)"), *EventTag.ToString(), *EventHandle.DebugGetDescription());
}

void UNeonGameplayEventBase::OnEventAddedOnClient()
{
	K2_OnEventAddedOnClient();
}

void UNeonGameplayEventBase::OnEventRemovedOnClient()
{
	K2_OnEventRemovedOnClient();
}
