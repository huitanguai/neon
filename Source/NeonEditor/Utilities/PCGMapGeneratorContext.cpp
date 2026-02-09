// Fill out your copyright notice in the Description page of Project Settings.


#include "PCGMapGeneratorContext.h"
#include "NeonEditorBlueprintLibrary.h"
#include "Runtime/CoreUObject/Public/AssetRegistry/AssetData.h"
#include "Runtime/Engine/Public/StaticMeshResources.h"
#include "Runtime/Engine/Classes/PhysicsEngine/BodySetup.h"
#include "Editor/UnrealEd/Private/GeomFitUtils.h"
#include "Editor.h"
#include "LevelEditorActions.h"
#include "Runtime/Engine/Public/EngineUtils.h"
#include "Runtime/Engine/Classes/Components/InstancedStaticMeshComponent.h"
#include "Runtime/Engine/Classes/Engine/StaticMeshActor.h"
#include "Runtime/Engine/Public/LevelInstance/LevelInstanceActor.h"
#include "AI/Spawn/PCG/NeonAISpawnLevelActor.h"
#include "Developer/AssetTools/Public/AssetToolsModule.h"
#include "Editor/ContentBrowser/Private/ContentBrowserUtils.h"
#include "Editor/UnrealEd/Public/FileHelpers.h"
#include "Editor/UnrealEd/Public/ObjectTools.h"
#include "Developer/SourceControl/Public/SourceControlHelpers.h"
#include "WorldPartition/WorldPartitionBlueprintLibrary.h"
#include "Runtime/Engine/Public/WorldPartition/WorldPartition.h"
#include "PhysicsEngine/PhysicsAsset.h"          // PhysicsAsset 主类
#include "PhysicsEngine/PhysicsConstraintTemplate.h" // 约束相关
#include "PhysicsEngine/SkeletalBodySetup.h"    // 骨骼物理体设置
#include "PhysicsEngine/BodySetup.h"           // 物理体设置基类
#include "Components/SkeletalMeshComponent.h"  // 骨骼网格组件
#include "Engine/SkeletalMesh.h"              // SkeletalMesh 资源类
#include "Animation/Skeleton.h"               // 骨架数据
#include "Rendering/SkeletalMeshRenderData.h"  // 渲染数据（LOD等）
#include "Rendering/SkeletalMeshLODRenderData.h" // LOD 数据
#include "Rendering/SkinWeightVertexBuffer.h"  // 蒙皮权重数据
#include "Runtime/Engine/Classes/Engine/Texture2D.h"
#include "Runtime/Engine/Classes/Engine/AssetManager.h"
#include "PCGTool/PCGGenerateInfoDataAsset.h"
#include "Runtime/CoreUObject/Public/UObject/SavePackage.h"
#include "Runtime/Engine/Public/Materials/MaterialInstanceDynamic.h"
#include "Developer/MaterialUtilities/Public/MaterialUtilities.h"
#include "Developer/SourceControl/Public/ISourceControlModule.h"
#include "Developer/DirectoryWatcher/Public/IDirectoryWatcher.h"
#include "Editor/ContentBrowser/Public/ContentBrowserModule.h"
#include "Editor/UnrealEd/Classes/Editor/GroupActor.h"
#include "Editor/UnrealEd/Classes/Factories/WorldFactory.h"
#include "Editor/UnrealEd/Public/EditorBuildUtils.h"
#include "Editor/UnrealEd/Public/WorldPartition/WorldPartitionBuildNavigationOptions.h"
#include "Runtime/Engine/Public/PackedLevelActor/PackedLevelActor.h"
#include "Editor/Blutility/Public/EditorUtilityLibrary.h"
#include "Runtime/Landscape/Public/LandscapeSubsystem.h"
#include "Editor/LandscapeEditor/Private/LandscapeTiledImage.h"
#include "Editor/LandscapeEditor/Private/LandscapeEdMode.h"
#include "Editor/LandscapeEditor/Public/LandscapeImportHelper.h"
#include "Editor/LandscapeEditor/Public/LandscapeFileFormatInterface.h"
#include "Editor/UnrealEd/Public/EditorModeManager.h"
#include "Editor/LandscapeEditor/Public/LandscapeEditorObject.h"
#include "Editor/EditorFramework/Public/EditorModes.h"
#include "Editor/UnrealEd/Public/Tests/AutomationEditorCommon.h"
#include "Editor/LandscapeEditor/Private/LandscapeEditorDetailCustomization_NewLandscape.h"
#include "PCGTool/PCGGeneratorManager.h"
#include "Editor/LandscapeEditor/Private/LandscapeEditorDetailCustomization_TargetLayers.h"
#include "Editor/LandscapeEditor/Private/SLandscapeEditor.h"
#include "Editor/UnrealEd/Classes/Commandlets/WorldPartitionBuilderCommandlet.h"
#include "NeonGame/Map/LargeMap/LargeMapGenerator.h"

#include "HoudiniEngineRuntime/Public/HoudiniAssetActor.h"
#include "HoudiniEngineRuntime/Private/HoudiniAssetComponent.h"
#include "HoudiniEngine/Private/HoudiniEngineBakeUtils.h"
#include "HoudiniEngineRuntime/Private/HoudiniParameter.h"
#include "HoudiniEngineRuntime/Private/HoudiniParameterInt.h"

#include "Runtime/Landscape/Classes/LandscapeStreamingProxy.h"
#include "NeonEditor/PCGTool/MiniMapGenerator.h"
#include "PCGComponent.h"

#include "AngelscriptCode/Public/AngelscriptSettings.h"

// 头文件定义全局通知对象
#include "Framework/Notifications/NotificationManager.h"
#include "Widgets/Notifications/SNotificationList.h"

// 使用 AssetTools 导入（批量）。注意：可能会弹出对话或受源码控制影响。
#include "AssetRegistry/AssetRegistryModule.h"
#include "Developer/AssetTools/Public/IAssetTools.h"
#include "Developer/AssetTools/Public/AssetToolsModule.h"


#define LOCTEXT_NAMESPACE "UPCGMapGeneratorContextV3"


DECLARE_LOG_CATEGORY_EXTERN(LogContextV3, Log, All)
DEFINE_LOG_CATEGORY(LogContextV3);

