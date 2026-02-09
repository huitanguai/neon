#include "NeonAIPerceptionComponent.h"

#include "AbilitySystem/LyraAbilitySystemComponent.h"
#include "AI/NeonAILog.h"
#include "AI/NeonAISettings.h"
#include "AI/Character/NeonAIController.h"
#include "AI/Data/DataAsset/NeonAIPerceptionConfigDataAsset.h"
#include "AI/Hatred/NeonAIHatredCommon.h"
#include "AI/Hatred/NeonAISense_Bait.h"
#include "AI/Subsystem/NeonAIStimulusSubsystem.h"
#include "Tools/NeonLogSetting.h"

static TAutoConsoleVariable<bool> CVarAIPerceptionHardResetSenseConfig(TEXT("neon.ai.perception.HardResetSenseConfig"), false, TEXT("When true, will hard reset sense config when behavior state changed."));

void UNeonAIPerceptionComponent::OnRegister()
{
	Super::OnRegister();
	NeonAIController = Cast<ANeonAIController>(GetOwner());
	if (NeonAIController)
	{
		NeonAIController->GetBehaviorChangeDelegate().AddUniqueDynamic(this, &UNeonAIPerceptionComponent::OnBehaviorStateChanged);
	}
}

void UNeonAIPerceptionComponent::OnUnregister()
{
	if (NeonAIController)
	{
		NeonAIController->GetBehaviorChangeDelegate().RemoveDynamic(this, &UNeonAIPerceptionComponent::OnBehaviorStateChanged);
	}
	NeonAIController = nullptr;
	bUseSkyEye = false;
	bSkyEyeRangeConsiderZ = false;
	Super::OnUnregister();
}

void UNeonAIPerceptionComponent::RegisterStimulus(AActor* Source, const FAIStimulus& Stimulus)
{
	// 当收到刷新感知信息时，修改ModifyTag
	if (IsValid(Source) && Stimulus.Type.IsValid())
	{
		FGameplayTag ModifyTag;
		if (Stimulus.StimulusModifyTag == NAME_None && IsPerceptionStimulusAffected(Source, Stimulus, ModifyTag))
		{
			FStimulusToProcess& StimulusToProcess = StimuliToProcess.Add_GetRef(FStimulusToProcess(Source, Stimulus));
			StimulusToProcess.Stimulus.StimulusModifyTag = ModifyTag.GetTagName();
			StimulusToProcess.Stimulus.SetExpirationAge(MaxActiveAge[int32(Stimulus.Type)]);
		}
		else
		{
			Super::RegisterStimulus(Source, Stimulus);
		}
	}
}

void UNeonAIPerceptionComponent::OnCachedPerceptionBeAffected(AActor* Source, const TSet<FAISenseID>& SenseIDs)
{
	if (!IsValid(Source) || SenseIDs.IsEmpty())
	{
		return;
	}

	const FActorPerceptionInfo* CachedPerceptionInfo = GetActorInfo(*Source);
	if (!CachedPerceptionInfo)
	{
		return;
	}

	UAIPerceptionSystem* PerceptionSystem = UAIPerceptionSystem::GetCurrent(GetWorld());
	if (!PerceptionSystem)
	{
		return;
	}

	FPerceptionListenerID ListenerID = GetListenerId();

	for (const FAIStimulus& Stimulus : CachedPerceptionInfo->LastSensedStimuli)
	{
		if (Stimulus.IsValid() && SenseIDs.Contains(Stimulus.Type))
		{
			FGameplayTag ModifyTag;
			if (IsPerceptionStimulusAffected(Source, Stimulus, ModifyTag))
			{
				if (ensureMsgf(ModifyTag.IsValid(), TEXT("ModifyTag should be valid")))
				{
					// TODO 修改为更正规的逻辑
					const UAISense& FakeSenseObject = *((const UAISense*)UNeonAISense_Bait::StaticClass()->GetDefaultObject());
					FAIStimulus NewStimulus(FakeSenseObject, Stimulus.Strength, Stimulus.StimulusLocation, Stimulus.ReceiverLocation);
					NewStimulus.Type = Stimulus.Type;
					NewStimulus.SetWantsNotifyOnlyOnValueChange(true);
					NewStimulus.StimulusModifyTag = ModifyTag.GetTagName();

					// 没有合适的接口为了不修改引擎，先使用此接口
					PerceptionSystem->RegisterDelayedStimulus(ListenerID, 0.f, Source, NewStimulus);
				}
			}
		}
	}
}

