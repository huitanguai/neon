#include "NeonMassAIEntitySubsystem.h"

#include "AI/Mass/NeonMassAIEntitySpawnInitializer.h"
#include "AI/Mass/NeonMassAISettings.h"
#include "AI/Spawn/NeonAISpawnDefines.h"
#include "AI/Environment/NeonAIEnvironmentSubsystem.h"
#include "HAL/IConsoleManager.h"
#include "MassEntityConfigAsset.h"
#include "MassEntityTemplate.h"
#include "MassCommands.h"
#include "MassProcessor.h"
#include "MassExecutor.h"
#include "MassObserverNotificationTypes.h"
#include "MassProcessingContext.h"
#include "MassSignalSubsystem.h"
#include "MassSpawnerSubsystem.h"
#include "NeonMassAIActorSpawnerSubsystem.h"
#include "NeonMassAICommon.h"
#include "AI/Subsystem/NeonAIManager.h"
#include "StructUtils/StructView.h"
#include "Engine/World.h"
#include "Tools/NeonLogSetting.h"

namespace
{
	constexpr TCHAR LogContext[] = TEXT("NeonMassAIEntitySubsystem");

	// Toggle to always use Reserve+deferred build so we avoid mutating Mass state mid-processing and can align behavior for debugging.
	TAutoConsoleVariable<int32> CVarNeonMassForceDeferredSpawn(
		TEXT("neon.mass.ForceDeferredSpawn"),
		1,
		TEXT("When >0, force all Mass AI entity spawns to use Reserve+Build deferred flow."),
		ECVF_Default);

	TAutoConsoleVariable<int32> CVarNeonMassEnableSpawn(
		TEXT("neon.mass.EnableSpawn"),
		1,
		TEXT("When 0, disable all Mass AI entity spawning from the subsystem."),
		ECVF_Default);

	bool SpawnImmediate(
		UMassSpawnerSubsystem& SpawnerSubsystem,
		const FMassEntityTemplate& EntityTemplate,
		const FMassEntityTemplateID TemplateID,
		const TArray<FNeonAISpawnParameters>& SpawnParamsArray,
		TArray<FNeonMassAISpawnResult>& OutSpawnResults)
	{
		UE_LOG(LogNeonMassAI, Log, TEXT("%s immediate spawn (TemplateID:%s Count:%d)"), LogContext, *TemplateID.ToString(), SpawnParamsArray.Num());

		FMassEntityManager& EntityManager = SpawnerSubsystem.GetEntityManagerChecked();
		if (EntityManager.IsProcessing())
		{
			UE_LOG(LogNeonMassAI, Error, TEXT("%s immediate spawn called while Mass is processing; abort"), LogContext);
			return false;
		}

		UE_LOG(LogNeonMassAI, Log, TEXT("%s flushing pending Mass commands before immediate spawn"), LogContext);
		EntityManager.FlushCommands();

		FNeonAISpawnParametersArray AuxData;
		AuxData.ParamArray = SpawnParamsArray;
		FConstStructView SpawnDataView = FConstStructView::Make(AuxData);

		TArray<FMassEntityHandle> EntityHandles;
		EntityHandles.Reserve(SpawnParamsArray.Num());

		TSharedPtr<FMassEntityManager::FEntityCreationContext> CreationContext = SpawnerSubsystem.SpawnEntities(
			TemplateID,
			SpawnParamsArray.Num(),
			SpawnDataView,
			UNeonMassAIEntitySpawnInitializer::StaticClass(),
			EntityHandles);

		OutSpawnResults.Reset();
		OutSpawnResults.Reserve(SpawnParamsArray.Num());

		for (const FMassEntityHandle& Handle : EntityHandles)
		{
			UE_LOG(LogNeonMassAI, Log, TEXT("%s entity spawned, %s"), LogContext, *Handle.DebugGetDescription());
			OutSpawnResults.Add({Handle, Handle.IsValid()});
		}

		const bool bSuccess = CreationContext.IsValid() && OutSpawnResults.Num() == SpawnParamsArray.Num();
		if (!bSuccess)
		{
			UE_LOG(LogNeonMassAI, Error, TEXT("%s failed to spawn entities (Requested:%d Result:%d)"), LogContext, SpawnParamsArray.Num(), OutSpawnResults.Num());
		}

		return bSuccess;
	}

