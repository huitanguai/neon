// Copyright 2025-2026 LuoYiyan. All Rights Reserved.

#include "ValidationReportGenerator.h"
#include "Validation/StaticMeshValidationSettings.h"
#include "Validation/TextureValidationSettings.h"
#include "Validation/SkeletalMeshValidationSettings.h"
#include "Utilities/SkeletalMeshValidationLibrary.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "AssetRegistry/AssetData.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Engine/SkeletalMesh.h"
#include "HAL/PlatformFilemanager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/DateTime.h"
#include "Engine/Engine.h"

EAssetValidationExportResult UValidationReportGenerator::ExportStaticMeshValidationReport(const FString& FolderPath)
{
	const UStaticMeshValidationSettings* Settings = GetDefault<UStaticMeshValidationSettings>();
	if (!Settings)
	{
		UE_LOG(LogTemp, Error, TEXT("Failed to get StaticMeshValidationSettings"));
		return EAssetValidationExportResult::ExportFailed;
	}

	// 获取所有静态网格资产
	FAssetRegistryModule& AssetRegistryModule = FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry");
	IAssetRegistry& AssetRegistry = AssetRegistryModule.Get();

	TArray<FAssetData> AssetDataList;
	FARFilter Filter;
	Filter.ClassPaths.Add(UStaticMesh::StaticClass()->GetClassPathName());

	if (!FolderPath.IsEmpty())
	{
		// 确保路径格式正确
		FString CleanPath = FolderPath;
		if (!CleanPath.StartsWith(TEXT("/")))
		{
			CleanPath = TEXT("/") + CleanPath;
		}
		Filter.PackagePaths.Add(FName(*CleanPath));
		Filter.bRecursivePaths = true;
	}

	AssetRegistry.GetAssets(Filter, AssetDataList);

	if (AssetDataList.Num() == 0)
	{
		UE_LOG(LogTemp, Warning, TEXT("No static meshes found in the specified path"));
		return EAssetValidationExportResult::NoAssetsFound;
	}

	// 创建CSV内容
	FString CSVContent;
	CSVContent += TEXT("Asset Path,Asset Name,Category,Triangle Count,Max Allowed,Status,Nanite Enabled,Nanite Required,Message\n");

	int32 PassCount = 0;
	int32 WarningCount = 0;
	int32 ErrorCount = 0;

	for (const FAssetData& AssetData : AssetDataList)
	{
		UStaticMesh* StaticMesh = Cast<UStaticMesh>(AssetData.GetAsset());
		if (!StaticMesh)
			continue;

		FString AssetPath = AssetData.GetSoftObjectPath().ToString();
		FString AssetName = AssetData.AssetName.ToString();

		// 使用统一的验证函数
		FString Status, Message, Category;
		int32 TriangleCount, MaxTriangles;
		bool bNaniteEnabled, bNaniteRequired;

		ValidateSingleStaticMesh(StaticMesh, AssetPath, Status, Message, Category,
			TriangleCount, MaxTriangles, bNaniteEnabled, bNaniteRequired);

		// 统计
		if (Status == TEXT("Pass"))
		{
			PassCount++;
		}
		else if (Status == TEXT("Error"))
		{
			ErrorCount++;
		}
		else
		{
			WarningCount++;
		}

		// 写入CSV行
		FString Line = FString::Printf(TEXT("\"%s\",\"%s\",\"%s\",%d,%d,\"%s\",\"%s\",\"%s\",\"%s\"\n"),
			*AssetPath,
			*AssetName,
			*Category,
			TriangleCount,
			MaxTriangles,
			*Status,
			bNaniteEnabled ? TEXT("Yes") : TEXT("No"),
			bNaniteRequired ? TEXT("Yes") : TEXT("No"),
			*Message
		);
		CSVContent += Line;
	}

	// 添加统计信息
	AppendCSVStatistics(CSVContent, AssetDataList.Num(), PassCount, WarningCount, ErrorCount);

	// 保存文件
	FString OutputPath = GenerateCSVPath(TEXT("StaticMesh"));

	if (!EnsureDirectoryExists(FPaths::GetPath(OutputPath)))
	{
		return EAssetValidationExportResult::ExportFailed;
	}

	bool bSuccess = FFileHelper::SaveStringToFile(CSVContent, *OutputPath, FFileHelper::EEncodingOptions::ForceUTF8);

	if (bSuccess)
	{
		UE_LOG(LogTemp, Log, TEXT("Static mesh validation report exported to: %s"), *OutputPath);
		return EAssetValidationExportResult::Success;
	}
	else
	{
		UE_LOG(LogTemp, Error, TEXT("Failed to export static mesh validation report"));
		return EAssetValidationExportResult::ExportFailed;
	}
}

