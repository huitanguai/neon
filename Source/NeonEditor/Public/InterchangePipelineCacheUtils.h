// Copyright 2025-2026 LuoYiyan . All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "InterchangePipelineCacheUtils.generated.h"

/**
 * Utility functions for managing Interchange Pipeline Cache
 */
UCLASS()
class NEONEDITOR_API UInterchangePipelineCacheUtils : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/**
	 * 检查资产是否有Interchange导入数据
	 * @param Asset 要检查的资产对象
	 * @return 是否有Interchange导入数据
	 */
	UFUNCTION(BlueprintCallable, CallInEditor, Category = "Interchange|Pipeline", Meta = (ReturnDisplayName = "有导入数据"))
	static bool HasInterchangeImportData(UObject* Asset);
	
	/**
	 *清除单个资产的Interchange Pipeline缓存
	 * @param Asset 要清除缓存的资产对象
	 * @return 是否清除成功
	 */
	UFUNCTION(BlueprintCallable, CallInEditor, Category = "Interchange|Pipeline", Meta = (ReturnDisplayName = "清除成功"))
	static bool ClearAssetPipelineCache(UObject* Asset);
	
	/**
	 * 获取资产的所有Pipeline实例
	 * @param Asset 要获取Pipeline的资产对象
	 * @return Pipeline对象数组，如果没有导入数据返回空数组
	 */
	UFUNCTION(BlueprintCallable, CallInEditor, Category = "Interchange|Pipeline", Meta = (ReturnDisplayName = "Pipeline列表"))
	static TArray<UObject*> GetAssetPipelines(UObject* Asset);

	/**
	 * 设置资产的Pipeline配置
	 * @param Asset 要设置Pipeline的资产对象
	 * @param Pipelines 要设置的Pipeline对象数组
	 * @return 是否成功设置
	 */
	UFUNCTION(BlueprintCallable, CallInEditor, Category = "Interchange|Pipeline", Meta = (ReturnDisplayName = "设置成功"))
	static bool SetAssetPipelines(UObject* Asset, const TArray<UObject*>& Pipelines);
	
};