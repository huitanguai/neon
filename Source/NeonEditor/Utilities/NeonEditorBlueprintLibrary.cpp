// Fill out your copyright notice in the Description page of Project Settings.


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
#include "Editor/ContentBrowser/Public/ContentBrowserModule.h"
#include "Editor/UnrealEd/Classes/Editor/GroupActor.h"
#include "Editor/UnrealEd/Classes/Factories/WorldFactory.h"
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
#include "PCGTool/PCGGeneratorManager.h"
#include "Editor/LandscapeEditor/Private/LandscapeEditorDetailCustomization_TargetLayers.h"
#include "Editor/LandscapeEditor/Private/SLandscapeEditor.h"
#include "Editor/UnrealEd/Public/AssetImportTask.h"
#include "ISourceControlModule.h"

#include "Commandlets/BuildNavCommandlet.h"
#include "HoudiniEngineRuntime/Public/HoudiniAssetActor.h"
#include "HoudiniEngineRuntime/Private/HoudiniAssetComponent.h"
#include "HoudiniEngine/Private/HoudiniEngineBakeUtils.h"
#include "HoudiniEngineRuntime/Private/HoudiniParameter.h"
#include "HoudiniEngineRuntime/Private/HoudiniParameterInt.h"
#include "Misc/MessageDialog.h"
#include "NavMesh/NavMeshBoundsVolume.h"
#include "NavigationSystem.h"

#include "Runtime/Landscape/Classes/LandscapeStreamingProxy.h"
#include "NeonEditor/PCGTool/MiniMapGenerator.h"
#include "WorldPartition/NavigationData/NavigationDataChunkActor.h"
class UHoudiniAssetComponent;
// class FSteamAudioEditorModule;

class UPCGComponent;

void UNeonEditorBlueprintLibrary::GenerateStaticMeshLOD(TArray<UObject*> InObjects)
{
	
	for (UObject* Object : InObjects)
	{	
		UStaticMesh* StaticMesh = Cast<UStaticMesh>(Object);
		if (!StaticMesh)
		{
			continue;
		}
		
		int CurLodNums = StaticMesh->GetNumLODs();
		if (!CurLodNums)
		{
			continue;
		}
		GenerateStaticMeshLODInner(StaticMesh);
	}
}

void UNeonEditorBlueprintLibrary::GenerateStaticMeshLODInner(UStaticMesh* StaticMesh)
{
	int32 TargetTriangleNum = 2000;
	int CurLodNums = StaticMesh->GetNumLODs();
	FStaticMeshLODResources& LODModel = StaticMesh->GetRenderData()->LODResources[CurLodNums - 1];
	int TriangleNums = LODModel.GetNumTriangles();
	if (TriangleNums <= TargetTriangleNum)
	{
		// 目标面数已符合，不需要生成了
		return;
	}
	UE_LOG(LogTemp, Log, TEXT("UNeonEditorBlueprintLibrary::GenerateStaticMeshLOD: %s"), *StaticMesh->GetName());
	int LODCount = CurLodNums + 1;
	StaticMesh->Modify();
	StaticMesh->SetNumSourceModels(LODCount);
	FPerPlatformFloat LODScreenSizes[MAX_STATIC_MESH_LODS];

	FStaticMeshSourceModel& LODModel0 = StaticMesh->GetSourceModel(CurLodNums - 1);

	FMeshReductionSettings ReductionSettings0 = LODModel0.ReductionSettings;

	for (int32 LODIndex = LODCount - 1; LODIndex < LODCount; ++LODIndex)
	{
		FStaticMeshSourceModel& SrcModel = StaticMesh->GetSourceModel(LODIndex);
		SrcModel.ReductionSettings = ReductionSettings0;
		SrcModel.ReductionSettings.PercentTriangles = TargetTriangleNum * 1.0 / TriangleNums;
		SrcModel.ReductionSettings.MaxNumOfTriangles = TargetTriangleNum;

		if (LODIndex == 0)
		{
			SrcModel.ScreenSize.Default = 1.0f;
		}
		else if (LODIndex == LODCount - 1)
		{
			SrcModel.ScreenSize = 0.0;
			SrcModel.ScreenSize.Default = 0.0;
		}
	}
	StaticMesh->PostEditChange();
	// 这里主要是刷一次数据
	int32 NumLODs = StaticMesh->GetNumLODs();
	UE_LOG(LogTemp, Log, TEXT("UNeonEditorBlueprintLibrary::GenerateStaticMeshLOD %d"), NumLODs);


}

TArray<FVector> UNeonEditorBlueprintLibrary::RandomBigPOIBrushify()
{
	UWorld* World = GEditor->GetEditorWorldContext().World();
	TArray<FVector> POIArray;
	POIArray.Empty();
	AActor* TargetBP_POIActor = nullptr;
	TArray<AActor*> BrushifyList;
	for (TActorIterator<AActor> Itr(World); Itr; ++Itr)
	{
		AActor* Actor = *Itr;
		if (Actor->GetClass()->GetName().Equals("BP_PCG_POI_C"))
		{
			TargetBP_POIActor = Actor;
		}

		/*if (Actor->GetClass()->GetName().Equals("BP_PCG_POI_Rock_C"))
		{
			OutResult.TargetPOIRock = Actor;
		}*/

		if (Actor->GetClass()->GetName().StartsWith("Brushify_"))
		{
			BrushifyList.Add(Actor);
		}
	}

	if (!TargetBP_POIActor)
	{
		return POIArray;
	}
	TArray<UInstancedStaticMeshComponent*> InstanceComps;
	TargetBP_POIActor->GetComponents(UInstancedStaticMeshComponent::StaticClass(), InstanceComps);
	UInstancedStaticMeshComponent* TargetInstanceComps = nullptr;
	for (auto& InstanceComp : InstanceComps)
	{
		if (InstanceComp->GetStaticMesh()->GetName().Equals("POI_Cube"))
		{
			TargetInstanceComps = InstanceComp;
			break;
		}
	}
	if (!TargetInstanceComps)
	{
		return POIArray;
	}

	int32 InstanceCount = TargetInstanceComps->PerInstanceSMData.Num();
	TArray<FMatrix> TransformList;
	
	for (auto& SMData : TargetInstanceComps->PerInstanceSMData)
	{
		TransformList.Add(SMData.Transform);
	}

	int32 MinIndexCount = FMath::Min(InstanceCount, BrushifyList.Num());
	for (int i = 0; i < MinIndexCount; i++)
	{
		FVector Position = TransformList[i].GetOrigin();
		FVector Scale = TransformList[i].GetScaleVector();
		AActor* TargetBrushify = BrushifyList[i];
		TargetBrushify->Modify();
		TargetBrushify->SetActorLocation(Position);
		TargetBrushify->PostEditChange();
		TargetBrushify->MarkPackageDirty();
		POIArray.Add(Position);
	}
	return POIArray;
}

void UNeonEditorBlueprintLibrary::ResetPOIBrushify()
{
	UWorld* World = GEditor->GetEditorWorldContext().World();
	TArray<AActor*> BrushifyList;
	for (TActorIterator<AActor> Itr(World); Itr; ++Itr)
	{
		AActor* Actor = *Itr;
		if (Actor->GetClass()->GetName().StartsWith("Brushify_"))
		{
			BrushifyList.Add(Actor);
		}
	}
	FVector TargetLocation = FVector(150000.0, 0, 0);
	FRotator Rotation(ForceInit);
	for (auto& Actor : BrushifyList)
	{
		Actor->SetActorLocation(TargetLocation);
		Actor->SetActorRotation(Rotation);
		Actor->PostEditChange();
	}
}

AActor* UNeonEditorBlueprintLibrary::GetPCGPOIRock()
{
	UWorld* World = GEditor->GetEditorWorldContext().World();
	AActor* TargetBP_POIActor = nullptr;
	for (TActorIterator<AActor> Itr(World); Itr; ++Itr)
	{	
		AActor* Actor = *Itr;
		if (Actor->GetClass()->GetName().Equals("BP_PCG_POI_C"))
		{
			TargetBP_POIActor = Actor;
		}
	}
	return TargetBP_POIActor;

}

AActor* UNeonEditorBlueprintLibrary::GetPCGActorByClassName(const FString& ClassName)
{
	UWorld* World = GEditor->GetEditorWorldContext().World();
	AActor* TargetBP_POIActor = nullptr;

	for (TActorIterator<AActor> Itr(World); Itr; ++Itr)
	{
		AActor* Actor = *Itr;
		if (Actor->GetClass()->GetName().Equals(ClassName))
		{
			TargetBP_POIActor = Actor;
			break;
		}
	}
	return TargetBP_POIActor;
}

void UNeonEditorBlueprintLibrary::EnableStaticMeshActorNaviCollision()
{
	UWorld* World = GEditor->GetEditorWorldContext().World();
	for (TActorIterator<AStaticMeshActor> Itr(World); Itr; ++Itr)
	{
		AStaticMeshActor* Actor = *Itr;
		Actor->Modify();
		UStaticMeshComponent* StaticMeshComp = Actor->GetStaticMeshComponent();
		StaticMeshComp->bFillCollisionUnderneathForNavmesh = true;
		Actor->PostEditChange();
		Actor->MarkPackageDirty();
	}
}

void UNeonEditorBlueprintLibrary::StartBuildWorldPartitionPaths()
{
	IConsoleVariable* CVar = IConsoleManager::Get().FindConsoleVariable(TEXT("ai.nav.bNavmeshAllowPartitionedBuildingFromEditor"));
	if (CVar)
	{
		CVar->Set(true, ECVF_SetByCode);
	}

	FLevelEditorActionCallbacks::BuildPathsOnly_Execute();
}

template<typename ActorT>
void WorldPartitionScanActorToDelete(TSet<UPackage*>& PackagesToClean, UWorld* World) requires (std::is_base_of_v<AActor, ActorT>)
{
	for (TActorIterator<ActorT> ItActor(World); ItActor; ++ItActor)
	{
		UPackage* Package = ItActor->GetPackage();
		check(!PackagesToClean.Find(Package));

		if (Package)
		{
			const FString Filename = SourceControlHelpers::PackageFilename(Package->GetName());
			if(IPlatformFile::GetPlatformPhysical().FileExists(*Filename))
			{
				PackagesToClean.Add(Package);
			}
			else
			{
				UE_LOG(LogTemp, Verbose, TEXT("   Skippping package file already deleted: %s"), *Package->GetName());
			}
		}
	}
}

