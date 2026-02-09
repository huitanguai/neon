// Copyright Epic Games, Inc. All Rights Reserved.

#include "NeonAssetManager.h"
#include "LyraLogChannels.h"
#include "LyraGameplayTags.h"
#include "AbilitySystemGlobals.h"
#include "NeonAssetSettings.h"
#include "Misc/App.h"
#include "Stats/StatsMisc.h"
#include "Engine/Engine.h"
#include "AbilitySystem/LyraGameplayCueManager.h"
#include "Misc/ScopedSlowTask.h"
#include "System/LyraGameData.h"
#include "Character/LyraPawnData.h"
#include "EngineUtils.h"
#include "GameFramework/Actor.h"
#include "Engine/World.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Kismet/KismetSystemLibrary.h"
#include "System/Asset/NeonAssetManagerStartupJob.h"
#include "Tools/NeonLogSetting.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(NeonAssetManager)

const FName FLyraBundles::Equipped("Equipped");

//////////////////////////////////////////////////////////////////////

static FAutoConsoleCommand CVarDumpLoadedAssets(
	TEXT("Lyra.DumpLoadedAssets"),
	TEXT("Shows all assets that were loaded via the asset manager and are currently in memory."),
	FConsoleCommandDelegate::CreateStatic(UNeonAssetManager::DumpLoadedAssets)
);

//////////////////////////////////////////////////////////////////////

#define STARTUP_JOB_WEIGHTED(JobFunc, JobWeight) StartupJobs.Add(FNeonAssetManagerStartupJob(#JobFunc, [this](const FNeonAssetManagerStartupJob& StartupJob, TSharedPtr<FStreamableHandle>& LoadHandle){JobFunc;}, JobWeight))
#define STARTUP_JOB(JobFunc) STARTUP_JOB_WEIGHTED(JobFunc, 1.f)

//////////////////////////////////////////////////////////////////////

UNeonAssetManager::UNeonAssetManager()
{
	DefaultPawnData = nullptr;
}

UNeonAssetManager& UNeonAssetManager::Get()
{
	check(GEngine);

	if (UNeonAssetManager* Singleton = Cast<UNeonAssetManager>(GEngine->AssetManager))
	{
		return *Singleton;
	}

	NEON_UE_LOG(nullptr, LogLyra, Fatal, TEXT("Invalid AssetManagerClassName in DefaultEngine.ini.  It must be set to NeonAssetManager!"));

	// Fatal error above prevents this from being called.
	return *NewObject<UNeonAssetManager>();
}

UObject* UNeonAssetManager::SynchronousLoadAsset(const FSoftObjectPath& AssetPath)
{
	if (AssetPath.IsValid())
	{
		TUniquePtr<FScopeLogTime> LogTimePtr;

		if (ShouldLogAssetLoads())
		{
			LogTimePtr = MakeUnique<FScopeLogTime>(*FString::Printf(TEXT("Synchronously loaded asset [%s]"), *AssetPath.ToString()), nullptr, FScopeLogTime::ScopeLog_Seconds);
		}

		if (UAssetManager::IsInitialized())
		{
			return UAssetManager::GetStreamableManager().LoadSynchronous(AssetPath, false);
		}

		// Use LoadObject if asset manager isn't ready yet.
		return AssetPath.TryLoad();
	}

	return nullptr;
}

bool UNeonAssetManager::ShouldLogAssetLoads()
{
	static bool bLogAssetLoads = FParse::Param(FCommandLine::Get(), TEXT("LogAssetLoads"));
	return bLogAssetLoads;
}

void UNeonAssetManager::AddLoadedAsset(const UObject* Asset)
{
	if (ensureAlways(Asset))
	{
		FScopeLock LoadedAssetsLock(&LoadedAssetsCritical);
		LoadedAssets.Add(Asset);
	}
}

void UNeonAssetManager::DumpLoadedAssets()
{
	NEON_UE_LOG(nullptr, LogLyra, Log, TEXT("========== Start Dumping Loaded Assets =========="));

	for (const UObject* LoadedAsset : Get().LoadedAssets)
	{
		NEON_UE_LOG(nullptr, LogLyra, Log, TEXT("  %s"), *GetNameSafe(LoadedAsset));
	}

	NEON_UE_LOG(nullptr, LogLyra, Log, TEXT("... %d assets in loaded pool"), Get().LoadedAssets.Num());
	NEON_UE_LOG(nullptr, LogLyra, Log, TEXT("========== Finish Dumping Loaded Assets =========="));
}

