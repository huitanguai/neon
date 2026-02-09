// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "AssetPrefixConventionSettings.generated.h"

UCLASS(Config = EditorValidation, DefaultConfig, meta = (DisplayName = "Asset Prefix Convention"))
class NEONEDITOR_API UAssetPrefixConventionSettings : public UObject/*UDeveloperSettings*/
{
	GENERATED_BODY()

public:
	UPROPERTY(Config, EditDefaultsOnly, Category = Project)
	TMap<FName, FString> AssetPrefixes;

	UPROPERTY(Config, EditDefaultsOnly, Category = Project)
	TSet<FName> StopParentPrefixTestClasses;

	UPROPERTY(Config, EditDefaultsOnly, Category = Project)
	bool bEnable;

public:
	void GetAssetPrefixArrayByName(const FName ClassName, TArray<FString>& OutPrefixArr) const;
	TArray<FString>* GetDefaultAssetName(const UClass* AssetClass) const;
	TArray<FString>* GetDefaultAssetNameDirect(const FName AssetName) const;
};