bool UNeonAIPerceptionComponent::IsPerceptionStimulusAffected(AActor* Source, const FAIStimulus& Stimulus,
                                                              FGameplayTag& ModifyTag) const
{
	if (UNeonAIStimulusSubsystem* StimulusSubsystem = GetWorld()->GetSubsystem<UNeonAIStimulusSubsystem>())
	{
		if (const FNeonAIStimulusModifyData* ModifyData = StimulusSubsystem->GetStimulusModifyData(Source, Stimulus.Type))
		{
			ModifyTag = ModifyData->GetModifyTag();
			return true;
		}
	}
	return false;
}

void UNeonAIPerceptionComponent::SetPerceptionConfig(UNeonAIPerceptionConfigDataAsset* InPerceptionConfig)
{
	if (!IsValid(InPerceptionConfig))
	{
		return;
	}

	if (InPerceptionConfig == PerceptionConfig)
	{
		return;
	}
	
	PerceptionConfig = InPerceptionConfig;
	FGameplayTag BehaviorTag = NeonAIController ? NeonAIController->GetBehaviorTag() : FGameplayTag();
	ApplyPerceptionConfig(BehaviorTag);
}

bool UNeonAIPerceptionComponent::IsTargetLocationInSkyEyeRange(const FVector& TargetLocation) const
{
	if (!bUseSkyEye)
	{
		return false;
	}

	const AAIController* AIController = AIOwner;
	if (!AIController)
	{
		return false;
	}

	APawn* Pawn = AIController->GetPawn();
	if (!Pawn)
	{
		return false;
	}

	float SkyEyeRangeSquared = SkyEyeRange * SkyEyeRange;
	FVector MyLocation = Pawn->GetPawnViewLocation();
	float DistanceSquared = bSkyEyeRangeConsiderZ ? FVector::DistSquared(MyLocation, TargetLocation) : FVector::DistSquared2D(MyLocation, TargetLocation);
	return DistanceSquared <= SkyEyeRangeSquared;
}

void UNeonAIPerceptionComponent::PrepareForGame(const ENeonPoolingRequestType PoolingRequestType)
{
	if (!IsRegistered())
	{
		RegisterComponent();
	}
}

void UNeonAIPerceptionComponent::PrepareForPooling(const ENeonPoolingRequestType PoolingRequestType)
{
	if (IsRegistered())
	{
		UnregisterComponent();
	}
}

void UNeonAIPerceptionComponent::OnBehaviorStateChanged(ANeonAIController* AIController, FGameplayTag LastBehavior,
	FGameplayTag NewBehavior)
{
	if (!PerceptionConfig)
	{
		return;
	}
	// 检测配置是否修改
	bool bLastBehaviorValid = LastBehavior.IsValid();
	bool bLastBehaviorHasSpecialConfig = PerceptionConfig->HasSensesConfigForBehavior(LastBehavior);
	bool bNewBehaviorHasSpecialConfig = PerceptionConfig->HasSensesConfigForBehavior(NewBehavior);
	// 如果行为有特殊配置，或者上一个行为有特殊配置，应用新的配置
	if (bNewBehaviorHasSpecialConfig || !bLastBehaviorValid || bLastBehaviorHasSpecialConfig)
	{
		ApplyPerceptionConfig(NewBehavior);
	}
}

