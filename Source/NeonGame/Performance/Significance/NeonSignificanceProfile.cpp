#include "NeonSignificanceProfile.h"
#include "NeonSignificanceComponent.h"
#include "NeonSignificanceTypes.h"

bool UNeonSignificanceProfileGroup::InitializeProfile(UNeonSignificanceComponent* Owner,
                                                  FNeonSignificanceRuntimeContext& RuntimeContext) const
{
	RuntimeContext.SignificanceComponent = Owner;
	return ApplyProfile(DefaultProfile, RuntimeContext);
}

void UNeonSignificanceProfileGroup::DeInitializeProfile(FNeonSignificanceRuntimeContext& RuntimeContext) const
{
	RuntimeContext.Reset();
}

bool UNeonSignificanceProfileGroup::ApplyProfile(const FName& NewProfileName,
	FNeonSignificanceRuntimeContext& RuntimeContext) const
{
	TRACE_CPUPROFILER_EVENT_SCOPE(UNeonSignificanceProfileGroup::ApplyProfile);
	
	if (NewProfileName == RuntimeContext.CurrentProfileName)
	{
		return true;
	}

	auto* NewProfilePtr = ProfileGroup.Find(NewProfileName);
	if (!NewProfilePtr)
	{
		return false;
	}
	TSet<TObjectPtr<UNeonSignificanceProfileObjectBase>> Old;
	TSet<TObjectPtr<UNeonSignificanceProfileObjectBase>> New = (*NewProfilePtr)->SignificanceProfileObjects;
	if (auto* OldProfilePtr = ProfileGroup.Find(RuntimeContext.CurrentProfileName))
	{
		Old = (*OldProfilePtr)->SignificanceProfileObjects;
	}

	TSet<TObjectPtr<UNeonSignificanceProfileObjectBase>> RemovedTargets = Old.Difference(New);
	TSet<TObjectPtr<UNeonSignificanceProfileObjectBase>> NewTargets = New.Difference(Old);

	for (auto& RemovedHandler : RemovedTargets)
	{
		if (RemovedHandler)
		{
			//获取创建的副本
			TObjectPtr<UNeonSignificanceProfileObjectBase> ProviderInstance = nullptr;
			check(RuntimeContext.SignificanceHandlers.RemoveAndCopyValue(RemovedHandler, ProviderInstance));
			check(ProviderInstance);
			ProviderInstance->DeInitialize(RuntimeContext.SignificanceComponent.Get());
			ProviderInstance->ConditionalBeginDestroy();
			ProviderInstance = nullptr;
		}
	}

	TMap<TObjectPtr<UNeonSignificanceProfileObjectBase>, TObjectPtr<UNeonSignificanceProfileObjectBase>> SignificanceProviders;
	for (auto& NewHandler : NewTargets)
	{
		if (NewHandler)
		{
			//创建副本
			auto NewProviderInstance = DuplicateObject(NewHandler, Cast<UObject>(RuntimeContext.SignificanceComponent.Get()));//NewObject<USignificanceHandlerBase>(RuntimeContext.SignificanceComponent, NewHandler);
			if (!NewProviderInstance->Initialize(RuntimeContext.SignificanceComponent.Get()))
			{
				for (auto ProviderIt : SignificanceProviders)
				{
					if (ProviderIt.Key && ProviderIt.Value)
					{
						ProviderIt.Value->DeInitialize(RuntimeContext.SignificanceComponent.Get());
						ProviderIt.Value->ConditionalBeginDestroy();
					}
				}
				SignificanceProviders.Empty();

				NewProviderInstance->DeInitialize(RuntimeContext.SignificanceComponent.Get());
				NewProviderInstance->ConditionalBeginDestroy();

				UE_LOG(LogNeonSignificanceProfile, Error, TEXT("%s: Failed to initialize %s"), *GetName(), *NewHandler->GetName());
				return false;
			}
			SignificanceProviders.Add(NewHandler, NewProviderInstance);
		}
	}
	RuntimeContext.SignificanceHandlers.Append(SignificanceProviders);
	RuntimeContext.CurrentProfileName = NewProfileName;

	return true;
}
