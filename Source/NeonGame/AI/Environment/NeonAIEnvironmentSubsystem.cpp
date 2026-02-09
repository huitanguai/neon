#include "AI/Environment/NeonAIEnvironmentSubsystem.h"

#include "AI/NeonAILog.h"
#include "AI/Environment/NeonAIEnvironmentInfluenceArea.h"
#include "AI/Environment/NeonAIEnvironmentSettings.h"
#include "AI/Environment/NeonAIEnvironmentTags.h"
#include "Engine/Engine.h"
#include "HAL/IConsoleManager.h"
#include "VisualLogger/VisualLogger.h"
#include "Tools/NeonLogSetting.h"

static TAutoConsoleVariable<bool> CVarNeonAIEnvironmentAffectSpawn(
	TEXT("Neon.AI.Environment.AffectSpawn"),
	true,
	TEXT("If false, the environment system will not affect AI spawning."));

UNeonAIEnvironmentSubsystem* UNeonAIEnvironmentSubsystem::Get(const UObject* WorldContextObject)
{
	if (UWorld* World = GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::LogAndReturnNull))
	{
		return World->GetSubsystem<UNeonAIEnvironmentSubsystem>();
	}
	return nullptr;
}

void UNeonAIEnvironmentSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	const UNeonAIEnvironmentSettings* Settings = UNeonAIEnvironmentSettings::Get();
	if (Settings)
	{
		InfluenceGridCellSize = Settings->InfluenceGridCellSize;
	}
	AreaGrid.Initialize(InfluenceGridCellSize);

	RefreshConfig();

	if (UGameplayMessageSubsystem::HasInstance(GetWorld()))
	{
		UGameplayMessageSubsystem& MessageSubsystem = UGameplayMessageSubsystem::Get(GetWorld());
		EnvironmentMessageHandle = MessageSubsystem.RegisterListener(FGameplayTag::RequestGameplayTag(NeonAIEnvironmentTags::Event_AI_Environment_StateChanged), this, &ThisClass::HandleEnvironmentMessage);
	}
}

void UNeonAIEnvironmentSubsystem::Deinitialize()
{
	if (UGameplayMessageSubsystem::HasInstance(GetWorld()))
	{
		UGameplayMessageSubsystem& MessageSubsystem = UGameplayMessageSubsystem::Get(GetWorld());
		MessageSubsystem.UnregisterListener(EnvironmentMessageHandle);
	}

	AreaEntries.Empty();
	AreaHandleMap.Empty();
	AreaGrid.Reset();
	PseudoRandomStates.Empty();
	RuleIndexByKey.Empty();
	ActiveEnvironmentTags.Reset();
	ActiveEnvironmentPriorities.Reset();
	CachedConfigAsset = nullptr;

	Super::Deinitialize();
}

bool UNeonAIEnvironmentSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	if (!Super::ShouldCreateSubsystem(Outer))
	{
		return false;
	}

	return K2_ShouldCreateSubsystem(Outer);
}

void UNeonAIEnvironmentSubsystem::RegisterInfluenceArea(ANeonAIEnvironmentInfluenceArea* Area)
{
	if (!Area)
	{
		return;
	}

	if (AreaHandleMap.Contains(Area))
	{
		UpdateInfluenceArea(Area);
		return;
	}

	const FBox Bounds = Area->GetWorldBounds();
	FNeonAIEnvironmentAreaHandle Handle = AreaHandleManager.GetNextHandle();

	FNeonAIEnvironmentAreaEntry Entry;
	Entry.Area = Area;
	Entry.Handle = Handle;
	Entry.Bounds = Bounds;
	Entry.Priority = Area->GetPriority();
	Entry.CellLocation = AreaGrid.Add(Handle, Bounds);

	AreaEntries.Add(Handle, Entry);
	AreaHandleMap.Add(Area, Handle);
}

void UNeonAIEnvironmentSubsystem::UnregisterInfluenceArea(ANeonAIEnvironmentInfluenceArea* Area)
{
	if (!Area)
	{
		return;
	}

	const FNeonAIEnvironmentAreaHandle* FoundHandle = AreaHandleMap.Find(Area);
	if (!FoundHandle)
	{
		return;
	}

	if (FNeonAIEnvironmentAreaEntry* Entry = AreaEntries.Find(*FoundHandle))
	{
		AreaGrid.Remove(Entry->Handle, Entry->CellLocation);
		AreaEntries.Remove(*FoundHandle);
	}

	AreaHandleManager.RemoveHandle(*FoundHandle);
	AreaHandleMap.Remove(Area);
}

