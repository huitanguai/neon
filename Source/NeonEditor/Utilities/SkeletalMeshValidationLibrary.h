// Copyright 2025-2026 LuoYiyan. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Engine/SkeletalMesh.h"
#include "SkeletalMeshValidationLibrary.generated.h"

UCLASS()
class NEONEDITOR_API USkeletalMeshValidationLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/**
	 * 计算骨骼网格体的UV利用率
	 * @param SkeletalMesh 要计算的骨骼网格体
	 * @param UVChannel UV通道索引（默认0）
	 * @return UV利用率（0.0-1.0之间，-1.0表示计算失败）
	 */
	UFUNCTION(BlueprintCallable, Category = "Skeletal Mesh Utils")
	static float CalculateUVUtilization(USkeletalMesh* SkeletalMesh, int32 UVChannel = 0);

	/**
	 * 检查UV利用率是否达标（支持多通道和不同模式）
	 * @param SkeletalMesh 要检查的骨骼网格体
	 * @param UVChannelsToCheck 要检查的UV通道数组
	 * @param MinUtilizationThreshold 最小利用率阈值
	 * @param bAnyPassMode true=任意一个通道满足即可，false=所有通道都必须满足
	 * @param OutPassedChannels 输出通过的通道列表
	 * @param OutFailedChannels 输出未通过的通道列表
	 * @return 是否通过检查
	 */
	UFUNCTION(BlueprintCallable, Category = "Skeletal Mesh Utils")
	static bool CheckUVUtilization(USkeletalMesh* SkeletalMesh, const TArray<int32>& UVChannelsToCheck,
		float MinUtilizationThreshold, bool bAnyPassMode,
		TArray<int32>& OutPassedChannels, TArray<int32>& OutFailedChannels);

	/**
	 * 获取骨骼网格体基本信息
	 * @param SkeletalMesh 骨骼网格体
	 * @param OutTriangleCount 输出面数
	 * @param OutVertexCount 输出顶点数
	 * @param OutLODCount 输出LOD数量
	 * @param OutUVChannelCount 输出UV通道数量
	 * @return 是否成功获取信息
	 */
	UFUNCTION(BlueprintCallable, Category = "Skeletal Mesh Utils")
	static bool GetSkeletalMeshInfo(USkeletalMesh* SkeletalMesh, int32& OutTriangleCount, int32& OutVertexCount,
	                               int32& OutLODCount, int32& OutUVChannelCount);

private:
	// UV利用率核心计算函数
	static float CalculateUVUtilizationForChannel(USkeletalMesh* SkeletalMesh, int32 UVChannel);
};