void UNeonEditorBlueprintLibrary::StartClearWorldPartitionPaths()
{
	auto DeletePackages = [](const FPackageSourceControlHelper& PackageHelper, const TArray<UPackage*>& PackagesToDelete)->bool
	{
		if (!PackagesToDelete.IsEmpty())
		{
			TRACE_CPUPROFILER_EVENT_SCOPE(DeletePackages);
		
			UE_LOG(LogTemp, Log, TEXT("Deleting %d packages."), PackagesToDelete.Num());
			for (const UPackage* Package : PackagesToDelete)
			{
				UE_LOG(LogTemp, Verbose, TEXT("   Deleting package  %s."), *Package->GetName());
			}
		
			if (!PackageHelper.Delete(PackagesToDelete))
			{
				return false;
			}
		}

		return true;
	};
	
	auto World = GEditor->GetEditorWorldContext().World();
	if (World->IsPartitionedWorld())
	{
		FPackageSourceControlHelper PackageHelper;
		
		const auto WorldPartition = World->GetWorldPartition();
		TSet<UPackage*> PackagesToClean;
		WorldPartitionScanActorToDelete<ANavigationDataChunkActor>(PackagesToClean, World);
		WorldPartitionScanActorToDelete<ANavigationData>(PackagesToClean, World);

		UE_LOG(LogTemp, Verbose, TEXT("   Number of packages to clear: %i"), PackagesToClean.Num());

		// Just delete all ANavigationDataChunkActor packages
		if (!DeletePackages(PackageHelper, PackagesToClean.Array()))
		{
			UE_LOG(LogTemp, Error, TEXT("Error deleting packages."));
		}

		// If we had packages to delete we need to notify the delete after the save. Else WP might try to load the deleted descriptors on the next iteration.
		// Note: this notification is expected to be done by the SavePackages()
		for (UPackage* Package : PackagesToClean)
		{
			WorldPartition->OnPackageDeleted(Package);
		}
	}
}

