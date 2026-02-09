// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "GameFramework/Actor.h"
#include "NeonAITerritoryActor.generated.h"

class UNeonAISubTerritoryConfigInstance;

/** AI的领地配置 */
USTRUCT(BlueprintType)
struct FNeonAITerritoryConfig
{
	GENERATED_BODY()

public:
	FNeonAITerritoryConfig()
	{
		bTerritoryAggroDetection = false;
	}
	
	/** 领地ID */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (GameplayTagFilter = "AI.Territory.ID"))
	FGameplayTag TerritoryID;
#if WITH_EDITORONLY_DATA
	/** 领地描述用于编译器描述 */
	UPROPERTY(EditAnywhere)
	FName TerritoryName;
#endif
	/** 玩家进入领地时，是否直接触发怪物仇恨 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	bool bTerritoryAggroDetection;
	/** 子领地配置 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Instanced)
	TArray<TObjectPtr<UNeonAISubTerritoryConfigInstance>> SubTerritoryConfigInstances;
	
	const UNeonAISubTerritoryConfigInstance* GetFirstConfigInstance() const
	{
		if (SubTerritoryConfigInstances.IsValidIndex(0))
		{
			return SubTerritoryConfigInstances[0];
		}
		
		return nullptr;
	}
};

/**
 * 
 */
UCLASS()
class NEONGAME_API ANeonAITerritoryActor : public AActor
{
	GENERATED_BODY()

public:
	// Sets default values for this actor's properties
	ANeonAITerritoryActor();

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	
public:
	// Called every frame
	virtual void Tick(float DeltaTime) override;
	
	virtual void OnConstruction(const FTransform& Transform) override;

	/** 类似蓝图的构造函数 */
	UFUNCTION(BlueprintImplementableEvent)
	void K2_OnConstruction();

	/** 目标在领地范围内吗 */
	UFUNCTION(BlueprintCallable)
	virtual bool InTerritory(AActor* TargetActor) const;
	UFUNCTION(BlueprintImplementableEvent)
	bool K2_InTerritory(AActor* TargetActor) const;

	/** 目标在领地牵引范围内吗 */
	UFUNCTION(BlueprintCallable)
	virtual bool InLeashTerritory(AActor* TargetActor) const;
	UFUNCTION(BlueprintImplementableEvent)
	bool K2_InLeashTerritory(AActor* TargetActor) const;
	
#if WITH_EDITOR
	/** 在编译器中Actor被选择了 */
	UFUNCTION(BlueprintCallable, DisplayName = "IsSelectedInEditor")
	bool K2_IsSelectedInEditor() const;
#endif
	
	/** 领地配置 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FNeonAITerritoryConfig TerritoryConfig;

private:
	uint8 bHasK2_OnConstruction : 1;
	uint8 bHasK2_InTerritory : 1;
	uint8 bHasK2_InLeashTerritory : 1;
};


