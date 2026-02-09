#include "NeonAIHatredScoreInstance.h"

#include "AIController.h"
#include "AI/NeonAILog.h"
#include "AI/Component/NeonAIHatredComponent.h"
#include "AI/Component/NeonAIInteractionTargetComponent.h"
#include "Character/LyraCharacter.h"
#include "Tools/NeonLogSetting.h"

FNeonAIHatredScoreContext FNeonAIHatredScoreInstance::MakeContext(const FNeonAIHatredScoreInstance* Instance, const FAISenseID& SenseID, const float DeltaTime, const float OldScore, const
                                                                  FGameplayTag& StimulusTag)
{
	FNeonAIHatredScoreContext Context;
	if (Instance && Instance->IsValidInstance())
	{
		Context.TargetActor = Instance->TargetActor;
		Context.HatredComponent = Instance->HatredComponent;
		if (Context.HatredComponent.IsValid())
		{
			Context.StimulusInfo.bHasSuccessfulSense = Instance->WasAnySenseSuccessfullySensed();
			Context.StimulusInfo.LastSuccessfulSenseTime = Instance->GetLastSuccessfulSenseTimeStamp();
			if (!Context.StimulusInfo.bHasSuccessfulSense) Context.StimulusInfo.bAnySenseBeenBlocked = Instance->WasAnySenseBlocked();

			// 是否不观测感知信息，部分Factor不会拥有SenseInfo
			if (!SenseID.IsValid())
			{
				Context.StimulusInfo.bJustSensed = Instance->WasAnyPerceptionInfoUpdated();
			}
			// 是否观测感知信息中的特定信道，从仇恨实例缓存中获取'
			else if (StimulusTag.IsValid())
			{
				if (const FNeonAIHatredCachedStimulusInfo* CachedStimulusInfo = Instance->GetSpecialCachedStimulusInfo(SenseID, StimulusTag))
				{
					Context.StimulusInfo = *CachedStimulusInfo;
				}
				else
				{
					// TODO 修改Instance创建流程，监听Tag
					Context.StimulusInfo.bJustSensed = false;
					//ensureMsgf(false, TEXT("FNeonAIHatredScoreInstance::MakeContext() StimulusTag: %s find invalid CachedStimulusInfo"), *StimulusTag.ToString());
				}
			}
			// 从感知信息下组件中获取缓存信息
			else if (auto StimulusPtr = Context.HatredComponent->GetTargetSenseStimulus(Context.TargetActor.Get(), SenseID))
			{
				Context.StimulusInfo.Stimulus = *StimulusPtr;
				Context.StimulusInfo.bJustSensed = Instance->StimulusUpdateFlags[SenseID];
			}
			// 异常状态打印日志
			else
			{
				NEON_UE_LOG(nullptr, LogNeonAIHatred, Warning, TEXT("FNeonAIHatredScoreInstance::MakeContext() called with invalid StimulusInfo HatredComponent: %s, TargetActor: %s, SenseID: %s"),
					*Instance->HatredComponent->GetName(), Instance->TargetActor.IsValid() ? *Instance->TargetActor.Get()->GetName() : TEXT("nullptr"), *SenseID.Name.ToString());
				Context.StimulusInfo.bJustSensed = false;
			}
		}
		else
		{
			ensureMsgf(false, TEXT("FNeonAIHatredScoreInstance::MakeContext() called with invalid HatredComponent"));
		}
		Context.DeltaTime = DeltaTime;
		Context.LastFactorScore = OldScore;
		Context.LastTotalScore = Instance->HatredScore;
		Context.IdentifyValue = Instance->HatredInfoPtr->IdentifyValuePercentage * Instance->HatredInfoPtr->MaxHatredValue * 0.01f;
		Context.IdentifyValue = FMath::Max(0.f, Context.IdentifyValue);
	}
	return Context;
}

FNeonAIHatredScoreInstance::FNeonAIHatredScoreInstance()
{
	bEnableTick = false;
	bHighestScoreTarget = false;
	TotalHatredFactorWeight = 1.f;
	LastKnownLocation = FAISystem::InvalidLocation;
	bActive = false;
	bInitialized = false;
	bOverIdentifyValue = false;
	bOverPerceivedValue = false;
	bBroadcastScoreOverIdentifyValue = false;
	bBroadcastScoreOverPerceivedValue = false;
	bHasPerceptionInfoUpdated = false;
	bHasCachedStimulusInfo = false;
	bAllSenseBlocked = false;
}

FNeonAIHatredScoreInstance::~FNeonAIHatredScoreInstance()
{
	Deinitialize();
}