void UNeonAIEnvironmentSubsystem::UpdateInfluenceArea(ANeonAIEnvironmentInfluenceArea* Area)
{
	if (!Area)
	{
		return;
	}

	const FNeonAIEnvironmentAreaHandle* FoundHandle = AreaHandleMap.Find(Area);
	if (!FoundHandle)
	{
		RegisterInfluenceArea(Area);
		return;
	}

	FNeonAIEnvironmentAreaEntry* Entry = AreaEntries.Find(*FoundHandle);
	if (!Entry)
	{
		return;
	}

	const FBox NewBounds = Area->GetWorldBounds();
	Entry->CellLocation = AreaGrid.Move(Entry->Handle, Entry->CellLocation, NewBounds);
	Entry->Bounds = NewBounds;
	Entry->Priority = Area->GetPriority();
}

void UNeonAIEnvironmentSubsystem::SetEnvironmentActive(const FGameplayTag EnvironmentTag, const bool bEnabled, int32 Priority)
{
	if (!EnvironmentTag.IsValid())
	{
		return;
	}

	if (bEnabled)
	{
		ActiveEnvironmentTags.AddTag(EnvironmentTag);
		ActiveEnvironmentPriorities.Add(EnvironmentTag, Priority);
	}
	else
	{
		ActiveEnvironmentTags.RemoveTag(EnvironmentTag);
		ActiveEnvironmentPriorities.Remove(EnvironmentTag);
	}
}

bool UNeonAIEnvironmentSubsystem::ShouldAffectSpawning(const FNeonAISpawnRuntimeParameters& RuntimeParams) const
{
	(void)RuntimeParams;
	return CVarNeonAIEnvironmentAffectSpawn.GetValueOnAnyThread();
}

