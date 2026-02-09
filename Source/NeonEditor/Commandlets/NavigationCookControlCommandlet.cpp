// Fill out your copyright notice in the Description page of Project Settings.


#include "NavigationCookControlCommandlet.h"

#include "EditorWorldUtils.h"
#include "FileHelpers.h"
#include "NavigationData.h"
#include "StaticMeshCompiler.h"
#include "AI/NavigationSystemBase.h"
#include "AI/Navigation/NeonRecastNavMesh.h"
#include "AssetRegistry/AssetData.h"
#include "Engine/Level.h"
#include "Engine/World.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "UObject/SavePackage.h"
#include "Utilities/PCGMapGeneratorContext.h"
#include "WorldPartition/ActorDescContainerInstance.h"
#include "WorldPartition/WorldPartition.h"
#include "WorldPartition/WorldPartitionEditorHash.h"
#include "WorldPartition/WorldPartitionSubsystem.h"
#include "WorldPartition/LoaderAdapter/LoaderAdapterShape.h"
#include "WorldPartition/NavigationData/NavigationDataChunkActor.h"

DEFINE_LOG_CATEGORY_STATIC(LogNavigationActorCookControl, Log, All);

namespace NavigationActorCookControlInternal
{

void WorldPartitionLoopActorDesc(UWorldPartition* WorldPartition, const TFunctionRef<bool(const FWorldPartitionActorDesc*)>& OnActorDesc)
{
	if (WorldPartition)
	{
		WorldPartition->ForEachActorDescContainerInstanceBreakable([&](const UActorDescContainerInstance* ActorDescContainer)->bool
		{
			for (UActorDescContainerInstance::TConstIterator<> Iterator(ActorDescContainer); Iterator; ++Iterator)
			{
				if (!OnActorDesc(Iterator->GetActorDesc()))
				{
					return false;
				}
			}
			return true;
		});
	}
}

FAssetData GetAssetDataFromActorDesc(const IAssetRegistry& AssetRegistry, const FWorldPartitionActorDesc* ActorDesc)
{
	// const auto& AssetRegistry = FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry").Get();
	return AssetRegistry.GetAssetByObjectPath(ActorDesc->GetActorSoftPath());
}

template<typename TActor>
void TryUpdateIsEditorOnly(UWorld* World, bool bIsEditorOnly, TArray<UPackage*>& OutPackages) requires (std::is_base_of_v<AActor, TActor>)
{
	for (TActorIterator<TActor> It(World); It; ++It)
	{
		if (auto* NaviData = Cast<TActor>(*It))
		{
			if (NaviData->IsEditorOnly() != bIsEditorOnly)
			{
				NaviData->bIsEditorOnlyActor = bIsEditorOnly;
				(void)NaviData->MarkPackageDirty();
				OutPackages.Add(NaviData->GetPackage());
			}
		}
	}
}

bool SavePackages(const TArray<UPackage*>& PackagesToSave)
{
	// Save packages
	TRACE_CPUPROFILER_EVENT_SCOPE(SavingPackages);
	UE_LOG(LogNavigationActorCookControl, Display, TEXT("Saving %d packages."), PackagesToSave.Num());

	for (UPackage* Package : PackagesToSave)
	{
		UE_LOG(LogNavigationActorCookControl, Verbose, TEXT("   Saving package  %s."), *Package->GetName());
		FString PackageFileName = SourceControlHelpers::PackageFilename(Package);
		FSavePackageArgs SaveArgs;
		SaveArgs.TopLevelFlags = RF_Standalone;
		SaveArgs.SaveFlags = SAVE_Async;
		if (!UPackage::SavePackage(Package, nullptr, *PackageFileName, SaveArgs))
		{
			UE_LOG(LogNavigationActorCookControl, Error, TEXT("   Error saving package %s."), *Package->GetName());
			return false;
		}
	}

	UPackage::WaitForAsyncFileWrites();
	return true;
}

bool SyncNavActorIsEditorOnlyProperties(UWorld* World, bool bIsEditorOnly)
{
	UE_LOG(LogNavigationActorCookControl, Display, TEXT("Initializing world '%s' for navigation build..."), *World->GetName());

	// 初始化世界以进行游戏模拟, 确保全局上下文指向我们正在处理的世界
	FWorldContext& WorldContext = GEditor->GetEditorWorldContext(true);
	WorldContext.SetCurrentWorld(World);
	UWorld* PrevGWorld = GWorld;
	GWorld = World;

	// Setup the world.
	World->WorldType = EWorldType::Editor;
	World->AddToRoot();
	if (!World->bIsWorldInitialized)
	{
		UWorld::InitializationValues IVS;
		IVS.RequiresHitProxies(false);
		IVS.ShouldSimulatePhysics(false);
		IVS.EnableTraceCollision(false);
		IVS.CreateNavigation(false);
		IVS.CreateAISystem(false);
		IVS.AllowAudioPlayback(false);
		IVS.CreatePhysicsScene(true);

		World->InitWorld(IVS);
		World->InitializeActorsForPlay(FURL());
		World->PersistentLevel->UpdateModelComponents();
		World->UpdateWorldComponents(true, false);

		World->FlushLevelStreaming(EFlushLevelStreamingType::Full);
	}

	// Make sure static meshes have compiled before generating navigation data
	FStaticMeshCompilingManager::Get().FinishAllCompilation();

	UWorldPartitionSubsystem* WorldPartitionSubsystem = World->GetSubsystem<UWorldPartitionSubsystem>();
	while (!WorldPartitionSubsystem->IsAllStreamingCompleted())
	{
		UE_LOG(LogNavigationActorCookControl, Display, TEXT("Waiting for all streaming to complete..."));
	}

	// 加载世界分区地图!!!
	if (World && World->IsPartitionedWorld() && !World->IsGameWorld())
	{
		UWorldPartition* WorldPartition = World->GetWorldPartition();
		// const FBox Bounds = NavSystem->GetNavigableWorldBounds();
		FBox Bounds = WorldPartition->EditorHash->GetRuntimeWorldBounds();
		// TODO FIXME
		// 2km * 2km max
		if (!Bounds.IsValid)
		{
			Bounds += FVector{-100000, -100000, -100000};
			Bounds += FVector{100000, 100000, 100000};
		}
		UWorldPartitionEditorLoaderAdapter* EditorLoaderAdapter = WorldPartition->CreateEditorLoaderAdapter<FLoaderAdapterShape>(World, Bounds, TEXT("Loaded Region"));
		EditorLoaderAdapter->GetLoaderAdapter()->SetUserCreated(true);
		EditorLoaderAdapter->GetLoaderAdapter()->Load();
		// Make sure level instances are loaded.
		World->BlockTillLevelStreamingCompleted();
	}

	TArray<UPackage*> PackagesToSave;
	TryUpdateIsEditorOnly<ANavigationData>(World, bIsEditorOnly, PackagesToSave);
	TryUpdateIsEditorOnly<ANavigationDataChunkActor>(World, bIsEditorOnly, PackagesToSave);

	// NOTE no need to checkout
	const auto Result = SavePackages(PackagesToSave);
	if (!Result)
	{
		UE_LOG(LogNavigationActorCookControl, Warning, TEXT("failed to save modified packages of %s"), *World->GetName());
	}

	// 不CleanupWorld会崩溃
	World->CleanupWorld();
	// 恢复全局上下文
	WorldContext.SetCurrentWorld(PrevGWorld);
	GWorld = PrevGWorld;

	return Result;
}

}

