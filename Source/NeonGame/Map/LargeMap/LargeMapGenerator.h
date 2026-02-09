// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/Texture2D.h"
#include "Materials/Material.h"
#include "Materials/MaterialInstanceConstant.h"
#include "LandscapeMapExtractor.h"
#include "ProceduralMeshComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "LargeMapGenerator.generated.h"

UENUM()
enum ETexNormalsQuality
{
	Low,
	Standard,
	High,
	Epic
};

UENUM()
enum ETexType
{
	Normal,
	Height,
	BaseColor
};

UCLASS()
class NEONGAME_API ALargeMapGenerator : public AActor
{
	GENERATED_BODY()
	
public:
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "LargeMapGenerator | MeshGeneration")
	int32 MeshSubdivision = 200;

	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "LargeMapGenerator | MeshGeneration")
	TObjectPtr<ALandscapeMapExtractor> HeightDataExtractor;

	// The REAL max height that 1 in height value stands for
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "LargeMapGenerator | MeshGeneration")
	float StandardHeight = 30000;
	
	// How large is the landscape in REAL
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "LargeMapGenerator | MeshGeneration")
	float LandscapeSize = 201600;
	
	// determine the generated mesh size
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "LargeMapGenerator | MeshGeneration")
	float MapProportion = 0.01;
	
	// ZScale in Landscape, 1 = 100, .5 = 50
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "LargeMapGenerator | MeshGeneration")
	float ZScale = 1;
	
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "LargeMapGenerator | MeshGeneration")
	TObjectPtr<UMaterialInstanceConstant> LargeMapMat;

	// Copy Rock LI By Tag
	// UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "LargeMapGenerator | RockGeneration")
	// TObjectPtr<AActor> RockDataHolder;
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "LargeMapGenerator | RockGeneration")
	FName RockTagName = "LandscapePOI";

	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "LargeMapGenerator | RockGeneration")
	TObjectPtr<UMaterialInstanceConstant> BlackMat;

	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "LargeMapGenerator | RockGeneration")
	TObjectPtr<UMaterialInstanceConstant> NormalTSMat;
	
	// Used to rename generated textures
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "LargeMapGenerator | TextureGeneration")
	FString LevelName;

	// Save package path
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "LargeMapGenerator | TextureGeneration")
	FString SavePath;
	
	// Read R channel to get height value
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "LargeMapGenerator | TextureGeneration")
	TObjectPtr<UTexture2D> HeightMap;
	
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "LargeMapGenerator | TextureGeneration")
	TObjectPtr<UTexture2D> BaseColorMap;
	
	// Receive landscape normals data
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "LargeMapGenerator | TextureGeneration")
	TObjectPtr<UTexture2D> NormalMap;
	
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "LargeMapGenerator | TextureGeneration")
	TObjectPtr<UTexture2D> RockNormalMask;
	
	UPROPERTY(BlueprintReadOnly, VisibleAnywhere, Category = "LargeMapGenerator | TextureGeneration")
	int32 Width;
	
	UPROPERTY(BlueprintReadOnly, VisibleAnywhere, Category = "LargeMapGenerator | TextureGeneration")
	int32 Height;

	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "LargeMapGenerator | MiniMapGeneration")
	TObjectPtr<UTextureRenderTarget2D> MiniMapRenderTarget;

	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "LargeMapGenerator | MiniMapGeneration")
	TObjectPtr<UMaterialInstanceConstant> OutMiniMapMaterial;

	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "LargeMapGenerator | MiniMapGeneration")
	TObjectPtr<UTexture2D> MiniMapTexture;
	
protected:
	UPROPERTY(BlueprintReadOnly, VisibleAnywhere, Category = "LargeMapGenerator | MeshGeneration")
	TObjectPtr<UProceduralMeshComponent> LargeMapMesh;

	UPROPERTY(BlueprintReadOnly, VisibleAnywhere, Category = "LargeMapGenerator | MeshGeneration")
	TObjectPtr<UStaticMeshComponent> LargeMapStaticMesh;

	UPROPERTY(BlueprintReadOnly, VisibleAnywhere)
	TObjectPtr<USceneCaptureComponent2D> SceneCapture;

	UPROPERTY(BlueprintReadOnly, VisibleAnywhere)
	TObjectPtr<USceneCaptureComponent2D> RockCapture;
	
	UPROPERTY(BlueprintReadOnly, VisibleAnyWhere)
	TObjectPtr<USceneComponent> RockRoot;

private:
	TArray<float> HeightValue;
	
public:	
	// Sets default values for this actor's properties
	ALargeMapGenerator();

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;

	virtual void Destroyed() override;
	
public:
	UFUNCTION(CallInEditor, BlueprintCallable)
	void GenerateNormalMap();
	
	UFUNCTION(CallInEditor, BlueprintCallable)
	void GenerateHeightMap();

	UFUNCTION(CallInEditor, BlueprintCallable)
	void CaptureBaseColorMap();
	
	UFUNCTION(CallInEditor, BlueprintCallable)
	void GenerateLargeMapMesh();

	UFUNCTION(CallInEditor, BlueprintCallable)
	void GenerateRock();

	UFUNCTION(CallInEditor, BlueprintCallable)
	void CaptureRockNormalMask();
	
	UFUNCTION(CallInEditor, BlueprintCallable)
	void RenderMiniMap();
	
	UFUNCTION(BlueprintCallable)
	void GenerateMeshFromHeightmap(UTexture2D* Tex);

	UFUNCTION(BlueprintCallable)
	void GenerateMeshBySceneDepth();
	
	UFUNCTION(BlueprintCallable)
	void GenerateNormalmapFromHeightmap(UTexture2D* Tex);
	
	UFUNCTION(CallInEditor, BlueprintCallable, Category = "Generation")
	void GenerateAllInOneButtom();

private:
	UFUNCTION()
	void LoadHeightMapData(UTexture2D* Tex, bool FullSize, TArray<float>& OutHeightValue);
	
#if WITH_EDITOR
	UFUNCTION()
	bool GetCurrentLevelLandscapeHeight(bool FullSize, TArray<float>& OutHeightValue);

	UFUNCTION()
	UStaticMesh* ProcMeshConvertStaticMesh();
#endif

	UFUNCTION()
	void GetHeightForMesh(TArray<float>& OutMeshZValue);
	
	UFUNCTION()
	void CalculateNormalsForGrid(TArray<FVector> InVertices, TArray<FVector>& OutNormals, ETexNormalsQuality Quality);

	UFUNCTION()
	void InitializeTexture(ETexType Type);

	UFUNCTION()
	void UpdateNormalMap(TArray<FColor>& PixelData);

	UFUNCTION()
	void UpdateHeightMap(TArray<uint16>& HeightData);

	UFUNCTION()
	void SetupShowFlags(USceneCaptureComponent2D *CaptureComponent);

	UFUNCTION()
	void TryGetLevelName();

	UFUNCTION()
	void TryGetSavePath();
	
};
