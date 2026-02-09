// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "NeonNavMarkerActor.generated.h"

// 定义导航类型
UENUM(BlueprintType)
enum class ENeonNavigationRegionType : uint8
{
	Default    UMETA(DisplayName = "不作任何标记"),
	Main       UMETA(DisplayName = "主导航面"),
	Temp       UMETA(DisplayName = "临时导航面")
};

/*
* 导航预置标记点，用来在构建导航的时候标记导航区域是哪种导航面
*/
UCLASS(BlueprintType, Blueprintable, meta = (ShortTooltip = "An NeonNavMarkerActor is an object that can be placed in the world."))
class NEONGAME_API ANeonNavMarkerActor : public AActor
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	ANeonNavMarkerActor();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Region")
	ENeonNavigationRegionType NavigationRegionType = ENeonNavigationRegionType::Default;
protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;

#if WITH_EDITOR
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
#endif
	
};