EAssetValidationExportResult UValidationReportGenerator::ExportTextureValidationReport(const FString& FolderPath)
{
	const UTextureValidationSettings* Settings = GetDefault<UTextureValidationSettings>();
	if (!Settings)
	{
		UE_LOG(LogTemp, Error, TEXT("Failed to get TextureValidationSettings"));
		return EAssetValidationExportResult::ExportFailed;
	}

	// 获取所有纹理资产
	FAssetRegistryModule& AssetRegistryModule = FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry");
	IAssetRegistry& AssetRegistry = AssetRegistryModule.Get();

	TArray<FAssetData> AssetDataList;
	FARFilter Filter;
	// 只使用Texture2D以保持与现有验证功能一致
	Filter.ClassPaths.Add(UTexture2D::StaticClass()->GetClassPathName());

	if (!FolderPath.IsEmpty())
	{
		// 确保路径格式正确
		FString CleanPath = FolderPath;
		if (!CleanPath.StartsWith(TEXT("/")))
		{
			CleanPath = TEXT("/") + CleanPath;
		}
		Filter.PackagePaths.Add(FName(*CleanPath));
		Filter.bRecursivePaths = true;
	}

	AssetRegistry.GetAssets(Filter, AssetDataList);

	if (AssetDataList.Num() == 0)
	{
		UE_LOG(LogTemp, Warning, TEXT("No textures found in the specified path"));
		return EAssetValidationExportResult::NoAssetsFound;
	}

	// 创建CSV内容
	FString CSVContent;
	CSVContent += TEXT("Asset Path,Asset Name,Size,Streaming,SVT,Power of Two,Status,Message\n");

	int32 PassCount = 0;
	int32 WarningCount = 0;
	int32 ErrorCount = 0;

	for (const FAssetData& AssetData : AssetDataList)
	{
		UTexture2D* Texture2D = Cast<UTexture2D>(AssetData.GetAsset());

		FString AssetPath = AssetData.GetSoftObjectPath().ToString();
		FString AssetName = AssetData.AssetName.ToString();

		if (!Texture2D)
			continue;

		// 获取纹理信息
		int32 Width = Texture2D->GetSizeX();
		int32 Height = Texture2D->GetSizeY();
		FString SizeInfo = FString::Printf(TEXT("%dx%d"), Width, Height);
		bool bIsPowerOfTwo = FMath::IsPowerOfTwo(Width) && FMath::IsPowerOfTwo(Height);

		bool bStreamingEnabled = !Texture2D->NeverStream;
		bool bSVTEnabled = Texture2D->VirtualTextureStreaming;

		// 检查各项规则
		bool bStreamingExcluded = Settings->IsTextureGroupExcludedFromStreaming(Texture2D->LODGroup);
		bool bSVTRequired = Settings->IsTextureGroupRequiredForSVT(Texture2D->LODGroup);
		bool bPowerOfTwoExcluded = Settings->IsTextureGroupExcludedFromPowerOfTwo(Texture2D->LODGroup);

		FString Status = TEXT("Pass");
		FString Message = TEXT("");

		bool bAllPass = true;

		// 检查Streaming
		if (Settings->bEnableTextureStreamingCheck && !bStreamingExcluded && !bStreamingEnabled)
		{
			bAllPass = false;
			Status = Settings->bTextureStreamingAsError ? TEXT("Error") : TEXT("Warning");
			Message += TEXT("Streaming disabled; ");
		}

		// 检查SVT
		if (Settings->bEnableSVTCheck && bSVTRequired && !bSVTEnabled)
		{
			bAllPass = false;
			Status = Settings->bSVTAsError ? TEXT("Error") : TEXT("Warning");
			Message += TEXT("SVT not enabled; ");
		}

		// 检查2的幂次
		if (Settings->bEnablePowerOfTwoCheck && !bPowerOfTwoExcluded && !bIsPowerOfTwo)
		{
			bAllPass = false;
			Status = Settings->bPowerOfTwoAsError ? TEXT("Error") : TEXT("Warning");
			Message += TEXT("Not power of two; ");
		}

		if (bAllPass)
		{
			Status = TEXT("Pass");
			Message = TEXT("All checks passed");
			PassCount++;
		}
		else if (Status == TEXT("Error"))
		{
			ErrorCount++;
		}
		else
		{
			WarningCount++;
		}

		// 写入CSV行
		FString Line = FString::Printf(TEXT("\"%s\",\"%s\",\"%s\",\"%s\",\"%s\",\"%s\",\"%s\",\"%s\"\n"),
			*AssetPath,
			*AssetName,
			*SizeInfo,
			bStreamingEnabled ? TEXT("Yes") : TEXT("No"),
			bSVTEnabled ? TEXT("Yes") : TEXT("No"),
			bIsPowerOfTwo ? TEXT("Yes") : TEXT("No"),
			*Status,
			*Message
		);
		CSVContent += Line;
	}

	// 添加统计信息
	AppendCSVStatistics(CSVContent, AssetDataList.Num(), PassCount, WarningCount, ErrorCount);

	// 保存文件
	FString OutputPath = GenerateCSVPath(TEXT("Texture"));

	if (!EnsureDirectoryExists(FPaths::GetPath(OutputPath)))
	{
		return EAssetValidationExportResult::ExportFailed;
	}

	bool bSuccess = FFileHelper::SaveStringToFile(CSVContent, *OutputPath, FFileHelper::EEncodingOptions::ForceUTF8);

	if (bSuccess)
	{
		UE_LOG(LogTemp, Log, TEXT("Texture validation report exported to: %s"), *OutputPath);
		return EAssetValidationExportResult::Success;
	}
	else
	{
		UE_LOG(LogTemp, Error, TEXT("Failed to export texture validation report"));
		return EAssetValidationExportResult::ExportFailed;
	}
}