	bool SpawnDeferredDuringProcessing(
		FMassEntityManager& EntityManager,
		UMassSpawnerSubsystem& SpawnerSubsystem,
		const FMassEntityTemplate& EntityTemplate,
		const FMassEntityTemplateID TemplateID,
		const TArray<FNeonAISpawnParameters>& SpawnParamsArray,
		TArray<FNeonMassAISpawnResult>& OutSpawnResults,
		UNeonMassAIEntitySubsystem& OwnerSubsystem)
	{
		UE_LOG(LogNeonMassAI, Log, TEXT("%s deferred spawn queued (Processing:%d TemplateID:%s Count:%d)"), LogContext, EntityManager.IsProcessing(), *TemplateID.ToString(), SpawnParamsArray.Num());

		// Reserve upfront so callers get handles immediately.
		TArray<FMassEntityHandle> ReservedHandles;
		ReservedHandles.Reserve(SpawnParamsArray.Num());
		EntityManager.BatchReserveEntities(SpawnParamsArray.Num(), ReservedHandles);

		OutSpawnResults.Reset();
		OutSpawnResults.Reserve(ReservedHandles.Num());
		for (const FMassEntityHandle& Handle : ReservedHandles)
		{
			OutSpawnResults.Add({Handle, Handle.IsValid()});
		}

		// Make payload copies for deferred execution.
		FNeonAISpawnParametersArray AuxPayload;
		AuxPayload.ParamArray = SpawnParamsArray;

		const TWeakObjectPtr<UMassSpawnerSubsystem> WeakSpawnerSubsystem = &SpawnerSubsystem;
		const TArray<FMassEntityHandle> HandlesCopy = ReservedHandles;
		const TWeakObjectPtr<UNeonMassAIEntitySubsystem> WeakOwnerSubsystem = &OwnerSubsystem;

		EntityManager.Defer().PushCommand<FMassDeferredCreateCommand>([WeakSpawnerSubsystem, TemplateID, HandlesCopy, AuxPayload, WeakOwnerSubsystem](FMassEntityManager& InEntityManager)
		{
			UE_LOG(LogNeonMassAI, Log, TEXT("%s deferred spawn executing (TemplateID:%s Count:%d)"), LogContext, *TemplateID.ToString(), HandlesCopy.Num());

			// Mass prohibits archetype changes while processing; defer to post-processing and rebuild from reserved handles.
			if (!WeakSpawnerSubsystem.IsValid())
			{
				return;
			}

			UMassSpawnerSubsystem* SpawnerSystem = WeakSpawnerSubsystem.Get();
			const FMassEntityTemplate* DeferredTemplate = SpawnerSystem->GetMassEntityTemplate(TemplateID);
			if (DeferredTemplate == nullptr)
			{
				return;
			}

			TArray<FMassEntityHandle> ReservedCopy = HandlesCopy;

			// Build 已 Reserve 的实体：SetArchetype + AddEntity
			TSharedRef<FMassEntityManager::FEntityCreationContext> CreationContext = InEntityManager.BatchCreateReservedEntities(
				DeferredTemplate->GetArchetype(),
				DeferredTemplate->GetSharedFragmentValues(),
				ReservedCopy);

			InEntityManager.BatchSetEntityFragmentValues(CreationContext->GetEntityCollections(InEntityManager), DeferredTemplate->GetInitialFragmentValues());

			FMassProcessingContext ProcessingContext(InEntityManager, /*TimeDelta=*/0.0f);
			ProcessingContext.AuxData = FConstStructView::Make(AuxPayload);

			UNeonMassAIEntitySubsystem* OwnerSubsystemPtr = WeakOwnerSubsystem.Get();
			UMassProcessor* SpawnInitializer = OwnerSubsystemPtr ? OwnerSubsystemPtr->GetOrCreateSpawnInitializer(*SpawnerSystem, InEntityManager) : nullptr;
			if (SpawnInitializer)
			{
				UE::Mass::Executor::RunProcessorsView(MakeArrayView(&SpawnInitializer, 1), ProcessingContext, CreationContext->GetEntityCollections(InEntityManager));
			}
		});

		// Deferred build; reported success if handles were reserved.
		return true;
	}

	bool SpawnDeferredFromTemplate(
		FMassEntityManager& EntityManager,
		UMassSpawnerSubsystem& SpawnerSubsystem,
		const FMassEntityTemplate& EntityTemplate,
		const int32 Count,
		TArray<FMassEntityHandle>& OutHandles,
		UNeonMassAIEntitySubsystem& OwnerSubsystem,
		TSubclassOf<UMassProcessor> SpawnInitializerClass);

	bool SpawnImmediateFromTemplate(
		UMassSpawnerSubsystem& SpawnerSubsystem,
		const FMassEntityTemplate& EntityTemplate,
		const int32 Count,
		TArray<FMassEntityHandle>& OutHandles,
		UNeonMassAIEntitySubsystem& OwnerSubsystem,
		TSubclassOf<UMassProcessor> SpawnInitializerClass)
	{
		if (Count <= 0)
		{
			return false;
		}

		UE_LOG(LogNeonMassAI, Log, TEXT("%s immediate template spawn (Count:%d)"), LogContext, Count);

		FMassEntityManager& EntityManager = SpawnerSubsystem.GetEntityManagerChecked();
		if (EntityManager.IsProcessing())
		{
			UE_LOG(LogNeonMassAI, Error, TEXT("%s immediate spawn called while Mass is processing; abort"), LogContext);
			return false;
		}

		UE_LOG(LogNeonMassAI, Log, TEXT("%s flushing pending Mass commands before immediate spawn"), LogContext);
		EntityManager.FlushCommands();

		TSharedPtr<FMassEntityManager::FEntityCreationContext> CreationContext = SpawnerSubsystem.SpawnEntities(
			EntityTemplate,
			Count,
			OutHandles);

		UMassProcessor* SpawnInitializer = nullptr;
		if (SpawnInitializerClass)
		{
			SpawnInitializer = OwnerSubsystem.GetOrCreateSpawnInitializer(SpawnerSubsystem, EntityManager, SpawnInitializerClass);
		}

		if (SpawnInitializer && CreationContext.IsValid())
		{
			FMassProcessingContext ProcessingContext(EntityManager, /*TimeDelta=*/0.0f);
			UE::Mass::Executor::RunProcessorsView(MakeArrayView(&SpawnInitializer, 1), ProcessingContext, CreationContext->GetEntityCollections(EntityManager));
		}

		const bool bSuccess = CreationContext.IsValid() && OutHandles.Num() == Count;
		if (!bSuccess)
		{
			UE_LOG(LogNeonMassAI, Warning, TEXT("%s failed to spawn Mass entities (Requested:%d Result:%d)"), LogContext, Count, OutHandles.Num());
		}
		return bSuccess;
	}

