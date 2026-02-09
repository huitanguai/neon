#include "NeonAIHatredFactor.h"

#include "BlueprintNodeHelpers.h"
#include "NeonAISense_Bait.h"
#include "AbilitySystem/LyraAbilitySystemComponent.h"
#include "AI/NeonAILog.h"
#include "AI/Component/NeonAIHatredComponent.h"
#include "Character/LyraHealthComponent.h"
#include "Curves/CurveFloat.h"
#include "Engine/BlueprintGeneratedClass.h"
#include "GameFramework/Controller.h"
#include "GameFramework/Pawn.h"
#include "Perception/AISense_Damage.h"
#include "Perception/AISense_Hearing.h"
#include "Perception/AISense_Sight.h"
#include "Perception/AISense_Team.h"
#include "Tools/NeonLogSetting.h"

bool FNeonAIHatredScoreContext::IsValidContext() const
{
	return ensureMsgf(HatredComponent.Get() && HatredComponent->GetLocalPawn(), TEXT("HatredComponent is invalid"));
}

UNeonAIHatredFactorBase::UNeonAIHatredFactorBase(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	bDistanceConsiderZ = true;

	const UClass* StopedClass = UNeonAIHatredFactorBase::StaticClass();
	{
		static FName FuncName = FName(TEXT("CalculateBroadcastScore"));
		bHasBroadcastScoreImplementation = BlueprintNodeHelpers::HasBlueprintFunction(FuncName, *this, *StopedClass);
	}

	{
		static FName FuncName = FName(TEXT("InternalCalculateBroadcastScore"));
		bHasBroadcastScoreImplementation = BlueprintNodeHelpers::HasBlueprintFunction(FuncName, *this, *StopedClass);
	}
}

#if WITH_EDITOR
void UNeonAIHatredFactorBase::PostEditChangeProperty(struct FPropertyChangedEvent& PropertyChangedEvent)
{
	UObject::PostEditChangeProperty(PropertyChangedEvent);
}
#endif

float UNeonAIHatredFactorBase::CalculateScore(const FNeonAIHatredScoreContext& ScoreContext) const
{
	float RawScore = InternalCalculateScore(ScoreContext);
	
	return FMath::Clamp(RawScore, 0.f, MaxValue) * ScoreModifier;
}

float UNeonAIHatredFactorBase::CalculateBroadcastScore(const FNeonAIHatredScoreContext& ScoreContext) const
{
	float RawScore = InternalCalculateBroadcastScore(ScoreContext);
	return FMath::Clamp(RawScore, 0.f, MaxValue) * ScoreModifier;
}

float UNeonAIHatredFactorBase::InternalCalculateScore_Implementation(
	const FNeonAIHatredScoreContext& ScoreContext) const
{
	return 0.f;
}

float UNeonAIHatredFactorBase::InternalCalculateBroadcastScore_Implementation(
	const FNeonAIHatredScoreContext& ScoreContext) const
{
	return 0.f;
}

float UNeonAIHatredFactorBase::CalcToTargetDistance(const FNeonAIHatredScoreContext& ScoreContext, const bool bConsiderZ)
{
	float Distance = 0.f;
	if (ScoreContext.IsValidContext())
	{
		const FVector MyLocation = ScoreContext.HatredComponent->GetLocalPawn()->GetActorLocation();
		const FVector TargetLocation = ScoreContext.TargetActor.Get() ? ScoreContext.TargetActor->GetActorLocation() : ScoreContext.StimulusInfo.Stimulus.StimulusLocation;
		if (FAISystem::IsValidLocation(TargetLocation))
		{
			Distance = bConsiderZ ? FVector::Dist(MyLocation, TargetLocation) : FVector::DistXY(MyLocation, TargetLocation);
		}
	}
	return Distance;
}

UNeonAIHatredFactorSenseBase::UNeonAIHatredFactorSenseBase(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	ExecutionOrder = ENeonAIHatredFactorExecutionOrder::High;

	bShouldCacheStimulusInfo = false;
	bUpdateTargetLocationWhenTick = false;
	bEnablePerceptionModify = false;
}

