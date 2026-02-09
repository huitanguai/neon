// Fill out your copyright notice in the Description page of Project Settings.


#include "EditorValidator_AssetNamePrefix.h"

#include "AssetPrefixConventionSettings.h"
#include "DataValidationChangelist.h"
#include "NiagaraScript.h"
#include "Animation/AnimBlueprint.h"
#include "FolderCreationRule/FResourceCheckNode.h"

UEditorValidator_AssetNamePrefix::UEditorValidator_AssetNamePrefix()
	: Super()
{
	DefaultSettings = GetDefault<UAssetPrefixConventionSettings>();
	AssetPrefixConventionUrl = FString("https://bytedance.larkoffice.com/wiki/HMdqwnzNuil7nukgkbpc3srrnSc");
}

bool UEditorValidator_AssetNamePrefix::CanValidateAsset_Implementation(const FAssetData& InAssetData, UObject* InAsset, FDataValidationContext& InContext) const
{
	const bool bIsChangelist = Cast<UDataValidationChangelist>(InAsset) != nullptr;
	return Super::CanValidateAsset_Implementation(InAsset) && DefaultSettings->bEnable && !bIsChangelist;
}

EDataValidationResult UEditorValidator_AssetNamePrefix::ValidateLoadedAsset_Implementation(const FAssetData& InAssetData, UObject* InAsset, FDataValidationContext& Context)
{
	check(DefaultSettings);

	const FString PathName = InAssetData.PackageName.ToString();
	if (FResourceCheckNode* CheckNode = FResourceCheckNode::FindOrAddByPath(PathName))
	{
		if (CheckNode->WhetherToIgnorePrefix(PathName))
		{
			AssetPasses(InAsset);
			return GetValidationResult();
		}
	}

	TArray<FString>* AssetPrefixArr = DefaultSettings->GetDefaultAssetName(InAsset->GetClass());
	bool bHit = false;
	const FString AssetName = InAsset->GetName();
	if (InAsset->IsA(UNiagaraScript::StaticClass()))
	{
		TArray<FString>* ModulePrefixArr = DefaultSettings->GetDefaultAssetNameDirect(FName("NiagaraModuleScript"));
		if (ValidAssetStartWithPrefix(ModulePrefixArr, AssetName))
		{
			bHit = true;
		}
		TArray<FString>* FunctionPrefixArr = DefaultSettings->GetDefaultAssetNameDirect(FName("NiagaraFunctionScript"));
		if (ValidAssetStartWithPrefix(FunctionPrefixArr, AssetName))
		{
			bHit = true;
		}
		if (!bHit)
		{
			FString ModulePrefixStr = FString::Join(*ModulePrefixArr, TEXT(","));
			FString FunctionPrefixStr = FString::Join(*FunctionPrefixArr, TEXT(","));
			AssetFails(InAsset, FText::FromString(FString::Printf(TEXT("当前资产应以 %s 或者 %s 为前缀, 请参考资产命名规范进行修改: %s"), *ModulePrefixStr, *FunctionPrefixStr, *AssetPrefixConventionUrl)));
		}
	}
	// 是蓝图但不是动画蓝图
	else if(InAsset->IsA(UBlueprint::StaticClass()) && !InAsset->IsA(UAnimBlueprint::StaticClass()))
	{
		const UBlueprint* InBlueprint = Cast<UBlueprint>(InAsset);
		AssetPrefixArr = DefaultSettings->GetDefaultAssetName(InBlueprint->GeneratedClass);
	}

	if (AssetPrefixArr && !AssetPrefixArr->IsEmpty() && ValidAssetStartWithPrefix(AssetPrefixArr, AssetName) == false)
	{
		const FString AssetPrefixStr = FString::Join(*AssetPrefixArr, TEXT(","));
		AssetFails(InAsset, FText::FromString(FString::Printf(TEXT("当前资产应该以 %s 为前缀, 请参考资产命名规范进行修改: %s"), *AssetPrefixStr, *AssetPrefixConventionUrl)));
	}

	if (GetValidationResult() != EDataValidationResult::Invalid)
	{
		AssetPasses(InAsset);
	}
	
	return GetValidationResult();
}

bool UEditorValidator_AssetNamePrefix::ValidAssetStartWithPrefix(TArray<FString>* StartPrefixArr, const FString& AssetName)
{
	if (!StartPrefixArr || StartPrefixArr->IsEmpty())
	{
		return false;
	}
	
	for (const FString Prefix : *StartPrefixArr)
	{
		if (AssetName.StartsWith(*Prefix) || Prefix.Contains(AssetName))
		{
			return true;
		}
	}

	return false;
}

bool UEditorValidator_AssetNamePrefix::IsBlueprintOrAnimBlueprint(UObject* InAsset)
{
	if (InAsset->IsA(UBlueprint::StaticClass()))
	{
		return true;
	}

	return false;
}