	bool SpawnDeferredFromTemplate(
		FMassEntityManager& EntityManager,
		UMassSpawnerSubsystem& SpawnerSubsystem,
		const FMassEntityTemplate& EntityTemplate,
		const int32 Count,
		TArray<FMassEntityHandle>& OutHandles,
		UNeonMassAIEntitySubsystem& OwnerSubsystem,
		TSubclassOf<UMassProcessor> SpawnInitializerClass)
	{
		if (Count <= 0)
		{
			return false;
		}

		TArray<FMassEntityHandle> ReservedHandles;
		ReservedHandles.Reserve(Count);
		EntityManager.BatchReserveEntities(Count, ReservedHandles);

		OutHandles = ReservedHandles;

		const TWeakObjectPtr<UMassSpawnerSubsystem> WeakSpawnerSubsystem = &SpawnerSubsystem;
		const TWeakObjectPtr<UNeonMassAIEntitySubsystem> WeakOwnerSubsystem = &OwnerSubsystem;
		const FMassEntityTemplateID TemplateID = EntityTemplate.GetTemplateID();
		EntityManager.Defer().PushCommand<FMassDeferredCreateCommand>([WeakSpawnerSubsystem, WeakOwnerSubsystem, SpawnInitializerClass, TemplateID, ReservedHandles](FMassEntityManager& InEntityManager)
		{
			UE_LOG(LogNeonMassAI, Log, TEXT("%s deferred template spawn executing (TemplateID:%s Count:%d)"), LogContext, *TemplateID.ToString(), ReservedHandles.Num());

			if (!WeakSpawnerSubsystem.IsValid())
			{
				return;
			}

			UMassSpawnerSubsystem* SpawnerSystem = WeakSpawnerSubsystem.Get();
			const FMassEntityTemplate* DeferredTemplate = SpawnerSystem->GetMassEntityTemplate(TemplateID);
			if (DeferredTemplate == nullptr)
			{
				return;
			}

			TArray<FMassEntityHandle> ReservedCopy = ReservedHandles;
			TSharedRef<FMassEntityManager::FEntityCreationContext> CreationContext = InEntityManager.BatchCreateReservedEntities(
				DeferredTemplate->GetArchetype(),
				DeferredTemplate->GetSharedFragmentValues(),
				ReservedCopy);

			InEntityManager.BatchSetEntityFragmentValues(CreationContext->GetEntityCollections(InEntityManager), DeferredTemplate->GetInitialFragmentValues());

			UNeonMassAIEntitySubsystem* OwnerSubsystemPtr = WeakOwnerSubsystem.Get();
			UMassProcessor* SpawnInitializer = OwnerSubsystemPtr ? OwnerSubsystemPtr->GetOrCreateSpawnInitializer(*SpawnerSystem, InEntityManager, SpawnInitializerClass) : nullptr;
			if (SpawnInitializer)
			{
				FMassProcessingContext ProcessingContext(InEntityManager, /*TimeDelta=*/0.0f);
				UE::Mass::Executor::RunProcessorsView(MakeArrayView(&SpawnInitializer, 1), ProcessingContext, CreationContext->GetEntityCollections(InEntityManager));
			}
		});

		return true;
	}
}

bool UNeonMassAIEntitySubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	if (!Super::ShouldCreateSubsystem(Outer))
	{
		return false;
	}
	
	UWorld* World = Cast<UWorld>(Outer);
	return World != nullptr; // 允许服务端和客户端，后续接口自行做权限控制
}

void UNeonMassAIEntitySubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	if (UWorld* World = GetWorld())
	{
		if (World->GetNetMode() != NM_Client)
		{
			UNeonMassAIServerActorSpawnerSubsystem* SpawnerSubsystem = Collection.InitializeDependency<UNeonMassAIServerActorSpawnerSubsystem>();
			check(SpawnerSubsystem);
			SpawnerSubsystem->GetActorSpawnedDelegate().AddUniqueDynamic(this, &UNeonMassAIEntitySubsystem::OnEntityActorSpawned);
			SpawnerSubsystem->GetActorDespawnedDelegate().AddUniqueDynamic(this, &UNeonMassAIEntitySubsystem::OnEntityActorDespawned);
		}
	}
}

