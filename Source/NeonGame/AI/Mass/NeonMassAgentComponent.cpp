// Copyright Epic Games, Inc. All Rights Reserved.

#include "AI/Mass/NeonMassAgentComponent.h"

#include "MassActorSubsystem.h"
#include "MassCommonFragments.h"
#include "MassEntityManager.h"
#include "MassEntitySubsystem.h"
#include "MassEntityTemplate.h"
#include "MassSpawnerSubsystem.h"
#include "NeonMassAIEntitySubsystem.h"
#include "NeonMassAICommon.h"
#include "NeonMassAISettings.h"
#include "AI/Character/NeonAICharacter.h"
#include "AI/Subsystem/NeonAIManager.h"
#include "Engine/World.h"

DEFINE_LOG_CATEGORY_STATIC(LogNeonMassAgentComponent, Log, All);

UNeonMassAgentComponent::UNeonMassAgentComponent(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UNeonMassAgentComponent::OnRegister()
{
	Super::OnRegister();

	if (!CanMassRegister())
	{
		return;
	}

	UWorld* World = GetWorld();
	if (!ensure(World))
	{
		return;
	}

	if (ANeonAICharacter* AICharacter = Cast<ANeonAICharacter>(GetOwner()))
	{
		if (AICharacter && AICharacter->GetMassAgentComponent() == nullptr)
		{
			AICharacter->SetMassAgentComponent(this);
		}
	}

	if (World->GetNetMode() == NM_Client)
	{
		// 等待Owner Rep数据同步成功
		World->GetTimerManager().SetTimerForNextTick([this]()
		{
			HandleClientRegistration();
		});
	}
	else
	{
		if (!EntityHandle.IsValid())
		{
			if (UMassActorSubsystem* ActorSubsystem = GetActorSubsystem())
			{
				EntityHandle = ActorSubsystem->GetEntityHandleFromActor(GetOwner());
			}
		}

		if (EntityHandle.IsValid())
		{
			bOwnsEntityLifecycle = false;
			ApplyActorBinding(true);
		}
	}
}

void UNeonMassAgentComponent::OnUnregister()
{
	if (bOwnsEntityLifecycle)
	{
		DestroyOwnedEntity();
	}
	else
	{
		ResetActorBinding();
		EntityHandle.Reset();
	}

	if (ANeonAICharacter* AICharacter = Cast<ANeonAICharacter>(GetOwner()))
	{
		if (AICharacter && AICharacter->GetMassAgentComponent() == this)
		{
			AICharacter->SetMassAgentComponent(nullptr);
		}
	}

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearAllTimersForObject(this);
	}

	Super::OnUnregister();
}

void UNeonMassAgentComponent::PrepareForPooling(const ENeonPoolingRequestType PoolingRequestType)
{
	const bool bAuthority = PoolingRequestType == ENeonPoolingRequestType::Authority;

	if (bAuthority && IsRegistered())
	{
		UnregisterComponent();
	}
}

void UNeonMassAgentComponent::PrepareForGame(const ENeonPoolingRequestType PoolingRequestType)
{
	const bool bAuthority = PoolingRequestType == ENeonPoolingRequestType::Authority;

	if (bAuthority && !IsRegistered())
	{
		RegisterComponent();
	}
}

void UNeonMassAgentComponent::InitializeFromEntityHandle(const FMassEntityHandle& InHandle, bool bInActorOwnedByMass)
{
	if (!InHandle.IsValid())
	{
		return;
	}

	EntityHandle = InHandle;
	bOwnsEntityLifecycle = false;
	ApplyActorBinding(bInActorOwnedByMass);
}

void UNeonMassAgentComponent::ClearEntityHandle()
{
	if (bOwnsEntityLifecycle)
	{
		DestroyOwnedEntity();
	}
	else
	{
		ResetActorBinding();
		EntityHandle.Reset();
	}
}

