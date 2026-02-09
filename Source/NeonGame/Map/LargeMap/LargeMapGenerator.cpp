// Fill out your copyright notice in the Description page of Project Settings.


#include "Map/LargeMap/LargeMapGenerator.h"

#include "AkGameplayStatics.h"
#if WITH_EDITOR
#include "Editor.h"
#include "MaterialEditingLibrary.h"
#include "AssetToolsModule.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "UObject/SavePackage.h"
#include "MeshDescription.h"
#include "StaticMeshDescription.h"
#include "ProceduralMeshConversion.h"
#endif
#include <absl/strings/str_format.h>
#include <absl/strings/internal/str_format/extension.h>

#include "Engine/StaticMeshActor.h"
#include "Rendering/Texture2DResource.h"
#include "RHICommandList.h"
#include "AI/Spawn/PCG/NeonAISpawnLevelActor.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetRenderingLibrary.h"
#include "LevelInstance/LevelInstanceActor.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Serialization/ArchiveStackTrace.h"
#include "Tools/NeonLogSetting.h"


// Sets default values
ALargeMapGenerator::ALargeMapGenerator()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("DefaultRootComponent"));
	
	LargeMapMesh = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("LargeMap"));
	LargeMapMesh->SetupAttachment(RootComponent);
	LargeMapMesh->SetRelativeLocation(FVector::Zero());

	LargeMapStaticMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Staitc LargeMap"));
	LargeMapStaticMesh->SetupAttachment(RootComponent);
	LargeMapStaticMesh->SetRelativeLocation(FVector::Zero());
	
	RockRoot = CreateDefaultSubobject<USceneComponent>(TEXT("RockRoot"));
	RockRoot->SetupAttachment(RootComponent);
	RockRoot->SetRelativeLocation(FVector(0.f));

	SceneCapture = CreateDefaultSubobject<USceneCaptureComponent2D>(TEXT("SceneCapture"));
	SceneCapture->SetupAttachment(RootComponent);
	SceneCapture->SetRelativeLocation(FVector(100800.f,100800.f,15000.f));
	SceneCapture->SetRelativeRotation_Direct(FRotator(-90.f,-90.f,-0.f));
	SceneCapture->bCaptureEveryFrame = false;
	SceneCapture->bCaptureOnMovement = false;
	SceneCapture->ProjectionType = ECameraProjectionMode::Orthographic;
	SceneCapture->OrthoWidth = 201600.f;
	SceneCapture->CaptureSource = SCS_SceneColorSceneDepth;
	SetupShowFlags(SceneCapture);
	SceneCapture->UpdateContent();
	
	RockCapture = CreateDefaultSubobject<USceneCaptureComponent2D>(TEXT("RockCapture"));
	RockCapture->SetupAttachment(RootComponent);
	RockCapture->SetRelativeLocation(FVector(0.f,0.f,1000.f));
	RockCapture->SetRelativeRotation_Direct(FRotator(-90.f,180.f,-0.f));
	RockCapture->bCaptureEveryFrame = false;
	RockCapture->bCaptureOnMovement = false;
	RockCapture->ProjectionType = ECameraProjectionMode::Orthographic;
	RockCapture->OrthoWidth = 2016.f;
	RockCapture->CaptureSource = SCS_FinalColorLDR;
	SetupShowFlags(RockCapture);
	RockCapture->ShowFlags.SetLandscape(false);
	SceneCapture->UpdateContent();
	
	HeightValue.Empty();
}

void ALargeMapGenerator::Destroyed()
{
	Super::Destroyed();
	if (NormalMap)
	{
		NormalMap->Rename(nullptr);
		NEON_UE_LOG(this, LogNeonPCG, Log, TEXT("[PCG Large Map] Normal Map Name Released!"))
	}
}

// Called when the game starts or when spawned
void ALargeMapGenerator::BeginPlay()
{
	Super::BeginPlay();
	
}

// Called every frame
void ALargeMapGenerator::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}

void ALargeMapGenerator::GenerateAllInOneButtom()
{
	CaptureBaseColorMap();
	GenerateLargeMapMesh();
}

void ALargeMapGenerator::GenerateNormalMap()
{
	TryGetLevelName();
	TryGetSavePath();
	GenerateNormalmapFromHeightmap(HeightMap);
	NEON_UE_LOG(this, LogNeonPCG, Log, TEXT("[PCG Large Map] Normal Map has been updated!"))
}

void ALargeMapGenerator::GenerateHeightMap()
{
	TryGetLevelName();
	TryGetSavePath();
	if (HeightMap)
	{
		NEON_UE_LOG(this, LogNeonPCG, Log, TEXT("[PCG Large Map] HeightMap is assigned!"))
		return;
	}
#if WITH_EDITOR
	if (HeightDataExtractor->HeightData.Num() == 0)
		HeightDataExtractor->ExportCurrentLevelHeightData();
	Width = HeightDataExtractor->Width;
	Height = HeightDataExtractor->Height;
#endif
	TArray<uint16> PixelData = HeightDataExtractor->HeightData;

#if WITH_EDITOR
	FString HeightMapName = "T_" + LevelName + "_H";
	FString PackageName = SavePath + "/" + HeightMapName;
	UPackage* Package = CreatePackage(*PackageName);
	if (!Package)
	{
		NEON_UE_LOG(this, LogNeonPCG, Error, TEXT("[PCG Large Map] Failed to create package!"))
		return;
	}
	Package->FullyLoad();

	UTexture2D* NewTexture = NewObject<UTexture2D>(Package, *HeightMapName, RF_Public | RF_Standalone | RF_MarkAsRootSet);
	if (!NewTexture)
	{
		NEON_UE_LOG(this, LogNeonPCG, Error, TEXT("[PCG Large Map] Failed to create texture!"))
		return;
	}

	NewTexture->AddToRoot();
	NewTexture->Source.Init(Width, Height, 1, 1, TSF_G16);
	uint8* MipData = NewTexture->Source.LockMip(0);
	if (!MipData)
	{
		NEON_UE_LOG(this, LogNeonPCG, Error, TEXT("[PCG Large Map] Failed to lock mip data"));
		NewTexture->RemoveFromRoot();
		return;
	}
	FMemory::Memcpy(MipData, PixelData.GetData(), PixelData.Num() * sizeof(uint16));
	NewTexture->Source.UnlockMip(0);
	NewTexture->SRGB = false;
	NewTexture->CompressionSettings = TC_Grayscale;
	NewTexture->Filter = TF_Default;
	NewTexture->LODGroup = TEXTUREGROUP_World;

	NewTexture->UpdateResource();
	NewTexture->MarkPackageDirty();

	FString FilePath = FPackageName::LongPackageNameToFilename(PackageName, FPackageName::GetAssetPackageExtension());
	FSavePackageArgs SavePackageArgs;
	SavePackageArgs.TopLevelFlags = RF_Public | RF_Standalone;
	SavePackageArgs.bForceByteSwapping = true;
	SavePackageArgs.bWarnOfLongFilename = true;
	SavePackageArgs.SaveFlags = SAVE_NoError;

	bool bSaved = UPackage::SavePackage(Package, NewTexture, *FilePath, SavePackageArgs);
	if (!bSaved)
	{
		NEON_UE_LOG(this, LogNeonPCG, Error, TEXT("[PCG Large Map] Failed to save texture!"))
		NewTexture->RemoveFromRoot();
		return;
	}

	FAssetRegistryModule::AssetCreated(NewTexture);
	HeightMap = NewTexture;
	NEON_UE_LOG(this, LogNeonPCG, Log, TEXT("[PCG Large Map] Texture saved!"))
	NewTexture->RemoveFromRoot();
#endif
}

