#include "NeonSignificanceTypes.h"

#include "NeonSignificanceComponent.h"
#include "GameFramework/Actor.h"

DEFINE_LOG_CATEGORY(LogNeonSignificanceProfile);

bool UNeonGameplayLODBudget::InitializeGlobalGameplayTickSettings()
{
	for (int i = 0; i < (int)ENeonGameplayObjectType::Max; i++)
	{
		uint32 LODBudget[(int)ENeonGameplayLOD::Max];
		for (int j = 0; j < (int)ENeonGameplayLOD::Max; j++)
		{
			if (j == UE::Neon::Significance::BudgetTypeIndex)
			{
				if (GameplayLODBudgetSettings[i].GameplayLODBudget[j] > 0)
				{
					LODBudget[j] = UE::Neon::Significance::TimeBudget;
				}
				else
				{
					LODBudget[j] = UE::Neon::Significance::CountBudget;
				}
			}
			else
			{
				LODBudget[j] = GameplayLODBudgetSettings[i].GameplayLODBudget[j] / 1000 / FPlatformTime::GetSecondsPerCycle64();
			}
		}

		//GGameplayLODBudgetStat[i].Initialize(LODBudget);
	}
	return true;
}

void FNeonSignificanceRuntimeContext::Reset()
{
	for (auto ProviderIt : SignificanceHandlers)
	{
		if (ProviderIt.Key && ProviderIt.Value)
		{
			ProviderIt.Value->DeInitialize(SignificanceComponent.Get());
			ProviderIt.Value->ConditionalBeginDestroy();
		}
	}
	SignificanceHandlers.Empty();
	CurrentProfileName = NAME_None;
	SignificanceComponent = nullptr;
}

bool UNeonSignificanceProfileObjectBase::Initialize(UNeonSignificanceComponent* SignificanceComponent)
{
	if (!SignificanceComponent)
	{
		return false;
	}

	OwnerActor = SignificanceComponent->GetOwner();
	OwnerComponent = SignificanceComponent;

	if (OwnerActor.IsValid() && OwnerComponent.IsValid())
	{
		if (ProfileTarget == ENeonSignificanceProfileTarget::SubObjectByName)
		{
			if (UObject* SubObject = OwnerActor->GetDefaultSubobjectByName(ProfileTargetName))
			{
				UActorComponent* ActorComponent = Cast<UActorComponent>(SubObject);
				checkf(ActorComponent, TEXT("SubObject不是ActorComponent"));
				TargetComponents.Add(ActorComponent);
			}
			else
			{
				return false;
			}
		}
		else if (ProfileTarget == ENeonSignificanceProfileTarget::SubObjectsByClass)
		{
			TArray<UActorComponent*> OutComponents;
			OwnerActor->GetComponents(ProfileTargetSubObjectClass, OutComponents);
			for (UActorComponent* ActorComponent : OutComponents)
			{
				TargetComponents.Add(ActorComponent);
			}
			if (TargetComponents.Num() == 0)
			{
				return false;
			}
		}
		else if (ProfileTarget == ENeonSignificanceProfileTarget::SubObjectByClass)
		{
			if (UActorComponent* ActorComponent = OwnerActor->GetComponentByClass(ProfileTargetSubObjectClass))
			{
				TargetComponents.Add(ActorComponent);
			}
			else
			{
				return false;
			}
		}

		if (bApplyProfileOnInitialization)
		{
			ApplyProfile();
		}

		return true;
	}
	else
	{
		return false;
	}
}

void UNeonSignificanceProfileObjectBase::DeInitialize(UNeonSignificanceComponent* SignificanceComponent)
{
	if (bRevertProfileOnDeInitialization && bApplied)
	{
		RevertProfile();
	}

	OwnerActor = nullptr;
	OwnerComponent = nullptr;
	TargetComponents.Empty();
}
