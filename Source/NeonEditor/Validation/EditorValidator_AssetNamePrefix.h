// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "AssetPrefixConventionSettings.h"
#include "EditorValidator.h"
#include "EditorValidator_AssetNamePrefix.generated.h"

/**
 * 
 */
UCLASS()
class NEONEDITOR_API UEditorValidator_AssetNamePrefix : public UEditorValidator
{
	GENERATED_BODY()
	
public:
	UEditorValidator_AssetNamePrefix();
	
protected:
	using Super::CanValidateAsset_Implementation; // -Woverloaded-virtual
	virtual bool CanValidateAsset_Implementation(const FAssetData& InAssetData, UObject* InAsset, FDataValidationContext& InContext) const override;
	virtual EDataValidationResult ValidateLoadedAsset_Implementation(const FAssetData& InAssetData, UObject* InAsset, FDataValidationContext& Context) override;

	bool ValidAssetStartWithPrefix(TArray<FString>* StartPrefixArr, const FString& AssetName);
	bool IsBlueprintOrAnimBlueprint(UObject* InAsset);
private:
	UPROPERTY()
	TObjectPtr<const UAssetPrefixConventionSettings> DefaultSettings;

	FString AssetPrefixConventionUrl;
};