EAssetValidationExportResult UValidationReportGenerator::ExportSkeletalMeshValidationReport(const FString& FolderPath)
{
	const USkeletalMeshValidationSettings* Settings = GetDefault<USkeletalMeshValidationSettings>();
	if (!Settings)
	{
		UE_LOG(LogTemp, Error, TEXT("Failed to get SkeletalMeshValidationSettings"));
		return EAssetValidationExportResult::ExportFailed;
	}

	// 获取所有骨骼网格资产
	FAssetRegistryModule& AssetRegistryModule = FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry");
	IAssetRegistry& AssetRegistry = AssetRegistryModule.Get();

	TArray<FAssetData> AssetDataList;
	FARFilter Filter;
	Filter.ClassPaths.Add(USkeletalMesh::StaticClass()->GetClassPathName());

	if (!FolderPath.IsEmpty())
	{
		// 确保路径格式正确
		FString CleanPath = FolderPath;
		if (!CleanPath.StartsWith(TEXT("/")))
		{
			CleanPath = TEXT("/") + CleanPath;
		}
		Filter.PackagePaths.Add(FName(*CleanPath));
		Filter.bRecursivePaths = true;
	}

	AssetRegistry.GetAssets(Filter, AssetDataList);

	if (AssetDataList.Num() == 0)
	{
		UE_LOG(LogTemp, Warning, TEXT("No skeletal meshes found in the specified path"));
		return EAssetValidationExportResult::NoAssetsFound;
	}

	// 创建CSV内容
	FString CSVContent;
	CSVContent += TEXT("Asset Path,Asset Name,Triangle Count,Max Allowed,Nanite Enabled,UV Utilization,Status,Message\n");

	int32 PassCount = 0;
	int32 WarningCount = 0;
	int32 ErrorCount = 0;

	for (const FAssetData& AssetData : AssetDataList)
	{
		USkeletalMesh* SkeletalMesh = Cast<USkeletalMesh>(AssetData.GetAsset());
		if (!SkeletalMesh)
			continue;

		FString AssetPath = AssetData.GetSoftObjectPath().ToString();
		FString AssetName = AssetData.AssetName.ToString();

		// 获取骨骼网格基本信息
		int32 TriangleCount = 0;
		int32 VertexCount = 0;
		int32 LODCount = 0;
		int32 UVChannelCount = 0;
		USkeletalMeshValidationLibrary::GetSkeletalMeshInfo(SkeletalMesh, TriangleCount, VertexCount, LODCount, UVChannelCount);

		// 获取面数限制
		int32 MaxTriangles = Settings->GetMaxTriangleCountForPath(AssetPath);

		// 检查Nanite (骨骼网格不支持Nanite，永远返回false)
		bool bNaniteEnabled = false;
		// 骨骼网格体不支持Nanite技术，这里始终为false

		// 检查UV利用率
		TArray<int32> UVChannelsToCheck = Settings->GetUVChannelsToCheck();
		TArray<int32> PassedChannels;
		TArray<int32> FailedChannels;
		bool bUVUtilizationPass = USkeletalMeshValidationLibrary::CheckUVUtilization(
			SkeletalMesh, UVChannelsToCheck, Settings->MinUVUtilizationThreshold,
			Settings->bUVCheckModeAnyPass, PassedChannels, FailedChannels);

		FString Status = TEXT("Pass");
		FString Message = TEXT("");

		bool bAllPass = true;

		// 检查面数
		if (Settings->bEnablePolyCountCheck && TriangleCount > MaxTriangles)
		{
			bAllPass = false;
			Status = Settings->bPolyCountAsError ? TEXT("Error") : TEXT("Warning");
			Message += FString::Printf(TEXT("Triangle count exceeds limit (%d > %d); "), TriangleCount, MaxTriangles);
		}

		// 检查Nanite (骨骼网格不应该启用Nanite)
		if (Settings->bEnableNaniteCheck && bNaniteEnabled)
		{
			bAllPass = false;
			Status = Settings->bNaniteAsError ? TEXT("Error") : TEXT("Warning");
			Message += TEXT("Nanite incorrectly enabled on skeletal mesh; ");
		}

		// 检查UV利用率
		if (Settings->bEnableUVUtilizationCheck && !bUVUtilizationPass)
		{
			bAllPass = false;
			if (Settings->bUVUtilizationAsError)
			{
				Status = TEXT("Error");
			}
			else if (Status != TEXT("Error")) // 不覆盖已有的Error状态
			{
				Status = TEXT("Warning");
			}
			Message += FString::Printf(TEXT("UV utilization too low (threshold: %.2f); "), Settings->MinUVUtilizationThreshold);
		}

		if (bAllPass)
		{
			Status = TEXT("Pass");
			Message = TEXT("All checks passed");
			PassCount++;
		}
		else if (Status == TEXT("Error"))
		{
			ErrorCount++;
		}
		else
		{
			WarningCount++;
		}

		// 计算UV利用率字符串显示
		FString UVUtilizationStr = TEXT("N/A");
		if (UVChannelsToCheck.Num() > 0)
		{
			float AvgUtilization = 0.0f;
			int32 ValidChannels = 0;
			for (int32 Channel : UVChannelsToCheck)
			{
				float Utilization = USkeletalMeshValidationLibrary::CalculateUVUtilization(SkeletalMesh, Channel);
				if (Utilization >= 0.0f)
				{
					AvgUtilization += Utilization;
					ValidChannels++;
				}
			}
			if (ValidChannels > 0)
			{
				AvgUtilization /= ValidChannels;
				UVUtilizationStr = FString::Printf(TEXT("%.2f%%"), AvgUtilization * 100.0f);
			}
		}

		// 写入CSV行
		FString Line = FString::Printf(TEXT("\"%s\",\"%s\",%d,%d,\"%s\",\"%s\",\"%s\",\"%s\"\n"),
			*AssetPath,
			*AssetName,
			TriangleCount,
			MaxTriangles,
			bNaniteEnabled ? TEXT("Yes") : TEXT("No"),
			*UVUtilizationStr,
			*Status,
			*Message
		);
		CSVContent += Line;
	}

	// 添加统计信息
	AppendCSVStatistics(CSVContent, AssetDataList.Num(), PassCount, WarningCount, ErrorCount);

	// 保存文件
	FString OutputPath = GenerateCSVPath(TEXT("SkeletalMesh"));

	if (!EnsureDirectoryExists(FPaths::GetPath(OutputPath)))
	{
		return EAssetValidationExportResult::ExportFailed;
	}

	bool bSuccess = FFileHelper::SaveStringToFile(CSVContent, *OutputPath, FFileHelper::EEncodingOptions::ForceUTF8);

	if (bSuccess)
	{
		UE_LOG(LogTemp, Log, TEXT("Skeletal mesh validation report exported to: %s"), *OutputPath);
		return EAssetValidationExportResult::Success;
	}
	else
	{
		UE_LOG(LogTemp, Error, TEXT("Failed to export skeletal mesh validation report"));
		return EAssetValidationExportResult::ExportFailed;
	}
}

