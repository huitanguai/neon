// Copyright 2025-2026 LuoYiyan. All Rights Reserved.
#if WITH_EDITOR
#include "EditorValidator_StaticMesh.h"
#include "DataValidationChangelist.h"
#include "Engine/StaticMesh.h"
#include "StaticMeshResources.h"
#include "Utilities/StaticMeshValidationLibrary.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "EUBFunctionLibrary.h"
#include "Materials/Material.h"
#include "Materials/MaterialInterface.h"


UEditorValidator_StaticMesh::UEditorValidator_StaticMesh()
	: Super()
{
	ValidationSettings = GetDefault<UStaticMeshValidationSettings>();
}

//重写函数CanValidateAsset_Implementation
bool UEditorValidator_StaticMesh::CanValidateAsset_Implementation(const FAssetData& InAssetData, UObject* InAsset, FDataValidationContext& InContext) const
{
	const bool bIsStaticMesh = InAsset && InAsset->IsA<UStaticMesh>();
	const bool bIsChangelist = Cast<UDataValidationChangelist>(InAsset) != nullptr;
	
	if (!Super::CanValidateAsset_Implementation(InAsset) || !bIsStaticMesh || bIsChangelist)
	{
		return false;
	}
	
	// 只验证配置规则中指定路径的静态网格
	if (!ValidationSettings)
	{
		return false;
	}
	
	const FString AssetPath = InAssetData.PackageName.ToString();
	const FMeshTriangleRule* MatchedRule = ValidationSettings->FindTriangleRuleForPath(AssetPath);
	
	// 只有匹配到规则的资产才进行验证
	return MatchedRule != nullptr;
}

//重写函数ValidateLoadedAsset_Implementation
EDataValidationResult UEditorValidator_StaticMesh::ValidateLoadedAsset_Implementation(const FAssetData& InAssetData, UObject* InAsset, FDataValidationContext& Context)
{
	UStaticMesh* StaticMesh = Cast<UStaticMesh>(InAsset);
	if (!StaticMesh)
	{
		this->AssetFails(InAsset, FText::FromString(TEXT("无法转换为静态网格体类型")));
		return GetValidationResult();
	}

	if (!ValidationSettings)
	{
		this->AssetFails(InAsset, FText::FromString(TEXT("无法获取验证设置")));
		return GetValidationResult();
	}

	const FString AssetPath = InAssetData.PackageName.ToString();
	bool bAllChecksPassed = true;

	// 1. 面数检查
	if (ValidationSettings->bEnableTriangleCountCheck)
	{
		if (!ValidateTriangleCount(StaticMesh, AssetPath))
		{
			bAllChecksPassed = false;
		}
	}

	// 2. Nanite检查
	if (ValidationSettings->bEnforceNanite)
	{
		if (!ValidateNaniteSettings(StaticMesh, AssetPath))
		{
			bAllChecksPassed = false;
		}
	}

	// 3. UV利用率检查 - 使用新的多通道配置
	if (ValidationSettings->bEnableUVCheck)
	{
		if (!ValidateUVUtilization(StaticMesh, AssetPath))
		{
			bAllChecksPassed = false;
		}
	}

	if (bAllChecksPassed)
	{
		this->AssetPasses(InAsset);
	}

	return GetValidationResult();
}

//检查三角面、Nanite设置、UV利用率
bool UEditorValidator_StaticMesh::ValidateTriangleCount(UStaticMesh* StaticMesh, const FString& AssetPath)
{
	if (!StaticMesh->GetRenderData() || StaticMesh->GetRenderData()->LODResources.Num() == 0)
	{
		this->AssetWarning(StaticMesh, FText::FromString(TEXT("静态网格体缺少有效的LOD数据")));
		return true;
	}

	const FStaticMeshLODResources& LODModel = StaticMesh->GetRenderData()->LODResources[0];
	const int32 TriangleCount = LODModel.GetNumTriangles();

	const FMeshTriangleRule* MatchedRule = ValidationSettings->FindTriangleRuleForPath(AssetPath);
	if (!MatchedRule)
	{
		return true; // 没有规则不算失败
	}

	if (TriangleCount > MatchedRule->MaxTriangles)
	{
		const FString ErrorMessage = FString::Printf(
			TEXT("%s: 模型面数超标：当前 %d 面，类别 '%s' 限制 %d 面"),
			*AssetPath,
			TriangleCount, 
			*MatchedRule->Category, 
			MatchedRule->MaxTriangles
		);

		if (ValidationSettings->bTriangleCountAsError)
		{
			this->AssetFails(StaticMesh, FText::FromString(ErrorMessage));
			return false;
		}
		else
		{
			this->AssetWarning(StaticMesh, FText::FromString(ErrorMessage));
		}
	}

	return true;
}

