// Copyright Epic Games, Inc. All Rights Reserved.

#include "MiniMapGenerator.h"
#include "Editor.h"
#include "Engine/World.h"
#include "Runtime/Engine/Public/EngineUtils.h"
#include "Runtime/Landscape/Classes/LandscapeComponent.h"
#include "Runtime/Engine/Classes/Components/StaticMeshComponent.h"
#include "Runtime/Landscape/Classes/Landscape.h"
#include "Runtime/Landscape/Classes/LandscapeStreamingProxy.h"
#include "Runtime/Engine/Public/LevelInstance/LevelInstanceComponent.h"
#include "Runtime/Engine/Classes/Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Editor/UnrealEd/Classes/Factories/WorldFactory.h"
#include "Developer/AssetTools/Public/AssetToolsModule.h"
#include "Editor/UnrealEd/Public/FileHelpers.h"
#include "Runtime/AssetRegistry/Public/AssetRegistry/AssetRegistryModule.h"
#include "Runtime/Engine/Classes/Engine/StaticMeshActor.h"
#include "Runtime/Engine/Public/Materials/MaterialInstance.h"
#include "Runtime/Landscape/Classes/LandscapeMeshProxyComponent.h"
#include "Runtime/Engine/Public/LevelInstance/LevelInstanceLevelStreaming.h"
#include "Runtime/Engine/Public/LevelInstance/LevelInstanceEditorInstanceActor.h"
#include "Runtime/Engine/Classes/Kismet/KismetMaterialLibrary.h"
#include "Runtime/RawMesh/Public/RawMesh.h"
#include "Runtime/CoreUObject/Public/UObject/SavePackage.h"
#include "Runtime/Engine/Public/Materials/MaterialInstanceDynamic.h"
#include "Developer/MaterialUtilities/Public/MaterialUtilities.h"
#include "Editor/ContentBrowser/Public/ContentBrowserModule.h"
#include "Editor/UnrealEd/Classes/Editor/GroupActor.h"
#include "Runtime/Engine/Public/LevelInstance/LevelInstanceActor.h"
#include "Runtime/Engine/Public/PackedLevelActor/PackedLevelActor.h"
#include "Editor/Blutility/Public/EditorUtilityLibrary.h"
#include "Runtime/Landscape/Public/LandscapeSubsystem.h"
#include "Editor/LandscapeEditor/Private/LandscapeTiledImage.h"
#include "Editor/LandscapeEditor/Public/LandscapeImportHelper.h"
#include "Editor/LandscapeEditor/Public/LandscapeFileFormatInterface.h"
#include "Editor/UnrealEd/Public/EditorModeManager.h"
#include "Editor/LandscapeEditor/Public/LandscapeEditorObject.h"
#include "Editor/EditorFramework/Public/EditorModes.h"
#include "Editor/UnrealEd/Public/Tests/AutomationEditorCommon.h"
#include "Editor/LandscapeEditor/Private/LandscapeEditorDetailCustomization_NewLandscape.h"

