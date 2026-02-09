#include "NeonAIDeliverySubsystem.h"

#include "AbilitySystemComponent.h"
#include "NeonAIDeliverySettings.h"
#include "NeonAIDeliverySpawnerBase.h"
#include "NeonAIDeliveryTypes.h"
#include "ActorPooling/NeonActorPoolSubsystem.h"
#include "AI/NeonAIBlueprintLibrary.h"
#include "AI/NeonAIConfigAsset.h"
#include "AI/NeonAILog.h"
#include "AI/NeonAISettings.h"
#include "AI/Character/NeonAIController.h"
#include "AI/Component/NeonAIInteractionTargetComponent.h"
#include "AI/Spawn/NeonAISpawnSubsystem.h"
#include "Components/CapsuleComponent.h"
#include "Tools/NeonBlueprintFunctionLibrary.h"
#include "AI/Mass/NeonMassAIEntitySubsystem.h"
#include "Tools/NeonLogSetting.h"

namespace UE::NeonAI::Delivery
{
	bool bEnableDeliverySubsystem = true;
	FAutoConsoleVariableRef CVarEnableDeliverySubsystem(
		TEXT("NeonAI.EnableDeliverySubsystem"),
		bEnableDeliverySubsystem,
		TEXT("Enable Delivery Subsystem"),
		ECVF_Default
		);

	int32 PointGenLogLevelCVar = 0;
	FAutoConsoleVariableRef CVarPointGenLogLevel(
		TEXT("NeonAI.Delivery.PointGenLogLevel"),
		PointGenLogLevelCVar,
		TEXT("Delivery point-generation log level. 0=errors only, 1=summary, 2=detailed reject stats."),
		ECVF_Default
		);
}

void UNeonAIDeliverySubsystem::EnableDeliverySubsystem()
{
	if (!bEnableDelivery)
	{
		bEnableDelivery = true;
	}
}

void UNeonAIDeliverySubsystem::DisableDeliverySubsystem()
{
	if (bEnableDelivery)
	{
		bEnableDelivery = false;
	}
}

bool UNeonAIDeliverySubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	if (!Super::ShouldCreateSubsystem(Outer))
	{
		return false;
	}
	if (UWorld* World = Cast<UWorld>(Outer))
	{
		return World->GetNetMode() != NM_Client;
	}
	return false;
}

bool UNeonAIDeliverySubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return UWorldSubsystem::DoesSupportWorldType(WorldType);
}

void UNeonAIDeliverySubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
}

void UNeonAIDeliverySubsystem::Deinitialize()
{
	Super::Deinitialize();
	CachedAIConfigAssets.Empty();
	UninitializeDeliverySpawners();
}

void UNeonAIDeliverySubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	InitializeDeliverySpawners();
}

TStatId UNeonAIDeliverySubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UNeonAIDeliverySubsystem, STATGROUP_Tickables);
}

void UNeonAIDeliverySubsystem::Tick(float DeltaTime)
{
	if (UE::NeonAI::Delivery::bEnableDeliverySubsystem && bEnableDelivery)
	{
		// TODO: Viewer Info Update
		for (const TObjectPtr<UNeonAIDeliverySpawnerBase>& Spawner : Spawners)
		{
			// TODO 优化
			if (IsValid(Spawner))
			{
				TRACE_CPUPROFILER_EVENT_SCOPE(TEXT("NeonAI.DeliverySubsystem.Spawner.Tick"));
				Spawner->Tick(DeltaTime);
			}
		}
	}
}

FNeonAIDeliverySpawnResult UNeonAIDeliverySubsystem::SpawnAI(
	const FNeonAIDeliverySpawnParam& SpawnParam, const FNeonAIDeliverySpawnAdditionalParams& AdditionalParams)
{
	FNeonAIDeliverySpawnResult DeliverySpawnResult;

	FNeonAISpawnRuntimeParameters AISpawnRuntimeParameters;
	AISpawnRuntimeParameters.OverrideBehavior = AdditionalParams.BehaviorState;
	AISpawnRuntimeParameters.SpawnType = AdditionalParams.SpawnType;
	AISpawnRuntimeParameters.SpawnTransform = SpawnParam.Transform;
	AISpawnRuntimeParameters.bAdjustSpawnLocationZOffset = AdditionalParams.bAdjustSpawnLocationZOffset;
	AISpawnRuntimeParameters.PerformanceModifyFlag = AdditionalParams.PerformanceModifyFlag;
	AISpawnRuntimeParameters.OverrideConfigAssets = AdditionalParams.OverrideConfigAssets;
	AISpawnRuntimeParameters.Level = AdditionalParams.Level;
	AISpawnRuntimeParameters.TerritoryID = AdditionalParams.TerritoryID;
	AISpawnRuntimeParameters.AffiliationTags = AdditionalParams.AffiliationTags;
	
	if (AdditionalParams.bSpawnAsEntity)
	{
		if (UNeonMassAIEntitySubsystem* NeonMassAIEntitySubsystem = GetWorld()->GetSubsystem<UNeonMassAIEntitySubsystem>())
		{
			FNeonMassAISpawnResult MassAISpawnResult;
			bool bSpawnSuccess = NeonMassAIEntitySubsystem->K2_SpawnEntity(SpawnParam.Type, AISpawnRuntimeParameters, MassAISpawnResult);
			DeliverySpawnResult.EntityHandle = MassAISpawnResult.EntityHandle;
			NEON_UE_LOG(this, LogNeonAIDelivery, Log, TEXT("spawn entity type: %s result: %s"), *SpawnParam.Type.ToString(), bSpawnSuccess ? TEXT("Success") : TEXT("Failed"))
		}
	}
	else if (UNeonAISpawnSubsystem* SpawnSubsystem = GetWorld()->GetSubsystem<UNeonAISpawnSubsystem>())
	{
		FNeonAISpawnResult SpawnResult = SpawnSubsystem->SpawnAIByTag(SpawnParam.Type, AISpawnRuntimeParameters);
		NEON_UE_LOG(this, LogNeonAIDelivery, Log, TEXT("spawn type: %s result: %s"), *SpawnParam.Type.ToString(), *GetNameSafe(SpawnResult.Pawn));
		DeliverySpawnResult.SpawnedObject = SpawnResult.Pawn;
	}
	
	DeliverySpawnResult.Type = SpawnParam.Type;
	SpawnParam.PostSpawnDelegate.ExecuteIfBound(DeliverySpawnResult);
	
	return DeliverySpawnResult;
}

