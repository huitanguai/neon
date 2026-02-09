#include "NeonGameplayEvent_AIInvasion.h"

#include "DrawDebugHelpers.h"
#include "AI/NeonAILog.h"
#include "AI/NeonAISettings.h"
#include "AI/Delivery/NeonAIDeliverySettings.h"
#include "Base/Components/NeonGameplayEventComponent.h"
#include "AkAudioEvent.h"
#include "AkComponent.h"
#include "AkGameplayStatics.h"
#include "Camera/CameraShakeBase.h"
#include "Kismet/GameplayStatics.h"
#include "Net/UnrealNetwork.h"
#include "Net/Core/PushModel/PushModel.h"
#include "Particles/ParticleSystem.h"
#include "Particles/ParticleSystemComponent.h"
#include "TimerManager.h"
#include "Tools/NeonBlueprintFunctionLibrary.h"
#include "Tools/NeonLogSetting.h"

void FNeonAIInvasionClusterArray::PreReplicatedRemove(const TArrayView<int32> RemovedIndices, int32 FinalSize)
{
	for (const int32 Index : RemovedIndices)
	{
		FNeonAIInvasionClusterEntry& Entry = Entries[Index];
		if (IsValid(OwnerEvent))
		{
			OwnerEvent->OnClusterRemovedOnClient(Entry);
		}
	}
}

void FNeonAIInvasionClusterArray::PostReplicatedAdd(const TArrayView<int32>& AddedIndices, int32 FinalSize)
{
	for (const int32 Index : AddedIndices)
	{
		FNeonAIInvasionClusterEntry& Entry = Entries[Index];
		if (IsValid(OwnerEvent))
		{
			OwnerEvent->OnClusterAddedOnClient(Entry);
		}
	}
}

void FNeonAIInvasionClusterArray::PostReplicatedChange(const TArrayView<int32>& ChangedIndices, int32 FinalSize)
{
}

UNeonGameplayEvent_AIInvasion::UNeonGameplayEvent_AIInvasion()
{
	EventTag = FGameplayTag::RequestGameplayTag(FName("Event.AI.Invasion"), false);
	ClusterArray.OwnerEvent = this;
}

UNeonGameplayEvent_AIInvasion::UNeonGameplayEvent_AIInvasion(AActor* InTrigger, AActor* InInstigator)
	: UNeonGameplayEvent_AIInvasion()
{
	TriggerActor = InTrigger;
	InstigatorActor = InInstigator;
	if (TriggerActor != nullptr)
	{
		TriggerLocation = TriggerActor->GetActorLocation();
	}
	if (InstigatorActor!= nullptr)
	{
		InstigatorLocation = InstigatorActor->GetActorLocation();
	}
}

void UNeonGameplayEvent_AIInvasion::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	FDoRepLifetimeParams SharedParams;
	SharedParams.bIsPushBased = true;
	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, ClusterArray, SharedParams);
}

void UNeonGameplayEvent_AIInvasion::BeginDestroy()
{
	Super::BeginDestroy();
}

bool UNeonGameplayEvent_AIInvasion::AddClusterEntry(int32 ClusterIndex, const FVector& Location, const int32 DeliveryNum)
{
	if (HasAuthority() && ClusterIndex >= 0 && FAISystem::IsValidLocation(Location))
	{
		const int32 Index = ClusterArray.Entries.IndexOfByPredicate([&ClusterIndex](const FNeonAIInvasionClusterEntry& Entry)
		{
			return Entry.ClusterIndex == ClusterIndex;
		});

		if (!ClusterArray.Entries.IsValidIndex(Index))
		{
			FNeonAIInvasionClusterEntry NewEntry(ClusterIndex, Location, DeliveryNum);
			ClusterArray.Entries.Add(NewEntry);
			ClusterArray.MarkArrayDirty();
			MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, ClusterArray, this);
			return true;
		}
		else
		{
			ClusterArray.Entries[Index].DeliveryNum += DeliveryNum;
			ClusterArray.MarkItemDirty(ClusterArray.Entries[Index]);
			MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, ClusterArray, this);
			return true;
		}
	}
	return false;
}