void FNeonAIHatredScoreInstance::Initialize(UNeonAIHatredComponent* InHatredComponent, const UNeonAIHatredCalculateInfo* Info, const FGameplayTag& InHatredTag, AActor*
                                            InTargetActor)
{
	if (bInitialized) return;
	
	bInitialized = true;
	HatredTag = InHatredTag;
	HatredScore = 0.f;
	BroadcastHatredScore = 0.f;
	HatredComponent = InHatredComponent;
	HatredInfoPtr = Info;
	TargetActor = InTargetActor;
	AccumulatedDeltaTime = 0.f;
	AccumulatedIdentifyTime = 0.f;
	AccumulatedPerceivedTime = 0.f;
	BroadcastAccumulatedIdentifyTime = 0.f;
	BroadcastAccumulatedPerceivedTime = 0.f;

	if (!IsValidInstance())
	{
		ensureMsgf(false, TEXT("FNeonAIHatredScoreInstance::FNeonAIHatredScoreInstance() called with invalid HatredComponent or HatredInfoPtr"));
		return;
	}

	FAISenseID MaxSenseID = FAISenseID::InvalidID();
	TotalHatredFactorWeight = 0.f;
	for (auto& FactorPtr : HatredInfoPtr->HatredFactors)
	{
		if (!IsValid(FactorPtr))
		{
			continue;
		}

		bEnableTick |= FactorPtr.Get()->IsTickable();
		if (FactorPtr->ScoringMethod == ENeonAIHatredFactorScoringMethod::WeightedCalculation)
		{
			TotalHatredFactorWeight += FactorPtr.Get()->WeightModifier;
		}

		UNeonAIHatredFactorSenseBase* FactorSenseBase = Cast<UNeonAIHatredFactorSenseBase>(FactorPtr);
		if (FactorSenseBase && FactorSenseBase->ObservedSenseClass.Get())
		{
			FAISenseID FactorSenseID = UAISense::GetSenseID(FactorSenseBase->ObservedSenseClass);
			if (FactorSenseID.IsValid())
			{
				if (!MaxSenseID.IsValid() || FactorSenseID > MaxSenseID)
				{
					MaxSenseID = FactorSenseID;
				}
				
				// 处理是否要缓存数据
				if (FactorSenseBase->ObservedStimulusTag.IsValid())
				{
					SenseToObservedTags.FindOrAdd(FactorSenseID).ObservedTags.AddTag(FactorSenseBase->ObservedStimulusTag);
					// Cache stimulus info must set enable tick
					bEnableTick = true;
				}
				else
				{
					SenseToObservedTags.FindOrAdd(FactorSenseID).bHasNoneTagObservedFactor = true;
				}
			}
		}
	}
	
	if (MaxSenseID.IsValid())
	{
		StimulusUpdateFlags.Reset(MaxSenseID.Index + 1);
		StimulusUpdateFlags.Init(false, MaxSenseID.Index + 1);
	}
	CreateTimeStamp = HatredComponent->GetWorld()->TimeSeconds;
	LastPerceptionInfoUpdateTimeStamp = CreateTimeStamp;
	
	if (!HatredInfoPtr->bAutoActivate && !HatredInfoPtr->ActivateTags.IsEmpty())
	{
		bActive = false;
		BindPerceivedDelegate();
	}
	else
	{
		bActive = true;
	}
	if (TotalHatredFactorWeight <= 0.f)
	{
		TotalHatredFactorWeight = 1.f;
	}

	// Initialize TimeUntilNextUpdate with a random value for staggering
	TimeUntilNextUpdate = FMath::RandRange(0.f, HatredInfoPtr->UpdateInterval + HatredInfoPtr->UpdateIntervalRandomDeviation);
	// 填充为创建时间
	LastSuccessfulSenseTimeStamp = CreateTimeStamp;
	if (TargetActor.IsValid())
	{
		if (auto* InteractionComponent = UE::NeonAI::GetInteractionTargetComponent(TargetActor.Get()))
		{
			InteractionComponent->NotifyPerceptionDetected(HatredComponent->GetLocalPawn(), true, HatredTag);
		}
	}

	const float RandomTriggerEventTimeThreshold = FMath::RandRange(HatredInfoPtr->HatredTakeEffectRequiredAccumulatedTime.X, HatredInfoPtr->HatredTakeEffectRequiredAccumulatedTime.Y);
	SetTriggerEventTimeThreshold(RandomTriggerEventTimeThreshold);

	CalcHatredFactorExecutionOrder();
}

void FNeonAIHatredScoreInstance::Deinitialize()
{
	if (!bInitialized) return;
	
	bInitialized = false;
	UnBindPerceivedDelegate();

	// TODO: 当Actor EndPlay时统一一次性直接调用 InteractionComponent->NotifyPerceptionFinished避免多次反复调用影响性能
	// NotifyInteractionCompleted();
	TargetActor.Reset();
}

void FNeonAIHatredScoreInstance::BindPerceivedDelegate()
{
	if (IsValidInstance())
	{
		OnHatredPerceivedDelegateHandle = HatredComponent->GetOnHatredPerceivedDelegate().AddRaw(this, &FNeonAIHatredScoreInstance::OnHatredPerceivedEvent);
	}
}

void FNeonAIHatredScoreInstance::UnBindPerceivedDelegate()
{
	if (IsValidInstance())
	{
		if (OnHatredPerceivedDelegateHandle.IsValid())
		{
			HatredComponent->GetOnHatredPerceivedDelegate().Remove(OnHatredPerceivedDelegateHandle);
			OnHatredPerceivedDelegateHandle.Reset();
		}
	}
}

void FNeonAIHatredScoreInstance::NotifyInteractionCompleted()
{
	// 只有单个销毁仇恨实例时才调用
	if (IsValidInstance() && TargetActor.IsValid())
	{
		if (auto* InteractionComponent = UE::NeonAI::GetInteractionTargetComponent(TargetActor.Get()))
		{
			if (bOverIdentifyValue)
			{
				InteractionComponent->NotifyPerceptionIdentified(HatredComponent->GetLocalPawn(), false, HatredTag);
			}
			if (bOverPerceivedValue)
			{
				InteractionComponent->NotifyPerceptionPerceived(HatredComponent->GetLocalPawn(), false, HatredTag);
			}
			InteractionComponent->NotifyPerceptionDetected(HatredComponent->GetLocalPawn(), false, HatredTag);
		}
	}
}