FGameplayTag UNeonAIEnvironmentSubsystem::ResolveSpawnTag(const FGameplayTag& BaseSpawnTag, const FNeonAISpawnRuntimeParameters& RuntimeParams, bool& bOutOverridden)
{
	bOutOverridden = false;

	if (!ShouldAffectSpawning(RuntimeParams))
	{
		return BaseSpawnTag;
	}

	if (!BaseSpawnTag.IsValid())
	{
		return BaseSpawnTag;
	}

	if (RuntimeParams.bIgnoreEnvironmentOverride)
	{
		return BaseSpawnTag;
	}

	if (ActiveEnvironmentTags.IsEmpty())
	{
		return BaseSpawnTag;
	}

	const UNeonAIEnvironmentConfigDataAsset* Config = GetConfigAsset();
	if (!Config)
	{
		return BaseSpawnTag;
	}

	const FVector SpawnLocation = RuntimeParams.SpawnTransform.GetLocation();
	const ENeonAISpawnType SpawnType = RuntimeParams.SpawnType;

	// 按优先级从高到低排序；同优先级按 Tag 名字稳定排序，避免非确定性结果。
	TArray<FGameplayTag> EnvironmentTags;
	ActiveEnvironmentTags.GetGameplayTagArray(EnvironmentTags);
	EnvironmentTags.Sort([this](const FGameplayTag& A, const FGameplayTag& B)
	{
		const int32* PriorityA = ActiveEnvironmentPriorities.Find(A);
		const int32* PriorityB = ActiveEnvironmentPriorities.Find(B);
		const int32 ValueA = PriorityA ? *PriorityA : 1;
		const int32 ValueB = PriorityB ? *PriorityB : 1;
		if (ValueA != ValueB)
		{
			return ValueA > ValueB;
		}
		return A < B;
	});

	for (const FGameplayTag& EnvironmentTag : EnvironmentTags)
	{
		const FNeonAIEnvironmentSpawnRule* Rule = FindRule(EnvironmentTag, BaseSpawnTag);
		if (!Rule || !Rule->bEnabled || !Rule->OverrideSpawnTag.IsValid())
		{
			continue;
		}

		if (IsWeatherEnvironmentTag(EnvironmentTag))
		{
			if (!IsWeatherRuleAffectingLocation(EnvironmentTag, SpawnLocation))
			{
				continue;
			}
		}

		float Probability = Rule->DefaultProbability;
		if (const float* SpawnTypeProbability = Rule->SpawnTypeOverrides.Find(SpawnType))
		{
			Probability = *SpawnTypeProbability;
		}

		bool bForceOverride = false;
		int32 AreaOverrideIndex = INDEX_NONE;
		uint32 AreaOverrideSerial = 0;
		ANeonAIEnvironmentInfluenceArea* SelectedArea = nullptr;
		GetAreaOverrideProbability(SpawnLocation, EnvironmentTag, SpawnType, Probability, bForceOverride, AreaOverrideIndex, AreaOverrideSerial, SelectedArea);

		const bool bShouldOverride = bForceOverride
			? true
			: EvaluateProbability(EnvironmentTag, BaseSpawnTag, SpawnType, AreaOverrideIndex, AreaOverrideSerial, Probability, Rule->ProbabilityMode, Rule->BagSize);

		const UNeonAIEnvironmentSettings* Settings = UNeonAIEnvironmentSettings::Get();
		if (Settings && Settings->bEnableDebugLog)
		{
			NEON_UE_LOG(this, LogNeonAIEnvironment, Verbose, TEXT("Env override eval: Base=%s Env=%s SpawnType=%d Prob=%.3f Mode=%d Bag=%d Area=%s Force=%d Result=%d"),
				*BaseSpawnTag.ToString(),
				*EnvironmentTag.ToString(),
				static_cast<int32>(SpawnType),
				Probability,
				static_cast<int32>(Rule->ProbabilityMode),
				Rule->BagSize,
				*GetNameSafe(SelectedArea),
				bForceOverride,
				bShouldOverride);
		}

		if (bShouldOverride)
		{
			bOutOverridden = true;

			if (Settings && Settings->bEnableDebugLog)
			{
				NEON_UE_LOG(this, LogNeonAIEnvironment, Log, TEXT("Environment override spawn tag: %s -> %s, Env: %s, SpawnType: %d, Prob: %.3f, Area: %s"),
					*BaseSpawnTag.ToString(),
					*Rule->OverrideSpawnTag.ToString(),
					*EnvironmentTag.ToString(),
					static_cast<int32>(SpawnType),
					Probability,
					*GetNameSafe(SelectedArea));
			}

#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
			if (Settings && Settings->bEnableVisualLog)
			{
				UE_VLOG_LOCATION(this, LogNeonAI, Log, SpawnLocation, 50.f, FColor::Orange,
					TEXT("EnvOverride %s -> %s (%s)"), *BaseSpawnTag.ToString(), *Rule->OverrideSpawnTag.ToString(), *EnvironmentTag.ToString());
			}
#endif

			return Rule->OverrideSpawnTag;
		}
	}

	return BaseSpawnTag;
}

bool UNeonAIEnvironmentSubsystem::K2_ShouldCreateSubsystem_Implementation(UObject* Outer) const
{
	return false;
}

void UNeonAIEnvironmentSubsystem::FNeonAIEnvironmentPseudoRandomState::ResetBag(const float Probability, const int32 InBagSize)
{
	BagSize = FMath::Max(1, InBagSize);
	Bag.Reset(BagSize);
	Bag.AddZeroed(BagSize);

	const int32 SuccessCount = FMath::Clamp(FMath::RoundToInt(Probability * BagSize), 0, BagSize);
	for (int32 Index = 0; Index < SuccessCount; ++Index)
	{
		Bag[Index] = 1;
	}

	for (int32 Index = BagSize - 1; Index > 0; --Index)
	{
		const int32 SwapIndex = RandomStream.RandRange(0, Index);
		if (SwapIndex != Index)
		{
			Swap(Bag[Index], Bag[SwapIndex]);
		}
	}

	BagIndex = 0;
	LastProbability = Probability;
}

