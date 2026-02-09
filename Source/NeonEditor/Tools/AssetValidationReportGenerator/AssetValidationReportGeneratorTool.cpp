// Copyright 2025-2026 LuoYiyan. All Rights Reserved.

#include "AssetValidationReportGeneratorTool.h"
#include "SAssetValidationReportGenerator.h"
#include "Framework/Docking/TabManager.h"
#include "Widgets/Docking/SDockTab.h"
#include "ToolMenus.h"
#include "LevelEditor.h"
#include "WorkspaceMenuStructure.h"
#include "WorkspaceMenuStructureModule.h"
#include "Framework/Docking/WorkspaceItem.h"

#define LOCTEXT_NAMESPACE "AssetValidationReportGenerator"

static const FName AssetValidationReportGeneratorTabId("AssetValidationReportGenerator");

void FAssetValidationReportGeneratorTool::RegisterMenus()
{
	// 正确注册到Tools菜单下
	FGlobalTabmanager::Get()->RegisterNomadTabSpawner(
		AssetValidationReportGeneratorTabId,
		FOnSpawnTab::CreateStatic(&FAssetValidationReportGeneratorTool::SpawnAssetValidationReportGeneratorTab))
		.SetDisplayName(LOCTEXT("AssetValidationReportGeneratorTabTitle", "存量引擎资产扫描&修复工具"))
		.SetTooltipText(LOCTEXT("AssetValidationReportGeneratorTooltip", "扫描、验证和修复引擎存量资产"))
		.SetGroup(WorkspaceMenu::GetMenuStructure().GetToolsCategory())
		.SetIcon(FSlateIcon(FAppStyle::GetAppStyleSetName(), "Icons.Toolbar.Export"));
}

void FAssetValidationReportGeneratorTool::ShowAssetValidationReportGeneratorWindow()
{
	FGlobalTabmanager::Get()->TryInvokeTab(AssetValidationReportGeneratorTabId);
}

TSharedRef<SDockTab> FAssetValidationReportGeneratorTool::SpawnAssetValidationReportGeneratorTab(const FSpawnTabArgs& Args)
{
	return SNew(SDockTab)
		.TabRole(ETabRole::NomadTab)
		[
			SNew(SAssetValidationReportGenerator)
		];
}

#undef LOCTEXT_NAMESPACE