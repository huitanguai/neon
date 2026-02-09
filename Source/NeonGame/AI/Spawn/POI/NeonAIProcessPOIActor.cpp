// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonAIProcessPOIActor.h"
#include "Kismet/GameplayStatics.h"
#include "EngineUtils.h"

#include "NavigationSystem.h"
#include "AI/Spawn/NeonAISpawnArea.h"
#include "AI/Spawn/NeonAISpawnPoint.h"
#include "AI/Spawn/NeonAISpawnTroop.h"
#include "AI/Spawn/NeonAISpawnFeedComponent.h"
#include "AI/Spawn/NeonAISpawnFeedInterface.h"
#include "NeonAIPOIActorComponent.h"
#include "AI/NeonAILog.h"

#include "GameFramework/GameModeBase.h"
#include "AI/Spawn/NeonAISpawnSubsystem.h"
#include "AI/FlexPatrolEx/NeonAIFlexPatrolComponent.h"
#include "Tools/NeonLogSetting.h"

#if WITH_EDITOR
#include "IAssetTools.h"
#include "AssetToolsModule.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "Editor.h"
#include "Subsystems/EditorActorSubsystem.h"
#include "Framework/Application/SlateApplication.h"
//#include "Containers/Ticker.h"
#include "Subsystems/AssetEditorSubsystem.h"
#endif //WITH_EDITOR

UNeonAIProcessPOI::UNeonAIProcessPOI()
{
#if WITH_EDITOR
	if (!HasAnyFlags(RF_ClassDefaultObject) && !IsRunningCommandlet() && !IsRunningCookCommandlet())
	{
		if (IsValid(GEditor))
		{
			UAssetEditorSubsystem* AssetEditorSubsystem = GEditor->GetEditorSubsystem<UAssetEditorSubsystem>();
			if (IsValid(AssetEditorSubsystem))
			{
				DelegateHandle = AssetEditorSubsystem->OnAssetEditorOpened().AddUObject(this, &ThisClass::OpenAssetCheckAssets);
			}
		}
	}
#endif //WITH_EDITOR
}

UNeonAIProcessPOI::~UNeonAIProcessPOI()
{
	//Super::~UNeonAIProcessPOI();
#if WITH_EDITOR
	if (!HasAnyFlags(RF_ClassDefaultObject) && !IsRunningCommandlet() && !IsRunningCookCommandlet())
	{
		if (IsValid(GEditor))
		{
			UAssetEditorSubsystem* AssetEditorSubsystem = GEditor->GetEditorSubsystem<UAssetEditorSubsystem>();
			if (IsValid(AssetEditorSubsystem))
			{
				AssetEditorSubsystem->OnAssetEditorOpened().Remove(DelegateHandle);
			}
		}
	}
#endif //WITH_EDITOR
}

UNeonAIProcessPOI* UNeonAIProcessPOI::GetDuplicated(UObject* Outer)
{
	UNeonAIProcessPOI* LocalDuplicated = DuplicateObject(this, Outer, "ProcessDataCopy");
	if (!LocalDuplicated)
	{
		NEON_UE_LOG(this, LogNeonAISpawn, Log, TEXT("[lvzx] UNeonAIProcessPOI::GetDuplicated Failed!"));
	}
	return LocalDuplicated;
}

void UNeonAIProcessPOI::PostLoad()
{
	Super::PostLoad();

#if WITH_EDITOR
	if (!IsRunningCommandlet())
	{
		//CheckAssets();

	}
#endif //WITH_EDITOR
}

//void UNeonAIProcessPOI::ReturnModifierFunction(int32 Index)
//{
//}

#if WITH_EDITOR

void UNeonAIProcessPOI::OpenAssetCheckAssets(UObject* OpenObject)
{
	CheckAssets();
}

void UNeonAIProcessPOI::K2_CheckAssets_Implementation()
{
}