void UNeonMassAIEntitySubsystem::Deinitialize()
{
	TemplateCache.Reset();
	EntityActorSpawnListeners.Reset();
	EntityActorDespawnListeners.Reset();
	EntityActorSpawnedDelegate.Clear();
	EntityActorDespawnedDelegate.Clear();
	SpawnInitializer = nullptr;
	if (UWorld* World = GetWorld())
	{
		if (World->GetNetMode() != NM_Client)
		{
			if (UNeonMassAIServerActorSpawnerSubsystem* SpawnerSubsystem = World->GetSubsystem<UNeonMassAIServerActorSpawnerSubsystem>())
			{
				SpawnerSubsystem->GetActorSpawnedDelegate().RemoveDynamic(this, &UNeonMassAIEntitySubsystem::OnEntityActorSpawned);
				SpawnerSubsystem->GetActorDespawnedDelegate().RemoveDynamic(this, &UNeonMassAIEntitySubsystem::OnEntityActorDespawned);
			}
		}
	}
	Super::Deinitialize();
}

bool UNeonMassAIEntitySubsystem::SpawnEntity(const FNeonAISpawnParameters& SpawnParams, FNeonMassAISpawnResult& OutSpawnResult)
{
	TArray<FNeonAISpawnParameters> Params;
	Params.Add(SpawnParams);

	TArray<FNeonMassAISpawnResult> SpawnResults;
	const bool bSuccess = SpawnInternal(Params, SpawnResults);
	OutSpawnResult = bSuccess && SpawnResults.Num() > 0 ? SpawnResults[0] : FNeonMassAISpawnResult();
	return bSuccess;
}

bool UNeonMassAIEntitySubsystem::SpawnEntities(const TArray<FNeonAISpawnParameters>& SpawnParamsArray, TArray<FNeonMassAISpawnResult>& OutSpawnResults)
{
	return SpawnInternal(SpawnParamsArray, OutSpawnResults);
}

bool UNeonMassAIEntitySubsystem::K2_SpawnEntity(const FGameplayTag& Type,
	const FNeonAISpawnRuntimeParameters& RuntimeParams, FNeonMassAISpawnResult& OutResult)
{
	FNeonAISpawnParameters SpawnParams = MakeSpawnParametersSync(Type, RuntimeParams);
	return SpawnEntity(SpawnParams, OutResult);
}

FNeonAISpawnParameters UNeonMassAIEntitySubsystem::MakeSpawnParametersSync(const FGameplayTag& Type,
	const FNeonAISpawnRuntimeParameters& SpawnParams) const
{
	FNeonAISpawnParameters SpawnParameters;
	if (const UNeonAIManager* AIManager = UNeonAIManager::Get(GetWorld()))
	{
		if (const FNeonAICharacterConfigTableRow* CharacterConfigRow = AIManager->TryGetCharacterConfigTableRow(Type))
		{
			ensure(Type == FGameplayTag::RequestGameplayTag(CharacterConfigRow->Tag));
			if (!CharacterConfigRow->AIConfigAsset.IsNull())
			{
				if (const UNeonAIConfigAsset* AIConfigAsset = CharacterConfigRow->AIConfigAsset.LoadSynchronous())
				{
					SpawnParameters.AIType = Type;
					SpawnParameters.PawnClass = AIConfigAsset->CharacterClass;
					SpawnParameters.ConfigAsset = AIConfigAsset;
					SpawnParameters.RuntimeParameters = SpawnParams;
				}
				else
				{
					NEON_UE_LOG(this, LogNeonAISpawn, Error, TEXT("MakeSpawnParametersSync failed, AIConfigAsset load failed, Type: %s"), *Type.GetTagName().ToString());
				}
			}
			else
			{
				NEON_UE_LOG(this, LogNeonAISpawn, Error, TEXT("MakeSpawnParametersSync failed, AIConfigAsset is null, Type: %s"), *Type.GetTagName().ToString());
			}
			SpawnParameters.TypeID = CharacterConfigRow->ID;
			return SpawnParameters;
		}
	}
	
	return SpawnParameters;
}

bool UNeonMassAIEntitySubsystem::SpawnClientEntitiesFromConfig(const FMassEntityConfig& EntityConfig, int32 Count, TArray<FMassEntityHandle>& OutSpawnResults, bool& bOutDeferred)
{
	bOutDeferred = false;

	UWorld* World = GetWorld();
	if (!World || World->GetNetMode() != NM_Client)
	{
		UE_LOG(LogNeonMassAI, Warning, TEXT("%s SpawnClientEntitiesFromConfig only allowed on clients"), LogContext);
		return false;
	}

	if (!IsSpawnEnabled())
	{
		UE_LOG(LogNeonMassAI, Warning, TEXT("%s spawn interface is disabled"), LogContext);
		return false;
	}	

	if (Count <= 0 || EntityConfig.IsEmpty())
	{
		return false;
	}

	UMassSpawnerSubsystem* SpawnerSubsystem = GetSpawnerSubsystem();
	if (!SpawnerSubsystem)
	{
		UE_LOG(LogNeonMassAI, Warning, TEXT("%s cannot locate MassSpawnerSubsystem on client"), LogContext);
		return false;
	}

	const FMassEntityTemplate& EntityTemplate = EntityConfig.GetOrCreateEntityTemplate(*World);
	FMassEntityManager& EntityManager = SpawnerSubsystem->GetEntityManagerChecked();

	if (EntityManager.IsProcessing())
	{
		bOutDeferred = true;
		return SpawnDeferredFromTemplate(EntityManager, *SpawnerSubsystem, EntityTemplate, Count, OutSpawnResults, *this, UNeonMassAIEntitySpawnClientInitializer::StaticClass());
	}

	return SpawnImmediateFromTemplate(*SpawnerSubsystem, EntityTemplate, Count, OutSpawnResults, *this, UNeonMassAIEntitySpawnClientInitializer::StaticClass());
}

