// Copyright 2025-2026 LuoYiyan. All Rights Reserved.

#if WITH_EDITOR
#include "EditorValidator_SkeletalMesh.h"
#include "SkeletalMeshValidationSettings.h"
#include "DataValidationChangelist.h"
#include "Engine/SkeletalMesh.h"
#include "Rendering/SkeletalMeshRenderData.h"
#include "Rendering/SkeletalMeshLODRenderData.h"
#include "Utilities/SkeletalMeshValidationLibrary.h"

UEditorValidator_SkeletalMesh::UEditorValidator_SkeletalMesh()
	: Super()
{
	ValidationSettings = GetDefault<USkeletalMeshValidationSettings>();
}

bool UEditorValidator_SkeletalMesh::CanValidateAsset_Implementation(const FAssetData& InAssetData, UObject* InAsset, FDataValidationContext& InContext) const
{
	const bool bIsSkeletalMesh = InAsset && InAsset->IsA<USkeletalMesh>();
	const bool bIsChangelist = Cast<UDataValidationChangelist>(InAsset) != nullptr;

	return Super::CanValidateAsset_Implementation(InAsset) && bIsSkeletalMesh && !bIsChangelist;
}

EDataValidationResult UEditorValidator_SkeletalMesh::ValidateLoadedAsset_Implementation(const FAssetData& InAssetData, UObject* InAsset, FDataValidationContext& Context)
{
	USkeletalMesh* SkeletalMesh = Cast<USkeletalMesh>(InAsset);
	if (!SkeletalMesh)
	{
		this->AssetFails(InAsset, FText::FromString(TEXT("无法转换为SkeletalMesh类型")));
		return GetValidationResult();
	}

	if (!ValidationSettings)
	{
		this->AssetFails(InAsset, FText::FromString(TEXT("无法获取骨骼网格体验证设置")));
		return GetValidationResult();
	}

	const FString AssetPath = InAssetData.PackageName.ToString();
	bool bAllChecksPassed = true;

	// 1. 面数检查
	if (ValidationSettings->bEnablePolyCountCheck)
	{
		if (!ValidatePolyCount(SkeletalMesh, AssetPath))
		{
			bAllChecksPassed = false;
		}
	}

	// 2. Nanite设置检查（骨骼网格体不支持Nanite，跳过）
	if (ValidationSettings->bEnableNaniteCheck)
	{
		if (!ValidateNaniteSettings(SkeletalMesh, AssetPath))
		{
			bAllChecksPassed = false;
		}
	}

	// 3. UV利用率检查
	if (ValidationSettings->bEnableUVUtilizationCheck)
	{
		if (!ValidateUVUtilization(SkeletalMesh, AssetPath))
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

bool UEditorValidator_SkeletalMesh::ValidatePolyCount(USkeletalMesh* SkeletalMesh, const FString& AssetPath)
{
	if (!SkeletalMesh->IsValidLODIndex(0))
	{
		return true; // 没有LOD0，跳过检查
	}

	// 获取LOD0的三角面数
	int32 TriangleCount = 0;

	// 获取渲染数据
	FSkeletalMeshRenderData* RenderData = SkeletalMesh->GetResourceForRendering();
	if (RenderData && RenderData->LODRenderData.IsValidIndex(0))
	{
		const FSkeletalMeshLODRenderData& LOD0 = RenderData->LODRenderData[0];
		TriangleCount = LOD0.GetTotalFaces();
	}

	// 获取该路径的面数限制
	const int32 MaxTriangleCount = ValidationSettings->GetMaxTriangleCountForPath(AssetPath);

	// 检查是否超过限制
	if (TriangleCount > MaxTriangleCount)
	{
		const FString ErrorMessage = FString::Printf(
			TEXT("骨骼网格体三角面数超过限制：%s (当前: %d, 限制: %d)"),
			*AssetPath,
			TriangleCount,
			MaxTriangleCount
		);

		if (ValidationSettings->bPolyCountAsError)
		{
			this->AssetFails(SkeletalMesh, FText::FromString(ErrorMessage));
			return false;
		}
		else
		{
			this->AssetWarning(SkeletalMesh, FText::FromString(ErrorMessage));
		}
	}

	return true;
}

bool UEditorValidator_SkeletalMesh::ValidateNaniteSettings(USkeletalMesh* SkeletalMesh, const FString& AssetPath)
{
	// 骨骼网格体不支持Nanite，所以默认通过
	// UE5中骨骼网格体没有Nanite设置，这里仅预留接口
	return true;
}

bool UEditorValidator_SkeletalMesh::ValidateUVUtilization(USkeletalMesh* SkeletalMesh, const FString& AssetPath)
{
	const TArray<int32> ChannelsToCheck = ValidationSettings->GetUVChannelsToCheck();

	if (ChannelsToCheck.Num() == 0)
	{
		// 没有配置检查通道，跳过检查
		return true;
	}

	TArray<int32> PassedChannels, FailedChannels;

	const bool bCheckPassed = USkeletalMeshValidationLibrary::CheckUVUtilization(
		SkeletalMesh,
		ChannelsToCheck,
		ValidationSettings->MinUVUtilizationThreshold,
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
			const float Utilization = USkeletalMeshValidationLibrary::CalculateUVUtilization(SkeletalMesh, Channel);
			FailedChannelStrings.Add(FString::Printf(TEXT("UV%d(%.1f%%)"), Channel, Utilization * 100.0f));
		}
		ChannelListText = FString::Printf(TEXT("失败通道：%s"), *FString::Join(FailedChannelStrings, TEXT(", ")));
	}

	const FString ErrorMessage = FString::Printf(
		TEXT("UV利用率检查失败：要求%s达到%.1f%%阈值，%s。资产路径：%s"),
		*ModeText,
		ValidationSettings->MinUVUtilizationThreshold * 100.0f,
		*ChannelListText,
		*AssetPath
	);

	if (ValidationSettings->bUVUtilizationAsError)
	{
		this->AssetFails(SkeletalMesh, FText::FromString(ErrorMessage));
		return false;
	}
	else
	{
		this->AssetWarning(SkeletalMesh, FText::FromString(ErrorMessage));
		return true; // 警告不影响整体结果
	}
}

float UEditorValidator_SkeletalMesh::CalculateUVUtilization(USkeletalMesh* SkeletalMesh, int32 UVChannel)
{
	// 直接使用Library函数
	return USkeletalMeshValidationLibrary::CalculateUVUtilization(SkeletalMesh, UVChannel);
}

#endif