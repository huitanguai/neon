// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "AI/Navigation/NavigationTypes.h"
#include "CoreMinimal.h"
#include "GameFramework/Volume.h"
#include "GameplayTagContainer.h"
#include "NavFilters/NavigationQueryFilter.h"
#include "NeonAISpawnableInterface.h"
#include "NeonAISpawnFeedInterface.h"
#include "Math/MathFwd.h"
#include "NeonAISpawnArea.generated.h"

class ANeonAIBasePOIActor;

UCLASS(Blueprintable, ClassGroup = AI, config = NeonAI)
class NEONGAME_API ANeonAISpawnArea : public AVolume, public INeonAISpawnableInterface, public INeonAISpawnFeedInterface
{
	GENERATED_BODY()

protected:
	TMap<FNavAgentProperties, TArray<FBox>> CacheAreaValidPoints;

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spawn", meta = (Categories = "Quest,Spawn"))
	FGameplayTag SpawnableTag;

	FGameplayTag _PrevSpawnableTag;

	//是否被激活状态
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn")
	uint8				bIsActive : 1 = true;

	//是否盒体形状
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn")
	uint8				bIsBoxSpawn : 1 = false;

	//是否盒体形状
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn")
	float				ZOffset = 20;

	////检测可达点次数
	//UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn")
	//float				CheckReachablePointCount = 4;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn")
	float				CheckReachablePointRadius = 300;

	UPROPERTY(EditAnywhere, Category = "Spawn")
	FColor SpawnAreaBrushColor = FColor::Blue;

	// 是否过滤非主导航面
	UPROPERTY(EditAnywhere, Category = "Region Filter")
	bool bFilterByMainRegion = true;

	// 是否允许临时导航面
	UPROPERTY(EditAnywhere, Category = "Region Filter", meta = (EditCondition = "bFilterByMainRegion", EditConditionHides))
	bool bAllowTempRegion = false;

	//UPROPERTY(EditAnywhere, Category = "Spawn")
	//TObjectPtr<AActor> TestSpawnPoint = nullptr;
private:
	UPROPERTY()
	int32 LastValidPointsIndex = INDEX_NONE;

	//static const TWeakObjectPtr<ANavigationData> NullWeakPtr;

public:	
	// Sets default values for this actor's properties
	ANeonAISpawnArea(const FObjectInitializer& ObjectInitializer);

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;
public:	
	// Called every frame
	//virtual void Tick(float DeltaTime) override;

	virtual void PostLoad() override;

	virtual FColor GetWireColor() const override;
protected:
	virtual void InitAreaValidPoints(const FNavAgentProperties& AgentProperties = FNavAgentProperties::DefaultProperties);
public:
	virtual bool GetAreaValidRandomPoints(FVector& OutValidPoints, const FNavAgentProperties& AgentProperties = FNavAgentProperties::DefaultProperties);

	UFUNCTION(BlueprintCallable, Category = "Spawn")
	bool K2_GetAreaValidRandomPoints(FVector& OutValidPoints, const FNavAgentProperties& AgentProperties);

	UFUNCTION(BlueprintCallable, Category = "Spawn")
	virtual bool IsActive_Implementation() override;

	UFUNCTION(BlueprintCallable, Category = "Spawn")
	virtual void SetActive_Implementation(bool bActive) override;

	UFUNCTION(BlueprintCallable, Category = "Spawn")
	bool K2_IsActive();

	//--- 通过 INeonAISpawnableInterface 继承

	//+++ 通过 INeonAISpawnFeedInterface 继承

	UNeonAISpawnFeedComponent* GetNeonAISpawnFeedComponent() const override;

	//--- 通过 INeonAISpawnFeedInterface 继承

#if WITH_EDITORONLY_DATA

private:
	/** Normal editor sprite. */
	UPROPERTY(EditAnywhere, Category = "Spawn")
	TObjectPtr<class UBillboardComponent> SceneViewSprite;

#endif //WITH_EDITORONLY_DATA

#if WITH_EDITORONLY_DATA

public:
	UPROPERTY(VisibleInstanceOnly, Instanced, Transient, Category = "Spawn")
	TSet<TObjectPtr<ANeonAIBasePOIActor>>	ReferencedPOIActors;

#endif //WITH_EDITORONLY_DATA

#if WITH_EDITOR

public:
	virtual void CheckAssets();

	virtual void OnConstruction(const FTransform& Transform) override;

	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;

	virtual void PushSelectionToProxies() override;

	virtual void DrawReferenceActorsDebugLine();
#endif //WITH_EDITOR
};