void UNeonAssetManager::StartInitialLoading()
{
	SCOPED_BOOT_TIMING("UNeonAssetManager::StartInitialLoading");

	// This does all of the scanning, need to do this now even if loads are deferred
	Super::StartInitialLoading();

	STARTUP_JOB(InitializeGameplayCueManager());

	{
		// Load base game data asset
		STARTUP_JOB_WEIGHTED(GetGameData(), 25.f);
	}
	
	LoadGlobalPreloadAssets();
	
	FCoreUObjectDelegates::PostLoadMapWithWorld.AddUObject(this, &UNeonAssetManager::OnMapLoaded);
	
	// Run all the queued up startup jobs
	DoAllStartupJobs();
}

void UNeonAssetManager::FinishInitialLoading()
{
	Super::FinishInitialLoading();
}

void UNeonAssetManager::LoadGlobalPreloadAssets()
{
	if (IsRunningDedicatedServer())  return;
	
	if (const UNeonAsyncLoadSettings* LoadSettings = UNeonAsyncLoadSettings::Get())
	{
		const TArray<FSoftObjectPath>& AssetsToLoad = LoadSettings->PreloadAssetPaths;
		if (AssetsToLoad.Num() > 0)
		{
			StartupJobs.Add(FNeonAssetManagerStartupJob(
				TEXT("GlobalPreloadAssets"),
				[this, AssetsToLoad](const FNeonAssetManagerStartupJob& Job, TSharedPtr<FStreamableHandle>& Handle) {
					LoadConfiguredPreloadAssets(false);
					AsyncLoadAssetsWithProgress(MergeAndDeduplicate(AssetsToLoad), Job, Handle);
				},
				20.f
			));
		}
	}
}

TArray<FSoftObjectPath> UNeonAssetManager::GatherMapDependencies(UWorld* World)
{
	TSet<FSoftObjectPath> Result;
	// TODO Map Ref Mesh Mat..
	for (TActorIterator<AActor> It(World); It; ++It)
	{
		TArray<UObject*> Refs;
		FReferenceFinder Finder(Refs, It->GetClass(), false, true, true, true);
		for (UObject* Obj : Refs)
		{
			if (Obj && Obj->IsAsset())
			{
				Result.Add(FSoftObjectPath(Obj));
			}
		}
	}
	return Result.Array();
}

void UNeonAssetManager::InitializeGameplayCueManager()
{
	SCOPED_BOOT_TIMING("UNeonAssetManager::InitializeGameplayCueManager");

	ULyraGameplayCueManager* GCM = ULyraGameplayCueManager::Get();
	check(GCM);
	GCM->LoadAlwaysLoadedCues();
}

const ULyraGameData& UNeonAssetManager::GetGameData()
{
	return GetOrLoadTypedGameData<ULyraGameData>(LyraGameDataPath);
}

const ULyraPawnData* UNeonAssetManager::GetDefaultPawnData() const
{
	return GetAsset(DefaultPawnData);
}