void UNeonMassAIEntitySubsystem::BindEntityActorSpawnedDelegate(FMassEntityHandle EntityHandle, UObject* Object, FName FunctionName)
{
	if (!Object || !EntityHandle.IsValid() || FunctionName == NAME_None) return;

	UWorld* World = GetWorld();
	if (!World) return;
	
	FMassEntityManager& EntityManager = UE::Mass::Utils::GetEntityManagerChecked(*World);
	if (!EntityManager.IsEntityValid(EntityHandle)) return;

	FScriptDelegate Delegate;
	Delegate.BindUFunction(Object, FunctionName);
	EntityActorSpawnListeners.FindOrAdd(EntityHandle).OnActorSpawned.AddUnique(Delegate);
}

void UNeonMassAIEntitySubsystem::UnbindEntityActorSpawnedDelegate(FMassEntityHandle EntityHandle, UObject* Object, FName FunctionName)
{
	if (!Object || !EntityHandle.IsValid() || FunctionName == NAME_None) return;

	UWorld* World = GetWorld();
	if (!World) return;
	
	FMassEntityManager& EntityManager = UE::Mass::Utils::GetEntityManagerChecked(*World);
	if (!EntityManager.IsEntityValid(EntityHandle)) return;

	FScriptDelegate Delegate;
	Delegate.BindUFunction(Object, FunctionName);
	auto& Listener = EntityActorSpawnListeners.FindOrAdd(EntityHandle);
	Listener.OnActorSpawned.Remove(Delegate);

	if (!Listener.OnActorSpawned.IsBound())
	{
		EntityActorSpawnListeners.Remove(EntityHandle);
	}
}

void UNeonMassAIEntitySubsystem::BindEntityActorDespawnedDelegate(FMassEntityHandle EntityHandle, UObject* Object, FName FunctionName)
{
	if (!Object || !EntityHandle.IsValid() || FunctionName == NAME_None) return;

	UWorld* World = GetWorld();
	if (!World) return;
	
	FMassEntityManager& EntityManager = UE::Mass::Utils::GetEntityManagerChecked(*World);
	if (!EntityManager.IsEntityValid(EntityHandle)) return;

	FScriptDelegate Delegate;
	Delegate.BindUFunction(Object, FunctionName);
	EntityActorDespawnListeners.FindOrAdd(EntityHandle).OnActorDespawned.AddUnique(Delegate);
}

void UNeonMassAIEntitySubsystem::UnbindEntityActorDespawnedDelegate(FMassEntityHandle EntityHandle, UObject* Object, FName FunctionName)
{
	if (!Object || !EntityHandle.IsValid() || FunctionName == NAME_None) return;

	UWorld* World = GetWorld();
	if (!World) return;
	
	FMassEntityManager& EntityManager = UE::Mass::Utils::GetEntityManagerChecked(*World);
	if (!EntityManager.IsEntityValid(EntityHandle)) return;

	FScriptDelegate Delegate;
	Delegate.BindUFunction(Object, FunctionName);
	auto& Listener = EntityActorDespawnListeners.FindOrAdd(EntityHandle);
	Listener.OnActorDespawned.Remove(Delegate);

	if (!Listener.OnActorDespawned.IsBound())
	{
		EntityActorDespawnListeners.Remove(EntityHandle);
	}
}

void UNeonMassAIEntitySubsystem::BindActorSpawnedDelegate(UObject* Object, FName FunctionName)
{
	if (!Object || FunctionName == NAME_None) return;

	FScriptDelegate Delegate;
	Delegate.BindUFunction(Object, FunctionName);
	EntityActorSpawnedDelegate.AddUnique(Delegate);
}

void UNeonMassAIEntitySubsystem::UnbindActorSpawnedDelegate(UObject* Object, FName FunctionName)
{
	if (!Object || FunctionName == NAME_None) return;

	FScriptDelegate Delegate;
	Delegate.BindUFunction(Object, FunctionName);
	EntityActorSpawnedDelegate.Remove(Delegate);

	for (auto It = EntityActorSpawnListeners.CreateIterator(); It; ++It)
	{
		It->Value.OnActorSpawned.Remove(Delegate);
		if (!It->Value.OnActorSpawned.IsBound())
		{
			It.RemoveCurrent();
		}
	}
}

void UNeonMassAIEntitySubsystem::BindActorDespawnedDelegate(UObject* Object, FName FunctionName)
{
	if (!Object || FunctionName == NAME_None) return;

	FScriptDelegate Delegate;
	Delegate.BindUFunction(Object, FunctionName);
	EntityActorDespawnedDelegate.AddUnique(Delegate);
}

