#include "NeonGameplayEventComponent.h"

#include "LyraLogChannels.h"
#include "TimerManager.h"
#include "Base/Events/NeonGameplayEventBase.h"
#include "Engine/Engine.h"
#include "Kismet/GameplayStatics.h"
#include "Net/UnrealNetwork.h"
#include "Particles/ParticleSystemComponent.h"
#include "UObject/Package.h"
#include "Tools/NeonBlueprintFunctionLibrary.h"
#include "Tools/NeonLogSetting.h"

void FNeonGameplayEventArray::PreReplicatedRemove(const TArrayView<int32> RemovedIndices, int32 FinalSize)
{
	for (const int32 Index : RemovedIndices)
	{
		FNeonGameplayEventEntry& Entry = Entries[Index];
		if (IsValid(Entry.EventObject) && IsValid(OwnerComponent))
		{
			OwnerComponent->OnGameplayEventObjectRemove(Entry.EventObject);
			Entry.EventObject->OnEventRemovedOnClient();
		}
	}
}

void FNeonGameplayEventArray::PostReplicatedAdd(const TArrayView<int32>& AddedIndices, int32 FinalSize)
{
	for (const int32 Index : AddedIndices)
	{
		FNeonGameplayEventEntry& Entry = Entries[Index];
		if (IsValid(Entry.EventObject) && IsValid(OwnerComponent))
		{
			Entry.EventObject->OnEventAddedOnClient();
			OwnerComponent->OnGameplayEventObjectAdd(Entry.EventObject);
		}
	}
}

void FNeonGameplayEventArray::PostReplicatedChange(const TArrayView<int32>& ChangedIndices, int32 FinalSize)
{
}

UNeonGameplayEventComponent::UNeonGameplayEventComponent(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	SetIsReplicatedByDefault(true);
	GameplayEventArray.OwnerComponent = this;
	PrimaryComponentTick.bCanEverTick = true;
}

UNeonGameplayEventComponent* UNeonGameplayEventComponent::GetNeonGameplayEventComponent(
	const UObject* WorldContextObject)
{
	if (const auto& GameState = UGameplayStatics::GetGameState(WorldContextObject))
	{
		return GameState->FindComponentByClass<UNeonGameplayEventComponent>();
	}
	return nullptr;
}

void UNeonGameplayEventComponent::BeginPlay()
{
	Super::BeginPlay();
}

void UNeonGameplayEventComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Super::EndPlay(EndPlayReason);

	TArray<FNeonGameplayEventHandle> FXHandles;
	EventFXMap.GetKeys(FXHandles);
	for (const FNeonGameplayEventHandle& Handle : FXHandles)
	{
		ClearEventFX(Handle);
	}

	GameplayEventMap.Empty();
	GameplayEventArray.Entries.Empty();
}

void UNeonGameplayEventComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ThisClass, GameplayEventArray);
}

void UNeonGameplayEventComponent::TickComponent(float DeltaTime, enum ELevelTick TickType,
	FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	for (FNeonGameplayEventEntry& Entry : GameplayEventArray.Entries)
	{
		if (IsValid(Entry.EventObject))
		{
			Entry.EventObject->TickEvent(DeltaTime);
		}
	}
}

UNeonGameplayEventBase* UNeonGameplayEventComponent::GetGameplayEvent(FNeonGameplayEventHandle Handle) const
{
	if (Handle.IsValid())
	{
		return GameplayEventMap.FindRef(Handle);
	}
	return nullptr;
}

UNeonGameplayEventBase* UNeonGameplayEventComponent::CreateGameplayEvent(TSubclassOf<UNeonGameplayEventBase> EventClass)
{
	if (IsValid(EventClass) && HasAuthority())
	{
		UNeonGameplayEventBase* NewEvent = NewObject<UNeonGameplayEventBase>(this, EventClass, NAME_None, RF_Transient);
		// AddGameplayEvent(NewEvent); // 如果直接添加的话 后续修改完需要手动刷新一次FastArray，置脏
		return NewEvent;
	}

	return nullptr;
}