UPrimaryDataAsset* UNeonAssetManager::LoadGameDataOfClass(TSubclassOf<UPrimaryDataAsset> DataClass, const TSoftObjectPtr<UPrimaryDataAsset>& DataClassPath, FPrimaryAssetType PrimaryAssetType)
{
	UPrimaryDataAsset* Asset = nullptr;

	DECLARE_SCOPE_CYCLE_COUNTER(TEXT("Loading GameData Object"), STAT_GameData, STATGROUP_LoadTime);
	if (!DataClassPath.IsNull())
	{
#if WITH_EDITOR
		FScopedSlowTask SlowTask(0, FText::Format(NSLOCTEXT("LyraEditor", "BeginLoadingGameDataTask", "Loading GameData {0}"), FText::FromName(DataClass->GetFName())));
		const bool bShowCancelButton = false;
		const bool bAllowInPIE = true;
		SlowTask.MakeDialog(bShowCancelButton, bAllowInPIE);
#endif
		NEON_UE_LOG(this, LogLyra, Log, TEXT("Loading GameData: %s ..."), *DataClassPath.ToString());
		SCOPE_LOG_TIME_IN_SECONDS(TEXT("    ... GameData loaded!"), nullptr);

		// This can be called recursively in the editor because it is called on demand from PostLoad so force a sync load for primary asset and async load the rest in that case
		if (GIsEditor)
		{
			Asset = DataClassPath.LoadSynchronous();
			LoadPrimaryAssetsWithType(PrimaryAssetType);
		}
		else
		{
			TSharedPtr<FStreamableHandle> Handle = LoadPrimaryAssetsWithType(PrimaryAssetType);
			if (Handle.IsValid())
			{
				Handle->WaitUntilComplete(0.0f, false);

				// This should always work
				Asset = Cast<UPrimaryDataAsset>(Handle->GetLoadedAsset());
			}
		}
	}

	if (Asset)
	{
		GameDataMap.Add(DataClass, Asset);
	}
	else
	{
		// It is not acceptable to fail to load any GameData asset. It will result in soft failures that are hard to diagnose.
		NEON_UE_LOG(this, LogLyra, Fatal, TEXT("UNeonAssetManager::LoadGameDataOfClass Failed to load GameData asset at %s. Type %s. This is not recoverable and likely means you do not have the correct data to run %s."), *DataClassPath.ToString(), *PrimaryAssetType.ToString(), FApp::GetProjectName());
	}

	return Asset;
}


void UNeonAssetManager::DoAllStartupJobs()
{
	SCOPED_BOOT_TIMING("UNeonAssetManager::DoAllStartupJobs");
	const double AllStartupJobsStartTime = FPlatformTime::Seconds();

	if (IsRunningDedicatedServer())
	{
		// No need for periodic progress updates, just run the jobs
		for (const FNeonAssetManagerStartupJob& StartupJob : StartupJobs)
		{
			StartupJob.DoJob();
		}
	}
	else
	{
		if (StartupJobs.Num() > 0)
		{
			float TotalJobValue = 0.0f;
			for (const FNeonAssetManagerStartupJob& StartupJob : StartupJobs)
			{
				TotalJobValue += StartupJob.JobWeight;
			}

			float AccumulatedJobValue = 0.0f;
			for (FNeonAssetManagerStartupJob& StartupJob : StartupJobs)
			{
				const float JobValue = StartupJob.JobWeight;
				StartupJob.SubstepProgressDelegate.BindLambda([This = this, AccumulatedJobValue, JobValue, TotalJobValue](float NewProgress)
					{
						const float SubstepAdjustment = FMath::Clamp(NewProgress, 0.0f, 1.0f) * JobValue;
						const float OverallPercentWithSubstep = (AccumulatedJobValue + SubstepAdjustment) / TotalJobValue;

						This->UpdateInitialGameContentLoadPercent(OverallPercentWithSubstep);
					});

				StartupJob.DoJob();

				StartupJob.SubstepProgressDelegate.Unbind();

				AccumulatedJobValue += JobValue;

				UpdateInitialGameContentLoadPercent(AccumulatedJobValue / TotalJobValue);
			}
		}
		else
		{
			UpdateInitialGameContentLoadPercent(1.0f);
		}
	}

	StartupJobs.Empty();

	// int64 TotalMemory = GetTotalLoadedMemory();
	// UE_LOG(LogTemp, Log, TEXT("UNeonAssetManager::FinishInitialLoading() TotalMemory %lld"),TotalMemory);
	NEON_UE_LOG(this, LogLyra, Display, TEXT("UNeonAssetManager::DoAllStartupJobs All startup jobs took %.2f seconds to complete"), FPlatformTime::Seconds() - AllStartupJobsStartTime);
}

void UNeonAssetManager::UpdateInitialGameContentLoadPercent(float GameContentPercent)
{
	// Could route this to the early startup loading screen
}

void UNeonAssetManager::LoadConfiguredPreloadAssets(bool bIsFromWorldSwitch)
{
	//
}