void UNeonEditorBlueprintLibrary::StartClearWorldPaths(bool bForce)
{
	// remove traditional navigation force even when world partition enabled
	auto World = GEditor->GetEditorWorldContext().World();
	if (!World->IsPartitionedWorld() || bForce)
	{
		UNavigationSystemV1* NavSystem = FNavigationSystem::GetCurrent<UNavigationSystemV1>(World);
		if (!NavSystem)
		{
			UE_LOG(LogTemp, Error, TEXT("FATAL: NavigationSystemV1 could not be created."));
			return;
		}
		
		auto NavMeshVolumeZOffset = GetDefault<UBuildNavCommandlet>()->GetNavMeshVolumeZOffset();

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
}

void UNeonEditorBlueprintLibrary::GeneratePCGMap()
{
	// 复制地图
	// 打开地图
	// 触发 PCG Graph 任务
	// 触发 Brushify 任务

	// 先硬码路径
	

	UObject* DestAsset = UPCGMapGeneratorContext::GetContext()->CopyMap();

	FString LevelPackageName = DestAsset->GetPackage()->GetPathName();
	bool bLoadAsTemplate = false;
	bool bShowProgress = true;
	FEditorFileUtils::LoadMap(LevelPackageName, bLoadAsTemplate, bShowProgress);

	// 注册postloadmap 拿回调？

	float CurWaitedTime = 3;
	GEditor->GetTimerManager()->SetTimer(
		UPCGMapGeneratorContext::GetContext()->LoadMapTimerHandler,
		FTimerDelegate::CreateLambda
		(
			[]()
			{
				UPCGMapGeneratorContext::GetContext()->ApplyPOIPCGGraph();
			}
		),
		CurWaitedTime,
		false
	);



}

void UNeonEditorBlueprintLibrary::SpawnPCGLevels(TSoftObjectPtr<UWorld> LocalWorldAsset, TSubclassOf<AScriptNeonAISpawnLevelActor> SubLevelInstance)
{
	UWorld* World = GEditor->GetEditorWorldContext().World();

	if (SubLevelInstance)
	{
		//SubLevelInstance = ::StaticClass<AScriptNeonAISpawnLevelActor>();
		AScriptNeonAISpawnLevelActor* Actor = nullptr;
		for (TActorIterator<AScriptNeonAISpawnLevelActor> Itr(World, SubLevelInstance); Itr; ++Itr)
		{
			Actor = *Itr;
			if (Actor)
			{
				Actor->SpawnLevels();
			}
		}
		if (!Actor)
		{
			Actor = World->SpawnActor<AScriptNeonAISpawnLevelActor>(SubLevelInstance, FTransform::Identity);
			if (Actor)
			{
				Actor->SpawnLevels();
			}
		}
	}
}

void UNeonEditorBlueprintLibrary::ApplyPOIPCGGraph()
{
	UPCGMapGeneratorContext::GetContext()->ApplyPOIPCGGraph();
}


UObject* UPCGMapGeneratorContext::CopyMap()
{
	TArray<UObject*> AssetsToCopy;
	FAssetToolsModule& AssetToolsModule = FModuleManager::LoadModuleChecked<FAssetToolsModule>("AssetTools");

	FString ObjectClassName;
	FString ObjectPath;
	FString PackageName;

	bool bPathCheck = false;
	if (FPackageName::ParseExportTextPath(AssetPath, &ObjectClassName, &ObjectPath))
	{
		if (UClass* ObjectClass = UClass::TryFindTypeSlow<UClass>(ObjectClassName, EFindFirstObjectOptions::ExactClass))
		{
			PackageName = FPackageName::ObjectPathToPackageName(ObjectPath);
			if (FPackageName::IsValidLongPackageName(PackageName))
			{
				bPathCheck = true;
			}
		}
	}
	if (!bPathCheck) return nullptr;

	// PackagePath = "/Game/Development/hexingyuan/PCG"
	
	// Only duplicate the objects of the supported classes.

	FLinkerInstancingContext InstancingContext({ ULevel::LoadAllExternalObjectsTag });
	UObject* ObjectToCopy = LoadObject<UObject>(nullptr, *ObjectPath, nullptr, LOAD_None, nullptr, &InstancingContext);
	AssetsToCopy.Add(ObjectToCopy);
	// AssetViewUtils::CopyAssets(AssetsToCopy, TargetPackagePath);
	TArray<UObject*> NewObjects;
	ObjectTools::DuplicateObjects(AssetsToCopy, TEXT(""), TargetPackagePath, /*bOpenDialog=*/false, &NewObjects);


	UObject* SourceAsset = AssetsToCopy[0];
	UObject* DestAsset = NewObjects[0];
	SourceControlHelpers::CopyPackage(DestAsset->GetOutermost(), SourceAsset->GetOutermost());

	return DestAsset;

}

void UPCGMapGeneratorContext::ApplyPOIPCGGraph()
{
	// 执行PCG的图
	// 获取 BP PCG POI 
	UWorld* World = GEditor->GetEditorWorldContext().World();
	AActor* POI_PCG_Actor = UNeonEditorBlueprintLibrary::GetPCGPOIRock();

	if(!POI_PCG_Actor)
	{
		return;
	}
	
	UPCGComponent *PCGComp = Cast<UPCGComponent>(POI_PCG_Actor->GetComponentByClass(UPCGComponent::StaticClass()));
	if (!PCGComp)
	{
		return;
	}
	PCGComp->OnPCGGraphGeneratedExternal.AddUniqueDynamic(this, &UPCGMapGeneratorContext::HandlePOIPCGGraphGenerated);
	PCGComp->GenerateLocal(true);

	// TODO: 改成场景里放个Manger，配置好这些Actor吧
	AActor* BP_PCG_Level_TagBase = UNeonEditorBlueprintLibrary::GetPCGActorByClassName("BP_PCG_Level_TagBase_C");
	if (!BP_PCG_Level_TagBase)
	{
		return;
	}
	UPCGComponent* BP_PCG_Level_TagBase_PCGComp = Cast<UPCGComponent>(BP_PCG_Level_TagBase->GetComponentByClass(UPCGComponent::StaticClass()));
	if (!BP_PCG_Level_TagBase_PCGComp)
	{
		return;
	}
	BP_PCG_Level_TagBase_PCGComp->OnPCGGraphGeneratedExternal.AddUniqueDynamic(this, &UPCGMapGeneratorContext::HandleLevelTagBasePCGGraphGenerated);
	BP_PCG_Level_TagBase_PCGComp->GenerateLocal(true);

}

void UPCGMapGeneratorContext::HandlePOIPCGGraphGenerated(UPCGComponent* PCGComponent)
{
	PCGComponent->OnPCGGraphGeneratedExternal.RemoveAll(this);
	UE_LOG(LogTemp, Log, TEXT("HandlePOIPCGGraphGenerated"));
	// TArray<FVector> POIArray = UNeonEditorBlueprintLibrary::RandomBigPOIBrushify();

	// 使用时间戳作为动态种子（需包含 "HAL/PlatformTime.h"）
	uint32 Seed = FPlatformTime::Cycles(); // 获取高精度计时器值
	Seed = 1;
	FMath::RandInit(Seed);

	UWorld* World = GEditor->GetEditorWorldContext().World();
	TArray<FVector> POIArray;
	POIArray.Empty();
	AActor* TargetBP_POIActor = nullptr;
	TArray<AActor*> BrushifyList;
	for (TActorIterator<AActor> Itr(World); Itr; ++Itr)
	{
		AActor* Actor = *Itr;
		if (Actor->GetClass()->GetName().Equals("BP_PCG_POI_C"))
		{
			TargetBP_POIActor = Actor;
		}

		if (Actor->GetClass()->GetName().StartsWith("Brushify_"))
		{
			BrushifyList.Add(Actor);
		}
	}

	if (!TargetBP_POIActor)
	{
		return;
	}
	TArray<UInstancedStaticMeshComponent*> InstanceComps;
	TargetBP_POIActor->GetComponents(UInstancedStaticMeshComponent::StaticClass(), InstanceComps);
	UInstancedStaticMeshComponent* TargetInstanceComps = nullptr;
	for (auto& InstanceComp : InstanceComps)
	{
		if (InstanceComp->GetStaticMesh()->GetName().Equals("POI_Cube"))
		{
			TargetInstanceComps = InstanceComp;
			break;
		}
	}
	if (!TargetInstanceComps)
	{
		return;
	}

	int32 InstanceCount = TargetInstanceComps->PerInstanceSMData.Num();
	TArray<FMatrix> TransformList;

	for (auto& SMData : TargetInstanceComps->PerInstanceSMData)
	{
		TransformList.Add(SMData.Transform);
	}

	UAssetManager& AssetManager = UAssetManager::Get();
	FSoftObjectPath DA_AssetPath(DA_PCGGenerateInfo);
	UPCGGenerateInfoDataAsset * DA_Asset = Cast<UPCGGenerateInfoDataAsset>(DA_AssetPath.TryLoad());


	int32 MinIndexCount = FMath::Min(InstanceCount, BrushifyList.Num());
	for (int i = 0; i < MinIndexCount; i++)
	{
		FVector Position = TransformList[i].GetOrigin();
		FVector Scale = TransformList[i].GetScaleVector();
		AActor* TargetBrushify = BrushifyList[i];
		TargetBrushify->Modify();

		// TODO 要去设一下随机种子

		int32 TargetBrushifyInfoIndex = FMath::RandRange(0, DA_Asset->BrushifyInfos.Num() - 1);
		float ZOffset = FMath::RandRange(DA_Asset->BrushifyInfos[TargetBrushifyInfoIndex].HeightRangeMin, DA_Asset->BrushifyInfos[TargetBrushifyInfoIndex].HeightRangeMax);

		TargetBrushify->SetActorLocation(Position);
		
		// 获取Map属性
		FMapProperty* MapProperty = FindFProperty<FMapProperty>(TargetBrushify->GetClass(), "AlphaBrush");
		if (!MapProperty) return;

		// 创建Map辅助操作器
		FScriptMapHelper MapHelper(MapProperty, MapProperty->ContainerPtrToValuePtr<void>(TargetBrushify));

		// === 添加新元素 ===
		// int32 NewIndex = MapHelper.AddDefaultValue_Invalid_NeedsRehash();

		// 设置键(FName)
		FNameProperty* KeyProp = CastField<FNameProperty>(MapHelper.GetKeyProperty());
		// KeyProp->SetPropertyValue(MapHelper.GetKeyPtr(NewIndex), FName("NewKey"));

		// 设置值(UTexture2D)
		FObjectProperty* ValueProp = CastField<FObjectProperty>(MapHelper.GetValueProperty());
		// ValueProp->SetObjectPropertyValue(MapHelper.GetValuePtr(NewIndex), LoadObject<UTexture2D>(nullptr, TEXT("/Game/Textures/NewTex")));

		// === 修改现有元素 ===
		for (int32 j = 0; j < MapHelper.Num(); ++j)
		{
			// 获取当前键
			FName CurrentKey = KeyProp->GetPropertyValue(MapHelper.GetKeyPtr(j));
			auto &obj = ValueProp->GetPropertyValue(MapHelper.GetValuePtr(j));
			if (CurrentKey == "AlphaBrush")
			{
				ValueProp->SetObjectPropertyValue(MapHelper.GetValuePtr(j), DA_Asset->BrushifyInfos[TargetBrushifyInfoIndex].BrushifyTexture);
				break;// Upgrade UE5.7 error C4702: 无法访问的代码
			}
			//break;// Upgrade UE5.7 error C4702: 无法访问的代码
		}

		// 必须调用的重构函数
		MapHelper.Rehash();
		TargetBrushify->PostEditChange();
		TargetBrushify->MarkPackageDirty();
		POIArray.Add(Position);
	}

	// 地形修改完再开始石头的
	// 大块隔断石头的PCG
	AActor* BP_PCG_Level_Rock = UNeonEditorBlueprintLibrary::GetPCGActorByClassName("BP_PCG_Level_Rocks_C");
	if (!BP_PCG_Level_Rock)
	{
		return;
	}
	UPCGComponent* BP_PCG_Level_Rock_PCGComp = Cast<UPCGComponent>(BP_PCG_Level_Rock->GetComponentByClass(UPCGComponent::StaticClass()));
	if (!BP_PCG_Level_Rock_PCGComp)
	{
		return;
	}
	BP_PCG_Level_Rock_PCGComp->OnPCGGraphGeneratedExternal.AddUniqueDynamic(this, &UPCGMapGeneratorContext::HandleLevelRocksPCGGraphGenerated);
	BP_PCG_Level_Rock_PCGComp->GenerateLocal(true);
}



void UPCGMapGeneratorContext::HandleLevelTagBasePCGGraphGenerated(UPCGComponent* PCGComponent)
{
	PCGComponent->OnPCGGraphGeneratedExternal.RemoveAll(this);
	UE_LOG(LogTemp, Log, TEXT("HandleLevelTagBasePCGGraphGenerated"));

	// 生成POI的LevelInstance
	AScriptNeonAISpawnLevelActor* BP_NeonAISpawnLevelActor = Cast< AScriptNeonAISpawnLevelActor> (UNeonEditorBlueprintLibrary::GetPCGActorByClassName("BP_NeonAISpawnLevelActor_C"));
	if (!BP_NeonAISpawnLevelActor)
	{
		UE_LOG(LogTemp, Warning, TEXT("Not Found BP_NeonAISpawnLevelActor"));
		return;
	}
	BP_NeonAISpawnLevelActor->SpawnLevels();


}
void UPCGMapGeneratorContext::HandleLevelRocksPCGGraphGenerated(UPCGComponent* PCGComponent)
{
	PCGComponent->OnPCGGraphGeneratedExternal.RemoveAll(this);
	UE_LOG(LogTemp, Log, TEXT("HandleLevelRocksPCGGraphGenerated"));
}

void UPCGMapGeneratorContext::TryBeginNavigationBuild()
{

}


void UNeonEditorBlueprintLibrary::AssignSkeletalMeshToPhyscisAsset(UPhysicsAsset* PhysicsAsset, USkeletalMesh* SkeletalMesh)
{
	if (PhysicsAsset  &&  SkeletalMesh)
	{
		PhysicsAsset->PreviewSkeletalMesh = SkeletalMesh;
		SkeletalMesh->SetPhysicsAsset(PhysicsAsset);
		TArray<TObjectPtr<USkeletalBodySetup>> Setup = PhysicsAsset->SkeletalBodySetups;

		// 获取所有骨骼名称
		const FReferenceSkeleton& RefSkeleton = SkeletalMesh->GetRefSkeleton();	
		FSkeletalMeshRenderData* RenderData = SkeletalMesh->GetResourceForRendering();
		const FSkeletalMeshLODRenderData& LODData = RenderData->LODRenderData[0];
		const int32 NumOrigVertices = LODData.StaticVertexBuffers.PositionVertexBuffer.GetNumVertices();
		
		const FSkinWeightVertexBuffer* SkinWeightBuffer = LODData.GetSkinWeightVertexBuffer();		
		const uint32 VertexCount = SkinWeightBuffer->GetNumVertices();

		TArray<FSkinWeightInfo> SkinWeightInfos;
		LODData.SkinWeightVertexBuffer.GetSkinWeights(SkinWeightInfos);

		TArray<FName> UseBoneNames;

		for (const FSkelMeshRenderSection& Section : LODData.RenderSections)
		{
			for (uint32 OrigVertexIndex = Section.BaseVertexIndex; OrigVertexIndex < Section.BaseVertexIndex + Section.NumVertices; ++OrigVertexIndex)
			{
				const FSkinWeightInfo& SkinWeightInfo = SkinWeightInfos[OrigVertexIndex];
				for (int32 InfluenceIdx = 0; InfluenceIdx < 4; ++InfluenceIdx)
				{
					if (SkinWeightInfo.InfluenceWeights[InfluenceIdx] > 0)
					{
						int32 BoneIndex = SkinWeightInfo.InfluenceBones[InfluenceIdx];
						int32 ActualBone = Section.BoneMap[BoneIndex];
						FName BoneName = RefSkeleton.GetBoneName(ActualBone);
						if (!UseBoneNames.Contains(BoneName))
							UseBoneNames.Add(BoneName);
					}
				}
			}
		}		

		for (int32 SetupIndex = Setup.Num() - 1; SetupIndex > -1; SetupIndex--)
		{
			TObjectPtr<USkeletalBodySetup> SetupObject =  Setup[SetupIndex];
			if (SetupObject)
			{
				
				FName Bodyname = SetupObject->BoneName;
				
				bool FindBone = false;
				for (int32 Boneindex = 0; Boneindex < UseBoneNames.Num(); ++Boneindex)
				{
					if (Bodyname == UseBoneNames[Boneindex])
					{
						FindBone = true;
						break;
					}
				}

				if (!FindBone)
				{

					TArray<int32> Constraints;
					PhysicsAsset->BodyFindConstraints(SetupIndex, Constraints);

					while (Constraints.Num() > 0)
					{
						
						PhysicsAsset->ConstraintSetup.RemoveAt(Constraints[0]);
						PhysicsAsset->BodyFindConstraints(SetupIndex, Constraints);
					}

					//Setup.Remove(Setup[SetupIndex]);
					PhysicsAsset->SkeletalBodySetups.RemoveAt(SetupIndex);
					PhysicsAsset->UpdateBodySetupIndexMap();
					// Update body indices.
					PhysicsAsset->UpdateBoundsBodiesArray();				
					
					//UE_LOG(LogTemp, Log, TEXT("Bodies  %s "), 
					//*Bodyname.ToString());
				}				
				
			}
		}
		
	}
}

void UPCGMapGeneratorContextV2::GenerateMapAssets()
{
	FString FilePath = HeightMapPath;
	// ==== 
	UObject* DestAsset = UNeonEditorBlueprintLibrary::CopyMap(PCGBaseMap, GeneratedRoot);
	FString LevelPackageName = DestAsset->GetPackage()->GetPathName();
	bool bLoadAsTemplate = false;
	bool bShowProgress = true;
	FEditorFileUtils::LoadMap(LevelPackageName, bLoadAsTemplate, bShowProgress);

	// UPCGMapGeneratorContextV2::GetContext()->LoadMap(LevelPackageName);
	float LandsapceTimer = 5.0;
	float SaveTimer = 3.0;
	float CurWaitedTime = 0;
	CurWaitedTime += LandsapceTimer;
	GEditor->GetTimerManager()->SetTimer(
		TimerHandler1,
		FTimerDelegate::CreateLambda
		(
			[FilePath]()
			{
				UPCGMapGeneratorContextV2::GetContext()->GenerateLandScapeData(FilePath);////
			}
		),
		CurWaitedTime,
		false
	);
	
	CurWaitedTime += LandsapceTimer;
	GEditor->GetTimerManager()->SetTimer(
		TimerHandler2,
		FTimerDelegate::CreateLambda
		(
			[FilePath]()
			{
				UPCGMapGeneratorContextV2::GetContext()->GenerateLandScapeMaterialData();////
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
				UPCGMapGeneratorContextV2::GetContext()->RunPCGLevelTagBase();//xxxx
			}
		),
		CurWaitedTime,
		false
	);

}

void UPCGMapGeneratorContextV2::SetM4Material()
{
	UWorld* World = GEditor->GetEditorWorldContext().World();
	UE_LOG(LogTemp, Log, TEXT("LandscapeGeneratorContext: SetM4Material: %s"), *World->GetMapName());


	//  BP_M4 选Nanite
	// BP_M4 设置LandscapeActor
	// LandScape Actor 设置 材质
	// Landscape Editor mode 选 Paint， auto fill layer；
	// 创建layer
	// 设置权重
}


void UPCGMapGeneratorContextV2::RunPCGLevelTagBase()
{
	UWorld* World = GEditor->GetEditorWorldContext().World();
	UE_LOG(LogTemp, Log, TEXT("LandscapeGeneratorContext:RunPCGLevelTagBase: %s"),  *World->GetMapName());

	APCGGeneratorManager* PCGGeneratorManager = Cast< APCGGeneratorManager>(UNeonEditorBlueprintLibrary::GetPCGActorByClassName("BP_PCGGeneratorManager_C"));
	if (!PCGGeneratorManager)
	{
		UE_LOG(LogTemp, Log, TEXT("LandscapeGeneratorContext:RunPCGLevelTagBase: Error not found manager"));
		return;
	}

	UPCGComponent* BP_PCG_Level_TagBase_PCGComp = Cast<UPCGComponent>(PCGGeneratorManager->PCG_TagBase->GetComponentByClass(UPCGComponent::StaticClass()));
	if (!BP_PCG_Level_TagBase_PCGComp)
	{
		return;
	}
	BP_PCG_Level_TagBase_PCGComp->OnPCGGraphGeneratedExternal.AddUniqueDynamic(this, &UPCGMapGeneratorContextV2::HandleLevelTagBasePCGGraphGenerated);
	BP_PCG_Level_TagBase_PCGComp->GenerateLocal(true);

}

void UPCGMapGeneratorContextV2::HandleLevelTagBasePCGGraphGenerated(UPCGComponent* PCGComponent)
{
	PCGComponent->OnPCGGraphGeneratedExternal.RemoveAll(this);
	UE_LOG(LogTemp, Log, TEXT("UPCGMapGeneratorContextV2 HandleLevelTagBasePCGGraphGenerated"));
	// SaveMap();

	APCGGeneratorManager* PCGGeneratorManager = Cast< APCGGeneratorManager>(UNeonEditorBlueprintLibrary::GetPCGActorByClassName("BP_PCGGeneratorManager_C"));
	if (!PCGGeneratorManager)
	{
		UE_LOG(LogTemp, Log, TEXT("LandscapeGeneratorContext:RunPCGLevelTagBase: Error not found manager"));
		return;
	}
	AScriptNeonAISpawnLevelActor* BP_NeonAISpawnLevelActor = Cast< AScriptNeonAISpawnLevelActor>(PCGGeneratorManager->PCG_LevelInstanceSpawner);
	if (!BP_NeonAISpawnLevelActor)
	{
		UE_LOG(LogTemp, Warning, TEXT("Not Found BP_NeonAISpawnLevelActor"));
		return;
	}
	BP_NeonAISpawnLevelActor->SpawnLevels();
	UWorld* World = GEditor->GetEditorWorldContext().World();

	ALandscape* TargetLandScape = nullptr;
	for (TActorIterator<ALandscape> Itr(World); Itr; ++Itr)
	{
		TargetLandScape = *Itr;
		break;
	}
	TArray<ALandscapeProxy*> EditingProxies;
	EditingProxies.Add(TargetLandScape);

	if (ULandscapeSubsystem* LandscapeSubsystem = World->GetSubsystem<ULandscapeSubsystem>())
	{
		LandscapeSubsystem->BuildNanite(UE::Landscape::EBuildFlags::WriteFinalLog | UE::Landscape::EBuildFlags::ForceRebuild, MakeArrayView(EditingProxies));
	}

}

void UPCGMapGeneratorContextV2::GenerateLandScapeMaterialData()
{
	UWorld* World = GEditor->GetEditorWorldContext().World();
	UE_LOG(LogTemp, Log, TEXT("LandscapeGeneratorContext: GenerateLandScapeMaterialData"));
	
	APCGGeneratorManager* PCGGeneratorManager = Cast< APCGGeneratorManager>(UNeonEditorBlueprintLibrary::GetPCGActorByClassName("BP_PCGGeneratorManager_C"));
	if (!PCGGeneratorManager)
	{
		UE_LOG(LogTemp, Log, TEXT("LandscapeGeneratorContext:GenerateLandScapeMaterialData: Error not found manager"));
		return;
	}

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
		UE_LOG(LogTemp, Error, TEXT("LandscapeGeneratorContext:GenerateLandScapeMaterialData: TargetLandScape is null pointer"));
		return;
	}
	TargetLandScape->Modify();
	// TargetLandScape->bEnableNanite = true;
	FBoolProperty* BoolProp = FindFProperty<FBoolProperty>(TargetLandScape->GetClass(), "bEnableNanite");
	if (BoolProp) {
		BoolProp->SetPropertyValue_InContainer(TargetLandScape, true); // 修改为100
	}

	TargetLandScape->PostEditChange();

	TArray<ALandscapeProxy*> EditingProxies;
	EditingProxies.Add(TargetLandScape);
	
	if (ULandscapeSubsystem* LandscapeSubsystem = World->GetSubsystem<ULandscapeSubsystem>())
	{
		LandscapeSubsystem->BuildNanite(UE::Landscape::EBuildFlags::WriteFinalLog | UE::Landscape::EBuildFlags::ForceRebuild, MakeArrayView(EditingProxies));
	}

	FObjectProperty* ObjProp = FindFProperty<FObjectProperty>(PCGGeneratorManager->BP_M4Material->GetClass(), "Landscape Actor");
	if (ObjProp) {
		ObjProp->SetObjectPropertyValue_InContainer(PCGGeneratorManager->BP_M4Material, TargetLandScape);
	}
	
	// 设置M4
	UFunction* Function = PCGGeneratorManager->BP_M4Material->FindFunction(FName("Apply Landscape Preset"));
	if (Function) {
		PCGGeneratorManager->BP_M4Material->ProcessEvent(Function, nullptr);
	}
}