bool UNeonMassAgentComponent::ResolveClientEntityConfig(FMassEntityConfig& OutConfig)
{
	const UNeonMassAISettings* Settings = UNeonMassAISettings::Get();
	if (!Settings)
	{
		UE_LOG(LogNeonMassAgentComponent, Warning, TEXT("%s missing NeonMassAISettings"), *GetNameSafe(GetOwner()));
		return false;
	}

	const UWorld* World = GetWorld();

	TSoftObjectPtr<UMassEntityConfigAsset> SelectedConfig;
	FGameplayTag AITag;
	ENeonMonsterSizeType MonsterSize = ENeonMonsterSizeType::Max;

	if (const ANeonAICharacter* AICharacter = Cast<ANeonAICharacter>(GetOwner()))
	{
		AITag = AICharacter->GetAITag();
		MonsterSize = AICharacter->GetMonsterSizeType();
	}

	if (AITag.IsValid())
	{
		for (const FNeonMassAIEntityTagConfig& TagConfig : Settings->TagEntityConfigs)
		{
			if (TagConfig.Tag.IsValid() && AITag.MatchesTag(TagConfig.Tag) && !TagConfig.EntityConfig.IsNull())
			{
				SelectedConfig = TagConfig.EntityConfig;
				break;
			}
		}

		if (SelectedConfig.IsNull())
		{
			if (const UNeonAIManager* AIManager = UNeonAIManager::Get(World))
			{
				const ENeonMonsterSizeType ManagerSize = AIManager->GetMonsterSizeByTag(AITag);
				if (ManagerSize != ENeonMonsterSizeType::Max)
				{
					MonsterSize = ManagerSize;
				}
			}
		}
	}

	if (SelectedConfig.IsNull() && MonsterSize != ENeonMonsterSizeType::Max)
	{
		if (const TSoftObjectPtr<UMassEntityConfigAsset>* SizeConfig = Settings->MonsterSizeEntityConfigs.Find(MonsterSize))
		{
			SelectedConfig = *SizeConfig;
		}
	}

	if (SelectedConfig.IsNull())
	{
		SelectedConfig = Settings->DefaultAIEntityConfig;
	}

	if (SelectedConfig.IsNull())
	{
		UE_LOG(LogNeonMassAgentComponent, Warning, TEXT("%s has no valid EntityConfig (missing default)"), *GetNameSafe(GetOwner()));
		return false;
	}

	if (UMassEntityConfigAsset* ConfigAsset = SelectedConfig.LoadSynchronous())
	{
		OutConfig = ConfigAsset->GetConfig();
		//OutConfig.SetOwner(*this);ne

		return !OutConfig.IsEmpty();
	}

	UE_LOG(LogNeonMassAgentComponent, Warning, TEXT("%s failed to load EntityConfig asset %s"), *GetNameSafe(GetOwner()), *SelectedConfig.ToString());
	return false;
}

bool UNeonMassAgentComponent::SpawnClientEntityFromConfig()
{
	FString OwnerDebugName = GetOwner() ? GetOwner()->GetName() : TEXT("null");
	UE_LOG(LogNeonMassAgentComponent, Log, TEXT("SpawnClientEntityFromConfig, Owner: %s"), *OwnerDebugName);
	if (EntityHandle.IsValid())
	{
		return true;
	}

	UWorld* World = GetWorld();
	if (!World || World->GetNetMode() == NM_DedicatedServer)
	{
		return false;
	}

	FMassEntityConfig ResolvedConfig;
	if (!ResolveClientEntityConfig(ResolvedConfig))
	{
		UE_LOG(LogNeonMassAgentComponent, Error, TEXT("%s has empty EntityConfig; skipping entity spawn"), *OwnerDebugName);
		return false;
	}

	TArray<FMassEntityHandle> SpawnedEntities;
	bool bDeferred = false;
	if (UNeonMassAIEntitySubsystem* EntitySubsystem = World->GetSubsystem<UNeonMassAIEntitySubsystem>())
	{
		if (!EntitySubsystem->SpawnClientEntitiesFromConfig(ResolvedConfig, 1, SpawnedEntities, bDeferred))
		{
			UE_LOG(LogNeonMassAgentComponent, Error, TEXT("%s failed to spawn Mass entity"), *OwnerDebugName);
			return false;
		}
	}
	else
	{
		UE_LOG(LogNeonMassAgentComponent, Error, TEXT("%s missing NeonMassAIEntitySubsystem on client"), *OwnerDebugName);
		return false;
	}

	EntityHandle = SpawnedEntities[0];
	bOwnsEntityLifecycle = true;

	if (bDeferred)
	{
		FMassEntityManager& EntityManager = UE::Mass::Utils::GetEntityManagerChecked(*World);
		EntityManager.Defer().PushCommand<FMassDeferredSetCommand>([AgentPtr = this](FMassEntityManager& _Manager)
		{
			if (IsValid(AgentPtr))
			{
				AgentPtr->ApplyActorBinding(false);
			}
		});
	}
	else
	{
		ApplyActorBinding(false);
	}
	return true;
}