void FNeonAIHatredScoreInstance::OnPerceptionInfoUpdate(const FActorPerceptionUpdateInfo& UpdateInfo)
{
	if (IsValidInstance() && SenseToObservedTags.Contains(UpdateInfo.Stimulus.Type))
	{
		if (TargetActor.IsValid() && UpdateInfo.Target.IsValid())
		{
			ensureMsgf(TargetActor == UpdateInfo.Target, TEXT("FNeonAIHatredScoreInstance::OnPerceptionInfoUpdate() called with different target actor"));
		}
		bool bHasFactorObservedNoneTag =  SenseToObservedTags[UpdateInfo.Stimulus.Type].bHasNoneTagObservedFactor;
		bool bFactorObservedTagMatch = UpdateInfo.Stimulus.Tag != NAME_None &&
			SenseToObservedTags[UpdateInfo.Stimulus.Type].ObservedTags.HasTagExact(FGameplayTag::RequestGameplayTag(UpdateInfo.Stimulus.Tag));
		
		const bool bPerceptionInfoModified = UpdateInfo.Stimulus.StimulusModifyTag != NAME_None;
		if (bPerceptionInfoModified && !CachedStimulusInfo.IsEmpty())
		{
			UpdateCachedStimulusInfoWhenSenseModify(UpdateInfo.Stimulus.Type, UpdateInfo.Stimulus.StimulusModifyTag);
		}
		
		if (bHasFactorObservedNoneTag || bFactorObservedTagMatch)
		{
			TargetActor = UpdateInfo.Target;
			TargetLocation = UpdateInfo.Stimulus.StimulusLocation;
			
			FAISenseID InfoSenseID = UpdateInfo.Stimulus.Type;
			LastPerceptionInfoUpdateTimeStamp = HatredComponent->GetWorld()->TimeSeconds;
			bHasPerceptionInfoUpdated = true;
			StimulusUpdateFlags[InfoSenseID.Index] = true;

			if (bFactorObservedTagMatch)
			{
				FNeonAIHatredCachedStimulusInfo NewCacheInfo = FNeonAIHatredCachedStimulusInfo(UpdateInfo.Stimulus, true);
				FGameplayTag ObservedTag = FGameplayTag::RequestGameplayTag(UpdateInfo.Stimulus.Tag);
				CachedStimulusInfo.FindOrAdd(InfoSenseID).FindOrAdd(ObservedTag) = NewCacheInfo;
				bHasCachedStimulusInfo = true;
			}
		}
	}
	else
	{
		ensureMsgf(false, TEXT("FNeonAIHatredScoreInstance::OnPerceptionInfoUpdate() called on invalid instance"));
	}
}

void FNeonAIHatredScoreInstance::OnHatredPerceivedEvent(const FGameplayTag EventTag,
	const FNeonAIHatredPerceivedEventData& HatredEventData)
{
	if (IsValidInstance())
	{
		if (!bActive && HatredInfoPtr->ActivateTags.HasTag(EventTag))
		{
			bActive = true;
			UnBindPerceivedDelegate();
		}
	}
	else if (bInitialized)
	{
		ensure(false);
		NEON_UE_LOG(nullptr, LogNeonAIHatred, Error, TEXT("FNeonAIHatredScoreInstance::OnHatredPerceivedEvent() called on invalid instance, HatredInfo: %d, HatredComponent: %d, TargetActor: %s"),
			HatredInfoPtr.IsValid() ? 1 : 0, HatredComponent.IsValid() ? 1 : 0, HatredEventData.TargetActor.IsValid() ? *HatredEventData.TargetActor->GetName() : TEXT("nullptr"));
	}
}

float FNeonAIHatredScoreInstance::CalculateAndCacheHatredFactor(UNeonAIHatredFactorBase* HatredFactor, const float DeltaTime)
{
	if (HatredFactor)
	{
		FAISenseID SenseID = FAISenseID::InvalidID();
		FGameplayTag ObservedStimulusTag = FGameplayTag::EmptyTag;
		if (UNeonAIHatredFactorSenseBase* FactorSenseBase = Cast<UNeonAIHatredFactorSenseBase>(HatredFactor))
		{
			if (FactorSenseBase->ObservedSenseClass.Get())
			{
				SenseID = UAISense::GetSenseID(FactorSenseBase->ObservedSenseClass);
			}
			ObservedStimulusTag = FactorSenseBase->ObservedStimulusTag;
		}
		
		bool bHasOldScore = HatredFactorRuntimeDatas.Contains(HatredFactor);
		ensureAlwaysMsgf(bHasOldScore, TEXT("FNeonAIHatredScoreInstance::CalculateAndCacheHatredFactor() called on factor without old score"));

		const FNeonAIHatredScoreContext Context = MakeContext(this, SenseID, DeltaTime, bHasOldScore ? HatredFactorRuntimeDatas[HatredFactor].Score : 0.f, ObservedStimulusTag);
		const float NewScore = HatredFactor->CalculateScore(Context);

		if (bHasOldScore)
		{
			HatredFactorRuntimeDatas[HatredFactor].Score = NewScore;
			HatredFactorRuntimeDatas[HatredFactor].bSenseBlocked = Context.IsSenseBlocked();
			HatredFactorRuntimeDatas[HatredFactor].bSenseModified = Context.IsSenseModified();
			HatredFactorRuntimeDatas[HatredFactor].bSenseSuccessful = !Context.IsSenseBlocked() && Context.StimulusInfo.Stimulus.WasSuccessfullySensed();
			if (HatredFactorRuntimeDatas[HatredFactor].bSenseSuccessful)
			{
				LastSuccessfulSenseTimeStamp = HatredComponent->GetWorld()->TimeSeconds;
			}

			// 计算广播分数
			if (HatredFactor->HasBroadcastScoreImplementation())
			{
				HatredFactorRuntimeDatas[HatredFactor].BroadcastScore = HatredFactor->CalculateBroadcastScore(Context);
			}
			else
			{
				HatredFactorRuntimeDatas[HatredFactor].BroadcastScore = NewScore;
			}
		}
		else
		{
			ensure(false);
			{
				FNeonAIHatredFactorRuntimeData RuntimeData;
				RuntimeData.Score = NewScore;
				RuntimeData.bSenseBlocked = Context.IsSenseBlocked();
				RuntimeData.bSenseModified = Context.IsSenseModified();
				HatredFactorRuntimeDatas[HatredFactor].bSenseSuccessful = !Context.IsSenseBlocked() && Context.StimulusInfo.Stimulus.WasSuccessfullySensed();
				HatredFactorRuntimeDatas.Add(HatredFactor, RuntimeData);
				if (HatredFactorRuntimeDatas[HatredFactor].bSenseSuccessful)
				{
					LastSuccessfulSenseTimeStamp = HatredComponent->GetWorld()->TimeSeconds;
				}
			}
		}
		return NewScore;
	}
	return 0.f;
}

