// Copyright 2025-2026 LuoYiyan . All Rights Reserved.
#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Tools/MontageInterruptTool/MontageSlotInterruptDataAsset.h"
#include "MontageInterruptEditorLibrary.generated.h"

/**
 * 蒙太奇打断编辑器蓝图函数库
 * 精简版：只保留核心功能
 */

UCLASS()
class NEONGAME_API UMontageInterruptEditorLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	
	/** 获取插槽的显示名称（包含组信息） */
	UFUNCTION(BlueprintPure, Category = "Montage Interrupt Editor")
	static FString GetSlotDisplayName(FName SlotName, USkeleton* Skeleton);

	/** 获取插槽组的显示名称 */
	UFUNCTION(BlueprintPure, Category = "Montage Interrupt Editor")
	static FString GetGroupDisplayName(FName GroupName);

	/** 从骨架获取所有插槽名称 */
	UFUNCTION(BlueprintPure, Category = "Montage Interrupt Editor")
	static TArray<FName> GetAllSlotNamesFromSkeleton(const USkeleton* Skeleton);
	
	// ========== 编辑器工具 ==========
	/** 批量添加规则 */
	UFUNCTION(BlueprintCallable, Category = "Montage Interrupt Editor")
	static void BatchAddRules(UMontageSlotInterruptDataAsset* DataAsset, const TArray<FSlotInterruptRule>& Rules);

	/** 清空所有规则 */
	UFUNCTION(BlueprintCallable, Category = "Montage Interrupt Editor")
	static void ClearAllRules(UMontageSlotInterruptDataAsset* DataAsset);

	// ========== 调试和日志 ==========
	/** 打印规则配置到日志 */
	UFUNCTION(BlueprintCallable, Category = "Montage Interrupt Editor")
	static void LogRuleConfiguration(UMontageSlotInterruptDataAsset* DataAsset);

	/** 验证规则执行结果 */
	UFUNCTION(BlueprintCallable, Category = "Montage Interrupt Editor")
	static void ValidateRuleExecution(UMontageSlotInterruptDataAsset* DataAsset, FName SourceSlot, FName TargetSlot, bool& bShouldInterrupt, bool& bHasCustomRule);

	/** 获取规则执行路径 */
	UFUNCTION(BlueprintPure, Category = "Montage Interrupt Editor")
	static FString GetRuleExecutionPath(UMontageSlotInterruptDataAsset* DataAsset, FName SourceSlot, FName TargetSlot);

	/**获得骨骼下所有组名*/
	UFUNCTION(BlueprintPure, Category = "Montage Interrupt Editor")
	static void GetAllMontageFromSkeleton(const USkeleton* Skeleton, TArray<FName>& MontageGroupNames);

	/**根据插槽组名获得插槽名*/
	UFUNCTION(BlueprintPure, Category = "Montage Interrupt Editor")
	static void GetMontageSlotNamesFromGroup(const USkeleton* Skeleton, const FName& GroupName, TArray<FName>& MontageSlotNames);
	
}; 