void UNeonMassAgentComponent::DestroyOwnedEntity()
{
	if (!bOwnsEntityLifecycle || !EntityHandle.IsValid())
	{
		return;
	}

	ResetActorBinding();

	if (UMassEntitySubsystem* EntitySubsystem = GetEntitySubsystem())
	{
		FMassEntityManager& EntityManager = EntitySubsystem->GetMutableEntityManager();
		if (EntityManager.IsEntityValid(EntityHandle))
		{
			const bool bIsProcessing = EntityManager.IsProcessing();
			UE_LOG(LogNeonMassAgentComponent, Log,
				TEXT("DestroyOwnedEntity Owner:%s Handle:%s Processing:%d"),
				*GetNameSafe(GetOwner()), *EntityHandle.DebugGetDescription(), bIsProcessing ? 1 : 0);

			if (bIsProcessing)
			{
				EntityManager.Defer().DestroyEntity(EntityHandle);
			}
			else
			{
				EntityManager.DestroyEntity(EntityHandle);
			}
		}
	}

	EntityHandle.Reset();
	bOwnsEntityLifecycle = false;
}

bool UNeonMassAgentComponent::CanMassRegister() const
{
	if (IsRunningCommandlet() || IsRunningCookCommandlet())
	{
		return false;
	}

	const AActor* OwnerActor = GetOwner();
	if (!OwnerActor || OwnerActor->HasAnyFlags(RF_ClassDefaultObject | RF_ArchetypeObject))
	{
		return false;
	}

	const UWorld* World = GetWorld();
	return World && World->WorldType != EWorldType::None && World->WorldType != EWorldType::Inactive;
}

void UNeonMassAgentComponent::HandleClientRegistration()
{
	if (!IsRegistered())
	{
		UE_LOG(LogNeonMassAgentComponent, Error, TEXT("%s failed to register Mass entity"), *GetNameSafe(GetOwner()));
		return;
	}
	
	bool bOwnerSpawnedByMass = false;
	if (ANeonAICharacter* AICharacter = Cast<ANeonAICharacter>(GetOwner()))
	{
		bOwnerSpawnedByMass = AICharacter->IsSpawnedFromMass();
	}

	if (!bOwnerSpawnedByMass)
	{
		return;
	}
	
	if (!SpawnClientEntityFromConfig())
	{
		UE_LOG(LogNeonMassAgentComponent, Error, TEXT("%s failed to spawn Mass entity"), *GetNameSafe(GetOwner()));
		return;
	}
}