class FLandscapeEditorDetailCustomization_NewLandscape;
void UMiniMapGenerator::GenerateMiniMap()
{
	UE_LOG(LogTemp, Log, TEXT("Run GenerateMiniMap"));

	UWorld* World = GEditor->GetEditorWorldContext().World();
	// 收集信息Component
	// 1. 收集地形信息:ActorName: LandscapeStreamingProxy , Comp: LandscapeComponent, LandscapeNaniteComponent
	// 2. 收集模型信息，StaticMesh, ISM，先处理StaticMesh的
	// 别用Conponent来算，用Actor来算好一点
	// 需要处理的Actor
	// LandscapeStreamingProxy
	// StaticMeshActor
	// GroupActor
	// PackedLevelActor
	// LevelInstance
	// Blockout 不算
	TArray<UObject*> SelecedAssets = UEditorUtilityLibrary::GetSelectedAssets();
	FString SelecedAssetsName = SelecedAssets[0]->GetName();
	FString GeneratedRootMinimap = FString("/Game/Development/hexingyuan/CaptureScene/GeneratedAssets/");
	FString LandscapeMeshPackagePath = GeneratedRootMinimap + SelecedAssetsName + FString("/StaticMesh/");
	FString LevelPackagePath = GeneratedRootMinimap + SelecedAssetsName + FString("/MiniMapLevel");

	TArray<ALandscapeStreamingProxy*> LandscapeSreamingProxyList;
	TArray<AStaticMeshActor*> StaticMeshActorList;
	TArray<AGroupActor*> GroupActorList;
	TArray<APackedLevelActor*> PackedLevelActorList;
	TArray<ALevelInstance*> LevelInstanceList;

	ALandscape* TargetLandScape = nullptr;

	for (TActorIterator<AActor> Itr(World); Itr; ++Itr)
	{
		AActor* Actor = *Itr;
		FString ActorName = Actor->GetName();
		UE_LOG(LogTemp, Log, TEXT("Actor Name : %s  Actor Class Name: %s"), *ActorName, *Actor->GetClass()->GetName());


		ALandscape* LandScape = Cast<ALandscape>(Actor);
		if (LandScape)
		{
			TargetLandScape = LandScape;
			continue;
		}

		if (Actor->GetClass() == ALandscapeStreamingProxy::StaticClass())
		{
			LandscapeSreamingProxyList.Add(Cast<ALandscapeStreamingProxy>(Actor));
			continue;
		}

		if (Actor->GetClass() == AStaticMeshActor::StaticClass())
		{
			FString ActorLabel = Actor->GetActorLabel();
			bool IsSkySphere = ActorLabel.Contains("SkySphere");
			if (!IsSkySphere)
			{
				StaticMeshActorList.Add(Cast<AStaticMeshActor>(Actor));
			}
			continue;
		}

		if (Actor->GetClass() == AGroupActor::StaticClass())
		{
			GroupActorList.Add(Cast<AGroupActor>(Actor));
			continue;
		}

		APackedLevelActor* PackedLevelActor = Cast< APackedLevelActor>(Actor);
		if (PackedLevelActor)
		{
			PackedLevelActorList.Add(PackedLevelActor);
			continue;
		}

		if (Actor->GetClass() == ALevelInstance::StaticClass())
		{
			LevelInstanceList.Add(Cast<ALevelInstance>(Actor));
			continue;
		}
	}

	static int count = 0;
	count++;
	int32 LandscapeActorIndex = 0;

	// 导出地形网格
	TArray<FAssetToSpawnInfo>	AssetsToSpawn;
	TArray<UObject*>			GeneratedAssets;
	FVector ActorsOffset = FVector::ZeroVector;
	int32 LandscapeLOD = 4;
	for (ALandscapeProxy* Landscape : LandscapeSreamingProxyList)
	{
		FVector LandscapeWorldLocation = Landscape->GetActorLocation();
		FString LandscapeBaseAssetName = FString::Printf(TEXT("%s"), *Landscape->GetName());
		
		FString LandscapeMeshAssetName = TEXT("SM_") + LandscapeBaseAssetName;
		UPackage* MeshOuter = CreatePackage(*(LandscapeMeshPackagePath + LandscapeMeshAssetName));
		MeshOuter->FullyLoad();
		MeshOuter->Modify();

		UStaticMesh * StaticMesh = NewObject<UStaticMesh>(MeshOuter, *LandscapeMeshAssetName, RF_Public | RF_Standalone);
		{
			StaticMesh->InitResources();
			StaticMesh->SetLightingGuid();
			StaticMesh->SetLightMapResolution(64);
			StaticMesh->SetLightMapCoordinateIndex(1);
			FStaticMeshSourceModel& SrcModel = StaticMesh->AddSourceModel();
			SrcModel.BuildSettings.bRecomputeNormals = false;
			SrcModel.BuildSettings.bRecomputeTangents = false;
			SrcModel.BuildSettings.bRemoveDegenerates = false;
			SrcModel.BuildSettings.bUseHighPrecisionTangentBasis = false;
			SrcModel.BuildSettings.bUseFullPrecisionUVs = false;
			// StaticMesh->GetStaticMaterials().Add(FStaticMaterial(StaticLandscapeMaterial));
			StaticMesh->ImportVersion = EImportStaticMeshVersion::LastVersion;
		}
		FMeshDescription* LandscapeRawMesh = StaticMesh->CreateMeshDescription(0);
		FStaticMeshAttributes Attributes(*LandscapeRawMesh);

		ALandscapeProxy::FRawMeshExportParams ExportParams;
		ExportParams.ExportLOD = LandscapeLOD;
		Landscape->ExportToRawMesh(ExportParams, *LandscapeRawMesh);

		TVertexAttributesRef<FVector3f> VertexPositions = Attributes.GetVertexPositions();
		for (const FVertexID VertexID : LandscapeRawMesh->Vertices().GetElementIDs())
		{
			VertexPositions[VertexID] -= (FVector3f)LandscapeWorldLocation;
		}
		{
			StaticMesh->CommitMeshDescription(0);
			StaticMesh->Build();
			StaticMesh->PostEditChange();
		}
		GeneratedAssets.Add(StaticMesh);
		new(AssetsToSpawn) FAssetToSpawnInfo(StaticMesh, FTransform(LandscapeWorldLocation - ActorsOffset), Landscape, LandscapeLOD);
		LandscapeActorIndex++;
	}

	// Source level package name
	
	FString LevelShortPackageName = FPackageName::GetShortName(LevelPackagePath);
	const FString LevelPackageName = FString::Printf(TEXT("%s/%s"), *LevelPackagePath, *LevelShortPackageName);

	UPackage* LevelPackage = CreatePackage(*LevelPackageName);
	LevelPackage->FullyLoad();
	LevelPackage->Modify();

	FPackagePath LevelPackageFullPath = FPackagePath::FromPackageNameChecked(LevelPackageName);
	LevelPackageFullPath.SetHeaderExtension(EPackageExtension::Map);
	LevelPackage->SetLoadedPath(LevelPackageFullPath);

	const bool bCheckDirty = false;
	const bool bPromptToSave = false;
	TArray<UPackage*> PackagesToSave;
	for (UObject* Asset : GeneratedAssets)
	{
		FAssetRegistryModule::AssetCreated(Asset);
		GEditor->BroadcastObjectReimported(Asset);
		PackagesToSave.Add(Asset->GetOutermost());
	}

	FEditorFileUtils::PromptForCheckoutAndSave(PackagesToSave, bCheckDirty, bPromptToSave);


	UWorldFactory* Factory = NewObject<UWorldFactory>();
	Factory->WorldType = EWorldType::Inactive;
	EObjectFlags Flags = RF_Public | RF_Standalone;
	UWorld* LODWorld = CastChecked<UWorld>(Factory->FactoryCreateNew(UWorld::StaticClass(), LevelPackage, FPackageName::GetShortFName(LevelPackage->GetFName()), Flags, NULL, GWarn));

	for (FAssetToSpawnInfo& AssetInfo : AssetsToSpawn)
	{
		FVector Location = AssetInfo.Transform.GetLocation();
		FRotator Rotation(ForceInit);			
		{
			AStaticMeshActor* MeshActor = LODWorld->SpawnActor<AStaticMeshActor>(Location, Rotation);
			MeshActor->GetStaticMeshComponent()->SetStaticMesh(AssetInfo.StaticMesh);
			MeshActor->SetActorLabel(AssetInfo.StaticMesh->GetName());
		}
	}

	// 拿模型信息，模型位置，包围盒大小
	FMiniMapLevelInfo LevelInfo;
	
	// 收集模型信息
	for (AStaticMeshActor* StaticMeshActor : StaticMeshActorList)
	{
		FMiniMapMeshInfo Info;
		Info.InfoType = EMiniMapInfoType::MiniMapType_StaticMesh;
		Info.Pos = StaticMeshActor->GetActorLocation();
		Info.Bound = StaticMeshActor->GetComponentsBoundingBox();

		Info.ActorLabel = StaticMeshActor->GetActorLabel();
		UE_LOG(LogTemp, Log, TEXT("Collect MeshInfo: Label: %s, Pos: %s, Bound: %s"), *Info.ActorLabel, *Info.Pos.ToString(), *Info.Bound.GetBox().ToString());
		LevelInfo.MeshInfos.Add(Info);
	}

	for (ALevelInstance* LevelInstance : LevelInstanceList)
	{
		FMiniMapMeshInfo Info;
		Info.InfoType = EMiniMapInfoType::MiniMapType_LevelInstance;
		Info.Pos = LevelInstance->ActorToWorld().GetLocation();
		Info.ActorLabel = LevelInstance->GetActorLabel();

		if (ULevel* LoadedLevel = LevelInstance->GetLoadedLevel())
		{
			TArray<AActor*> ChildActors = LoadedLevel->Actors;
			
			FBox TotalBounds(ForceInit);
			FVector MaxExtent = FVector(-1, -1, -1);
			for (AActor* Actor : ChildActors)
			{
				FVector Origin, Extent;
				Actor->GetActorBounds(true, Origin, Extent, true); 
				FBox ActorBounds = FBox::BuildAABB(Origin, Extent);
				MaxExtent.X = FMath::Max(Extent.X, MaxExtent.X);
				MaxExtent.Y = FMath::Max(Extent.Y, MaxExtent.Y);
				MaxExtent.Z = FMath::Max(Extent.Z, MaxExtent.Z);
				// MaxExtent = FMath::Max<FVector>(Extent, MaxExtent);
				TotalBounds += ActorBounds;
			}
			Info.MaxExtent = MaxExtent;
			Info.Bound = FBoxSphereBounds(TotalBounds);
		}
			
		UE_LOG(LogTemp, Log, TEXT("Collect MeshInfo: Label: %s, Pos: %s, Bound: %s"), *Info.ActorLabel, *Info.Pos.ToString(), *Info.Bound.GetBox().ToString());
		LevelInfo.MeshInfos.Add(Info);
	}

	for (AGroupActor* GroupActor : GroupActorList)
	{
		FMiniMapMeshInfo Info;
		Info.InfoType = EMiniMapInfoType::MiniMapType_GroupActor;
	}

	for (APackedLevelActor* PackedLevelActor : PackedLevelActorList)
	{
		FMiniMapMeshInfo Info;
		Info.InfoType = EMiniMapInfoType::MiniMapType_PackedLevelActor;
		Info.Pos = PackedLevelActor->GetActorLocation();
		FVector Origin, Extent;
		PackedLevelActor->GetActorBounds(true, Origin, Extent, true);
		Info.MaxExtent = Extent;
		LevelInfo.MeshInfos.Add(Info);
	}


	// 生成阻挡
	UWorld* NewLevelWorld = LODWorld;
	FActorSpawnParameters ActorSpawnParameters;
	for (FMiniMapMeshInfo Info : LevelInfo.MeshInfos)
	{
	
		FVector FinalLocaltion = Info.Pos;
		AStaticMeshActor* CubeMeshActor = NewLevelWorld->SpawnActor<AStaticMeshActor>(FinalLocaltion, FRotator(0, 0, 0), ActorSpawnParameters);
		CubeMeshActor->GetStaticMeshComponent()->SetStaticMesh(CubeMesh);

		FString CubeLabel(Info.ActorLabel);
		CubeMeshActor->SetActorLabel(CubeLabel);

		FVector Scale3D = FVector(1, 1, 1);
		if (Info.InfoType == EMiniMapInfoType::MiniMapType_StaticMesh)
		{
			// Cube的单位是100
			Scale3D = Info.Bound.GetBox().GetSize() / 100;
		}
		else if (Info.InfoType == EMiniMapInfoType::MiniMapType_LevelInstance)
		{
			Scale3D = Info.MaxExtent * 2 / 100;
		}
		else if (Info.InfoType == EMiniMapInfoType::MiniMapType_GroupActor)
		{
			
		}
		else if (Info.InfoType == EMiniMapInfoType::MiniMapType_PackedLevelActor)
		{
			Scale3D = Info.MaxExtent * 2 / 100;
		}
		CubeMeshActor->SetActorScale3D(Scale3D);
		CubeMeshActor->GetStaticMeshComponent()->SetMaterial(0, Cast<UMaterialInterface>(CubeMat));
	}

	// 保存
	FEditorFileUtils::SaveLevel(NewLevelWorld->PersistentLevel, LevelPackageFullPath.GetLocalFullPath());
	for (UObject* Asset : GeneratedAssets)
	{
		Asset->ClearFlags(RF_Standalone);
	}

}