bool UNeonGameplayEventComponent::DestroyGameplayEvent(UNeonGameplayEventBase* GameplayEvent)
{
	if (IsValid(GameplayEvent) && HasAuthority())
	{
		if (RemoveGameplayEvent(GameplayEvent))
		{
			if (GameplayEvent->GetOuter() == this)
			{
				GameplayEvent->MarkAsGarbage();
				GameplayEvent->ConditionalBeginDestroy();
				NEON_UE_LOG(this, LogNeonBase, Log, TEXT("%s-%s succeed"), *FString(__FUNCTION__), *GetNameSafe(GameplayEvent));
			}
			else
			{
				NEON_UE_LOG(this, LogNeonBase, Log, TEXT("%s-%s failed, not owned by %s owned by %s"), *FString(__FUNCTION__), *GetNameSafe(GameplayEvent), *GetNameSafe(this), *GetNameSafe(GameplayEvent->GetOuter()));
			}
			return true;
		}
	}
	return false;
}

bool UNeonGameplayEventComponent::DelayDestroyGameplayEvent(UNeonGameplayEventBase* GameplayEvent, float DelayTime)
{
	if (!HasAuthority())
	{
		return false;
	}
	
	if (!IsValid(GameplayEvent))
	{
		return false;
	}

	if (DelayTime <= 0.f)
	{
		return DestroyGameplayEvent(GameplayEvent);
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return false;
	}

	FTimerHandle TmpTimerHandle;
	World->GetTimerManager().SetTimer(TmpTimerHandle, [EventPtr = GameplayEvent, this]()
	{
		if (IsValid(EventPtr))
		{
			DestroyGameplayEvent(EventPtr);
		}
	}, DelayTime, false);
	
	NEON_UE_LOG(this, LogNeonBase, Log, TEXT("%s-%s-%.2f"), *FString(__FUNCTION__), *GetNameSafe(GameplayEvent), DelayTime);
	return true;
}

bool UNeonGameplayEventComponent::AddGameplayEvent(UNeonGameplayEventBase* GameplayEvent)
{
	if (GameplayEvent && HasAuthority())
	{
		if (GameplayEvent->HasRegistered())
		{
			UE_LOG(LogTemp, Error, TEXT("GameplayEvent already registered: %s"), *GetNameSafe(GameplayEvent));
			return false;
		}
		
		int32 Index = GameplayEventArray.Entries.IndexOfByPredicate([&GameplayEvent](const FNeonGameplayEventEntry& Entry)
		{
			return Entry.EventObject == GameplayEvent;
		});
		
		if (!GameplayEventArray.Entries.IsValidIndex(Index))
		{
			AddReplicatedSubObject(GameplayEvent);
			FNeonGameplayEventEntry NewEntry;
			NewEntry.EventObject = GameplayEvent;
			GameplayEventArray.Entries.Add(NewEntry);
			GameplayEventArray.MarkArrayDirty();

			FNeonGameplayEventHandle NewHandle = GenerateNewHandle();
			GameplayEventMap.Add(NewHandle, GameplayEvent);
			GameplayEvent->SetEventHandle(NewHandle);
			Activate();
			return true;;
		}
	}
	return false;
}

bool UNeonGameplayEventComponent::RemoveGameplayEvent(UNeonGameplayEventBase* GameplayEvent)
{
	if (IsValid(GameplayEvent) && HasAuthority())
	{
		if (!GameplayEvent->HasRegistered())
		{
			UE_LOG(LogTemp, Error, TEXT("GameplayEvent not registered: %s"), *GetNameSafe(GameplayEvent));
			return false;
		}
		int32 Index = GameplayEventArray.Entries.IndexOfByPredicate([&GameplayEvent](const FNeonGameplayEventEntry& Entry)
		{
			return Entry.EventObject == GameplayEvent;
		});

		if (GameplayEventArray.Entries.IsValidIndex(Index))
		{
			RemoveReplicatedSubObject(GameplayEvent);
			GameplayEventArray.Entries.RemoveAt(Index);
			GameplayEventArray.MarkArrayDirty();
			GameplayEventMap.Remove(GameplayEvent->GetEventHandle());
			GameplayEvent->SetEventHandle(FNeonGameplayEventHandle());
			if (GameplayEventMap.IsEmpty())
			{
				Deactivate();
			}
			return true;
		}
	}
	return false;
}

void UNeonGameplayEventComponent::OnGameplayEventObjectAdd(UNeonGameplayEventBase* GameplayEvent)
{
	UE_LOG(LogTemp, Log, TEXT("OnGameplayEventObjectAdd: %s"), *GetNameSafe(GameplayEvent));
#if !UE_BUILD_SHIPPING
	GEngine->AddOnScreenDebugMessage(-1, 5.f, FColor::Red, FString::Printf(TEXT("GameplayEvent Activate: %s"), *GetNameSafe(GameplayEvent)));
#endif
}