UNavigationCookControlCommandlet::UNavigationCookControlCommandlet()
{
	IsClient = false;
	IsEditor = true;
	IsServer = false;
	LogToConsole = true;
}

int32 UNavigationCookControlCommandlet::Main(const FString& Params)
{
	TArray<FString> Tokens;
	TArray<FString> Switches;
	TMap<FString, FString> KeyValueMap;
	ParseCommandLine(*Params, Tokens,  Switches, KeyValueMap);
	TArray<FString> MapPackageNames;
	bool bIsEditorOnly = false;
	for (const auto& [Key,  Value] : KeyValueMap)
	{
		if (Key.Equals(TEXT("map"), ESearchCase::IgnoreCase))
		{
			Value.ParseIntoArray(MapPackageNames, TEXT(","), true);
		}
		if (Key.Equals(TEXT("IsEditorOnly"), ESearchCase::IgnoreCase))
		{
			if (Value.Equals(TEXT("true"), ESearchCase::IgnoreCase))
			{
				bIsEditorOnly = true;
			}
		}
	}

	UE_LOG(LogNavigationActorCookControl, Log, TEXT("Reset bIsEditorOnlyActor Attributes of navigation actor s for maps: %s, to %d"), *FString::Join(MapPackageNames, TEXT(",")), bIsEditorOnly)

	const TSet<UClass*> TypeSet {
		ANavigationData::StaticClass(),
		ANavigationDataChunkActor::StaticClass(),
	};

	for (const auto& MapPackageName : MapPackageNames)
	{
		FString WorldLongPackageName;
		FString WorldFilename;
		if (!FPackageName::SearchForPackageOnDisk(MapPackageName, &WorldLongPackageName, &WorldFilename))
		{
			UE_LOG(LogNavigationActorCookControl, Error, TEXT("Package '%s' not found"), *MapPackageName);
			return false;
		}

		// Load the world package
		UPackage* WorldPackage = LoadWorldPackageForEditor(WorldLongPackageName);
		if (!WorldPackage)
		{
			UE_LOG(LogNavigationActorCookControl, Error, TEXT("Couldn't load package %s."), *WorldLongPackageName);
			return false;
		}

		// Find the world in the given package
		UWorld* World = UWorld::FindWorldInPackage(WorldPackage);

		if (!IsValid(World))
		{
			UE_LOG(LogNavigationActorCookControl, Error, TEXT("failed to open map %s"), *MapPackageName)
			continue;
		}
		(void)NavigationActorCookControlInternal::SyncNavActorIsEditorOnlyProperties(World, bIsEditorOnly);
	}

	return 0;
}