float UNeonAIHatredFactorSenseBase::CalculateScore(const FNeonAIHatredScoreContext& ScoreContext) const
{
	float RawScore = InternalCalculateScore(ScoreContext);

	// 感知信息被阻挡时，直接返回0
	if (ScoreContext.IsSenseBlocked())
	{
		RawScore = 0.f;
	}
	else if (ShouldUsePerceptionModifier(ScoreContext, RawScore))
	{
		float ModifiedScore = 0.f;
		if (ProcessPerceptionModifier(ScoreContext, RawScore, ModifiedScore))
		{
			RawScore = ModifiedScore;
		}
	}
	
	return FMath::Clamp(RawScore, 0.f, MaxValue) * ScoreModifier;
}

bool UNeonAIHatredFactorSenseBase::ShouldUsePerceptionModifier(const FNeonAIHatredScoreContext& ScoreContext,
	const float NewScore) const
{
	return bEnablePerceptionModify && ScoreContext.StimulusInfo.Stimulus.StimulusModifyTag != NAME_None;
}

bool UNeonAIHatredFactorSenseBase::ProcessPerceptionModifier_Implementation(const FNeonAIHatredScoreContext& ScoreContext,
	const float NewScore, float& OutScore) const
{
	FGameplayTag PerceptionModifyTag = FGameplayTag::RequestGameplayTag(ScoreContext.StimulusInfo.Stimulus.StimulusModifyTag, false);
	if (PerceptionModifyTag.IsValid())
	{
		for (const auto& PerceptionModifyInfo : PerceptionModifyInfos)
		{
			if (PerceptionModifyInfo.PerceptionModifyTags.HasTag(PerceptionModifyTag))
			{
				OutScore = NewScore * PerceptionModifyInfo.ScoreModifier;
				return true;
			}
		}
	}
	return false;
}

bool UNeonAIHatredFactorSenseBase::UpdateTargetLocation_Implementation(const AActor* TargetActor, const FAIStimulus& Stimulus,
	FVector& OutLocation)
{
	if (ObservedSenseClass.Get() && IsValid(TargetActor))
	{
		if (Stimulus.IsValid() && Stimulus.WasSuccessfullySensed())
		{
			if (const AController* Controller = Cast<AController>(TargetActor))
			{
				if (APawn* TargetPawn = Controller->GetPawn())
				{
					OutLocation = TargetPawn->GetActorLocation();
					return true;
				}
			}
			else
			{
				OutLocation  = TargetActor->GetActorLocation();
				return true;
			}
		}
	}
	return false;
}

