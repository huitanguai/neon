#include "NeonAIInvasionSubsystem.h"

#include "AbilitySystemComponent.h"
#include "AI/NeonAIBlueprintLibrary.h"
#include "AI/NeonAILog.h"
#include "AI/Component/NeonAIInteractionTargetComponent.h"
#include "AI/Delivery/NeonAIDeliverySubsystem.h"
#include "AI/Subsystem/NeonAIManager.h"
#include "Tools/NeonBlueprintFunctionLibrary.h"
#include "Tools/NeonLogSetting.h"

void UNeonAIInvasionSubsystem::ResumeInvasionEventCooldown()
{
	LastInvasionCooldownResumeTime = GetWorld()->GetTimeSeconds();
	if (LastInvasionCooldownPausedTime > LastInvasionCooldownResumeTime || LastInvasionCooldownPausedTime < 0.f)
	{
		NEON_UE_LOG(this, LogNeonAIInvasion, Error, TEXT("LastInvasionCooldownPausedTime is invalid: %f"), LastInvasionCooldownPausedTime);
	}
	NEON_UE_LOG(this, LogNeonAIInvasion, Display, TEXT("ResumeInvasionEventCooldown"))
}

void UNeonAIInvasionSubsystem::PauseInvasionEventCooldown()
{
	LastInvasionCooldownPausedTime = GetWorld()->GetTimeSeconds();

	if (LastInvasionCooldownResumeTime > LastInvasionCooldownPausedTime || LastInvasionCooldownResumeTime < 0.f)
	{
		NEON_UE_LOG(this, LogNeonAIInvasion, Error, TEXT("LastInvasionCooldownResumeTime is invalid: %f"), LastInvasionCooldownResumeTime);
	}
	NEON_UE_LOG(this, LogNeonAIInvasion, Display, TEXT("PauseInvasionEventCooldown"))
}

bool UNeonAIInvasionSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	if (!Super::ShouldCreateSubsystem(Outer))
	{
		return false;
	}
	if (UWorld* World = Cast<UWorld>(Outer))
	{
		return World->GetNetMode() != NM_Client;
	}
	return false;
}

bool UNeonAIInvasionSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return Super::DoesSupportWorldType(WorldType);
}

void UNeonAIInvasionSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	Collection.InitializeDependency(UNeonAIDeliverySubsystem::StaticClass());
	Collection.InitializeDependency(UNeonAIManager::StaticClass());
}

void UNeonAIInvasionSubsystem::Deinitialize()
{
	Super::Deinitialize();
	if (GetWorld())
	{
		GetWorld()->OnWorldBeginPlay.RemoveAll(this);
	}
}

void UNeonAIInvasionSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	UNeonAIManager* AIManager = GetWorld()->GetSubsystem<UNeonAIManager>();
	if (!AIManager)
	{
		NEON_UE_LOG(this, LogNeonAIInvasion, Error, TEXT("AIManager is null"))
		return;
	}

	const UNeonAIInvasionEventConfigAsset* InvasionEventConfigAsset = AIManager->GetInvasionEventConfigAsset();
	if (!InvasionEventConfigAsset)
	{
		NEON_UE_LOG(this, LogNeonAIInvasion, Error, TEXT("InvasionEventConfigAsset is null"))
		return;
	}
	
	if (InvasionEventConfigAsset->bUseDifficultyConfigDataTable)
	{
		InvasionEventConfig = InvasionEventConfigAsset->DefaultInvasionEventConfig;
		NextTryTriggerInvasionEventTime = InvasionEventConfigAsset->DefaultInvasionEventConfig.InitialCooldown;
		FNeonAIDifficultyConfigTableRow DifficultyConfig;
		if (AIManager->GetDifficultyConfigTableRow(DifficultyConfig))
		{
			for (const FNeonAIDifficultyConfig_Invasion& InvasionDifficultyConfig : DifficultyConfig.InvasionConfigs)
			{
				if (CachedInvasionDifficultyConfigMap.Contains(InvasionDifficultyConfig.InvasionType))
				{
					NEON_UE_LOG(this, LogNeonAIInvasion, Warning, TEXT("invasion config %s already cached"), *UEnum::GetValueAsString(InvasionDifficultyConfig.InvasionType))
					continue;
				}
				if (InvasionDifficultyConfig.InvasionType == ENeonAIInvasionEventType::Wild)
				{
					NextTryTriggerInvasionEventTime *= InvasionDifficultyConfig.CooldownInfo.InitialCooldownScale;
					NEON_UE_LOG(this, LogNeonAIInvasion, Log, TEXT("wild invasion difficulty config applied, initial cooldown scale: %f, initial cooldown: %f"), InvasionDifficultyConfig.CooldownInfo.InitialCooldownScale, NextTryTriggerInvasionEventTime)
				}
				CachedInvasionDifficultyConfigMap.Add(InvasionDifficultyConfig.InvasionType, InvasionDifficultyConfig);
				NEON_UE_LOG(this, LogNeonAIInvasion, Log, TEXT("invasion config %s cached"), *UEnum::GetValueAsString(InvasionDifficultyConfig.InvasionType))
			}
		}
		else
		{
			NEON_UE_LOG(this, LogNeonAIInvasion, Warning, TEXT("DifficultyConfig is null"))
		}
	}
	else
	{
		// Deprecated
		EGameDifficultyLevel DifficultyLevel = UNeonBlueprintFunctionLibrary::GetGameDifficultyLevel(GetWorld());
		if (InvasionEventConfigAsset && !InvasionEventConfigAsset->InvasionEventConfigs.IsEmpty())
		{
			InvasionEventConfig = InvasionEventConfigAsset->InvasionEventConfigs.Contains(DifficultyLevel) ?
				InvasionEventConfigAsset->InvasionEventConfigs[DifficultyLevel] :
				InvasionEventConfigAsset->InvasionEventConfigs.begin()->Value;// Upgrade UE5.7
			
			NextTryTriggerInvasionEventTime = InvasionEventConfig.InitialCooldown;
		}
		else
		{
			NEON_UE_LOG(this, LogNeonAIInvasion, Error, TEXT("NeonAI Delivery Subsystem Initialized: InvasionEventConfigAsset is empty"))
		}
	}
}

TStatId UNeonAIInvasionSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UNeonAIInvasionSubsystem, STATGROUP_Tickables);
}

void UNeonAIInvasionSubsystem::Tick(float DeltaTime)
{
	UpdateInvasionEvent(DeltaTime);
}

void UNeonAIInvasionSubsystem::UpdateInvasionEvent(float DeltaTime)
{
	if (!IsInInvasionEvent())
	{
		NextTryTriggerInvasionEventTime -= DeltaTime;
		if (NextTryTriggerInvasionEventTime <= 0.f)
		{
			TRACE_CPUPROFILER_EVENT_SCOPE(TEXT("NeonAI.DeliverySubsystem.TriggerInvasionEvent.Tick"));
			NextTryTriggerInvasionEventTime = TryTriggerInvasionEventTickInterval;
			TryTriggerInvasionEvent();
		}
	}
}

