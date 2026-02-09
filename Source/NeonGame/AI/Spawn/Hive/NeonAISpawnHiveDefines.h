// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "EngineUtils.h"
#include "Engine/DataTable.h"
#include "GameplayTagContainer.h"
#include "GameplayTagsModule.h"
#include "HierarchicalHashGrid2D.h"
#include "Templates/IntegralConstant.h"
#include "AI/Character/NeonAICharacter.h"
#include "Components/CapsuleComponent.h"
#include "NeonAISpawnHiveDefines.generated.h"

UCLASS(BlueprintType)
class NEONGAME_API UNeonSpawnHiveEggData : public UDataAsset
{
	GENERATED_BODY()
public:

public:
	UNeonSpawnHiveEggData() {};

	//UPROPERTY(EditAnywhere, BlueprintReadWrite)
	//FGameplayTag SpawnTag;

	//UPROPERTY(EditAnywhere, BlueprintReadWrite)
	//int32 SpawnCount = 1;

protected:
private:
};

UCLASS(BlueprintType)
class NEONGAME_API UNeonSpawnHiveData : public UDataAsset
{
	GENERATED_BODY()
public:


#if WITH_EDITORONLY_DATA
private:
	FDelegateHandle DelegateHandle;

#endif //WITH_EDITORONLY_DATA

public:
	UNeonSpawnHiveData();
	~UNeonSpawnHiveData() override;

	//UPROPERTY(EditAnywhere, BlueprintReadWrite)
	//TArray<TObjectPtr<UNeonSpawnHiveEggData>> SpawnHiveEggDatas;
	//UFUNCTION(BlueprintAuthorityOnly, BlueprintNativeEvent, Category = "Spawn")
	//void DoExplode(const UObject* WorldContext, const FTransform& NewTransForm);
protected:
private:

#if WITH_EDITOR

public:

	void OpenAssetCheckAssets(UObject* OpenObject);

	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "Spawn"/*, meta = (WorldContext = "WorldContextObject")*/)
	void K2_CheckAssets();

	void CheckAssets();

	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;


#endif //WITH_EDITOR
};