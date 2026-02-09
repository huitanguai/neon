// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "Engine/DataAsset.h"
#include "LyraExperienceDefinition.generated.h"

class UNeonPawnDataConfig;
class UGameFeatureAction;
class ULyraPawnData;
class ULyraExperienceActionSet;

/**
 * Definition of an experience
 */
UCLASS(BlueprintType, Const)
class ULyraExperienceDefinition : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	ULyraExperienceDefinition();

	//~UObject interface
#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(class FDataValidationContext& Context) const override;
#endif
	//~End of UObject interface

	//~UPrimaryDataAsset interface
#if WITH_EDITORONLY_DATA
	virtual void UpdateAssetBundleData() override;
#endif
	//~End of UPrimaryDataAsset interface

public:
	// List of Game Feature Plugins this experience wants to have active
	UPROPERTY(EditDefaultsOnly, Category = Gameplay)
	TArray<FString> GameFeaturesToEnable;

	// TODO const
	UPROPERTY(EditDefaultsOnly, Category=Gameplay)
	TSoftObjectPtr<ULyraPawnData> SoftDefaultPawnData;
	
	ULyraPawnData* GetDefaultPawnData() const;

	// List of actions to perform as this experience is loaded/activated/deactivated/unloaded
	UPROPERTY(EditDefaultsOnly, Instanced, Category="Actions")
	TArray<TObjectPtr<UGameFeatureAction>> Actions;

	// List of additional action sets to compose into this experience
	UPROPERTY(EditDefaultsOnly, Category=Gameplay)
	TArray<TObjectPtr<ULyraExperienceActionSet>> ActionSets;

	// PawnData配置, 一个Character对应一个PawnData
	UPROPERTY(EditDefaultsOnly, Category=Gameplay)
	TObjectPtr<UNeonPawnDataConfig> PawnDataConfig;


protected:
	/** The default pawn class to spawn for players */
	//@TODO: Make soft?
	// 同步加载，使用GetPawnData, 以前是const, 改成了mutable
	UPROPERTY()
	mutable TObjectPtr<ULyraPawnData> DefaultPawnData;
};
