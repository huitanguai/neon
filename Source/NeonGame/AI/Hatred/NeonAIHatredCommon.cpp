#include "NeonAIHatredCommon.h"

#include "AI/Actor/NeonAIMoveTargetInterface.h"
#include "AI/Component/NeonAIHatredComponent.h"
#include "Misc/DataValidation.h"
#include "Misc/MessageDialog.h"

#if WITH_EDITOR
void UNeonAIHatredCalculateInfo::PostLoad()
{
	Super::PostLoad();
}
#endif

UNeonAIHatredCalculateInfo::UNeonAIHatredCalculateInfo()
{
	bAutoActivate = true;
	bObserveNullActor = false;
}

#if WITH_EDITOR
void UNeonAIHatredCalculateInfo::PostEditChangeProperty(struct FPropertyChangedEvent& PropertyChangedEvent)
{
	UObject::PostEditChangeProperty(PropertyChangedEvent);
	if (PropertyChangedEvent.GetPropertyName() == GET_MEMBER_NAME_CHECKED(UNeonAIHatredCalculateInfo, HatredFactors))
	{
		// 重新计算仇恨因子权重贡献比
		float TotalWeight = 0.f;
		bool bOnlyWeightCalculation = true;
		for (const auto& HatredFactor : HatredFactors)
		{
			if (HatredFactor && HatredFactor->ScoringMethod == ENeonAIHatredFactorScoringMethod::WeightedCalculation)
			{
				TotalWeight += HatredFactor->WeightModifier;
			}
			else
			{
				bOnlyWeightCalculation = false;
			}
		}

		for (auto& HatredFactor : HatredFactors)
		{
			if (HatredFactor && HatredFactor->ScoringMethod == ENeonAIHatredFactorScoringMethod::WeightedCalculation)
			{
				float CurrentWeight = TotalWeight > 0.f ? HatredFactor->WeightModifier / TotalWeight : 0.f;
				HatredFactor->ContributionWeight = bOnlyWeightCalculation ? CurrentWeight : -CurrentWeight;
			}
		}
	}
}

EDataValidationResult UNeonAIHatredCalculateInfo::IsDataValid(class FDataValidationContext& Context) const
{
	EDataValidationResult Result = Super::IsDataValid(Context);
	for (const auto& Class : ExcludeActorClasses)
	{
		if (Class && ObserveActorClasses.Contains(Class))
		{
			for (const auto& ObserveClass : ObserveActorClasses)
			{
				if (ObserveClass == Class)
				{
					Context.AddError(FText::FromString(FString::Printf(TEXT("Exclude actor class %s is also in observe actor classes"), *Class->GetName())));
					Result = EDataValidationResult::Invalid;
					break;
				}
				else if (ObserveClass && ObserveClass->IsChildOf(Class))
				{
					Context.AddError(FText::FromString(FString::Printf(TEXT("Observe actor class %s is a child class of exclude actor class %s"), *ObserveClass->GetName(), *Class->GetName())));
					Result = EDataValidationResult::Invalid;
					break;
				}
			}
		}
	}
	return Result;
}
#endif

void UNeonAIHatredConfig::InitializeHatredConfig()
{
	if (bInitialized)
	{
		return;
	}
	for (const auto& InfoWrapper : HatredCalculateInfoWrappers)
	{
		const auto& Info = InfoWrapper.HatredCalculateInfo;
		if (IsValid(Info) && Info->HatredTag.IsValid() && Info->BuckType != ENeonAIHatredBucketType::Max)
		{
			for (auto& HatredFactor : Info->HatredFactors)
			{
				UNeonAIHatredFactorSenseBase* FactorSenseBase = Cast<UNeonAIHatredFactorSenseBase>(HatredFactor);
				if (!IsValid(FactorSenseBase))
				{
					continue;
				}

				if (FactorSenseBase->ObservedSenseClass.Get())
				{
					FAISenseID FactorSenseID = UAISense::GetSenseID(FactorSenseBase->ObservedSenseClass);
					FNeonAIHatredTagObserveMap& ObserveMap = SenseIDToHatredTagMap.FindOrAdd(FactorSenseID);
					FGameplayTagContainer& ObserveStimulusMap = ObserveMap.FindOrAdd(Info->HatredTag);
					if (FactorSenseBase->ObservedStimulusTag.IsValid())
					{
						ObserveStimulusMap.AddTag(FactorSenseBase->ObservedStimulusTag);
					}
					else
					{
						ObserveStimulusMap.AddTag(UNeonAISettings::Get().StimulusObserveAllTag);
					}
				}
			}
		}
	}
	bInitialized = true;
}

#if WITH_EDITOR
void UNeonAIHatredConfig::PostEditChangeProperty(struct FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);
	bInitialized = false;

	if (PropertyChangedEvent.GetMemberPropertyName() == GET_MEMBER_NAME_CHECKED(UNeonAIHatredConfig, HatredCalculateInfoWrappers))
	{
		for (auto& InfoWrapper : HatredCalculateInfoWrappers)
		{
			InfoWrapper.PostEditHatredCalculateInfo();
		}
	}
}

EDataValidationResult UNeonAIHatredConfig::IsDataValid(class FDataValidationContext& Context) const
{
	EDataValidationResult Result = Super::IsDataValid(Context);
	for (const auto& InfoWrapper : HatredCalculateInfoWrappers)
	{
		const auto& Info = InfoWrapper.HatredCalculateInfo;
		if (IsValid(Info))
		{
			Result = CombineDataValidationResults(Result, Info->IsDataValid(Context));
		}
	}
	
	return Result;
}
#endif

void UNeonAIHatredConfig::ApplyConfig(AActor* InActor)
{
	if (UNeonAIHatredComponent* AIHatredComponent = UE::NeonAI::GetHatredComponent(InActor))
	{
		InitializeHatredConfig();
		AIHatredComponent->SetHatredBucketConfig(this);
	}
}

void FNeonAIHatredTargetRuntimeData::UpdateFrom(const UNeonAIHatredComponent* HatredComponent, const FNeonAIHatredScoreInstance* InScoreInstance)
{
	if (HatredComponent && InScoreInstance)
	{
		HatredTag = InScoreInstance->HatredTag;
		TargetActor = InScoreInstance->TargetActor;
		TargetLocation = TargetActor.IsValid() ? TargetActor->GetActorLocation() : InScoreInstance->TargetLocation;
		
		if (INeonAIMoveTargetInterface* MoveTargetInterface = Cast<INeonAIMoveTargetInterface>(InScoreInstance->TargetActor))
        {
        	if (MoveTargetInterface->ShouldUseAdjustedDestinationForHatred())
        	{
        		TargetLocation = MoveTargetInterface->GetMoveTargetDestinationForActor(HatredComponent->GetOwner());
        	}
        }
		EnemyDetectionMode = InScoreInstance->IsOverIdentifyValue() ? ENeonAIEnemyDetectionMode::Recognized :
			InScoreInstance->IsOverPerceivedValue() ? ENeonAIEnemyDetectionMode::Perceived : ENeonAIEnemyDetectionMode::Detected;
	}
	else
	{
		Reset();
	}
}