float FNeonAIHatredScoreInstance::CalculateTotalHatredScore()
{
	if (ensureMsgf(IsValidInstance(), TEXT("FNeonAIHatredScoreInstance::CalculateTotalHatredScore() called on invalid instance")))
	{
		float NewHatredScore = 0.f;
		float NewBroadcastHatredScore = 0.f;
		const float MaxHatredScore = HatredInfoPtr->MaxHatredValue + (bHighestScoreTarget ? HatredInfoPtr->MaxHatredIncrement : 0.f);
		
		for (auto& [HatredFactorKey, FactorRuntimeData] : HatredFactorRuntimeDatas)
		{
			if (const UNeonAIHatredFactorBase* HatredFactor = HatredFactorKey.ResolveObjectPtr())
			{
				// 检测UnSenseFactor特定条件
				if (const UNeonAIHatredFactorUnSenseBase* UnSenseFactor = Cast<UNeonAIHatredFactorUnSenseBase>(HatredFactor))
				{
					// 是否需要前向分数才生效
					if (UnSenseFactor->bValidOnlyWhenForwardScoreGreaterThanZero)
					{
						if (NewHatredScore <= 0.f)
						{
							FactorRuntimeData.ContributionScore = 0.f;
							continue;
						}
					}
					// 是否需要任意感知信息激活才生效
					if (UnSenseFactor->bValidOnlyWhenAnySenseActive)
					{
						if (!WasAnySenseSuccessfullySensed())
						{
							FactorRuntimeData.ContributionScore = 0.f;
							continue;
						}
					}
				}
				if (HatredFactor->ScoringMethod == ENeonAIHatredFactorScoringMethod::WeightedCalculation)
				{
					const float FactorWeight = HatredFactor->WeightModifier / TotalHatredFactorWeight;
					FactorRuntimeData.ContributionScore = FactorRuntimeData.Score * FactorWeight;
					NewHatredScore += FactorRuntimeData.ContributionScore;
					FactorRuntimeData.BroadcastContributionScore = FactorRuntimeData.BroadcastScore * FactorWeight;
					NewBroadcastHatredScore += FactorRuntimeData.BroadcastContributionScore;
				}
				else if (HatredFactor->ScoringMethod == ENeonAIHatredFactorScoringMethod::AdditiveCalculation)
				{
					FactorRuntimeData.ContributionScore = FactorRuntimeData.Score;
					NewHatredScore += FactorRuntimeData.Score;
					FactorRuntimeData.BroadcastContributionScore = FactorRuntimeData.BroadcastScore;
					NewBroadcastHatredScore += FactorRuntimeData.BroadcastContributionScore;
				}
				else if (HatredFactor->ScoringMethod == ENeonAIHatredFactorScoringMethod::OverrideCalculation)
				{
					FactorRuntimeData.ContributionScore = FactorRuntimeData.Score - NewHatredScore;
					NewHatredScore = FactorRuntimeData.Score;
					FactorRuntimeData.BroadcastContributionScore = FactorRuntimeData.BroadcastScore - NewBroadcastHatredScore;
					NewBroadcastHatredScore = FactorRuntimeData.BroadcastContributionScore;
				}
			}
		}
		HatredScore = FMath::Min(NewHatredScore, MaxHatredScore);
		BroadcastHatredScore = FMath::Min(NewBroadcastHatredScore, MaxHatredScore);
	}
	return HatredScore;
}