void UNeonAIHatredFactorSenseBase::CalcPerceptionSenseDeltaTime(const FNeonAIHatredScoreContext& ScoreContext,
	float& OutSensedDeltaTime, float& OutUnSensedDeltaTime)
{
	// 这里的DeltaTime是从上次感知到现在的时间，可能会有问题，检测是否在更新中间Expire了
	OutSensedDeltaTime = 0.f;
	OutUnSensedDeltaTime = 0.f;
	// TODO DeltaTime的有效性问题
	// 1. 可能会出现实际感知到的时间小于DeltaTime 这种情况下可以用DeltaTime与Age的较小值
	// 2. 但是也可能是感知信息被刷新，新的Age较小，此时1的解决方案就失效了
	const float DeltaTime = ScoreContext.DeltaTime;
	
	if (ScoreContext.IsValidContext())
	{
		if (ScoreContext.IsValidStimulus())
		{
			const float SenseAge = ScoreContext.StimulusInfo.Stimulus.GetAge();
			if (bool bSensedSuccessfully = ScoreContext.StimulusInfo.Stimulus.WasSuccessfullySensed())
			{
				OutSensedDeltaTime = DeltaTime;
			}
			else
			{
				// TODO: 找到性能合适的方法存储上次感知信息，当前这次感知信息是无效的，无法判断上次感知信息是有效的，如果上次信息是有效的那么可以用下面的方式计算出两个时间
				// 害怕后续DS帧率较低后直接使用是否感知成功，会丧失较多感知的时间细节，导致仇恨分数计算不准，暂时没有上次感知信息的缓存内容，先临时改成直接判断

				const bool bLastPerceptionInfoSucceed = false;
				if (bLastPerceptionInfoSucceed)
				{
					const float ExpirationAge = ScoreContext.StimulusInfo.Stimulus.GetExpirationAge();
					if (ScoreContext.StimulusInfo.Stimulus.Strength <= 0.f || SenseAge - ExpirationAge >= DeltaTime)
					{
						OutUnSensedDeltaTime = DeltaTime;
					}
					// TODO 查明为什么会出现SenseAge < ExpirationAge 但是却没有被感知到的情况
					else if (SenseAge <= ExpirationAge)
					{
						OutUnSensedDeltaTime = DeltaTime;
					}
					else
					{
						OutUnSensedDeltaTime = SenseAge - ExpirationAge;
						OutSensedDeltaTime = DeltaTime - OutUnSensedDeltaTime;
					}
				}
				else
				{
					OutUnSensedDeltaTime = DeltaTime;
				}
			}
		}
		else
		{
			OutUnSensedDeltaTime = DeltaTime;
		}
	}
}

UNeonAIHatredFactorUnSenseBase::UNeonAIHatredFactorUnSenseBase()
{
	ExecutionOrder = ENeonAIHatredFactorExecutionOrder::Low;
}

float UNeonAIHatredFactorUnSenseBase::CalculateScore(const FNeonAIHatredScoreContext& ScoreContext) const
{
	return Super::CalculateScore(ScoreContext);
}

UNeonAIHatredFactor_Sight::UNeonAIHatredFactor_Sight()
{
	bEnableTick = true;
	ObservedSenseClass = UAISense_Sight::StaticClass();
	FactorName = TEXT("HatredFactor_Sight");
	bDistanceConsiderZ = false;
	bUpdateTargetLocationWhenTick = true;
	bEnablePerceptionModify = true;
}

float UNeonAIHatredFactor_Sight::InternalCalculateScore_Implementation(const FNeonAIHatredScoreContext& ScoreContext) const
{
	float NewScore = 0.f;
	if (ScoreContext.IsValidContext())
	{
		const FVector MyLocation = ScoreContext.HatredComponent->GetLocalPawn()->GetActorLocation();
		const FVector TargetLocation = ScoreContext.TargetActor.Get() ? ScoreContext.TargetActor->GetActorLocation() : ScoreContext.StimulusInfo.Stimulus.StimulusLocation;
		if (FAISystem::IsValidLocation(TargetLocation))
		{
			const float Distance = bDistanceConsiderZ ? FVector::Dist(MyLocation, TargetLocation) : FVector::DistXY(MyLocation, TargetLocation);
			
			if (ScoringFormula == ENeonAIHatredFactorScoringFormula::StraightForward)
			{
				if (ScoreContext.StimulusInfo.Stimulus.WasSuccessfullySensed())
				{
					NewScore = DefaultSightHatredValue;
					if (DistanceToSightHatredCurve)
					{
						NewScore = FMath::Max(0.f, DistanceToSightHatredCurve.Get()->GetFloatValue(Distance));
					}
				}
				else
				{
					NewScore = 0.f;
				}
			}
			else
			{
				NewScore = ScoreContext.LastFactorScore;
				float SensedDeltaTime = 0.f;
				float UnSensedDeltaTime = 0.f;
				CalcPerceptionSenseDeltaTime(ScoreContext, SensedDeltaTime, UnSensedDeltaTime);
				if (SensedDeltaTime > 0.f)
				{
					const float HatredScoreIncrementPerSecond = TickIncrementCurve ? TickIncrementCurve.Get()->GetFloatValue(Distance) : DefaultTickIncrementValue;
					NewScore += FMath::Max(0.f, HatredScoreIncrementPerSecond * SensedDeltaTime);
				}

				if (UnSensedDeltaTime > 0.f)
				{
					const float HatredScoreDecrementPerSecond = TickDecrementCurve ? TickDecrementCurve.Get()->GetFloatValue(Distance) : DefaultTickDecrementValue;
					NewScore -= FMath::Max(0.f, HatredScoreDecrementPerSecond * UnSensedDeltaTime);
				}
			}

		}
	}
	return NewScore;
}