void UNeonMassAgentComponent::ApplyActorBinding(bool bInActorOwnedByMass)
{
	if (!EntityHandle.IsValid())
	{
		return;
	}

	bActorOwnedByMass = bInActorOwnedByMass;

	UMassEntitySubsystem* EntitySubsystem = GetEntitySubsystem();
	if (!EntitySubsystem)
	{
		return;
	}

	FMassEntityManager& EntityManager = EntitySubsystem->GetMutableEntityManager();
	if (!EntityManager.IsEntityValid(EntityHandle))
	{
		return;
	}

	if (FMassActorFragment* ActorFragment = EntityManager.GetFragmentDataPtr<FMassActorFragment>(EntityHandle))
	{
		// 额外添加校验 避免触发Check
		if (ActorFragment->Get() != GetOwner() || ActorFragment->IsOwnedByMass() != bActorOwnedByMass)
		{
			ActorFragment->SetAndUpdateHandleMap(EntityHandle, GetOwner(), bActorOwnedByMass);
		}
	}

	if (FNeonMassAgentComponentWrapperFragment* AgentComponentFragment = EntityManager.GetFragmentDataPtr<FNeonMassAgentComponentWrapperFragment>(EntityHandle))
	{
		AgentComponentFragment->AgentComponent = this;
	}

	if (FNeonAICharacterFragment* CharacterFragment = EntityManager.GetFragmentDataPtr<FNeonAICharacterFragment>(EntityHandle))
	{
		if (const ANeonAICharacter* NeonAICharacter = Cast<ANeonAICharacter>(GetOwner()))
		{
			CharacterFragment->AIHandle = NeonAICharacter->GetAIHandle();
		}
		else
		{
			CharacterFragment->AIHandle.Invalidate();
		}
	}

	SyncEntityTransformToActor();
}

void UNeonMassAgentComponent::ResetActorBinding()
{
	if (!EntityHandle.IsValid())
	{
		return;
	}

	if (UMassEntitySubsystem* EntitySubsystem = GetEntitySubsystem())
	{
		FMassEntityManager& EntityManager = EntitySubsystem->GetMutableEntityManager();
		if (EntityManager.IsEntityValid(EntityHandle))
		{
			if (FMassActorFragment* ActorFragment = EntityManager.GetFragmentDataPtr<FMassActorFragment>(EntityHandle))
			{
				ActorFragment->ResetAndUpdateHandleMap(GetActorSubsystem());
			}

			if (FNeonMassAgentComponentWrapperFragment* AgentComponentFragment = EntityManager.GetFragmentDataPtr<FNeonMassAgentComponentWrapperFragment>(EntityHandle))
			{
				AgentComponentFragment->AgentComponent.Reset();
			}

			if (FNeonAICharacterFragment* CharacterFragment = EntityManager.GetFragmentDataPtr<FNeonAICharacterFragment>(EntityHandle))
			{
				CharacterFragment->AIHandle.Invalidate();
			}
		}
	}

	LOD = -1;
	bActorOwnedByMass = false;
}

void UNeonMassAgentComponent::SyncEntityTransformToActor()
{
	if (!EntityHandle.IsValid())
	{
		return;
	}

	UMassEntitySubsystem* EntitySubsystem = GetEntitySubsystem();
	if (!EntitySubsystem)
	{
		return;
	}

	FMassEntityManager& EntityManager = EntitySubsystem->GetMutableEntityManager();
	if (!EntityManager.IsEntityValid(EntityHandle))
	{
		return;
	}

	if (FTransformFragment* TransformFragment = EntityManager.GetFragmentDataPtr<FTransformFragment>(EntityHandle))
	{
		TransformFragment->GetMutableTransform() = GetOwner()->GetActorTransform();
	}
}

UMassEntitySubsystem* UNeonMassAgentComponent::GetEntitySubsystem() const
{
	if (UWorld* World = GetWorld())
	{
		return World->GetSubsystem<UMassEntitySubsystem>();
	}
	return nullptr;
}

UMassSpawnerSubsystem* UNeonMassAgentComponent::GetSpawnerSubsystem() const
{
	if (UWorld* World = GetWorld())
	{
		return World->GetSubsystem<UMassSpawnerSubsystem>();
	}
	return nullptr;
}

UMassActorSubsystem* UNeonMassAgentComponent::GetActorSubsystem() const
{
	if (UWorld* World = GetWorld())
	{
		return World->GetSubsystem<UMassActorSubsystem>();
	}
	return nullptr;
}
