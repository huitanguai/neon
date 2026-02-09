// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "Editor/Blutility/Classes/AssetActionUtility.h"
#include "Runtime/Engine/Classes/Components/StaticMeshComponent.h"
#include "Runtime/Engine/Classes/Engine/StaticMeshActor.h"
#include "Runtime/Engine/Public/Materials/MaterialInstance.h"
#include "Runtime/Landscape/Classes/Landscape.h"
#include "Runtime/Landscape/Classes/LandscapeStreamingProxy.h"
#include "Editor/LandscapeEditor/Private/LandscapeTiledImage.h"
#include "Editor/LandscapeEditor/Public/LandscapeEditorObject.h"
#include "Editor/LandscapeEditor/Public/LandscapeImportHelper.h"
#include "Editor/LandscapeEditor/Public/LandscapeFileFormatInterface.h"
#include "Editor/UnrealEd/Public/EditorModeManager.h"
#include "Editor/EditorFramework/Public/EditorModes.h"
#include "Runtime/Landscape/Classes/LandscapeLayerInfoObject.h"
#include "MiniMapGenerator.generated.h"

struct FAssetToSpawnInfo
{
	FAssetToSpawnInfo(UStaticMesh* InStaticMesh, const FTransform& InTransform, ALandscapeProxy* InSourceLandscape = nullptr, int32 InLandscapeLOD = 0)
		: StaticMesh(InStaticMesh)
		, Transform(InTransform)
		, SourceLandscape(InSourceLandscape)
		, LandscapeLOD(InLandscapeLOD)
	{
	}

	UStaticMesh* StaticMesh;
	FTransform Transform;
	ALandscapeProxy* SourceLandscape;
	int32 LandscapeLOD;
};

USTRUCT()
struct FMinimapLandScapeInfo
{
	GENERATED_USTRUCT_BODY()
	int Index;
	FVector Pos;
	FVector Size;
};

UENUM()
enum EMiniMapInfoType
{
	MiniMapType_StaticMesh,
	MiniMapType_LevelInstance,
	MiniMapType_PackedLevelActor,
	MiniMapType_GroupActor

};
USTRUCT()
struct FMiniMapMeshInfo
{
	GENERATED_USTRUCT_BODY()
	EMiniMapInfoType InfoType;
	FString ActorLabel;
	FVector Pos;
	FBoxSphereBounds Bound;
	FVector MaxExtent;
};


USTRUCT()
struct FMiniMapLevelInfo
{
	GENERATED_USTRUCT_BODY()
	int LandScapeNum;
	int LandScapeSize;
	TArray< FMinimapLandScapeInfo> LandScapeInfos;

	int StaticMeshNum;
	TArray< FMiniMapMeshInfo> MeshInfos;

	FVector4 LandscapeRange;


};



UCLASS(Blueprintable)
class UMiniMapGenerator : public UAssetActionUtility
{
	GENERATED_BODY()
public:
	
	// 生成小地图网格
	UFUNCTION(BlueprintCallable)
	void GenerateMiniMap();

	UFUNCTION(BlueprintCallable)
	void GenerateLandscapeV2();

	UFUNCTION(BlueprintCallable)
	void CancelGenerateLandscapeV2();

	UFUNCTION(BlueprintCallable)
	void CheckSceneLight() {};

	UPROPERTY(EditAnywhere)
	FString GeneratedRoot = FString("/Game/Development/hexingyuan/PCGLandscape/GeneratedAssets/");

	UPROPERTY(EditAnywhere)
	FString DirectoryPath = "C:/Users/Admin/Documents/World Machine Documents/GenerateHeightmap";

	UPROPERTY(EditAnywhere)
	FString LayerMaskPath = "C:/Users/Admin/Documents/World Machine Documents/Layermask";

	UPROPERTY(EditAnywhere)
	TObjectPtr<class UStaticMesh> CubeMesh;

	UPROPERTY(EditAnywhere)
	TObjectPtr<class UMaterialInterface> CubeMat;

	UPROPERTY(EditAnywhere)
	TObjectPtr<class UMaterialInterface> LandScapeMat;

	UPROPERTY(EditAnywhere)
	TObjectPtr<class ULandscapeLayerInfoObject> Layer_AutoMaterial;
	UPROPERTY(EditAnywhere)
	TObjectPtr<class ULandscapeLayerInfoObject> Layer_A;
	UPROPERTY(EditAnywhere)
	TObjectPtr<class ULandscapeLayerInfoObject> Layer_B;
	UPROPERTY(EditAnywhere)
	TObjectPtr<class ULandscapeLayerInfoObject> Layer_C;
	UPROPERTY(EditAnywhere)
	TObjectPtr<class ULandscapeLayerInfoObject> Layer_D;
	UPROPERTY(EditAnywhere)
	TObjectPtr<class ULandscapeLayerInfoObject> Layer_E;
	UPROPERTY(EditAnywhere)
	TObjectPtr<class ULandscapeLayerInfoObject> Layer_F;
	UPROPERTY(EditAnywhere)
	TObjectPtr<class ULandscapeLayerInfoObject> Layer_G;

	UPROPERTY(EditAnywhere)
	int32 LandsapceTimer = 5.0;

	UPROPERTY(EditAnywhere)
	int32 SaveTimer = 8.0;

	UPROPERTY(EditAnywhere)
	int32 NextLoopTimer = 3.0;

};

class LandscapeGeneratorContext
{
public:
	static LandscapeGeneratorContext* GetContext()
	{
		if (!Instance)
		{
			Instance = new LandscapeGeneratorContext();
		}
		return Instance;
	}

	static LandscapeGeneratorContext* Instance;

	void Init(UMiniMapGenerator* MiniMapGenerator);
	void Clear();
	// 读取指定目录的高度图
	void LoadHeightMap();
	// 生成Level文件
	void GenerateMapAssets();
	// 打开关卡
	void LoadMap(const FString& LevelPackageName);
	// 导入地形
	void GenerateLandscape(const FString& FilePath);
	// 保存
	void SaveMap();

	void BeginGenerateLandscape();
	FString GeneratedRoot;
	FString DirectoryPath;
	FString LayerMaskPath;

	TArray<FString> HeightMapFileList;
	FTimerHandle TimerHandler1;
	FTimerHandle TimerHandler2;
	FTimerHandle TimerHandler3;
	FTimerHandle TimerHandler4;

	int32 LandsapceTimer = 5.0;
	int32 SaveTimer = 8.0;
	int32 NextLoopTimer = 3.0;

	int CurTimerIndex = 0;
	TObjectPtr<class UMaterialInterface> LandScapeMat;


	TObjectPtr<class ULandscapeLayerInfoObject> Layer_AutoMaterial;
	TObjectPtr<class ULandscapeLayerInfoObject> Layer_A;
	TObjectPtr<class ULandscapeLayerInfoObject> Layer_B;
	TObjectPtr<class ULandscapeLayerInfoObject> Layer_C;
	TObjectPtr<class ULandscapeLayerInfoObject> Layer_D;
	TObjectPtr<class ULandscapeLayerInfoObject> Layer_E;
	TObjectPtr<class ULandscapeLayerInfoObject> Layer_F;
	TObjectPtr<class ULandscapeLayerInfoObject> Layer_G;

};