FString UValidationReportGenerator::GenerateCSVPath(const FString& ReportType)
{
	FString TimeStamp = FDateTime::Now().ToString(TEXT("%Y%m%d_%H%M%S"));
	FString FileName = FString::Printf(TEXT("%sValidationReport_%s.csv"), *ReportType, *TimeStamp);

	FString ExportDir = FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("ValidationReports"));
	IFileManager::Get().MakeDirectory(*ExportDir, true);

	return FPaths::Combine(ExportDir, FileName);
}

FString UValidationReportGenerator::SanitizeFileName(const FString& InName)
{
	FString Name = InName;
	Name.ReplaceInline(TEXT("/"), TEXT("_"));
	Name.ReplaceInline(TEXT("\\"), TEXT("_"));
	Name.ReplaceInline(TEXT(":"), TEXT("_"));
	Name.ReplaceInline(TEXT("*"), TEXT("_"));
	Name.ReplaceInline(TEXT("?"), TEXT("_"));
	Name.ReplaceInline(TEXT("\""), TEXT("_"));
	Name.ReplaceInline(TEXT("<"), TEXT("_"));
	Name.ReplaceInline(TEXT(">"), TEXT("_"));
	Name.ReplaceInline(TEXT("|"), TEXT("_"));
	return Name;
}