void FNeonAIHatredScoreInstance::UpdatePerceivedState(const float DeltaTime)
{
	if (IsValidInstance())
	{
		const float IdentifyValue = FMath::Clamp(HatredInfoPtr->IdentifyValuePercentage * HatredInfoPtr->MaxHatredValue * 0.01f, 0.f, HatredInfoPtr->MaxHatredValue);
		bool bCurrentOverIdentifyValue = HatredScore > IdentifyValue;

		// 处理累积时间
		if (bCurrentOverIdentifyValue)
		{
			AccumulatedIdentifyTime += DeltaTime;
			bCurrentOverIdentifyValue = AccumulatedIdentifyTime >= TriggerIdentifyTimeThreshold;
		}
		else
		{
			AccumulatedIdentifyTime = 0.f;
		}
		
		if (bCurrentOverIdentifyValue != bOverIdentifyValue)
		{
			if (UNeonAIInteractionTargetComponent* InteractionTargetComponent = UE::NeonAI::GetInteractionTargetComponent(TargetActor.Get()))
			{
				InteractionTargetComponent->NotifyPerceptionIdentified(HatredComponent->GetLocalPawn(), bCurrentOverIdentifyValue, HatredTag);
			}
				
			if (bCurrentOverIdentifyValue && HatredInfoPtr->IdentifyEventTag.IsValid())
			{
				FNeonAIHatredPerceivedEventData EventData;
				EventData.HatredScore = HatredScore;
				EventData.TargetActor = TargetActor;
				EventData.TargetLocation = TargetLocation;
				EventData.PerceivedType = ENeonAIEnemyDetectionMode::Recognized;
				HatredComponent->OnReceivedHatredBucketPerceivedEvent(HatredInfoPtr->IdentifyEventTag, EventData);
			}
			bOverIdentifyValue = bCurrentOverIdentifyValue;
		}

		const float PerceivedValue = FMath::Clamp(HatredInfoPtr->PerceivedValuePercentage * HatredInfoPtr->MaxHatredValue * 0.01f, 0.f, HatredInfoPtr->MaxHatredValue);
		bool bCurrentOverPerceivedValue = HatredScore > PerceivedValue;

		// 处理累积时间
		if (bCurrentOverPerceivedValue)
		{
			AccumulatedPerceivedTime += DeltaTime;
			bCurrentOverPerceivedValue = AccumulatedPerceivedTime >= TriggerPerceivedTimeThreshold;
		}
		else
		{
			AccumulatedPerceivedTime = 0.f;
		}
		
		if (bCurrentOverPerceivedValue != bOverPerceivedValue)
		{
			if (UNeonAIInteractionTargetComponent* InteractionTargetComponent = UE::NeonAI::GetInteractionTargetComponent(TargetActor.Get()))
			{
				InteractionTargetComponent->NotifyPerceptionPerceived(HatredComponent->GetLocalPawn(), bCurrentOverPerceivedValue, HatredTag);
			}

			if (bCurrentOverPerceivedValue && HatredInfoPtr->PerceivedEventTag.IsValid())
			{
				FNeonAIHatredPerceivedEventData EventData;
				EventData.HatredScore = HatredScore;
				EventData.TargetActor = TargetActor;
				EventData.TargetLocation = TargetLocation;
				EventData.PerceivedType = ENeonAIEnemyDetectionMode::Perceived;
				HatredComponent->OnReceivedHatredBucketPerceivedEvent(HatredInfoPtr->PerceivedEventTag, EventData);
			}
		}
		bOverPerceivedValue = bCurrentOverPerceivedValue;
	}
}

void FNeonAIHatredScoreInstance::UpdateBroadcastPerceivedState(const float DeltaTime)
{
	if (IsValidInstance())
	{
		const float IdentifyValue = FMath::Clamp(HatredInfoPtr->IdentifyValuePercentage * HatredInfoPtr->MaxHatredValue * 0.01f, 0.f, HatredInfoPtr->MaxHatredValue);
		bool bCurrentOverIdentifyValue = BroadcastHatredScore > IdentifyValue;

		// 处理累积时间
		if (bCurrentOverIdentifyValue)
		{
			BroadcastAccumulatedIdentifyTime += DeltaTime;
			bCurrentOverIdentifyValue = BroadcastAccumulatedIdentifyTime >= TriggerIdentifyTimeThreshold;
		}
		else
		{
			BroadcastAccumulatedIdentifyTime = 0.f;
		}
		
		if (bCurrentOverIdentifyValue != bBroadcastScoreOverIdentifyValue)
		{
			if (bCurrentOverIdentifyValue && HatredInfoPtr->IdentifyEventTag.IsValid())
			{
				FNeonAIHatredPerceivedEventData EventData;
				EventData.HatredScore = HatredScore;
				EventData.TargetActor = TargetActor;
				EventData.TargetLocation = TargetLocation;
				EventData.PerceivedType = ENeonAIEnemyDetectionMode::Recognized;
				HatredComponent->OnReceivedHatredBucketBroadcastScorePerceivedEvent(HatredInfoPtr->IdentifyEventTag, EventData);
			}
			bBroadcastScoreOverIdentifyValue = bCurrentOverIdentifyValue;
		}

		const float PerceivedValue = FMath::Clamp(HatredInfoPtr->PerceivedValuePercentage * HatredInfoPtr->MaxHatredValue * 0.01f, 0.f, HatredInfoPtr->MaxHatredValue);
		bool bCurrentOverPerceivedValue = BroadcastHatredScore > PerceivedValue;

		// 处理累积时间
		if (bCurrentOverPerceivedValue)
		{
			BroadcastAccumulatedPerceivedTime += DeltaTime;
			bCurrentOverPerceivedValue = BroadcastAccumulatedPerceivedTime >= TriggerPerceivedTimeThreshold;
		}
		else
		{
			BroadcastAccumulatedPerceivedTime = 0.f;
		}
		
		if (bCurrentOverPerceivedValue != bBroadcastScoreOverPerceivedValue)
		{
			if (bCurrentOverPerceivedValue && HatredInfoPtr->PerceivedEventTag.IsValid())
			{
				FNeonAIHatredPerceivedEventData EventData;
				EventData.HatredScore = HatredScore;
				EventData.TargetActor = TargetActor;
				EventData.TargetLocation = TargetLocation;
				EventData.PerceivedType = ENeonAIEnemyDetectionMode::Perceived;
				HatredComponent->OnReceivedHatredBucketBroadcastScorePerceivedEvent(HatredInfoPtr->PerceivedEventTag, EventData);
			}
		}
		bBroadcastScoreOverPerceivedValue = bCurrentOverPerceivedValue;
	}
}