void ALargeMapGenerator::CaptureBaseColorMap()
{
	TryGetLevelName();
	TryGetSavePath();
	if (SceneCapture->TextureTarget)
	{
		SceneCapture->CaptureScene();
		NEON_UE_LOG(this, LogNeonPCG, Log, TEXT("[PCG Large Map] BaseColorMap is captured!"))
	#if WITH_EDITOR
		FString BaseColorMapName = "T_" + LevelName + "_B";
		TArray<FFloat16Color> PixelData;
		FTextureRenderTargetResource* RTResource = SceneCapture->TextureTarget->GameThread_GetRenderTargetResource();
		if (!RTResource)
		{
			NEON_UE_LOG(this, LogNeonPCG, Error, TEXT("[PCG Large Map] Failed to get RT resource!"))
			return;
		}
		
		FIntRect Rect(0, 0, SceneCapture->TextureTarget->SizeX, SceneCapture->TextureTarget->SizeY);
		if (!RTResource->ReadFloat16Pixels(PixelData, FReadSurfaceDataFlags(), Rect))
		{
			NEON_UE_LOG(this, LogNeonPCG, Error, TEXT("[PCG Large Map] Failed to read pixels!"))
			return;
		}

		FString PackageName = SavePath + "/" + BaseColorMapName;
		UPackage* Package = CreatePackage(*PackageName);
		if (!Package)
		{
			NEON_UE_LOG(this, LogNeonPCG, Error, TEXT("[PCG Large Map] Failed to create package!"))
			return;
		}
		Package->FullyLoad();

		UTexture2D* NewTexture = NewObject<UTexture2D>(Package, *BaseColorMapName, RF_Public | RF_Standalone | RF_MarkAsRootSet);
		if (!NewTexture)
		{
			NEON_UE_LOG(this, LogNeonPCG, Error, TEXT("[PCG Large Map] Failed to create texture!"))
			return;
		}

		NewTexture->AddToRoot();
		NewTexture->Source.Init(SceneCapture->TextureTarget->SizeX, SceneCapture->TextureTarget->SizeY, 1, 1, TSF_BGRA8);
		uint8* MipData = NewTexture->Source.LockMip(0);
		if (!MipData)
		{
			NEON_UE_LOG(this, LogNeonPCG, Error, TEXT("[PCG Large Map] Failed to lock mip data"));
			NewTexture->RemoveFromRoot();
			return;
		}
		
		TArray<FColor> PixelColors;
		HeightValue.Empty();
		for (int32 i = 0; i < PixelData.Num(); i++)
		{
			FColor Color;
			Color.R = PixelData[i].R  * 255;
			Color.G = PixelData[i].G  * 255;
			Color.B = PixelData[i].B  * 255;
			Color.A = (30000 - PixelData[i].A ) / 30000 * 255;
			HeightValue.Add(30000 - PixelData[i].A); // Get Full size height value from SceneDepth
			PixelColors.Add(Color);
		}

		FMemory::Memcpy(MipData, PixelColors.GetData(), PixelColors.Num() * sizeof(FColor));
		NewTexture->Source.UnlockMip(0);
		NewTexture->SRGB = false;
		NewTexture->CompressionSettings = TC_Default;
		NewTexture->Filter = TF_Default;

		NewTexture->UpdateResource();
		bool bDirty = NewTexture->MarkPackageDirty();

		FString FilePath = FPackageName::LongPackageNameToFilename(PackageName, FPackageName::GetAssetPackageExtension());
		FSavePackageArgs SavePackageArgs;
		SavePackageArgs.TopLevelFlags = RF_Public | RF_Standalone;
		SavePackageArgs.bForceByteSwapping = true;
		SavePackageArgs.bWarnOfLongFilename = true;
		SavePackageArgs.SaveFlags = SAVE_NoError;

		bool bSaved = UPackage::SavePackage(Package, NewTexture, *FilePath, SavePackageArgs);
		if (!bSaved)
		{
			NEON_UE_LOG(this, LogNeonPCG, Error, TEXT("[PCG Large Map] Failed to save texture!"))
			NewTexture->RemoveFromRoot();
			return;
		}

		FAssetRegistryModule::AssetCreated(NewTexture);
		BaseColorMap = NewTexture;
		NEON_UE_LOG(this, LogNeonPCG, Log, TEXT("[PCG Large Map] Texture saved!"))
		NewTexture->RemoveFromRoot();
	#endif
	}
	else
		NEON_UE_LOG(this, LogNeonPCG, Error, TEXT("[PCG Large Map] BaseColorMap is no assigned!"))
}

void ALargeMapGenerator::GenerateLargeMapMesh()
{
	TryGetLevelName();
	GenerateMeshBySceneDepth();
	NEON_UE_LOG(this, LogNeonPCG, Log, TEXT("[PCG Large Map] Large Map Mesh has been created!"))
	if (LargeMapMat)
	{
	#if WITH_EDITOR
		LargeMapMat->SetTextureParameterValueEditorOnly(TEXT("BaseMap"), BaseColorMap);
		LargeMapStaticMesh->SetStaticMesh(ProcMeshConvertStaticMesh());
		LargeMapMesh->ClearAllMeshSections();
	#else
		UMaterialInstanceDynamic* MID = LargeMapMesh->CreateDynamicMaterialInstance(0, LargeMapMat,FName("MID_LargeMapRealistic"));
		MID->SetTextureParameterValue(FName("NormalMap"), NormalMap);
		MID->SetTextureParameterValue(FName("BaseMap"), BaseColorMap);
	#endif
		NEON_UE_LOG(this, LogNeonPCG, Log, TEXT("[PCG Large Map] Large Map Mat was setup!"))
	}
}

void ALargeMapGenerator::RenderMiniMap()
{

	if (!OutMiniMapMaterial || !MiniMapRenderTarget)
	{
		NEON_UE_LOG(this, LogNeonPCG, Error, TEXT("[PCG Mini Map] Material or RT is not assigned!"))
		return;
	}
#if WITH_EDITOR
	if (HeightMap && BaseColorMap && NormalMap && RockNormalMask)
	{
		OutMiniMapMaterial->SetTextureParameterValueEditorOnly(TEXT("BaseColorMap"), BaseColorMap);
		OutMiniMapMaterial->SetTextureParameterValueEditorOnly(TEXT("NormalMap"), NormalMap);
		OutMiniMapMaterial->SetTextureParameterValueEditorOnly(TEXT("HeightMap"), HeightMap);
		OutMiniMapMaterial->SetTextureParameterValueEditorOnly(TEXT("RockNormalMask"), RockNormalMask);
	}
	UKismetRenderingLibrary::DrawMaterialToRenderTarget(GetWorld(), MiniMapRenderTarget, OutMiniMapMaterial);
	NEON_UE_LOG(this, LogNeonPCG, Log, TEXT("[PCG Mini Map] MiniMap is Rendered!"))
	
	FString MiniMapTextureName = "T_" + LevelName + "_MiniMap";
	TArray<FColor> PixelData;
	FTextureRenderTargetResource* RTResource = MiniMapRenderTarget->GameThread_GetRenderTargetResource();
	if (!RTResource)
	{
		NEON_UE_LOG(this, LogNeonPCG, Error, TEXT("[PCG Mini Map] Failed to get RT resource!"))
		return;
	}
	
	FIntRect Rect(0, 0, MiniMapRenderTarget->SizeX, MiniMapRenderTarget->SizeY);
	if (!RTResource->ReadPixels(PixelData, FReadSurfaceDataFlags(), Rect))
	{
		NEON_UE_LOG(this, LogNeonPCG, Error, TEXT("[PCG Mini Map] Failed to read pixels!"))
		return;
	}

	FString PackageName = SavePath + "/" + MiniMapTextureName;
	UPackage* Package = CreatePackage(*PackageName);
	if (!Package)
	{
		NEON_UE_LOG(this, LogNeonPCG, Error, TEXT("[PCG Mini Map] Failed to create package!"))
		return;
	}
	Package->FullyLoad();

	UTexture2D* NewTexture = NewObject<UTexture2D>(Package, *MiniMapTextureName, RF_Public | RF_Standalone | RF_MarkAsRootSet);
	if (!NewTexture)
	{
		NEON_UE_LOG(this, LogNeonPCG, Error, TEXT("[PCG Mini Map] Failed to create texture!"))
		return;
	}

	NewTexture->AddToRoot();
	NewTexture->Source.Init(MiniMapRenderTarget->SizeX, MiniMapRenderTarget->SizeY, 1, 1, TSF_BGRA8);
	uint8* MipData = NewTexture->Source.LockMip(0);
	if (!MipData)
	{
		NEON_UE_LOG(this, LogNeonPCG, Error, TEXT("[PCG Mini Map] Failed to lock mip data"));
		NewTexture->RemoveFromRoot();
		return;
	}

	FMemory::Memcpy(MipData, PixelData.GetData(), PixelData.Num() * sizeof(FColor));
	NewTexture->Source.UnlockMip(0);
	NewTexture->SRGB = false;
	NewTexture->CompressionSettings = TC_Grayscale;
	NewTexture->Filter = TF_Default;
	NewTexture->CompressionNoAlpha = true;
	NewTexture->UpdateResource();
	NewTexture->MarkPackageDirty();

	FString FilePath = FPackageName::LongPackageNameToFilename(PackageName, FPackageName::GetAssetPackageExtension());
	FSavePackageArgs SavePackageArgs;
	SavePackageArgs.TopLevelFlags = RF_Public | RF_Standalone;
	SavePackageArgs.bForceByteSwapping = true;
	SavePackageArgs.bWarnOfLongFilename = true;
	SavePackageArgs.SaveFlags = SAVE_NoError;

	bool bSaved = UPackage::SavePackage(Package, NewTexture, *FilePath, SavePackageArgs);
	if (!bSaved)
	{
		NEON_UE_LOG(this, LogNeonPCG, Error, TEXT("[PCG Mini Map] Failed to save texture!"))
		NewTexture->RemoveFromRoot();
		return;
	}

	FAssetRegistryModule::AssetCreated(NewTexture);
	MiniMapTexture = NewTexture;
	NEON_UE_LOG(this, LogNeonPCG, Log, TEXT("[PCG Mini Map] Texture saved!"))
	NewTexture->RemoveFromRoot();
#endif
}

