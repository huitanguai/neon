// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Subsystems/WorldSubsystem.h"
#include "NeonAITerritorySubsystem.generated.h"

USTRUCT()
struct FTerritoryAffiliatedActorData
{
	GENERATED_BODY()
	
	/** 归属于领地的Actors */
	UPROPERTY()
	TArray<TObjectPtr<AActor>> TerritoryAffiliatedActors;
};

/**
 * AI领地子系统
 */
UCLASS()
class NEONGAME_API UNeonAITerritorySubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

protected:
	virtual void Deinitialize() override;

public:
	/** 将领地Actor注册到子系统中 */
	UFUNCTION(BlueprintCallable)
	void RegisterTerritoryActorToSubsystem(ANeonAITerritoryActor* TerritoryActor);
	/** 将领地Actor从子系统取消注册*/
	UFUNCTION(BlueprintCallable)
	void UnRegisterTerritoryActorToSubsystem(ANeonAITerritoryActor* TerritoryActor);
	
	/** 将归属于领地的Actor注册到子系统中 */
	UFUNCTION(BlueprintCallable)
	void RegisterTerritoryAffiliatedActorToSubsystem(const FGameplayTag& TerritoryID, AActor* InActor);
	/** 将归属于领地的Actor从子系统取消注册*/
	UFUNCTION(BlueprintCallable)
	void UnRegisterTerritoryAffiliatedActorToSubsystem(const FGameplayTag& TerritoryID, AActor* InActor);

	/** 获取归于领地的Actors */
	UFUNCTION(BlueprintCallable)
	TArray<AActor*> GetTerritoryAffiliatedActors(const FGameplayTag& TerritoryID) const;
	
	/** 目标在领地范围内吗 */
	UFUNCTION(BlueprintCallable)
	bool InTerritory(const FGameplayTag& TerritoryID, AActor* TargetActor) const;
	/** 目标在领地牵引范围内吗 */
	UFUNCTION(BlueprintCallable)
	bool InLeashTerritory(const FGameplayTag& TerritoryID, AActor* TargetActor) const;
	
	/** 查找目标对应的领地Actor */
	UFUNCTION(BlueprintCallable)
	ANeonAITerritoryActor* FindTerritoryActor(const FGameplayTag& TerritoryID) const;
	/** 查找目标对应的领地Actor */
	UFUNCTION(BlueprintCallable)
	FNeonAITerritoryConfig FindTerritoryConfig(const FGameplayTag& TerritoryID) const;
	
	UFUNCTION(BlueprintCallable)
	static UNeonAITerritorySubsystem* GetAITerritorySubsystem(const UObject* WorldObject);
	
	static UNeonAITerritorySubsystem* Get(const UObject* WorldObject);

private:
	/** 存储着当前注册到子系统中的领地Actor */
	UPROPERTY()
	TMap<FGameplayTag, TObjectPtr<ANeonAITerritoryActor>> TerritoryActorMap;
	
	/** 归属于领地的Actor数据 */
	UPROPERTY()
	TMap<FGameplayTag, FTerritoryAffiliatedActorData> TerritoryAffiliatedActorDataMap;
};



