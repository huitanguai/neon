// Copyright 2025-2026 LuoYiyan. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Engine/Texture2D.h"
#include "TextureValidationLibrary.generated.h"

UCLASS()
class NEONEDITOR_API UTextureValidationLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/**
	 * 检查纹理是否开启了Texture Streaming
	 * @param Texture2D 要检查的纹理
	 * @return true=开启流送, false=未开启流送
	 */
	UFUNCTION(BlueprintCallable, Category = "Texture Validation")
	static bool IsTextureStreamingEnabled(UTexture2D* Texture2D);

	/**
	 * 检查纹理是否开启了Virtual Texture Streaming (SVT)
	 * @param Texture2D 要检查的纹理
	 * @return true=开启SVT, false=未开启SVT
	 */
	UFUNCTION(BlueprintCallable, Category = "Texture Validation")
	static bool IsVirtualTextureStreamingEnabled(UTexture2D* Texture2D);

	/**
	 * 检查纹理尺寸是否为2的幂次
	 * @param Texture2D 要检查的纹理
	 * @return true=符合2的幂次, false=不符合
	 */
	UFUNCTION(BlueprintCallable, Category = "Texture Validation")
	static bool IsPowerOfTwo(UTexture2D* Texture2D);

	/**
	 * 检查纹理是否超过指定尺寸
	 * @param Texture2D 要检查的纹理
	 * @param MaxWidth 最大宽度
	 * @param MaxHeight 最大高度
	 * @return true=超过限制, false=未超过限制
	 */
	UFUNCTION(BlueprintCallable, Category = "Texture Validation")
	static bool IsTextureSizeExceeded(UTexture2D* Texture2D, int32 MaxWidth, int32 MaxHeight);

	/**
	 * 获取纹理的LOD Group类型
	 * @param Texture2D 要检查的纹理
	 * @return LOD Group枚举值
	 */
	UFUNCTION(BlueprintCallable, Category = "Texture Validation")
	static TextureGroup GetTextureLODGroup(UTexture2D* Texture2D);

	/**
	 * 检查纹理是否在排除的LOD Group中
	 * @param Texture2D 要检查的纹理
	 * @param ExcludedGroups 排除的Group列表
	 * @return true=在排除列表中, false=不在排除列表中
	 */
	UFUNCTION(BlueprintCallable, Category = "Texture Validation")
	static bool IsTextureGroupExcluded(UTexture2D* Texture2D, const TArray<uint8>& ExcludedGroups);

	/**
	 * 获取纹理基本信息
	 * @param Texture2D 纹理对象
	 * @param OutWidth 输出宽度
	 * @param OutHeight 输出高度
	 * @param OutFormat 输出格式
	 * @param OutLODGroup 输出LOD Group
	 * @param OutHasStreaming 输出是否开启流送
	 * @param OutHasVirtualStreaming 输出是否开启虚拟流送
	 * @return 是否成功获取信息
	 */
	UFUNCTION(BlueprintCallable, Category = "Texture Validation")
	static bool GetTextureInfo(UTexture2D* Texture2D, int32& OutWidth, int32& OutHeight, 
	                          FString& OutFormat, uint8& OutLODGroup, 
	                          bool& OutHasStreaming, bool& OutHasVirtualStreaming);

	/**
	 * 将TextureGroup枚举转换为可读字符串
	 * @param Group 纹理组枚举
	 * @return 可读字符串
	 */
	UFUNCTION(BlueprintCallable, Category = "Texture Validation")
	static FString TextureGroupToString(TextureGroup Group);

	/**
	 * 计算纹理的像素利用率（基于Alpha通道的最小包围盒面积法）
	 * @param Texture2D 要检查的纹理
	 * @param AlphaThreshold Alpha阈值，大于此值的像素被认为是有效像素
	 * @return 像素利用率（0.0-1.0之间，-1.0表示计算失败）
	 */
	UFUNCTION(BlueprintCallable, Category = "Texture Validation")
	static float CalculatePixelUtilization(UTexture2D* Texture2D, float AlphaThreshold);

	/**
	 * 检查纹理像素利用率是否低于阈值
	 * @param Texture2D 要检查的纹理
	 * @param MinUtilizationThreshold 最小利用率阈值（默认0.05即5%）
	 * @param AlphaThreshold Alpha阈值（默认0.1）
	 * @param OutUtilization 输出实际利用率
	 * @param OutBoundingBox 输出最小包围盒（MinX, MinY, MaxX, MaxY）
	 * @return true=利用率合格，false=利用率过低
	 */
	UFUNCTION(BlueprintCallable, Category = "Texture Validation")
	static bool CheckPixelUtilization(UTexture2D* Texture2D, float MinUtilizationThreshold,
		float AlphaThreshold, float& OutUtilization, FIntRect& OutBoundingBox);

private:
	// 检查数字是否为2的幂次的辅助函数
	static bool IsPowerOfTwoNumber(int32 Number);

	// 获取纹理像素数据的辅助函数
	static bool GetTexturePixelData(UTexture2D* Texture2D, TArray<FColor>& OutPixelData, int32& OutWidth, int32& OutHeight);

	// 计算有效像素最小包围盒的辅助函数
	static FIntRect CalculateValidPixelBounds(const TArray<FColor>& PixelData, int32 Width, int32 Height, float AlphaThreshold);
};