void UNeonGameplayEventComponent::OnGameplayEventObjectRemove(UNeonGameplayEventBase* GameplayEvent)
{
	UE_LOG(LogTemp, Log, TEXT("OnGameplayEventObjectRemove: %s"), *GetNameSafe(GameplayEvent));
#if !UE_BUILD_SHIPPING
	GEngine->AddOnScreenDebugMessage(-1, 5.f, FColor::Green, FString::Printf(TEXT("GameplayEvent Deactivate: %s"), *GetNameSafe(GameplayEvent)));
#endif
}

UFXSystemComponent* UNeonGameplayEventComponent::AddEventFX(const FNeonGameplayEventHandle& EventHandle, int32 FXIndex, UFXSystemAsset* FXAsset, const FVector& SpawnLocation, const FRotator& SpawnRotation, const FVector& EffectScale)
{
	if (!FXAsset)
	{
		return nullptr;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return nullptr;
	}

	FNeonEventFXEntry& FXEntry = EventFXMap.FindOrAdd(EventHandle);

	if (TObjectPtr<UFXSystemComponent>* ExistingFX = FXEntry.ClusterFXComponents.Find(FXIndex))
	{
		UNeonBlueprintFunctionLibrary::ReleaseNiagaraToPool(ExistingFX->Get());
		FXEntry.ClusterFXComponents.Remove(FXIndex);
	}

	UFXSystemComponent* FXComponent = UNeonBlueprintFunctionLibrary::SpawnNiagaraFXAtLocation(World, FXAsset, SpawnLocation, SpawnRotation, EffectScale, false);
	if (FXComponent)
	{
		FXEntry.ClusterFXComponents.Add(FXIndex, FXComponent);
	}
	return FXComponent;
}

void UNeonGameplayEventComponent::RemoveEventFX(const FNeonGameplayEventHandle& EventHandle, int32 FXIndex, float DelayTime)
{
	if (FNeonEventFXEntry* FXEntry = EventFXMap.Find(EventHandle))
	{
		if (TObjectPtr<UFXSystemComponent>* FXComponent = FXEntry->ClusterFXComponents.Find(FXIndex))
		{
			UNeonBlueprintFunctionLibrary::ReleaseNiagaraToPool(FXComponent->Get(), DelayTime);
			FXEntry->ClusterFXComponents.Remove(FXIndex);
		}

		if (FXEntry->ClusterFXComponents.IsEmpty())
		{
			EventFXMap.Remove(EventHandle);
		}
	}
}

void UNeonGameplayEventComponent::ScheduleClearEventFX(const FNeonGameplayEventHandle& EventHandle, float DelaySeconds)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	FNeonEventFXEntry* FXEntry = EventFXMap.Find(EventHandle);
	if (!FXEntry)
	{
		return;
	}

	for (auto& Pair : FXEntry->ClusterFXComponents)
	{
		if (Pair.Value)
		{
			UNeonBlueprintFunctionLibrary::ReleaseNiagaraToPool(Pair.Value, DelaySeconds);
		}
	}

	EventFXMap.Remove(EventHandle);
}

void UNeonGameplayEventComponent::ClearEventFX(const FNeonGameplayEventHandle EventHandle)
{
	if (FNeonEventFXEntry* FXEntry = EventFXMap.Find(EventHandle))
	{
		for (auto& Pair : FXEntry->ClusterFXComponents)
		{
			if (Pair.Value)
			{
				UNeonBlueprintFunctionLibrary::ReleaseNiagaraToPool(Pair.Value);
			}
		}

		EventFXMap.Remove(EventHandle);
	}
}

FNeonGameplayEventHandle UNeonGameplayEventComponent::GenerateNewHandle()
{
	int32 NewIndex = NextHandleIndex++;
	// Basic overflow check, though int32 offers a lot of room.
	if (NextHandleIndex < 0) {
		// Handle overflow, e.g., reset or error. This is very unlikely for int32.
		UE_LOG(LogTemp, Error, TEXT("Handle index overflow!"));
		// Potentially try to find a free slot if you implement pooling (more complex)
		// For now, let's assume it won't happen or we stop generating.
		return FNeonGameplayEventHandle(); // Return invalid handle
	}
	return FNeonGameplayEventHandle(NewIndex);
}