void UNeonMassAIEntitySubsystem::UnbindActorDespawnedDelegate(UObject* Object, FName FunctionName)
{
	if (!Object || FunctionName == NAME_None) return;

	FScriptDelegate Delegate;
	Delegate.BindUFunction(Object, FunctionName);
	EntityActorDespawnedDelegate.Remove(Delegate);

	for (auto It = EntityActorDespawnListeners.CreateIterator(); It; ++It)
	{
		It->Value.OnActorDespawned.Remove(Delegate);
		if (!It->Value.OnActorDespawned.IsBound())
		{
			It.RemoveCurrent();
		}
	}
}

bool UNeonMassAIEntitySubsystem::SpawnInternal(const TArray<FNeonAISpawnParameters>& SpawnParamsArray, TArray<FNeonMassAISpawnResult>& OutSpawnResults)
{
	UWorld* World = GetWorld();
	if (!World || SpawnParamsArray.IsEmpty())
	{
		return false;
	}
	
	if (!IsSpawnEnabled())
	{
		UE_LOG(LogNeonMassAI, Warning, TEXT("%s spawn interface is disabled"), LogContext);
		return false;
	}

	OutSpawnResults.Reset();

	if (IsClientWorld())
	{
		UE_LOG(LogNeonMassAI, Warning, TEXT("%s spawn interface is disabled on clients"), LogContext);
		return false;
	}

	UMassSpawnerSubsystem* SpawnerSubsystem = GetSpawnerSubsystem();
	if (!SpawnerSubsystem)
	{
		UE_LOG(LogNeonMassAI, Error, TEXT("%s failed to locate UMassSpawnerSubsystem"), LogContext);
		return false;
	}

	FMassEntityManager& EntityManager = UE::Mass::Utils::GetEntityManagerChecked(*World);

	UNeonAIEnvironmentSubsystem* EnvironmentSubsystem = World->GetSubsystem<UNeonAIEnvironmentSubsystem>();

	TArray<FNeonAISpawnParameters> EffectiveSpawnParams = SpawnParamsArray;
	if (EnvironmentSubsystem)
	{
		for (int32 Index = 0; Index < SpawnParamsArray.Num(); ++Index)
		{
			const FNeonAISpawnParameters& InputParam = SpawnParamsArray[Index];
			if (!EnvironmentSubsystem->ShouldAffectSpawning(InputParam.RuntimeParameters))
			{
				continue;
			}

			bool bOverridden = false;
			const FGameplayTag OverrideTag = EnvironmentSubsystem->ResolveSpawnTag(InputParam.AIType, InputParam.RuntimeParameters, bOverridden);
			if (!bOverridden || !OverrideTag.IsValid() || OverrideTag == InputParam.AIType)
			{
				continue;
			}

			FNeonAISpawnParameters OverrideParams = MakeSpawnParametersSync(OverrideTag, InputParam.RuntimeParameters);
			if (OverrideParams.PawnClass.Get())
			{
				EffectiveSpawnParams[Index] = MoveTemp(OverrideParams);
			}
			else
			{
				UE_LOG(LogNeonMassAI, Warning, TEXT("%s environment override resolved tag %s but failed to load pawn config, keep base tag %s"),
					LogContext,
					*OverrideTag.ToString(),
					*InputParam.AIType.ToString());
			}
		}
	}

	struct FSpawnGroup
	{
		FGameplayTag Tag;
		const FMassEntityTemplate* Template = nullptr;
		FMassEntityTemplateID TemplateID;
		TArray<TPair<int32, FNeonAISpawnParameters>> Items;
	};

	TArray<FSpawnGroup> SpawnGroups;
	TMap<FGameplayTag, int32> TagToGroupIndex;

	for (int32 Index = 0; Index < EffectiveSpawnParams.Num(); ++Index)
	{
		const FNeonAISpawnParameters& SpawnParam = EffectiveSpawnParams[Index];
		const int32* GroupIdxPtr = TagToGroupIndex.Find(SpawnParam.AIType);
		int32 GroupIndex = INDEX_NONE;
		if (GroupIdxPtr)
		{
			GroupIndex = *GroupIdxPtr;
		}
		else
		{
			GroupIndex = SpawnGroups.Add({SpawnParam.AIType});
			TagToGroupIndex.Add(SpawnParam.AIType, GroupIndex);
		}

		SpawnGroups[GroupIndex].Items.Add({Index, SpawnParam});
	}

	bool bAllResolved = true;
	for (FSpawnGroup& Group : SpawnGroups)
	{
		const FNeonAISpawnParameters& SampleParam = Group.Items[0].Value;
		if (!ResolveEntityTemplate(SampleParam, Group.Template, Group.TemplateID) || Group.Template == nullptr)
		{
			bAllResolved = false;
			Group.Template = nullptr;
			continue;
		}
	}

	if (!bAllResolved || SpawnGroups.IsEmpty())
	{
		return false;
	}

	const bool bForceDeferred = CVarNeonMassForceDeferredSpawn.GetValueOnGameThread() > 0;
	const bool bShouldDefer = EntityManager.IsProcessing() || bForceDeferred;

	OutSpawnResults.Init(FNeonMassAISpawnResult(), SpawnParamsArray.Num());

	for (const FSpawnGroup& Group : SpawnGroups)
	{
		if (Group.Template == nullptr)
		{
			continue;
		}

		TArray<FNeonAISpawnParameters> GroupParams;
		GroupParams.Reserve(Group.Items.Num());
		for (const TPair<int32, FNeonAISpawnParameters>& Item : Group.Items)
		{
			GroupParams.Add(Item.Value);
		}

		TArray<FNeonMassAISpawnResult> GroupResults;
		const bool bGroupSpawned = bShouldDefer
			? SpawnDeferredDuringProcessing(EntityManager, *SpawnerSubsystem, *Group.Template, Group.TemplateID, GroupParams, GroupResults, *this)
			: SpawnImmediate(*SpawnerSubsystem, *Group.Template, Group.TemplateID, GroupParams, GroupResults);

		if (!bGroupSpawned || GroupResults.Num() != GroupParams.Num())
		{
			UE_LOG(LogNeonMassAI, Error, TEXT("%s failed to spawn group (TemplateID:%s Requested:%d Result:%d)"), LogContext, *Group.TemplateID.ToString(), GroupParams.Num(), GroupResults.Num());
			return false;
		}

		for (int32 ResultIdx = 0; ResultIdx < GroupResults.Num(); ++ResultIdx)
		{
			const int32 OriginalIndex = Group.Items[ResultIdx].Key;
			OutSpawnResults[OriginalIndex] = GroupResults[ResultIdx];
		}
	}

	return true;
}

