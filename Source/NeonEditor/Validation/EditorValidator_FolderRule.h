// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "EditorValidator.h"
#include "EditorValidator_FolderRule.generated.h"

/**
 * 
 */
UCLASS()
class NEONEDITOR_API UEditorValidator_FolderRule : public UEditorValidator
{
	GENERATED_BODY()

public:
	UEditorValidator_FolderRule();
	
protected:
	using Super::CanValidateAsset_Implementation; // -Woverloaded-virtual
	virtual bool CanValidateAsset_Implementation(const FAssetData& InAssetData, UObject* InAsset, FDataValidationContext& InContext) const override;
	virtual EDataValidationResult ValidateLoadedAsset_Implementation(const FAssetData& InAssetData, UObject* InAsset, FDataValidationContext& Context) override;

};