bool FNeonAIHatredScoreInstance::WasAnyStimulusSuccessfullySensed() const
{
	if (IsValidInstance())
	{
		if (bHasCachedStimulusInfo)
		{
			for (const auto& [SenseID, TagToCachedInfo] : CachedStimulusInfo)
			{
				for (const auto& [Tag, CachedInfo] : TagToCachedInfo)
				{
					if (CachedInfo.Stimulus.WasSuccessfullySensed())
					{
						return true;
					}
				}
			}
		}
		return HatredComponent->WasHatredTagTargetAnyStimulusSuccessfullySensed(HatredTag, TargetActor.Get());
	}
	return false;
}

bool FNeonAIHatredScoreInstance::WasAnySenseBlocked() const
{
	bool bAnyBlocked = false;
	for (const auto& [HatredFactorKey, FactorRuntimeData] : HatredFactorRuntimeDatas)
	{
		if (UNeonAIHatredFactorSenseBase* FactorSenseBase = Cast<UNeonAIHatredFactorSenseBase>(HatredFactorKey.ResolveObjectPtr()))
		{
			bAnyBlocked |= FactorRuntimeData.bSenseBlocked;

			if (bAnyBlocked)
			{
				break;
			}
		}
	}
	return bAnyBlocked;
}

bool FNeonAIHatredScoreInstance::WasAnyPerceptionInfoUpdated() const
{
	for (const auto& SenseUpdateFlag : StimulusUpdateFlags)
	{
		if (SenseUpdateFlag)
		{
			return true;
		}
	}
	return false;
}

bool FNeonAIHatredScoreInstance::WasAnySenseSuccessfullySensed() const
{
	for (const auto& [FactorKey, FactorRuntimeData] : HatredFactorRuntimeDatas)
	{
		if (FactorRuntimeData.bSenseSuccessful)
		{
			return true;
		}
	}
	return false;
}

const FNeonAIHatredCachedStimulusInfo* FNeonAIHatredScoreInstance::GetSpecialCachedStimulusInfo(
	const FAISenseID& SenseID,
	const FGameplayTag& StimulusTag) const
{
	if (bHasCachedStimulusInfo && SenseID.IsValid() && StimulusTag.IsValid())
	{
		if (CachedStimulusInfo.Contains(SenseID))
		{
			if (CachedStimulusInfo[SenseID].Contains(StimulusTag))
			{
				return &CachedStimulusInfo[SenseID][StimulusTag];
			}
		}
	}
	return nullptr;
}

void FNeonAIHatredScoreInstance::UpdateCachedStimulusInfoWhenSenseModify(const FAISenseID& SenseID, FName ModifyTagName)
{
	if (CachedStimulusInfo.Contains(SenseID) && !CachedStimulusInfo[SenseID].IsEmpty())
	{
		for (auto& [Tag, Info] : CachedStimulusInfo[SenseID])
		{
			if (Info.Stimulus.StimulusModifyTag != ModifyTagName)
			{
				Info.Stimulus.StimulusModifyTag = ModifyTagName;
			}
			else
			{
				break;
			}
		}
	}
}

void FNeonAIHatredScoreInstance::SetTriggerEventTimeThreshold(const float Threshold)
{
	TriggerIdentifyTimeThreshold = Threshold;
	TriggerPerceivedTimeThreshold = Threshold;
}

FString FNeonAIHatredScoreInstance::GetDebugString() const
{
	FString DebugInfo;
	if (IsValidInstance() && IsActive())
	{
		const bool bIsValid = IsValidInstance();
		DebugInfo += FString::Printf(TEXT("    Target: %s bValid: %d \n"), TargetActor.IsValid() ? *TargetActor.Get()->GetName() : TEXT("None"), bIsValid);
		DebugInfo += FString::Printf(TEXT("    HatredScore: %.2f\n"), HatredScore);
		for (const auto& [HatredFactorKey, FactorRuntimeData] : HatredFactorRuntimeDatas)
		{
			const UNeonAIHatredFactorBase* HatredFactor = HatredFactorKey.ResolveObjectPtr();
			if (ensureAlways(HatredFactor != nullptr))
			{
				FString ScoringMethodEnumStr = StaticEnum<ENeonAIHatredFactorScoringMethod>()->GetNameStringByIndex(static_cast<int>(HatredFactor->ScoringMethod));
				FString ExecutionOrderEnumStr = StaticEnum<ENeonAIHatredFactorExecutionOrder>()->GetNameStringByIndex(static_cast<int>(HatredFactor->ExecutionOrder));
				// DebugInfo += FString::Printf(TEXT("    %s: %.2f  Weighted: %.2f\n"), *HatredFactor.ResolveObjectPtr()->GetName(), HatredFactorScore, HatredFactorScore * HatredFactor.ResolveObjectPtr()->WeightModifier / TotalHatredFactorWeight);
				DebugInfo += FString::Printf(TEXT("    %s: %.2f  \t\tContributionScore: %.2f  \tScoringMethod: %s  \tExecutionOrder: %s\n"), *HatredFactor->GetName(), FactorRuntimeData.Score, FactorRuntimeData.ContributionScore, *ScoringMethodEnumStr, *ExecutionOrderEnumStr);
			}
		}
		if (bIsValid)
		{
			const float MaxHatredValue = IsHighestScoreTarget() ? HatredInfoPtr->MaxHatredValue + HatredInfoPtr->MaxHatredIncrement : HatredInfoPtr->MaxHatredValue;
			DebugInfo += FString::Printf(TEXT("    PerceivedValue: %.2f \n"), MaxHatredValue * HatredInfoPtr->PerceivedValuePercentage * 0.01f);
			DebugInfo += FString::Printf(TEXT("    IdentifyValue: %.2f \n"), MaxHatredValue * HatredInfoPtr->IdentifyValuePercentage * 0.01f);
		}
		DebugInfo += FString::Printf(TEXT("    IsHighestScoreTarget: %s\n"), IsHighestScoreTarget() ? TEXT("True") : TEXT("False"));
		DebugInfo += FString::Printf(TEXT("    IsActive: %s\n"), IsActive() ? TEXT("True") : TEXT("False"));
		DebugInfo += TEXT("\n");
	}
	return DebugInfo;
}

