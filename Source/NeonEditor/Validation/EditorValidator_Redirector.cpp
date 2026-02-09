// Fill out your copyright notice in the Description page of Project Settings.

#include "EditorValidator_Redirector.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "DataValidationChangelist.h"
#include "Misc/DataValidation.h"
#include "Misc/Paths.h"
#include "UObject/ObjectRedirector.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(EditorValidator_Redirector)

#define LOCTEXT_NAMESPACE "EditorValidator"

UEditorValidator_Redirector::UEditorValidator_Redirector()
	: Super()
{
	DefaultSettings = GetDefault<UEditorValidatorGeneralSettings>();
	bool EnableValidator = DefaultSettings->bEnableRedirectorValidator;
	bIsEnabled = EnableValidator;
}

bool UEditorValidator_Redirector::CanValidateAsset_Implementation(const FAssetData& InAssetData, UObject* InObject, FDataValidationContext& InContext) const
{
	if (Cast<UDataValidationChangelist>(InObject))
	{
		return false;
	}

	return true;
}

EDataValidationResult UEditorValidator_Redirector::ValidateLoadedAsset_Implementation(const FAssetData& InAssetData, UObject* InAsset, FDataValidationContext& Context)
{
	check(InAsset);

	IAssetRegistry& AssetRegistry = IAssetRegistry::GetChecked();
	const FName PackageName = InAsset->GetOutermost()->GetFName();
	const FString FolderPath = FPaths::GetPath(InAsset->GetOutermost()->GetName());

	// 收集依赖项中的重定向器
	TArray<FName> Dependencies;
	AssetRegistry.GetDependencies(PackageName, Dependencies, UE::AssetRegistry::EDependencyCategory::Package);

	TSet<FSoftObjectPath> UniqueRedirectors;
	for (const FName& Dependency : Dependencies)
	{
		TArray<FAssetData> Assets;
		AssetRegistry.GetAssetsByPackageName(Dependency, Assets, true);
		
		for (const FAssetData& Asset : Assets)
		{
			if (Asset.IsRedirector())
			{
				UniqueRedirectors.Add(Asset.ToSoftObjectPath());
			}
		}
	}

	// 收集所在文件夹的重定向器
	FARFilter Filter;
	Filter.bRecursivePaths = false;
	Filter.PackagePaths.Add(FName(*FolderPath));
	Filter.ClassPaths.Add(UObjectRedirector::StaticClass()->GetClassPathName());
	
	TArray<FAssetData> FolderRedirectors;
	AssetRegistry.GetAssets(Filter, FolderRedirectors);
	
	for (const FAssetData& Redirector : FolderRedirectors)
	{
		UniqueRedirectors.Add(Redirector.ToSoftObjectPath());
	}

	// 验证结果
	if (UniqueRedirectors.Num() > 0)
	{
		TStringBuilder<1024> ErrorMsg;
		ErrorMsg.Appendf(TEXT("发现 %d 个重定向器:\n\n"), UniqueRedirectors.Num());

		int32 Index = 0;
		constexpr int32 MaxShow = 5;
		
		for (const FSoftObjectPath& Path : UniqueRedirectors)
		{
			if (Index >= MaxShow)
			{
				ErrorMsg.Appendf(TEXT("\n... 还有 %d 个"), UniqueRedirectors.Num() - MaxShow);
				break;
			}
			
			const FString PathString = Path.ToString();
			ErrorMsg.Appendf(TEXT("  %d. %s\n"), ++Index, PathString.IsEmpty() ? TEXT("[无效路径]") : *PathString);
		}
		
		ErrorMsg.Appendf(TEXT("\n修复方法: 右键文件夹 '%s' → Update Redirector References in Folder"), *FolderPath);
		
		AssetFails(InAsset, FText::FromString(ErrorMsg.ToString()));
		return EDataValidationResult::Invalid;
	}

	AssetPasses(InAsset);
	return EDataValidationResult::Valid;
}

#undef LOCTEXT_NAMESPACE