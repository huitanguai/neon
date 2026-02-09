// Copyright 2025-2026 LuoYiyan. All Rights Reserved.

#include "StaticMeshValidationLibrary.h"
#include "Engine/StaticMesh.h"
#include "StaticMeshResources.h"
#include "Rendering/StaticMeshVertexBuffer.h"
#include "MeshValidationCommon.h"

float UStaticMeshValidationLibrary::CalculateUVUtilization(UStaticMesh* StaticMesh, int32 UVChannel)
{
    // 使用通用实现
    return MeshValidationCommon::CalculateUVUtilization(StaticMesh, UVChannel);
}

float UStaticMeshValidationLibrary::CalculateUVUtilizationForChannel(UStaticMesh* StaticMesh, int32 UVChannel)
{
    // 内部实现现在委托给通用实现
    return MeshValidationCommon::CalculateUVUtilization(StaticMesh, UVChannel);
}

bool UStaticMeshValidationLibrary::CheckUVUtilization(UStaticMesh* StaticMesh, const TArray<int32>& UVChannelsToCheck,
    float MinUtilizationThreshold, bool bAnyPassMode,
    TArray<int32>& OutPassedChannels, TArray<int32>& OutFailedChannels)
{
    // 使用通用实现
    return MeshValidationCommon::CheckUVUtilization(StaticMesh, UVChannelsToCheck,
        MinUtilizationThreshold, bAnyPassMode, OutPassedChannels, OutFailedChannels);
}

bool UStaticMeshValidationLibrary::GetStaticMeshInfo(UStaticMesh* StaticMesh, int32& OutTriangleCount, int32& OutVertexCount, 
                                                    int32& OutLODCount, int32& OutUVChannelCount, bool& OutHasNanite)
{
    // 初始化输出参数
    OutTriangleCount = 0;
    OutVertexCount = 0;
    OutLODCount = 0;
    OutUVChannelCount = 0;
    OutHasNanite = false;

    if (!StaticMesh || !StaticMesh->GetRenderData())
    {
        return false;
    }

    const FStaticMeshRenderData* RenderData = StaticMesh->GetRenderData();
    
    // LOD数量
    OutLODCount = RenderData->LODResources.Num();
    
    if (OutLODCount > 0)
    {
        const FStaticMeshLODResources& LOD0 = RenderData->LODResources[0];
        
        // 面数和顶点数
        OutTriangleCount = LOD0.GetNumTriangles();
        OutVertexCount = LOD0.GetNumVertices();
        
        // UV通道数
        OutUVChannelCount = LOD0.GetNumTexCoords();
    }

    // Nanite设置
    OutHasNanite = StaticMesh->NaniteSettings.bEnabled;

    return true;
}