int32 UNeonAIDeliverySubsystem::ResolveMonsterLevel(bool bOverrideMonsterLevel, int32 OverrideMonsterLevel, int32 DefaultLevel) const
{
	if (bOverrideMonsterLevel && OverrideMonsterLevel > 0)
	{
		return OverrideMonsterLevel;
	}
	return DefaultLevel;
}

bool UNeonAIDeliverySubsystem::InitializeDeliverySpawners()
{
	const UNeonAIDeliverySettings* DeliverySettings = UNeonAIDeliverySettings::Get();
	check(DeliverySettings);
	EGameDifficultyLevel DifficultyLevel = UNeonBlueprintFunctionLibrary::GetGameDifficultyLevel(GetWorld());
	if (DeliverySettings->DifficultyDeliveryConfigs.Num() > 0)
	{
		UNeonAIDeliveryConfigAsset* DeliveryConfigAsset = nullptr;
		const FString DifficultyEnumTypeName = StaticEnum<EGameDifficultyLevel>()->GetNameStringByIndex(static_cast<int32>(DifficultyLevel));
		if (DeliverySettings->DifficultyDeliveryConfigs.Contains(DifficultyLevel))
		{
			if (!DeliverySettings->DifficultyDeliveryConfigs[DifficultyLevel].IsNull())
			{
				DeliveryConfigAsset = DeliverySettings->DifficultyDeliveryConfigs[DifficultyLevel].LoadSynchronous();
			}
			else
			{
				NEON_UE_LOG(this, LogNeonAIDelivery, Error, TEXT("No difficulty delivery configs found in settings, difficulty level: %s"), *DifficultyEnumTypeName)
			}
		}
		else
		{
			if (!DeliverySettings->DifficultyDeliveryConfigs.begin()->Value.IsNull())// Upgrade UE5.7
			{
				DeliveryConfigAsset = DeliverySettings->DifficultyDeliveryConfigs.begin()->Value.LoadSynchronous();// Upgrade UE5.7
			}
			else
			{
				NEON_UE_LOG(this, LogNeonAIDelivery, Error, TEXT("No difficulty delivery configs found in settings, difficulty level: %s"), *DifficultyEnumTypeName)
			}
				
			NEON_UE_LOG(this, LogNeonAIDelivery, Warning, TEXT("No difficulty delivery configs found in settings, difficulty level: %s, use default config: %s"), *DifficultyEnumTypeName, *DeliveryConfigAsset->GetName())
		}
		
		if (DeliveryConfigAsset)
		{
			Spawners = DeliveryConfigAsset->DeliverySpawners;
			NEON_UE_LOG(this, LogNeonAIDelivery, Display, TEXT("NeonAI Delivery Subsystem Initialized: %s, Config DataAsset: %s"), *DifficultyEnumTypeName, *DeliveryConfigAsset->GetName());
		}
		else
		{
			NEON_UE_LOG(this, LogNeonAIDelivery, Error, TEXT("No difficulty delivery configs found in settings, difficulty level: %s"), *DifficultyEnumTypeName);
		}
		
		for (const TObjectPtr<UNeonAIDeliverySpawnerBase>& Spawner : Spawners)
		{
			if (IsValid(Spawner))
			{
				Spawner->Initialize(this);
			}
		}
		return true;
	}
	else
	{
		NEON_UE_LOG(this, LogNeonAIDelivery, Error, TEXT("No difficulty delivery configs found in settings"));
	}

	return false;
}

bool UNeonAIDeliverySubsystem::UninitializeDeliverySpawners()
{
	for (const auto& Spawner : Spawners)
	{
		if (IsValid(Spawner))
		{
			Spawner->Reset();
		}
	}
	Spawners.Empty();
	return true;
}