void UNeonAIProcessPOI::CheckAssets()
{
	//static UClass* LocalConstClass = LoadClass<UNeonAIProcessModifierFunction>(nullptr, TEXT("/Script/Engine.BlueprintGeneratedClass'/Game/Gameplay/AI/Systems/Spawn/Curve/BP_ProcessPOI_Const.BP_ProcessPOI_Const_C'"));
	//static TSoftClassPtr<UNeonAIFlexPatrolComponent> LocalComponentClass(FSoftClassPath("/Script/Engine.BlueprintGeneratedClass'/Game/Gameplay/AI/DevOnlyAssets/AIPreResearch/FlexPatrolEx/BP_MoveToAreaNeonAIFlexPatrolComponent.BP_MoveToAreaNeonAIFlexPatrolComponent_C'"));
	//static TSoftClassPtr<UNeonAIProcessModifierFunction> LocalConstObjectPtr(FSoftClassPath("/Script/Engine.BlueprintGeneratedClass'/Game/Gameplay/AI/Systems/Spawn/Curve/BP_ProcessPOI_Const.BP_ProcessPOI_Const_C'"));

	if (GetWorld())
	{
		/*FLoadSoftObjectPathAsyncDelegate LocalDelegate;
		LocalDelegate.BindLambda([](const FSoftObjectPath&, UObject*) {});
		ConstModifierFunctionClass.LoadAsync(LocalDelegate);*/

		//ConstModifierFunctionClass.LoadSynchronous();
		//MoveToPatrolComponentClass.LoadSynchronous();
	}
	if (FSlateApplication::IsInitialized() && FSlateApplication::Get().GetActiveTopLevelWindow().IsValid())
	{
		// 引擎和主窗口已加载完毕，可以安全执行逻辑
		if (!HasAnyFlags(RF_ClassDefaultObject))
		{
			K2_CheckAssets();
		}
	}

}

void UNeonAIProcessPOI::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);
	//ANeonAIProcessPOIActor* LocalProcessPOIActor = Cast<ANeonAIProcessPOIActor>(GetOuter());
	//if (LocalProcessPOIActor)
	//{
	//}
	CheckAssets();

	if (UWorld* InWorld = GetWorld())
	{
		TMap<AActor*, TArray<AActor*>> ReferencingActorsMap;
		TMap<FSoftObjectPath, TArray<UObject*>> SoftReferencingObjectsMap;


		TArray<TObjectPtr<UClass>> ClassesToIgnoreDeleteReferenceWarning;
		//ClassesToIgnoreDeleteReferenceWarning.AddUnique(ALevelScriptActor::StaticClass());
		//ClassesToIgnoreDeleteReferenceWarning.AddUnique(AGroupActor::StaticClass());

		FBlueprintEditorUtils::GetActorReferenceMap(InWorld, MutableView(ClassesToIgnoreDeleteReferenceWarning), ReferencingActorsMap);

		//TArray<AActor*>* ReferencingActors = ReferencingActorsMap.Find(this);
		//if (ReferencingActors)
		//{
		//	for (AActor* ReferencingActor : *ReferencingActors)
		//	{
		//	}
		//}

		TArray<FSoftObjectPath> ActorsToDeletePaths;

		FAssetToolsModule& AssetToolsModule = FModuleManager::GetModuleChecked<FAssetToolsModule>(TEXT("AssetTools"));
		AssetToolsModule.Get().FindSoftReferencesToObjects(ActorsToDeletePaths, SoftReferencingObjectsMap);
	}
}

#endif //WITH_EDITOR

ANeonAIProcessPOIActor::ANeonAIProcessPOIActor()
{ 	
	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;
	//bReplicates = true;
}

// Called when the game starts or when spawned
void ANeonAIProcessPOIActor::BeginPlay()
{
	Super::BeginPlay();
}

void ANeonAIProcessPOIActor::PostLoad()
{
	Super::PostLoad();
#if WITH_EDITOR
	//CheckAssets(true);
#endif
}

// Called every frame
void ANeonAIProcessPOIActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
}

bool ANeonAIProcessPOIActor::IsActive_Implementation() const
{
	return false;
}

void ANeonAIProcessPOIActor::SetActive_Implementation(bool bActive)
{
}

int32 ANeonAIProcessPOIActor::GetModifierPlayerCount(const TArray<TObjectPtr<AActor>>& IsValidSpawnables, float SpawnWithPlayDistance)
{
	//return 1;
	UWorld* World = GetWorld();
	if (World)
	{
		if (AGameModeBase* LocalGameMode = World->GetAuthGameMode())
		{
			TArray<APawn*> LocalInvailPlayer;
			for (FConstPlayerControllerIterator Iterator = GetWorld()->GetPlayerControllerIterator(); Iterator; ++Iterator)
			{
				APlayerController* PlayerActor = Iterator->Get();
				if (PlayerActor && PlayerActor->PlayerState && !LocalGameMode->MustSpectate(PlayerActor))
				{
					APawn* LocalCharacter = PlayerActor->GetPawn();
					if (LocalCharacter)
					{
						LocalInvailPlayer.Add(LocalCharacter);
					}
				}
			}
			if (!LocalInvailPlayer.IsEmpty())
			{
				float LocalSpawnWithPlayDistance = SpawnWithPlayDistance * SpawnWithPlayDistance;
				for (const TObjectPtr<AActor>& LocalSpawnable : IsValidSpawnables)
				{
					if (IsValid(LocalSpawnable))
					{
						const FVector& OriginLocation = LocalSpawnable->GetActorLocation();
						for (auto Jt = LocalInvailPlayer.CreateIterator(); Jt; Jt++)
						{
							AActor* OtherActor = *Jt;
							if (FVector::DistSquared(OriginLocation, OtherActor->GetActorLocation()) > LocalSpawnWithPlayDistance)
							{
								Jt.RemoveCurrentSwap();
							}
						}
					}
					if (LocalInvailPlayer.IsEmpty())
					{
						break;
					}
				}
			}
			int32 ModifierCount = LocalInvailPlayer.Num();
			if (ModifierCount < 1)
			{
				ModifierCount = 1;
			}
			return ModifierCount;// ::Min(ModifierCount, LocalGameMode->GetNumPlayers())/* - 1*/;
		}
	}
	return 0;
	//return INDEX_NONE;
}

