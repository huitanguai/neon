// Copyright 2025-2026 LuoYiyan. All Rights Reserved.

#include "SkeletalMeshValidationLibrary.h"
#include "Engine/SkeletalMesh.h"
#include "Rendering/SkeletalMeshRenderData.h"
#include "Rendering/SkeletalMeshLODRenderData.h"
#include "Rendering/StaticMeshVertexBuffer.h"
#include "MeshValidationCommon.h"

float USkeletalMeshValidationLibrary::CalculateUVUtilization(USkeletalMesh* SkeletalMesh, int32 UVChannel)
{
	// 使用通用实现
	return MeshValidationCommon::CalculateUVUtilization(SkeletalMesh, UVChannel);
}

float USkeletalMeshValidationLibrary::CalculateUVUtilizationForChannel(USkeletalMesh* SkeletalMesh, int32 UVChannel)
{
	// 内部实现现在委托给通用实现
	return MeshValidationCommon::CalculateUVUtilization(SkeletalMesh, UVChannel);
}

bool USkeletalMeshValidationLibrary::CheckUVUtilization(USkeletalMesh* SkeletalMesh, const TArray<int32>& UVChannelsToCheck,
	float MinUtilizationThreshold, bool bAnyPassMode,
	TArray<int32>& OutPassedChannels, TArray<int32>& OutFailedChannels)
{
	// 使用通用实现
	return MeshValidationCommon::CheckUVUtilization(SkeletalMesh, UVChannelsToCheck,
		MinUtilizationThreshold, bAnyPassMode, OutPassedChannels, OutFailedChannels);
}

bool USkeletalMeshValidationLibrary::GetSkeletalMeshInfo(USkeletalMesh* SkeletalMesh, int32& OutTriangleCount, int32& OutVertexCount,
	int32& OutLODCount, int32& OutUVChannelCount)
{
	// 初始化输出参数
	OutTriangleCount = 0;
	OutVertexCount = 0;
	OutLODCount = 0;
	OutUVChannelCount = 0;

	if (!SkeletalMesh || !SkeletalMesh->GetResourceForRendering())
	{
		return false;
	}

	FSkeletalMeshRenderData* RenderData = SkeletalMesh->GetResourceForRendering();

	// LOD数量
	OutLODCount = RenderData->LODRenderData.Num();

	if (OutLODCount > 0)
	{
		const FSkeletalMeshLODRenderData& LOD0 = RenderData->LODRenderData[0];

		// 面数和顶点数
		OutTriangleCount = LOD0.GetTotalFaces();
		OutVertexCount = LOD0.GetNumVertices();

		// UV通道数
		OutUVChannelCount = LOD0.GetNumTexCoords();
	}

	return true;
}