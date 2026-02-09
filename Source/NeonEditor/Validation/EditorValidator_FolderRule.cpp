// Fill out your copyright notice in the Description page of Project Settings.


#include "EditorValidator_FolderRule.h"

#include "DataValidationChangelist.h"
#include "FolderCreationRule/FResourceCheckNode.h"

UEditorValidator_FolderRule::UEditorValidator_FolderRule()
	: Super()
{
}

bool UEditorValidator_FolderRule::CanValidateAsset_Implementation(const FAssetData& InAssetData, UObject* InAsset, FDataValidationContext& InContext) const
{
	const bool bIsChangelist = Cast<UDataValidationChangelist>(InAsset) != nullptr;
	return Super::CanValidateAsset_Implementation(InAsset) && !bIsChangelist;
}

EDataValidationResult UEditorValidator_FolderRule::ValidateLoadedAsset_Implementation(const FAssetData& InAssetData, UObject* InAsset, FDataValidationContext& Context)
{
	const FString PathName = InAssetData.PackageName.ToString();
	FResourceCheckNode* CheckNode = FResourceCheckNode::FindOrAddByPath(PathName);
	if (CheckNode == nullptr)
	{
		AssetPasses(InAsset);
		return GetValidationResult();
	}
	
	// 针对GameFeature插件, 目录名与配置名相同的情况
	const FString PackagePath = InAssetData.PackagePath.ToString();
	const FString AssetName = InAssetData.AssetName.ToString();
	if (CheckNode->DoesAssetFollowFolderRule(PathName) || PackagePath.Contains(AssetName))
	{
		AssetPasses(InAsset);
	}
	else
	{
		const FString ParentFolder = CheckNode->GetParentDir(PathName);
		AssetFails(InAsset, FText::FromString(FString::Printf(TEXT("当前资产所处目录 %s 不符合路径规则"), *ParentFolder)));
	}

	return GetValidationResult();
}