bool UNeonAIInvasionSubsystem::CanTriggerInvasionEvent() const
{
	if (IsInInvasionEvent() || IsTryingTriggerInvasionEvent() || !GetWorld())
	{
		return false;
	}

	UNeonAIManager* AIManager = GetWorld()->GetSubsystem<UNeonAIManager>();
	if (!AIManager)
	{
		NEON_UE_LOG(this, LogNeonAIInvasion, Error, TEXT("AIManager is null"))
		return false;
	}
	
	const UNeonAIInvasionEventConfigAsset* InvasionEventConfigAsset = AIManager->GetInvasionEventConfigAsset();
	if (!InvasionEventConfigAsset)
	{
		NEON_UE_LOG(this, LogNeonAIInvasion, Error, TEXT("InvasionEventConfigAsset is null"))
		return false;
	}
	
	const double CurrentTime = GetWorld()->GetTimeSeconds();
	
	// 如果入侵事件正在被暂停
	if (LastInvasionCooldownPausedTime > 0.f && LastInvasionCooldownPausedTime > LastInvasionCooldownResumeTime)
	{
		return false;
	}

	const int32 PlayerNum = GetWorld()->GetNumPlayerControllers();
	if (RemainTryTriggerInvasionEventTimes > 0 && bLastInvasionEventTriggerFailed)
	{
		float EventCooldown = InvasionEventConfig.GetTriggerFailedCooldown(PlayerNum);
		if (CachedInvasionDifficultyConfigMap.Contains(ENeonAIInvasionEventType::Wild))
		{
			EventCooldown *= CachedInvasionDifficultyConfigMap[ENeonAIInvasionEventType::Wild].WildInvasionInfo.TriggerFailedCooldownScale;
			NEON_UE_LOG(this, LogNeonAIInvasion, Verbose, TEXT(" wild invasion trigger failed cooldown applied scale: %f, cooldown: %f"), CachedInvasionDifficultyConfigMap[ENeonAIInvasionEventType::Wild].WildInvasionInfo.TriggerFailedCooldownScale, EventCooldown)
		}
		
		return CurrentTime - LastInvasionEventTriggerTime >= EventCooldown;
	}

	float EventCooldown = InvasionEventConfig.GetEventCooldown(PlayerNum);
	if (CachedInvasionDifficultyConfigMap.Contains(ENeonAIInvasionEventType::Wild))
	{
		EventCooldown *= CachedInvasionDifficultyConfigMap[ENeonAIInvasionEventType::Wild].CooldownInfo.CooldownScale;
		NEON_UE_LOG(this, LogNeonAIInvasion, Verbose, TEXT(" wild invasion cooldown applied scale: %f, cooldown: %f"), CachedInvasionDifficultyConfigMap[ENeonAIInvasionEventType::Wild].CooldownInfo.CooldownScale, EventCooldown)
	}
	
	// 如果入侵事件完成后被暂停后又恢复，那么时间戳以恢复的时间戳为准
	// else if (LastInvasionEventTimeStamp > 0.f && LastInvasionCooldownResumeTime > 0.f && LastInvasionCooldownResumeTime > LastInvasionEventTimeStamp)
	// {
	// 	return GetWorld()->TimeSince(LastInvasionCooldownResumeTime) > EventCooldown;
	// }
	return LastInvasionEventTimeStamp <= 0.f || CurrentTime - LastInvasionEventTimeStamp > EventCooldown;
}

void UNeonAIInvasionSubsystem::TryTriggerInvasionEvent()
{
	if (!CanTriggerInvasionEvent())
	{
		return;
	}

	UWorld* World = GetWorld();
	check(World);

	const double CurrentTime = GetWorld()->GetTimeSeconds();
	const int32 PlayerNum = GetWorld()->GetNumPlayerControllers();
	
	if (RemainTryTriggerInvasionEventTimes <= 0)
	{
		RemainTryTriggerInvasionEventTimes = InvasionEventConfig.GetMaxTryTimes(PlayerNum);
		if (CachedInvasionDifficultyConfigMap.Contains(ENeonAIInvasionEventType::Wild))
		{
			RemainTryTriggerInvasionEventTimes *= CachedInvasionDifficultyConfigMap[ENeonAIInvasionEventType::Wild].WildInvasionInfo.TriggerRetryTimesScale;
			NEON_UE_LOG(this, LogNeonAIInvasion, Verbose, TEXT(" wild invasion max try times applied scale: %f, max try times: %d"), CachedInvasionDifficultyConfigMap[ENeonAIInvasionEventType::Wild].WildInvasionInfo.TriggerRetryTimesScale, RemainTryTriggerInvasionEventTimes)
		}
	}
	RemainTryTriggerInvasionEventTimes--;
	
	TSet<const AActor*> ExcludedActors;
	for (auto It = World->GetPlayerControllerIterator(); It; ++It)
	{
		if (const APlayerController* PlayerController = It->Get())
		{
			if (const ACharacter* PlayerCharacter = PlayerController->GetCharacter())
			{
				if (const UNeonAIInteractionTargetComponent* InteractionTargetComponent = PlayerCharacter->GetComponentByClass<UNeonAIInteractionTargetComponent>())
				{
					if (InteractionTargetComponent->GetBeIdentifiedTargetCount() > 0)
					{
						float TriggerDelay = InvasionEventConfig.GetTriggerDelay(PlayerNum);
						if (CachedInvasionDifficultyConfigMap.Contains(ENeonAIInvasionEventType::Wild))
						{
							TriggerDelay *= CachedInvasionDifficultyConfigMap[ENeonAIInvasionEventType::Wild].WildInvasionInfo.EnterCombatTimeScale;
							NEON_UE_LOG(this, LogNeonAIInvasion, Log, TEXT(" wild invasion trigger delay applied scale: %f, trigger delay: %f"), CachedInvasionDifficultyConfigMap[ENeonAIInvasionEventType::Wild].WildInvasionInfo.EnterCombatTimeScale, TriggerDelay)
						}
						if (!InteractionTargetComponent->WasIdentifiedInPastPeriod(TriggerDelay))
						{
							// 二次校验是否在进入战斗一定时长后
							continue;
						}
						TArray<AActor*> Targets = InteractionTargetComponent->GetBeIdentifiedTargets();
						const AActor* ChosenTarget = nullptr;
						for (const AActor* Target : Targets)
						{
							bool bShouldExclude = false;
							if (!ExcludedActors.Contains(Target) && ActorHasQualificationToTriggerInvasionEvent(Target, PlayerCharacter, bShouldExclude))
							{
								ChosenTarget = Target;
								break;
							}
							if (bShouldExclude)
							{
								ExcludedActors.Add(Target);
							}
						}

						if (ChosenTarget)
						{
							if (TriggerInvasionEventByChosenActor(ChosenTarget, PlayerCharacter))
							{
								break;
							}
						}
					}
				}
			}
		}
	}
}

