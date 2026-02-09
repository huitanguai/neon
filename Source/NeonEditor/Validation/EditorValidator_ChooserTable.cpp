// Fill out your copyright notice in the Description page of Project Settings.


#include "EditorValidator_ChooserTable.h"
#include "DataValidationChangelist.h"
#include "ChooserTableUtility.h"
#include "Chooser.h"

UEditorValidator_ChooserTable::UEditorValidator_ChooserTable()
{
}

bool UEditorValidator_ChooserTable::CanValidateAsset_Implementation(const FAssetData& InAssetData, UObject* InObject,
	FDataValidationContext& InContext) const
{
	const bool bIsChooserTable = InObject && InObject->IsA<UChooserTable>();
	const bool bIsChangelist = Cast<UDataValidationChangelist>(InObject) != nullptr;
	if (!Super::CanValidateAsset_Implementation(InObject) || !bIsChooserTable || bIsChangelist)
	{
		return false;
	}
	return true;
}	
	

EDataValidationResult UEditorValidator_ChooserTable::ValidateLoadedAsset_Implementation(const FAssetData& InAssetData,
	UObject* InAsset, FDataValidationContext& Context)
{
	UChooserTable* ChooserTable = Cast<UChooserTable>(InAsset);
	if (!ChooserTable)
	{
		AssetFails(InAsset, FText::FromString(TEXT("无法转换到ChooserTable")));
		return GetValidationResult();
	}

	// 执行递归验证
	bool bRecursive = true;
	TArray<FString> ValidationErrors;
	bool bIsValid = UChooserTableUtility::ValidateChooserBindings(ChooserTable, bRecursive, ValidationErrors);

	// 如果有错误，报告给验证系统
	if (ValidationErrors.Num() > 0)
	{
		// 合并所有错误信息
		FString CombinedErrors;
		for (int32 i = 0; i < ValidationErrors.Num(); i++)
		{
			CombinedErrors += FString::Printf(TEXT("[%d] %s"), i + 1, *ValidationErrors[i]);
			if (i < ValidationErrors.Num() - 1)
			{
				CombinedErrors += TEXT("\n");
			}
		}

		// 报告资产验证失败
		AssetFails(InAsset, FText::FromString(FString::Printf(TEXT("CHT绑定验证失败:\n%s"), *CombinedErrors)));
		return GetValidationResult();
	}

	// 验证通过
	AssetPasses(InAsset);
	return GetValidationResult();
}