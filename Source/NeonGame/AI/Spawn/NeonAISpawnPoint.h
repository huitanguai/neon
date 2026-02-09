// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Templates/Tuple.h"
#include "GameFramework/Actor.h"
#include "Engine/NavigationObjectBase.h"
#include "GameplayTagContainer.h"
#include "NeonAISpawnableInterface.h"
#include "NeonAISpawnFeedInterface.h"
#include "Math/UnrealMathUtility.h"
#include "Templates/SharedPointer.h"
#include "AI/Navigation/NavigationTypes.h"
#include "NavFilters/NavigationQueryFilter.h"
#include "NeonAISpawnPoint.generated.h"

class ANeonAIBasePOIActor;

UCLASS(Blueprintable, BlueprintType, ClassGroup = AI, config = NeonAI)
class NEONGAME_API ANeonAISpawnPoint : public ANavigationObjectBase, public INeonAISpawnableInterface, public INeonAISpawnFeedInterface
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spawn", meta = (Categories = "Quest,Spawn"))
	FGameplayTag SpawnableTag;

	FGameplayTag _PrevSpawnableTag;

	//是否被激活状态
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn", meta = (UIMin = 0, ClampMin = 0, ClampMax = 360))
	uint8				bIsActive : 1 = true;

	//以当前Actor主要方向，怪物出生朝向的偏移范围：
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spawn", meta = (UIMin = 0, ClampMin = 0, ClampMax = 360))
	float				RandomDeflectionValues;

	//以当前Actor主要位置，怪物出生位置的偏移范围：
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spawn", meta = (UIMin = 0, ClampMin = 0))
	float				RandomLocationOffsets;

	// 是否过滤非主导航面
	UPROPERTY(EditAnywhere, Category = "Region Filter")
	bool bFilterByMainRegion = true;

	// 是否允许临时导航面
	UPROPERTY(EditAnywhere, Category = "Region Filter", meta = (EditCondition = "bFilterByMainRegion", EditConditionHides))
	bool bAllowTempRegion = false;

	// 当主导航面查找失败时，是否回退到引擎原生选点逻辑
	UPROPERTY(EditAnywhere, Category = "Region Filter", meta = (EditCondition = "bFilterByMainRegion", EditConditionHides))
	bool bFallbackToDefaultNavigationQuery = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spawn", meta = (UIMin = 0, ClampMin = 0))
	float				PlayerWithinRadius = 30000;

	////每次正在刷怪都不断喂养一次组件
	//UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn")
	//TObjectPtr<class UNeonAISpawnFeedComponent> SpawnFeedComponent;

public:	
	// Sets default values for this actor's properties
	ANeonAISpawnPoint();

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

public:	
	// Called every frame
	//virtual void Tick(float DeltaTime) override;

	UFUNCTION(BlueprintCallable, Category = "Spawn")
	virtual FRotator GetSpawnRandomDeflection();

	virtual FVector GetSpawnRandomLocationOffset(const FNavAgentProperties& AgentProperties = FNavAgentProperties::DefaultProperties);

	UFUNCTION(BlueprintCallable, Category = "Spawn")
	virtual FVector K2_GetSpawnRandomLocationOffset(const FNavAgentProperties& AgentProperties);

	//UFUNCTION(BlueprintCallable, Category = "Spawn")
	//virtual void OnKeepFeedingChangeEvent(AActor* ThisOwner, bool bNowKeepFeeding);

	//+++ 通过 INeonAISpawnableInterface 继承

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
	UPROPERTY()
	TObjectPtr<class UArrowComponent> ArrowComponent;

	/** Returns ArrowComponent subobject **/
	class UArrowComponent* GetArrowComponent() const;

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