void ALargeMapGenerator::GenerateRock()
{
#if WITH_EDITOR
	if (RockTagName.IsNone())
	{
		NEON_UE_LOG(this, LogNeonPCG, Warning, TEXT("[PCG Large Map] Tag is not assigned!"))
		return;
	}
	TArray<AActor*> Actors;
	UWorld* World = GEditor ? GEditor->GetEditorWorldContext().World() : nullptr;
	if (World)
	{
		UGameplayStatics::GetAllActorsWithTag(World, RockTagName, Actors);
		int32 ActorCount = 1;
		int32 MeshCount = 1;
		for (AActor* Actor : Actors)
		{
			ULevelInstanceSubsystem* UsedLevel = Cast<AScriptNeonAISpawnLevelInstance>(Actor)->GetLevelInstanceSubsystem();
			FString ActorName = Actor->GetName();
			FName ActorFName = Actor->GetFName();
			NEON_UE_LOG(this, LogNeonPCG, Log, TEXT("[PCG Large Map] Rock POI Name:%s,%d") ,*ActorName,ActorCount);
			FString GroupName = "RockGroup_" + FString::FromInt(ActorCount);
			ActorCount++;
			USceneComponent* RockGroup = NewObject<USceneComponent>(this, *GroupName);
			RockGroup->SetupAttachment(RockRoot);
			RockGroup->SetRelativeLocation(Actor->GetActorLocation() * MapProportion);
			RockGroup->SetRelativeRotation(Actor->GetActorRotation());
			RockGroup->SetRelativeScale3D(Actor->GetActorScale3D());
			RockGroup->CreationMethod = EComponentCreationMethod::Instance;
			RockGroup->RegisterComponent();
			AddInstanceComponent(RockGroup);
			
			TArray<AStaticMeshActor*> StaticMeshActors;
			UsedLevel->ForEachActorInLevelInstance(Cast<ILevelInstanceInterface>(Actor), [&StaticMeshActors](AActor* LevelActor)
			{
				if (LevelActor->IsA(AStaticMeshActor::StaticClass()))
				{
					AStaticMeshActor* StaticMeshActor = Cast<AStaticMeshActor>(LevelActor);
					StaticMeshActors.Add(StaticMeshActor);
				}
				return true;
			});
			NEON_UE_LOG(this, LogNeonPCG, Log, TEXT("[PCG Large Map] Rock Mesh Count:%d"), StaticMeshActors.Num())
			for (AStaticMeshActor* StaticMeshActor : StaticMeshActors)
			{
				FString MeshName = "RockMesh_" + FString::FromInt(MeshCount);
				UStaticMeshComponent* RockMesh = NewObject<UStaticMeshComponent>(this, *MeshName);
				RockMesh->SetupAttachment(RockRoot);
				RockMesh->SetRelativeLocation(StaticMeshActor->GetActorLocation() * MapProportion);
				RockMesh->SetRelativeRotation(StaticMeshActor->GetActorRotation());
				RockMesh->SetRelativeScale3D(StaticMeshActor->GetActorScale3D() * MapProportion);
				RockMesh->SetStaticMesh(StaticMeshActor->GetStaticMeshComponent()->GetStaticMesh());
				for (int i = 0; i < StaticMeshActor->GetStaticMeshComponent()->GetNumMaterials(); i++)
					RockMesh->SetMaterial(i, StaticMeshActor->GetStaticMeshComponent()->GetMaterial(i));
				RockMesh->CreationMethod = EComponentCreationMethod::Instance;
				RockMesh->AttachToComponent(RockGroup, FAttachmentTransformRules::KeepWorldTransform);
				RockMesh->RegisterComponent();
				AddInstanceComponent(RockMesh);
				MeshCount++;
			}
		}
		GEditor->RedrawLevelEditingViewports();
		RerunConstructionScripts();
	}
#endif
}

void ALargeMapGenerator::CaptureRockNormalMask()
{
	TryGetLevelName();
	TryGetSavePath();
#if WITH_EDITOR
	if (RockCapture->TextureTarget)
	{
		if (!BlackMat || !NormalTSMat)
		{
			NEON_UE_LOG(this, LogNeonPCG, Error, TEXT("[PCG Large Map] Key Material is no assigned!"))
			return;
		}
		
		// Back up large map original material and set up material for capture
		UMaterialInterface* MapOriginMaterial = LargeMapMesh->GetMaterial(0);
		LargeMapMesh->SetMaterial(0, BlackMat);
		
		TArray<USceneComponent*> Components;
		RockRoot->GetChildrenComponents(true, Components);
		for (USceneComponent* Component : Components)
		{
			if (UStaticMeshComponent* Rock = Cast<UStaticMeshComponent>(Component))
			{
				for (int32 i = 0; i < Rock->GetNumMaterials(); i++)
				{
					Rock->SetMaterial(i, NormalTSMat);
				}
			}
		}

		RockCapture->CaptureScene();
		NEON_UE_LOG(this, LogNeonPCG, Log, TEXT("[PCG Large Map] RockNormaMap is captured!"))

		// create static texture to store result
		FString RockNormalMaskName = "T_" + LevelName + "_R";

		TArray<FColor> PixelData;
		FTextureRenderTargetResource* RTResource = RockCapture->TextureTarget->GameThread_GetRenderTargetResource();
		if (!RTResource)
		{
			NEON_UE_LOG(this, LogNeonPCG, Error, TEXT("[PCG Large Map] Failed to get RT resource!"))
			return;
		}
		
		FIntRect Rect(0, 0, RockCapture->TextureTarget->SizeX, RockCapture->TextureTarget->SizeY);
		if (!RTResource->ReadPixels(PixelData, FReadSurfaceDataFlags(), Rect))
		{
			NEON_UE_LOG(this, LogNeonPCG, Error, TEXT("[PCG Large Map] Failed to read pixels!"))
			return;
		}

		FString PackageName = SavePath + "/" + RockNormalMaskName;
		UPackage* Package = CreatePackage(*PackageName);
		if (!Package)
		{
			NEON_UE_LOG(this, LogNeonPCG, Error, TEXT("[PCG Large Map] Failed to create package!"))
			return;
		}
		Package->FullyLoad();
		//UKismetRenderingLibrary::RenderTargetCreateStaticTexture2DEditorOnly(RockCapture->TextureTarget, RockNormalMaskName, TC_Normalmap);
		UTexture2D* NewTexture = NewObject<UTexture2D>(Package, *RockNormalMaskName, RF_Public | RF_Standalone | RF_MarkAsRootSet);
		if (!NewTexture)
		{
			NEON_UE_LOG(this, LogNeonPCG, Error, TEXT("[PCG Large Map] Failed to create texture!"))
			return;
		}

		NewTexture->AddToRoot();
		NewTexture->Source.Init(RockCapture->TextureTarget->SizeX, RockCapture->TextureTarget->SizeY, 1, 1, TSF_BGRA8);
		uint8* MipData = NewTexture->Source.LockMip(0);
		if (!MipData)
		{
			NEON_UE_LOG(this, LogNeonPCG, Error, TEXT("[PCG Large Map] Failed to lock mip data"));
			NewTexture->RemoveFromRoot();
			return;
		}

		FMemory::Memcpy(MipData, PixelData.GetData(), PixelData.Num() * sizeof(FColor));
		NewTexture->Source.UnlockMip(0);
		NewTexture->SRGB = false;
		NewTexture->CompressionSettings = TC_Normalmap;
		NewTexture->Filter = TF_Default;

		NewTexture->UpdateResource();
		NewTexture->MarkPackageDirty();

		FString FilePath = FPackageName::LongPackageNameToFilename(PackageName, FPackageName::GetAssetPackageExtension());
		FSavePackageArgs SavePackageArgs;
		SavePackageArgs.TopLevelFlags = RF_Public | RF_Standalone;
		SavePackageArgs.bForceByteSwapping = true;
		SavePackageArgs.bWarnOfLongFilename = true;
		SavePackageArgs.SaveFlags = SAVE_NoError;

		bool bSaved = UPackage::SavePackage(Package, NewTexture, *FilePath, SavePackageArgs);
		if (!bSaved)
		{
			NEON_UE_LOG(this, LogNeonPCG, Error, TEXT("[PCG Large Map] Failed to save texture!"))
			NewTexture->RemoveFromRoot();
			return;
		}

		FAssetRegistryModule::AssetCreated(NewTexture);
		RockNormalMask = NewTexture;
		NEON_UE_LOG(this, LogNeonPCG, Log, TEXT("[PCG Large Map] Texture saved!"))
		NewTexture->RemoveFromRoot();

		// Reduce all materials
		for (USceneComponent* Component : Components)
		{
			Component->DestroyComponent();
		}
		LargeMapMesh->SetMaterial(0,MapOriginMaterial);
		GenerateRock();
	}
	else
		NEON_UE_LOG(this, LogNeonPCG, Error, TEXT("[PCG Large Map] RockNormalMask is no assigned!"))
#endif
}

