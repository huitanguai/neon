// Copyright 2025-2026 LuoYiyan. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Engine/StaticMesh.h"
#include "StaticMeshValidationLibrary.generated.h"

UCLASS()
class NEONEDITOR_API UStaticMeshValidationLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/**
	 * 计算静态网格体的UV利用率
	 * @param StaticMesh 要计算的静态网格体
	 * @param UVChannel UV通道索引（默认0）
	 * @return UV利用率（0.0-1.0之间，-1.0表示计算失败）
	 */
	UFUNCTION(BlueprintCallable, Category = "Static Mesh Utils")
	static float CalculateUVUtilization(UStaticMesh* StaticMesh, int32 UVChannel = 0);

	/**
	 * 检查UV利用率是否达标（支持多通道和不同模式）
	 * @param StaticMesh 要检查的静态网格体
	 * @param UVChannelsToCheck 要检查的UV通道数组
	 * @param MinUtilizationThreshold 最小利用率阈值
	 * @param bAnyPassMode true=任意一个通道满足即可，false=所有通道都必须满足
	 * @param OutPassedChannels 输出通过的通道列表
	 * @param OutFailedChannels 输出未通过的通道列表
	 * @return 是否通过检查
	 */
	UFUNCTION(BlueprintCallable, Category = "Static Mesh Utils")
	static bool CheckUVUtilization(UStaticMesh* StaticMesh, const TArray<int32>& UVChannelsToCheck, 
		float MinUtilizationThreshold, bool bAnyPassMode, 
		TArray<int32>& OutPassedChannels, TArray<int32>& OutFailedChannels);

	/**
	 * 获取静态网格体基本信息
	 * @param StaticMesh 静态网格体
	 * @param OutTriangleCount 输出面数
	 * @param OutVertexCount 输出顶点数
	 * @param OutLODCount 输出LOD数量
	 * @param OutUVChannelCount 输出UV通道数量
	 * @param OutHasNanite 输出是否启用Nanite
	 * @return 是否成功获取信息
	 */
	UFUNCTION(BlueprintCallable, Category = "Static Mesh Utils")
	static bool GetStaticMeshInfo(UStaticMesh* StaticMesh, int32& OutTriangleCount, int32& OutVertexCount, 
	                             int32& OutLODCount, int32& OutUVChannelCount, bool& OutHasNanite);

private:
	// UV利用率核心计算函数
	static float CalculateUVUtilizationForChannel(UStaticMesh* StaticMesh, int32 UVChannel);
};