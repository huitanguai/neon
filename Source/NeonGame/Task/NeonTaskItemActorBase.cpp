#include "NeonTaskItemActorBase.h"
#include "GameplayMessageRuntime/Public/GameFramework/GameplayMessageSubsystem.h"
#include "StateTreeTypes.h"
#include "LevelInstance/LevelInstanceActor.h"
#include "NeonTaskLevelInstance.h"
#include "Net/UnrealNetwork.h"
#include "Tools/NeonBlueprintFunctionLibrary.h"

FGuid INeonTaskItemActorInterface::GetOuterLevelInstanceOwnerTaskActorGuid() const
{
	return FGuid();
}

ETaskItemState INeonTaskItemActorInterface::GetTaskItemState() const
{
	return ETaskItemState();
}

int32 INeonTaskItemActorInterface::GetOwnerSpawnerActorId() const
{
	return int32();
}

void INeonTaskItemActorInterface::SetOwnerSpawnerActorId(int32 NewID)
{
}

void INeonTaskItemActorInterface::SetTaskItemState(ETaskItemState NewState)
{
}

UNeonTaskItemActorComponent::UNeonTaskItemActorComponent()
{
	SetIsReplicatedByDefault(true);
}

void UNeonTaskItemActorComponent::BeginPlay()
{
	Super::BeginPlay();
	AActor* OwnerActor = GetOwner();
	if (!IsValid(OwnerActor))
	{
		return;
	}

	UGameplayMessageSubsystem& MessageSubsystem = UGameplayMessageSubsystem::Get(this);
	HandleList.Add(MessageSubsystem.RegisterOuterLevelInstanceListener(
			OwnerActor, FGameplayTag::RequestGameplayTag("Event.StateTree.Item.General.ChangeState"), this,
			&UNeonTaskItemActorComponent::ReceiveOnStateChanged)
	);

	FTaskMessageStruct InMsg;
	InMsg.TaskActorId = GetOuterLevelInstanceOwnerTaskActorGuid();
	InMsg.ItemActorId = GetLocationId();
	InMsg.NewState = GetTaskItemState();
	MessageSubsystem.BroadcastOuterLevelInstanceMessage(OwnerActor, FGameplayTag::RequestGameplayTag("Event.StateTree.Item.BeginPlay"), InMsg);
}

void UNeonTaskItemActorComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Super::EndPlay(EndPlayReason);
	UGameplayMessageSubsystem& MessageSubsystem = UGameplayMessageSubsystem::Get(this);
	for (auto It = HandleList.CreateIterator(); It; ++It)
	{
		MessageSubsystem.UnregisterOuterLevelInstanceListener(*It);
	}
}

FGuid UNeonTaskItemActorComponent::GetOuterLevelInstanceOwnerTaskActorGuid() const
{
	AActor* OwnerActor = GetOwner();
	if (!IsValid(OwnerActor))
	{
		return FGuid();
	}

	auto NeonTaskLevelInstance = Cast<ANeonTaskLevelInstance>(
		UNeonBlueprintFunctionLibrary::GetActorOuterLevelInstance(OwnerActor));
	if (!IsValid(NeonTaskLevelInstance))
	{
		UE_LOG(LogStateTree, Warning,
		       TEXT(
			       "UNeonTaskItemActorComponent::GetOuterLevelInstanceOwnerTaskActorGuid : if (!IsValid(NeonTaskLevelInstance))"
		       ));
		return FGuid();
	}

	return NeonTaskLevelInstance->GetTaskContextActorUniqueId();
}

ETaskItemState UNeonTaskItemActorComponent::GetTaskItemState() const
{
	return TaskItemState;
}

void UNeonTaskItemActorComponent::SetTaskItemState(ETaskItemState NewState)
{
	if (NewState == TaskItemState)
	{
		return;
	}

	TaskItemState = NewState;

	OnStateChanged();
}

