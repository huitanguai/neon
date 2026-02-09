#include "NeonSignificanceProvider.h"

#include "NeonSignificanceComponent.h"
#include "NeonSignificanceHandler.h"
#include "GameFramework/Actor.h"


UNeonSignificanceEventProviderBase::UNeonSignificanceEventProviderBase()
{
	bApplyProfileOnInitialization = false;
	bRevertProfileOnDeInitialization = false;
	EventWatchedSource = ENeonSignificanceEventWatchedSource::None;
}

bool UNeonSignificanceEventProviderBase::Initialize(UNeonSignificanceComponent* SignificanceComponent)
{
	if (Super::Initialize(SignificanceComponent))
	{
		UGameplayMessageSubsystem& MessageSubsystem = UGameplayMessageSubsystem::Get(this);
		EventHandle = MessageSubsystem.RegisterListener(EventTag, this, &ThisClass::OnReceiveEvent);
		return true;
	}
	else
	{
		return false;
	}
}

void UNeonSignificanceEventProviderBase::DeInitialize(UNeonSignificanceComponent* SignificanceComponent)
{
	Super::DeInitialize(SignificanceComponent);
}

void UNeonSignificanceEventProviderBase::OnReceiveEvent(FGameplayTag Channel, const FNeonSignificanceData& Payload)
{
	if (CanHandleEvent(Channel, Payload))
	{
		OnEvent(Channel, Payload);
	}
}

bool UNeonSignificanceEventProviderBase::CanHandleEvent(FGameplayTag Channel,
	const FNeonSignificanceData& Payload) const
{
	if (EventWatchedSource == ENeonSignificanceEventWatchedSource::Global)
	{
		return true;
	}
	else if (EventWatchedSource == ENeonSignificanceEventWatchedSource::OwnerActor)
	{
		if (AActor* TargetActor = Cast<AActor>(Payload.TargetObject))
		{
			if (TargetActor == OwnerActor)
			{
				return true;
			}
		}
	}
	else if (EventWatchedSource == ENeonSignificanceEventWatchedSource::OwnerComponent)
	{
		if (UNeonSignificanceComponent* TargetActorComponent = Cast<UNeonSignificanceComponent>(Payload.TargetObject))
		{
			if (TargetActorComponent == OwnerComponent)
			{
				return true;
			}
		}
	}
	else if (EventWatchedSource == ENeonSignificanceEventWatchedSource::PerformanceSubsystem)
	{
		// TODO:
		return false;
	}
	return false;
}

void UNeonSignificanceEventProviderBase::OnEvent(FGameplayTag Channel, const FNeonSignificanceData& Payload)
{
	TRACE_CPUPROFILER_EVENT_SCOPE(UNeonSignificanceEventProvider::OnEvent);
	ApplyProfile();
}

bool UNeonSignificanceEventProvider::Initialize(UNeonSignificanceComponent* SignificanceComponent)
{
	if (Super::Initialize(SignificanceComponent))
	{
		for (UNeonSignificanceHandlerBase* Handler : SignificanceHandlers)
		{
			if (Handler)
			{
				if (!Handler->Initialize(SignificanceComponent))
				{
					return false;
				}
			}
		}
		return true;
	}
	else
	{
		return false;
	}
}

void UNeonSignificanceEventProvider::DeInitialize(UNeonSignificanceComponent* SignificanceComponent)
{
	for (UNeonSignificanceHandlerBase* Handler : SignificanceHandlers)
	{
		if (Handler)
		{
			Handler->DeInitialize(SignificanceComponent);
		}
	}
	Super::DeInitialize(SignificanceComponent);
}

void UNeonSignificanceEventProvider::ApplyProfile()
{
	Super::ApplyProfile();

	for (UNeonSignificanceHandlerBase* Handler : SignificanceHandlers)
	{
		if (Handler)
		{
			Handler->ApplyProfile();
		}
	}
}

void UNeonSignificanceEventProvider::RevertProfile()
{
	for (UNeonSignificanceHandlerBase* Handler : SignificanceHandlers)
	{
		if (Handler)
		{
			Handler->RevertProfile();
		}
	}
	
	Super::RevertProfile();
}