bool UNeonGameplayEvent_AIInvasion::RemoveClusterEntry(int32 ClusterIndex)
{
	if (HasAuthority())
	{
		const int32 Index = ClusterArray.Entries.IndexOfByPredicate([&ClusterIndex](const FNeonAIInvasionClusterEntry& Entry)
		{
			return Entry.ClusterIndex == ClusterIndex;
		});

		if (ClusterArray.Entries.IsValidIndex(Index))
		{
			ClusterArray.Entries.RemoveAt(Index);
			ClusterArray.MarkArrayDirty();
			MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, ClusterArray, this);
			return true;
		}
	}
	return false;
}

UFXSystemAsset* UNeonGameplayEvent_AIInvasion::GetFXSystemAsset() const
{
	if (UWorld* World = GetWorld())
	{
		EGameDifficultyLevel GameDifficultyLevel = UNeonBlueprintFunctionLibrary::GetGameDifficultyLevel(World);
		if (UNeonAIInvasionEventConfigAsset* InvasionEventConfigAsset = UNeonAIDeliverySettings::Get()->InvasionEventConfig.LoadSynchronous())
		{
			const FNeonAIInvasionEventConfig& InvasionEventConfig = InvasionEventConfigAsset->InvasionEventConfigs.Contains(GameDifficultyLevel)?
			InvasionEventConfigAsset->InvasionEventConfigs[GameDifficultyLevel] : InvasionEventConfigAsset->InvasionEventConfigs.begin()->Value;// Upgrade UE5.7

			EffectResidualTime = InvasionEventConfig.EffectResidualTime;
			EffectScale = InvasionEventConfig.EffectScale;
			return InvasionEventConfig.CenterPointEffect.LoadSynchronous();
		}
	}
	return nullptr;
}

void UNeonGameplayEvent_AIInvasion::OnEventAddedOnClient()
{
	Super::OnEventAddedOnClient();
	bEventAudioActive = true;
}

void UNeonGameplayEvent_AIInvasion::OnEventRemovedOnClient()
{
	Super::OnEventRemovedOnClient();
	CancelAllFXTimers();
	if (UNeonGameplayEventComponent* EventComponent = GetTypedOuter<UNeonGameplayEventComponent>())
	{
		EventComponent->ScheduleClearEventFX(GetEventHandle(), EffectResidualTime);
	}

	for (const FNeonAIInvasionClusterEntry& ClusterEntry : ClusterArray.Entries)
	{
		OnClusterRemovedOnClient(ClusterEntry);
	}

	ClusterAudioLocations.Empty();
	PreCenterPointFXSchedules.Empty();
	PreCenterPointFXTimerHandles.Empty();
	CenterPointFXTimerHandles.Empty();
	bEventAudioActive = false;
}

