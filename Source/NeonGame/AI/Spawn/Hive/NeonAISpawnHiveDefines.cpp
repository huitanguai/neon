// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonAISpawnHiveDefines.h"

#include "DataRegistrySubsystem.h"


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


// Add default functionality here for any IGameplayTagTableRow functions that are not pure virtual.
//FDataRegistryType UNeonAISpawnGameplayTagSetting::RegistryType_NeonAISpawn = FDataRegistryType(FName("NeonAISpawn"));


//void UNeonSpawnHiveData::DoExplode_Implementation(const UObject* WorldContext, const FTransform& NewTransForm)
//{
//}


UNeonSpawnHiveData::UNeonSpawnHiveData()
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

UNeonSpawnHiveData::~UNeonSpawnHiveData()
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

#if WITH_EDITOR

void UNeonSpawnHiveData::OpenAssetCheckAssets(UObject* OpenObject)
{
	CheckAssets();
}

void UNeonSpawnHiveData::K2_CheckAssets_Implementation()
{
}

void UNeonSpawnHiveData::CheckAssets()
{
	if (FSlateApplication::IsInitialized() && FSlateApplication::Get().GetActiveTopLevelWindow().IsValid())
	{
		// 引擎和主窗口已加载完毕，可以安全执行逻辑
		if (!HasAnyFlags(RF_ClassDefaultObject))
		{
			K2_CheckAssets();
		}
	}

}

void UNeonSpawnHiveData::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);

	CheckAssets();

	if (UWorld* InWorld = GetWorld())
	{
		TMap<AActor*, TArray<AActor*>> ReferencingActorsMap;
		TMap<FSoftObjectPath, TArray<UObject*>> SoftReferencingObjectsMap;


		TArray<TObjectPtr<UClass>> ClassesToIgnoreDeleteReferenceWarning;
		//ClassesToIgnoreDeleteReferenceWarning.AddUnique(ALevelScriptActor::StaticClass());
		//ClassesToIgnoreDeleteReferenceWarning.AddUnique(AGroupActor::StaticClass());

		FBlueprintEditorUtils::GetActorReferenceMap(InWorld, MutableView(ClassesToIgnoreDeleteReferenceWarning), ReferencingActorsMap);

		TArray<FSoftObjectPath> ActorsToDeletePaths;

		FAssetToolsModule& AssetToolsModule = FModuleManager::GetModuleChecked<FAssetToolsModule>(TEXT("AssetTools"));
		AssetToolsModule.Get().FindSoftReferencesToObjects(ActorsToDeletePaths, SoftReferencingObjectsMap);
	}
}

#endif //WITH_EDITOR