int32 ANeonAIProcessPOIActor::K2_GetModifierPlayerCount(const TArray<AActor*>& InCurrentSpawnables, float SpawnWithPlayDistance)
{
	return GetModifierPlayerCount(TArray<TObjectPtr<AActor>>(InCurrentSpawnables), SpawnWithPlayDistance);
}

void ANeonAIProcessPOIActor::SelectReferenceActors()
{
#if WITH_EDITORONLY_DATA
	// 选择指定的 Actor
	UEditorActorSubsystem* EditorActorSubsystem = GEditor->GetEditorSubsystem<UEditorActorSubsystem>();
	if (EditorActorSubsystem)
	{
		TArray<AActor*> ActorsToSelect;
		ActorsToSelect.Add(this);
		for (TWeakObjectPtr<AActor> LocalWeakActor : CurrentSpawnables)
		{
			if (LocalWeakActor.IsValid())
			{
				ActorsToSelect.Add(LocalWeakActor.Get());
			}
		}

		return EditorActorSubsystem->SetSelectedLevelActors(ActorsToSelect);
	}
#endif // WITH_EDITORONLY_DATA
}

////+++ 重置有关操作

////--- 重置有关操作

void ANeonAIProcessPOIActor::SetFlowActive_Implementation(const FName& FlowName, bool bNewActive)
{
}

//template<template<typename...> typename TIt, template<typename...> typename TPtr, typename T>
//void CommonSpawnFeedDoUpdateFeedingCapacity(TIt<TPtr<T>> Spawnables)
void ANeonAIProcessPOIActor::CommonSpawnFeedDoUpdateFeedingCapacity(const TArray<AActor*>& Spawnables)
{
	//static_assert(TIsDerivedFrom<T, INeonAISpawnFeedInterface>::IsDerived, "T must be extends INeonAISpawnFeedInterface!");
	for (auto It = Spawnables.CreateConstIterator(); It; ++It)
	{
		AActor* LocalSpawnableValue = *It;
		if (LocalSpawnableValue && INeonAISpawnableInterface::Execute_IsActive(LocalSpawnableValue))
		{
			INeonAISpawnFeedInterface* LocalSpawnFeed = Cast<INeonAISpawnFeedInterface>(LocalSpawnableValue);
			if (LocalSpawnFeed)
			{
				UNeonAISpawnFeedComponent* LocalFeedComponent = LocalSpawnFeed->GetNeonAISpawnFeedComponent();
				if (LocalFeedComponent)
				{
					LocalFeedComponent->DoUpdateFeedingCapacity();
				}
			}
		}
	}
}

void ANeonAIProcessPOIActor::CommonSpawnFeedDoUpdateFeedingCapacity(AActor* LocalSpawnableValue)
{
	INeonAISpawnFeedInterface* LocalSpawnFeed = Cast<INeonAISpawnFeedInterface>(LocalSpawnableValue);
	if (LocalSpawnFeed)
	{
		UNeonAISpawnFeedComponent* LocalFeedComponent = LocalSpawnFeed->GetNeonAISpawnFeedComponent();
		if (LocalFeedComponent)
		{
			LocalFeedComponent->DoUpdateFeedingCapacity();
		}
	}
}

void ANeonAIProcessPOIActor::OnCallDealTrackableRequestSupport(UNeonAIPOIActorComponent* POIActorComponent)
{

}

#if WITH_EDITOR

FGameplayTagContainer ANeonAIProcessPOIActor::K2_CheckAssets_Implementation(bool IsPostLoad)
{
	return FGameplayTagContainer();
}