void UNeonAssetManager::AsyncLoadAssetsWithProgress(const TArray<FSoftObjectPath>& AssetList, const FNeonAssetManagerStartupJob& Job, TSharedPtr<FStreamableHandle>& OutHandle)
{
	if (AssetList.Num() == 0)
		return;

	UE_LOG(LogTemp, Log, TEXT("UNeonAssetManager::AsyncLoadAssetsWithProgress() %d"),AssetList.Num());
	FStreamableManager& SM = GetStreamableManager();

	OutHandle = SM.RequestAsyncLoad(
		AssetList,
		FStreamableDelegate::CreateLambda([this, AssetList]() {
			for (auto& Path : AssetList)
			{
				if (UObject* Asset = Path.ResolveObject() ? Path.ResolveObject() : Path.TryLoad())
				{
					AddLoadedAsset(Asset);
					MarkAssetUsed(Asset);
				}
			}
		}),
		FStreamableManager::AsyncLoadHighPriority
	);

	if (OutHandle.IsValid())
	{
		OutHandle->BindUpdateDelegate(
			FStreamableUpdateDelegate::CreateRaw(&Job, &FNeonAssetManagerStartupJob::UpdateSubstepProgressFromStreamable)
		);
	}
}

TArray<FSoftObjectPath> UNeonAssetManager::MergeAndDeduplicate(const TArray<FSoftObjectPath>& InAssets) const
{
	TSet<FSoftObjectPath> Unique(InAssets);
	return Unique.Array();
}

void UNeonAssetManager::MarkAssetUsed(const UObject* Asset) const
{
	if (Asset)
	{
		const double Now = FPlatformTime::Seconds();
		const_cast<TMap<TWeakObjectPtr<const UObject>, double>&>(AssetLastUsedTime).FindOrAdd(Asset) = Now;
	}
}

void UNeonAssetManager::UnloadUnusedAssets()
{
	const double Now = FPlatformTime::Seconds();
	TArray<TWeakObjectPtr<const UObject>> ToRemove;

	for (auto& Pair : AssetLastUsedTime)
	{
		if (const UObject* Asset = Pair.Key.Get())
		{
			int32 Priority = 50;
			for (auto& It : PreloadAssetPriorities)
			{
				if (Asset->GetPathName().Contains(It.Key.ToString()))
				{
					Priority = It.Value;
					break;
				}
			}
			if (Priority < 80 && (Now - Pair.Value) > UnusedAssetUnloadTime)
			{
				ToRemove.Add(Pair.Key);
			}
		}
	}

	for (auto& WeakPtr : ToRemove)
	{
		AssetLastUsedTime.Remove(WeakPtr);
	}
	UKismetSystemLibrary::CollectGarbage();
}

void UNeonAssetManager::BoostPriority(const FSoftObjectPath& AssetPath, int32 NewPriority)
{
	PreloadAssetPriorities.FindOrAdd(AssetPath) = NewPriority;
}

int64 UNeonAssetManager::GetTotalLoadedMemory() const
{
	int64 Total = 0;
	for (auto& WeakAsset : LoadedAssets)
	{
		if (const UObject* Asset = WeakAsset.Get())
		{
			Total += const_cast<UObject*>(Asset)->GetResourceSizeBytes(EResourceSizeMode::Exclusive);
		}
	}
	return Total;
}

void UNeonAssetManager::SafeAddToRoot(UObject* Object)
{
	if (Object && !Object->IsRooted())
	{
		Object->AddToRoot();
		ManuallyRootedObjects.Add(Object);
		UE_LOG(LogTemp, Log, TEXT("UNeonAssetManager::SafeAddToRoot Added to root: %s"), *Object->GetName());
	}
}

void UNeonAssetManager::SafeRemoveFromRoot(UObject* Object)
{
	if (Object && Object->IsRooted())
	{
		Object->RemoveFromRoot();
		ManuallyRootedObjects.Remove(Object);
		UE_LOG(LogTemp, Log, TEXT("UNeonAssetManager::SafeRemoveFromRoot Removed from root: %s"), *Object->GetName());
	}
}

