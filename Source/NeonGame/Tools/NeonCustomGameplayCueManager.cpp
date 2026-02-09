// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonCustomGameplayCueManager.h"

#include "AbilitySystemGlobals.h"
#include "Character/LyraCharacter.h"

TStatId UNeonCustomGameplayCueManager::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UNeonCustomGameplayCueManager, STATGROUP_Tickables);
}

void UNeonCustomGameplayCueManager::Tick(float DeltaTime)
{
	// 定期清理无效引用
	CleanupTimer += DeltaTime;
	if (CleanupTimer >= CleanupInterval)
	{
		CleanupTimer = 0.0f;
		CleanupInvalidActors();
	}
}

UNeonCustomGameplayCueManager* UNeonCustomGameplayCueManager::Get(const UObject* WorldContext)
{
	UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	if (!World)
		return nullptr;

	return World->GetSubsystem<UNeonCustomGameplayCueManager>();
}

void UNeonCustomGameplayCueManager::ExecuteGameplayCueForActor(AActor* Actor, const FGameplayTag& GameplayCueTag,
                                                               const FGameplayCueParameters& Parameters)
{
	if (!Actor || !GameplayCueTag.IsValid())
		return;

	UGameplayCueManager* GCManager = UAbilitySystemGlobals::Get().GetGameplayCueManager();
	if (!GCManager)
		return;


	GCManager->HandleGameplayCue(Actor, GameplayCueTag,
	                             EGameplayCueEvent::Executed, Parameters);
}

void UNeonCustomGameplayCueManager::AddGameplayCueToActor(AActor* Actor, const FGameplayTag& GameplayCueTag,
                                                          const FGameplayCueParameters& Parameters)
{
	if (!Actor || !GameplayCueTag.IsValid())
		return;

	UGameplayCueManager* GCManager = UAbilitySystemGlobals::Get().GetGameplayCueManager();
	if (!GCManager)
		return;

	// 执行GameplayCue
	GCManager->HandleGameplayCue(Actor, GameplayCueTag,
	                             EGameplayCueEvent::OnActive, Parameters);

	// 保存活跃效果信息
	TWeakObjectPtr<AActor> WeakActor(Actor);
	auto& CueInfo = ActiveCues.FindOrAdd(WeakActor).FindOrAdd(GameplayCueTag);
	CueInfo.Parameters = Parameters;

	// 绑定销毁事件
	Actor->OnDestroyed.AddDynamic(this, &UNeonCustomGameplayCueManager::OnActorDestroyed);
}

void UNeonCustomGameplayCueManager::OnActorDestroyed(AActor* DestroyedActor)
{
	if (!DestroyedActor)
		return;

	TWeakObjectPtr<AActor> WeakActor(DestroyedActor);
	if (auto* ActorCues = ActiveCues.Find(WeakActor))
	{
		for (const auto& Pair : *ActorCues)
		{
			const FGameplayTag& CueTag = Pair.Key;
			RemoveGameplayCueFromActor(DestroyedActor, CueTag);
		}

		ActiveCues.Remove(WeakActor);
	}
}

void UNeonCustomGameplayCueManager::RemoveGameplayCueFromActor(AActor* Actor, const FGameplayTag& GameplayCueTag)
{
	if (!Actor || !GameplayCueTag.IsValid())
		return;

	TWeakObjectPtr<AActor> WeakActor(Actor);

	if (auto* ActorCues = ActiveCues.Find(WeakActor))
	{
		if (auto* CueInfo = ActorCues->Find(GameplayCueTag))
		{
			if (UGameplayCueManager* GCManager =
				UAbilitySystemGlobals::Get().GetGameplayCueManager())
			{
				GCManager->HandleGameplayCue(Actor, GameplayCueTag,
				                             EGameplayCueEvent::Removed, CueInfo->Parameters);
			}

			ActorCues->Remove(GameplayCueTag);

			if (ActorCues->Num() == 0)
			{
				ActiveCues.Remove(WeakActor);
			}
		}
	}
}

void UNeonCustomGameplayCueManager::ExecuteGameplayCueForActorWithReplication(AActor* Actor,
                                                                              const FGameplayTag& GameplayCueTag,
                                                                              const FGameplayCueParameters& Parameters,
                                                                              ANeonCharacterBase* NetCharacter)
{
	if (!Actor || !GameplayCueTag.IsValid())
		return;

	if (!Actor->HasAuthority())
	{
		ExecuteGameplayCueForActor(Actor, GameplayCueTag, Parameters);
		return;
	}

	if (IsValid(NetCharacter))
	{
		NetCharacter->MulticastExecuteGameplayCue(GameplayCueTag, Parameters);
	}
}

void UNeonCustomGameplayCueManager::AddGameplayCueToActorWithReplication(AActor* Actor,
                                                                         const FGameplayTag& GameplayCueTag,
                                                                         const FGameplayCueParameters& Parameters,
                                                                         ANeonCharacterBase* NetCharacter)
{
	if (!Actor || !GameplayCueTag.IsValid())
		return;

	if (!Actor->HasAuthority())
	{
		AddGameplayCueToActor(Actor, GameplayCueTag, Parameters);
		return;
	}

	if (IsValid(NetCharacter))
	{
		NetCharacter->MulticastAddGameplayCue(GameplayCueTag, Parameters);
	}
}

void UNeonCustomGameplayCueManager::RemoveGameplayCueFromActorWithReplication(AActor* Actor,
                                                                              const FGameplayTag& GameplayCueTag,
                                                                              ANeonCharacterBase* NetCharacter)
{
	if (!Actor || !GameplayCueTag.IsValid())
		return;

	if (!Actor->HasAuthority())
	{
		RemoveGameplayCueFromActor(Actor, GameplayCueTag);
		return;
	}

	if (IsValid(NetCharacter))
	{
		NetCharacter->MulticastRemoveGameplayCue(GameplayCueTag);
	}
}

void UNeonCustomGameplayCueManager::ExecuteGameplayCuesForActors(const TArray<AActor*>& Actors,
                                                                 const FGameplayTag& GameplayCueTag,
                                                                 const FGameplayCueParameters& Parameters)
{
	for (AActor* Actor : Actors)
	{
		if (IsValid(Actor))
		{
			ExecuteGameplayCueForActor(Actor, GameplayCueTag, Parameters);
		}
	}
}

void UNeonCustomGameplayCueManager::ExecuteGameplayCuesForActorsWithReplication(const TArray<AActor*>& Actors,
	const FGameplayTag& GameplayCueTag, const FGameplayCueParameters& Parameters, ALyraCharacter* NetCharacter)
{
	for (AActor* Actor : Actors)
	{
		if (IsValid(Actor))
		{
			ExecuteGameplayCueForActorWithReplication(Actor, GameplayCueTag, Parameters, NetCharacter);
		}
	}
}

void UNeonCustomGameplayCueManager::CleanupInvalidActors()
{
	for (auto It = ActiveCues.CreateIterator(); It; ++It)
	{
		if (!It->Key.IsValid())
		{
			It.RemoveCurrent();
		}
	}
}
