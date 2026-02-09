// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "EditorValidator.h"
#include "EditorValidatorGeneralSettings.h"
#include "EditorValidator_Redirector.generated.h"

/**
 * 验证资产引用的重定向器和所在文件夹的重定向器
 * 确保提交前所有重定向器已被修复
 * 
 * 配置位置：Edit -> Project Settings -> Plugins -> Project Cleaner -> Redirector Validation
 */
UCLASS()
class NEONEDITOR_API UEditorValidator_Redirector : public UEditorValidator
{
	GENERATED_BODY()
	
public:
	UEditorValidator_Redirector();

protected:
	using Super::CanValidateAsset_Implementation;
	virtual bool CanValidateAsset_Implementation(const FAssetData& InAssetData, UObject* InObject, FDataValidationContext& InContext) const override;
	virtual EDataValidationResult ValidateLoadedAsset_Implementation(const FAssetData& InAssetData, UObject* InAsset, FDataValidationContext& Context) override;

private:
	/** Reference of EditorValidatorGeneralSettings */
	TObjectPtr<const UEditorValidatorGeneralSettings> DefaultSettings;
	
};