void ALargeMapGenerator::GenerateMeshFromHeightmap(UTexture2D* Tex)
{
	if (!LargeMapMesh)
		return;
	HeightValue.Empty();
	
	#if WITH_EDITOR
		NEON_UE_LOG(this, LogNeonPCG, Warning, TEXT("[PCG Large Map] Tex is not assigned or only in GPU! Try to get from Landscape directly!"))
		GetCurrentLevelLandscapeHeight(false, HeightValue); // Width & Height will be set here
	#else
	if (!Tex)
	{
		NEON_UE_LOG(this, LogNeonPCG, Error, TEXT("[PCG Large Map] Tex is not assigned!"))
		return;
		
	}else
	{
		NEON_UE_LOG(this, LogNeonPCG, Log, TEXT("[PCG Large Map] Get HeightValue from Tex!"))
		Tex->UpdateResource();
		LoadHeightMapData(Tex, false, HeightValue); // Width & Height will be set here
	}
	#endif
	if (HeightValue.Num() == 0)
		return;
	
	TArray<FVector> Vertices;
	TArray<int32> Triangles;
	TArray<FVector2D> UVs;
	TArray<FColor> Colors;
	TArray<FVector> Normals;
	TArray<FProcMeshTangent> Tangents;

	float MeshSize = LandscapeSize * MapProportion;
	float MeshMax = MeshSize / 2;
	float MeshMin = -1 * MeshMax;

	for (int32 y = 0; y <= MeshSubdivision; y++)
	{
		for (int32 x = 0; x <= MeshSubdivision; x++)
		{
			float PosX = static_cast<float>(x) / static_cast<float>(MeshSubdivision);
			float PosY = static_cast<float>(y) / static_cast<float>(MeshSubdivision);
			UVs.Add(FVector2D(PosX, PosY));
			
			PosX = FMath::Lerp(MeshMin, MeshMax, PosX);
			PosY = FMath::Lerp(MeshMin, MeshMax, PosY);
			float PosZ = HeightValue[y * (MeshSubdivision + 1) + x];
			Vertices.Add(FVector(PosX, PosY, PosZ));
		}
	}

	for (int32 y = 0; y < MeshSubdivision; y++)
	{
		for (int32 x = 0; x < MeshSubdivision; x++)
		{
			int32 IndexLT = y * (MeshSubdivision + 1) + x;
			int32 IndexRT = IndexLT+ 1;
			int32 IndexLB = IndexRT + MeshSubdivision;
			int32 IndexRB = IndexLB + 1;
			Triangles.Add(IndexLT);	Triangles.Add(IndexLB);	Triangles.Add(IndexRT);
			Triangles.Add(IndexRT);	Triangles.Add(IndexLB); Triangles.Add(IndexRB);
		}
	}
	Colors.Add(FColor::White);
	// Use full size landscape normals which stored in Normalmap
	Normals.Add(FVector(0, 0, 1));
	Tangents.Add(FProcMeshTangent(1, 0, 0));

	LargeMapMesh->CreateMeshSection(0, Vertices, Triangles, Normals, UVs, Colors, Tangents, false);
	
}

void ALargeMapGenerator::GenerateMeshBySceneDepth()
{
	if (!LargeMapMesh || HeightValue.Num() == 0)
	{
		NEON_UE_LOG(this, LogNeonPCG, Error, TEXT("[PCG Large Map] BaseColorMap is not Captured!"))
		return;
	}
	TArray<float> MeshZValues;
	GetHeightForMesh(MeshZValues);
	
	TArray<FVector> Vertices;
	TArray<int32> Triangles;
	TArray<FVector2D> UVs;
	TArray<FColor> Colors;
	TArray<FVector> Normals;
	TArray<FProcMeshTangent> Tangents;

	float MeshSize = LandscapeSize * MapProportion;
	float MeshMax = MeshSize / 2;
	float MeshMin = -1 * MeshMax;

	for (int32 y = 0; y <= MeshSubdivision; y++)
	{
		for (int32 x = 0; x <= MeshSubdivision; x++)
		{
			float PosX = static_cast<float>(x) / static_cast<float>(MeshSubdivision);
			float PosY = static_cast<float>(y) / static_cast<float>(MeshSubdivision);
			UVs.Add(FVector2D(PosX, PosY));
			
			PosX = FMath::Lerp(MeshMin, MeshMax, PosX);
			PosY = FMath::Lerp(MeshMin, MeshMax, PosY);
			float PosZ = MeshZValues[y * (MeshSubdivision + 1) + x];
			Vertices.Add(FVector(PosX, PosY, PosZ));
		}
	}

	for (int32 y = 0; y < MeshSubdivision; y++)
	{
		for (int32 x = 0; x < MeshSubdivision; x++)
		{
			int32 IndexLT = y * (MeshSubdivision + 1) + x;
			int32 IndexRT = IndexLT+ 1;
			int32 IndexLB = IndexRT + MeshSubdivision;
			int32 IndexRB = IndexLB + 1;
			Triangles.Add(IndexLT);	Triangles.Add(IndexLB);	Triangles.Add(IndexRT);
			Triangles.Add(IndexRT);	Triangles.Add(IndexLB); Triangles.Add(IndexRB);
		}
	}
	Colors.Add(FColor::White);
	// Use full size landscape normals which stored in Normalmap
	Normals.Add(FVector(0, 0, 1));
	Tangents.Add(FProcMeshTangent(1, 0, 0));

	LargeMapMesh->CreateMeshSection(0, Vertices, Triangles, Normals, UVs, Colors, Tangents, false);

	// Convert to StaticMesh
}

void ALargeMapGenerator::GenerateNormalmapFromHeightmap(UTexture2D* Tex)
{
	
	HeightValue.Empty();
	bool bSuccess = true;
	
	#if WITH_EDITOR
		NEON_UE_LOG(this, LogNeonPCG, Warning, TEXT("Tex is not assigned! Try to get from Landscape directly!"))
		bSuccess = GetCurrentLevelLandscapeHeight(true, HeightValue); // Width & Height will be set here
	#else
	if (!Tex)
	{
		NEON_UE_LOG(this, LogNeonPCG, Error, TEXT("Tex is not assigned!"))
		return;}
	else
	{
		LoadHeightMapData(Tex, true, HeightValue); // Width & Height will be set here
	}
	#endif
	
	if (!bSuccess)
		return;

	// use for calculate only
	TArray<FVector> Vertices;
	TArray<FVector> Normals;
	
	// Prepare const value
	const float XSize = static_cast<float>(Width - 1);
	const float YSize = static_cast<float>(Height - 1);
	const float XStart = - XSize / 2.f;
	const float YStart = - YSize / 2.f;
	
	for (int32 y = 0; y < Height; y++)
	{
		for (int32 x = 0; x < Width; x++)
		{
			float PosX = XStart + x;
			float PosY = YStart + y;
			float PosZ = HeightValue[y * Width + x];
			Vertices.Add(FVector(PosX, PosY, PosZ));
		}
	}
	
	// Calculate normals
	CalculateNormalsForGrid(Vertices, Normals, Standard);
	
	// Convert normals to color
	TArray<FColor> PixelColors;
	PixelColors.SetNumUninitialized(Normals.Num()); // Fill all elements immediately 
	for (int32 i = 0; i < PixelColors.Num(); i++)
	{
		FVector Normal = Normals[i];
		uint8 R = static_cast<uint8>(FMath::Clamp<int32>(255 * (Normal.X * .5f + .5f), 0, 255));
		uint8 G = static_cast<uint8>(FMath::Clamp<int32>(255 * (Normal.Y * .5f + .5f), 0, 255));
		uint8 B = static_cast<uint8>(FMath::Clamp<int32>(255 * (Normal.Z * .5f + .5f), 0, 255));
		PixelColors[i] = FColor(R, G, B);
	}
	
#if WITH_EDITOR
	FString NormalMapName = "T_" + LevelName + "_N";
	FString PackageName = SavePath + "/" + NormalMapName;
	UPackage* Package = CreatePackage(*PackageName);
	if (!Package)
	{
		NEON_UE_LOG(this, LogNeonPCG, Error, TEXT("[PCG Large Map] Failed to create package!"))
		return;
	}
	Package->FullyLoad();

	UTexture2D* NewTexture = NewObject<UTexture2D>(Package, *NormalMapName, RF_Public | RF_Standalone | RF_MarkAsRootSet);
	if (!NewTexture)
	{
		NEON_UE_LOG(this, LogNeonPCG, Error, TEXT("[PCG Large Map] Failed to create texture!"))
		return;
	}

	NewTexture->AddToRoot();
	NewTexture->Source.Init(Width, Height, 1, 1, TSF_BGRA8);
	uint8* MipData = NewTexture->Source.LockMip(0);
	if (!MipData)
	{
		NEON_UE_LOG(this, LogNeonPCG, Error, TEXT("[PCG Large Map] Failed to lock mip data"));
		NewTexture->RemoveFromRoot();
		return;
	}
	FMemory::Memcpy(MipData, PixelColors.GetData(), PixelColors.Num() * sizeof(FColor));
	NewTexture->Source.UnlockMip(0);
	NewTexture->SRGB = false;
	NewTexture->CompressionSettings = TC_Normalmap;
	NewTexture->Filter = TF_Default;
	NewTexture->LODGroup = TEXTUREGROUP_WorldNormalMap;

	NewTexture->UpdateResource();
	NewTexture->MarkPackageDirty();

	FString FilePath = FPackageName::LongPackageNameToFilename(PackageName, FPackageName::GetAssetPackageExtension());
	FSavePackageArgs SavePackageArgs;
	SavePackageArgs.TopLevelFlags = RF_Public | RF_Standalone;
	SavePackageArgs.bForceByteSwapping = true;
	SavePackageArgs.bWarnOfLongFilename = true;
	SavePackageArgs.SaveFlags = SAVE_NoError;

	bool bSaved = UPackage::SavePackage(Package, NewTexture, *FilePath, SavePackageArgs);
	if (!bSaved)
	{
		NEON_UE_LOG(this, LogNeonPCG, Error, TEXT("[PCG Large Map] Failed to save texture!"))
		NewTexture->RemoveFromRoot();
		return;
	}

	FAssetRegistryModule::AssetCreated(NewTexture);
	NormalMap = NewTexture;
	NEON_UE_LOG(this, LogNeonPCG, Log, TEXT("[PCG Large Map] Texture saved!"))
	NewTexture->RemoveFromRoot();
#endif
}