void UMiniMapGenerator::GenerateLandscapeV2()
{
	LandscapeGeneratorContext::GetContext()->Clear();
	LandscapeGeneratorContext::GetContext()->Init(this);
	LandscapeGeneratorContext::GetContext()->LoadHeightMap();
	LandscapeGeneratorContext::GetContext()->GenerateMapAssets();
	LandscapeGeneratorContext::GetContext()->BeginGenerateLandscape();
}

void UMiniMapGenerator::CancelGenerateLandscapeV2()
{
	LandscapeGeneratorContext::GetContext()->Clear();
}

LandscapeGeneratorContext* LandscapeGeneratorContext::Instance;

void LandscapeGeneratorContext::Init(UMiniMapGenerator * MiniMapGenerator)
{
	GeneratedRoot = MiniMapGenerator->GeneratedRoot;
	DirectoryPath = MiniMapGenerator->DirectoryPath;
	CurTimerIndex = 0;
	LandScapeMat = MiniMapGenerator->LandScapeMat;
	Layer_B = MiniMapGenerator->Layer_B;
	Layer_C = MiniMapGenerator->Layer_C;
	LandsapceTimer = MiniMapGenerator->LandsapceTimer;
	SaveTimer = MiniMapGenerator->SaveTimer;
	NextLoopTimer = MiniMapGenerator->NextLoopTimer;

}