void UNeonGameplayEvent_AIInvasion::OnClusterAddedOnClient(const FNeonAIInvasionClusterEntry& ClusterEntry)
{
	K2_OnClusterAddedOnClient(ClusterEntry);
	if (UWorld* World = GetWorld())
	{
		if (UFXSystemAsset* FXSystemAsset = GetFXSystemAsset())
		{
			FRotator FXRotator = TriggerActor.IsValid() ? TriggerActor->GetActorRotation() : FRotator::ZeroRotator;

			// 射线检测做偏移，保证特效贴地
			FHitResult HitResult;
			FVector TraceStartLocation = ClusterEntry.Location + FVector(0, 0, 0.f);
			FVector TraceEndLocation = ClusterEntry.Location + FVector(0, 0, -1000.f);
			ECollisionChannel TraceChannel = ECC_Visibility;
			bool bHit = World->LineTraceSingleByChannel(HitResult, TraceStartLocation, TraceEndLocation, TraceChannel); // 后续可能要考虑换通道，比如只贴地面
			if (bHit)
			{
				NEON_UE_LOG(this, LogNeonAIInvasion, Log, TEXT("adjust invasion cluster FX %d location %s to %s, hit with %s - %s"), ClusterEntry.ClusterIndex, *ClusterEntry.Location.ToCompactString(), *HitResult.Location.ToCompactString(), *GetNameSafe(HitResult.GetActor()), *GetNameSafe(HitResult.GetComponent()));
			}
			FVector SpawnLocation = bHit ? HitResult.Location : ClusterEntry.Location;
			UFXSystemAsset* PreFXSystemAsset = nullptr;
			if (UNeonAIInvasionEventConfigAsset* InvasionEventConfigAsset = UNeonAIDeliverySettings::Get()->InvasionEventConfig.LoadSynchronous())
			{
				const EGameDifficultyLevel GameDifficultyLevel = UNeonBlueprintFunctionLibrary::GetGameDifficultyLevel(World);
				if (InvasionEventConfigAsset->InvasionEventConfigs.Contains(GameDifficultyLevel))
				{
					PreFXSystemAsset = InvasionEventConfigAsset->InvasionEventConfigs[GameDifficultyLevel].PreCenterPointEffect.LoadSynchronous();
				}
				else if (!InvasionEventConfigAsset->InvasionEventConfigs.IsEmpty())
				{
					PreFXSystemAsset = InvasionEventConfigAsset->InvasionEventConfigs.begin()->Value.PreCenterPointEffect.LoadSynchronous();
				}
			}

			if (PreFXSystemAsset)
			{
				SchedulePreCenterPointFX(ClusterEntry, SpawnLocation, FXRotator, PreFXSystemAsset, FXSystemAsset);
			}
			else
			{
				NEON_UE_LOG(this, LogNeonAIInvasion, Warning, TEXT("pre center point FX is null, fallback to center FX as pre FX for cluster %d"), ClusterEntry.ClusterIndex);
				SchedulePreCenterPointFX(ClusterEntry, SpawnLocation, FXRotator, FXSystemAsset, FXSystemAsset);
			}
		}
	}
}

void UNeonGameplayEvent_AIInvasion::OnClusterRemovedOnClient(const FNeonAIInvasionClusterEntry& ClusterEntry)
{
	K2_OnClusterRemovedOnClient(ClusterEntry);
	if (UNeonGameplayEventComponent* EventComponent = GetTypedOuter<UNeonGameplayEventComponent>())
	{
		int32 SpawnedPreFXCount = 0;
		if (const FPreCenterPointFXSchedule* Schedule = PreCenterPointFXSchedules.Find(ClusterEntry.ClusterIndex))
		{
			SpawnedPreFXCount = Schedule->NextIndex;
		}

		CancelClusterFXTimers(ClusterEntry.ClusterIndex);
		if (SpawnedPreFXCount > 0)
		{
			static const int32 PreFXIndexBase = 100000;
			static const int32 PreFXIndexStride = 10;
			for (int32 Index = 0; Index < SpawnedPreFXCount; ++Index)
			{
				const int32 FXIndex = PreFXIndexBase + (ClusterEntry.ClusterIndex * PreFXIndexStride) + Index;
				EventComponent->RemoveEventFX(GetEventHandle(), FXIndex, 10.f);
			}
		}

		EventComponent->RemoveEventFX(GetEventHandle(), ClusterEntry.ClusterIndex, 10.f);
		NEON_UE_LOG(this, LogNeonAIInvasion, Log, TEXT("remove invasion cluster FX %d"), ClusterEntry.ClusterIndex);
	}
	if (const ::FNeonAIInvasionEventConfig* InvasionConfig = GetInvasionEventConfig())
	{
		HandleClusterAudioOnRemoved(ClusterEntry, *InvasionConfig, GetWorld());
	}
	StopClusterLoopAudio(ClusterEntry.ClusterIndex);
	ClusterAudioLocations.Remove(ClusterEntry.ClusterIndex);
}