bool UNeonAIEnvironmentSubsystem::FNeonAIEnvironmentPseudoRandomState::Evaluate(const float Probability, const int32 InBagSize)
{
	if (Mode == ENeonAIEnvironmentProbabilityMode::TrueRandom)
	{
		return RandomStream.FRand() < Probability;
	}

	if (Mode == ENeonAIEnvironmentProbabilityMode::Accumulator)
	{
		// Accumulator: each failure adds probability; success happens once sum crosses 1, then we subtract 1 to carry remainder.
		Accumulator += Probability;
		if (Accumulator >= 1.f)
		{
			Accumulator -= 1.f;
			return true;
		}
		return false;
	}

	// PseudoBag: keep a fixed-size window with round(p * BagSize) successes, then shuffle for stable short-term distribution.
	const int32 TargetBagSize = FMath::Max(1, InBagSize);
	if (Bag.IsEmpty() || BagSize != TargetBagSize || !FMath::IsNearlyEqual(LastProbability, Probability))
	{
		ResetBag(Probability, TargetBagSize);
	}

	if (!Bag.IsValidIndex(BagIndex))
	{
		ResetBag(Probability, TargetBagSize);
	}

	const bool bResult = Bag.IsValidIndex(BagIndex) ? (Bag[BagIndex] != 0) : false;
	BagIndex++;
	if (BagIndex >= BagSize)
	{
		ResetBag(Probability, BagSize);
	}
	return bResult;
}

void UNeonAIEnvironmentSubsystem::RefreshConfig()
{
	CachedConfigAsset = nullptr;
	RuleIndexByKey.Empty();

	const UNeonAIEnvironmentSettings* Settings = UNeonAIEnvironmentSettings::Get();
	if (!Settings)
	{
		return;
	}

	if (Settings->EnvironmentConfig.IsNull())
	{
		return;
	}

	CachedConfigAsset = Settings->EnvironmentConfig.LoadSynchronous();
	if (!CachedConfigAsset)
	{
		return;
	}

	for (int32 Index = 0; Index < CachedConfigAsset->SpawnRules.Num(); ++Index)
	{
		const FNeonAIEnvironmentSpawnRule& Rule = CachedConfigAsset->SpawnRules[Index];
		if (!Rule.EnvironmentTag.IsValid() || !Rule.BaseSpawnTag.IsValid())
		{
			continue;
		}

		const FNeonAIEnvironmentRuleKey Key{Rule.EnvironmentTag, Rule.BaseSpawnTag};
		RuleIndexByKey.Add(Key, Index);
	}
}

const FNeonAIEnvironmentSpawnRule* UNeonAIEnvironmentSubsystem::FindRule(const FGameplayTag& EnvironmentTag, const FGameplayTag& BaseSpawnTag) const
{
	if (!CachedConfigAsset)
	{
		return nullptr;
	}

	const int32* IndexPtr = RuleIndexByKey.Find(FNeonAIEnvironmentRuleKey{EnvironmentTag, BaseSpawnTag});
	if (!IndexPtr)
	{
		return nullptr;
	}

	return CachedConfigAsset->SpawnRules.IsValidIndex(*IndexPtr) ? &CachedConfigAsset->SpawnRules[*IndexPtr] : nullptr;
}

const UNeonAIEnvironmentConfigDataAsset* UNeonAIEnvironmentSubsystem::GetConfigAsset() const
{
	if (!CachedConfigAsset)
	{
		const_cast<UNeonAIEnvironmentSubsystem*>(this)->RefreshConfig();
	}
	return CachedConfigAsset;
}

void UNeonAIEnvironmentSubsystem::HandleEnvironmentMessage(FGameplayTag EventTag, const FNeonAIEnvironmentStateMessage& Payload)
{
	(void)EventTag;

	if (!Payload.EnvironmentTag.IsValid())
	{
		NEON_UE_LOG(this, LogNeonAIEnvironment, Warning, TEXT("Environment tag is null"));
		return;
	}

	SetEnvironmentActive(Payload.EnvironmentTag, Payload.bEnabled, Payload.Priority);

	const UNeonAIEnvironmentSettings* Settings = UNeonAIEnvironmentSettings::Get();
	if (Settings && Settings->bEnableDebugLog)
	{
		NEON_UE_LOG(this, LogNeonAIEnvironment, Verbose, TEXT("Environment message: %s, Enabled=%d"), *Payload.EnvironmentTag.ToString(), Payload.bEnabled);
	}
}

