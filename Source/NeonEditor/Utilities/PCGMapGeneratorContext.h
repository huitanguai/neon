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

#include "NeonGame/AI/Spawn/PCG/PCGDataTypes.h"
#include "Containers/Array.h"
#include "Containers/UnrealString.h"
#include "Editor/UnrealEd/Public/Editor.h"

#include "TaskManager.h"

#include "PCGMapGeneratorContext.generated.h"


//前置定义
class UPCGComponent;
class AScriptNeonAISpawnLevelActor;

USTRUCT()
struct FSeedData
{
    GENERATED_BODY()
public:

    UPROPERTY()
    int32 Seed;

    UPROPERTY()
    int32 POISeed;

    UPROPERTY()
    TObjectPtr<UScriptPCGPipelineData> PCGPipelineData;
};

UCLASS(Blueprintable, Config = Editor, defaultconfig)
class UPCGMapGeneratorContextV3 : public UObject
{
	GENERATED_BODY()

public:
	UPROPERTY(VisibleAnywhere, Config)
	TSubclassOf<UPCGMapGeneratorContextV3> CustomClassUPCGMapGeneratorContextV3 = ::StaticClass<UPCGMapGeneratorContextV3>();

    UPROPERTY(EditAnywhere)
    FString FindPathRoot = "../../../../NeonGame/Tools/PCG/Transdata/" WILDCARD_DATATIME;

    // 生成资源的命名格式, 资源会自动根据类型增加前后缀,无需格式体现
    // 比如: 关卡L_fmt_Map 材质MI_fmt_Inst 贴图T_fmt_D DA_fmt
    UPROPERTY(EditAnywhere)
    FString GeneratedAssetNameFormat = WILDCARD_DATATIME "_" WILDCARD_MAPID "_Seed_" WILDCARD_SEED "_" WILDCARD_POISEED;//%s_%s_Seed_%d_%d

    UPROPERTY(EditAnywhere, Meta = (ShowOnlyInnerProperties))
    TObjectPtr<UScriptPCGPipelineData> ScriptPCGPipelineData;

	//UPROPERTY(EditAnywhere)
	//FString GeneratedRoot = "/NeonBaseGame/PCG/ToolsV3/Generated/{0}";

	//UPROPERTY(EditAnywhere)
	//FString PCGBaseMap = "/Script/Engine.World'/NeonBaseGame/PCG/ToolsV3/PCG_V3_Base.PCG_V3_Base'";

 //   UPROPERTY(EditAnywhere, meta = (FilePath, FilePathFilter = "Text files (*.png)|*.png"))
 //   FString AutoWeightMap = "../../../../Tools/pcg_tool/houdini/heightmap/hou_heightmap_white.png";

 //   UPROPERTY(EditAnywhere, meta = (FilePathFilter = "Text files (*.png)|*.png"))
 //   FString HeightMapPath = "_hmap2048.png";
 //   
 //   UPROPERTY(EditAnywhere, meta = (FilePathFilter = "Text files (*.png)|*.png"))
 //   FString LandMaskMapPath = "_landmask.png";

 //   UPROPERTY(EditAnywhere, meta = (FilePathFilter = "Text files (*.png)|*.png"))
 //   FString BlockingMaskMap = "_blocking.png";

 //   UPROPERTY(EditAnywhere, meta = (FilePathFilter = "Text files (*.png)|*.png"))
 //   FString BlockingZoneMap = "_dualmask.png";

 //   UPROPERTY(EditAnywhere, meta = (FilePathFilter = "Text files (*.png)|*.png"))
 //   FString RuntimeMasterZoneMap = "_dualmask.png";

 //   UPROPERTY(EditAnywhere, meta = (FilePathFilter = "Text files (*.png)|*.png"))
 //   FString POILocationCSVPath = "_POIlocation_bad.csv";

    UPROPERTY(Transient)
    TArray<TObjectPtr<UScriptPCGPipelineData>> PCGPipelineDatas;

    //UPROPERTY(Transient)
    static TArray<FString> PCGPipelineDataArray;

    UPROPERTY(Transient)
    TObjectPtr<UScriptPCGPipelineData> CurrentPCGPipelineData;

 //   UPROPERTY(Transient)
	//FSeedData CurrentSeedData;

private:
	volatile static bool bIsGenerating;
    volatile static int GeneratedResultCode;
    //volatile static int32 HeadSeed;
    //volatile static int32 TailSeed;
    //volatile static int32 CurrentSeed;
    //volatile static int32 CurrentDifficulty;
    volatile static bool bIsBuildPaths;
    volatile static bool bOnlyCopyMap;
    volatile static bool bIsNotSave;
    //static TArray<FString> CurrentMapIDs;
    static FString LogStringBuffer;

public:

	UFUNCTION(BlueprintCallable)
	static UPCGMapGeneratorContextV3* GetContext()
	{
		static TWeakObjectPtr<UPCGMapGeneratorContextV3> Instance;
		if (!Instance.IsValid()) {
			UPCGMapGeneratorContextV3* LocalV3 = nullptr;
			//UClass* Class = Vast<>()::StaticClass<UPCGMapGeneratorContextV3>()->GetDefaultObject()->CustomClassUPCGMapGeneratorContextV3.Get();
			UClass* Class = LoadClass<UPCGMapGeneratorContextV3>(GetTransientPackage(), TEXT("/NeonBaseGame/PCG/ToolsV3/BP_PCGMapGeneratorContextV3.BP_PCGMapGeneratorContextV3_C"));
			if (Class)
			{
				LocalV3 = NewObject<UPCGMapGeneratorContextV3>(GetTransientPackage(), Class);
			}
			else
			{
				LocalV3 = NewObject<UPCGMapGeneratorContextV3>();
			}
			Instance = LocalV3;
		}
		return Instance.Get();
	}

    static FTaskManager& GetTaskManager()
    {
        check(GEditor);
        static FTaskManager InstanceTaskManager(GEditor->GetTimerManager().ToSharedPtr());
        return InstanceTaskManager;
    }

    UScriptPCGPipelineData* ParsePCGPipelineData(FString Data, FString MapID, int32 Seed, int32 POISeed);

	UFUNCTION(BlueprintCallable)
	static void GenerateTest();

    UFUNCTION(BlueprintCallable)
    static void GeneratePCGMapFromAll(FString NewDataTime = "20251125", int32 NewSeed = -1, int32 NewPOISeed = -1, FString NewMapID = "", bool bLocalIsBuildPaths = false, bool bLocalOnlyCopyMap = false, bool bLocalIsNotSave = false);

private:
	UFUNCTION()
	static void GeneratePCGMaps();

	// 复制地图并打开
    UFUNCTION()
    FTaskResult GenerateMapAssets(int32 RetryCount);

	// 生成地形
    UFUNCTION()
    FTaskResult GenerateLandScapeData(int32 RetryCount);

	// 设置M4材质 ， 这步先留个口子， 现在地形材质还在迭代，流程还不确定的
    UFUNCTION()
    FTaskResult GenerateLandScapeMaterialData(int32 RetryCount);

    // 初始化levelinst一些东西
    UFUNCTION()
    FTaskResult SpawnPCGLevelInstanceInit(int32 RetryCount);
	//  生成 POI 也就是levelinstance
    UFUNCTION()
    FTaskResult SpawnPCGLevelInstance1st(int32 RetryCount);

    UFUNCTION()
    FTaskResult SpawnPCGLevelInstance2nd(int32 RetryCount);

    UFUNCTION()
    FTaskResult SpawnPCGLevelInstance3rd(int32 RetryCount);

    UFUNCTION()
    FTaskResult SpawnPCGLevelInstance4th(int32 RetryCount);

    UFUNCTION()
    FTaskResult SpawnPCGLevelInstance5th(int32 RetryCount);

    UFUNCTION()
    FTaskResult SpawnPCGLevelInstance6th(int32 RetryCount);

    UFUNCTION()
    FTaskResult SpawnPCGLevelLargeMapGenerator(int32 RetryCount);

    UFUNCTION()
    FTaskResult SpawnPCGLevelEnviroment(int32 RetryCount);

    // 生成隔断
    UFUNCTION()
    FTaskResult GenerateBlocking(int32 RetryCount);

	UFUNCTION()
    void OnBlockingPCGGraphGenerated(UPCGComponent* PCGComponent);

    /*UFUNCTION()
    void OnMasterPCGGraphGenerated(UPCGComponent* PCGComponent);*/

    UFUNCTION()
    void OnMasterSpawnerPCGGraphGenerated(UPCGComponent* PCGComponent);

    UFUNCTION()
    void OnPartitionSpawnerPCGGraphGenerated(UPCGComponent* PCGComponent);

    FTaskResult GenerateRuntimeMaster(int32 RetryCount);

    FTaskResult GenerateRuntimeMasterPartition(int32 RetryCount);

    FTaskResult WaitForPCGResult(int32 RetryCount);

    UFUNCTION()
    void OnRuntimeMasterPCGGraphGenerated(UPCGComponent* PCGComponent);

    UFUNCTION()
    FTaskResult StartBuildWorldPartitionPaths(int32 RetryCount);

    //用于不定期保存
    UFUNCTION()
    FTaskResult SaveDirtyPackages(int32 RetryCount);
    //用于不定期保存

    FTaskResult SaveCurrentLevel(int32 RetryCount);

public:
	//上述步骤全部完成后的收尾工作
    UFUNCTION()
    static void OnFinishPCGMapFromAll(const FString& TaskName, bool bFaild);

    UFUNCTION()
    static bool IsGenerating();

    UFUNCTION()
    static int GetGeneratedResultCode(FString& OutLog, bool bLogState);

    UFUNCTION()
    static FString GetGeneratedMaps();

    UFUNCTION()
    static void PCGLog(const FString& LogString);

private:
    bool bPCGFinished = false;
};


UCLASS(Abstract, Blueprintable)
class UNeonPCGEditorSubsystem : public UEditorSubsystem
{
    GENERATED_BODY()
public:

};