bool UNeonAIHatredFactor_Sight::ProcessPerceptionModifier_Implementation(const FNeonAIHatredScoreContext& ScoreContext,
	const float NewScore, float& OutScore) const
{
	if (bEnablePerceptionModify && ScoringFormula == ENeonAIHatredFactorScoringFormula::Increment)
	{
		const float IncrementValue = NewScore - ScoreContext.LastFactorScore;
		if (IncrementValue <= 0.f)
		{
			return false;
		}
		FGameplayTag PerceptionModifyTag = FGameplayTag::RequestGameplayTag(ScoreContext.StimulusInfo.Stimulus.StimulusModifyTag, false);
		if (PerceptionModifyTag.IsValid())
		{
			for (const auto& PerceptionModifyInfo : PerceptionModifyInfos)
			{
				if (PerceptionModifyInfo.PerceptionModifyTags.HasTag(PerceptionModifyTag))
				{
					OutScore = ScoreContext.LastFactorScore + IncrementValue * PerceptionModifyInfo.ScoreModifier;
					return true;
				}
			}
		}
	}
	return false;
}

UNeonAIHatredFactor_Damage::UNeonAIHatredFactor_Damage()
{
	bLiftHatredValueToIdentifyValue = true;
	ObservedSenseClass = UAISense_Damage::StaticClass();
	bEnableTick = true;
	FactorName = TEXT("HatredFactor_Damage");

	// 先ban掉仇恨值传播额外算法
	bHasBroadcastScoreImplementation = false;
}

float UNeonAIHatredFactor_Damage::InternalCalculateScore_Implementation(const FNeonAIHatredScoreContext& ScoreContext) const
{
	float NewScore = 0.f;
	if (ScoreContext.IsValidContext())
	{
		NewScore = ScoreContext.LastFactorScore;
		float SensedDeltaTime = 0.f;
		float UnSensedDeltaTime = 0.f;
		CalcPerceptionSenseDeltaTime(ScoreContext, SensedDeltaTime, UnSensedDeltaTime);
		
		bool bJustDamaged = ScoreContext.StimulusInfo.bJustSensed;

		if (bJustDamaged)
		{
			float IncrementValue = DefaultDamageHatredValue;

			bool bHasCustomDamageHatredValue = false;
			if (!ScoreContext.StimulusInfo.Stimulus.Tag.IsNone())
			{
				FGameplayTag DamageStimulusTag = FGameplayTag::RequestGameplayTag(ScoreContext.StimulusInfo.Stimulus.Tag, false);
				if (DamageStimulusTag.IsValid() && CustomDamageHatredValueMap.Contains(DamageStimulusTag))
				{
					IncrementValue = CustomDamageHatredValueMap[DamageStimulusTag];
					bHasCustomDamageHatredValue = true;
				}
			}

			if (!bHasCustomDamageHatredValue)
			{
			if (DamageHatredCurve)
			{
				IncrementValue = DamageHatredCurve.Get()->GetFloatValue(ScoreContext.StimulusInfo.Stimulus.Strength);
			}

			if (bLiftHatredValueToIdentifyValue && ScoreContext.LastTotalScore < ScoreContext.IdentifyValue)
			{
				IncrementValue = FMath::Max(IncrementValue, ScoreContext.IdentifyValue - ScoreContext.LastTotalScore);
			}
			}
			
			NewScore += FMath::Max(0.f, IncrementValue);
		}
			
		if (UnSensedDeltaTime > 0.f)
			{
			float DecrementValuePerSecond = DefaultTickDecrementValue;
			if (DistanceToTickDecrementCurve)
			{
				const float Distance = CalcToTargetDistance(ScoreContext, bDistanceConsiderZ);
				DecrementValuePerSecond = DistanceToTickDecrementCurve.Get()->GetFloatValue(Distance);
			}
			NewScore -= FMath::Max(0, DecrementValuePerSecond * UnSensedDeltaTime);
		}
	}
	return NewScore;
}

