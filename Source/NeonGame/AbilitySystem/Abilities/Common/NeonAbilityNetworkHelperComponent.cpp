
#include "NeonAbilityNetworkHelperComponent.h"
#include "Net/UnrealNetwork.h"


UNeonAbilityNetworkHelperComponent::UNeonAbilityNetworkHelperComponent(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	SetIsReplicatedByDefault(true);
	PrimaryComponentTick.bCanEverTick = false;
}

void UNeonAbilityNetworkHelperComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	for (auto It = EventListeners.CreateIterator(); It; ++It)
	{
		if (It->Value.IsBound())
		{
			It->Value.Clear();
		}
	}
	EventListeners.Empty();

	Super::EndPlay(EndPlayReason);
}

void UNeonAbilityNetworkHelperComponent::SendEventToServer(FGameplayTag EventTag, const FNeonAbilityNetEventPayload& EventPayload)
{
	if (GetOwnerRole()<ROLE_Authority || IsNetMode(NM_Standalone))
	{
		FNeonAbilityNetEvent Event;
		Event.EventTag = EventTag;
		Event.Payload = EventPayload;
		ServerHandleEvent(Event);
	}
}

void UNeonAbilityNetworkHelperComponent::SendEventToClient(FGameplayTag EventTag,
	const FNeonAbilityNetEventPayload& EventPayload)
{
	if (GetOwnerRole() == ROLE_Authority)
	{
		FNeonAbilityNetEvent Event;
		Event.EventTag = EventTag;
		Event.Payload = EventPayload;
		ClientHandleEvent(Event);
	}
}

FOnAbilityNetEventDelegate& UNeonAbilityNetworkHelperComponent::RegisterEventCallback(FGameplayTag EventTag)
{
	// 注册委托: Delegate.AddUniqueDynamic(this, &ThisClass::OnCallbackFunc); 
	FOnAbilityNetEventDelegate& OutDelegate = EventListeners.FindOrAdd(EventTag);
	return OutDelegate;
}

bool UNeonAbilityNetworkHelperComponent::UnregisterEventCallback(FGameplayTag EventTag)
{
	if (FOnAbilityNetEventDelegate* Delegate = EventListeners.Find(EventTag))
	{
		Delegate->Clear();	
	}

	return EventListeners.Remove(EventTag)>0;
}

void UNeonAbilityNetworkHelperComponent::ServerHandleEvent_Implementation(const FNeonAbilityNetEvent& Event)
{
	// 服务端处理逻辑
	if (FOnAbilityNetEventDelegate* Delegate = EventListeners.Find(Event.EventTag))
	{
		Delegate->Broadcast(Event);
	}
}

void UNeonAbilityNetworkHelperComponent::ClientHandleEvent_Implementation(const FNeonAbilityNetEvent& Event)
{
	// 避免服务端重复处理
	if (GetOwnerRole()!=ROLE_Authority || IsNetMode(NM_Standalone))
	{
		if (FOnAbilityNetEventDelegate* Delegate = EventListeners.Find(Event.EventTag))
		{
			Delegate->Broadcast(Event);
		}
	}
}