void UNeonAIPerceptionComponent::ApplyPerceptionConfig(const FGameplayTag& BehaviorTag)
{
	if (!PerceptionConfig)
	{
		NEON_UE_LOG(this, LogNeonAIPerception, Log, TEXT(" %s PerceptionConfig is null"), *GetNameSafe(GetOwner()));
		return;
	}

	// 检查是否有行为感知配置
	FNeonAIPerceptionSenseConfig BehaviorSenseConfig = PerceptionConfig->GetSensesConfigForBehavior(BehaviorTag);

	UAIPerceptionSystem* AIPerceptionSys = UAIPerceptionSystem::GetCurrent(GetWorld());
	if (!AIPerceptionSys)
	{
		NEON_UE_LOG(this, LogNeonAIPerception, Warning, TEXT("%s has no AIPerceptionSystem"), *GetNameSafe(GetOwner()));	
		return;
	}

	// 记录旧配置的感知类型，方便后续清理
	TSet<FAISenseID> PreviousSenseIDs = AppliedSenseIDs;
	AppliedSenseIDs.Reset();
	TSet<FAISenseID> NewSenseIDs;

	// 清空配置
	SensesConfig.Empty();
	DominantSense = nullptr;
	PerceptionFilter.Clear();
	
	// 清理最大感知年龄配置，避免当新配置中缺少某些感知类型，但是最大感知年龄的存在使仇恨系统认为之前缓存的感知信息还有效
	for (int i = 0; i < MaxActiveAge.Num(); i++)
	{
		MaxActiveAge[i] = 0.f;
	}

	// 空配置表示清空感知
	if (BehaviorSenseConfig.SensesConfig.IsEmpty())
	{
		if (!PreviousSenseIDs.IsEmpty())
		{
			ExpireRemovedSenses(PreviousSenseIDs);
		}
		NEON_UE_LOG(this, LogNeonAIPerception, Warning, TEXT("%s has empty sense config for behavior %s, perception cleared"), *GetNameSafe(GetOwner()), *BehaviorTag.ToString());
		RequestStimuliListenerUpdate();
		return;
	}

	// 强制更新一次配置，保证感知配置没有任何残留
	if (CVarAIPerceptionHardResetSenseConfig.GetValueOnGameThread())
	{
		RequestStimuliListenerUpdate();
	}

	// 复制配置
	for (UAISenseConfig* TemplateConfig : BehaviorSenseConfig.SensesConfig)
	{
		if (IsValid(TemplateConfig))
		{
			const FAISenseID SenseID = TemplateConfig->GetSenseID();
			if (SenseID.IsValid())
			{
				NewSenseIDs.Add(SenseID);
			}
			UAISenseConfig* NewConfig = DuplicateObject<UAISenseConfig>(TemplateConfig, this);
			if (NewConfig)
			{
				// 刷新MaxAge配置
				ConfigureSense(*NewConfig);
				NEON_UE_LOG(this, LogNeonAIPerception, Verbose, TEXT("%s %s perception config applied"), *GetNameSafe(GetOwner()), *NewConfig->GetSenseName());
			}
		}
	}

	// 应用主感知配置
	if (IsValid(BehaviorSenseConfig.DominantSense))
	{
		SetDominantSense(BehaviorSenseConfig.DominantSense);
	}

	bUseSkyEye = BehaviorSenseConfig.bUseSkyEye;
	SkyEyeRange = BehaviorSenseConfig.SkyEyeRange;
	bSkyEyeRangeConsiderZ = BehaviorSenseConfig.bSkyEyeRangeConsiderZ;
	NEON_UE_LOG(this, LogNeonAIPerception, Log, TEXT("%s %s use sky eye %d, range %f, consider z %d"), *GetNameSafe(GetOwner()), *BehaviorTag.ToString(), bUseSkyEye, SkyEyeRange, bSkyEyeRangeConsiderZ);

	// 读取应用新配置，再次刷新一边新配置，同时会清理掉无效的旧配置
	RequestStimuliListenerUpdate();

	// 清理掉新配置中不存在的旧感知刺激，避免其缓存继续生效
	TSet<FAISenseID> RemovedSenseIDs = PreviousSenseIDs;
	for (const FAISenseID& SenseID : NewSenseIDs)
	{
		RemovedSenseIDs.Remove(SenseID);
	}
	if (!RemovedSenseIDs.IsEmpty())
	{
		ExpireRemovedSenses(RemovedSenseIDs);
	}
	AppliedSenseIDs = MoveTemp(NewSenseIDs);

	NEON_UE_LOG(this, LogNeonAIPerception, Log, TEXT("%s %s apply success"), *GetNameSafe(GetOwner()), *BehaviorTag.ToString());
}

void UNeonAIPerceptionComponent::ExpireRemovedSenses(const TSet<FAISenseID>& RemovedSenseIDs)
{
	if (RemovedSenseIDs.IsEmpty())
	{
		return;
	}

	for (FActorPerceptionContainer::TIterator It = GetPerceptualDataIterator(); It; ++It)
	{
		FActorPerceptionInfo& PerceptionInfo = It->Value;
		AActor* TargetActor = PerceptionInfo.Target.Get();
		if (!TargetActor)
		{
			continue;
		}

		for (FAIStimulus& Stimulus : PerceptionInfo.LastSensedStimuli)
		{
			if (Stimulus.IsValid() && RemovedSenseIDs.Contains(Stimulus.Type) && !Stimulus.IsExpired())
			{
				// 设置超时时间，等待下次AgeStimulus调用，将其标记为过期
				Stimulus.SetExpirationAge(0.f);
			}
		}
	}
}