bool UNeonAIEnvironmentSubsystem::GetAreaOverrideProbability(const FVector& Location, const FGameplayTag& EnvironmentTag, ENeonAISpawnType SpawnType, float& OutProbability, bool& bOutForceOverride, int32& OutAreaOverrideIndex, uint32& OutAreaOverrideSerial, ANeonAIEnvironmentInfluenceArea*& OutArea) const
{
	if (AreaEntries.IsEmpty())
	{
		return false;
	}

	TArray<FNeonAIEnvironmentAreaHandle> CandidateHandles;
	const FBox QueryBox(Location, Location);
	// Small query is enough (point look-up) and cheaper; ContainsLocation2D below still does exact filtering.
	AreaGrid.QuerySmall(QueryBox, CandidateHandles);

	if (CandidateHandles.IsEmpty())
	{
		return false;
	}

	TSet<FNeonAIEnvironmentAreaHandle> UniqueHandles;
	UniqueHandles.Reserve(CandidateHandles.Num());
	for (const FNeonAIEnvironmentAreaHandle& Handle : CandidateHandles)
	{
		UniqueHandles.Add(Handle);
	}

	const UNeonAIEnvironmentSettings* Settings = UNeonAIEnvironmentSettings::Get();

	// Deterministic ordering to avoid debug-only variance when multiple areas tie on priority and distance.
	// Can be disabled via settings to skip sort overhead on hot paths.
	TArray<FNeonAIEnvironmentAreaHandle> SortedHandles;
	const bool bDeterministicSelection = !Settings || Settings->bDeterministicAreaSelection;
	if (bDeterministicSelection)
	{
		SortedHandles.Reserve(UniqueHandles.Num());
		for (const FNeonAIEnvironmentAreaHandle& Handle : UniqueHandles)
		{
			SortedHandles.Add(Handle);
		}
		SortedHandles.Sort([](const FNeonAIEnvironmentAreaHandle& A, const FNeonAIEnvironmentAreaHandle& B)
		{
			if (A.GetIndex() != B.GetIndex())
			{
				return A.GetIndex() < B.GetIndex();
			}
			return A.GetSerialNumber() < B.GetSerialNumber();
		});
	}
	else
	{
		SortedHandles = UniqueHandles.Array();
	}

	bool bFound = false;
	int32 BestPriority = TNumericLimits<int32>::Min();
	float BestDistSq = TNumericLimits<float>::Max();

	for (const FNeonAIEnvironmentAreaHandle& Handle : SortedHandles)
	{
		const FNeonAIEnvironmentAreaEntry* Entry = AreaEntries.Find(Handle);
		if (!Entry || !Entry->Area.IsValid())
		{
			continue;
		}

		ANeonAIEnvironmentInfluenceArea* Area = Entry->Area.Get();
		if (!Area || !Area->IsEnabled() || !Area->ContainsLocation2D(Location))
		{
			continue;
		}

		float AreaProbability = 0.f;
		bool bForceOverride = false;
		if (!Area->GetProbabilityOverride(EnvironmentTag, SpawnType, AreaProbability, bForceOverride))
		{
			continue;
		}

		const float DistSq = FVector::DistSquared2D(Area->GetActorLocation(), Location);
		const bool bHigherPriority = Entry->Priority > BestPriority;
		const bool bSamePriorityCloser = Entry->Priority == BestPriority && DistSq < BestDistSq;
		const bool bSamePrioritySameDist = Entry->Priority == BestPriority && FMath::IsNearlyEqual(DistSq, BestDistSq);
		// Tie-breaker: when priority and distance are the same, prefer deterministic handle ordering.

		if (!bFound || bHigherPriority || bSamePriorityCloser || bSamePrioritySameDist)
		{
			bFound = true;
			BestPriority = Entry->Priority;
			BestDistSq = DistSq;
			OutProbability = AreaProbability;
			bOutForceOverride = bForceOverride;
			OutAreaOverrideIndex = Handle.GetIndex();
			OutAreaOverrideSerial = Handle.GetSerialNumber();
			OutArea = Area;

			if (Settings && Settings->bEnableDebugLog)
			{
				NEON_UE_LOG(this, LogNeonAIEnvironment, Verbose, TEXT("Env area override: Area=%s Priority=%d DistSq=%.1f Prob=%.3f Force=%d"),
					*GetNameSafe(OutArea),
					Entry->Priority,
					DistSq,
					OutProbability,
					bOutForceOverride);
			}
		}
	}

	return bFound;
}