void UNeonGameplayEvent_AIInvasion::SchedulePreCenterPointFX(const FNeonAIInvasionClusterEntry& ClusterEntry,
	const FVector& SpawnLocation, const FRotator& FXRotator, UFXSystemAsset* PreFXAsset, UFXSystemAsset* CenterFXAsset)
{
	if (!PreFXAsset)
	{
		return;
	}

	FPreCenterPointFXSchedule& Schedule = PreCenterPointFXSchedules.FindOrAdd(ClusterEntry.ClusterIndex);
	Schedule.TotalCount = 2 + FMath::RandRange(0, 1);
	Schedule.NextIndex = 0;
	Schedule.SpawnLocation = SpawnLocation;
	Schedule.SpawnRotation = FXRotator;
	Schedule.EffectScale = EffectScale;
	Schedule.PreFXAsset = PreFXAsset;
	Schedule.CenterFXAsset = CenterFXAsset;
	Schedule.ClusterEntry = ClusterEntry;

	TickPreCenterPointFX(ClusterEntry.ClusterIndex);
}

void UNeonGameplayEvent_AIInvasion::TickPreCenterPointFX(int32 ClusterIndex)
{
	FPreCenterPointFXSchedule* Schedule = PreCenterPointFXSchedules.Find(ClusterIndex);
	if (!Schedule || !Schedule->PreFXAsset)
	{
		return;
	}

	if (UNeonGameplayEventComponent* EventComponent = GetTypedOuter<UNeonGameplayEventComponent>())
	{
		static const int32 PreFXIndexBase = 100000;
		static const int32 PreFXIndexStride = 10;
		const float Angle = FMath::FRandRange(0.f, 2.f * PI);
		const float Distance = FMath::FRandRange(0.f, 500.f);
		const FVector Offset = FVector(FMath::Cos(Angle), FMath::Sin(Angle), 0.f) * Distance;
		const FVector PreSpawnLocation = Schedule->SpawnLocation + Offset;
		const int32 FXIndex = PreFXIndexBase + (ClusterIndex * PreFXIndexStride) + Schedule->NextIndex;
		EventComponent->AddEventFX(GetEventHandle(), FXIndex, Schedule->PreFXAsset, PreSpawnLocation, Schedule->SpawnRotation, Schedule->EffectScale);

		if (const ::FNeonAIInvasionEventConfig* InvasionConfig = GetInvasionEventConfig())
		{
			if (!InvasionConfig->PreCenterPointAudioEvent.IsNull())
			{
				if (UWorld* World = GetWorld())
				{
					if (UAkAudioEvent* PreCenterPointAudioEvent = InvasionConfig->PreCenterPointAudioEvent.LoadSynchronous())
					{
						UAkGameplayStatics::PostEventAtLocation(PreCenterPointAudioEvent, PreSpawnLocation, FRotator::ZeroRotator, World);
					}
				}
			}
		}
	}

	Schedule->NextIndex += 1;

	if (Schedule->NextIndex < Schedule->TotalCount)
	{
		const float DelaySeconds = FMath::FRandRange(0.5f, 0.8f);
		if (UWorld* World = GetWorld())
		{
			FTimerHandle& TimerHandle = PreCenterPointFXTimerHandles.FindOrAdd(ClusterIndex);
			FTimerDelegate Delegate = FTimerDelegate::CreateUObject(this, &UNeonGameplayEvent_AIInvasion::TickPreCenterPointFX, ClusterIndex);
			World->GetTimerManager().SetTimer(TimerHandle, Delegate, DelaySeconds, false);
		}
	}
	else
	{
		const float DelaySeconds = FMath::FRandRange(2.f, 3.f);
		if (UWorld* World = GetWorld())
		{
			FTimerHandle& TimerHandle = CenterPointFXTimerHandles.FindOrAdd(ClusterIndex);
			FTimerDelegate Delegate = FTimerDelegate::CreateUObject(this, &UNeonGameplayEvent_AIInvasion::SpawnCenterPointFX, ClusterIndex);
			World->GetTimerManager().SetTimer(TimerHandle, Delegate, DelaySeconds, false);
		}
	}
}