bool UNeonAIInvasionSubsystem::ActorHasQualificationToTriggerInvasionEvent(const AActor* Candidate,
	const ACharacter* PlayerCharacter, bool& bShouldExclude) const
{
	if (IsValid(Candidate) && IsValid(PlayerCharacter))
	{
		if (const ANeonAICharacter* NeonAICharacter = Cast<ANeonAICharacter>(Candidate))
		{
			if (UNeonAIBlueprintLibrary::GetLimbInjuredFlagCount(NeonAICharacter->GetInjuredFlags()) == 0 && NeonAICharacter->IsAlive())
			{
				const float Distance = FVector::Dist(PlayerCharacter->GetActorLocation(), Candidate->GetActorLocation());
				FVector2D TriggerRange = InvasionEventConfig.InvasionEventTriggerRange;
				if (CachedInvasionDifficultyConfigMap.Contains(ENeonAIInvasionEventType::Wild))
				{
					TriggerRange *= CachedInvasionDifficultyConfigMap[ENeonAIInvasionEventType::Wild].WildInvasionInfo.TriggerDistanceScale;
					NEON_UE_LOG(this, LogNeonAIInvasion, Log, TEXT(" wild invasion trigger range applied scale: %f, trigger range: %s"), CachedInvasionDifficultyConfigMap[ENeonAIInvasionEventType::Wild].WildInvasionInfo.TriggerDistanceScale, *TriggerRange.ToString())
				}
				if (Distance >= TriggerRange.X && Distance <= TriggerRange.Y)
				{
					if (UAbilitySystemComponent* ASC = NeonAICharacter->GetAbilitySystemComponent())
					{
						if (ASC->HasActivatableTriggeredAbility(InvasionEventConfig.TriggerGATag))
						{
							return true;
						}
					}
					// 技能触发失败,则排除该Actor
					bShouldExclude = true;
				}
			}
			else
			{
				// 受伤或死亡,则排除该Actor
				bShouldExclude = true;
			}
		}
	}
	return false;
}

bool UNeonAIInvasionSubsystem::TriggerInvasionEventByChosenActor(const AActor* Candidate, const AActor* Instigator)
{
	if (IsValid(Candidate) && IsValid(Instigator))
	{
		if (const ANeonAICharacter* NeonAI = Cast<ANeonAICharacter>(Candidate))
		{
			ChosenTriggerInvasionEventActor = Candidate;
			ChosenTriggerInvasionEventInstigator = Instigator;

			if (UAbilitySystemComponent* AbilitySystemComponent = NeonAI->GetAbilitySystemComponent())
			{
				FGameplayEventData EventData;
				EventData.Instigator = Instigator;
				EventData.EventMagnitude = GetWorld()->GetNumPlayerControllers();
				EventData.EventTag = InvasionEventConfig.EventTag;
				AbilitySystemComponent->HandleGameplayEvent(InvasionEventConfig.TriggerGATag, &EventData);
				return true;
			}
		}
	}
	return false;
}