void ALargeMapGenerator::LoadHeightMapData(UTexture2D* Tex, bool FullSize, TArray<float>& OutHeightValue)
{
	if (!Tex)
	{
		NEON_UE_LOG(this, LogNeonPCG, Warning, TEXT("[PCG Large Map] Height map cannot read!"))
		return;
	}
	FTexture2DMipMap* MipMap = &Tex->GetPlatformData()->Mips[0];
	FByteBulkData* TexData = &MipMap->BulkData;
	const uint8* RawData = static_cast<const uint8*>(TexData->LockReadOnly());
	if (Tex->GetPixelFormat() != PF_G16)
	{
		NEON_UE_LOG(this, LogNeonPCG, Warning, TEXT("[PCG Large Map] Wrong format of height map!"))
		return;
	}
	const uint16* DataAsUint16 = reinterpret_cast<const uint16*>(RawData);
	Width = Tex->GetSizeX(); // should be 2017
	Height = Tex->GetSizeY(); // should be 2017
	NEON_UE_LOG(this, LogNeonPCG, Log, TEXT("[PCG Large Map] Data.Num: %d, Data.Size: %lld"), TexData->GetElementCount(), TexData->GetElementSize());
	if (FullSize)
	{
		for (int32 i = 0; i < Width * Height; i++)
		{
			// use original scale for calculate normals
			OutHeightValue.Add((DataAsUint16[i] / 65535.f - .5f) * StandardHeight * 0.01);
		}
	}
	else
	{
		for (int32 y = 0; y <= MeshSubdivision; y++)
		{
			for (int32 x = 0; x <= MeshSubdivision; x++)
			{
				float PosX = float(x) / float(MeshSubdivision);
				int32 MaxWidthIndex = Width - 1;
				float AttachX = PosX * MaxWidthIndex;
				int32 AttachXLeft = FMath::FloorToInt(AttachX);
				int32 AttachXRight = (AttachXLeft + 1) > MaxWidthIndex ? MaxWidthIndex : (AttachXLeft + 1);
				float XLerpAlpha = AttachX - AttachXLeft;

				float PosY = float(y) / float(MeshSubdivision);
				int32 MaxHeightIndex = Height - 1;
				float AttachY = PosY * MaxHeightIndex;
				int32 AttachYTop = FMath::FloorToInt(AttachY);
				int32 AttachYBottom = (AttachYTop + 1) > MaxHeightIndex ? MaxHeightIndex : (AttachYTop + 1);
				float YLerpAlpha = AttachY - AttachYTop;

				int32 IndexLT = (AttachYTop * Width + AttachXLeft);
				int32 IndexRT = (AttachYTop * Width + AttachXRight);
				int32 IndexLB = (AttachYBottom * Width + AttachXLeft);
				int32 IndexRB = (AttachYBottom * Width + AttachXRight);

				float ValueLT = DataAsUint16[IndexLT] / 65535.f;
				float ValueRT = DataAsUint16[IndexRT] / 65535.f;
				float ValueLB = DataAsUint16[IndexLB] / 65535.f;
				float ValueRB = DataAsUint16[IndexRB] / 65535.f;
			
				float GrayValue = FMath::Lerp(FMath::Lerp(ValueLT, ValueRT, XLerpAlpha),
					FMath::Lerp(ValueLB, ValueRB, XLerpAlpha), YLerpAlpha);
				// use real size (except for height, which will apply on mesh scale) for generate mesh
				OutHeightValue.Add((GrayValue - .5f) * StandardHeight * MapProportion);
			}
		}
	}
	TexData->Unlock();
}

#if WITH_EDITOR
bool ALargeMapGenerator::GetCurrentLevelLandscapeHeight(bool FullSize, TArray<float>& OutHeightValue)
{
	if (!HeightDataExtractor)
	{
		NEON_UE_LOG(this, LogNeonPCG, Error, TEXT("[PCG Large Map] Height Data Extractor is not assigned!"))
		return false;
	}
	
	if (HeightDataExtractor->HeightData.Num() == 0)
		HeightDataExtractor->ExportCurrentLevelHeightData();
	Width = HeightDataExtractor->Width;
	Height = HeightDataExtractor->Height;
	TArray<uint16> DataAsUint16 = HeightDataExtractor->HeightData; 
	int32 Num = DataAsUint16.Num();
	if (FullSize)
	{
		for (int32 i = 0; i < Num; i++)
		{
			OutHeightValue.Add((DataAsUint16[i] / 65535.f - .5f) * StandardHeight * 0.01);
		}
	}
	else
	{
		for (int32 y = 0; y <= MeshSubdivision; y++)
		{
			for (int32 x = 0; x <= MeshSubdivision; x++)
			{
				float PosX = float(x) / float(MeshSubdivision);
				int32 MaxWidthIndex = Width - 1;
				float AttachX = PosX * MaxWidthIndex;
				int32 AttachXLeft = FMath::FloorToInt(AttachX);
				int32 AttachXRight = (AttachXLeft + 1) > MaxWidthIndex ? MaxWidthIndex : (AttachXLeft + 1);
				float XLerpAlpha = AttachX - AttachXLeft;

				float PosY = float(y) / float(MeshSubdivision);
				int32 MaxHeightIndex = Height - 1;
				float AttachY = PosY * MaxHeightIndex;
				int32 AttachYTop = FMath::FloorToInt(AttachY);
				int32 AttachYBottom = (AttachYTop + 1) > MaxHeightIndex ? MaxHeightIndex : (AttachYTop + 1);
				float YLerpAlpha = AttachY - AttachYTop;

				int32 IndexLT = (AttachYTop * Width + AttachXLeft);
				int32 IndexRT = (AttachYTop * Width + AttachXRight);
				int32 IndexLB = (AttachYBottom * Width + AttachXLeft);
				int32 IndexRB = (AttachYBottom * Width + AttachXRight);

				float ValueLT = DataAsUint16[IndexLT] / 65535.f;
				float ValueRT = DataAsUint16[IndexRT] / 65535.f;
				float ValueLB = DataAsUint16[IndexLB] / 65535.f;
				float ValueRB = DataAsUint16[IndexRB] / 65535.f;
			
				float GrayValue = FMath::Lerp(FMath::Lerp(ValueLT, ValueRT, XLerpAlpha),
					FMath::Lerp(ValueLB, ValueRB, XLerpAlpha), YLerpAlpha);
				// use real size (except for height, which will apply on mesh scale) for generate mesh
				OutHeightValue.Add((GrayValue - .5f) * StandardHeight * MapProportion);
			}
		}
	}
	NEON_UE_LOG(this, LogNeonPCG, Log, TEXT("[PCG Large Map] HeightValue Init: %d"), OutHeightValue.Num())
	return true;
}

