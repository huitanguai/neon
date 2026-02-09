// Fill out your copyright notice in the Description page of Project Settings.

#include "Engine/World.h"
#include "Map/LargeMap/LandscapeMapExtractor.h"
#include "Kismet/GameplayStatics.h"
#include "LandscapeInfo.h"
#if WITH_EDITOR
#include "LandscapeEdit.h"
#endif
#include "Tools/NeonLogSetting.h"

// Sets default values
ALandscapeMapExtractor::ALandscapeMapExtractor()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;

}

// Called when the game starts or when spawned
void ALandscapeMapExtractor::BeginPlay()
{
	Super::BeginPlay();
}

// Called every frame
void ALandscapeMapExtractor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
}

ALandscape* ALandscapeMapExtractor::GetLandscapeActorInLevel(const UWorld* World)
{
	if (!World)
	{
		NEON_UE_LOG(nullptr, LogNeonPCG, Error, TEXT("Invalid World context."));
		return nullptr;
	}
	
	ALandscape* Landscape = Cast<ALandscape>(UGameplayStatics::GetActorOfClass(World, ALandscape::StaticClass()));
	if (Landscape && Landscape->GetLandscapeInfo())
		return Landscape;
	
	NEON_UE_LOG(nullptr, LogNeonPCG, Error, TEXT("No valid Landscape Actor found in current world."));
	return nullptr;
}

#if WITH_EDITOR
void ALandscapeMapExtractor::ExportCurrentLevelHeightData()
{
	if (GetWorld())
	{
		if (!IsValid(LandscapeActor))
			LandscapeActor = GetLandscapeActorInLevel(GetWorld());
		else
		{
			NEON_UE_LOG(this, LogNeonPCG, Log, TEXT("Landscape was located"));
		}
		ULandscapeInfo* LandscapeInfo = LandscapeActor->GetLandscapeInfo();
		
		FIntRect ExportRegion;
		if (!LandscapeInfo->GetLandscapeExtent(ExportRegion))
			return;
		FLandscapeEditDataInterface LandscapeEdit(LandscapeInfo);
		//TArray<uint16> HeightData;
		Width = ExportRegion.Width() + 1;
		Height = ExportRegion.Height() + 1;
		HeightData.Empty();
		HeightData.AddZeroed(Width * Height);
		LandscapeEdit.GetHeightDataFast(ExportRegion.Min.X, ExportRegion.Min.Y, ExportRegion.Max.X, ExportRegion.Max.Y, HeightData.GetData(), 0);
		NEON_UE_LOG(this, LogNeonPCG, Log, TEXT("HeightData has been exported"));
	}
}
#endif