void ANeonAIProcessPOIActor::CheckAssets(bool IsPostLoad)
{
	UWorld* World = GetWorld();
	if (World)
	{
		if (FSlateApplication::IsInitialized() && FSlateApplication::Get().GetActiveTopLevelWindow().IsValid())
		{
			if (!HasAnyFlags(RF_ClassDefaultObject))
			{
				AllReferenceSpawnableTags = K2_CheckAssets(IsPostLoad);
			}
		}
	//	AllReferenceSpawnableTags.Reset();
	//	//CurrentSpawnPoints.Reset();
	//	//CurrentSpawnAreaes.Reset();
	//	//CurrentSpawnTroops.Reset();
		CurrentSpawnables.Reset();

	//	bool bIsSelectedNew = IsSelectedInEditor();
	//	if (!bIsSelectedNew)
	//	{
	//		CurrentDifficultyLevel = EGameDifficultyLevel::None;
	//	}

	//	for (TPair<EGameDifficultyLevel, TObjectPtr<UNeonAIProcessPOI>> LocalProcessDataPair : DifficultyProcessDatas)
	//	{
	//		if (CurrentDifficultyLevel != EGameDifficultyLevel::None && CurrentDifficultyLevel != LocalProcessDataPair.Key)
	//		{
	//			continue;
	//		}
	//		UNeonAIProcessPOI* LocalProcessData = LocalProcessDataPair.Value;
	//		if (LocalProcessData)
	//		{
	//			//LocalProcessData->ResetCurrentState(this);
	//			for (FNeonAIProcessFlowTableRow& LocalFlow : LocalProcessData->FlowObjects)
	//			{
	//				AllReferenceSpawnableTags.AppendTags(LocalFlow.SpawnableTags);
	//				for (FNeonAIProcessWaveTableRow& LocalWave : LocalFlow.WaveObjects)
	//				{
	//					AllReferenceSpawnableTags.AppendTags(LocalWave.SpawnableTags);
	//					for (FNeonAIProcessEntryTableRow& LocalEntry : LocalWave.EntryObjects)
	//					{
	//						AllReferenceSpawnableTags.AppendTags(LocalEntry.SpawnableTags);
	//						for (FNeonAIProcessMonsterGroupTableRow& LocalMonsterGroup : LocalEntry.CacheMonsterGroupObjects)
	//						{
	//							AllReferenceSpawnableTags.AppendTags(LocalMonsterGroup.SpawnableTags);
	//							for (const FNeonAIProcessMonster& LocalMonster : LocalMonsterGroup.MonsterObjects)
	//							{
	//								AllReferenceSpawnableTags.AppendTags(LocalMonster.SpawnableTags);
	//							}
	//						}
	//					}
	//				}
	//			}
	//		}
	//	}

		for (const FGameplayTag& LocalTag : AllReferenceSpawnableTags)
		{
			//ANeonAIProcessPOIActor::GetAllActorsOfClassWithTag<TArray>(World, LocalTag.GetTagName(), CurrentSpawnPoints, false, true);
			//DoReferencedPOIActors(CurrentSpawnPoints);

			//ANeonAIProcessPOIActor::GetAllActorsOfClassWithTag<TArray>(World, LocalTag.GetTagName(), CurrentSpawnAreaes, false, true);
			//DoReferencedPOIActors(CurrentSpawnAreaes);

			//ANeonAIProcessPOIActor::GetAllActorsOfClassWithTag<TArray>(World, LocalTag.GetTagName(), CurrentSpawnTroops, false, true);
			//DoReferencedPOIActors(CurrentSpawnTroops);

			ANeonAIProcessPOIActor::GetAllActorsWithInterfaceAndTag<TArray, TWeakObjectPtr>(World, ::StaticClass<UNeonAISpawnableInterface>(), LocalTag.GetTagName(), CurrentSpawnables, false);
			//(CurrentSpawnables);
		}
	}
}

void ANeonAIProcessPOIActor::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	DrawReferenceActorsDebugLine();
}

void ANeonAIProcessPOIActor::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);
	CheckAssets();
	DrawReferenceActorsDebugLine();
}

void ANeonAIProcessPOIActor::PushSelectionToProxies()
{
	Super::PushSelectionToProxies();
	CheckAssets();
	DrawReferenceActorsDebugLine();
}

void ANeonAIProcessPOIActor::DrawReferenceActorsDebugLine()
{
	FlushPersistentDebugLines(GetWorld());
	if (!IsSelectedInEditor())
	{
		return;
	}

	//ANeonAIBasePOIActor::DrawReferenceSpawnPointLines<TArray>(this, this->CurrentSpawnPoints);
	//ANeonAIBasePOIActor::DrawReferenceSpawnAreaLines<TArray>(this, this->CurrentSpawnAreaes);
	//ANeonAIBasePOIActor::DrawReferenceSpawnTroopLines<TArray>(this, this->CurrentSpawnTroops);
	ANeonAIBasePOIActor::DrawReferenceSpawnableLines<TArray>(this, this->CurrentSpawnables);
}

#endif //WITH_EDITOR