void LandscapeGeneratorContext::Clear()
{
	CurTimerIndex = 0;
	GEditor->GetTimerManager()->ClearTimer(TimerHandler1);
	GEditor->GetTimerManager()->ClearTimer(TimerHandler2);
	GEditor->GetTimerManager()->ClearTimer(TimerHandler3);
	GEditor->GetTimerManager()->ClearTimer(TimerHandler4);

}

void LandscapeGeneratorContext::LoadHeightMap()
{
	IFileManager& FileManager = IFileManager::Get();
	FString SearchPath = FPaths::ConvertRelativePathToFull(DirectoryPath);
	TArray<FString> FoundFiles;
	FileManager.FindFilesRecursive(FoundFiles, *SearchPath, TEXT("*"), true, false);
	HeightMapFileList.Empty();

	for (const FString& FilePath : FoundFiles)
	{
		if (!FPaths::FileExists(FilePath))
		{
			continue;
		}
		HeightMapFileList.Add(FilePath);
	}
}

void LandscapeGeneratorContext::GenerateMapAssets()
{
	for (const FString& FilePath : HeightMapFileList)
	{
		FString HeightMapName = FPaths::GetBaseFilename(FilePath);
		FString LevelPackagePath = GeneratedRoot + FString("PCG_Level_") + HeightMapName;
		FString LevelShortPackageName = FPackageName::GetShortName(LevelPackagePath);
		const FString LevelPackageName = FString::Printf(TEXT("%s/%s"), *LevelPackagePath, *LevelShortPackageName);

		UPackage* LevelPackage = CreatePackage(*LevelPackageName);
		LevelPackage->FullyLoad();
		LevelPackage->Modify();

		FPackagePath LevelPackageFullPath = FPackagePath::FromPackageNameChecked(LevelPackageName);
		LevelPackageFullPath.SetHeaderExtension(EPackageExtension::Map);
		LevelPackage->SetLoadedPath(LevelPackageFullPath);

		UWorldFactory* Factory = NewObject<UWorldFactory>();
		Factory->WorldType = EWorldType::Inactive;
		EObjectFlags Flags = RF_Public | RF_Standalone;

		UWorld* NewWorld = CastChecked<UWorld>(Factory->FactoryCreateNew(UWorld::StaticClass(), LevelPackage, FPackageName::GetShortFName(LevelPackage->GetFName()), Flags, NULL, GWarn));
		FEditorFileUtils::SaveLevel(NewWorld->PersistentLevel, LevelPackageFullPath.GetLocalFullPath());
	}
}