float UNeonAIHatredFactor_Damage::InternalCalculateBroadcastScore_Implementation(
	const FNeonAIHatredScoreContext& ScoreContext) const
{
	float NewScore = 0.f;
	if (ScoreContext.IsValidContext())
	{
		NewScore = ScoreContext.LastFactorScore;
		float SensedDeltaTime = 0.f;
		float UnSensedDeltaTime = 0.f;
		CalcPerceptionSenseDeltaTime(ScoreContext, SensedDeltaTime, UnSensedDeltaTime);
		
		bool bJustDamaged = ScoreContext.StimulusInfo.bJustSensed;

		// 检查伤害上是否有影响仇恨传播的Tag
		bool bCanBroadcast = true;
		if (bJustDamaged && !ScoreContext.StimulusInfo.Stimulus.StimulusModifyTag.IsNone())
		{
			FGameplayTag PerceptionModifyTag = FGameplayTag::RequestGameplayTag(ScoreContext.StimulusInfo.Stimulus.StimulusModifyTag, false);
			FGameplayTag DamageStimulusTag = FGameplayTag::RequestGameplayTag(ScoreContext.StimulusInfo.Stimulus.Tag, false);
			if (PerceptionModifyTag.IsValid() || DamageStimulusTag.IsValid())
			{
				if (const UNeonAISettings* NeonAISettings = UNeonAISettings::GetPtr())
				{
					if (NeonAISettings->SuppressDamageBroadcastTags.HasTagExact(PerceptionModifyTag) || NeonAISettings->SuppressDamageBroadcastTags.HasTagExact(DamageStimulusTag))
					{
						bCanBroadcast = false;
						NEON_UE_LOG(this, LogNeonAIHatred, Log, TEXT(" broadcast damage tag %s suppressed"), *PerceptionModifyTag.ToString());
					}
				}
			}
		}

		if (bJustDamaged && bCanBroadcast)
		{
			float IncrementValue = DefaultDamageHatredValue;
			if (DamageHatredCurve)
			{
				IncrementValue = DamageHatredCurve.Get()->GetFloatValue(ScoreContext.StimulusInfo.Stimulus.Strength);
			}

			if (bLiftHatredValueToIdentifyValue && ScoreContext.LastTotalScore < ScoreContext.IdentifyValue)
			{
				IncrementValue = FMath::Max(IncrementValue, ScoreContext.IdentifyValue - ScoreContext.LastTotalScore);
			}
			NewScore += FMath::Max(0.f, IncrementValue);
		}
		
		if (UnSensedDeltaTime > 0.f)
		{
			float DecrementValuePerSecond = DefaultTickDecrementValue;
			if (DistanceToTickDecrementCurve)
			{
				const float Distance = CalcToTargetDistance(ScoreContext, bDistanceConsiderZ);
				DecrementValuePerSecond = DistanceToTickDecrementCurve.Get()->GetFloatValue(Distance);
			}
			NewScore -= FMath::Max(0, DecrementValuePerSecond * UnSensedDeltaTime);
		}
	}
	return NewScore;
}

UNeonAIHatredFactor_Hearing::UNeonAIHatredFactor_Hearing()
{
	ObservedSenseClass = UAISense_Hearing::StaticClass();
	bEnableTick = true;
	FactorName = TEXT("HatredFactor_Hearing");
	bShouldCacheStimulusInfo = true;
	bEnablePerceptionModify = true;
}

