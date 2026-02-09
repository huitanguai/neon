// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Landscape.h"
#include "GameFramework/Actor.h"
#include "LandscapeMapExtractor.generated.h"

UCLASS(BlueprintType, Blueprintable)
class NEONGAME_API ALandscapeMapExtractor : public AActor
{
	GENERATED_BODY()
public:
	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	TObjectPtr<ALandscape> LandscapeActor;

	TArray<uint16> HeightData;

	int32 Width;
	int32 Height;
public:	
	// Sets default values for this actor's properties
	ALandscapeMapExtractor();

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;

	
	UFUNCTION()
	static ALandscape* GetLandscapeActorInLevel(const UWorld* World);
	
#if WITH_EDITOR
	UFUNCTION(CallInEditor, BlueprintCallable)
	void ExportCurrentLevelHeightData();
#endif
};