UStaticMesh* ALargeMapGenerator::ProcMeshConvertStaticMesh()
{
	const FString MeshName = "SM_LargeMap_" + LevelName;
	const FString PackageName = SavePath + "/" + MeshName;
	UPackage* Package = CreatePackage(*PackageName);

	UStaticMesh* StaticMesh = NewObject<UStaticMesh>(Package, *MeshName, RF_Public | RF_Standalone);
	StaticMesh->bAllowCPUAccess = true;
	StaticMesh->NeverStream = true;
	StaticMesh->InitResources();
	StaticMesh->SetLightingGuid();
	UStaticMeshDescription* StaticMeshDescription = StaticMesh->CreateStaticMeshDescription();
	StaticMeshDescription->SetMeshDescription(BuildMeshDescription(LargeMapMesh));
	StaticMesh->BuildFromStaticMeshDescriptions({StaticMeshDescription}, false);
	StaticMesh->SetStaticMaterials({FStaticMaterial(LargeMapMat)});
	StaticMesh->PostEditChange();
	StaticMesh->MarkPackageDirty();

	FAssetRegistryModule::AssetCreated(StaticMesh);

	return StaticMesh;
}
#endif

void ALargeMapGenerator::GetHeightForMesh(TArray<float>& OutMeshZValue)
{
	Width = LandscapeSize / 100 + 1;
	Height = LandscapeSize / 100 + 1;
	for (int32 y = 0; y <= MeshSubdivision; y++)
	{
		for (int32 x = 0; x <= MeshSubdivision; x++)
		{
			float PosX = float(x) / float(MeshSubdivision);
			int32 MaxWidthIndex = Width - 1;
			float AttachX = PosX * MaxWidthIndex;
			int32 AttachXLeft = FMath::FloorToInt(AttachX);
			int32 AttachXRight = (AttachXLeft + 1) > MaxWidthIndex ? MaxWidthIndex : (AttachXLeft + 1);
			float XLerpAlpha = AttachX - AttachXLeft;

			float PosY = float(y) / float(MeshSubdivision);
			int32 MaxHeightIndex = Height - 1;
			float AttachY = PosY * MaxHeightIndex;
			int32 AttachYTop = FMath::FloorToInt(AttachY);
			int32 AttachYBottom = (AttachYTop + 1) > MaxHeightIndex ? MaxHeightIndex : (AttachYTop + 1);
			float YLerpAlpha = AttachY - AttachYTop;

			int32 IndexLT = (AttachYTop * Width + AttachXLeft);
			int32 IndexRT = (AttachYTop * Width + AttachXRight);
			int32 IndexLB = (AttachYBottom * Width + AttachXLeft);
			int32 IndexRB = (AttachYBottom * Width + AttachXRight);

			float ValueLT = HeightValue[IndexLT];
			float ValueRT = HeightValue[IndexRT];
			float ValueLB = HeightValue[IndexLB];
			float ValueRB = HeightValue[IndexRB];
			
			float AvgHeight = FMath::Lerp(FMath::Lerp(ValueLT, ValueRT, XLerpAlpha),
				FMath::Lerp(ValueLB, ValueRB, XLerpAlpha), YLerpAlpha);
			// use real size (except for height, which will apply on mesh scale) for generate mesh
			OutMeshZValue.Add(AvgHeight * MapProportion);
		}
	}
}

void ALargeMapGenerator::CalculateNormalsForGrid(TArray<FVector> InVertices, TArray<FVector>& OutNormals, ETexNormalsQuality Quality)
{
	/*
	 * Use the average normal of all meshes that hold the vertex
	 * as that vertex's normal.
	 * 
	 * Quality settings:
	 *    Low       Standard        High         Epic
	 *     2        1---2        1---2---3      1-2-3
	 *   / | \      | \ | \      | \ | / |     / \|/ \
	 * 4---5---6    4---5---6    4---5---6    4---5---6
	 *   \ | /        \ | \ |    | / | \ |     \ /|\ /
	 *     8            8---9    7---8---9      7-8-9
	 *
	 * Standard will represent the real mesh normal
	 */
	
	for (int32 y = 0; y < Height; y++)
	{
		for (int32 x = 0; x < Width; x++)
		{
			int32 Index5 = y * Width + x;
			int32 Index2 = y != 0 ? Index5 - Width : -1;
			int32 Index4 = x != 0 ?Index5 - 1 : -1;
			int32 Index6 = x != Width - 1 ? Index5 + 1 : -1;
			int32 Index8 = y != Height - 1 ? Index5 + Width : -1;
			if (Quality == Standard)
			{
				int32 Index1 = (x != 0 && y != 0) ? Index2 - 1 : -1;
				int32 Index9 = (x != Width - 1 && y != Height - 1) ? Index8 + 1 : -1;

				FVector t1 = Index2 < 0 ? FVector::ZeroVector : (InVertices[Index2] - InVertices[Index5]).GetSafeNormal();
				FVector t2 = Index6 < 0 ? FVector::ZeroVector : (InVertices[Index6] - InVertices[Index5]).GetSafeNormal();
				FVector t3 = Index9 < 0 ? FVector::ZeroVector : (InVertices[Index9] - InVertices[Index5]).GetSafeNormal();
				FVector t4 = Index8 < 0 ? FVector::ZeroVector : (InVertices[Index8] - InVertices[Index5]).GetSafeNormal();
				FVector t5 = Index4 < 0 ? FVector::ZeroVector : (InVertices[Index4] - InVertices[Index5]).GetSafeNormal();
				FVector t6 = Index1 < 0 ? FVector::ZeroVector : (InVertices[Index1] - InVertices[Index5]).GetSafeNormal();
				FVector normal = FVector::ZeroVector;
				if (t1 != FVector::ZeroVector && t2 != FVector::ZeroVector)
					normal += FVector::CrossProduct(t1, t2).GetSafeNormal();
				if (t2 != FVector::ZeroVector && t3 != FVector::ZeroVector)
					normal += FVector::CrossProduct(t2, t3).GetSafeNormal();
				if (t3 != FVector::ZeroVector && t4 != FVector::ZeroVector)
					normal += FVector::CrossProduct(t3, t4).GetSafeNormal();
				if (t4 != FVector::ZeroVector && t5 != FVector::ZeroVector)
					normal += FVector::CrossProduct(t4, t5).GetSafeNormal();
				if (t5 != FVector::ZeroVector && t6 != FVector::ZeroVector)
					normal += FVector::CrossProduct(t5, t6).GetSafeNormal();
				if (t6 != FVector::ZeroVector && t1 != FVector::ZeroVector)
					normal += FVector::CrossProduct(t6, t1).GetSafeNormal();
				normal = normal.GetSafeNormal();
				OutNormals.Add(normal);
			}
			else if(Quality == Low)
			{
				FVector t1 = Index2 < 0 ? FVector::ZeroVector : (InVertices[Index2] - InVertices[Index5]).GetSafeNormal();
				FVector t2 = Index6 < 0 ? FVector::ZeroVector : (InVertices[Index6] - InVertices[Index5]).GetSafeNormal();
				FVector t3 = Index8 < 0 ? FVector::ZeroVector : (InVertices[Index8] - InVertices[Index5]).GetSafeNormal();
				FVector t4 = Index4 < 0 ? FVector::ZeroVector : (InVertices[Index4] - InVertices[Index5]).GetSafeNormal();
				FVector normal = FVector::ZeroVector;
				if (t1 != FVector::ZeroVector && t2 != FVector::ZeroVector)
					normal += FVector::CrossProduct(t1, t2).GetSafeNormal();
				if (t2 != FVector::ZeroVector && t3 != FVector::ZeroVector)
					normal += FVector::CrossProduct(t2, t3).GetSafeNormal();
				if (t3 != FVector::ZeroVector && t4 != FVector::ZeroVector)
					normal += FVector::CrossProduct(t3, t4).GetSafeNormal();
				if (t4 != FVector::ZeroVector && t1 != FVector::ZeroVector)
					normal += FVector::CrossProduct(t4, t1).GetSafeNormal();
				OutNormals.Add(normal.GetSafeNormal());
			}
			else if (Quality == High)
			{
				int32 Index1 = (x != 0 && y != 0) ? Index2 - 1 : -1;
				int32 Index3 = (x != Width -1 && y != 0) ? Index2 + 1 : -1;
				int32 Index9 = (x != Width - 1 && y != Height - 1) ? Index8 + 1 : -1;
				int32 Index7 = (x != 0 && y != Height - 1) ? Index8 - 1 : -1;

				FVector t1 = Index2 < 0 ? FVector::ZeroVector : (InVertices[Index2] - InVertices[Index5]).GetSafeNormal();
				FVector t2 = Index3 < 0 ? FVector::ZeroVector : (InVertices[Index3] - InVertices[Index5]).GetSafeNormal();
				FVector t3 = Index6 < 0 ? FVector::ZeroVector : (InVertices[Index6] - InVertices[Index5]).GetSafeNormal();
				FVector t4 = Index9 < 0 ? FVector::ZeroVector : (InVertices[Index9] - InVertices[Index5]).GetSafeNormal();
				FVector t5 = Index8 < 0 ? FVector::ZeroVector : (InVertices[Index8] - InVertices[Index5]).GetSafeNormal();
				FVector t6 = Index7 < 0 ? FVector::ZeroVector : (InVertices[Index7] - InVertices[Index5]).GetSafeNormal();
				FVector t7 = Index4 < 0 ? FVector::ZeroVector : (InVertices[Index4] - InVertices[Index5]).GetSafeNormal();
				FVector t8 = Index1 < 0 ? FVector::ZeroVector : (InVertices[Index1] - InVertices[Index5]).GetSafeNormal();
				FVector normal = FVector::ZeroVector;
				if (t1 != FVector::ZeroVector && t2 != FVector::ZeroVector)
					normal += FVector::CrossProduct(t1, t2).GetSafeNormal();
				if (t2 != FVector::ZeroVector && t3 != FVector::ZeroVector)
					normal += FVector::CrossProduct(t2, t3).GetSafeNormal();
				if (t3 != FVector::ZeroVector && t4 != FVector::ZeroVector)
					normal += FVector::CrossProduct(t3, t4).GetSafeNormal();
				if (t4 != FVector::ZeroVector && t5 != FVector::ZeroVector)
					normal += FVector::CrossProduct(t4, t5).GetSafeNormal();
				if (t5 != FVector::ZeroVector && t6 != FVector::ZeroVector)
					normal += FVector::CrossProduct(t5, t6).GetSafeNormal();
				if (t6 != FVector::ZeroVector && t7 != FVector::ZeroVector)
					normal += FVector::CrossProduct(t6, t7).GetSafeNormal();
				if (t7 != FVector::ZeroVector && t1 != FVector::ZeroVector)
					normal += FVector::CrossProduct(t7, t8).GetSafeNormal();
				if (t8 != FVector::ZeroVector && t1 != FVector::ZeroVector)
					normal += FVector::CrossProduct(t8, t1).GetSafeNormal();
				OutNormals.Add(normal.GetSafeNormal());
			}
			else // Quality == Epic
			{
				// TODO
			}
		}
	}
}