void UPCGMapGeneratorContextV2::GenerateLandScapeData(const FString& HeightmapFilePath)
{
	UWorld* World = GEditor->GetEditorWorldContext().World();
	UE_LOG(LogTemp, Log, TEXT("LandscapeGeneratorContext: GenerateLandscape: %s MapName: %s"), *HeightmapFilePath, *World->GetMapName());

	APCGGeneratorManager* PCGGeneratorManager = Cast< APCGGeneratorManager>(UNeonEditorBlueprintLibrary::GetPCGActorByClassName("BP_PCGGeneratorManager_C"));
	if (!PCGGeneratorManager)
	{
		UE_LOG(LogTemp, Log, TEXT("LandscapeGeneratorContext:RunPCGLevelTagBase: Error not found manager"));
		return;
	}

	// 用自带的地形工具来操作地形
	GLevelEditorModeTools().ActivateMode(FName(TEXT("EM_Landscape")));
	FEdModeLandscape* LandscapeEdMode = (FEdModeLandscape*)GLevelEditorModeTools().GetActiveMode(FName(TEXT("EM_Landscape")));
	LandscapeEdMode->NewLandscapePreviewMode = ENewLandscapePreviewMode::ImportLandscape;

	TSharedPtr<class FLandscapeEditorDetailCustomization_NewLandscape> Customization_NewLandscape = MakeShareable(new FLandscapeEditorDetailCustomization_NewLandscape);

	// 设置高度图
	LandscapeEdMode->UISettings->ImportLandscape_HeightmapFilename = HeightmapFilePath;
	LandscapeEdMode->UISettings->ImportExportMode = ELandscapeImportExportMode::LoadedOnly;
	LandscapeEdMode->UISettings->RefreshImportLayersList(false);
	LandscapeEdMode->UISettings->OnImportHeightmapFilenameChanged();

	// 要走M4的材质，先跳过
	LandscapeEdMode->UISettings->NewLandscape_Material = PCGGeneratorManager->LandScapeMat;
	LandscapeEdMode->UISettings->RefreshImportLayersList(false);

	// 设置Layer
	for (FLandscapeImportLayer& LandscapeImportLayer : LandscapeEdMode->UISettings->NewLandscape_Layers)
	{
		if (PCGGeneratorManager->LandcapeMaterialLayerInfos.Contains(LandscapeImportLayer.LayerName))
		{
			LandscapeImportLayer.LayerInfo = PCGGeneratorManager->LandcapeMaterialLayerInfos[LandscapeImportLayer.LayerName];
			if (LandscapeImportLayer.LayerName.IsEqual("Auto"))
			{
				LandscapeImportLayer.SourceFilePath = "C:/Users/Admin/Perforce//Tools/pcg_tool/houdini/heightmap/hou_heightmap_16fix.png";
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
}

void UPCGMapGeneratorContextV2::SaveMap()
{
	UWorld* World = GEditor->GetEditorWorldContext().World();
	UE_LOG(LogTemp, Log, TEXT("UPCGMapGeneratorContextV2: SaveMap: %s"), *World->GetMapName());
	FEditorFileUtils::SaveDirtyPackages(false, true, true, false, false, false);
}

void UPCGMapGeneratorContextV2::LoadMap(const FString& LevelPackageName)
{
	bool bLoadAsTemplate = false;
	bool bShowProgress = false;
	FEditorFileUtils::LoadMap(LevelPackageName, bLoadAsTemplate, bShowProgress);
	UE_LOG(LogTemp, Log, TEXT("UPCGMapGeneratorContextV2: LoadMap: %s"), *LevelPackageName);
}

void UPCGMapGeneratorContextV2::Clear()
{
	GEditor->GetTimerManager()->ClearTimer(TimerHandler1);
	GEditor->GetTimerManager()->ClearTimer(TimerHandler2);
	GEditor->GetTimerManager()->ClearTimer(TimerHandler3);
	GEditor->GetTimerManager()->ClearTimer(TimerHandler4);
}

void UNeonEditorBlueprintLibrary::GeneratePCGMapFromHeighMap()
{
	UPCGMapGeneratorContextV2::GetContext()->GenerateMapAssets();
	// UPCGMapGeneratorContextV2::GetContext()->BeginGenerateMapData();
}

void UNeonEditorBlueprintLibrary::CancelGeneratePCGMapFromHeighMap()
{
	UPCGMapGeneratorContextV2::GetContext()->Clear();
}

static void DuplicateObjectsOverwrite(const TArray<UObject*>& SelectedObjects, const FString& DesiredName, const FString& DestinationPath, bool bOpenDialog, TArray<UObject*>* OutNewObjects)
{
	if (SelectedObjects.Num() < 1)
	{
		return;
	}

	//FMoveDialogInfo MoveDialogInfo;
	//MoveDialogInfo.bOkToAll = !bOpenDialog;
	//// The default value for save packages is true if SCC is enabled because the user can use SCC to revert a change
	//MoveDialogInfo.bSavePackages = ISourceControlModule::Get().IsEnabled();

	bool bSawSuccessfulDuplicate = false;
	TSet<UPackage*> PackagesUserRefusedToFullyLoad;
	TArray<UPackage*> OutermostPackagesToSave;

	// If any objects are cooked, show just one dialog now so user is not flooded with a large number of dialogs
	for (UObject* Object : SelectedObjects)
	{
		if (Object && Object->RootPackageHasAnyFlags(PKG_FilterEditorOnly))
		{
			FMessageDialog::Open(EAppMsgType::Ok, FText::Format(NSLOCTEXT("UnrealEd", "CannotDuplicateCooked", "Cannot duplicate object: '{0}'\nPackage is cooked or missing editor data"), FText::FromString(Object->GetName())));
			return;
		}
	}

	for (int32 ObjectIndex = 0; ObjectIndex < SelectedObjects.Num(); ++ObjectIndex)
	{
		UObject* Object = SelectedObjects[ObjectIndex];
		if (!Object)
		{
			continue;
		}

		//if (!GetMoveDialogInfo(NSLOCTEXT("UnrealEd", "DuplicateObjects", "Copy Objects"), Object, /*bUniqueDefaultName=*/true, SourcePath, DestinationPath, MoveDialogInfo))
		//{
		//	// The user aborted the operation
		//	return;
		//}


		FString GroupName = TEXT("");
		FString ObjectName = DesiredName.IsEmpty() ? Object->GetName() : DesiredName;
		FString PackageName = DestinationPath + "/" + ObjectName;

		FAssetToolsModule& AssetToolsModule = FModuleManager::LoadModuleChecked<FAssetToolsModule>("AssetTools");
		AssetToolsModule.Get().CreateUniqueAssetName(*PackageName, TEXT(""), PackageName, ObjectName);

		ObjectTools::FPackageGroupName PGN;
		PGN.PackageName = PackageName;
		PGN.GroupName = GroupName;
		PGN.ObjectName = ObjectName;

		UObject* NewObject = ObjectTools::DuplicateSingleObject(Object, PGN, PackagesUserRefusedToFullyLoad, bOpenDialog);
		if (NewObject != NULL)
		{
			if (OutNewObjects != NULL)
			{
				OutNewObjects->Add(NewObject);
			}

			OutermostPackagesToSave.Add(NewObject->GetOutermost());
			bSawSuccessfulDuplicate = true;
		}
	}

	// Update the browser if something was actually moved.
	if (bSawSuccessfulDuplicate)
	{
		bool bUpdateSCC = true;
		const bool bCheckDirty = false;
		const bool bPromptToSave = false;
		FEditorFileUtils::PromptForCheckoutAndSave(OutermostPackagesToSave, bCheckDirty, bPromptToSave);

		if (bUpdateSCC)
		{
			ISourceControlModule::Get().GetProvider().Execute(ISourceControlOperation::Create<FUpdateStatus>(), OutermostPackagesToSave);
		}
	}
}

// 新增：在本文件内实现不弹窗、可自定义命名的复制逻辑；若目标包已有同名资源则先强制删除（包括引用）再复制。
// Helper 函数：DuplicateObjectsNoDialog
static bool DuplicateObjectsNoDialog(UObject* AssetsToCopy, const FString& DestinationPackagePath, const FString& NewName, UObject*& OutDestAsset)
{
	if (!IsValid(AssetsToCopy))
	{
		return false;
	}

	// 目标 package 名称，例如: "/Game/MyFolder/MyMap"
	const FString DesiredName = NewName.IsEmpty() ? AssetsToCopy->GetName() : NewName;
	const FString DestinationPackageName = DestinationPackagePath + TEXT("/") + DesiredName;

	// 查找目标 package 是否已存在资源（通过 AssetRegistry 查询）
	FAssetRegistryModule& AssetRegistryModule = FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry");
	TArray<FAssetData> FoundAssets;
	AssetRegistryModule.Get().GetAssetsByPackageName(FName(*DestinationPackageName), FoundAssets);

	if (FoundAssets.Num() > 0)
	{
		// 把 AssetData 转成已加载的 UObject 列表，以便删除
		TArray<UObject*> LoadedAssets;
		for (const FAssetData& AD : FoundAssets)
		{
			UObject* Obj = AD.GetAsset();
			if (Obj)
			{
				LoadedAssets.Add(Obj);
			}
		}

		if (LoadedAssets.Num() > 0)
		{
			// 强制删除（不弹窗）
			const bool bShowConfirmation = false;
			int32 NumDeleted = ObjectTools::ForceDeleteObjects(LoadedAssets, bShowConfirmation);
			if (NumDeleted != LoadedAssets.Num())
			{
				UE_LOG(LogTemp, Warning, TEXT("DuplicateObjectsNoDialog: 无法删除目标路径下的全部资源: %s (期望 %d, 实际删除 %d)"), *DestinationPackageName, LoadedAssets.Num(), NumDeleted);
				return false;
			}
		}
	}

	//// 执行复制（使用引擎 ObjectTools 的复制 API，不弹窗）
	TArray<UObject*> OldObjects;
	TArray<UObject*> NewObjects;

	OldObjects.Add(AssetsToCopy);

	DuplicateObjectsOverwrite(OldObjects, DesiredName, DestinationPackagePath, false, &NewObjects);

	
	if (NewObjects.IsEmpty())
	{
		UE_LOG(LogTemp, Warning, TEXT("DuplicateObjectsNoDialog: 复制失败。源: %s -> 目标包: %s"), *AssetsToCopy->GetName(), *DestinationPackagePath);
		return false;
	}

	OutDestAsset = NewObjects[0];

	//FAssetToolsModule& AssetToolsModule = FModuleManager::LoadModuleChecked<FAssetToolsModule>("AssetTools");
	//TArray<FAssetRenameData> RenameData;

	//// 创建重命名数据：旧对象，新包路径，新名称
	//RenameData.Add(FAssetRenameData(OutDestAsset, DestinationPackagePath, DesiredName));

	//// 3. 执行重命名
	//AssetToolsModule.Get().RenameAssets(RenameData);

	//ObjectTools::RenameObjects(NewObjects, true, TEXT(""), DestinationPackagePath, false);

	// 保存目标包（提示/检出均由 PromptForCheckoutAndSave 控制，这里不弹窗）
	TArray<UPackage*> OutermostPackagesToSave;
	OutermostPackagesToSave.Add(OutDestAsset->GetOutermost());
	const bool bCheckDirty = false;
	const bool bPromptToSave = false;
	FEditorFileUtils::PromptForCheckoutAndSave(OutermostPackagesToSave, bCheckDirty, bPromptToSave);

	// 复制完成
	return true;
}

UObject* UNeonEditorBlueprintLibrary::CopyMap(const FString& From, const FString& To, const FString& NewName)
{
	// From: "/Script/Engine.World'/NeonBaseGame/PCG/Tools/PCG_Landscape_Base.PCG_Landscape_Base'";
	// To : "/NeonBaseGame/PCG/Tools/GenerateMaps";

	TArray<UObject*> AssetsToCopy;
	FAssetToolsModule& AssetToolsModule = FModuleManager::LoadModuleChecked<FAssetToolsModule>("AssetTools");

	FString ObjectClassName;
	FString ObjectPath;
	FString PackageName;

	bool bPathCheck = false;
	if (FPackageName::ParseExportTextPath(From, &ObjectClassName, &ObjectPath))
	{
		if (UClass* ObjectClass = UClass::TryFindTypeSlow<UClass>(ObjectClassName, EFindFirstObjectOptions::ExactClass))
		{
			PackageName = FPackageName::ObjectPathToPackageName(ObjectPath);
			if (FPackageName::IsValidLongPackageName(PackageName))
			{
				bPathCheck = true;
			}
		}
	}
	if (!bPathCheck) return nullptr;
	FLinkerInstancingContext InstancingContext({ ULevel::LoadAllExternalObjectsTag });
	UObject* ObjectToCopy = LoadObject<UObject>(nullptr, *ObjectPath, nullptr, LOAD_None, nullptr, &InstancingContext);
	AssetsToCopy.Add(ObjectToCopy);
	TArray<UObject*> NewObjects;

	UObject* DestAsset = nullptr;
	if (!DuplicateObjectsNoDialog(ObjectToCopy, To, NewName, DestAsset))
	{
		return nullptr;
	}
	//ObjectTools::DuplicateObjectsOverwrite(AssetsToCopy, NewName, To, /*bOpenDialog=*/false, &NewObjects);
	//if (NewObjects.IsEmpty())
	//{
	//	return nullptr;
	//}
	//UObject* DestAsset = NewObjects[0];
	//UObject* SourceAsset = AssetsToCopy[0];

	//TArray<UPackage*> OutermostPackagesToSave;
	//OutermostPackagesToSave.Add(DestAsset->GetOutermost());

	//const bool bCheckDirty = false;
	//const bool bPromptToSave = false;
	//FEditorFileUtils::PromptForCheckoutAndSave(OutermostPackagesToSave, bCheckDirty, bPromptToSave);


	SourceControlHelpers::CopyPackage(DestAsset->GetOutermost(), ObjectToCopy->GetOutermost());

	return DestAsset;
}

void UNeonEditorBlueprintLibrary::GeneratePCGMapFromHoudini()
{
	UPCGMapGeneratorContextHoudini::GetContext()->GenerateMapAssets();
}

APCGGeneratorManager* UPCGMapGeneratorContextHoudini::GetPCGGeneratorManager()
{
	APCGGeneratorManager* PCGGeneratorManager = Cast< APCGGeneratorManager>(UNeonEditorBlueprintLibrary::GetPCGActorByClassName("BP_PCGGeneratorManager_C"));
	return PCGGeneratorManager;
}

void UPCGMapGeneratorContextHoudini::GenerateMapAssets()
{
	UObject* DestAsset = UNeonEditorBlueprintLibrary::CopyMap(PCGBaseMap, GeneratedRoot);
	FString LevelPackageName = DestAsset->GetPackage()->GetPathName();
	bool bLoadAsTemplate = false;
	bool bShowProgress = true;
	FEditorFileUtils::LoadMap(LevelPackageName, bLoadAsTemplate, bShowProgress);

	float LandsapceTimer = 5.0;
	float SaveTimer = 3.0;
	float CurWaitedTime = 0;
	CurWaitedTime += LandsapceTimer;

	GEditor->GetTimerManager()->SetTimer(
		TimerHandler1,
		FTimerDelegate::CreateLambda
		(
			[]()
			{
				UPCGMapGeneratorContextHoudini::GetContext()->RunHoudiniLandscape();
			}
		),
		CurWaitedTime,
		false
	);
}

void UPCGMapGeneratorContextHoudini::RunHoudiniLandscape()
{

	UE_LOG(LogTemp, Log, TEXT("UPCGMapGeneratorContextHoudini RunHoudiniLandscape"));
	APCGGeneratorManager* PCGGeneratorManager = GetPCGGeneratorManager();
	UHoudiniPublicAPI* const HoudiniAPI = UHoudiniPublicAPIBlueprintLib::GetAPI();
	AHoudiniAssetActor* BP_HoudiniAsset = Cast< AHoudiniAssetActor>(PCGGeneratorManager->BP_HoudiniAsset);
	UHoudiniAssetComponent* HoudiniAssetComponent = BP_HoudiniAsset->GetHoudiniAssetComponent();

	// add callback
	HoudiniAssetComponent->GetCookable()->GetOnPreInstantiationDelegate().AddUObject(this, &UPCGMapGeneratorContextHoudini::OnPreInstantiationDelegate);
	HoudiniAssetComponent->GetCookable()->GetOnPreCookDelegate().AddUObject(this, &UPCGMapGeneratorContextHoudini::OnPreCookDelegate);
	HoudiniAssetComponent->GetCookable()->GetOnPostCookDelegate().AddUObject(this, &UPCGMapGeneratorContextHoudini::OnPostCookDelegate);
	HoudiniAssetComponent->GetCookable()->GetOnPreOutputProcessingDelegate().AddUObject(this, &UPCGMapGeneratorContextHoudini::OnPreOutputProcessingDelegate);
	HoudiniAssetComponent->GetCookable()->GetOnPostOutputProcessingDelegate().AddUObject(this, &UPCGMapGeneratorContextHoudini::OnPostOutputProcessingDelegate);
	// HoudiniAssetComponent->GetCookable()->GetOnAssetStateChangeDelegate().AddUObject(this, &UPCGMapGeneratorContextHoudini::OnAssetStateChangeDelegate);

	// random seed
	int RandomNum = FMath::RandRange(0, 1000);
	UHoudiniParameter* Param = HoudiniAssetComponent->FindParameterByName("global_seed");
	if (Param)
	{
		const EHoudiniParameterType ParamType = Param->GetParameterType();
		bool bDidChangeValue = false;
		if (ParamType == EHoudiniParameterType::Int)
		{
			UHoudiniParameterInt* IntParam = Cast<UHoudiniParameterInt>(Param);
			IntParam->SetValueAt(RandomNum, 0);
		}
		Param->MarkChanged(true);
	}
	GlobalSeed = RandomNum;
	HoudiniAssetComponent->MarkAsNeedRebuild();
	// 
}

void UPCGMapGeneratorContextHoudini::RunLevelInstance()
{
	UE_LOG(LogTemp, Log, TEXT("UPCGMapGeneratorContextHoudini RunLevelInstance"));
	// SaveMap();

	APCGGeneratorManager* PCGGeneratorManager = Cast< APCGGeneratorManager>(UNeonEditorBlueprintLibrary::GetPCGActorByClassName("BP_PCGGeneratorManager_C"));
	if (!PCGGeneratorManager)
	{
		UE_LOG(LogTemp, Log, TEXT("UPCGMapGeneratorContextHoudini:RunLevelInstance: Error not found manager"));
		return;
	}
	AScriptNeonAISpawnLevelActor* BP_NeonAISpawnLevelActor = Cast< AScriptNeonAISpawnLevelActor>(PCGGeneratorManager->PCG_LevelInstanceSpawner);
	if (!BP_NeonAISpawnLevelActor)
	{
		UE_LOG(LogTemp, Warning, TEXT("Not Found BP_NeonAISpawnLevelActor"));
		return;
	}
	BP_NeonAISpawnLevelActor->SpawnLevels();
}
//
void UPCGMapGeneratorContextHoudini::OnPreInstantiationDelegate_Implementation(UHoudiniCookable* HoudiniCookable)
{
	UE_LOG(LogTemp, Warning, TEXT("PCGMapGeneratorContextHoudini::OnPreInstantiationDelegate_Implementation"));
	HoudiniCookable->GetOnPreInstantiationDelegate().RemoveAll(this);
}

void UPCGMapGeneratorContextHoudini::OnPreCookDelegate_Implementation(UHoudiniCookable* HoudiniCookable)
{
	UE_LOG(LogTemp, Warning, TEXT("PCGMapGeneratorContextHoudini::OnPreCookDelegate_Implementation"));
	HoudiniCookable->GetOnPreCookDelegate().RemoveAll(this);
}
void UPCGMapGeneratorContextHoudini::OnPostCookDelegate_Implementation(UHoudiniCookable* HoudiniCookable, bool bInSuccess)
{
	UE_LOG(LogTemp, Warning, TEXT("PCGMapGeneratorContextHoudini::OnPostCookDelegate_Implementation"));
	HoudiniCookable->GetOnPostCookDelegate().RemoveAll(this);
}


void UPCGMapGeneratorContextHoudini::OnPreOutputProcessingDelegate_Implementation(UHoudiniCookable* HoudiniCookable, bool bInSuccess)
{
	UE_LOG(LogTemp, Warning, TEXT("PCGMapGeneratorContextHoudini::OnPreOutputProcessingDelegate_Implementation"));
	HoudiniCookable->GetOnPreOutputProcessingDelegate().RemoveAll(this);
}

void UPCGMapGeneratorContextHoudini::OnPostOutputProcessingDelegate_Implementation(UHoudiniCookable* HoudiniCookable, bool bInSuccess)
{
	UE_LOG(LogTemp, Warning, TEXT("PCGMapGeneratorContextHoudini::OnPostOutputProcessingDelegate_Implementation"));
	HoudiniCookable->GetOnPostOutputProcessingDelegate().RemoveAll(this);
	// 这里是已经Cook、并且处理好Output的回调
	// 这里开始Bake
	FHoudiniBakeSettings BakeSettings;
	EHoudiniEngineBakeOption BakeOption;
	bool bRemoveOutputAfterBake;

	BakeSettings.SetFromCookable(HoudiniCookable);
	BakeOption = HoudiniCookable->GetBakingData()->HoudiniEngineBakeOption;
	bRemoveOutputAfterBake = true;
	HoudiniCookable->GetBakingData()->GetOnPostBakeDelegate().AddUObject(this, &UPCGMapGeneratorContextHoudini::OnPostBake);
		FHoudiniEngineBakeUtils::BakeCookable(
			HoudiniCookable,
			BakeSettings,
			BakeOption,
			bRemoveOutputAfterBake);
	
}

void UPCGMapGeneratorContextHoudini::OnPostBake_Implementation(UHoudiniCookable* HoudiniCookable, bool bInSuccess)
{
	UE_LOG(LogTemp, Warning, TEXT("PCGMapGeneratorContextHoudini::OnPostBake_Implementation"));
	HoudiniCookable->GetBakingData()->GetOnPostBakeDelegate().RemoveAll(this);
	APCGGeneratorManager* PCGGeneratorManager = UPCGMapGeneratorContextHoudini::GetContext()->GetPCGGeneratorManager();
	AScriptNeonAISpawnLevelActor* BP_NeonAISpawnLevelActor = Cast< AScriptNeonAISpawnLevelActor>(PCGGeneratorManager->PCG_LevelInstanceSpawner);
	BP_NeonAISpawnLevelActor->SetGlobalSeed(GlobalSeed);
	GEditor->GetTimerManager()->SetTimer(
		SpawnPCGLevelInstnaceTimerHandler,
		FTimerDelegate::CreateLambda
		(
			[]()
			{
				APCGGeneratorManager* PCGGeneratorManager = UPCGMapGeneratorContextHoudini::GetContext()->GetPCGGeneratorManager();
				AScriptNeonAISpawnLevelActor* BP_NeonAISpawnLevelActor = Cast< AScriptNeonAISpawnLevelActor>(PCGGeneratorManager->PCG_LevelInstanceSpawner);
				if (!BP_NeonAISpawnLevelActor)
				{
					UE_LOG(LogTemp, Warning, TEXT("Not Found BP_NeonAISpawnLevelActor"));
					return;
				}
				BP_NeonAISpawnLevelActor->SpawnLevels();
			}
		),
		5.0,
		false
	);

	GEditor->GetTimerManager()->SetTimer(
		SpawnPCGLevelInstnaceSecondTimerHandler,
		FTimerDelegate::CreateLambda
		(
			[]()
			{
				APCGGeneratorManager* PCGGeneratorManager = UPCGMapGeneratorContextHoudini::GetContext()->GetPCGGeneratorManager();
				AScriptNeonAISpawnLevelActor* BP_NeonAISpawnLevelActor = Cast< AScriptNeonAISpawnLevelActor>(PCGGeneratorManager->PCG_LevelInstanceSpawner);
				if (!BP_NeonAISpawnLevelActor)
				{
					UE_LOG(LogTemp, Warning, TEXT("Not Found BP_NeonAISpawnLevelActor"));
					return;
				}
				BP_NeonAISpawnLevelActor->SpawnSecondLevels();
			}
		),
		10.0,
		false
	);

	GEditor->GetTimerManager()->SetTimer(
		TimerHandler2,
		FTimerDelegate::CreateLambda
		(
			[]()
			{
				UPCGMapGeneratorContextHoudini::GetContext()->GenerateBlocking();////
			}
		),
		25.0,
		false
	);


}

void UPCGMapGeneratorContextHoudini::GenerateBlocking()
{
	UE_LOG(LogTemp, Warning, TEXT("UPCGMapGeneratorContextHoudini::GenerateBlocking"));
	APCGGeneratorManager* PCGGeneratorManager = UPCGMapGeneratorContextHoudini::GetContext()->GetPCGGeneratorManager();

	// 设置MaskID
	PCGGeneratorManager->PCG_Blocking->Modify();
	// TargetLandScape->bEnableNanite = true;
	FIntProperty* IntProp = FindFProperty<FIntProperty>(PCGGeneratorManager->PCG_Blocking->GetClass(), "MaskId");
	if (IntProp) {
		IntProp->SetPropertyValue_InContainer(PCGGeneratorManager->PCG_Blocking, GlobalSeed % 10); // 修改为100
	}

	PCGGeneratorManager->PCG_Blocking->PostEditChange();

	UPCGComponent* PCGComp = Cast<UPCGComponent>(PCGGeneratorManager->PCG_Blocking->GetComponentByClass(UPCGComponent::StaticClass()));
	PCGComp->OnPCGGraphGeneratedExternal.AddUniqueDynamic(this, &UPCGMapGeneratorContextHoudini::OnBlockingPCGGraphGenerated);
	PCGComp->GenerateLocal(true);
}
void UPCGMapGeneratorContextHoudini::OnBlockingPCGGraphGenerated(UPCGComponent* PCGComponent)
{
	UE_LOG(LogTemp, Warning, TEXT("UPCGMapGeneratorContextHoudini::OnBlockingPCGGraphGenerated"));
	PCGComponent->OnPCGGraphGeneratedExternal.RemoveAll(this);

	GEditor->GetTimerManager()->SetTimer(
		TimerHandler2,
		FTimerDelegate::CreateLambda
		(
			[]()
			{
				APCGGeneratorManager* PCGGeneratorManager = UPCGMapGeneratorContextHoudini::GetContext()->GetPCGGeneratorManager();		
				UPCGComponent* PCGComp = Cast<UPCGComponent>(PCGGeneratorManager->PCG_Blocking->GetComponentByClass(UPCGComponent::StaticClass()));
				PCGComp->Modify();
				PCGComp->bRegenerateInEditor = false;
				PCGComp->PostEditChange();
				
				UWorld* World = GEditor->GetEditorWorldContext().World();
				UE_LOG(LogTemp, Log, TEXT("UPCGMapGeneratorContextHoudini: SaveMap: %s"), *World->GetMapName());
				FEditorFileUtils::SaveDirtyPackages(false, true, true, false, false, false);

				UNeonEditorBlueprintLibrary::StartBuildWorldPartitionPaths();
			}
		),
		5.0,
		false
	);
}
void UPCGMapGeneratorContextHoudini::OnAssetStateChangeDelegate_Implementation(UHoudiniCookable* HoudiniCookable, const EHoudiniAssetState InFromState, const EHoudiniAssetState InToState)
{
	UE_LOG(LogTemp, Warning, TEXT("PCGMapGeneratorContextHoudini::OnAssetStateChangeDelegate_Implementation"));
}

FTimerHandle UNeonEditorBlueprintLibrary::K2_SetEditorTimerByName(UObject* Object, FName FunctionFName, float Time, bool bLooping, bool bMaxOncePerFrame, float InitialStartDelay, float InitialStartDelayVariance)
{
	// END HAZE FIX

	if (Object)
	{
		UFunction* const Func = Object->FindFunction(FunctionFName);
		if (Func && (Func->ParmsSize > 0))
		{
			// User passed in a valid function, but one that takes parameters
			// FTimerDynamicDelegate expects zero parameters and will choke on execution if it tries
			// to execute a mismatched function
			UE_LOG(LogBlueprintUserMessages, Warning, TEXT("SetTimer passed a function (%s) that expects parameters."), *FunctionFName.ToString());
			return FTimerHandle();
		}
	}

	FTimerDynamicDelegate Delegate;
	Delegate.BindUFunction(Object, FunctionFName);

	FTimerHandle Handle;
	if (Delegate.IsBound())
	{
		// const UWorld* const World = GEngine->GetWorldFromContextObject(Delegate.GetUObject(), EGetWorldErrorMode::LogAndReturnNull);
		
		InitialStartDelay += FMath::RandRange(-InitialStartDelayVariance, InitialStartDelayVariance);
		if (Time <= 0.f || (Time + InitialStartDelay) < 0.f)
		{
			FString ObjectName = GetNameSafe(Delegate.GetUObject());
			FString FunctionName = Delegate.GetFunctionName().ToString();
			FFrame::KismetExecutionMessage(*FString::Printf(TEXT("%s %s SetTimer passed a negative or zero time. The associated timer may fail to be created/fire! If using InitialStartDelayVariance, be sure it is smaller than (Time + InitialStartDelay)."), *ObjectName, *FunctionName), ELogVerbosity::Warning);
		}

		
		Handle = GEditor->GetTimerManager()->K2_FindDynamicTimerHandle(Delegate);
		GEditor->GetTimerManager()->SetTimer(Handle, Delegate, Time, FTimerManagerTimerParameters{ .bLoop = bLooping, .bMaxOncePerFrame = bMaxOncePerFrame, .FirstDelay = Time + InitialStartDelay });
		
	}
	else
	{
		UE_LOG(LogBlueprintUserMessages, Warning,
			TEXT("SetTimer passed a bad function (%s) or object (%s)"),
			*Delegate.GetFunctionName().ToString(), *GetNameSafe(Delegate.GetUObject()));
	}

	return Handle;
}

void UNeonEditorBlueprintLibrary::SpawnPCGLevelInstance()
{
	UPCGMapGeneratorContextHoudini::GetContext()->SpawnPCGLevelInstance();
}

void UPCGMapGeneratorContextHoudini::SpawnPCGLevelInstance()
{
	// 生成POI的LevelInstance
	AScriptNeonAISpawnLevelActor* BP_NeonAISpawnLevelActor = Cast< AScriptNeonAISpawnLevelActor>(UNeonEditorBlueprintLibrary::GetPCGActorByClassName("BP_NeonAISpawnLevelActor_C"));
	if (!BP_NeonAISpawnLevelActor)
	{
		UE_LOG(LogTemp, Warning, TEXT("Not Found BP_NeonAISpawnLevelActor"));
		return;
	}
	BP_NeonAISpawnLevelActor->SpawnLevels();
	GEditor->GetTimerManager()->ClearTimer(SpawnPCGLevelInstnaceTimerHandler);
	GEditor->GetTimerManager()->SetTimer(
		SpawnPCGLevelInstnaceTimerHandler,
		FTimerDelegate::CreateLambda
		(
			[]()
			{
				AScriptNeonAISpawnLevelActor* BP_NeonAISpawnLevelActor = Cast< AScriptNeonAISpawnLevelActor>(UNeonEditorBlueprintLibrary::GetPCGActorByClassName("BP_NeonAISpawnLevelActor_C"));
				if (!BP_NeonAISpawnLevelActor)
				{
					UE_LOG(LogTemp, Warning, TEXT("Not Found BP_NeonAISpawnLevelActor"));
					return;
				}
				BP_NeonAISpawnLevelActor->SpawnSecondLevels();
			}
		),
		5.0,
		false
	);
}

void UNeonEditorBlueprintLibrary::ExportLandscapeMesh()
{
	UWorld* World = GEditor->GetEditorWorldContext().World();
	TArray<ALandscapeStreamingProxy*> LandscapeSreamingProxyList;
	for (TActorIterator<AActor> Itr(World); Itr; ++Itr)
	{
		AActor* Actor = *Itr;
		FString ActorName = Actor->GetName();
		
		if (Actor->GetClass() == ALandscapeStreamingProxy::StaticClass())
		{
			LandscapeSreamingProxyList.Add(Cast<ALandscapeStreamingProxy>(Actor));
			continue;
		}
	}
	FString LandscapeMeshPackagePath = World->GetPackage()->GetLoadedPath().GetPackageName();
	
	TArray<UObject*>			GeneratedAssets;
	FVector ActorsOffset = FVector::ZeroVector;
	TArray<FAssetToSpawnInfo>	AssetsToSpawn;
	int32 LandscapeLOD = 0;
	for (ALandscapeProxy* Landscape : LandscapeSreamingProxyList)
	{
		FVector LandscapeWorldLocation = Landscape->GetActorLocation();
		FString LandscapeBaseAssetName = FString::Printf(TEXT("%s"), *Landscape->GetName());

		FString LandscapeMeshAssetName = TEXT("SM_") + LandscapeBaseAssetName;
		UPackage* MeshOuter = CreatePackage(*(LandscapeMeshPackagePath + TEXT("/") + LandscapeMeshAssetName));
		MeshOuter->FullyLoad();
		MeshOuter->Modify();

		UStaticMesh* StaticMesh = NewObject<UStaticMesh>(MeshOuter, *LandscapeMeshAssetName, RF_Public | RF_Standalone);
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
	}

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

	// 生成关卡

	FString LevelShortPackageName = FPackageName::GetShortName(LandscapeMeshPackagePath);
	const FString LevelPackageName = FString::Printf(TEXT("%s/%s"), *LandscapeMeshPackagePath, *LevelShortPackageName);

	UPackage* LevelPackage = CreatePackage(*LevelPackageName);
	LevelPackage->FullyLoad();
	LevelPackage->Modify();

	FPackagePath LevelPackageFullPath = FPackagePath::FromPackageNameChecked(LevelPackageName);
	LevelPackageFullPath.SetHeaderExtension(EPackageExtension::Map);
	LevelPackage->SetLoadedPath(LevelPackageFullPath);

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

	FEditorFileUtils::SaveLevel(LODWorld->PersistentLevel, LevelPackageFullPath.GetLocalFullPath());
	for (UObject* Asset : GeneratedAssets)
	{
		Asset->ClearFlags(RF_Standalone);
	}


}

UObject* UNeonEditorBlueprintLibrary::GetGeneratedCDOObjectFromBlueprint(UBlueprint* Blueprint)
{
	if (!Blueprint)
	{
		return nullptr;
	}
	return Blueprint->GeneratedClass.GetDefaultObject();
}

UClass* UNeonEditorBlueprintLibrary::GetGeneratedClassFromBlueprint(UBlueprint* Blueprint)
{
	if (!Blueprint)
	{
		return nullptr;
	}
	return Blueprint->GeneratedClass;
}

void UNeonEditorBlueprintLibrary::DisplayCommonMessageDialog(const FString& Message)
{
	FMessageDialog::Open(EAppMsgType::Ok, FText::FromString(Message));
}


UDataTable* UNeonEditorBlueprintLibrary::ImportCSVToDataTable(const FString& FilePath, UScriptStruct* RowStruct, UObject* Outer)
{
	if (!RowStruct)
	{
		UE_LOG(LogTemp, Error, TEXT("无效的行结构"));
		return nullptr;
	}

	// 读取文件内容
	FString CSVString;
	if (!FFileHelper::LoadFileToString(CSVString, *FilePath))
	{
		UE_LOG(LogTemp, Error, TEXT("无法读取CSV文件: %s"), *FilePath);
		return nullptr;
	}

	// 创建DataTable
	UDataTable* DataTable = NewObject<UDataTable>(
		Outer ? Outer : GetTransientPackage(),
		NAME_None,
		RF_Transactional
	);
	DataTable->RowStruct = RowStruct;

	// 使用引擎内置方法解析
	TArray<FString> Errors = DataTable->CreateTableFromCSVString(CSVString);

	if (Errors.Num() > 0)
	{
		for (const FString& Error : Errors)
		{
			UE_LOG(LogTemp, Error, TEXT("CSV解析错误: %s"), *Error);
		}
		//DataTable->ConditionalBeginDestroy();
		//return nullptr;
	}

	return DataTable;
}

UObject* UNeonEditorBlueprintLibrary::K2_ImportFileWithAssetTools(const FString& SourceFilePath, const FString& DestinationPackagePath, const FString& DesiredName)
{
	// 参数校验
	if (!IFileManager::Get().FileExists(*SourceFilePath) || DestinationPackagePath.IsEmpty() || DesiredName.IsEmpty())
	{
		UE_LOG(LogTemp, Warning, TEXT("K2_ImportFileWithAssetTools: 参数无效"));
		return nullptr;
	}
	if (!IFileManager::Get().FileExists(*SourceFilePath))
	{
		UE_LOG(LogTemp, Warning, TEXT("ImportFileSilently: 源文件不存在: %s"), *SourceFilePath);
		return nullptr;
	}

	// 目标完整包名
	const FString FullPackageName = DestinationPackagePath / DesiredName;

	// 如果目标已存在直接返回（避免覆盖）
	FAssetRegistryModule& AssetRegistryModule = FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry");
	TArray<FAssetData> Found;
	AssetRegistryModule.Get().GetAssetsByPackageName(FName(*FullPackageName), Found);
	if (Found.Num() > 0)
	{
		return Found[0].GetAsset();
	}

	// 构建并配置 UAssetImportTask
	UAssetImportTask* ImportTask = NewObject<UAssetImportTask>();
	ImportTask->AddToRoot();
	ImportTask->Filename = SourceFilePath;
	ImportTask->DestinationPath = DestinationPackagePath;
	ImportTask->DestinationName = DesiredName;
	ImportTask->bReplaceExisting = true;
	ImportTask->bAutomated = true; // 请求自动化（静默）
	ImportTask->bSave = true;
	//ImportTask->bSkipReadOnly = true;
	ImportTask->bAsync = false; // 要同步执行，减少 UI 弹窗风险
	//ImportTask->AddToRoot();

	TArray<UAssetImportTask*> Tasks;
	Tasks.Add(ImportTask);

	// 如果需要为特定类型提供自定义 Options，可以在这里使用 ImportTask->Options
	// 例如：对于 FBX，可以创建并赋予 UFbxImportUI/ImportOptions （示例代码需根据项目的 FBX 工厂类型调整）
	// if (DesiredName.EndsWith(".fbx")) { ImportTask->Options = YourFbxImportUI; }

	// 执行导入任务（通常同步返回）
	FAssetToolsModule& AssetToolsModule = FModuleManager::LoadModuleChecked<FAssetToolsModule>("AssetTools");
	IAssetTools& AssetTools = AssetToolsModule.Get();
	AssetTools.ImportAssetTasks(Tasks);

	UObject* Result = nullptr;

	// 首先尝试从 ImportedObjectPaths 获取
	const TArray<UObject*>& ImportedObjects = ImportTask->GetObjects();
	if (ImportedObjects.Num() > 0)
	{
		Result = ImportedObjects[0];
	}

	//// 若任务为异步或工厂没有填充 ImportedObjectPaths，等待完成并查询 AsyncResults/AssetRegistry
	//if (!Result)
	//{
	//	// 如果任务是异步的，等待其完成（这里通常 bAsync=false，所以会立即跳过）
	//	const double TimeoutSeconds = 10.0;
	//	const double StartTime = FPlatformTime::Seconds();
	//	while (!ImportTask->IsAsyncImportComplete() && (FPlatformTime::Seconds() - StartTime) < TimeoutSeconds)
	//	{
	//		FPlatformProcess::Sleep(0.1f);
	//	}

	//	// 优先从 AsyncResults 或 GetObjects()
	//	if (ImportTask->AsyncResults.IsValid())
	//	{
	//		if (ImportTask->AsyncResults->GetImportedObjects().Num() > 0)
	//		{
	//			Result = ImportTask->AsyncResults->GetImportedObjects()[0];
	//		}
	//	}
	//	if (!Result && ImportTask->GetObjects().Num() > 0)
	//	{
	//		Result = ImportTask->GetObjects()[0];
	//	}
	//}

	//// 最后以 AssetRegistry 查询作为兜底
	//if (!Result)
	//{
	//	TArray<FAssetData> After;
	//	AssetRegistryModule.Get().GetAssetsByPackageName(FName(*FullPackageName), After);
	//	if (After.Num() > 0)
	//	{
	//		Result = After[0].GetAsset();
	//	}
	//}

	//ImportTask->RemoveFromRoot();

	if (!Result)
	{
		UE_LOG(LogTemp, Warning, TEXT("K2_ImportFileWithAssetTools: 导入失败或工厂弹窗阻塞: %s"), *SourceFilePath);
	}
	else
	{
		UE_LOG(LogTemp, Log, TEXT("K2_ImportFileWithAssetTools: 导入成功: %s -> %s"), *SourceFilePath, *FullPackageName);
	}

	return Result;
}


// 新增：在本文件内实现一个通用的创建并保存 Material Instance Asset 的帮助函数。
// - BaseMaterialPath: 源材质的引用路径（可用 UMaterialInterface::GetPathName() 或者包路径）
// - DestinationPackagePath: 目标包路径，例如 "/Game/Materials/Auto"
// - DesiredName: 期望的资源名（不含路径），为空时使用源文件名并生成唯一名
// 返回：创建或找到的 UMaterialInstanceConstant*
UMaterialInstanceConstant* UNeonEditorBlueprintLibrary::CreateAndSaveMaterialInstance(UMaterialInterface* ParentMat, const FString& DestinationPackagePath, const FString& DesiredName)
{
	// 加载父材质（UMaterial / UMaterialInterface）
	//UMaterialInterface* ParentMat = nullptr;
	//if (!BaseMaterialPath.IsEmpty())
	//{
	//	ParentMat = LoadObject<UMaterialInterface>(nullptr, *BaseMaterialPath);
	//}

	if (!ParentMat)
	{
		UE_LOG(LogTemp, Warning, TEXT("CreateAndSaveMaterialInstance: ParentMat is null"));
		return nullptr;
	}

	// 目标名称准备
	FString BaseName = DesiredName;
	if (BaseName.IsEmpty())
	{
		BaseName = ParentMat->GetName(); // 例如 "M_MyMaterial
		if (BaseName.StartsWith(TEXT("M_")))
		{
			BaseName = BaseName.Replace(TEXT("M_"), TEXT("MI_")) + TEXT("Inst");
		}
		else if (BaseName.StartsWith(TEXT("MI_")))
		{
			BaseName = BaseName + TEXT("Inst");
		}
		else
		{
			BaseName = TEXT("MI_") + BaseName + TEXT("_Inst");
		}
	}

	// 确保包路径格式正确（不含尾部斜杠）
	FString DestPath = DestinationPackagePath;
	if (DestPath.EndsWith(TEXT("/")))
	{
		DestPath.RemoveAt(DestPath.Len() - 1);
	}

	// 生成唯一包名/资源名，避免覆盖（如果希望覆盖可在调用端先删除）
	FString ProposedPackageName = DestPath + TEXT("/") + BaseName;
	FString UniquePackageName;
	FString UniqueAssetName;
	FAssetToolsModule& AssetToolsModule = FModuleManager::LoadModuleChecked<FAssetToolsModule>("AssetTools");
	AssetToolsModule.Get().CreateUniqueAssetName(ProposedPackageName, TEXT(""), UniquePackageName, UniqueAssetName);

	// 若已存在相同包下资产，直接返回该资产（避免破坏外部引用）
	FAssetRegistryModule& AssetRegistryModule = FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry");
	TArray<FAssetData> Found;
	AssetRegistryModule.Get().GetAssetsByPackageName(FName(*UniquePackageName), Found);
	if (Found.Num() > 0)
	{
		if (UObject* Existing = Found[0].GetAsset())
		{
			UMaterialInstanceConstant* ExistingMI = Cast<UMaterialInstanceConstant>(Existing);
			if (ExistingMI)
			{
				UE_LOG(LogTemp, Log, TEXT("CreateAndSaveMaterialInstance: 目标已存在，返回已存在实例: %s"), *UniquePackageName);
				return ExistingMI;
			}
		}
	}

	// 创建包与实例
	UPackage* Package = CreatePackage(*UniquePackageName);
	if (!Package)
	{
		UE_LOG(LogTemp, Error, TEXT("CreateAndSaveMaterialInstance: CreatePackage 失败: %s"), *UniquePackageName);
		return nullptr;
	}
	Package->FullyLoad();
	Package->Modify();

	UMaterialInstanceConstant* MIC = NewObject<UMaterialInstanceConstant>(Package, *UniqueAssetName, RF_Public | RF_Standalone);
	if (!MIC)
	{
		UE_LOG(LogTemp, Error, TEXT("CreateAndSaveMaterialInstance: NewObject 创建失败: %s"), *UniqueAssetName);
		return nullptr;
	}

	// 设置父材质并初始化
	MIC->SetParentEditorOnly(ParentMat);
	MIC->PostEditChange();
	MIC->MarkPackageDirty();

	// 注册到资产库并保存包（静默）
	FAssetRegistryModule::AssetCreated(MIC);
	TArray<UPackage*> PackagesToSave;
	PackagesToSave.Add(Package);
	const bool bCheckDirty = false;
	const bool bPromptToSave = false;
	FEditorFileUtils::PromptForCheckoutAndSave(PackagesToSave, bCheckDirty, bPromptToSave);

	UE_LOG(LogTemp, Log, TEXT("CreateAndSaveMaterialInstance: 已创建并保存材质实例 %s -> %s"), *UniqueAssetName, *UniquePackageName);
	return MIC;
}