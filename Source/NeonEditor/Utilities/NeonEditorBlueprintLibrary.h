// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Runtime/Engine/Classes/Engine/StaticMesh.h"
#include "PCG/Public/PCGComponent.h"
// #include "Plugins/PCG/Source/PCG/Public/PCGComponent.h"
#include "HoudiniEngineEditor/Public/HoudiniPublicAPIBlueprintLib.h"
#include "HoudiniEngineEditor/Public/HoudiniPublicAPI.h"
#include "PCGTool/PCGGeneratorManager.h"
#include "HoudiniEngineRuntime/Private/HoudiniCookable.h"
#include "NeonEditorBlueprintLibrary.generated.h"



class UPCGComponent;
class AScriptNeonAISpawnLevelActor;

// 这个逻辑废弃了，换新版的
UCLASS()
class UPCGMapGeneratorContext : public UObject
{
	GENERATED_BODY()
public:
	static UPCGMapGeneratorContext* GetContext()
	{
		static TWeakObjectPtr<UPCGMapGeneratorContext> Instance;
		if (!Instance.IsValid()) {
			Instance = NewObject<UPCGMapGeneratorContext>();
		}
		return Instance.Get();
	}

	void ApplyPOIPCGGraph();
	UObject* CopyMap();
	UFUNCTION()
	void HandlePOIPCGGraphGenerated(UPCGComponent* PCGComponent);

	UFUNCTION()
	void HandleLevelTagBasePCGGraphGenerated(UPCGComponent* PCGComponent);

	UFUNCTION()
	void HandleLevelRocksPCGGraphGenerated(UPCGComponent* PCGComponent);

	UFUNCTION()
	void TryBeginNavigationBuild();

	FTimerHandle LoadMapTimerHandler;
	
	FString AssetPath = "/Script/Engine.World'/NeonBaseGame/PCG/Tools/PCG_Landscape_Base.PCG_Landscape_Base'";
	FString TargetPackagePath = "/NeonBaseGame/PCG/Tools/GenerateMaps";
	FString DA_PCGGenerateInfo = "/NeonBaseGame/PCG/Tools/DA_PCGGernerateInfo.DA_PCGGernerateInfo";
};

// 废了， 换Houdni版本
UCLASS()
class UPCGMapGeneratorContextV2 : public UObject
{
	GENERATED_BODY()
public:
	static UPCGMapGeneratorContextV2* GetContext()
	{
		static TWeakObjectPtr<UPCGMapGeneratorContextV2> Instance;
		if (!Instance.IsValid())
		{
			Instance = NewObject<UPCGMapGeneratorContextV2>();
			Instance->AddToRoot();
			
		}
		return Instance.Get();
	}

	// 生成地图资源
	UFUNCTION()
	void GenerateMapAssets();

	/*UFUNCTION()
	void BeginGenerateMapData();*/

	UFUNCTION()
	void GenerateLandScapeData(const FString& FilePath);

	UFUNCTION()
	void GenerateLandScapeMaterialData();

	UFUNCTION()
	void SetM4Material();

	UFUNCTION()
	void RunPCGLevelTagBase();

	UFUNCTION()
	void HandleLevelTagBasePCGGraphGenerated(UPCGComponent* PCGComponent);

	UFUNCTION()
	void SaveMap();

	UFUNCTION()
	void LoadMap(const FString& LevelPackageName);

	UFUNCTION()
	void Clear();

	UPROPERTY(EditAnywhere)
	FString HeightMapPath = "C:/Users/Admin/Perforce/Tools/pcg_tool/houdini/hd2Landscape/ver1/fakehdmap20.png";

	UPROPERTY(EditAnywhere)
	FString GeneratedRoot = FString("/NeonBaseGame/PCG/ToolsV2/Generated");

	UPROPERTY(EditAnywhere)
	FString PCGBaseMap = FString("/Script/Engine.World'/NeonBaseGame/PCG/ToolsV2/PCG_MapBase.PCG_MapBase'");

	UPROPERTY(EditAnywhere)
	FString AutoWeightMap = "C:/Users/Admin/Perforce//Tools/pcg_tool/houdini/heightmap/hou_heightmap_white.png";

	FTimerHandle TimerHandler1;
	FTimerHandle TimerHandler2;
	FTimerHandle TimerHandler3;
	FTimerHandle TimerHandler4;

};

UCLASS()
class UPCGMapGeneratorContextHoudini : public UObject
{
	GENERATED_BODY()
public:
	static UPCGMapGeneratorContextHoudini* GetContext()
	{
		static TWeakObjectPtr<UPCGMapGeneratorContextHoudini> Instance;
		if (!Instance.IsValid())
		{
			Instance = NewObject<UPCGMapGeneratorContextHoudini>();
			Instance->AddToRoot();

		}
		return Instance.Get();
	}
	// 生成地图资源
	UFUNCTION()
	void GenerateMapAssets();

	UFUNCTION()
	void RunHoudiniLandscape();

	UFUNCTION()
	void RunLevelInstance();

