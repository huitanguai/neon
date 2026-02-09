// Copyright 2025-2026 LuoYiyan. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Engine/Engine.h"
#include "ValidationReportGenerator.generated.h"

// 导出结果枚举
UENUM(BlueprintType)
enum class EAssetValidationExportResult : uint8
{
	Success			UMETA(DisplayName = "Success"),		// 导出成功
	NoAssetsFound	UMETA(DisplayName = "No Assets Found"),	// 没有找到资产
	ExportFailed	UMETA(DisplayName = "Export Failed")		// 导出失败
};

//验证报告生成器 - 简化版Blueprint Function Library
UCLASS()
class NEONEDITOR_API UValidationReportGenerator : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Validation",meta = (DisplayName = "Export Static Mesh Validation Report"))
	static EAssetValidationExportResult ExportStaticMeshValidationReport(const FString& FolderPath);

	UFUNCTION(BlueprintCallable, Category = "Validation",meta = (DisplayName = "Export Texture Validation Report"))
	static EAssetValidationExportResult ExportTextureValidationReport(const FString& FolderPath);

	UFUNCTION(BlueprintCallable, Category = "Validation",meta = (DisplayName = "Export Skeletal Mesh Validation Report"))
	static EAssetValidationExportResult ExportSkeletalMeshValidationReport(const FString& FolderPath);

private:
	// 工具函数
	static FString GenerateCSVPath(const FString& ReportType);
	static FString SanitizeFileName(const FString& InName);
	static bool EnsureDirectoryExists(const FString& DirectoryPath);
	static void AppendCSVStatistics(FString& CSVContent, int32 TotalAssets, int32 PassCount, int32 WarningCount, int32 ErrorCount);

public:
	// 单个资产验证函数 - 供UI组件调用，避免验证逻辑重复
	UFUNCTION(BlueprintCallable, Category = "Validation", meta = (DisplayName = "Validate Single Static Mesh"))
	static bool ValidateSingleStaticMesh(UStaticMesh* StaticMesh, const FString& AssetPath,
		FString& OutStatus, FString& OutMessage, FString& OutCategory,
		int32& OutTriangleCount, int32& OutMaxAllowed,
		bool& OutNaniteEnabled, bool& OutNaniteRequired);
};