void LandscapeGeneratorContext::LoadMap(const FString& LevelPackageName)
{
	bool bLoadAsTemplate = false;
	bool bShowProgress = false;
	FEditorFileUtils::LoadMap(LevelPackageName, bLoadAsTemplate, bShowProgress);
	UE_LOG(LogTemp, Log, TEXT("LandscapeGeneratorContext: LoadMap: %s"), *LevelPackageName);
}

void LandscapeGeneratorContext::GenerateLandscape(const FString & FilePath)
{
	UWorld* World = GEditor->GetEditorWorldContext().World();
	UE_LOG(LogTemp, Log, TEXT("LandscapeGeneratorContext: GenerateLandscape: %s MapName: %s"), *FilePath, *World->GetMapName());

	// 用自带的地形工具来操作地形
	GLevelEditorModeTools().ActivateMode(FName(TEXT("EM_Landscape")));
	FEdModeLandscape* LandscapeEdMode = (FEdModeLandscape*)GLevelEditorModeTools().GetActiveMode(FName(TEXT("EM_Landscape")));
	LandscapeEdMode->NewLandscapePreviewMode = ENewLandscapePreviewMode::ImportLandscape;

	TSharedPtr<class FLandscapeEditorDetailCustomization_NewLandscape> Customization_NewLandscape = MakeShareable(new FLandscapeEditorDetailCustomization_NewLandscape);

	// 设置高度图
	LandscapeEdMode->UISettings->ImportLandscape_HeightmapFilename = FilePath;
	LandscapeEdMode->UISettings->ImportExportMode = ELandscapeImportExportMode::LoadedOnly;
	LandscapeEdMode->UISettings->RefreshImportLayersList(false);
	LandscapeEdMode->UISettings->OnImportHeightmapFilenameChanged();

	// 设置材质
	LandscapeEdMode->UISettings->NewLandscape_Material = LandScapeMat;
	LandscapeEdMode->UISettings->RefreshImportLayersList(false);

	// 设置Layer
	for (FLandscapeImportLayer& LandscapeImportLayer : LandscapeEdMode->UISettings->ImportLandscape_Layers)
	{
		if (LandscapeImportLayer.LayerName.IsEqual("B"))
		{
			LandscapeImportLayer.LayerInfo = Layer_B;
			LandscapeImportLayer.SourceFilePath = DirectoryPath + FString("/NeonLandscape_1_output.png");
		}
		if (LandscapeImportLayer.LayerName.IsEqual("C"))
		{
			LandscapeImportLayer.LayerInfo = Layer_C;
			LandscapeImportLayer.SourceFilePath = DirectoryPath + FString("/NeonLandscape_2_output.png");
		}
	}
	LandscapeEdMode->UISettings->RefreshImportLayersList(false);

	// 设置参数
	LandscapeEdMode->UISettings->NewLandscape_Location = FVector(0, 0, 0);
	LandscapeEdMode->UISettings->NewLandscape_Rotation = FRotator(0, 0, 0);
	LandscapeEdMode->UISettings->NewLandscape_Scale = FVector(100, 100, 100);
	LandscapeEdMode->UISettings->NewLandscape_QuadsPerSection = 63;
	LandscapeEdMode->UISettings->NewLandscape_SectionsPerComponent = 2;
	LandscapeEdMode->UISettings->NewLandscape_ComponentCount = { 16, 16 };

	// 触发参数的回调
	LandscapeEdMode->UISettings->NewLandscape_ClampSize();
	LandscapeEdMode->UISettings->UpdateComponentCount();

	// 导入LandScape
	Customization_NewLandscape->OnCreateButtonClicked();

}