	UFUNCTION()
	void SpawnPCGLevelInstance();

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, CallInEditor)
	void OnPreInstantiationDelegate(UHoudiniCookable* HoudiniCookable);

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, CallInEditor)
	void OnPreCookDelegate(UHoudiniCookable* HoudiniCookable);

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, CallInEditor)
	void OnPostCookDelegate(UHoudiniCookable* HoudiniCookable, bool bInSuccess);

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, CallInEditor)
	void OnPreOutputProcessingDelegate(UHoudiniCookable* HoudiniCookable, bool bInSuccess);

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, CallInEditor)
	void OnPostOutputProcessingDelegate(UHoudiniCookable* HoudiniCookable, bool bInSuccess);

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, CallInEditor)
	void OnAssetStateChangeDelegate(UHoudiniCookable* HoudiniCookable, const EHoudiniAssetState InFromState, const EHoudiniAssetState InToState);
	
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, CallInEditor)
	void OnPostBake(UHoudiniCookable* HoudiniCookable, bool bInSuccess);

	UFUNCTION()
	void OnBlockingPCGGraphGenerated(UPCGComponent* PCGComponent);

	void GenerateBlocking();

	APCGGeneratorManager * GetPCGGeneratorManager();

	UPROPERTY(EditAnywhere)
	FString GeneratedRoot = FString("/NeonBaseGame/PCG/ToolsHoudini/Generated");

	UPROPERTY(EditAnywhere)
	FString PCGBaseMap = FString("/Script/Engine.World'/NeonBaseGame/PCG/ToolsHoudini/PCG_Houdini_Base.PCG_Houdini_Base'");

	FTimerHandle TimerHandler1;
	FTimerHandle TimerHandler2;
	FTimerHandle SpawnPCGLevelInstnaceTimerHandler;
	FTimerHandle SpawnPCGLevelInstnaceSecondTimerHandler;

	int GlobalSeed = 0;
};

/**
 * 
 */
UCLASS()
class UNeonEditorBlueprintLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable)
	static void GenerateStaticMeshLOD(TArray<UObject*> InObjects);

	static void GenerateStaticMeshLODInner(UStaticMesh* StaticMesh);

	UFUNCTION(BlueprintCallable)
	static TArray<FVector> RandomBigPOIBrushify();

	UFUNCTION(BlueprintCallable)
	static AActor* GetPCGPOIRock();

	UFUNCTION(BlueprintCallable)
	static AActor* GetPCGActorByClassName(const FString& ClassName);

	UFUNCTION(BlueprintCallable)
	static void ResetPOIBrushify();

	UFUNCTION(BlueprintCallable)
	static void EnableStaticMeshActorNaviCollision();

	UFUNCTION(BlueprintCallable)
	static void StartBuildWorldPartitionPaths();

	UFUNCTION(BlueprintCallable)
	static void StartClearWorldPartitionPaths();
	
	UFUNCTION(BlueprintCallable)
	static void StartClearWorldPaths(bool bForce = false);

	UFUNCTION(BlueprintCallable)
	static void SpawnPCGLevels(TSoftObjectPtr<UWorld> LocalWorldAsset, TSubclassOf<AScriptNeonAISpawnLevelActor> SubLevelInstance);

	UFUNCTION(BlueprintCallable)
	static void GeneratePCGMap();

	UFUNCTION(BlueprintCallable)
	static void ApplyPOIPCGGraph();

	//assign skeletalmesh to PhyscisAsset
	UFUNCTION(BlueprintCallable, Category = "AnimationBlueprintLibrary|Skeleton")
	static void AssignSkeletalMeshToPhyscisAsset(UPhysicsAsset* PhysicsAsset, USkeletalMesh* SkeletalMesh);



	UFUNCTION(BlueprintCallable)
	static void GeneratePCGMapFromHeighMap();

	UFUNCTION(BlueprintCallable)
	static void CancelGeneratePCGMapFromHeighMap();

	UFUNCTION(BlueprintCallable)
	static void GeneratePCGMapFromHoudini();

	UFUNCTION(BlueprintCallable)
	static void SpawnPCGLevelInstance();

	// PCG Utils
	UFUNCTION()
	static UObject* CopyMap(const FString& From, const FString& To, const FString& NewName = FString());

	UFUNCTION(BlueprintCallable, meta = (DisplayName = "Set Editor Timer by Function Name By FName ", ScriptName = "SetEditorTimerByName", DefaultToSelf = "Object", AdvancedDisplay = "InitialStartDelay, InitialStartDelayVariance"), Category = "Utilities|Time")
	static FTimerHandle K2_SetEditorTimerByName(UObject* Object, FName FunctionName, float Time, bool bLooping, bool bMaxOncePerFrame = false, float InitialStartDelay = 0.f, float InitialStartDelayVariance = 0.f);

	UFUNCTION(BlueprintCallable)
	static void ExportLandscapeMesh();

	UFUNCTION(BlueprintCallable)
	static UObject* GetGeneratedCDOObjectFromBlueprint(UBlueprint* Blueprint);

	UFUNCTION(BlueprintCallable)
	static UClass* GetGeneratedClassFromBlueprint(UBlueprint* Blueprint);

	UFUNCTION(BlueprintCallable)
	static void DisplayCommonMessageDialog(const FString& Message);

	UFUNCTION(BlueprintCallable)
	static UDataTable* ImportCSVToDataTable(const FString& FilePath, UScriptStruct* RowStruct, UObject* Outer = nullptr);

	template<typename T>
	static T* ImportFileWithAssetTools(const FString& SourceFilePath, const FString& DestinationPackagePath, const FString& DesiredName);

	UFUNCTION(BlueprintCallable)
	static UObject* K2_ImportFileWithAssetTools(const FString& SourceFilePath, const FString& DestinationPackagePath, const FString& DesiredName);

	UFUNCTION(BlueprintCallable)
	static UMaterialInstanceConstant* CreateAndSaveMaterialInstance(UMaterialInterface* ParentMat, const FString& DestinationPackagePath, const FString& DesiredName = TEXT(""));
};

// 模板函数实现

template<typename T>
T* UNeonEditorBlueprintLibrary::ImportFileWithAssetTools(const FString& SourceFilePath, const FString& DestinationPackagePath, const FString& DesiredName)
{
	UObject* LocalObject = K2_ImportFileWithAssetTools(SourceFilePath, DestinationPackagePath, DesiredName);
	T* ReturnObject = Cast<T>(LocalObject);
	return ReturnObject;
}