void UNeonGameplayEvent_AIInvasion::SpawnCenterPointFX(int32 ClusterIndex)
{
	const FPreCenterPointFXSchedule* Schedule = PreCenterPointFXSchedules.Find(ClusterIndex);
	if (!Schedule || !Schedule->CenterFXAsset)
	{
		return;
	}

	if (UNeonGameplayEventComponent* EventComponent = GetTypedOuter<UNeonGameplayEventComponent>())
	{
		EventComponent->AddEventFX(GetEventHandle(), ClusterIndex, Schedule->CenterFXAsset, Schedule->SpawnLocation, Schedule->SpawnRotation, Schedule->EffectScale);
		NEON_UE_LOG(this, LogNeonAIInvasion, Log, TEXT("add invasion cluster FX %d at %s"), ClusterIndex, *Schedule->SpawnLocation.ToString());
	}

	if (const ::FNeonAIInvasionEventConfig* InvasionConfig = GetInvasionEventConfig())
	{
		HandleClusterAudioOnAdded(Schedule->ClusterEntry, Schedule->SpawnLocation, *InvasionConfig, GetWorld());
		if (InvasionConfig->CameraShakeClass)
		{
			UGameplayStatics::PlayWorldCameraShake(this, InvasionConfig->CameraShakeClass, Schedule->SpawnLocation,
				InvasionConfig->CameraShakeInnerRadius, InvasionConfig->CameraShakeOuterRadius, InvasionConfig->CameraShakeFallOff);
		}
	}
}

void UNeonGameplayEvent_AIInvasion::CancelClusterFXTimers(int32 ClusterIndex)
{
	if (UWorld* World = GetWorld())
	{
		if (FTimerHandle* TimerHandle = PreCenterPointFXTimerHandles.Find(ClusterIndex))
		{
			World->GetTimerManager().ClearTimer(*TimerHandle);
		}
		if (FTimerHandle* TimerHandle = CenterPointFXTimerHandles.Find(ClusterIndex))
		{
			World->GetTimerManager().ClearTimer(*TimerHandle);
		}
	}
	PreCenterPointFXTimerHandles.Remove(ClusterIndex);
	CenterPointFXTimerHandles.Remove(ClusterIndex);
	PreCenterPointFXSchedules.Remove(ClusterIndex);
}

void UNeonGameplayEvent_AIInvasion::CancelAllFXTimers()
{
	if (UWorld* World = GetWorld())
	{
		for (TPair<int32, FTimerHandle>& Pair : PreCenterPointFXTimerHandles)
		{
			World->GetTimerManager().ClearTimer(Pair.Value);
		}
		for (TPair<int32, FTimerHandle>& Pair : CenterPointFXTimerHandles)
		{
			World->GetTimerManager().ClearTimer(Pair.Value);
		}
	}
	PreCenterPointFXTimerHandles.Empty();
	CenterPointFXTimerHandles.Empty();
	PreCenterPointFXSchedules.Empty();
}

void UNeonGameplayEvent_AIInvasion::OnRep_ClusterArray()
{
	NEON_UE_LOG(this, LogNeonAIInvasion, Log, TEXT("UNeonGameplayEvent_AIInvasion OnRep_ClusterArray"));
}

const ::FNeonAIInvasionEventConfig* UNeonGameplayEvent_AIInvasion::GetInvasionEventConfig() const
{
	if (const UNeonAIInvasionEventConfigAsset* InvasionEventConfigAsset = UNeonAIDeliverySettings::Get()->InvasionEventConfig.LoadSynchronous())
	{
		const ::FNeonAIInvasionEventConfig* InvasionConfig = &InvasionEventConfigAsset->DefaultInvasionEventConfig;
		if (!InvasionEventConfigAsset->InvasionEventConfigs.IsEmpty())
		{
			if (const UWorld* World = GetWorld())
			{
				const EGameDifficultyLevel GameDifficultyLevel = UNeonBlueprintFunctionLibrary::GetGameDifficultyLevel(World);
				if (InvasionEventConfigAsset->InvasionEventConfigs.Contains(GameDifficultyLevel))
				{
					InvasionConfig = &InvasionEventConfigAsset->InvasionEventConfigs[GameDifficultyLevel];
				}
			}
		}

		EffectResidualTime = InvasionConfig->EffectResidualTime;
		EffectScale = InvasionConfig->EffectScale;
		return InvasionConfig;
	}
	return nullptr;
}

