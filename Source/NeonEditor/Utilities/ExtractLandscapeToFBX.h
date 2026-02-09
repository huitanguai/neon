// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "ExtractLandscapeToFBX.generated.h"

class FExtender;
class FMenuBuilder;

UCLASS()
class NEONEDITOR_API UExtractLandscapeToFBX : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:

	// 注册内容浏览器上下文菜单
	static void RegisterContentBrowserContextMenu();

	// 注销内容浏览器上下文菜单
	static void UnregisterContentBrowserContextMenu();

	// 创建资产选择菜单扩展器
	static TSharedRef<FExtender> OnExtendContentBrowserAssetSelectionMenu(const TArray<FAssetData>& SelectedAssets);

	static void AddAssetContextMenuEntries(FMenuBuilder& MenuBuilder, TArray<FAssetData> SelectedAssets);

	UFUNCTION()
	static void ExportLandscapeToFBX(const TArray<FAssetData>& SelectedAssets);
};