// Require Width and Height! Must initialize them before calling this function
void ALargeMapGenerator::InitializeTexture(ETexType Type)
{
	// Create Dynamic Texture Object
	if (Type == Normal)
	{
		if (!NormalMap)
		{
			NormalMap = UTexture2D::CreateTransient(Width, Height, PF_B8G8R8A8);
			NormalMap->CompressionSettings = TC_Normalmap;
			NormalMap->SRGB = false;
			NormalMap->Filter = TF_Default;
			NormalMap->LODGroup = TEXTUREGROUP_WorldNormalMap;
			//NormalMap->MipGenSettings = TMGS_FromTextureGroup;
			FString NormalMapName = "T_" + LevelName + "_N";
			NormalMap->Rename(*NormalMapName);
			NEON_UE_LOG(this, LogNeonPCG, Log, TEXT("[PCG Large Map] NormalMap Created!"))
		}
		else
		{
			if (NormalMap->GetSizeX() != Width || NormalMap->GetSizeY() != Height)
			{
				NormalMap->GetPlatformData()->SizeX = Width;
				NormalMap->GetPlatformData()->SizeY = Height;
				NEON_UE_LOG(this, LogNeonPCG, Log, TEXT("[PCG Large Map] Update NormalMap Size!"))
			}
			if (NormalMap->GetPixelFormat() != PF_B8G8R8A8 || NormalMap->GetPixelFormat() != PF_R8G8B8A8)
			{
				NormalMap->GetPlatformData()->PixelFormat = PF_B8G8R8A8;
				NEON_UE_LOG(this, LogNeonPCG, Log, TEXT("[PCG Large Map] Update NormalMap Format!"))
			}
			if (NormalMap->CompressionSettings != TC_Normalmap)
				NormalMap->CompressionSettings = TC_Normalmap;
			if (NormalMap->SRGB)
				NormalMap->SRGB = false;
			if (NormalMap->Filter != TF_Default)
				NormalMap->Filter = TF_Default;
		}
		NormalMap->UpdateResource();
		NEON_UE_LOG(this, LogNeonPCG, Log, TEXT("[PCG Large Map] NormalMap Initialized!"))
	}
	else if (Type == ETexType::Height)
	{
		if (!HeightMap)
		{
			HeightMap = UTexture2D::CreateTransient(Width, Height, PF_G16);
			HeightMap->CompressionSettings = TC_Grayscale;
			HeightMap->SRGB = false;
			HeightMap->Filter = TF_Default;
			HeightMap->LODGroup = TEXTUREGROUP_World;
			//HeightMap->MipGenSettings = TMGS_FromTextureGroup;
			FString HeightMapName = "T_" + LevelName + "_H";
			HeightMap->Rename(*HeightMapName);
			NEON_UE_LOG(this, LogNeonPCG, Log, TEXT("[PCG Large Map] HeightMap Created!"))
		}
		else
		{
			if (HeightMap->GetSizeX() != Width || HeightMap->GetSizeY() != Height)
			{
				HeightMap->GetPlatformData()->SizeX = Width;
				HeightMap->GetPlatformData()->SizeY = Height;
				NEON_UE_LOG(this, LogNeonPCG, Log, TEXT("[PCG Large Map] Update HeightMap Size!"))
			}
			if (HeightMap->GetPixelFormat() != PF_G16 || NormalMap->GetPixelFormat() != PF_R16F)
			{
				HeightMap->GetPlatformData()->PixelFormat = PF_G16;
				NEON_UE_LOG(this, LogNeonPCG, Log, TEXT("[PCG Large Map] Update HeightMap Format!"))
			}
			if (HeightMap->CompressionSettings != TC_Grayscale)
				HeightMap->CompressionSettings = TC_Grayscale;
			if (HeightMap->SRGB)
				HeightMap->SRGB = false;
			if (HeightMap->Filter != TF_Default)
				HeightMap->Filter = TF_Default;
		}
		HeightMap->UpdateResource();
		NEON_UE_LOG(this, LogNeonPCG, Log, TEXT("[PCG Large Map] HeightMap Initialized!"))
	}
	else // Type = BaseColor
	{
		if (!SceneCapture->TextureTarget)
		{
			NEON_UE_LOG(this, LogNeonPCG, Warning, TEXT("[PCG Large Map] BaseColorMap RenderTarget is not assigned!"))
			return;
		}
		int32 RTWidth = SceneCapture->TextureTarget->SizeX;
		int32 RTHeight = SceneCapture->TextureTarget->SizeY;
		if (!BaseColorMap)
		{
			
			BaseColorMap = UTexture2D::CreateTransient(RTWidth, RTHeight, PF_DXT1);
			BaseColorMap->CompressionSettings = TC_Default;
			BaseColorMap->SRGB = true;
			BaseColorMap->Filter = TF_Default;
			FString BaseColorMapName = "T_" + LevelName + "_B";
			BaseColorMap->Rename(*BaseColorMapName);
			NEON_UE_LOG(this, LogNeonPCG, Log, TEXT("[PCG Large Map] BaseColorMap Created!"))
		}
		else
		{
			if (BaseColorMap->GetSizeX() != RTWidth || BaseColorMap->GetSizeY() != RTHeight)
			{
				BaseColorMap->GetPlatformData()->SizeX = RTWidth;
				BaseColorMap->GetPlatformData()->SizeY = RTHeight;
				NEON_UE_LOG(this, LogNeonPCG, Log, TEXT("[PCG Large Map] Update BaseColorMap Size!"))
			}
			if (BaseColorMap->GetPixelFormat() != PF_DXT1)
			{
				BaseColorMap->GetPlatformData()->PixelFormat = PF_DXT1;
				NEON_UE_LOG(this, LogNeonPCG, Log, TEXT("[PCG Large Map] Update BaseColorMap Format!"))
			}
			if (BaseColorMap->CompressionSettings != TC_Default)
				BaseColorMap->CompressionSettings = TC_Default;
			if (!BaseColorMap->SRGB)
				BaseColorMap->SRGB = true;
			if (BaseColorMap->Filter != TF_Default)
				BaseColorMap->Filter = TF_Default;
		}
		NEON_UE_LOG(this, LogNeonPCG, Log, TEXT("[PCG Large Map] BaseColorMap Setup!"))
	}
}