bool UEditorValidator_StaticMesh::ValidateNaniteSettings(UStaticMesh* StaticMesh, const FString& AssetPath)
{
	const FString AssetName = FPackageName::GetShortName(AssetPath);

	// 检查是否在例外路径中
	if (ValidationSettings->IsPathInNaniteException(AssetPath))
	{
		return true;
	}

	// 检查是否是VAT模型
	if (ValidationSettings->IsVATMesh(AssetName))
	{
		return true;
	}

	// 检查是否使用了半透明材质
	if (HasTranslucentMaterial(StaticMesh))
	{
		return true; // 半透明材质模型不强制开启Nanite
	}

	// 检查Nanite是否开启
	if (!StaticMesh->NaniteSettings.bEnabled)
	{
		const FString ErrorMessage = FString::Printf(
			TEXT("静态网格体未开启Nanite虚拟几何体：%s"),
			*AssetPath
		);

		if (ValidationSettings->bNaniteAsError)
		{
			this->AssetFails(StaticMesh, FText::FromString(ErrorMessage));
			return false;
		}
		else
		{
			this->AssetWarning(StaticMesh, FText::FromString(ErrorMessage));
		}
	}

	return true;
}

bool UEditorValidator_StaticMesh::ValidateUVUtilization(UStaticMesh* StaticMesh, const FString& AssetPath)
{
	const TArray<int32> ChannelsToCheck = ValidationSettings->GetUVChannelsToCheck();
	
	if (ChannelsToCheck.Num() == 0)
	{
		// 没有配置检查通道，跳过检查
		return true;
	}

	TArray<int32> PassedChannels, FailedChannels;
	//
	const bool bCheckPassed = UStaticMeshValidationLibrary::CheckUVUtilization(
		StaticMesh, 
		ChannelsToCheck, 
		ValidationSettings->MinUVUtilization, 
		ValidationSettings->bUVCheckModeAnyPass,
		PassedChannels,
		FailedChannels
	);

	// 如果检查通过，直接返回成功
	if (bCheckPassed)
	{
		return true;
	}

	// 构建错误消息
	FString ModeText = ValidationSettings->bUVCheckModeAnyPass ? TEXT("任一通道") : TEXT("所有通道");
	FString ChannelListText = TEXT("");

	// 构建失败通道列表信息
	if (FailedChannels.Num() > 0)
	{
		TArray<FString> FailedChannelStrings;
		for (int32 Channel : FailedChannels)
		{
			const float Utilization = UStaticMeshValidationLibrary::CalculateUVUtilization(StaticMesh, Channel);
			FailedChannelStrings.Add(FString::Printf(TEXT("UV%d(%.1f%%)"), Channel, Utilization * 100.0f));
		}
		ChannelListText = FString::Printf(TEXT("失败通道：%s"), *FString::Join(FailedChannelStrings, TEXT(", ")));
	}

	const FString ErrorMessage = FString::Printf(
		TEXT("UV利用率检查失败：要求%s达到%.1f%%阈值，%s。资产路径：%s"),
		*ModeText,
		ValidationSettings->MinUVUtilization * 100.0f,
		*ChannelListText,
		*AssetPath
	);

	if (ValidationSettings->bUVUtilizationAsError)
	{
		this->AssetFails(StaticMesh, FText::FromString(ErrorMessage));
		return false;
	}
	else
	{
		this->AssetWarning(StaticMesh, FText::FromString(ErrorMessage));
		return true; // 警告不影响整体结果
	}
}

bool UEditorValidator_StaticMesh::HasTranslucentMaterial(UStaticMesh* StaticMesh)
{
	if (!StaticMesh)
	{
		return false;
	}

	// 检查静态网格的材质槽
	const TArray<FStaticMaterial>& StaticMaterials = StaticMesh->GetStaticMaterials();
	for (const FStaticMaterial& StaticMaterial : StaticMaterials)
	{
		if (UMaterialInterface* MaterialInterface = StaticMaterial.MaterialInterface)
		{
			// 检查材质的混合模式
			if (UMaterial* Material = MaterialInterface->GetMaterial())
			{
				// 检查是否是半透明相关的混合模式
				if (Material->BlendMode == BLEND_Translucent || 
					Material->BlendMode == BLEND_Additive || 
					Material->BlendMode == BLEND_Modulate ||
					Material->BlendMode == BLEND_AlphaComposite ||
					Material->BlendMode == BLEND_AlphaHoldout ||
					Material->BlendMode == BLEND_TranslucentColoredTransmittance ||
					Material->BlendMode == BLEND_TranslucentGreyTransmittance ||
					Material->BlendMode == BLEND_ColoredTransmittanceOnly)
				{
					return true;
				}
			}
		}
	}

	return false;
}

#endif