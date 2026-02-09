#include "NeonAISense_Bait.h"

#include "GameFramework/Pawn.h"
#include "AIController.h"
#include "Perception/AIPerceptionComponent.h"
#include "Perception/AIPerceptionListenerInterface.h"
#include "Perception/AIPerceptionSystem.h"

FNeonAIBaitEvent::FNeonAIBaitEvent()
	: Strength(1.f), Range(-1.f), Location(FAISystem::InvalidLocation), Instigator(nullptr), Tag(FGameplayTag::EmptyTag), bValidBait(false)
{
}

FNeonAIBaitEvent::FNeonAIBaitEvent(AActor* InInstigator, float InRange, float InPriority, const FVector& EventLocation,
	const FGameplayTag& EventTag, bool bIsValidBait)
	: Strength(InPriority), Range(InRange), Location(EventLocation), Instigator(InInstigator), Tag(EventTag), bValidBait(bIsValidBait)
{
	Compile();
}

FNeonAIBaitEvent::FNeonAIBaitEvent(AActor* InInstigator, AActor* InSpecifyBaitTargetActor, float InPriority,
	const FVector& EventLocation, const FGameplayTag& EventTag, bool bIsValidBait)
: Strength(InPriority), Range(-1.f), Location(EventLocation), Instigator(InInstigator), Tag(EventTag), SpecifyBaitedActor(InSpecifyBaitTargetActor), bValidBait(bIsValidBait)
{
	Compile();
}

void FNeonAIBaitEvent::Compile()
{
	if (!FAISystem::IsValidLocation(Location))
	{
		if (SpecifyBaitedActor.Get())
		{
			Location = SpecifyBaitedActor->GetActorLocation();
		}
		else if (Instigator)
		{
			Location = Instigator->GetActorLocation();
		}
		else
		{
			ensureMsgf(false, TEXT("FNeonAIBaitEvent::Compile() Location is invalid, Instigator is nullptr and SpecifyBaitTargetActor is nullptr"));
		}
	}
}

IAIPerceptionListenerInterface* FNeonAIBaitEvent::GetBaitedActorAsPerceptionListener() const
{
	IAIPerceptionListenerInterface* Listener = nullptr;
	if (SpecifyBaitedActor.Get())
	{
		Listener = Cast<IAIPerceptionListenerInterface>(SpecifyBaitedActor);
		if (Listener == nullptr)
		{
			if (APawn* ListenerAsPawn = Cast<APawn>(SpecifyBaitedActor))
			{
				Listener = Cast<IAIPerceptionListenerInterface>(ListenerAsPawn->GetController());
			}
		}
	}
	return Listener;
}

FAISenseID UNeonAISenseEvent_Bait::GetSenseID() const
{
	return UAISense::GetSenseID<UNeonAISense_Bait>();
}

UNeonAISense_Bait::UNeonAISense_Bait(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
}

void UNeonAISense_Bait::RegisterEvent(const FNeonAIBaitEvent& Event)
{
	if (Event.IsValid())
	{
		if (IsValid(Event.SpecifyBaitedActor))
		{
			RegisteredSingleTargetEvents.Add(Event);
		}
		else
		{
			RegisteredBroadcastEvents.Add(Event);
		}

		RequestImmediateUpdate();
	}
}

void UNeonAISense_Bait::RegisterWrappedEvent(UAISenseEvent& PerceptionEvent)
{
	UNeonAISenseEvent_Bait* BaitEvent = Cast<UNeonAISenseEvent_Bait>(&PerceptionEvent);
	if (ensure(BaitEvent))
	{
		RegisterEvent(BaitEvent->GetBaitEvent());
	}
}

void UNeonAISense_Bait::ReportBaitBroadcastEvent(UObject* WorldContextObject, AActor* Instigator, float Priority, float Range,
                                                 FVector BaitLocation, FGameplayTag Tag, bool bIsValidBait)
{
	if (UAIPerceptionSystem* PerceptionSystem = UAIPerceptionSystem::GetCurrent(WorldContextObject))
	{
		FNeonAIBaitEvent Event(Instigator, Range, Priority, BaitLocation, Tag, bIsValidBait);
		PerceptionSystem->OnEvent(Event);
	}
}

void UNeonAISense_Bait::ReportSpecifyBaitEvent(UObject* WorldContextObject, AActor* Instigator, AActor* BaitedActor,
	float Priority, FVector BaitLocation, FGameplayTag Tag, bool bIsValidBait)
{
	if (Instigator == BaitedActor)
	{
		return;
	}
	if (UAIPerceptionSystem* PerceptionSystem = UAIPerceptionSystem::GetCurrent(WorldContextObject))
	{
		FNeonAIBaitEvent Event(Instigator, BaitedActor, Priority, BaitLocation, Tag, bIsValidBait);
		PerceptionSystem->OnEvent(Event);
	}
}

float UNeonAISense_Bait::Update()
{
	AIPerception::FListenerMap& ListenersMap = *GetListeners();

	if (!RegisteredBroadcastEvents.IsEmpty())
	{
		for (AIPerception::FListenerMap::TIterator ListenerIt(ListenersMap); ListenerIt; ++ListenerIt)
		{
			FPerceptionListener& Listener = ListenerIt->Value;

			if (Listener.HasSense(GetSenseID()) == false)
			{
				// skip listeners not interested in this sense
				continue;
			}
			
			for (const FNeonAIBaitEvent& Event : RegisteredBroadcastEvents)
			{
				if (Event.IsValid())
				{
					if (Event.Range < 0.f || FVector::DistSquared2D(Event.Location, Listener.CachedLocation) <= Event.Range * Event.Range)
					{
						Listener.RegisterStimulus(Event.Instigator, FAIStimulus(*this, Event.Strength, Event.Location,
							Listener.CachedLocation, Event.bValidBait ? FAIStimulus::SensingSucceeded : FAIStimulus::SensingFailed, Event.Tag.GetTagName()));
					}
				}
			}
		}
		RegisteredBroadcastEvents.Empty();
	}

	for (const FNeonAIBaitEvent& Event : RegisteredSingleTargetEvents)
	{
		if (IAIPerceptionListenerInterface* PerceptionListener = Event.GetBaitedActorAsPerceptionListener())
		{
			UAIPerceptionComponent* PerceptionComponent = PerceptionListener->GetPerceptionComponent();
			if (PerceptionComponent != nullptr && PerceptionComponent->GetListenerId().IsValid())
			{
				// this has to succeed, will assert a failure
				FPerceptionListener& Listener = ListenersMap[PerceptionComponent->GetListenerId()];

				if (Listener.HasSense(GetSenseID()))
				{
					Listener.RegisterStimulus(Event.Instigator, FAIStimulus(*this, Event.Strength, Event.Location,
						Listener.CachedLocation, Event.bValidBait ? FAIStimulus::SensingSucceeded : FAIStimulus::SensingFailed, Event.Tag.GetTagName()));
				}
			}
		}
	}
	RegisteredSingleTargetEvents.Empty();
	return SuspendNextUpdate;
}

TSubclassOf<UAISense> UNeonAISenseConfig_Bait::GetSenseImplementation() const
{
	return Implementation;
}
