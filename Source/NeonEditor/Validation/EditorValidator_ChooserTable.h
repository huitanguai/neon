// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "EditorValidator.h"
#include "EditorValidator_ChooserTable.generated.h"

/**
 * Chooser表格资产验证器
 * 用于验证CHT表格的绑定是否正确
 */
UCLASS()
class NEONEDITOR_API UEditorValidator_ChooserTable : public UEditorValidator
{
	GENERATED_BODY()

public:
	UEditorValidator_ChooserTable();

protected:
	virtual bool CanValidateAsset_Implementation(const FAssetData& InAssetData, UObject* InObject, FDataValidationContext& InContext) const override;
	virtual EDataValidationResult ValidateLoadedAsset_Implementation(const FAssetData& InAssetData, UObject* InAsset, FDataValidationContext& Context) override;
};