bool UNeonAIInvasionSubsystem::ManuallyTriggerInvasionEvent(FNeonAIInvasionEventData& EventData)
{
	NEON_UE_LOG(this, LogNeonAIInvasion, Display, TEXT("Manual TriggerInvasionEvent, EventTag: %s"), *EventData.EventTag.ToString());
	return TriggerInvasionEvent_Internal(EventData);
}

bool UNeonAIInvasionSubsystem::TriggerInvasionEvent_Internal(FNeonAIInvasionEventData& EventData, bool bForceTrigger)
{
	if (bForceTrigger || !IsInInvasionEvent())
	{
		const double CurrentTime = GetWorld()->GetTimeSeconds();
		if (EventData.TriggerTransform.IsValid() || EventData.InstigatorTransform.IsValid())
		{
			if (EventData.EventTag.IsValid())
			{
				EventData.StartTime = CurrentTime;
				NEON_UE_LOG(this, LogNeonAIInvasion, Display, TEXT("Invasion Event Begin: %s"), *EventData.EventTag.ToString());
				UGameplayMessageSubsystem& MessageSubsystem = UGameplayMessageSubsystem::Get(this);
				MessageSubsystem.BroadcastMessage(EventData.EventTag, EventData);
				return true;
			}
		}
	}
	return false;
}

void UNeonAIInvasionSubsystem::OnChosenActorTriggerInvasionEventEnd(bool bSuccess, FName EndReason,
	FNeonAIInvasionEventData* InvasionEventData)
{
	NEON_UE_LOG(this, LogNeonAIInvasion, Display, TEXT("ChosenActorTriggerInvasionEventEnd, bSuccess: %d, EndReason: %s"), bSuccess, *EndReason.ToString());
	if (bSuccess)
	{
		if (InvasionEventData)
		{
			TriggerInvasionEvent_Internal(*InvasionEventData);
		}
		else
		{
			FNeonAIInvasionEventData EventData;
			EventData.EventTag = InvasionEventConfig.EventTag;
			EventData.Trigger = ChosenTriggerInvasionEventActor;
			EventData.Instigator = ChosenTriggerInvasionEventInstigator;
			if (EventData.Trigger.IsValid())
			{
				EventData.TriggerTransform = EventData.Trigger->GetActorTransform();
			}
			if (EventData.Instigator.IsValid())
			{
				EventData.InstigatorTransform = EventData.Instigator->GetActorTransform();
			}
			EventData.Magnitude = GetWorld()->GetNumPlayerControllers();
			TriggerInvasionEvent_Internal(EventData);
		}
	}
	
	bLastInvasionEventTriggerFailed = !bSuccess;
	
	LastInvasionEventTriggerTime = GetWorld() ? GetWorld()->GetTimeSeconds() : -1.f;
	ChosenTriggerInvasionEventActor = nullptr;
	ChosenTriggerInvasionEventInstigator = nullptr;
}

int32 UNeonAIInvasionSubsystem::GetChosenActorMaxTryTriggerInvasionEventTimes() const
{
	return 1;
}

void UNeonAIInvasionSubsystem::OnInvasionEventBegin(const FNeonAIInvasionEventData& EventData)
{
	if (!IsInInvasionEvent())
	{
		bInvasionEventActivate = true;
		NEON_UE_LOG(this, LogNeonAIInvasion, Display, TEXT("Invasion Event Begin: %s"), *EventData.EventTag.ToString());
	}
}

void UNeonAIInvasionSubsystem::OnInvasionEventEnd(const FNeonAIInvasionEventData& EventData)
{
	if (IsInInvasionEvent())
	{
		bInvasionEventActivate = false;
		LastInvasionEventTimeStamp = GetWorld()->GetTimeSeconds();
		NEON_UE_LOG(this, LogNeonAIInvasion, Display, TEXT("Delivery Invasion Event End: %s"), *EventData.EventTag.ToString());
	}
}