int32 UNeonTaskItemActorComponent::GetOwnerSpawnerActorId() const
{
	return OwnerSpawnerActorId;
}

void UNeonTaskItemActorComponent::SetOwnerSpawnerActorId(int32 NewID)
{
	OwnerSpawnerActorId = NewID;
}

void UNeonTaskItemActorComponent::ReceiveOnStateChanged(FGameplayTag InTag, const FTaskItemChangeStateMsgStruct& InMsg)
{
	if (InMsg.TaskItemActorId != CachedActorId)
	{
		return;
	}

	SetTaskItemState(InMsg.NewState);
}

void UNeonTaskItemActorComponent::OnStateChanged()
{
	AActor* OwnerActor = GetOwner();
	if (!IsValid(OwnerActor))
	{
		return;
	}

	if (OwnerActor->GetClass()->ImplementsInterface(UNeonTaskItemActorInterface::StaticClass()))
	{
		if (const auto NeonTaskItemActor = Cast<INeonTaskItemActorInterface>(OwnerActor))
		{
			NeonTaskItemActor->OnStateChanged();
		}
	}

	UWorld* World = GetWorld();
	if (!World || World->bIsTearingDown)
	{
		return;
	}
	
	FTaskMessageStruct InMsg;
	InMsg.TaskActorId = GetOuterLevelInstanceOwnerTaskActorGuid();
	InMsg.ItemActorId = CachedActorId;
	InMsg.NewState = TaskItemState;

	UGameplayMessageSubsystem& MessageSubsystem = UGameplayMessageSubsystem::Get(this);
	MessageSubsystem.BroadcastOuterLevelInstanceMessage(
		OwnerActor, FGameplayTag::RequestGameplayTag("Event.StateTree.Item.OnStateChange"), InMsg);
}

void UNeonTaskItemActorComponent::GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(UNeonTaskItemActorComponent, TaskItemState);
	DOREPLIFETIME(UNeonTaskItemActorComponent, OwnerSpawnerActorId);
}

void UNeonTaskItemActorComponent::OnRep_TaskItemState()
{
	OnStateChanged();
}

ANeonTaskItemActorBase::ANeonTaskItemActorBase()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	NeonTaskItemActorComponent = CreateDefaultSubobject<UNeonTaskItemActorComponent>(
		TEXT("NeonTaskItemActorComponent"));
}

int32 ANeonTaskItemActorBase::GetActorLocationId() const
{
	return ActorId;
}

int64 ANeonTaskItemActorBase::GetActorLocationInstanceId() const
{
	return NeonTaskItemActorComponent->GetActorLocationInstanceId();
}

void ANeonTaskItemActorBase::SetLocationId(int32 NewLocationId)
{
	ActorId = NewLocationId;
}

bool ANeonTaskItemActorBase::ResetLocationId(int32 NewLocationId)
{
	return NeonTaskItemActorComponent->ResetLocationId(NewLocationId);
}

void ANeonTaskItemActorBase::BeginPlay()
{
	Super::BeginPlay();
}

FGuid ANeonTaskItemActorBase::GetOuterLevelInstanceOwnerTaskActorGuid() const
{
	return NeonTaskItemActorComponent->GetOuterLevelInstanceOwnerTaskActorGuid();
}

ETaskItemState ANeonTaskItemActorBase::GetTaskItemState() const
{
	return NeonTaskItemActorComponent->GetTaskItemState();
}

void ANeonTaskItemActorBase::SetTaskItemState(ETaskItemState NewState)
{
	NeonTaskItemActorComponent->SetTaskItemState(NewState);
}

int32 ANeonTaskItemActorBase::GetOwnerSpawnerActorId() const
{
	return NeonTaskItemActorComponent->GetOwnerSpawnerActorId();
}

void ANeonTaskItemActorBase::SetOwnerSpawnerActorId(int32 NewID)
{
	NeonTaskItemActorComponent->SetOwnerSpawnerActorId(NewID);
}