void UNavigationCookControlCommandlet::WorldPartitionLoopActorsOfTypeSet(const UWorld* World, const TSet<UClass*>& ActorTypes, const TFunctionRef<bool(AActor*)>& OnActor)
{
	UPackage* Package = World->GetPackage();
	TArray<FAssetData> ExternalObjects;
	const FString ExternalActorsPathForWorld = ULevel::GetExternalActorsPath(Package);
	IAssetRegistry& AssetRegistry = FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry").Get();
	AssetRegistry.GetAssetsByPath(*ExternalActorsPathForWorld, ExternalObjects, /*bRecursive*/true, /*bIncludeOnlyOnDiskAssets*/true);
	Algo::Sort(ExternalObjects, [](const FAssetData& Lhs, const FAssetData& Rhs)->bool
	{
		return Lhs.AssetClassPath.CompareFast(Rhs.AssetClassPath) < 0;
	});

	UE_LOG(LogNavigationActorCookControl, Display, TEXT("%p"), World->GetWorldPartition());
	NavigationActorCookControlInternal::WorldPartitionLoopActorDesc(World->GetWorldPartition(), [&](const FWorldPartitionActorDesc* ActorDesc)->bool
	{
		auto CurData = AssetRegistry.GetAssetByObjectPath(ActorDesc->GetActorSoftPath());
		if (CurData.IsValid())
		{
			bool bMatched = false;
			auto CurClass = CurData.GetClass();
			if (ActorTypes.Contains(CurClass))
			{
				bMatched = true;
			}
			else
			{
				for (const auto* BaseClass : ActorTypes)
				{
					if (CurClass->IsChildOf(BaseClass))
					{
						bMatched = true;
						break;
					}
				}
			}
			if (bMatched)
			{
				auto* Actor = Cast<AActor>(CurData.FastGetAsset(true));
				if (Actor != nullptr)
				{
					OnActor(Actor);
				}
			}
		}
		return true;
	});
}