bool UNeonMassAIEntitySubsystem::ResolveEntityTemplate(const FNeonAISpawnParameters& SpawnParams, const FMassEntityTemplate*& OutTemplate, FMassEntityTemplateID& OutTemplateID)
{
	OutTemplate = nullptr;
	OutTemplateID.Invalidate();

	UWorld* World = GetWorld();
	if (!World)
	{
		return false;
	}

	const UNeonMassAISettings* Settings = GetDefault<UNeonMassAISettings>();
	if (!Settings)
	{
		UE_LOG(LogNeonMassAI, Error, TEXT("%s MassAI settings not found"), LogContext);
		return false;
	}

	const FGameplayTag& SpawnTag = SpawnParams.AIType;

	if (!SpawnTag.IsValid())
	{
		UE_LOG(LogNeonMassAI, Error, TEXT("%s SpawnTag is not valid"), LogContext);
		return false;
	}
	
	TSoftObjectPtr<UMassEntityConfigAsset> SelectedConfig = nullptr;
	
	for (const FNeonMassAIEntityTagConfig& TagConfig : Settings->TagEntityConfigs)
	{
		if (TagConfig.Tag.IsValid() && SpawnTag.MatchesTag(TagConfig.Tag) && !TagConfig.EntityConfig.IsNull())
		{
			SelectedConfig = TagConfig.EntityConfig;
			break;
		}
	}

	if (SelectedConfig.IsNull())
	{
		if (const UNeonAIManager* AIManager = UNeonAIManager::Get(World))
		{
			const ENeonMonsterSizeType MonsterSize = AIManager->GetMonsterSizeByTag(SpawnTag);
			if (MonsterSize != ENeonMonsterSizeType::Max)
			{
				if (const TSoftObjectPtr<UMassEntityConfigAsset>* SizeConfig = Settings->MonsterSizeEntityConfigs.Find(MonsterSize))
				{
					SelectedConfig = *SizeConfig;
				}
			}
		}
	}

	if (SelectedConfig.IsNull())
	{
		SelectedConfig = Settings->DefaultAIEntityConfig;
	}

	if (SelectedConfig.IsNull())
	{
		UE_LOG(LogNeonMassAI, Error, TEXT("%s DefaultAIEntityConfig is not set"), LogContext);
		return false;
	}

	const FSoftObjectPath ConfigPath = SelectedConfig.ToSoftObjectPath();
	UMassEntityConfigAsset* ConfigAsset = nullptr;
	FTemplateCacheEntry* CacheEntry = TemplateCache.Find(ConfigPath);
	if (CacheEntry && CacheEntry->ConfigAsset.IsValid())
	{
		ConfigAsset = const_cast<UMassEntityConfigAsset*>(CacheEntry->ConfigAsset.Get());
	}

	if (!ConfigAsset)
	{
		ConfigAsset = SelectedConfig.LoadSynchronous();
		CacheEntry = &TemplateCache.FindOrAdd(ConfigPath);
		CacheEntry->ConfigAsset = ConfigAsset;
		CacheEntry->TemplateID.Invalidate();
	}

	if (!ConfigAsset)
	{
		UE_LOG(LogNeonMassAI, Error, TEXT("%s failed to load EntityConfig asset %s"), LogContext, *SelectedConfig.ToString());
		return false;
	}

	const FMassEntityTemplate& EntityTemplate = ConfigAsset->GetConfig().GetOrCreateEntityTemplate(*World);
	if (!CacheEntry->TemplateID.IsValid())
	{
		CacheEntry->TemplateID = EntityTemplate.GetTemplateID();
	}

	OutTemplate = &EntityTemplate;
	OutTemplateID = CacheEntry->TemplateID;
	return true;
}