float UNeonAIHatredFactor_Hearing::InternalCalculateScore_Implementation(const FNeonAIHatredScoreContext& ScoreContext) const
{
	float NewScore = 0.f;
	// TODO 听力靠声音Tag，如果声音感知刺激直接消失，各个监听声音Tag的仇恨因子无法知道是否是自己监听的Tag失效了
	if (ScoreContext.IsValidContext())
	{
		const float Distance = CalcToTargetDistance(ScoreContext, bDistanceConsiderZ);

		if (SoundConfig.ScoringFormula == ENeonAIHatredFactorScoringFormula::StraightForward)
		{
			if (ScoreContext.StimulusInfo.Stimulus.WasSuccessfullySensed())
			{
				NewScore = IsValid(SoundConfig.SoundHatredCurve) ? 
							SoundConfig.SoundHatredCurve->GetFloatValue(Distance) : SoundConfig.DefaultSoundHatredValue;
				NewScore = FMath::Max(0.f, NewScore);
			}
			else
			{
				NewScore = 0.f;
			}
		}
		else
		{
			NewScore = ScoreContext.LastFactorScore;
			float SensedDeltaTime = 0.f;
			float UnSensedDeltaTime = 0.f;
			CalcPerceptionSenseDeltaTime(ScoreContext, SensedDeltaTime, UnSensedDeltaTime);
			
			if (SensedDeltaTime > 0.f)
			{
				float IncrementValuePerSecond = SoundConfig.DefaultIncrementValue;
				if (IsValid(SoundConfig.TickIncrementCurve))
				{
					IncrementValuePerSecond = SoundConfig.TickIncrementCurve->GetFloatValue(Distance);
				}
				NewScore += FMath::Max(0.f , IncrementValuePerSecond * SensedDeltaTime);
			}
			
			if (UnSensedDeltaTime > 0.f)
			{
				float DecrementValuePerSecond = SoundConfig.DefaultTickDecrementValue;
				if (IsValid(SoundConfig.TickDecrementCurve))
				{
					DecrementValuePerSecond = SoundConfig.TickDecrementCurve->GetFloatValue(Distance);
				}
				NewScore -= FMath::Max(0.f, DecrementValuePerSecond * UnSensedDeltaTime);
			}
		}
		
	}
	return NewScore;
}

bool UNeonAIHatredFactor_Hearing::ProcessPerceptionModifier_Implementation(const FNeonAIHatredScoreContext& ScoreContext,
	const float NewScore, float& OutScore) const
{
	if (bEnablePerceptionModify && SoundConfig.ScoringFormula == ENeonAIHatredFactorScoringFormula::Increment)
	{
		const float IncrementValue = NewScore - ScoreContext.LastFactorScore;
		if (IncrementValue <= 0.f)
		{
			return false;
		}
		FGameplayTag PerceptionModifyTag = FGameplayTag::RequestGameplayTag(ScoreContext.StimulusInfo.Stimulus.StimulusModifyTag, false);
		if (PerceptionModifyTag.IsValid())
		{
			for (const auto& PerceptionModifyInfo : PerceptionModifyInfos)
			{
				if (PerceptionModifyInfo.PerceptionModifyTags.HasTag(PerceptionModifyTag))
				{
					OutScore = ScoreContext.LastFactorScore + IncrementValue * PerceptionModifyInfo.ScoreModifier;
					return true;
				}
			}
		}
	}
	return false;
}

#if WITH_EDITOR
void UNeonAIHatredFactor_Hearing::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);
}
#endif


UNeonAIHatredFactor_Team::UNeonAIHatredFactor_Team()
{
	bEnableTick = false;
	FactorName = TEXT("HatredFactor_Team");
	ObservedSenseClass = UAISense_Team::StaticClass();
	bLiftHatredValueToIdentifyValue = true;
}