#define V3_LOG(Verbosity, Format, ...) \
	UE_LOG(LogContextV3, Verbosity, Format, ##__VA_ARGS__); \
	UPCGMapGeneratorContextV3::PCGLog(FString::Printf(Format, ##__VA_ARGS__));

class UHoudiniAssetComponent;
// class FSteamAudioEditorModule;=
class UPCGComponent;


volatile bool UPCGMapGeneratorContextV3::bIsGenerating = false;
volatile int UPCGMapGeneratorContextV3::GeneratedResultCode = 0;
//volatile int UPCGMapGeneratorContextV3::HeadSeed = 0;
//volatile int UPCGMapGeneratorContextV3::TailSeed = 0;
//volatile int UPCGMapGeneratorContextV3::CurrentSeed = 0;
//volatile int UPCGMapGeneratorContextV3::CurrentDifficulty = 0;
volatile bool UPCGMapGeneratorContextV3::bIsBuildPaths = false;
volatile bool UPCGMapGeneratorContextV3::bOnlyCopyMap = false;
volatile bool UPCGMapGeneratorContextV3::bIsNotSave = false;
FString UPCGMapGeneratorContextV3::LogStringBuffer = FString();

UScriptPCGPipelineData* UPCGMapGeneratorContextV3::ParsePCGPipelineData(FString Data, FString MapID, int32 Seed, int32 POISeed)
{
	if (!this->ScriptPCGPipelineData)
	{
		return nullptr;
	}
	// FString& ParsePathRoot = PathRoot.Replace(*Data, *FString::FromInt(Seed));

	const FString SrcData = TEXT(WILDCARD_DATATIME);
	const FString SrcSeed = TEXT(WILDCARD_SEED);
	const FString SrcMapID = TEXT(WILDCARD_MAPID);

	UScriptPCGPipelineData* LocalData = NewObject<UScriptPCGPipelineData>(this, this->ScriptPCGPipelineData->GetClass());

	LocalData->GlobalDateTime = Data;
	LocalData->GlobalMapID = MapID;
	LocalData->GlobalSeed = Seed;
	if (POISeed < 0)
	{
		LocalData->GlobalPOISeed = FMath::RandRange(0, 99999999);	
	}
	else
	{
		LocalData->GlobalPOISeed = POISeed;
	}

	LocalData->GeneratedRoot = LocalData->GeneratedRoot.Replace(*SrcData, *Data).Replace(*SrcMapID, *MapID);
	//LocalData->PathImportRoot = LocalData->GeneratedRoot + PathImportRoot;
	LocalData->PCGBaseMap = LocalData->PCGBaseMap.Replace(*SrcData, *Data).Replace(*SrcSeed, *FString::FromInt(Seed));

	LocalData->AutoWeightMap = LocalData->AutoWeightMap.Replace(*SrcData, *Data).Replace(*SrcSeed, *FString::FromInt(Seed));

	LocalData->HeightMapPath = LocalData->HeightMapPath.Replace(*SrcData, *Data).Replace(*SrcSeed, *FString::FromInt(Seed));
	LocalData->LandMaskMapPath = LocalData->LandMaskMapPath.Replace(*SrcData, *Data).Replace(*SrcSeed, *FString::FromInt(Seed));
	LocalData->BlockingMaskMap = LocalData->BlockingMaskMap.Replace(*SrcData, *Data).Replace(*SrcSeed, *FString::FromInt(Seed));
	LocalData->BlockingZoneMap = LocalData->BlockingZoneMap.Replace(*SrcData, *Data).Replace(*SrcSeed, *FString::FromInt(Seed));
	LocalData->RuntimeMasterZoneMap = LocalData->RuntimeMasterZoneMap.Replace(*SrcData, *Data).Replace(*SrcSeed, *FString::FromInt(Seed));
	LocalData->POILocationCSVPath = LocalData->POILocationCSVPath.Replace(*SrcData, *Data).Replace(*SrcSeed, *FString::FromInt(Seed));

	LocalData->AddToRoot(); // 防止垃圾回收

	//auto HeightMapTexture = FImageUtils::ImportFileAsTexture2D(LocalHeightMapPath);
	//auto BlockingMaskMapTexture = FImageUtils::ImportFileAsTexture2D(LocalBlockingMaskMap);
	//auto BlockingZoneMapTexture = FImageUtils::ImportFileAsTexture2D(LocalBlockingZoneMap);
	//auto RuntimeMasterZoneMapTexture = FImageUtils::ImportFileAsTexture2D(LocalRuntimeMasterZoneMap);
	//auto POILocationCSV = UNeonEditorBlueprintLibrary::ImportCSVToDataTable(LocalPOILocationCSVPath,);

	return LocalData;
}

void UPCGMapGeneratorContextV3::GenerateTest()
{
	auto Context = GetContext();

	FString Src = "../../../../Tools/pcg_tool/Transdata/20251205/0_landmask.png";
	FString Dst = "/NeonBaseGame/PCG/ToolsV3/Generated/";
	FString DesiredName = FPaths::GetBaseFilename(Src);
	if (!DesiredName.StartsWith(TEXT("T_")))
	{
		DesiredName = TEXT("T_") + DesiredName;
	}

	//UNeonEditorBlueprintLibrary::ImportFileWithAssetTools<UObject>(Src, Dst, DesiredName);

	//Context->SpawnPCGLevelInstance1st(0);

	TArray<FTask> Tasks;

	Tasks.Add({ [](int32 RetryCount) {
		float WaitTime = 2;
		V3_LOG(Log, TEXT("Test Wait %f s"), WaitTime);
		return WaitTime;
	} });
	Tasks.Add({ [](int32 RetryCount) {
		float WaitTime = 3;
		V3_LOG(Log, TEXT("Test Wait %f s"), WaitTime);
		return WaitTime;
	} });
	Tasks.Add({ [](int32 RetryCount) {
		float WaitTime = 4;
		V3_LOG(Log, TEXT("Test Wait %f s"), WaitTime);
		return WaitTime;
	} });
	Tasks.Add({ [](int32 RetryCount) {
		float WaitTime = 5;
		if (RetryCount == 0)
		{
			V3_LOG(Log, TEXT("Test Wait %f s first"), WaitTime);
		}
		else
		{
			V3_LOG(Log, TEXT("Test Wait %f s RetryCount=%d"), WaitTime, RetryCount);
		}
		if (RetryCount >= 2)
		{
			V3_LOG(Log, TEXT("Test Retry Max exit"));
			return FTaskResult::Stop;
		}
		return FTaskResult::Retry.Wait(5);
	}});

	GetTaskManager().StartTasks(Tasks);
}




void UPCGMapGeneratorContextV3::GeneratePCGMapFromAll(FString NewDataTime, int32 NewSeed, int32 NewPOISeed, FString NewMapID, bool bLocalIsBuildPaths, bool bLocalOnlyCopyMap, bool bLocalIsNotSave)
{
	bIsBuildPaths = bLocalIsBuildPaths;
	bIsNotSave = bLocalIsNotSave;
	bOnlyCopyMap = bLocalOnlyCopyMap;
	auto Context = UPCGMapGeneratorContextV3::GetContext();

	if (!Context->ScriptPCGPipelineData.Get())
	{
		V3_LOG(Log, TEXT("UPCGMapGeneratorContextV3::GeneratePCGMapFromAll ScriptPCGPipelineData = null pointer"));
		return;
	}
	if (NewSeed + 1 < NewSeed)
	{
		V3_LOG(Log, TEXT("UPCGMapGeneratorContextV3::GeneratePCGMapFromAll NewSeed out of"));
		return;
	}

	const int32 NewMapIDLength = 6;

	//解释地图id
	if (NewMapID.Len() < NewMapIDLength)
	{
		V3_LOG(Log, TEXT("UPCGMapGeneratorContextV3::GeneratePCGMapFromAll NewMapID=%s (Mode+Style+Difficulty ex=101011) is invaild "), *NewMapID);
		return;
	}
	TArray<FString> CurrentMapIDs;
	//CurrentMapIDs.Empty();

	FString ModeStyleStr = NewMapID.Left(NewMapIDLength);
	int32 LastCharIndex = ModeStyleStr.Len() - 1;
	//不是数字就变成通配符
	if (ModeStyleStr[LastCharIndex] < TEXT('0') || ModeStyleStr[LastCharIndex] > TEXT('9'))
	{
		ModeStyleStr = ModeStyleStr.Left(LastCharIndex);//目前模式和风貌固定的, 后面难度变化
	}

	for (const FString::ElementType CharValue : ModeStyleStr)
	{
		if (CharValue < TEXT('0') || CharValue > TEXT('9'))
		{
			V3_LOG(Log, TEXT("UPCGMapGeneratorContextV3::GeneratePCGMapFromAll NewMapID(Mode+Style+Difficulty ex=101011) is invaild"));
			return;
		}
	}

	if (ModeStyleStr.Len() < NewMapIDLength)
	{
		CurrentMapIDs.Add(ModeStyleStr + TEXT('1'));
		CurrentMapIDs.Add(ModeStyleStr + TEXT('2'));
		CurrentMapIDs.Add(ModeStyleStr + TEXT('3'));
		CurrentMapIDs.Add(ModeStyleStr + TEXT('4'));
	}
	else
	{
		CurrentMapIDs.Add(ModeStyleStr);
	}

	const FString SrcData = WILDCARD_DATATIME;

	const FString& PathRoot = Context->FindPathRoot;

	const FString& ParsePathRoot = PathRoot.Replace(*SrcData, *NewDataTime);
	TArray<FString> FoundFiles;

	// 获取文件管理器
	IFileManager& FileManager = IFileManager::Get();

	// 核心操作：递归查找该目录及所有子目录下的所有文件
	// 参数说明：(输出数组, 要搜索的根目录, 文件通配符过滤器, 是否查找文件, 是否查找目录)
	FileManager.FindFilesRecursive(FoundFiles, *ParsePathRoot, TEXT("*"), true, false);

	TArray<int32> SeedArray;
	for (const FString& LocalFile : FoundFiles)
	{
		V3_LOG(Log, TEXT("UPCGMapGeneratorContextV3::GeneratePCGMapFromAll LocalFile = %s"), *LocalFile);
	
		FString Seed = LocalFile;
		int32 LastSeedIndex = -1;
		if (Seed.FindLastChar(TEXT('/'), LastSeedIndex))
		{
			Seed = Seed.Mid(LastSeedIndex + 1);
		}
			int32 LocadSeed = 0;
			if (!Seed.IsEmpty())
			{
				LocadSeed = FCString::Atoi(&Seed[0]);
				if (NewSeed < 0)
				{
					SeedArray.AddUnique(LocadSeed);
				}
				else if(NewSeed == LocadSeed)
				{
					SeedArray.AddUnique(NewSeed);
				}
			}
	}

	if (!SeedArray.IsEmpty())
	{
		/*
		FString Head = FoundFiles.HeapTop();
		int32 LastHeadIndex = -1;
		if (Head.FindLastChar(TEXT('/'), LastHeadIndex))
		{
			Head = Head.Mid(LastHeadIndex + 1);
		}
		FString Tail = FoundFiles.Last();
		int32 LastTailIndex = -1;
		if (Tail.FindLastChar(TEXT('/'), LastTailIndex))
		{
			Tail = Tail.Mid(LastTailIndex + 1);
		}

		if (NewSeed < 0)
		{
			HeadSeed = 0;
			if (!Head.IsEmpty())
			{
				HeadSeed = FCString::Atoi(&Head[0]);
			}
			TailSeed = 0;
			if (!Tail.IsEmpty())
			{
				TailSeed = FCString::Atoi(&Tail[0]);
			}
			int32 TempSeed = HeadSeed;
			HeadSeed = FMath::Min(HeadSeed, TailSeed);
			TailSeed = FMath::Max(TempSeed, TailSeed);
		}
		else
		{
			HeadSeed = NewSeed;
			TailSeed = HeadSeed;
		}

		V3_LOG(Log, TEXT("UPCGMapGeneratorContextV3::GeneratePCGMapFromAll HeadSeed = %d"), HeadSeed);
		V3_LOG(Log, TEXT("UPCGMapGeneratorContextV3::GeneratePCGMapFromAll TailSeed = %d"), TailSeed);
		*/

		Context->PCGPipelineDatas.Empty();
		for (const FString LocalMapID : CurrentMapIDs)
		{
			for (int32 LocalSeed : SeedArray)
			{
				UScriptPCGPipelineData* LocalData = Context->ParsePCGPipelineData(NewDataTime, LocalMapID, LocalSeed, NewPOISeed);
				Context->PCGPipelineDatas.Add(LocalData);

				//FSeedData LocalSeedData;
				//LocalSeedData.Seed = LocalSeed;
				//LocalSeedData.POISeed = NewPOISeed;
				//LocalSeedData.PCGPipelineData = LocalData;
				//Context->PCGPipelineDataArray.Add(LocalSeedData);

				if (LocalSeed + 1 < LocalSeed)
				{	// 防止溢出
					break;
				}
			}
		}
		PCGPipelineDataArray.Empty();
		if (!Context->PCGPipelineDatas.IsEmpty())
		{
			GeneratePCGMaps();
		}
		else
		{
			V3_LOG(Error, TEXT("UPCGMapGeneratorContextV3::PCGPipelineDatas is IsEmpty"));
		}
	}
	else
	{
		V3_LOG(Log, TEXT("UPCGMapGeneratorContextV3::GeneratePCGMapFromAll Not Found files"));
	}
}

static TSharedPtr<FScopedSlowTask> GlobalProgressPtr;

static void StartGlobalProgressBar(const FString& InText)
{
	V3_LOG(Log, TEXT("StartGlobalProgressBar: %s"), *InText);

	if (!GlobalProgressPtr.IsValid())
	{
		GlobalProgressPtr = MakeShared<FScopedSlowTask>(1, FText::FromString(InText));
	}

	if (GlobalProgressPtr.IsValid())
	{
		GlobalProgressPtr->MakeDialog(false);
	}
}

static void UpdateGlobalProgressBar(float ExpectedWorkThisFrame, const FString& InText)
{
	V3_LOG(Log, TEXT("UpdateGlobalProgressBar: %s"), *InText);

	if (GlobalProgressPtr.IsValid())
	{
		if (GlobalProgressPtr->ShouldCancel())
		{
		}
		else
		{
			GlobalProgressPtr->CompletedWork = ExpectedWorkThisFrame;
			GlobalProgressPtr->TotalAmountOfWork = 1;
			GlobalProgressPtr->EnterProgressFrame(0, FText::FromString(InText));
		}
	}
}

static void StopGlobalProgressBar(bool bSuccess = true)
{
	V3_LOG(Log, TEXT("StopGlobalProgressBar: bSuccess=%d"), bSuccess);

	if (GlobalProgressPtr.IsValid())
	{
		GlobalProgressPtr.Reset();
	}
	//GlobalProgressPtr = nullptr;
}

void UPCGMapGeneratorContextV3::GeneratePCGMaps()
{
	bIsGenerating = true;
	GeneratedResultCode = 0;
	//CurrentSeed = NewlSeed;
	//CurrentPOISeed = NewPOISeed;

	GetTaskManager().StopTasks();


	//for (int32 Index = 0; Index < 9; Index++)
	//{
	//	
	//}

	//for (UScriptPCGPipelineData* LocalData : UPCGMapGeneratorContextV3::GetContext()->PCGPipelineDatas)
	//{
	//	checkf(LocalData, TEXT("UPCGMapGeneratorContextV3 UScriptPCGPipelineData Null pointer, check data files"));
	//}

	auto Context = UPCGMapGeneratorContextV3::GetContext();


	if (Context->PCGPipelineDatas.IsEmpty())
	{
		V3_LOG(Error, TEXT("UPCGMapGeneratorContextV3::PCGPipelineDatas is IsEmpty"));
		return;
	}

	Context->CurrentPCGPipelineData = Context->PCGPipelineDatas[0];
	Context->PCGPipelineDatas.RemoveAt(0);
	if (!IsValid(Context->CurrentPCGPipelineData))
	{
		V3_LOG(Error, TEXT("UPCGMapGeneratorContextV3::GeneratePCGMaps CurrentPCGPipelineData is null pointer"));
		return;
	}

	UAngelscriptSettings* AngelscriptSettings = GetMutableDefault<UAngelscriptSettings>();
	AngelscriptSettings->EditorMaximumScriptExecutionTime = 60.0f;

	//存好每个任务,任务里面不要带task或者timer,如果有就拆开,按顺序一个个执行
	TArray<FTask> Tasks;

	Tasks.Add({ [](int32 RetryCount) { return UPCGMapGeneratorContextV3::GetContext()->GenerateMapAssets(RetryCount); }, "GenerateMapAssets" });
	//Tasks.Add({ [](int32 RetryCount) { return UPCGMapGeneratorContextV3::GetContext()->SaveCurrentLevel(RetryCount); } });
	if (!bOnlyCopyMap)
	{
		Tasks.Add({ [](int32 RetryCount) { return UPCGMapGeneratorContextV3::GetContext()->GenerateLandScapeData(RetryCount); } });
		//Tasks.Add({ [](int32 RetryCount) { return UPCGMapGeneratorContextV3::GetContext()->GenerateLandScapeMaterialData(RetryCount); } });
		//Tasks.Add({ [](int32 RetryCount) { return UPCGMapGeneratorContextV3::GetContext()->SaveDirtyPackages(RetryCount); } });
		//Tasks.Add({ [](int32 RetryCount) { return UPCGMapGeneratorContextV3::GetContext()->SaveCurrentLevel(RetryCount); } });
		Tasks.Add({ [](int32 RetryCount) { return UPCGMapGeneratorContextV3::GetContext()->SpawnPCGLevelInstanceInit(RetryCount); }, "SpawnPCGLevelInstanceInit" });
		Tasks.Add({ [](int32 RetryCount) { return UPCGMapGeneratorContextV3::GetContext()->SpawnPCGLevelInstance1st(RetryCount); }, "SpawnPCGLevelInstance1st" });
		Tasks.Add({ [](int32 RetryCount) { return UPCGMapGeneratorContextV3::GetContext()->SpawnPCGLevelInstance2nd(RetryCount); }, "SpawnPCGLevelInstance2nd" });
		Tasks.Add({ [](int32 RetryCount) { return UPCGMapGeneratorContextV3::GetContext()->SpawnPCGLevelInstance3rd(RetryCount); }, "SpawnPCGLevelInstance3rd" });
		Tasks.Add({ [](int32 RetryCount) { return UPCGMapGeneratorContextV3::GetContext()->SpawnPCGLevelInstance4th(RetryCount); }, "SpawnPCGLevelInstance4th" });
		Tasks.Add({ [](int32 RetryCount) { return UPCGMapGeneratorContextV3::GetContext()->SpawnPCGLevelInstance5th(RetryCount); }, "SpawnPCGLevelInstance5th" });
		Tasks.Add({ [](int32 RetryCount) { return UPCGMapGeneratorContextV3::GetContext()->SpawnPCGLevelInstance6th(RetryCount); }, "SpawnPCGLevelInstance6th"});
		Tasks.Add({ [](int32 RetryCount) { return UPCGMapGeneratorContextV3::GetContext()->SpawnPCGLevelLargeMapGenerator(RetryCount); }, "SpawnPCGLevelLargeMapGenerator"});
		Tasks.Add({ [](int32 RetryCount) { return UPCGMapGeneratorContextV3::GetContext()->SpawnPCGLevelEnviroment(RetryCount); }, "SpawnPCGLevelEnviroment"});
		Tasks.Add({ [](int32 RetryCount) { return UPCGMapGeneratorContextV3::GetContext()->GenerateLandScapeMaterialData(RetryCount); }, "GenerateLandScapeMaterialData"});

		Tasks.Add({ [](int32 RetryCount) { return UPCGMapGeneratorContextV3::GetContext()->SaveCurrentLevel(RetryCount); }, "SaveCurrentLevel"});
		Tasks.Add({ [](int32 RetryCount) { return UPCGMapGeneratorContextV3::GetContext()->SaveDirtyPackages(RetryCount); }, "SaveDirtyPackages" });
		
		Tasks.Add({ [](int32 RetryCount) { return UPCGMapGeneratorContextV3::GetContext()->GenerateRuntimeMaster(RetryCount); }, "GenerateRuntimeMaster"});
		Tasks.Add({ [](int32 RetryCount) { return UPCGMapGeneratorContextV3::GetContext()->WaitForPCGResult(RetryCount); }, "WaitForPCGResult"});
		Tasks.Add({ [](int32 RetryCount) { return UPCGMapGeneratorContextV3::GetContext()->GenerateRuntimeMasterPartition(RetryCount); }, "GenerateRuntimeMasterPartition"});
		Tasks.Add({ [](int32 RetryCount) { return UPCGMapGeneratorContextV3::GetContext()->WaitForPCGResult(RetryCount); }, "WaitForPCGResult"});
		
	}
	if (!bIsNotSave)
	{
		Tasks.Add({ [](int32 RetryCount) { return UPCGMapGeneratorContextV3::GetContext()->SaveCurrentLevel(RetryCount); }, "SaveCurrentLevel" });
		Tasks.Add({ [](int32 RetryCount) { return UPCGMapGeneratorContextV3::GetContext()->SaveDirtyPackages(RetryCount); }, "SaveDirtyPackages" });
	}

	if (bIsBuildPaths)
	{
		Tasks.Add({ [](int32 RetryCount) { return UPCGMapGeneratorContextV3::GetContext()->StartBuildWorldPartitionPaths(RetryCount); }, "StartBuildWorldPartitionPaths"});
	}
	//Tasks.Add({ [](int32 RetryCount) { return UPCGMapGeneratorContextV3::GetContext()->XXXXXXXXXXXXXXXXXXXXXXXXX(RetryCount); } });
	//Tasks.Add({ [](int32 RetryCount) { return UPCGMapGeneratorContextV3::GetContext()->XXXXXXXXXXXXXXXXXXXXXXXXX(RetryCount); } });


	static FDelegateHandle OnTaskManagerProgressHandle;
	if (!OnTaskManagerProgressHandle.IsValid())
	{
		OnTaskManagerProgressHandle = GetTaskManager().OnTaskManagerProgress.AddLambda([](const FString& TaskName, int32 TaskIndex, int32 TaskCount, int32 RetryCount)
		{ 
				int32 Step = TaskIndex + 1;
				const FString& LocalTaskLog = FString::Printf(TEXT("%s Step=%d/%d Retry=%d"), *TaskName, Step, TaskCount, RetryCount);
				UpdateGlobalProgressBar(float(Step) / TaskCount, LocalTaskLog);
		});
	}

	static FDelegateHandle OnTaskManagerExitHandle;
	if (!OnTaskManagerExitHandle.IsValid())
	{
		//注意这里是收尾工作,放在最后,其他任务都添加在上面,所有东西执行完毕回调到这里,如果要用到就在里面实现东西
		/***************************************************************************************************************************************************************************************************/
		/***************************************************************************************************************************************************************************************************/
		/**/ OnTaskManagerExitHandle = GetTaskManager().OnTaskManagerExit.AddLambda([](const FString& TaskName, bool bFailed) { UPCGMapGeneratorContextV3::OnFinishPCGMapFromAll(TaskName, bFailed); }); /**/
		/***************************************************************************************************************************************************************************************************/
		/***************************************************************************************************************************************************************************************************/
	}

	//for (const FTask& Task : Tasks)
	//{
	//	Task.Action(0);
	//}
	// 执行逻辑
	GetTaskManager().StartTasks(Tasks);

	StartGlobalProgressBar(TEXT("GeneratePCGMaps"));
}


FTaskResult UPCGMapGeneratorContextV3::GenerateMapAssets(int32 RetryCount)
{
	if (!IsValid(CurrentPCGPipelineData))
	{
		V3_LOG(Warning, TEXT("UPCGMapGeneratorContextV3::GenerateMapAssets CurrentPCGPipelineData is null pointer"));
		return FTaskResult::Stop;
	}
	//FString FilePath = HeightMapPath;
	const FString LocalGeneratedRoot = CurrentPCGPipelineData->GeneratedRoot + TEXT('/');
	// ==== 
	const FString LocalMapName = TEXT("L_") + GeneratedAssetNameFormat.Replace(TEXT(WILDCARD_DATATIME), *CurrentPCGPipelineData->GlobalDateTime)
		.Replace(TEXT(WILDCARD_MAPID), *CurrentPCGPipelineData->GlobalMapID)
		.Replace(TEXT(WILDCARD_SEED), *FString::Printf(TEXT("%03d"), CurrentPCGPipelineData->GlobalSeed))
		.Replace(TEXT(WILDCARD_POISEED), *FString::Printf(TEXT("%08d"), CurrentPCGPipelineData->GlobalPOISeed));// +TEXT("_Map");
	UObject* DestAsset = UNeonEditorBlueprintLibrary::CopyMap(CurrentPCGPipelineData->PCGBaseMap, LocalGeneratedRoot, LocalMapName);
	if (!DestAsset)
	{
		V3_LOG(Log, TEXT("UPCGMapGeneratorContextV3:GenerateMapAssets: Connot generate map assets. check template<XXX_Map_Base.umap> assets file, please."));
		return FTaskResult::Stop;
	}

	//FString NewName = FString::Format(TEXT("PCG_V3_Base_Seed_{0}"), { CurrentPCGPipelineData->GlobalSeed });
	//DestAsset->Rename(*NewName);

	FString LevelPackageName = DestAsset->GetPackage()->GetPathName();
	bool bLoadAsTemplate = false;
	bool bShowProgress = false;
	FEditorFileUtils::LoadMap(LevelPackageName, bLoadAsTemplate, bShowProgress);

	//return FTaskResult::Stop;//用来测试的
	return 3;
}



FTaskResult UPCGMapGeneratorContextV3::GenerateLandScapeData(int32 RetryCount)
{
	if (!IsValid(CurrentPCGPipelineData))
	{
		V3_LOG(Warning, TEXT("UPCGMapGeneratorContextV3::GenerateLandScapeData CurrentPCGPipelineData is null pointer"));
		return FTaskResult::Stop;
	}
	const FString& HeightmapFilePath = CurrentPCGPipelineData->HeightMapPath;

	UWorld* World = GEditor->GetEditorWorldContext().World();
	V3_LOG(Log, TEXT("LandscapeGeneratorContext: GenerateLandscape: %s MapName: %s"), *HeightmapFilePath, *World->GetMapName());

	APCGGeneratorManager* PCGGeneratorManager = Cast<APCGGeneratorManager>(UNeonEditorBlueprintLibrary::GetPCGActorByClassName("BP_PCGGeneratorManager_C"));
	if (!PCGGeneratorManager)
	{
		V3_LOG(Log, TEXT("LandscapeGeneratorContext:GenerateLandScapeData: Error not found manager"));
		return FTaskResult::Stop;
	}

	// 用自带的地形工具来操作地形
	GLevelEditorModeTools().ActivateMode(FBuiltinEditorModes::EM_Landscape);
	FEdModeLandscape* LandscapeEdMode = (FEdModeLandscape*)GLevelEditorModeTools().GetActiveMode(FName(TEXT("EM_Landscape")));
	LandscapeEdMode->NewLandscapePreviewMode = ENewLandscapePreviewMode::ImportLandscape;

	TSharedPtr<class FLandscapeEditorDetailCustomization_NewLandscape> Customization_NewLandscape = MakeShareable(new FLandscapeEditorDetailCustomization_NewLandscape);

	// 设置高度图
	LandscapeEdMode->UISettings->ImportLandscape_HeightmapFilename = HeightmapFilePath;
	LandscapeEdMode->UISettings->ImportExportMode = ELandscapeImportExportMode::LoadedOnly;
	LandscapeEdMode->UISettings->RefreshImportLayersList(false);
	LandscapeEdMode->UISettings->OnImportHeightmapFilenameChanged();

	//const FString LocalMaterialName = TEXT("MI_") + GeneratedAssetNameFormat.Replace(TEXT(WILDCARD_DATATIME), *CurrentPCGPipelineData->GlobalDateTime)
	//	.Replace(TEXT(WILDCARD_MAPID), *CurrentPCGPipelineData->GlobalMapID)
	//	.Replace(TEXT(WILDCARD_SEED), *FString::FromInt(CurrentPCGPipelineData->GlobalSeed))
	//	.Replace(TEXT(WILDCARD_POISEED), *FString::FromInt(CurrentPCGPipelineData->GlobalPOISeed)) + TEXT("_Inst");
	FString DesiredName = FPaths::GetBaseFilename(CurrentPCGPipelineData->LandMaskMapPath);
	const FString LocalMaterialName = TEXT("MI_") + DesiredName;// +TEXT("Inst");
	UMaterialInstanceConstant* LandScapeMat = UNeonEditorBlueprintLibrary::CreateAndSaveMaterialInstance(
		PCGGeneratorManager->LandScapeMat, CurrentPCGPipelineData->GeneratedRoot + TEXT("/Materials/"), LocalMaterialName
	);
	if (LandScapeMat)
	{
		FString SourceFilePath = CurrentPCGPipelineData->GeneratedRoot + TEXT("/Textures");
		if (!DesiredName.StartsWith(TEXT("T_")))
		{
			DesiredName = TEXT("T_") + DesiredName;
		}
		
		TObjectPtr<UTexture2D> ExternalTexture = UNeonEditorBlueprintLibrary::ImportFileWithAssetTools<UTexture2D>(CurrentPCGPipelineData->LandMaskMapPath, SourceFilePath, DesiredName); //FImageUtils::ImportFileAsTexture2D(CurrentPCGPipelineData->LandMaskMapPath);
		if (ExternalTexture)
		{
			FMaterialParameterInfo LocalParamInfo;
			LocalParamInfo.Name = FName("Erosion_Alluviation_Mask");
			LandScapeMat->SetTextureParameterValueEditorOnly(LocalParamInfo, ExternalTexture);

			FMaterialParameterInfo LocalParamInfo1;
			LocalParamInfo1.Name = FName("Flatland Variation Texture");
			LandScapeMat->SetTextureParameterValueEditorOnly(LocalParamInfo1, ExternalTexture);
		}
		LandscapeEdMode->UISettings->NewLandscape_Material = LandScapeMat;
	}

	LandscapeEdMode->UISettings->RefreshImportLayersList(false);
	LandscapeEdMode->UISettings->RefreshImportLayersList(true);
	//->RegenerateLayerThumbnails();

	// 设置Layer
	for (FLandscapeImportLayer& LandscapeImportLayer : LandscapeEdMode->UISettings->NewLandscape_Layers)
	{
		if (PCGGeneratorManager->LandcapeMaterialLayerInfos.Contains(LandscapeImportLayer.LayerName))
		{
			LandscapeImportLayer.LayerInfo = PCGGeneratorManager->LandcapeMaterialLayerInfos[LandscapeImportLayer.LayerName];
			if (LandscapeImportLayer.LayerName.IsEqual("Auto"))
			{
				LandscapeImportLayer.SourceFilePath = CurrentPCGPipelineData->AutoWeightMap;
			}
		}
	}
	LandscapeEdMode->UISettings->RefreshImportLayersList(false);

	// 设置参数
	LandscapeEdMode->UISettings->NewLandscape_Location = FVector(0, 0, 0);
	LandscapeEdMode->UISettings->NewLandscape_Rotation = FRotator(0, 0, 0);
	LandscapeEdMode->UISettings->NewLandscape_Scale = FVector(100, 100, 50);
	LandscapeEdMode->UISettings->NewLandscape_QuadsPerSection = 63;
	LandscapeEdMode->UISettings->NewLandscape_SectionsPerComponent = 2;
	LandscapeEdMode->UISettings->NewLandscape_ComponentCount = { 16, 16 };

	// 触发参数的回调
	LandscapeEdMode->UISettings->NewLandscape_ClampSize();
	LandscapeEdMode->UISettings->UpdateComponentCount();

	// 导入LandScape
	Customization_NewLandscape->OnCreateButtonClicked();
	GLevelEditorModeTools().DeactivateMode(FBuiltinEditorModes::EM_Landscape);
	return 15;
}


FTaskResult UPCGMapGeneratorContextV3::GenerateLandScapeMaterialData(int32 RetryCount)
{
	UWorld* World = GEditor->GetEditorWorldContext().World();
	V3_LOG(Log, TEXT("LandscapeGeneratorContext: GenerateLandScapeMaterialData Begin"));

	// 设置LandScape Nanite
	ALandscape* TargetLandScape = nullptr;
	for (TActorIterator<ALandscape> Itr(World); Itr; ++Itr)
	{
		TargetLandScape = *Itr;
		break;
	}
	if (!TargetLandScape)
	{
		//有时候没找到landscape会崩，做个判断打日志
		V3_LOG(Error, TEXT("LandscapeGeneratorContext:GenerateLandScapeMaterialData: TargetLandScape is null pointer"));
		return FTaskResult::Stop;
	}
	TargetLandScape->Modify();
	// TargetLandScape->bEnableNanite = true;
	FBoolProperty* BoolProp = FindFProperty<FBoolProperty>(TargetLandScape->GetClass(), "bEnableNanite");
	if (BoolProp) {
		BoolProp->SetPropertyValue_InContainer(TargetLandScape, true); 
	}

	FIntProperty* IntProp = FindFProperty<FIntProperty>(TargetLandScape->GetClass(), "NaniteLODIndex");
	if (IntProp) {
		IntProp->SetPropertyValue_InContainer(TargetLandScape, 0);
	}

	TargetLandScape->PostEditChange();

	TArray<ALandscapeProxy*> EditingProxies;
	EditingProxies.Add(TargetLandScape);

	if (ULandscapeSubsystem* LandscapeSubsystem = World->GetSubsystem<ULandscapeSubsystem>())
	{
		LandscapeSubsystem->BuildNanite(UE::Landscape::EBuildFlags::WriteFinalLog | UE::Landscape::EBuildFlags::ForceRebuild, MakeArrayView(EditingProxies));
	}
	V3_LOG(Log, TEXT("LandscapeGeneratorContext: GenerateLandScapeMaterialData End"));
	return 15;
}

FTaskResult UPCGMapGeneratorContextV3::SpawnPCGLevelInstanceInit(int32 RetryCount)
{
	// 生成POI的LevelInstance
	V3_LOG(Log, TEXT("UPCGMapGeneratorContextV3::SpawnPCGLevelInstanceInit Begin"));
	APCGGeneratorManager* PCGGeneratorManager = Cast< APCGGeneratorManager>(UNeonEditorBlueprintLibrary::GetPCGActorByClassName("BP_PCGGeneratorManager_C"));
	if (!IsValid(PCGGeneratorManager))
	{
		V3_LOG(Warning, TEXT("UPCGMapGeneratorContextV3::SpawnPCGLevelInstanceInit PCGGeneratorManager is null pointer"));
		return FTaskResult::Stop;
	}
	AScriptNeonAISpawnLevelActor* BP_NeonAISpawnLevelActor = Cast< AScriptNeonAISpawnLevelActor>(PCGGeneratorManager->PCG_LevelInstanceSpawner);
	if (!BP_NeonAISpawnLevelActor)
	{
		V3_LOG(Warning, TEXT("UPCGMapGeneratorContextV3::SpawnPCGLevelInstanceInit Not Found BP_NeonAISpawnLevelActor"));
		return FTaskResult::Stop;
	}
	BP_NeonAISpawnLevelActor->SetPOILocationCSVPath(this->CurrentPCGPipelineData->POILocationCSVPath);
	BP_NeonAISpawnLevelActor->SetGlobalSeed(this->CurrentPCGPipelineData->GlobalPOISeed);

	int32 CurrentDifficulty = 101001;//默认难度1
	const FString& LocalMapID = this->CurrentPCGPipelineData->GlobalMapID;
	if (LocalMapID.IsNumeric())
	{
		CurrentDifficulty = FCString::Atoi(*LocalMapID);
	}
	BP_NeonAISpawnLevelActor->SetModeMapDifficultID(CurrentDifficulty);

	BP_NeonAISpawnLevelActor->Modify();
	V3_LOG(Log, TEXT("UPCGMapGeneratorContextV3::SpawnPCGLevelInstanceInit End"));
	return 5;
}

FTaskResult UPCGMapGeneratorContextV3::SpawnPCGLevelInstance1st(int32 RetryCount)
{
	V3_LOG(Log, TEXT("UPCGMapGeneratorContextV3::SpawnPCGLevelInstance1st Begin"));
	// 生成POI的LevelInstance
	APCGGeneratorManager* PCGGeneratorManager = Cast< APCGGeneratorManager>(UNeonEditorBlueprintLibrary::GetPCGActorByClassName("BP_PCGGeneratorManager_C"));
	if (!IsValid(PCGGeneratorManager))
	{
		V3_LOG(Warning, TEXT("UPCGMapGeneratorContextV3::SpawnPCGLevelInstance1st PCGGeneratorManager is null pointer"));
		return FTaskResult::Stop;
	}
	AScriptNeonAISpawnLevelActor* BP_NeonAISpawnLevelActor = Cast< AScriptNeonAISpawnLevelActor>(PCGGeneratorManager->PCG_LevelInstanceSpawner);
	if (!BP_NeonAISpawnLevelActor)
	{
		V3_LOG(Warning, TEXT("UPCGMapGeneratorContextV3::SpawnPCGLevelInstance1st Not Found BP_NeonAISpawnLevelActor"));
		return FTaskResult::Stop;
	}
	BP_NeonAISpawnLevelActor->SpawnLevels();
	V3_LOG(Log, TEXT("UPCGMapGeneratorContextV3::SpawnPCGLevelInstance1st End"));
	return 10;
}

FTaskResult UPCGMapGeneratorContextV3::SpawnPCGLevelInstance2nd(int32 RetryCount)
{
	// 生成POI的LevelInstance
	V3_LOG(Log, TEXT("UPCGMapGeneratorContextV3::SpawnPCGLevelInstance2nd Begin"));
	APCGGeneratorManager* PCGGeneratorManager = Cast< APCGGeneratorManager>(UNeonEditorBlueprintLibrary::GetPCGActorByClassName("BP_PCGGeneratorManager_C"));
	if (!IsValid(PCGGeneratorManager))
	{
		V3_LOG(Warning, TEXT("UPCGMapGeneratorContextV3::SpawnPCGLevelInstance2nd PCGGeneratorManager is null pointer"));
		return FTaskResult::Stop;
	}
	AScriptNeonAISpawnLevelActor* BP_NeonAISpawnLevelActor = Cast< AScriptNeonAISpawnLevelActor>(PCGGeneratorManager->PCG_LevelInstanceSpawner);
	if (!BP_NeonAISpawnLevelActor)
	{
		V3_LOG(Warning, TEXT("UPCGMapGeneratorContextV3::SpawnPCGLevelInstance2nd Not Found BP_NeonAISpawnLevelActor"));
		return FTaskResult::Stop;
	}
	BP_NeonAISpawnLevelActor->SpawnSecondLevels();
	V3_LOG(Log, TEXT("UPCGMapGeneratorContextV3::SpawnPCGLevelInstance2nd End"));
	return 10;
}

FTaskResult UPCGMapGeneratorContextV3::SpawnPCGLevelInstance3rd(int32 RetryCount)
{
	// 生成POI的LevelInstance
	V3_LOG(Log, TEXT("UPCGMapGeneratorContextV3::SpawnPCGLevelInstance3rd Begin"));
	APCGGeneratorManager* PCGGeneratorManager = Cast< APCGGeneratorManager>(UNeonEditorBlueprintLibrary::GetPCGActorByClassName("BP_PCGGeneratorManager_C"));
	if (!IsValid(PCGGeneratorManager))
	{
		V3_LOG(Warning, TEXT("UPCGMapGeneratorContextV3::SpawnPCGLevelInstance3rd PCGGeneratorManager is null pointer"));
		return FTaskResult::Stop;
	}
	AScriptNeonAISpawnLevelActor* BP_NeonAISpawnLevelActor = Cast< AScriptNeonAISpawnLevelActor>(PCGGeneratorManager->PCG_LevelInstanceSpawner);
	if (!BP_NeonAISpawnLevelActor)
	{
		V3_LOG(Warning, TEXT("UPCGMapGeneratorContextV3::SpawnPCGLevelInstance3rd Not Found BP_NeonAISpawnLevelActor"));
		return FTaskResult::Stop;
	}
	BP_NeonAISpawnLevelActor->SpawnSecondLevels();
	V3_LOG(Log, TEXT("UPCGMapGeneratorContextV3::SpawnPCGLevelInstance3rd End"));
	return 10;
}

FTaskResult UPCGMapGeneratorContextV3::SpawnPCGLevelInstance4th(int32 RetryCount)
{
	// 生成POI的LevelInstance
	V3_LOG(Log, TEXT("UPCGMapGeneratorContextV3::SpawnPCGLevelInstance4th Begin"));
	APCGGeneratorManager* PCGGeneratorManager = Cast< APCGGeneratorManager>(UNeonEditorBlueprintLibrary::GetPCGActorByClassName("BP_PCGGeneratorManager_C"));
	if (!IsValid(PCGGeneratorManager))
	{
		V3_LOG(Warning, TEXT("UPCGMapGeneratorContextV3::SpawnPCGLevelInstance4th PCGGeneratorManager is null pointer"));
		return FTaskResult::Stop;
	}
	AScriptNeonAISpawnLevelActor* BP_NeonAISpawnLevelActor = Cast< AScriptNeonAISpawnLevelActor>(PCGGeneratorManager->PCG_LevelInstanceSpawner);
	if (!BP_NeonAISpawnLevelActor)
	{
		V3_LOG(Warning, TEXT("UPCGMapGeneratorContextV3::SpawnPCGLevelInstance4th Not Found BP_NeonAISpawnLevelActor"));
		return FTaskResult::Stop;
	}
	BP_NeonAISpawnLevelActor->SpawnSecondLevels();
	V3_LOG(Log, TEXT("UPCGMapGeneratorContextV3::SpawnPCGLevelInstance4th End"));
	return 10;
}

FTaskResult UPCGMapGeneratorContextV3::SpawnPCGLevelInstance5th(int32 RetryCount)
{
	// 生成POI的LevelInstance
	V3_LOG(Log, TEXT("UPCGMapGeneratorContextV3::SpawnPCGLevelInstance5th Begin"));
	APCGGeneratorManager* PCGGeneratorManager = Cast< APCGGeneratorManager>(UNeonEditorBlueprintLibrary::GetPCGActorByClassName("BP_PCGGeneratorManager_C"));
	if (!IsValid(PCGGeneratorManager))
	{
		V3_LOG(Warning, TEXT("UPCGMapGeneratorContextV3::SpawnPCGLevelInstance5th PCGGeneratorManager is null pointer"));
		return FTaskResult::Stop;
	}
	AScriptNeonAISpawnLevelActor* BP_NeonAISpawnLevelActor = Cast< AScriptNeonAISpawnLevelActor>(PCGGeneratorManager->PCG_LevelInstanceSpawner);
	if (!BP_NeonAISpawnLevelActor)
	{
		V3_LOG(Warning, TEXT("UPCGMapGeneratorContextV3::SpawnPCGLevelInstance5th Not Found BP_NeonAISpawnLevelActor"));
		return FTaskResult::Stop;
	}
	BP_NeonAISpawnLevelActor->SpawnSecondLevels();
	V3_LOG(Log, TEXT("UPCGMapGeneratorContextV3::SpawnPCGLevelInstance5th End"));
	return 10;
}

FTaskResult UPCGMapGeneratorContextV3::SpawnPCGLevelInstance6th(int32 RetryCount)
{
	// 生成POI的LevelInstance
	V3_LOG(Log, TEXT("UPCGMapGeneratorContextV3::SpawnPCGLevelInstance6th Begin"));
	APCGGeneratorManager* PCGGeneratorManager = Cast< APCGGeneratorManager>(UNeonEditorBlueprintLibrary::GetPCGActorByClassName("BP_PCGGeneratorManager_C"));
	if (!IsValid(PCGGeneratorManager))
	{
		V3_LOG(Warning, TEXT("UPCGMapGeneratorContextV3::SpawnPCGLevelInstance6th PCGGeneratorManager is null pointer"));
		return FTaskResult::Stop;
	}
	AScriptNeonAISpawnLevelActor* BP_NeonAISpawnLevelActor = Cast< AScriptNeonAISpawnLevelActor>(PCGGeneratorManager->PCG_LevelInstanceSpawner);
	if (!BP_NeonAISpawnLevelActor)
	{
		V3_LOG(Warning, TEXT("UPCGMapGeneratorContextV3::SpawnPCGLevelInstance6th Not Found BP_NeonAISpawnLevelActor"));
		return FTaskResult::Stop;
	}
	BP_NeonAISpawnLevelActor->SpawnSecondLevels();
	V3_LOG(Log, TEXT("UPCGMapGeneratorContextV3::SpawnPCGLevelInstance6th End"));
	return 5;
}

FTaskResult UPCGMapGeneratorContextV3::SpawnPCGLevelLargeMapGenerator(int32 RetryCount)
{
	V3_LOG(Log, TEXT("UPCGMapGeneratorContextV3::SpawnPCGLevelLargeMapGenerator Begin"));
	APCGGeneratorManager* PCGGeneratorManager = Cast< APCGGeneratorManager>(UNeonEditorBlueprintLibrary::GetPCGActorByClassName("BP_PCGGeneratorManager_C"));
	if (!IsValid(PCGGeneratorManager))
	{
		V3_LOG(Warning, TEXT("UPCGMapGeneratorContextV3::SpawnPCGLevelLargeMapGenerator PCGGeneratorManager is null pointer"));
		return FTaskResult::Stop;
	}

	ALargeMapGenerator* BP_LargeMapGenerator = Cast< ALargeMapGenerator>(PCGGeneratorManager->BP_LargeMapGenerator);
	if (!BP_LargeMapGenerator)
	{
		V3_LOG(Warning, TEXT("PCGMapGeneratorContextV3::SpawnPCGLevelLargeMapGenerator Not Found BP_LargeMapGenerator"));
		return FTaskResult::Stop;
	}

	const FString LocalMaterialName = TEXT("MI_PCG_LargeMap_") + GeneratedAssetNameFormat.Replace(TEXT(WILDCARD_DATATIME), *CurrentPCGPipelineData->GlobalDateTime)
	.Replace(TEXT(WILDCARD_MAPID), *CurrentPCGPipelineData->GlobalMapID)
	.Replace(TEXT(WILDCARD_SEED), *FString::FromInt(CurrentPCGPipelineData->GlobalSeed))
	.Replace(TEXT(WILDCARD_POISEED), *FString::FromInt(CurrentPCGPipelineData->GlobalPOISeed)) + TEXT("_Inst");
	//FString DesiredName = FPaths::GetBaseFilename(PCGGeneratorManager->LargeMapMat->GetPathName);
	//const FString LocalMaterialName = TEXT("MI_") + DesiredName;// +TEXT("Inst");
	UMaterialInstanceConstant* LargeMapMat = UNeonEditorBlueprintLibrary::CreateAndSaveMaterialInstance(
		PCGGeneratorManager->LargeMapMat, CurrentPCGPipelineData->GeneratedRoot + TEXT("/Materials/"), LocalMaterialName
	);
	if (LargeMapMat)
	{
		BP_LargeMapGenerator->LargeMapMat = LargeMapMat;
	}

	BP_LargeMapGenerator->GenerateAllInOneButtom();

	BP_LargeMapGenerator->Modify();
	V3_LOG(Log, TEXT("UPCGMapGeneratorContextV3::SpawnPCGLevelLargeMapGenerator End"));
	return 15;
}

FTaskResult UPCGMapGeneratorContextV3::SpawnPCGLevelEnviroment(int32 RetryCount)
{	
	V3_LOG(Log, TEXT("UPCGMapGeneratorContextV3::SpawnPCGLevelEnviroment Begin"));
	APCGGeneratorManager* PCGGeneratorManager = Cast< APCGGeneratorManager>(UNeonEditorBlueprintLibrary::GetPCGActorByClassName("BP_PCGGeneratorManager_C"));
	if (!IsValid(PCGGeneratorManager))
	{
		V3_LOG(Warning, TEXT("UPCGMapGeneratorContextV3::SpawnPCGLevelEnviroment PCGGeneratorManager is null pointer"));
		return FTaskResult::Stop;
	}
	AScriptNeonAISpawnLevelActor* BP_NeonAISpawnLevelActor = Cast< AScriptNeonAISpawnLevelActor>(PCGGeneratorManager->PCG_LevelInstanceSpawner);
	if (!BP_NeonAISpawnLevelActor)
	{
		V3_LOG(Warning, TEXT("Not Found BP_NeonAISpawnLevelActor"));
		return FTaskResult::Stop;
	}

	//生成天空天气和雾

	UFunction* CallFunctionSky = BP_NeonAISpawnLevelActor->FindFunction("Spawn1_Sky");
	if (CallFunctionSky)
	{
		BP_NeonAISpawnLevelActor->ProcessEvent(CallFunctionSky, nullptr);
	}
	UFunction* CallFunctionWeather = BP_NeonAISpawnLevelActor->FindFunction("Spawn2_Weather");
	if (CallFunctionWeather)
	{
		BP_NeonAISpawnLevelActor->ProcessEvent(CallFunctionWeather, nullptr);
	}
	UFunction* CallFunctionFog = BP_NeonAISpawnLevelActor->FindFunction("Spawn3_Fog");
	if (CallFunctionFog)
	{
		BP_NeonAISpawnLevelActor->ProcessEvent(CallFunctionFog, nullptr);
	}
	V3_LOG(Log, TEXT("UPCGMapGeneratorContextV3::SpawnPCGLevelEnviroment End"));
	return 20;
}

FTaskResult UPCGMapGeneratorContextV3::GenerateBlocking(int32 RetryCount)
{
	if (!IsValid(CurrentPCGPipelineData))
	{
		V3_LOG(Warning, TEXT("UPCGMapGeneratorContextV3::GenerateBlocking CurrentPCGPipelineData is null pointer"));
		return FTaskResult::Stop;
	}
	V3_LOG(Warning, TEXT("UPCGMapGeneratorContextV3::GenerateBlocking"));
	APCGGeneratorManager* PCGGeneratorManager = Cast< APCGGeneratorManager>(UNeonEditorBlueprintLibrary::GetPCGActorByClassName("BP_PCGGeneratorManager_C"));
	if (!IsValid(PCGGeneratorManager))
	{
		V3_LOG(Warning, TEXT("UPCGMapGeneratorContextV3::GenerateBlocking PCGGeneratorManager is null pointer"));
		return FTaskResult::Stop;
	}

	AActor* LocalActor = PCGGeneratorManager->PCG_Blocking;
	if (!IsValid(LocalActor))
	{
		V3_LOG(Warning, TEXT("UPCGMapGeneratorContextV3::GenerateBlocking PCG_Blocking is null pointer"));
		return FTaskResult::Stop;
	}

	// 设置MaskID
	LocalActor->Modify();
	UStruct* LocalClass = LocalActor->GetClass();
	// TargetLandScape->bEnableNanite = true;
	FIntProperty* PropMaskId = FindFProperty<FIntProperty>(LocalClass, "MaskId");
	if (PropMaskId)
	{
		PropMaskId->SetPropertyValue_InContainer(LocalActor, CurrentPCGPipelineData->GlobalSeed);
	}
	FString SourceFilePath = CurrentPCGPipelineData->GeneratedRoot + TEXT("/Textures");
	
	FObjectProperty* PropMask = FindFProperty<FObjectProperty>(LocalClass, "Mask");
	if (PropMask)
	{
		//FString DesiredName = FPaths::GetBaseFilename(CurrentPCGPipelineData->BlockingMaskMap);
		//if (!DesiredName.StartsWith(TEXT("T_")))
		//{
		//	DesiredName = TEXT("T_") + DesiredName;
		//}
		//UNeonEditorBlueprintLibrary::ImportFileWithAssetTools<UTexture2D>(CurrentPCGPipelineData->BlockingMaskMap, SourceFilePath, DesiredName);
		TObjectPtr<UTexture2D> ExternalTexture = FImageUtils::ImportFileAsTexture2D(CurrentPCGPipelineData->BlockingMaskMap);
		PropMask->SetPropertyValue_InContainer(LocalActor, ExternalTexture);
	}

	FObjectProperty* PropZone = FindFProperty<FObjectProperty>(LocalClass, "Zone");
	if (PropZone)
	{
		//FString DesiredName = FPaths::GetBaseFilename(CurrentPCGPipelineData->BlockingZoneMap);
		//if (!DesiredName.StartsWith(TEXT("T_")))
		//{
		//	DesiredName = TEXT("T_") + DesiredName;
		//}
		//UNeonEditorBlueprintLibrary::ImportFileWithAssetTools<UTexture2D>(CurrentPCGPipelineData->BlockingZoneMap, SourceFilePath, DesiredName);
		TObjectPtr<UTexture2D> ExternalTexture = FImageUtils::ImportFileAsTexture2D(CurrentPCGPipelineData->BlockingZoneMap);
		PropZone->SetPropertyValue_InContainer(LocalActor, ExternalTexture);
	}

	LocalActor->PostEditChange();

	UPCGComponent* PCGComp = Cast<UPCGComponent>(LocalActor->GetComponentByClass(UPCGComponent::StaticClass()));
	PCGComp->OnPCGGraphGeneratedExternal.AddUniqueDynamic(this, &UPCGMapGeneratorContextV3::OnBlockingPCGGraphGenerated);
	PCGComp->GenerateLocal(true);

	return 15;
}




void UPCGMapGeneratorContextV3::OnBlockingPCGGraphGenerated(UPCGComponent* PCGComponent)
{
	V3_LOG(Warning, TEXT("UPCGMapGeneratorContextV3::OnBlockingPCGGraphGenerated"));
	PCGComponent->OnPCGGraphGeneratedExternal.RemoveAll(this);

	APCGGeneratorManager* PCGGeneratorManager = Cast< APCGGeneratorManager>(UNeonEditorBlueprintLibrary::GetPCGActorByClassName("BP_PCGGeneratorManager_C"));
	if (!IsValid(PCGGeneratorManager))
	{
		V3_LOG(Warning, TEXT("UPCGMapGeneratorContextV3::OnBlockingPCGGraphGenerated PCGGeneratorManager is null pointer"));
		return;
	}
	if (!IsValid(PCGGeneratorManager->PCG_Blocking))
	{
		V3_LOG(Warning, TEXT("UPCGMapGeneratorContextV3::OnBlockingPCGGraphGenerated PCG_Blocking is null pointer"));
		return;
	}
	UPCGComponent* PCGComp = Cast<UPCGComponent>(PCGGeneratorManager->PCG_Blocking->GetComponentByClass(UPCGComponent::StaticClass()));
	PCGComp->Modify();
	PCGComp->bRegenerateInEditor = false;
	PCGComp->PostEditChange();

	UWorld* World = GEditor->GetEditorWorldContext().World();
	V3_LOG(Log, TEXT("UPCGMapGeneratorContextV3: SaveMap: %s"), *World->GetMapName());
}

FTaskResult UPCGMapGeneratorContextV3::GenerateRuntimeMaster(int32 RetryCount)
{
	if (!IsValid(CurrentPCGPipelineData))
	{
		V3_LOG(Warning, TEXT("UPCGMapGeneratorContextV3::GenerateRuntimeMaster CurrentPCGPipelineData is null pointer"));
		return FTaskResult::Stop;
	}
	V3_LOG(Log, TEXT("UPCGMapGeneratorContextV3::GenerateRuntimeMaster Begin"));
	APCGGeneratorManager* PCGGeneratorManager = Cast< APCGGeneratorManager>(UNeonEditorBlueprintLibrary::GetPCGActorByClassName("BP_PCGGeneratorManager_C"));
	if (!IsValid(PCGGeneratorManager))
	{
		V3_LOG(Warning, TEXT("UPCGMapGeneratorContextV3::GenerateRuntimeMaster PCGGeneratorManager is null pointer"));
		return FTaskResult::Stop;
	}

	AActor* LocalActor = PCGGeneratorManager->PCG_RuntimeMaster;
	if (!IsValid(LocalActor))
	{
		V3_LOG(Warning, TEXT("UPCGMapGeneratorContextV3::GenerateRuntimeMaster PCG_RuntimeMaster is null pointer"));
		return FTaskResult::Stop;
	}

	// 设置ZoneID
	LocalActor->Modify();
	UStruct* LocalClass = LocalActor->GetClass();
	// TargetLandScape->bEnableNanite = true;
	FIntProperty* PropZoneId = FindFProperty<FIntProperty>(LocalClass, "ZoneId");
	if (PropZoneId)
	{
		PropZoneId->SetPropertyValue_InContainer(LocalActor, CurrentPCGPipelineData->GlobalSeed);
	}

	FObjectProperty* PropZoneMap = FindFProperty<FObjectProperty>(LocalClass, "ZoneMap");
	if (PropZoneMap)
	{
		TObjectPtr<UTexture2D> ExternalTexture = FImageUtils::ImportFileAsTexture2D(CurrentPCGPipelineData->BlockingZoneMap);
		PropZoneMap->SetPropertyValue_InContainer(LocalActor, ExternalTexture);
	}

	LocalActor->PostEditChange();

	TArray<UActorComponent*> PCGComponents;
	LocalActor->GetComponents(UPCGComponent::StaticClass(), PCGComponents);

	UPCGComponent* MasterComp = nullptr;
	UPCGComponent* PartitionSpawner = nullptr;
	for (UActorComponent* PCGComp : PCGComponents)
	{
		if (PCGComp->GetName().StartsWith("Master"))
		{
			MasterComp = Cast<UPCGComponent>(PCGComp);
		}
		if (PCGComp->GetName().StartsWith("PartitionSpawner"))
		{
			PartitionSpawner = Cast<UPCGComponent>(PCGComp);
		}
	}

	// UPCGComponent* PCGComp = Cast<UPCGComponent>(LocalActor->GetComponentByClass(UPCGComponent::StaticClass()));
	MasterComp->OnPCGGraphGeneratedExternal.AddUniqueDynamic(this, &UPCGMapGeneratorContextV3::OnMasterSpawnerPCGGraphGenerated);
	bPCGFinished = false;
	MasterComp->GenerateLocal(true);
	V3_LOG(Log, TEXT("UPCGMapGeneratorContextV3::GenerateRuntimeMaster End"));
	return 30;
}

FTaskResult UPCGMapGeneratorContextV3::GenerateRuntimeMasterPartition(int32 RetryCount)
{
	if (!IsValid(CurrentPCGPipelineData))
	{
		V3_LOG(Warning, TEXT("UPCGMapGeneratorContextV3::GenerateRuntimeMaster CurrentPCGPipelineData is null pointer"));
		return FTaskResult::Stop;
	}
	V3_LOG(Log, TEXT("UPCGMapGeneratorContextV3::GenerateRuntimeMasterPartition Begin"));
	APCGGeneratorManager* PCGGeneratorManager = Cast< APCGGeneratorManager>(UNeonEditorBlueprintLibrary::GetPCGActorByClassName("BP_PCGGeneratorManager_C"));
	if (!IsValid(PCGGeneratorManager))
	{
		V3_LOG(Warning, TEXT("UPCGMapGeneratorContextV3::GenerateRuntimeMaster PCGGeneratorManager is null pointer"));
		return FTaskResult::Stop;
	}

	AActor* LocalActor = PCGGeneratorManager->PCG_RuntimeMaster;
	if (!IsValid(LocalActor))
	{
		V3_LOG(Warning, TEXT("UPCGMapGeneratorContextV3::GenerateRuntimeMaster PCG_RuntimeMaster is null pointer"));
		return FTaskResult::Stop;
	}

	LocalActor->PostEditChange();

	TArray<UActorComponent*> PCGComponents;
	LocalActor->GetComponents(UPCGComponent::StaticClass(), PCGComponents);

	UPCGComponent* MasterComp = nullptr;
	UPCGComponent* PartitionSpawner = nullptr;
	for (UActorComponent* PCGComp : PCGComponents)
	{
		if (PCGComp->GetName().StartsWith("Master"))
		{
			MasterComp = Cast<UPCGComponent>(PCGComp);
		}
		if (PCGComp->GetName().StartsWith("PartitionSpawner"))
		{
			PartitionSpawner = Cast<UPCGComponent>(PCGComp);
		}
	}

	PartitionSpawner->OnPCGGraphGeneratedExternal.AddUniqueDynamic(this, &UPCGMapGeneratorContextV3::OnPartitionSpawnerPCGGraphGenerated);
	bPCGFinished = false;
	PartitionSpawner->GenerateLocal(true);
	V3_LOG(Log, TEXT("UPCGMapGeneratorContextV3::GenerateRuntimeMasterPartition End"));
	return 30;
}

void UPCGMapGeneratorContextV3::OnPartitionSpawnerPCGGraphGenerated(UPCGComponent* PCGComponent)
{
	V3_LOG(Log, TEXT("UPCGMapGeneratorContextV3::OnPartitionSpawnerPCGGraphGenerated"));
	PCGComponent->OnPCGGraphGeneratedExternal.RemoveAll(this);
	bPCGFinished = true;
	OnRuntimeMasterPCGGraphGenerated(PCGComponent);
}

void UPCGMapGeneratorContextV3::OnMasterSpawnerPCGGraphGenerated(UPCGComponent* PCGComponent)
{
	V3_LOG(Log, TEXT("UPCGMapGeneratorContextV3::OnMasterSpawnerPCGGraphGenerated"));
	PCGComponent->OnPCGGraphGeneratedExternal.RemoveAll(this);
	bPCGFinished = true;
}

FTaskResult UPCGMapGeneratorContextV3::WaitForPCGResult(int32 RetryCount)
{
	V3_LOG(Log, TEXT("UPCGMapGeneratorContextV3::WaitForPCGResult"));
	if (bPCGFinished) 
	{
		return 5;
	}
	else
	{
		return FTaskResult::Retry.Wait(10);
	}
}

void UPCGMapGeneratorContextV3::OnRuntimeMasterPCGGraphGenerated(UPCGComponent* PCGComponent)
{
	V3_LOG(Warning, TEXT("UPCGMapGeneratorContextV3::OnRuntimeMasterPCGGraphGenerated"));
	PCGComponent->OnPCGGraphGeneratedExternal.RemoveAll(this);

	APCGGeneratorManager* PCGGeneratorManager = Cast< APCGGeneratorManager>(UNeonEditorBlueprintLibrary::GetPCGActorByClassName("BP_PCGGeneratorManager_C"));
	if (!IsValid(PCGGeneratorManager))
	{
		V3_LOG(Warning, TEXT("UPCGMapGeneratorContextV3::OnBlockingPCGGraphGenerated PCGGeneratorManager is null pointer"));
		return;
	}
	if (!IsValid(PCGGeneratorManager->PCG_RuntimeMaster))
	{
		V3_LOG(Warning, TEXT("UPCGMapGeneratorContextV3::OnBlockingPCGGraphGenerated PCG_RuntimeMaster is null pointer"));
		return;
	}
	UPCGComponent* PCGComp = Cast<UPCGComponent>(PCGGeneratorManager->PCG_RuntimeMaster->GetComponentByClass(UPCGComponent::StaticClass()));
	PCGComp->Modify();
	PCGComp->bRegenerateInEditor = false;
	PCGComp->PostEditChange();

	UWorld* World = GEditor->GetEditorWorldContext().World();
	V3_LOG(Log, TEXT("UPCGMapGeneratorContextV3: SaveMap: %s"), *World->GetMapName());
}

FProcHandle ProcessHandle;
TSharedPtr<FScopedSlowTask> SlowTaskPtr;
FTaskResult V3InternalRunWorldPartitionBuilder(int32 RetryCount,
	const FString& MapToLoad,
	const FText& ProgressText,
	const FText& CancelledText,
	const FText& FailureText,
	const FString& CommandLineArguments
)
{
	if(RetryCount < 1)
	{
		// Ask user to save dirty packages
		if (!FEditorFileUtils::SaveDirtyPackages(/*bPromptUserToSave=*/false, /*bSaveMapPackages=*/true, /*bSaveContentPackages=*/false))
		{
			return FTaskResult::Stop;
		}

		// Unload any loaded map
		if (!UEditorLoadingAndSavingUtils::NewBlankMap(/*bSaveExistingMap*/false))
		{
			return FTaskResult::Stop;
		}

		// Task scope
		SlowTaskPtr = MakeShared<FScopedSlowTask>(0, ProgressText);
		if (SlowTaskPtr.IsValid())
		{
			SlowTaskPtr->MakeDialog(true);
		}

		const FString CurrentExecutableName = FPlatformProcess::ExecutablePath();

		uint32 ProcessID;
		ProcessHandle = FPlatformProcess::CreateProc(
			*CurrentExecutableName,
			*CommandLineArguments,
			/*bLaunchedDetached*/true,
			/*bLaunchedHidden*/false,
			/*bLaunchedReallyHidden*/false,
			&ProcessID,
			/*PriorityModifier*/0,
			/*OptionalWorkingDirectory*/nullptr,
			/*PipeWriteChild*/nullptr);
		return FTaskResult::Retry;
	}
	if (RetryCount > 0)
	{
		bool bCancelled = false;
		if (FPlatformProcess::IsProcRunning(ProcessHandle))
		{
			if (SlowTaskPtr.IsValid())
			{
				if (SlowTaskPtr->ShouldCancel())
				{
					bCancelled = true;
					FPlatformProcess::TerminateProc(ProcessHandle);
					//break;
				}
				else
				{
					SlowTaskPtr->EnterProgressFrame(0);
				}
			}
			FPlatformProcess::Sleep(0.1);
			return FTaskResult::Retry;
		}

		if (SlowTaskPtr.IsValid())
		{
			SlowTaskPtr.Reset();
		}
		//SlowTaskPtr = nullptr;

		int32 Result = 0;
		if (!bCancelled && FPlatformProcess::GetProcReturnCode(ProcessHandle, &Result))
		{
			// Force a directory watcher tick for the asset registry to get notified of the changes
			FDirectoryWatcherModule& DirectoryWatcherModule = FModuleManager::Get().LoadModuleChecked<FDirectoryWatcherModule>(TEXT("DirectoryWatcher"));
			DirectoryWatcherModule.Get()->Tick(-1.0f);

			// Unload any loaded map
			if (!UEditorLoadingAndSavingUtils::NewBlankMap(/*bSaveExistingMap*/false))
			{
				return FTaskResult::Stop;
			}

			// Force registry update before loading converted map
			const FAssetRegistryModule& AssetRegistryModule = FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry");
			IAssetRegistry& AssetRegistry = AssetRegistryModule.Get();

			AssetRegistry.ScanModifiedAssetFiles({ MapToLoad });
			AssetRegistry.ScanPathsSynchronous(ULevel::GetExternalObjectsPaths(MapToLoad), true);

			FEditorFileUtils::LoadMap(MapToLoad);
			return 10;
		}
	}

	//if (bCancelled)
	//{
	//	FMessageDialog::Open(EAppMsgType::Ok, CancelledText);
	//}

	//if (Result != 0)
	//{
	//	FMessageDialog::Open(EAppMsgType::Ok, FailureText);
	//}

	return FTaskResult::Stop;
}

FTaskResult UPCGMapGeneratorContextV3::StartBuildWorldPartitionPaths(int32 RetryCount)
{
	UWorld* InOutWorld = GEditor->GetEditorWorldContext().World();
	const FString& InLongPackageName = GetNameSafe(InOutWorld->GetPackage());

	UWorldPartitionBuildNavigationOptions* DefaultBuildNavigationOptions = GetMutableDefault<UWorldPartitionBuildNavigationOptions>();
	DefaultBuildNavigationOptions->bVerbose = false;
	DefaultBuildNavigationOptions->bCleanPackages = false;

	// Try to provide complete Path, if we can't try with project name
	const FString ProjectPath = FPaths::IsProjectFilePathSet() ? FPaths::GetProjectFilePath() : FApp::GetProjectName();

	const ISourceControlProvider& SCCProvider = ISourceControlModule::Get().GetProvider();
	//
	const FString Arguments = FString::Printf(TEXT("\"%s\" -run=WorldPartitionBuilderCommandlet %s %s -SCCProvider=%s %s %s"),
		*ProjectPath,
		*InLongPackageName,
		TEXT(" -AllowCommandletRendering -Builder=WorldPartitionNavigationDataBuilder -log=WPNavigationBuilderLog.txt"),
		*SCCProvider.GetName().ToString(),
		DefaultBuildNavigationOptions->bVerbose ? TEXT("-Verbose") : TEXT(""),
		DefaultBuildNavigationOptions->bCleanPackages ? TEXT("-CleanPackages") : TEXT(""));

	return (V3InternalRunWorldPartitionBuilder(RetryCount, InLongPackageName,
		LOCTEXT("WorldPartitionBuildNavigationProgress", "Building navigation..."),
		LOCTEXT("WorldPartitionBuildNavigationCancelled", "Building navigation cancelled!"),
		LOCTEXT("WorldPartitionBuildNavigationFailed", "Errors occured during the build process, please refer to the logs ('WPNavigationBuilderLog.txt')."),
		Arguments));
	//{
	//	return FTaskResult::Stop;
	//}
	
	/*+++
	UWorld* World = GEditor->GetEditorWorldContext().World();
	if (World)
	{
	}
	// 获取地图的软对象路径（例如："/Game/Maps/MyLevel.MyLevel"）
	FSoftObjectPath WorldAssetPath(World);
	FString MapPath = WorldAssetPath.ToString();


	// 1. 构建命令行参数
	FString CommandLineParams = FString::Printf(
		TEXT("%s -Builder=WorldPartitionNavigationDataBuilder"), //  -NewGridPreviewSize=25600
		*MapPath
	);

	// 2. 创建Commandlet实例
	UWorldPartitionBuilderCommandlet* Commandlet = NewObject<UWorldPartitionBuilderCommandlet>();
	Commandlet->AddToRoot(); // 防止被垃圾回收

	// 3. 初始化并执行
	FString ErrorMessage;
	int32 bSuccess = Commandlet->Main(*Arguments);
	if (bSuccess == 0)
	{
	}

	Commandlet->RemoveFromRoot();
	if (bSuccess)
	{
		V3_LOG(Error, TEXT("WorldPartitionBuilder failed: %s"), *ErrorMessage);
		return FTaskResult::Stop;
	}

	// 4. 清理
	---*/

	//IConsoleVariable* CVar = IConsoleManager::Get().FindConsoleVariable(TEXT("ai.nav.bNavmeshAllowPartitionedBuildingFromEditor"));
	//if (CVar)
	//{
	//	CVar->Set(true, ECVF_SetByCode);
	//}

	//FLevelEditorActionCallbacks::BuildPathsOnly_Execute();
	//return 10;
}

FTaskResult UPCGMapGeneratorContextV3::SaveDirtyPackages(int32 RetryCount)
{
	//如果保存失败最多尝试保存3次
	if (RetryCount < 3)
	{
		bool bPromptUserToSave = false;
		bool bSaveMapPackages = true;
		bool bSaveContentPackages = true;
		bool bFastSave = false;
		bool bNotifyNoPackagesSaved = false;
		bool bCanBeDeclined = false;
		if(!FEditorFileUtils::SaveDirtyPackages(bPromptUserToSave, bSaveMapPackages, bSaveContentPackages, bFastSave, bNotifyNoPackagesSaved, bCanBeDeclined))
		//if (!FEditorFileUtils::SaveDirtyPackages(false, true, true, true, false, false))
		{
			return FTaskResult::Retry.Wait(10);
		}
	}
	return 3;
}


FTaskResult UPCGMapGeneratorContextV3::SaveCurrentLevel(int32 RetryCount)
{
	V3_LOG(Log, TEXT("LandscapeGeneratorContext: SaveCurrentLevel Begin"));
	if (RetryCount < 3)
	{
		//if(!FEditorFileUtils::SaveDirtyPackages(false, true, true, true, false, false, nullptr, FEditorFileUtils::FShouldIgnorePackage::Default, false))
		if (!FEditorFileUtils::SaveCurrentLevel())
		{
			return FTaskResult::Retry.Wait(10);
		}
	}
	V3_LOG(Log, TEXT("LandscapeGeneratorContext: SaveCurrentLevel End"));
	return 3;
}

void UPCGMapGeneratorContextV3::OnFinishPCGMapFromAll(const FString& TaskName, bool bFaild)
{
	StopGlobalProgressBar(bFaild);

	bIsGenerating = false;


	//失败就删除当前地图
	UWorld* CurrentWorld = GEditor->GetEditorWorldContext().World();
	if (bFaild)
	{
		GeneratedResultCode = -1;

		V3_LOG(Error, TEXT("UPCGMapGeneratorContextV3::OnFinishPCGMapFromAll TaskName=%s bFaild=%d"), *TaskName, bFaild);

		do
		{
			if (!CurrentWorld)
			{
				V3_LOG(Warning, TEXT("UPCGMapGeneratorContextV3::OnFinishPCGMapFromAll No world loaded"));
				break;
			}

			FString CurrentMapPath = CurrentWorld->GetPathName();
			V3_LOG(Log, TEXT("Deleting map: %s"), *CurrentMapPath);

			// 先关闭地图
			if (!UEditorLoadingAndSavingUtils::NewBlankMap(false))
			{
				V3_LOG(Error, TEXT("UPCGMapGeneratorContextV3::OnFinishPCGMapFromAll Failed to unload map"));
				break;
			}

			// 然后删除
			FAssetRegistryModule& AssetRegistryModule = FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry");
			FAssetData MapAsset = AssetRegistryModule.Get().GetAssetByObjectPath(*CurrentMapPath);

			if (MapAsset.IsValid())
			{
				TArray<FAssetData> AssetsToDelete;
				AssetsToDelete.Add(MapAsset);
				ObjectTools::DeleteAssets(AssetsToDelete, false);
			}
			else
			{
				V3_LOG(Error, TEXT("UPCGMapGeneratorContextV3::OnFinishPCGMapFromAll Cannot delete map=%s"), *CurrentMapPath);
			}
		} while (false);
	}
	else
	{
		if (CurrentWorld)
		{
			const FString LevelPackagePath = CurrentWorld->GetOutermost()->GetPathName();
			FString LoadedMapPath = FPackageName::LongPackageNameToFilename(LevelPackagePath);
			// 转换为项目内的相对路径输出

			FPaths::MakePathRelativeTo(LoadedMapPath, *FPaths::GetProjectFilePath());

			LoadedMapPath = TEXT("/") + LoadedMapPath;
			V3_LOG(Error, TEXT("UPCGMapGeneratorContextV3::OnFinishPCGMapFromAll MapPath=%s"), *LoadedMapPath);

			PCGPipelineDataArray.AddUnique(LoadedMapPath);
		}
		auto Context = UPCGMapGeneratorContextV3::GetContext();
		if (Context->PCGPipelineDatas.IsEmpty())
		{
			V3_LOG(Error, TEXT("UPCGMapGeneratorContextV3::OnFinishPCGMapFromAll Generated finish, because PCGPipelineDatas is IsEmpty"));
			GeneratedResultCode = 1;
		}
		else
		{
			GeneratePCGMaps();
		}

	}
}

bool UPCGMapGeneratorContextV3::IsGenerating()
{
	return bIsGenerating;
}

int UPCGMapGeneratorContextV3::GetGeneratedResultCode(FString& OutLog, bool bLogState)
{
	if (!LogStringBuffer.IsEmpty())
	{
		OutLog = FString(LogStringBuffer);
		if (bLogState)
		{
			LogStringBuffer.Empty();
		}
	}
	return GeneratedResultCode;
}

TArray<FString> UPCGMapGeneratorContextV3::PCGPipelineDataArray = TArray<FString>();;

FString UPCGMapGeneratorContextV3::GetGeneratedMaps()
{
	FString LocalAllMaps;
	for (const FString LocalMap : PCGPipelineDataArray)
	{
		LocalAllMaps += LocalMap + TEXT(",");
	}
	return LocalAllMaps;
}

void UPCGMapGeneratorContextV3::PCGLog(const FString& LogString)
{
	LogStringBuffer.Append(LogString).Append(TEXT("\r\n"));
}