bool FNeonAIHatredScoreInstance::IsExpired() const
{
	if (IsValidInstance() && TargetActor.IsValid())
	{
		// 死亡的目标认为是无效的
		if (INeonDamageHandlerInterface* DamageHandlerInterface = Cast<INeonDamageHandlerInterface>(TargetActor.Get()))
		{
			if (!DamageHandlerInterface->IsAlive())
			{
				return true;
			}
		}

		// 倒地状态的目标认为是无效的
		if (const ANeonCharacterBase* CharacterBase = Cast<ANeonCharacterBase>(TargetActor.Get()))
		{
			if (CharacterBase->IsDowned())
			{
				return true;
			}
		}
		
		if (WasAnyStimulusSuccessfullySensed())
		{
			return false;
		}

		bool bTimeExpired = LastSuccessfulSenseTimeStamp > 0.f ? HatredComponent->GetWorld()->GetTimeSeconds() - LastSuccessfulSenseTimeStamp > HatredInfoPtr->ExpireTime : true;
		bool bLocationExpired = true;
		if (AAIController* AIController = Cast<AAIController>(HatredComponent->GetOwner()))
		{
			if (APawn* Pawn = Cast<APawn>(AIController->GetPawn()))
			{
				if (FAISystem::IsValidLocation(LastKnownLocation))
				{
					const FVector PawnLocation = Pawn->GetActorLocation();
					if (FVector::Dist(PawnLocation, LastKnownLocation) < HatredInfoPtr->ExpireRange)
					{
						bLocationExpired = false;
					}
				}
			}
		}
		return bTimeExpired && bLocationExpired;
	}
	return true;
}

bool FNeonAIHatredScoreInstance::ShouldTick() const
{
	if (IsActive())
	{
		if (bEnableTick || (bHasPerceptionInfoUpdated || TriggerIdentifyTimeThreshold > 0.f)) // 存在EventDelay的需要Tick计算
		{
			return true;
		}
	}
	return false;
}

void FNeonAIHatredScoreInstance::Tick(const float DeltaTime)
{
	TRACE_CPUPROFILER_EVENT_SCOPE(NeonAIHatredScoreInstance::Tick);
	if (IsActive() && IsValidInstance())
	{
		// Performance Tuning: Time Slicing
		TimeUntilNextUpdate -= DeltaTime;
		AccumulatedDeltaTime += DeltaTime;
		if (TimeUntilNextUpdate > 0.f)
		{
			return; // Skip update if time hasn't elapsed
		}

		// Reset timer for next update
		const float BaseInterval = HatredInfoPtr->UpdateInterval;
		const float RandomDeviation = HatredInfoPtr->UpdateIntervalRandomDeviation;
		TimeUntilNextUpdate = BaseInterval + FMath::RandRange(-RandomDeviation, RandomDeviation);
		TimeUntilNextUpdate = FMath::Max(0.f, TimeUntilNextUpdate); // Ensure non-negative interval
		// TODO 对于原生不需要Tick的Factor，使用另外的频率更新
		// Performance Tuning End

		// Original Tick logic starts here
		if (!TargetActor.IsValid())
		{
			if (bHasPerceptionInfoUpdated)
			{
				bHasPerceptionInfoUpdated = false;
			}
			return;
		}

		if (bHasPerceptionInfoUpdated)
		{
			bHasPerceptionInfoUpdated = false;
		}
		
		bool bMaybeUpdate = false;
		
		for (int32 i = 0; i < HatredFactorExecutionOrders.Num(); i++)
		{
			const int32 FactorIndex = HatredFactorExecutionOrders[i];
			if (!ensureAlways(FactorIndex >= 0 && FactorIndex < HatredInfoPtr->HatredFactors.Num()))
			{
				continue;
			}
			
			if (UNeonAIHatredFactorBase* HatredFactor = HatredInfoPtr->HatredFactors[FactorIndex])
			{
				if (UNeonAIHatredFactorSenseBase* HatredFactorSenseBase = Cast<UNeonAIHatredFactorSenseBase>(HatredFactor))
				{
					if (HatredFactorSenseBase->IsTickable() && HatredFactorSenseBase->bUpdateTargetLocationWhenTick && HatredFactorSenseBase->ObservedSenseClass.Get())
					{
						const FAISenseID SenseID = UAISense::GetSenseID(HatredFactorSenseBase->ObservedSenseClass);
						if (const FNeonAIHatredCachedStimulusInfo* CachedStimulus = GetSpecialCachedStimulusInfo(SenseID, HatredFactorSenseBase->ObservedStimulusTag))
						{
							if (HatredFactorSenseBase->UpdateTargetLocation(TargetActor.Get(), CachedStimulus->Stimulus, TargetLocation))
							{
								// 更新成功
							}
						}
						else if (auto StimulusPtr = HatredComponent->GetTargetSenseStimulus(TargetActor.Get(), SenseID))
						{
							if (HatredFactorSenseBase->UpdateTargetLocation(TargetActor.Get(), *StimulusPtr, TargetLocation))
							{
								// 更新成功
							}
						}
					}
				}
				if (HatredFactor->IsTickable() || IsFactorInfoUpdated(HatredFactor))
				{
					bMaybeUpdate = true;
					CalculateAndCacheHatredFactor(HatredFactor, AccumulatedDeltaTime);
				}
			}
		}

		if (bMaybeUpdate)
		{
			CalculateTotalHatredScore();
		}
		
		UpdatePerceivedState(DeltaTime);
		UpdateBroadcastPerceivedState(DeltaTime);

		for (int i = 0; i < StimulusUpdateFlags.Num(); i++)
		{
			StimulusUpdateFlags[i] = false;
		}

		if (bHasCachedStimulusInfo)
		{
			bool bHasUnExpiredStimulus = false;
			for (auto& [SenseID, TagToCachedInfo] : CachedStimulusInfo)
			{
				for (auto& [Tag, CachedInfo] : TagToCachedInfo)
				{
					CachedInfo.bJustSensed = false;
					const bool bWasExpired = CachedInfo.Stimulus.IsExpired();
					if (CachedInfo.Stimulus.AgeStimulus(AccumulatedDeltaTime))
					{
						bHasUnExpiredStimulus = true;
					}
					else if (!bWasExpired)
					{
						// 过期
						CachedInfo.Stimulus.MarkExpired();
						StimulusUpdateFlags[SenseID] = true;
					}
					
				}
			}
			// 先不更新bHasCachedStimulusInfo属性
			// bHasCachedStimulusInfo = bHasUnExpiredStimulus;
		}
	}
	AccumulatedDeltaTime = 0.f;
}