float UNeonAIHatredFactor_Team::InternalCalculateScore_Implementation(const FNeonAIHatredScoreContext& ScoreContext) const
{
	float NewScore = 0.f;
	if (ScoreContext.IsValidContext() && ScoreContext.IsValidStimulus())
	{
		bool bReceiveTeamInfo = ScoreContext.StimulusInfo.Stimulus.WasSuccessfullySensed();
		bool bJustReceiveTeamInfo = ScoreContext.StimulusInfo.bJustSensed;
		if (bReceiveTeamInfo)
		{
			NewScore = ScoreContext.StimulusInfo.Stimulus.Strength;
			if (bJustReceiveTeamInfo && bLiftHatredValueToIdentifyValue && ScoreContext.LastTotalScore < ScoreContext.IdentifyValue)
			{
				NewScore = FMath::Max(NewScore, ScoreContext.IdentifyValue - ScoreContext.LastTotalScore);
			}
		}
	}
	return NewScore;
}

UNeonAIHatredFactor_Distance::UNeonAIHatredFactor_Distance()
{
	FactorName = TEXT("HatredFactor_Distance");
	bEnableTick = true;
}

float UNeonAIHatredFactor_Distance::InternalCalculateScore_Implementation(const FNeonAIHatredScoreContext& ScoreContext) const
{
	float NewScore = ScoreContext.LastFactorScore;
	if (ScoreContext.IsValidContext())
	{
		if (IsValid(DistanceToHatredCurve))
		{
			const float Distance = CalcToTargetDistance(ScoreContext, bDistanceConsiderZ);
			NewScore = FMath::Max(0.f, DistanceToHatredCurve->GetFloatValue(Distance));
		}
		else
		{
			NEON_UE_LOG(this, LogNeonAIHatred, Warning, TEXT("%s UNeonAIHatredFactor_Distance::InternalCalculateScore_Implementation: DistanceHatredCurve is invalid!"), *GetNameSafe(this));
		}
	}
	return NewScore;
}

UNeonAIHatredFactor_Attribute::UNeonAIHatredFactor_Attribute()
{
	FactorName = TEXT("HatredFactor_Attribute");
	bEnableTick = true;
}

float UNeonAIHatredFactor_Attribute::InternalCalculateScore_Implementation(
	const FNeonAIHatredScoreContext& ScoreContext) const
{
	float NewScore = ScoreContext.LastFactorScore;
	if (ScoreContext.TargetActor.Get())
	{
		if (ULyraAbilitySystemComponent* ASC = ScoreContext.TargetActor.Get()->GetComponentByClass<ULyraAbilitySystemComponent>())
		{
			float CurVal = ASC->GetAttributeCurrentValue(AttributeSetClass,AttributeName);
			if (IsValid(AttributeToHatredCurve))
			{
				NewScore = FMath::Max(0, AttributeToHatredCurve->GetFloatValue(CurVal));
			}
			else
			{
				NEON_UE_LOG(this, LogNeonAIHatred, Warning, TEXT("%s UNeonAIHatredFactor_Distance::InternalCalculateScore_Implementation: DistanceHatredCurve is invalid!"), *GetNameSafe(this));
			}
		}
	}
	return NewScore;
}

UNeonAIHatredFactor_TargetHealth::UNeonAIHatredFactor_TargetHealth()
{
	FactorName = TEXT("HatredFactor_TargetHealth");
	bEnableTick = true;
}

float UNeonAIHatredFactor_TargetHealth::InternalCalculateScore_Implementation(const FNeonAIHatredScoreContext& ScoreContext) const
{
	float NewScore = ScoreContext.LastFactorScore;
	if (ScoreContext.IsValidContext())
	{
		if (IsValid(HealthToHatredCurve))
		{
			if (ScoreContext.TargetActor.IsValid())
			{
				if (const auto* HealthComponent = ScoreContext.TargetActor->FindComponentByClass<ULyraHealthComponent>())
				{
					const float Health = HealthComponent->GetHealth();
					NewScore = FMath::Max(0.f, HealthToHatredCurve->GetFloatValue(Health));
				}
			}
		}
	}
	return NewScore;
}