bool UValidationReportGenerator::ValidateSingleStaticMesh(UStaticMesh* StaticMesh, const FString& AssetPath,
	FString& OutStatus, FString& OutMessage, FString& OutCategory,
	int32& OutTriangleCount, int32& OutMaxAllowed,
	bool& OutNaniteEnabled, bool& OutNaniteRequired)
{
	const UStaticMeshValidationSettings* Settings = GetDefault<UStaticMeshValidationSettings>();
	if (!Settings || !StaticMesh)
	{
		OutStatus = TEXT("Error");
		OutMessage = TEXT("Invalid settings or asset");
		return false;
	}

	FString AssetName = FPaths::GetBaseFilename(AssetPath);

	// 检查面数
	OutTriangleCount = 0;
	if (StaticMesh->GetNumTriangles(0) > 0)
	{
		OutTriangleCount = StaticMesh->GetNumTriangles(0);
	}

	// 查找匹配的面数规则
	const FMeshTriangleRule* Rule = Settings->FindTriangleRuleForPath(AssetPath);
	OutCategory = Rule ? Rule->Category : TEXT("Unknown");
	OutMaxAllowed = Rule ? Rule->MaxTriangles : 50000;

	// 检查Nanite
	OutNaniteEnabled = StaticMesh->NaniteSettings.bEnabled;
	bool bInException = Settings->IsPathInNaniteException(AssetPath) || Settings->IsVATMesh(AssetName);
	OutNaniteRequired = Settings->bEnforceNanite && !bInException;

	OutStatus = TEXT("Pass");
	OutMessage = TEXT("");

	// 判断状态
	bool bTrianglePass = true;
	bool bNanitePass = true;

	if (Settings->bEnableTriangleCountCheck && Rule && OutTriangleCount > OutMaxAllowed)
	{
		bTrianglePass = false;
		OutStatus = Settings->bTriangleCountAsError ? TEXT("Error") : TEXT("Warning");
		OutMessage += FString::Printf(TEXT("Triangle count exceeds limit (%d > %d); "), OutTriangleCount, OutMaxAllowed);
	}

	if (OutNaniteRequired && !OutNaniteEnabled)
	{
		bNanitePass = false;
		OutStatus = Settings->bNaniteAsError ? TEXT("Error") : TEXT("Warning");
		OutMessage += TEXT("Nanite not enabled; ");
	}

	if (bTrianglePass && bNanitePass)
	{
		OutStatus = TEXT("Pass");
		OutMessage = TEXT("All checks passed");
	}

	return bTrianglePass && bNanitePass;
}

bool UValidationReportGenerator::EnsureDirectoryExists(const FString& DirectoryPath)
{
	if (!IFileManager::Get().DirectoryExists(*DirectoryPath))
	{
		if (!IFileManager::Get().MakeDirectory(*DirectoryPath, true))
		{
			UE_LOG(LogTemp, Error, TEXT("Failed to create directory: %s"), *DirectoryPath);
			return false;
		}
	}
	return true;
}

void UValidationReportGenerator::AppendCSVStatistics(FString& CSVContent, int32 TotalAssets, int32 PassCount, int32 WarningCount, int32 ErrorCount)
{
	CSVContent += TEXT("\n");
	CSVContent += FString::Printf(TEXT("Total Assets,%d\n"), TotalAssets);
	CSVContent += FString::Printf(TEXT("Pass Count,%d\n"), PassCount);
	CSVContent += FString::Printf(TEXT("Warning Count,%d\n"), WarningCount);
	CSVContent += FString::Printf(TEXT("Error Count,%d\n"), ErrorCount);
	CSVContent += FString::Printf(TEXT("Generation Time,%s\n"), *FDateTime::Now().ToString());
}