bool UNeonAIEnvironmentSubsystem::EvaluateProbability(const FGameplayTag& EnvironmentTag, const FGameplayTag& BaseSpawnTag, ENeonAISpawnType SpawnType, int32 AreaOverrideIndex, uint32 AreaOverrideSerial, float Probability, ENeonAIEnvironmentProbabilityMode Mode, int32 BagSize)
{
	if (Probability <= 0.f)
	{
		return false;
	}
	if (Probability >= 1.f)
	{
		return true;
	}

	const UNeonAIEnvironmentSettings* Settings = UNeonAIEnvironmentSettings::Get();
	const int32 ResolvedBagSize = BagSize > 0 ? BagSize : (Settings ? Settings->DefaultBagSize : 10);
	const float CurrentTime = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;

	CleanupPseudoRandomStates(CurrentTime);

	const FNeonAIEnvironmentPseudoRandomKey Key{EnvironmentTag, BaseSpawnTag, SpawnType, AreaOverrideIndex, AreaOverrideSerial};
	FNeonAIEnvironmentPseudoRandomState& State = PseudoRandomStates.FindOrAdd(Key);
	if (State.Mode != Mode)
	{
		State.Mode = Mode;
		State.Bag.Reset();
		State.BagIndex = 0;
		State.Accumulator = 0.f;
		State.LastProbability = -1.f;
		State.bSeeded = false;
	}

	State.LastAccessTime = CurrentTime;
	if (!State.bSeeded)
	{
		const uint32 Seed = GetTypeHash(Key);
		State.RandomStream.Initialize(Seed != 0 ? Seed : 1u);
		State.bSeeded = true;
	}
	return State.Evaluate(Probability, ResolvedBagSize);
}

void UNeonAIEnvironmentSubsystem::CleanupPseudoRandomStates(const float CurrentTime)
{
	const UNeonAIEnvironmentSettings* Settings = UNeonAIEnvironmentSettings::Get();
	if (!Settings)
	{
		return;
	}

	const int32 MaxEntries = Settings->MaxPseudoRandomEntries;
	if (MaxEntries <= 0)
	{
		return;
	}

	const bool bNeedCleanup = CurrentTime >= NextPseudoRandomCleanupTime || PseudoRandomStates.Num() > MaxEntries;
	if (!bNeedCleanup)
	{
		return;
	}

	const float MaxAge = Settings->PseudoRandomEntryMaxAge;
	if (MaxAge > 0.f)
	{
		for (auto It = PseudoRandomStates.CreateIterator(); It; ++It)
		{
			if (CurrentTime - It->Value.LastAccessTime > MaxAge)
			{
				It.RemoveCurrent();
			}
		}
	}

	if (PseudoRandomStates.Num() > MaxEntries)
	{
		struct FStateRecord
		{
			FNeonAIEnvironmentPseudoRandomKey Key;
			float LastAccess = 0.f;
		};

		TArray<FStateRecord> Records;
		Records.Reserve(PseudoRandomStates.Num());
		for (const auto& Pair : PseudoRandomStates)
		{
			Records.Add(FStateRecord{Pair.Key, Pair.Value.LastAccessTime});
		}

		Records.Sort([](const FStateRecord& A, const FStateRecord& B)
		{
			return A.LastAccess < B.LastAccess;
		});

		int32 RemoveCount = PseudoRandomStates.Num() - MaxEntries;
		for (int32 Index = 0; Index < Records.Num() && RemoveCount > 0; ++Index)
		{
			PseudoRandomStates.Remove(Records[Index].Key);
			--RemoveCount;
		}
	}

	NextPseudoRandomCleanupTime = CurrentTime + Settings->PseudoRandomCleanupInterval;
}

bool UNeonAIEnvironmentSubsystem::IsWeatherRuleAffectingLocation_Implementation(const FGameplayTag& EnvironmentTag, const FVector& Location) const
{
	(void)EnvironmentTag;
	(void)Location;
	return true;
}

bool UNeonAIEnvironmentSubsystem::IsWeatherEnvironmentTag(const FGameplayTag& EnvironmentTag) const
{
	static const FGameplayTag WeatherRootTag = FGameplayTag::RequestGameplayTag(TEXT("AI.Environment.Weather"), false);
	if (WeatherRootTag.IsValid() && EnvironmentTag.MatchesTag(WeatherRootTag))
	{
		return true;
	}

	const FString TagString = EnvironmentTag.ToString();
	return TagString.StartsWith(TEXT("AI.Environment.Weather"));
}
