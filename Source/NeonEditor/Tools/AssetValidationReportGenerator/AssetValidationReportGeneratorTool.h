// Copyright 2025-2026 LuoYiyan. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"

/**
 * 资产验证报告生成器工具
 */
class NEONEDITOR_API FAssetValidationReportGeneratorTool
{
public:
	static void RegisterMenus();
	static void ShowAssetValidationReportGeneratorWindow();

private:
	static TSharedRef<class SDockTab> SpawnAssetValidationReportGeneratorTab(const class FSpawnTabArgs& Args);
};