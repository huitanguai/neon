#include "NeonTickSubsystem.h"
#include "Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"


void UNeonTickSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	// 引擎循环的Tick帧尾, 如果在这里添加的VLog日志, VLog日志会在下一帧才会打印
	// OnWorldPostActorTickDelegate = FCoreDelegates::OnEndFrame.AddUObject(this, &UNeonTickSubsystem::OnNeonEndFrame);
	// 目前放在OnWorldTickEnd和OnWorldPostActorTick都还算正常
	// OnWorldPostActorTickDelegate = FWorldDelegates::OnWorldTickEnd.AddUObject(this, &UNeonTickSubsystem::OnWorldPostActorTick);
	OnWorldPostActorTickDelegate = FWorldDelegates::OnWorldPostActorTick.AddUObject(this, &UNeonTickSubsystem::OnWorldPostActorTick);
	
}

void UNeonTickSubsystem::Deinitialize()
{
	NeonCharacterMap.Empty();
	FWorldDelegates::OnWorldPostActorTick.Remove(OnWorldPostActorTickDelegate);
	// FWorldDelegates::OnWorldTickEnd.Remove(OnWorldPostActorTickDelegate);
	// FCoreDelegates::OnEndFrame.Remove(OnWorldPostActorTickDelegate);

	Super::Deinitialize();
}

bool UNeonTickSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	return true;
}

UNeonTickSubsystem* UNeonTickSubsystem::Get(const UObject* WorldContextObject)
{
	UWorld* World = GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::Assert);
	if (nullptr == World)
	{
		return nullptr;
	}
	UNeonTickSubsystem* BaseSubSystem = UGameInstance::GetSubsystem<UNeonTickSubsystem>(World->GetGameInstance());
	return BaseSubSystem;
}

void UNeonTickSubsystem::RegisterNeonCharacter(ANeonCharacterBase* NeonCharacterPtr)
{
	if (IsValid(NeonCharacterPtr))
	{
		NeonCharacterMap.FindOrAdd(NeonCharacterPtr) = NeonCharacterPtr;
	}
}

void UNeonTickSubsystem::UnRegisterNeonCharacter(ANeonCharacterBase* NeonCharacterPtr)
{
	if (IsValid(NeonCharacterPtr))
	{
		NeonCharacterMap.Remove(NeonCharacterPtr);
	}
}

void UNeonTickSubsystem::OnNeonEndFrame()
{
	TMap<TWeakObjectPtr<ANeonCharacterBase>, TWeakObjectPtr<ANeonCharacterBase>>::TIterator It = NeonCharacterMap.CreateIterator();
	while (It)
	{
		TWeakObjectPtr<ANeonCharacterBase> WeakObjectPtr = It.Value();
		if (WeakObjectPtr.IsValid())
		{
			// if (GetWorld() == WeakObjectPtr->GetWorld())
			{
				WeakObjectPtr->OnTimer0_001();
			}
			++It;
		}
		else
		{
			It.RemoveCurrent();
		}
	}
}

void UNeonTickSubsystem::OnWorldPostActorTick(UWorld* World, ELevelTick TickType, float Dt)
{
	if (GetWorld() != World)
	{
		return;
	}

	TMap<TWeakObjectPtr<ANeonCharacterBase>, TWeakObjectPtr<ANeonCharacterBase>>::TIterator It = NeonCharacterMap.CreateIterator();
	while (It)
	{
		TWeakObjectPtr<ANeonCharacterBase> WeakObjectPtr = It.Value();
		if (WeakObjectPtr.IsValid())
		{
			WeakObjectPtr->OnTimer0_001();
			++It;
		}
		else
		{
			It.RemoveCurrent();
		}
	}
}