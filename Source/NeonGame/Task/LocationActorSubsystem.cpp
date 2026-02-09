#include "LocationActorSubsystem.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Net/UnrealNetwork.h"
#include "Tools/NeonBlueprintFunctionLibrary.h"

int64 ILocationActorIdInterface::GetActorLocationInstanceId() const
{
	return int64();
}

void ILocationActorIdInterface::SetLocationId(int32 NewLocationId)
{
}

bool ILocationActorIdInterface::ResetLocationId(int32 NewLocationId)
{
	return false;
}


void ULocationActorRegisterComponent::BeginPlay()
{
	Super::BeginPlay();

	AActor* OwnerActor = GetOwner();
	if (!IsValid(OwnerActor))
	{
		return;
	}
	ULocationActorSubsystem* Subsystem = GetWorld()->GetSubsystem<ULocationActorSubsystem>();
	// 判断 Owner 是否实现接口
	ENetMode TNetMode = GetNetMode();
	if (TNetMode < ENetMode::NM_Client)
	{
		if (OwnerActor->GetClass()->ImplementsInterface(ULocationActorIdInterface::StaticClass()))
		{
			if (const auto LocationActor = Cast<ILocationActorIdInterface>(OwnerActor))
			{
				CachedActorId = LocationActor->GetActorLocationId();
			}
		}


		if (IsValid(Subsystem))
		{
			Subsystem->RegisterLocationActor(CachedActorId, OwnerActor);
		}
	}
	if (!UNeonBlueprintFunctionLibrary::IsDedicatedServerOrStandalone(this))
	{
		return;
	}
	if (IsValid(Subsystem))
	{
		ActorInstanceId = Subsystem->GenerateUniqueRepID();
	}
}

void ULocationActorRegisterComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Super::EndPlay(EndPlayReason);

	AActor* OwnerActor = GetOwner();
	if (!IsValid(OwnerActor))
	{
		return;
	}

	if (CachedActorId != 0 && OwnerActor)
	{
		if (ULocationActorSubsystem* Subsystem = GetWorld()->GetSubsystem<ULocationActorSubsystem>())
		{
			Subsystem->UnregisterLocationActor(CachedActorId, OwnerActor);
		}
	}
}

int32 ULocationActorRegisterComponent::GetLocationId() const
{
	return CachedActorId;
}

int64 ULocationActorRegisterComponent::GetActorLocationInstanceId() const
{
	return ActorInstanceId;
}

bool ULocationActorRegisterComponent::ResetLocationId(int32 NewLocationId)
{
	AActor* OwnerActor = GetOwner();
	if (!IsValid(OwnerActor))
	{
		return false;
	}

	if (NewLocationId != CachedActorId)
	{
		CachedActorId = NewLocationId;
	}

	if (OwnerActor->GetClass()->ImplementsInterface(ULocationActorIdInterface::StaticClass()))
	{
		if (const auto LocationActor = Cast<ILocationActorIdInterface>(OwnerActor))
		{
			LocationActor->SetLocationId(CachedActorId);
		}
	}

	if (ULocationActorSubsystem* Subsystem = GetWorld()->GetSubsystem<ULocationActorSubsystem>())
	{
		return Subsystem->ReregisterLocationActor(CachedActorId, OwnerActor);
	}

	return false;
}

void ULocationActorRegisterComponent::OnRep_CachedActorId()
{
	AActor* OwnerActor = GetOwner();
	if (!IsValid(OwnerActor))
	{
		return;
	}

	if (OwnerActor->GetClass()->ImplementsInterface(ULocationActorIdInterface::StaticClass()))
	{
		if (const auto LocationActor = Cast<ILocationActorIdInterface>(OwnerActor))
		{
			ULocationActorSubsystem* Subsystem = GetWorld()->GetSubsystem<ULocationActorSubsystem>();
			if (CachedActorId != LocationActor->GetActorLocationId())
			{
				LocationActor->SetLocationId(CachedActorId);
			}

			Subsystem->ReregisterLocationActor(CachedActorId, OwnerActor);
		}
	}
}

void ULocationActorRegisterComponent::GetLifetimeReplicatedProps(
	TArray<class FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ULocationActorRegisterComponent, CachedActorId);
	DOREPLIFETIME(ULocationActorRegisterComponent, ActorInstanceId);
}

ULocationActorSubsystem::ULocationActorSubsystem()
{
}

void ULocationActorSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
}

void ULocationActorSubsystem::Deinitialize()
{
	MultiLocationActorMap.Empty();
	Super::Deinitialize();
}

bool ULocationActorSubsystem::RegisterLocationActor(int32 ActorId, AActor* LocationActor)
{
	if (!IsValid(LocationActor))
	{
		return false;
	}

	MultiLocationActorMap.EmplaceUnique(ActorId, LocationActor);
	ActorToLocationId.Add(LocationActor, ActorId);

	return true;
}

bool ULocationActorSubsystem::UnregisterLocationActor(int32 ActorId, AActor* LocationActor)
{
	if (!IsValid(LocationActor))
	{
		return false;
	}

	if (!MultiLocationActorMap.Contains(ActorId))
	{
		return false;
	}

	ActorToLocationId.Remove(LocationActor);
	return MultiLocationActorMap.RemoveSingle(ActorId, LocationActor) > 0;
}

int32 ULocationActorSubsystem::GenerateUniqueRepID()
{
	return ++ReplicationID;
}

int32 ULocationActorSubsystem::GetActorLocationId(AActor* LocationActor)
{
	if (!IsValid(LocationActor))
	{
		return -1;
	}
	
	if (ActorToLocationId.Contains(LocationActor))
	{
		return ActorToLocationId[LocationActor];
	}
	
	if (LocationActor->GetClass()->ImplementsInterface(ULocationActorIdInterface::StaticClass()))
	{
		if (const auto CurLocationActor = Cast<ILocationActorIdInterface>(LocationActor))
		{
			return CurLocationActor->GetActorLocationId();
		}
	}

	return -1;
}

TArray<AActor*> ULocationActorSubsystem::GetLocationActorsByActorId(int32 ActorId, UClass* FilterClass)
{
	TArray<AActor*> LocationActors;
	TArray<TWeakObjectPtr<AActor>> TempActors;

	MultiLocationActorMap.MultiFind(ActorId, TempActors);
	LocationActors.Reserve(TempActors.Num());

	for (const TWeakObjectPtr<AActor>& WeakActor : TempActors)
	{
		if (!WeakActor.IsValid())
		{
			continue;
		}

		AActor* Actor = WeakActor.Get();

		if (IsValid(FilterClass) && Actor->IsA(FilterClass))
		{
			continue;
		}

		LocationActors.Add(Actor);
	}

	return LocationActors;
}

bool ULocationActorSubsystem::ReregisterLocationActor(int32 ActorId, AActor* LocationActor)
{
	UnregisterLocationActor(ActorId, LocationActor);

	return RegisterLocationActor(ActorId, LocationActor);
}