void UNeonAssetManager::CleanupRootedResources()
{
	int32 RemovedCount = 0;
    
	for (int32 i = ManuallyRootedObjects.Num() - 1; i >= 0; i--)
	{
		if (UObject* Object = ManuallyRootedObjects[i].Get())
		{
			// 检查对象是否需要保持Root状态
			bool bShouldKeepRooted = false;
            
			// 如果是GameInstance或它的子系统，保持Root
			if (Object->IsA<UGameInstance>() || Object->IsA<UGameInstanceSubsystem>())
			{
				bShouldKeepRooted = true;
			}
            
			// 如果是配置指定要保持的资源
			if (const UNeonAsyncLoadSettings* Settings = UNeonAsyncLoadSettings::Get())
			{
				for (const FSoftObjectPath& PersistentAsset : Settings->PreloadAssetPaths)
				{
					if (Object->GetPathName().Contains(PersistentAsset.ToString()))
					{
						bShouldKeepRooted = true;
						break;
					}
				}
			}
            
			if (!bShouldKeepRooted)
			{
				UE_LOG(LogTemp, Log, TEXT("UNeonAssetManager::CleanupRootedResources Removing from root: %s"), *Object->GetName());
				Object->RemoveFromRoot();
				ManuallyRootedObjects.RemoveAt(i);
				RemovedCount++;
			}
		}
		else
		{
			// 对象已销毁，移除引用
			ManuallyRootedObjects.RemoveAt(i);
		}
	}
    
	UE_LOG(LogTemp, Log, TEXT("UNeonAssetManager::CleanupRootedResources Removed %d objects from root"), RemovedCount);
}

// 清理子系统资源
void UNeonAssetManager::CleanupSubsystemResources(UWorld* NewWorld)
{
	//检查  Deinitialize 实现
}

// 清理GameInstance组件  ULyraGameInstance TArray<UActorComponent*> OwnedComponents;
void UNeonAssetManager::CleanupGameInstanceComponents()
{
	// if (GEngine && GEngine->GameViewport && GEngine->GameViewport->GetWorld())
	// {
	// 	UGameInstance* GameInstance = GEngine->GameViewport->GetWorld()->GetGameInstance();
	// 	if (GameInstance)
	// 	{
	// 		// 查找并清理手动添加的组件
	// 		TArray<UActorComponent*> Components;
	// 		GameInstance->GetOwnedComponents(Components);
 //            
	// 		for (UActorComponent* Component : Components)
	// 		{
	// 			if (Component && !Component->IsA<UGameInstanceSubsystem>() && Component->HasAnyFlags(RF_Transient))
	// 			{
	// 				UE_LOG(LogTemp, Log, TEXT("UNeonAssetManager::CleanupGameInstanceComponents Removing transient component: %s"), *Component->GetName());
	// 				Component->DestroyComponent();
	// 			}
	// 		}
	// 	}
	// }
}


void UNeonAssetManager::OnMapLoaded(UWorld* LoadedWorld)
{
	if (!LoadedWorld)
	{
		UE_LOG(LogTemp, Warning, TEXT("UNeonAssetManager::OnMapLoaded() LoadedWorld nullptr"));
		return;
	}
	
	UE_LOG(LogTemp, Log, TEXT("UNeonAssetManager::OnMapLoaded() %s"),*LoadedWorld->GetMapName());
	UnloadUnusedAssets();

	CleanupRootedResources();

	CleanupSubsystemResources(LoadedWorld);

	CleanupGameInstanceComponents();
	
	LoadGlobalPreloadAssets();
	
	// TArray<FSoftObjectPath> MapAssets = GatherMapDependencies(LoadedWorld);
	
	DoAllStartupJobs();
}

#if WITH_EDITOR
void UNeonAssetManager::PreBeginPIE(bool bStartSimulate)
{
	Super::PreBeginPIE(bStartSimulate);

	{
		FScopedSlowTask SlowTask(0, NSLOCTEXT("LyraEditor", "BeginLoadingPIEData", "Loading PIE Data"));
		const bool bShowCancelButton = false;
		const bool bAllowInPIE = true;
		SlowTask.MakeDialog(bShowCancelButton, bAllowInPIE);

		const ULyraGameData& LocalGameDataCommon = GetGameData();

		// Intentionally after GetGameData to avoid counting GameData time in this timer
		SCOPE_LOG_TIME_IN_SECONDS(TEXT("PreBeginPIE asset preloading complete"), nullptr);

		// You could add preloading of anything else needed for the experience we'll be using here
		// (e.g., by grabbing the default experience from the world settings + the experience override in developer settings)
	}
}
#endif