UMassSpawnerSubsystem* UNeonMassAIEntitySubsystem::GetSpawnerSubsystem() const
{
	if (UWorld* World = GetWorld())
	{
		return World->GetSubsystem<UMassSpawnerSubsystem>();
	}
	return nullptr;
}

bool UNeonMassAIEntitySubsystem::IsClientWorld() const
{
	const UWorld* World = GetWorld();
	return World && World->GetNetMode() == NM_Client;
}

void UNeonMassAIEntitySubsystem::OnEntityActorSpawned(FMassEntityHandle EntityHandle, AActor* SpawnedActor)
{
	if (EntityHandle.IsValid() && IsValid(SpawnedActor))
	{
		if (EntityActorSpawnedDelegate.IsBound())
		{
			EntityActorSpawnedDelegate.Broadcast(EntityHandle, SpawnedActor);
		}
		
		if (auto* Listener = EntityActorSpawnListeners.Find(EntityHandle))
		{
			Listener->OnActorSpawned.Broadcast(EntityHandle, SpawnedActor);
		}
	}
}

void UNeonMassAIEntitySubsystem::OnEntityActorDespawned(FMassEntityHandle EntityHandle, AActor* DespawnedActor)
{
	if (EntityHandle.IsValid() && IsValid(DespawnedActor))
	{
		if (EntityActorDespawnedDelegate.IsBound())
		{
			EntityActorDespawnedDelegate.Broadcast(EntityHandle, DespawnedActor);
		}
		
		if (auto* Listener = EntityActorDespawnListeners.Find(EntityHandle))
		{
			Listener->OnActorDespawned.Broadcast(EntityHandle, DespawnedActor);
			EntityActorDespawnListeners.Remove(EntityHandle);
		}
	}
}

UMassProcessor* UNeonMassAIEntitySubsystem::GetOrCreateSpawnInitializer(UMassSpawnerSubsystem& SpawnerSubsystem, FMassEntityManager& EntityManager)
{
	return GetOrCreateSpawnInitializer(SpawnerSubsystem, EntityManager, UNeonMassAIEntitySpawnInitializer::StaticClass());
}

UMassProcessor* UNeonMassAIEntitySubsystem::GetOrCreateSpawnInitializer(UMassSpawnerSubsystem& SpawnerSubsystem, FMassEntityManager& EntityManager, TSubclassOf<UMassProcessor> InitializerClass)
{
	if (!InitializerClass)
	{
		return nullptr;
	}

	if (!IsValid(SpawnInitializer) || SpawnInitializer->GetClass() != InitializerClass)
	{
		// Mirror MassSpawnerSubsystem::GetSpawnDataInitializer: reuse a single initializer instead of allocating per deferred command.
		SpawnInitializer = NewObject<UMassProcessor>(&SpawnerSubsystem, InitializerClass);
	}

	if (SpawnInitializer && !SpawnInitializer->IsInitialized())
	{
		// Initialize each time to ensure the processor has the current Mass manager reference.
		SpawnInitializer->CallInitialize(&SpawnerSubsystem, EntityManager.AsShared());
	}

	return SpawnInitializer;
}

bool UNeonMassAIEntitySubsystem::K2_DespawnEntities(TArray<FMassEntityHandle>& EntitiesToDespawn)
{
	if (GetWorld()->GetNetMode() == NM_Client || EntitiesToDespawn.IsEmpty())
	{
		return false;
	}

	FMassEntityManager& EntityManager = UE::Mass::Utils::GetEntityManagerChecked(GetWorldRef());

	TArray<FMassEntityHandle> ValidEntitiesToDespawn;
	for (const FMassEntityHandle& Entity : EntitiesToDespawn)
	{
		if (EntityManager.IsEntityActive(Entity))
		{
			ValidEntitiesToDespawn.Add(Entity);
			UE_LOG(LogNeonMassAI, Log, TEXT("Despawn Entity ready %s"), *Entity.DebugGetDescription());
		}
		else
		{
			// if (EntityManager.IsEntityReserved(Entity))
			// {
			// 	EntityManager.ReleaseReservedEntity(Entity);
			// 	UE_LOG(LogNeonMassAI, Log, TEXT("Despawn Entity released %s"), *Entity.DebugGetDescription());
			// }
			// // TODO: 还有特定的Entity需要处理，正在创建、刚Built完成等情况
			// else
			{
				UE_LOG(LogNeonMassAI, Warning, TEXT("Despawn Entity not active %s"), *Entity.DebugGetDescription());
			}
		}
	}

	if (ValidEntitiesToDespawn.IsEmpty())
	{
		return false;
	}

	UMassSignalSubsystem* SignalSubsystem = GetWorld()->GetSubsystem<UMassSignalSubsystem>();
	if (!SignalSubsystem)
	{
		return false;
	}
	SignalSubsystem->SignalEntities(UE::NeonMassAI::CharacterDeadFinishSignal, ValidEntitiesToDespawn);
	
	return EntitiesToDespawn.Num() == ValidEntitiesToDespawn.Num();
}

bool UNeonMassAIEntitySubsystem::IsSpawnEnabled() const
{
	return CVarNeonMassEnableSpawn.GetValueOnGameThread() > 0;
}