void UNeonGameplayEvent_AIInvasion::HandleClusterAudioOnAdded(const FNeonAIInvasionClusterEntry& ClusterEntry,
	const FVector& SpawnLocation, const ::FNeonAIInvasionEventConfig& InvasionConfig, UWorld* World)
{
	if (InvasionConfig.StartAudioEvent.IsNull() && InvasionConfig.LoopAudioEvent.IsNull())
	{
		return;
	}

	ClusterAudioLocations.Add(ClusterEntry.ClusterIndex, SpawnLocation);

	if (!InvasionConfig.StartAudioEvent.IsNull())
	{
		if (UAkAudioEvent* StartAudioEvent = InvasionConfig.StartAudioEvent.LoadSynchronous())
		{
			UAkComponent* AkComponent = UAkGameplayStatics::SpawnAkComponentAtLocation(
				GetWorld(),
				StartAudioEvent,
				SpawnLocation,
				FRotator::ZeroRotator,
				true,
				false,
				nullptr
			);
			if (AkComponent)
			{
				AkComponent->PostAkEvent(StartAudioEvent, 0, FOnAkPostEventCallback());
			}
		}
	}

	if (!InvasionConfig.LoopAudioEvent.IsNull() && World)
	{
		if (UAkAudioEvent* LoopAudioEvent = InvasionConfig.LoopAudioEvent.LoadSynchronous())
		{
			const int32 LoopPlayingId = UAkGameplayStatics::PostEventAtLocation(
				LoopAudioEvent,
				SpawnLocation,
				FRotator::ZeroRotator,
				World
			);
			if (LoopPlayingId != 0)
			{
				ClusterLoopPlayingIds.Add(ClusterEntry.ClusterIndex, LoopPlayingId);
			}
		}
	}
}

void UNeonGameplayEvent_AIInvasion::HandleClusterAudioOnRemoved(const FNeonAIInvasionClusterEntry& ClusterEntry,
	const ::FNeonAIInvasionEventConfig& InvasionConfig, UWorld* World)
{
	if (InvasionConfig.EndAudioEvent.IsNull() || !World)
	{
		return;
	}

	if (UAkAudioEvent* EndAudioEvent = InvasionConfig.EndAudioEvent.LoadSynchronous())
	{
		FVector AudioLocation = ClusterEntry.Location;
		if (const FVector* ClusterLocation = ClusterAudioLocations.Find(ClusterEntry.ClusterIndex))
		{
			AudioLocation = *ClusterLocation;
		}
		UAkGameplayStatics::PostEventAtLocation(EndAudioEvent, AudioLocation, FRotator::ZeroRotator, World);
	}
}

void UNeonGameplayEvent_AIInvasion::StopClusterLoopAudio(int32 ClusterIndex)
{
	if (const int32* LoopPlayingId = ClusterLoopPlayingIds.Find(ClusterIndex))
	{
		if (*LoopPlayingId != 0)
		{
			UNeonBlueprintFunctionLibrary::StopSoundEvent(*LoopPlayingId);
		}
		ClusterLoopPlayingIds.Remove(ClusterIndex);
	}
}

void UNeonGameplayEvent_AIInvasion::StopAllLoopAudio()
{
	for (const TPair<int32, int32>& Pair : ClusterLoopPlayingIds)
	{
		if (Pair.Value != 0)
		{
			UNeonBlueprintFunctionLibrary::StopSoundEvent(Pair.Value);
		}
	}
	ClusterLoopPlayingIds.Empty();
}