void ALargeMapGenerator::UpdateNormalMap(TArray<FColor>& PixelData)
{
	if (!NormalMap)
	{
		NEON_UE_LOG(this, LogNeonPCG, Error, TEXT("[PCG Large Map] NormalMap does not exist!"))
		return;
	}

	FTexture2DResource* TextureResource = static_cast<FTexture2DResource*>(NormalMap->GetResource());
	ENQUEUE_RENDER_COMMAND(UpdateNormalMapCommand)
	(
		[TextureResource, PixelData, this](FRHICommandListImmediate& RHICmdList)
		{
			check(IsInRenderingThread());
			if (!TextureResource)
			{
				NEON_UE_LOG(this, LogNeonPCG, Warning, TEXT("[PCG Large Map] No TexRes"))
				return;
			}
			int32 mipIndex = 0;
			uint32 DestStride = 0;
			//FUpdateTextureRegion2D Region(0, 0, 0, 0, Width, Height);

			void* TextureData = RHICmdList.LockTexture2D(TextureResource->GetTexture2DRHI(), 0, RLM_WriteOnly, DestStride, false);
			const uint32 SrcRowSize = Width * sizeof(FColor);
			NEON_UE_LOG(this, LogNeonPCG, Log, TEXT("[PCG Large Map] Stride = %d, RowSize = %d"), DestStride, SrcRowSize)
			if (SrcRowSize == DestStride)
			{
				FMemory::Memcpy(TextureData, PixelData.GetData(), PixelData.Num() * sizeof(FColor));
			}
			else
			{
				const FColor* SrcData = PixelData.GetData();
				uint8* DestData = static_cast<uint8*>(TextureData);
				for (int32 Row = 0; Row < Height; Row++)
				{
					const void* SrcRow = &SrcData[Row * Width];
					void* DestRow = DestData + (Row * DestStride);
					FMemory::Memcpy(DestRow, SrcRow, SrcRowSize);
				}
			}
			RHICmdList.UnlockTexture2D(TextureResource->GetTexture2DRHI(), mipIndex, false);
		}
	);
	FlushRenderingCommands();
	NEON_UE_LOG(this, LogNeonPCG, Log, TEXT("[PCG Large Map] NormalMap Generated!"))
}

void ALargeMapGenerator::UpdateHeightMap(TArray<uint16>& HeightData)
{
	if (!HeightMap)
	{
		NEON_UE_LOG(this, LogNeonPCG, Error, TEXT("[PCG Large Map] HeightMap does not exist!"))
		return;
	}
	FTexture2DResource* TextureResource = static_cast<FTexture2DResource*>(HeightMap->GetResource());
	if (!TextureResource)
	{
		NEON_UE_LOG(this, LogNeonPCG, Warning, TEXT("[PCG Large Map] No TexRes"))
		return;
	}
	ENQUEUE_RENDER_COMMAND(UpdateHeightMapCommand)
	(
		[TextureResource, HeightData, this](FRHICommandListImmediate& RHICmdList)
		{

			check(IsInRenderingThread());
			
			
			int32 MipIndex = 0;
			uint32 DestStride = 0;
			
			FRHITexture* TextureRHI = TextureResource->GetTexture2DRHI();
			if (!TextureRHI)
			{
				NEON_UE_LOG(this, LogNeonPCG, Error, TEXT("[PCG Large Map] RHITexture missing"))
				return;
			}
			EPixelFormat PixelFormat = TextureRHI->GetFormat();
			if (PixelFormat != PF_G16 || PixelFormat != PF_R16F)
			{
				NEON_UE_LOG(this, LogNeonPCG, Warning, TEXT("Wrong Formate(Current Format: %d)"), (int32)PixelFormat);
			}
			void* TextureData = RHICmdList.LockTexture2D(TextureRHI, MipIndex, RLM_WriteOnly, DestStride, false);
			const uint32 SrcRowSize = Width * sizeof(uint16);
			NEON_UE_LOG(this, LogNeonPCG, Log, TEXT("[PCG Large Map] Stride = %d, RowSize = %d"), DestStride, SrcRowSize)
			if (SrcRowSize == DestStride)
			{
				FMemory::Memcpy(TextureData, HeightData.GetData(), HeightData.Num() * sizeof(uint16));
			}
			else
			{
				const uint16* SrcData = HeightData.GetData();
				uint8* DestData = static_cast<uint8*>(TextureData);
				for (int32 Row = 0; Row < Height; Row++)
				{
					const void* SrcRow = &SrcData[Row * Width];
					void* DestRow = DestData + (Row * DestStride);
					FMemory::Memcpy(DestRow, SrcRow, SrcRowSize);
				}
			}
			RHICmdList.UnlockTexture2D(TextureResource->GetTexture2DRHI(), MipIndex, false);
		}
	);
	FlushRenderingCommands();
	NEON_UE_LOG(this, LogNeonPCG, Log, TEXT("[PCG Large Map] HeightMap Generated!"))
}

void ALargeMapGenerator::SetupShowFlags(USceneCaptureComponent2D *CaptureComponent)
{
	// General
	CaptureComponent->ShowFlags.SetAntiAliasing(false);
	// CaptureComponent->ShowFlags.SetAtmosphere(false);
	CaptureComponent->ShowFlags.SetBSP(false);
	CaptureComponent->ShowFlags.SetCloud(false);
	// CaptureComponent->ShowFlags.SetDecals(false);
	CaptureComponent->ShowFlags.SetFog(false);
	CaptureComponent->ShowFlags.SetParticles(false);
	// CaptureComponent->ShowFlags.SetSkeletalMeshes(false);
	// CaptureComponent->ShowFlags.SetStaticMeshes(false);
	// CaptureComponent->ShowFlags.SetTranslucency(false);
	// Advanced
	CaptureComponent->ShowFlags.SetAllowPrimitiveAlphaHoldout(false);
	// CaptureComponent->ShowFlags.SetInstancedFoliage(false);
	// CaptureComponent->ShowFlags.SetInstancedGrass(false);
	// CaptureComponent->ShowFlags.SetInstancedStaticMeshes(false);
	CaptureComponent->ShowFlags.SetPaper2DSprites(false);
	CaptureComponent->ShowFlags.SetTemporalAA(false);
	// Post Processing
	CaptureComponent->ShowFlags.SetBloom(false);
	CaptureComponent->ShowFlags.SetEyeAdaptation(false);
	CaptureComponent->ShowFlags.SetLensDistortion(false);
	CaptureComponent->ShowFlags.SetLocalExposure(false);
	CaptureComponent->ShowFlags.SetMotionBlur(false);
	CaptureComponent->ShowFlags.SetPostProcessMaterial(false);
	CaptureComponent->ShowFlags.SetToneCurve(false);
	CaptureComponent->ShowFlags.SetTonemapper(false);
	// Lighting Components
	CaptureComponent->ShowFlags.SetDynamicShadows(false);
	// Lighting Feature
	CaptureComponent->ShowFlags.SetAmbientCubemap(false);
	CaptureComponent->ShowFlags.SetDistanceFieldAO(false);
	CaptureComponent->ShowFlags.SetLightFunctions(false);
	CaptureComponent->ShowFlags.SetLightShafts(false);
	CaptureComponent->ShowFlags.SetReflectionEnvironment(false);
	CaptureComponent->ShowFlags.SetScreenSpaceReflections(false);
	CaptureComponent->ShowFlags.SetTexturedLightProfiles(false);
	CaptureComponent->ShowFlags.SetVolumetricFog(false);
	// Hidden
	CaptureComponent->ShowFlags.SetGame(false);
	CaptureComponent->ShowFlags.SetPathTracing(false);
	CaptureComponent->ShowFlags.SetPostProcessing(false);
}

void ALargeMapGenerator::TryGetLevelName()
{
	if (LevelName.IsEmpty())
	{
	#if WITH_EDITOR
		if (GetWorld()->GetOutermost())
			LevelName = FPackageName::GetShortName(GetWorld()->GetOutermost()->GetName());
	#else
		LevelName = GetWorld()->GetName();
	#endif
		NEON_UE_LOG(this, LogNeonPCG, Log, TEXT("Fill LevelName!"))
	}
}

void ALargeMapGenerator::TryGetSavePath()
{
	if (SavePath.IsEmpty() && LargeMapMat)
	{
		SavePath = LargeMapMat->GetPackage()->GetName();
		int32 LastSlashIndex;
		if (SavePath.FindLastChar('/', LastSlashIndex))
		{
			SavePath = SavePath.Left(LastSlashIndex);
		}
		NEON_UE_LOG(this, LogNeonPCG, Log, TEXT("Fill SavePath!"))
	}
}

