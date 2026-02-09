// Fill out your copyright notice in the Description page of Project Settings.

#include "Tools/ToolsSettings/ToolsGeneralSettings.h"

UToolsGeneralSettings::UToolsGeneralSettings()
{
	// 可以在这里设置默认的 DataAsset 路径; MontageAutoSlotDataAsset 不要设成 nullptr
}

FName UToolsGeneralSettings::GetCategoryName() const
{
	return TEXT("Editor");
}

FText UToolsGeneralSettings::GetSectionText() const
{
	return FText::FromString("EditorToolGeneralSettings");
}