void LandscapeGeneratorContext::SaveMap()
{
	UWorld* World = GEditor->GetEditorWorldContext().World();
	UE_LOG(LogTemp, Log, TEXT("LandscapeGeneratorContext: SaveMap: %s"), *World->GetMapName());
	GLevelEditorModeTools().DeactivateMode(FBuiltinEditorModes::EM_Landscape);
	FEditorFileUtils::SaveDirtyPackages(false, true, true, false, false, false);
}

void LandscapeGeneratorContext::BeginGenerateLandscape()
{
	const FString& FilePath = HeightMapFileList[CurTimerIndex];

	FString HeightMapName = FPaths::GetBaseFilename(FilePath);
	FString LevelPackagePath = GeneratedRoot + FString("PCG_Level_") + HeightMapName;
	FString LevelShortPackageName = FPackageName::GetShortName(LevelPackagePath);
	const FString LevelPackageName = FString::Printf(TEXT("%s/%s"), *LevelPackagePath, *LevelShortPackageName);
	FPackagePath LevelPackageFullPath = FPackagePath::FromPackageNameChecked(LevelPackageName);
	LandscapeGeneratorContext::GetContext()->LoadMap(LevelPackageName);

	// 这里试了好多种方式，最后还是得加Timer，要让引擎过几个tick，数据才能正确刷出来并且保存成功
	float CurWaitedTime = 0;
	CurWaitedTime += LandsapceTimer;
	GEditor->GetTimerManager()->SetTimer(
		TimerHandler2,
		FTimerDelegate::CreateLambda
		(
			[FilePath]()
			{
				LandscapeGeneratorContext::GetContext()->GenerateLandscape(FilePath);
			}
		),
		CurWaitedTime,
		false
	);

	CurWaitedTime += SaveTimer;
	GEditor->GetTimerManager()->SetTimer(
		TimerHandler3,
		FTimerDelegate::CreateLambda
		(
			[this]()
			{
				LandscapeGeneratorContext::GetContext()->SaveMap();
			}
		),
		CurWaitedTime,
		false
	);

	CurTimerIndex++;
	if (CurTimerIndex < HeightMapFileList.Num())
	{
		CurWaitedTime += NextLoopTimer;
		GEditor->GetTimerManager()->SetTimer(
			TimerHandler4,
			FTimerDelegate::CreateLambda
			(
				[]()
				{
					LandscapeGeneratorContext::GetContext()->BeginGenerateLandscape();
				}
			),
			CurWaitedTime,
			false
		);
	}
	}


	