UNeonAIHatredFactor_Bait::UNeonAIHatredFactor_Bait()
{
	FactorName = TEXT("HatredFactor_Bait");
	ObservedSenseClass = UNeonAISense_Bait::StaticClass();
	bEnableTick = false;
	bUpdateTargetLocationWhenTick = true;
}

float UNeonAIHatredFactor_Bait::InternalCalculateScore_Implementation(const FNeonAIHatredScoreContext& ScoreContext) const
{
	float NewScore = 0.f;

	if (ScoreContext.IsValidContext())
	{
		if (ScoreContext.StimulusInfo.Stimulus.WasSuccessfullySensed())
		{
			NewScore = BaitScore;
		}
	}
	return NewScore;
}

UNeonAIHatredFactor_TeamSpecific::UNeonAIHatredFactor_TeamSpecific()
{
	FactorName = TEXT("HatredFactor_TeamSpecific");
	bEnableDistanceFactor = true;
	bEnableDamageFactor = true;
	TargetLossOfSightDuration = 1.f;
	HatredValueAfterTargetLoss = 10.f;
	DistanceModifier = 1.f;
	DamageModifier = 1.f;
	bEnableTick = true;

	if (FRichCurve* RichCurve = DistanceFactorCurve.GetRichCurve())
	{
		RichCurve->AddKey(0.f, 100.f);
		RichCurve->AddKey(2000.f, 0.f);
	}

	if (FRichCurve* RichCurve = DamageFactorCurve.GetRichCurve())
	{
		RichCurve->AddKey(0.f, 0.0f);
		RichCurve->AddKey(500.f, 100.f);
	}
}

float UNeonAIHatredFactor_TeamSpecific::InternalCalculateScore_Implementation(const FNeonAIHatredScoreContext& ScoreContext) const
{
	if (!ScoreContext.TargetActor.IsValid())
	{
		return 0.f;
	}

	if (!ScoreContext.HatredComponent.IsValid())
	{
		return 0.f;
	}

	if (ScoreContext.StimulusInfo.Stimulus.GetAge() > TargetLossOfSightDuration)
	{
		return HatredValueAfterTargetLoss;
	}
	
	float Damage = 0.f;
	float TargetDistance = ScoreContext.TargetActor->GetDistanceTo(ScoreContext.HatredComponent->GetOwner());

	if (const FNeonAIDamageTargetInfo* TargetInfo = ScoreContext.HatredComponent->GetDamageTargetInfo(ScoreContext.TargetActor.Get()))
	{
		Damage = TargetInfo->AccumDamage;
	}

	float DistanceScore = 0.f;
	if (bEnableDistanceFactor)
	{
		// 获取距离修正值
		if (DistanceFactorCurve.GetRichCurveConst())
		{
			DistanceScore = DistanceFactorCurve.GetRichCurveConst()->Eval(TargetDistance);
		}
	}
	else
	{
		DistanceScore = TargetDistance;
	}

	float DamageScore = 0.f;
	if (bEnableDamageFactor)
	{
		// 获取伤害修正值
		if (DamageFactorCurve.GetRichCurveConst())
		{
			DamageScore = DamageFactorCurve.GetRichCurveConst()->Eval(Damage);
		}
	}
	else
	{
		DamageScore = Damage;
	}

	// UKismetSystemLibrary::PrintString(ScoreContext.HatredComponent.Get(),
	// 	FString::Printf(TEXT("UNeonAIHatredFactor_TeamSpecific::InternalCalculateScore %f DamageScore: %f Danage: %f"), ScoreContext.StimulusInfo.Stimulus.GetAge(), DamageScore, Damage),
	// 	true,
	// 	false,
	// 	FLinearColor::Red,
	// 	ScoreContext.DeltaTime);
	
	// 计数新的仇恨分数
	float NewScore = FMath::Max(DistanceScore * DistanceModifier + DamageScore * DamageModifier, 0.f);  
	return NewScore;
}
