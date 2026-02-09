// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonAISense_SyncPerception.h"
#include "Perception/AIPerceptionComponent.h"
#include "Perception/AIPerceptionListenerInterface.h"

UNeonAISenseConfig_SyncPerception::UNeonAISenseConfig_SyncPerception()
{
	Implementation = UNeonAISense_SyncPerception::StaticClass();
}

TSubclassOf<UAISense> UNeonAISenseConfig_SyncPerception::GetSenseImplementation() const
{
	return Implementation;
}

UNeonAISense_SyncPerception::UNeonAISense_SyncPerception(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{

}

float UNeonAISense_SyncPerception::Update()
{
	AIPerception::FListenerMap& ListenersMap = *GetListeners();

	for (const FNeonAISyncPerceptionEvent& Event : RegisteredEvents)
	{
		if (!Event.OwnerController.IsValid())
		{
			continue;
		}
		
		UAIPerceptionComponent* PerceptionComponent = Event.OwnerController->FindComponentByClass<UAIPerceptionComponent>();
		if (PerceptionComponent != nullptr && PerceptionComponent->GetListenerId().IsValid())
		{
			// this has to succeed, will assert a failure
			FPerceptionListener& Listener = ListenersMap[PerceptionComponent->GetListenerId()];

			if (Listener.HasSense(GetSenseID()))
			{
				Listener.RegisterStimulus(Event.Target.Get(), Event.Stimulus);
			}
		}
	}

	RegisteredEvents.Reset();

	// return decides when next tick is going to happen
	return SuspendNextUpdate;
}

void UNeonAISense_SyncPerception::RegisterEvent(const FNeonAISyncPerceptionEvent& Event)
{
	RegisteredEvents.Add(Event);
	RequestImmediateUpdate();
}

void UNeonAISense_SyncPerception::ReportSyncPerceptionEvent(UObject* WorldContextObject, const FNeonAISyncPerceptionEvent& Event)
{
	UAIPerceptionSystem* PerceptionSystem = UAIPerceptionSystem::GetCurrent(WorldContextObject);
	if (PerceptionSystem)
	{
		PerceptionSystem->OnEvent(Event);
	}
}
