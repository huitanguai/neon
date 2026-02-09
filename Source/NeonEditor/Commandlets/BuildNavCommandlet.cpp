// Fill out your copyright notice in the Description page of Project Settings.


#include "BuildNavCommandlet.h"
#include "CollectionManagerModule.h"
#include "Editor.h"
#include "EditorWorldUtils.h"
#include "FileHelpers.h"
#include "ICollectionContainer.h"
#include "ICollectionManager.h"
#include "NavigationSystem.h"
#include "PackageSourceControlHelper.h"
#include "StaticMeshCompiler.h"
#include "AssetRegistry/AssetRegistryHelpers.h"
#include "HAL/FileManager.h"
#include "Misc/PackageName.h"
#include "Modules/ModuleManager.h"
#include "NavMesh/NavMeshBoundsVolume.h"
#include "NavMesh/RecastNavMesh.h"
#include "ProfilingDebugging/ScopedTimers.h"
#include "UObject/SavePackage.h"
#include "WorldPartition/WorldPartition.h"
#include "WorldPartition/WorldPartitionSubsystem.h"
#include "WorldPartition/LoaderAdapter/LoaderAdapterShape.h"
#include "EngineUtils.h"

DEFINE_LOG_CATEGORY_STATIC(LogBuildNavCommandlet, Log, All);