bool FNeonAIHatredScoreInstance::IsFactorInfoUpdated(UNeonAIHatredFactorBase* Factor) const
{
	if (UNeonAIHatredFactorSenseBase* FactorSenseBase = Cast<UNeonAIHatredFactorSenseBase>(Factor))
	{
		if (FactorSenseBase && FactorSenseBase->ObservedSenseClass.Get())
		{
			FAISenseID SenseID = UAISense::GetSenseID(FactorSenseBase->ObservedSenseClass);
			if (StimulusUpdateFlags.Num() > SenseID.Index)
			{
				return StimulusUpdateFlags[SenseID.Index] != 0;
			}
		}
	}
	return false;
}

bool FNeonAIHatredScoreInstance::IsValidHatredTarget(const ENeonAIEnemyDetectionMode DetectionMode, const bool bCheckTargetValid) const
{
	if (IsValidInstance() && IsActive() && (!bCheckTargetValid || TargetActor.IsValid()))
	{
		bool bValidHatredTarget = false;
		if (DetectionMode == ENeonAIEnemyDetectionMode::Recognized && IsOverIdentifyValue())
		{
			bValidHatredTarget = true;
		}
		else if (DetectionMode == ENeonAIEnemyDetectionMode::Perceived && IsOverPerceivedValue())
		{
			bValidHatredTarget = true;
		}
		else if (DetectionMode == ENeonAIEnemyDetectionMode::Detected)
		{
			bValidHatredTarget = true;
		}
		
		if (bValidHatredTarget)
		{
			FNeonAIHatredTargetCandidateInfo CandidateInfo;
			CandidateInfo.CandidateActor = TargetActor.Get();
			CandidateInfo.CandidateScore = HatredScore;
			CandidateInfo.CandidateType = HatredTag;
			if (!HatredComponent->IsActorPassHatredTargetFilter(CandidateInfo))
			{
				bValidHatredTarget = false;
			}
		}
		
		return bValidHatredTarget;
	}
	return false;
}

void FNeonAIHatredScoreInstance::CalcHatredFactorExecutionOrder()
{
	if (HatredInfoPtr.IsValid())
	{
		HatredFactorExecutionOrders.Reset();
		HatredFactorRuntimeDatas.Reset();

		// 收集所有有效因子的下标
		for (int32 i = 0; i < HatredInfoPtr->HatredFactors.Num(); i++)
		{
			if (IsValid(HatredInfoPtr->HatredFactors[i]))
			{
				HatredFactorExecutionOrders.Add(i);
			}
		}

		// 根据执行顺序对下标进行排序
		HatredFactorExecutionOrders.Sort([this](const int32& A, const int32& B) {
			// 确保下标有效
			if (A >= 0 && A < HatredInfoPtr->HatredFactors.Num() && 
				B >= 0 && B < HatredInfoPtr->HatredFactors.Num())
			{
				UNeonAIHatredFactorBase* FactorA = HatredInfoPtr->HatredFactors[A];
				UNeonAIHatredFactorBase* FactorB = HatredInfoPtr->HatredFactors[B];
				
				if (IsValid(FactorA) && IsValid(FactorB))
				{
					// 按照执行顺序枚举值降序排列
					return FactorA->ExecutionOrder >= FactorB->ExecutionOrder;
				}
			}
			// 无效情况下保持原有顺序
			return A < B;
		});

		for (int32 HatredFactorExecutionOrder : HatredFactorExecutionOrders)
		{
			if (HatredInfoPtr->HatredFactors.IsValidIndex(HatredFactorExecutionOrder))
			{
				if (UNeonAIHatredFactorBase* HatredFactor = HatredInfoPtr->HatredFactors[HatredFactorExecutionOrder])
				{
					HatredFactorRuntimeDatas.Add(HatredFactor, FNeonAIHatredFactorRuntimeData());
				}
			}
			else
			{
				NEON_UE_LOG(nullptr, LogNeonAIHatred, Fatal, TEXT("FNeonAIHatredScoreInstance::CalcHatredFactorExecutionOrder() called on factor without old score"));
			}
		}
	}
}