UBuildNavCommandlet::UBuildNavCommandlet(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{}

int32 UBuildNavCommandlet::Main(const FString& Params)
{
	TRACE_CPUPROFILER_EVENT_SCOPE(UBuildNavCommandlet::Main);

	UE_SCOPED_TIMER(TEXT("Execution"), LogBuildNavCommandlet, Display);

	TArray<FString> Tokens, Switches;
	ParseCommandLine(*Params, Tokens, Switches);

	if (Tokens.Num() != 1)
	{
		UE_LOG(LogBuildNavCommandlet, Error, TEXT("Missing world name"));
		return 1;
	}

	if (Switches.Contains(TEXT("Verbose")))
	{
		LogBuildNavCommandlet.SetVerbosity(ELogVerbosity::Verbose);
	}

	if (Switches.Contains(TEXT("CleanPackages")))
	{
		bCleanBuilderPackages = true;
	}
	
	TArray<FString> MapPackagesNames;
	const FString MapPackagesPaths = Tokens[0];
	GetMapPackagesNames(MapPackagesNames, MapPackagesPaths);

	if (MapPackagesNames.IsEmpty())
	{
		UE_LOG(LogBuildNavCommandlet, Error, TEXT("Missing world(s) as the first argument to the commandlet. Either supply the world name directly (WorldName or /Path/To/WorldName), or provide a collection name to have the builder operate on a set of maps."));
		return 1;
	}
	
	// Run the builder on the provided map(s)
	int32 Result = 0;
	uint32 PackageIndex = 0;
	const uint32 PackageCount = MapPackagesNames.Num();
	// 遍历所有MapPackage
	for (const FString& MapPackageName : MapPackagesNames)
	{
		if (PackageCount > 1)
		{
			UE_LOG(LogBuildNavCommandlet, Display, TEXT("##################################################"));
			UE_LOG(LogBuildNavCommandlet, Display, TEXT("[%d / %d] Executing on map %s..."), ++PackageIndex, PackageCount, *MapPackageName);
		}

		// 开始逐个构建导航
		if (!RunBuilder(MapPackageName))
		{
			UE_LOG(LogBuildNavCommandlet, Warning, TEXT("Failed to execute on map %s."), *MapPackageName);
			Result = 1;
		}
	}

	return Result;
}

bool UBuildNavCommandlet::RunBuilder(const FString& InWorldPackageName)
{
	// This will convert incomplete package name to a fully qualified path
	FString WorldLongPackageName;
	FString WorldFilename;
	if (!FPackageName::SearchForPackageOnDisk(InWorldPackageName, &WorldLongPackageName, &WorldFilename))
	{
		UE_LOG(LogBuildNavCommandlet, Error, TEXT("Package '%s' not found"), *InWorldPackageName);
		return false;
	}

	// Load the world package
	UPackage* WorldPackage = LoadWorldPackageForEditor(WorldLongPackageName);
	if (!WorldPackage)
	{
		UE_LOG(LogBuildNavCommandlet, Error, TEXT("Couldn't load package %s."), *WorldLongPackageName);
		return false;
	}

	// Find the world in the given package
	UWorld* World = UWorld::FindWorldInPackage(WorldPackage);
	if (!World)
	{
		UE_LOG(LogBuildNavCommandlet, Error, TEXT("No world in specified package %s."), *WorldLongPackageName);
		return false;
	}
	
	// 真正执行构建导航的地方
	return BuildAndSaveNavigation(World);
}

bool UBuildNavCommandlet::BuildAndSaveNavigation(UWorld* World)
{
    UE_LOG(LogBuildNavCommandlet, Display, TEXT("Initializing world '%s' for navigation build..."), *World->GetName());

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
	
	// Make sure navigation is added and initialized in EditorMode
	FNavigationSystem::AddNavigationSystemToWorld(*World, FNavigationSystemRunMode::EditorMode);
	UNavigationSystemV1* NavSystem = FNavigationSystem::GetCurrent<UNavigationSystemV1>(World);
	if (!NavSystem)
	{
		UE_LOG(LogBuildNavCommandlet, Error, TEXT("FATAL: NavigationSystemV1 could not be created."));
		World->RemoveFromRoot();
		GWorld = PrevGWorld;
		WorldContext.SetCurrentWorld(PrevGWorld);
		return false;
	}

	UWorldPartitionSubsystem* WorldPartitionSubsystem = World->GetSubsystem<UWorldPartitionSubsystem>();
    while (!WorldPartitionSubsystem->IsAllStreamingCompleted())
    {
    	UE_LOG(LogBuildNavCommandlet, Display, TEXT("Waiting for all streaming to complete..."));
    }

	// 加载世界分区地图!!!
	if (World && World->IsPartitionedWorld() && !World->IsGameWorld())
	{
		UWorldPartition* WorldPartition = World->GetWorldPartition();
		const FBox Bounds = NavSystem->GetNavigableWorldBounds();
		UWorldPartitionEditorLoaderAdapter* EditorLoaderAdapter = WorldPartition->CreateEditorLoaderAdapter<FLoaderAdapterShape>(World, Bounds, TEXT("Loaded Region"));
		EditorLoaderAdapter->GetLoaderAdapter()->SetUserCreated(true);
		EditorLoaderAdapter->GetLoaderAdapter()->Load();
		// Make sure level instances are loaded.
		World->BlockTillLevelStreamingCompleted();
	}
	
	// 确保导航系统知道世界已经准备好了
    NavSystem->OnWorldInitDone(FNavigationSystemRunMode::EditorMode);

	// Simulate an engine tick
	// CommandletHelpers::TickEngine(World);

	// 修改RecastNavMesh的bIsWorldPartitioned为false
	for (TActorIterator<ANavigationData> It(World); It; ++It)
	{
		ARecastNavMesh* NavData = Cast<ARecastNavMesh>(*It);
		if (NavData)
		{
			NavData->bIsWorldPartitioned = false;
		}
	}
	
    if (!bCleanBuilderPackages)
    {
    	// 触发完整构建的核心 API
    	FNavigationSystem::Build(*World);
    }
    else
    {
    	for (TActorIterator<ANavMeshBoundsVolume> It(World); It; ++It)
    	{
    		ANavMeshBoundsVolume* Volume = *It;
    		if (Volume)
    		{
    			FVector Location = Volume->GetActorLocation() + FVector(0, 0, NavMeshVolumeZOffset);
    			Volume->SetActorLocation(Location);
    		}
    	}
    	// World->UpdateWorldComponents(true, false);
    	// World->FlushLevelStreaming(EFlushLevelStreamingType::Full);
    	NavSystem->OnWorldInitDone(FNavigationSystemRunMode::EditorMode);
    	// 触发清理构建的核心 API
    	FNavigationSystem::Build(*World);
    	for (TActorIterator<ANavMeshBoundsVolume> It(World); It; ++It)
    	{
    		ANavMeshBoundsVolume* Volume = *It;
    		if (Volume)
    		{
    			FVector Location = Volume->GetActorLocation() - FVector(0, 0, NavMeshVolumeZOffset);
    			Volume->SetActorLocation(Location);
    		}
    	}
    }
	
	TArray<UPackage*> PackagesToSave;
	// Checkout and save each dirty package
	for (TActorIterator<ANavigationData> It(World); It; ++It)
	{
		UPackage* Package = It->GetPackage();
		if (Package != nullptr && Package->IsDirty())
		{
			UE_LOG(LogBuildNavCommandlet, Display, TEXT("package '%s' is dirty, attempting to save..."), *Package->GetName());
			PackagesToSave.Add(Package);
		}
	}
	
	bool Result = SaveAndCheckoutPackage(PackagesToSave);

	// 不CleanupWorld会崩溃
	World->CleanupWorld();
	// 恢复全局上下文
	WorldContext.SetCurrentWorld(PrevGWorld);
	GWorld = PrevGWorld;

	return Result;
}

bool UBuildNavCommandlet::SaveAndCheckoutPackage(TArray<UPackage*>& PackagesToSave)
{
	FPackageSourceControlHelper PackageHelper;
	// Save packages
	if (!PackagesToSave.IsEmpty())
	{
		{
			// Checkout or remove read-only for packages to add
			TRACE_CPUPROFILER_EVENT_SCOPE(CheckoutPackages);
			UE_LOG(LogBuildNavCommandlet, Display, TEXT("Checking out %d packages."), PackagesToSave.Num());

			if (PackageHelper.UseSourceControl())
			{
				FEditorFileUtils::CheckoutPackages(PackagesToSave, /*OutPackagesCheckedOut*/nullptr, /*bErrorIfAlreadyCheckedOut*/false);
			}
			else
			{
				// Remove read-only
				for (const UPackage* Package : PackagesToSave)
				{
					const FString PackageFilename = SourceControlHelpers::PackageFilename(Package);
					if (IPlatformFile::GetPlatformPhysical().FileExists(*PackageFilename))
					{
						if (!IPlatformFile::GetPlatformPhysical().SetReadOnly(*PackageFilename, /*bNewReadOnlyValue*/false))
						{
							UE_LOG(LogBuildNavCommandlet, Error, TEXT("Error setting %s writable"), *PackageFilename);
							return false;
						}
					}
				}
			}
		}

		if (!SavePackages(PackagesToSave))
		{
			return false;
		}
		
		if (PackageHelper.UseSourceControl())
		{
			{
				// Add new packages to source control
				TRACE_CPUPROFILER_EVENT_SCOPE(AddingToSourceControl);
				UE_LOG(LogBuildNavCommandlet, Display, TEXT("Adding packages to revision control."));

				if (!PackageHelper.AddToSourceControl(PackagesToSave))
				{
					UE_LOG(LogBuildNavCommandlet, Error, TEXT("Error adding packages."));
					return false;
				}
			}
		}
	}

	UPackage::WaitForAsyncFileWrites();

	return true;
}

bool UBuildNavCommandlet::SavePackages(const TArray<UPackage*>& PackagesToSave) const
{
	// Save packages
	TRACE_CPUPROFILER_EVENT_SCOPE(SavingPackages);
	UE_LOG(LogBuildNavCommandlet, Display, TEXT("Saving %d packages."), PackagesToSave.Num());

	for (UPackage* Package : PackagesToSave)
	{
		UE_LOG(LogBuildNavCommandlet, Verbose, TEXT("   Saving package  %s."), *Package->GetName());
		FString PackageFileName = SourceControlHelpers::PackageFilename(Package);
		FSavePackageArgs SaveArgs;
		SaveArgs.TopLevelFlags = RF_Standalone;
		SaveArgs.SaveFlags = SAVE_Async;
		if (!UPackage::SavePackage(Package, nullptr, *PackageFileName, SaveArgs))
		{
			UE_LOG(LogBuildNavCommandlet, Error, TEXT("   Error saving package %s."), *Package->GetName());
			return false;
		}
	}

	UPackage::WaitForAsyncFileWrites();

	return true;
}

void UBuildNavCommandlet::GetMapPackagesNames(TArray<FString>& MapPackagesNames, const FString& MapPackagesPaths)
{
	ICollectionManager& CollectionManager = FModuleManager::LoadModuleChecked<FCollectionManagerModule>("CollectionManager").Get();
	TSharedPtr<ICollectionContainer> CollectionContainer;
	FName CollectionName;
	ECollectionShareType::Type ShareType = ECollectionShareType::CST_All;
	// Gather maps from collection or provided list
	if (CollectionManager.TryParseCollectionPath(MapPackagesPaths, &CollectionContainer, &CollectionName, &ShareType) &&
		CollectionContainer->CollectionExists(CollectionName, ShareType))
	{
		MapPackagesNames = GatherMapsFromCollection(*CollectionContainer, CollectionName, ShareType);
		if (MapPackagesNames.IsEmpty())
		{
			UE_LOG(LogBuildNavCommandlet, Warning, TEXT("Found no maps to process in collection %s, exiting"), *MapPackagesPaths);
		}
	}
	else
	{
		// 地图列表用,分割
		TArray<FString> MapList;
		MapPackagesPaths.ParseIntoArray(MapList, TEXT(","));

		for (const FString& Map : MapList)
		{
			FString MapLongPackageName;
			// 传入的是地图名 如/NeonBaseGame/Maps/TestMaps/WorldPartitionTestMap
			if (FPackageName::SearchForPackageOnDisk(Map, &MapLongPackageName))
			{
				MapPackagesNames.Add(MapLongPackageName);
			}
			else
			{
				FString PackageFilename;
				// 传入的地图参数是一个目录/NeonBaseGame/Maps/TestMaps
				if (FPackageName::TryConvertLongPackageNameToFilename(Map, PackageFilename, TEXT("")))
				{
					IFileManager::Get().IterateDirectoryRecursively(*PackageFilename, [&MapLongPackageName, &MapPackagesNames](const TCHAR* FilenameOrDirectory, bool bIsDirectory)
					{
						if (!bIsDirectory && FString(FilenameOrDirectory).EndsWith(FPackageName::GetMapPackageExtension()))
						{
							if (FPackageName::TryConvertFilenameToLongPackageName(FilenameOrDirectory, MapLongPackageName))
							{
								MapPackagesNames.Add(MapLongPackageName);
							}
						}
						return true;
					});
				}
			}
		}
	}
}

TArray<FString> UBuildNavCommandlet::GatherMapsFromCollection(ICollectionContainer& CollectionContainer, FName CollectionName, ECollectionShareType::Type ShareType) const
{
	TSet<FString> MapPackagesNames;

	TArray<FSoftObjectPath> AssetsPaths;
	CollectionContainer.GetAssetsInCollection(CollectionName, ShareType, AssetsPaths, ECollectionRecursionFlags::SelfAndChildren);

	UE_LOG(LogBuildNavCommandlet, Display, TEXT("Processing collection %s (%d items)"), *CollectionName.ToString(), AssetsPaths.Num());
	for (FSoftObjectPath& AssetPath : AssetsPaths)
	{
		UAssetRegistryHelpers::FixupRedirectedAssetPath(AssetPath);

		FString PackageName = AssetPath.GetLongPackageName();

		if (FEditorFileUtils::IsMapPackageAsset(PackageName))
		{
			UE_LOG(LogBuildNavCommandlet, Display, TEXT("* %s"), *PackageName);
			MapPackagesNames.Add(PackageName);
		}
		else
		{
			UE_LOG(LogBuildNavCommandlet, Display, TEXT("%s was not found or is not a map package"), *PackageName);
		}
	}

	return MapPackagesNames.Array();
}
