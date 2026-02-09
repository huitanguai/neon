// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "Tools/MontageSlotAutoCreator/MontageAutoSlotDataAsset.h"
#include "ToolsGeneralSettings.generated.h"

UCLASS(Config=EditorSettings, meta=(DisplayName="Tools General Settings"),DefaultConfig)
class NEONEDITOR_API UToolsGeneralSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UToolsGeneralSettings();

	virtual FName GetCategoryName() const override;
	virtual FText GetSectionText() const override;

	/**
	 * 是否启用蒙太奇自动插槽分配功能
	 * 关闭后，创建新蒙太奇时不会自动分配插槽
	 */
	UPROPERTY(Config, EditAnywhere, Category="MontageAutoSlot",
		meta=(DisplayName="Enable Auto Slot Assignment",
			  ToolTip="是否启用蒙太奇自动插槽分配功能\n\n启用时：创建新蒙太奇会自动根据命名规则分配插槽\n关闭时：保持UE原生行为，所有蒙太奇默认使用DefaultSlot"))
	bool bEnableMontageAutoSlot = true;

	/**
	 * 蒙太奇自动插槽配置 DataAsset
	 * 用于配置蒙太奇名称关键词到插槽的映射关系
	 */
	UPROPERTY(Config, EditAnywhere, Category="MontageAutoSlot",
		meta=(DisplayName="Montage Auto Slot Data Asset",
			  ToolTip="蒙太奇自动插槽配置资源 - 配置关键词到插槽的映射关系\n\n当创建新的蒙太奇时，系统会根据这个DataAsset中的规则自动分配插槽",
			  CategoryDisplayName="Montage Auto Slot",
			  AllowedClasses="/Script/NeonEditor.MontageAutoSlotDataAsset",
			  ShowOnlyInnerProperties="false"))
	TSoftObjectPtr<UMontageAutoSlotDataAsset> MontageAutoSlotDataAsset;

	/**
	 * 是否在提交时验证蒙太奇插槽
	 * 启用后，提交使用 DefaultSlot 的蒙太奇会被阻止
	 */
	UPROPERTY(Config, EditAnywhere, Category="MontageAutoSlot",
		meta=(DisplayName="Validate Montage Slot On Submit",
			  ToolTip="是否在提交时验证蒙太奇插槽\n\n启用时：提交使用 DefaultSlot 的蒙太奇会被阻止\n关闭时：允许提交任何插槽的蒙太奇"))
	bool bValidateMontageSlotOnSubmit = true;

	/**
	 * 默认插槽名称
	 * 当蒙太奇名称没有匹配到任何关键词时使用的默认插槽
	 */
	UPROPERTY(Config, EditAnywhere, Category="MontageAutoSlot",
		meta=(DisplayName="Default Slot Name",
			  ToolTip="默认插槽名称 - 当蒙太奇名称没有匹配到任何关键词时使用\n\n默认值：FullBodySlot"))
	FName DefaultMontageSlotName = FName("FullBodySlot");

	/**
	 * 禁止使用的插槽名称列表
	 * 提交时会检查蒙太奇是否使用了这些插槽，如果使用则阻止提交
	 */
	UPROPERTY(Config, EditAnywhere, Category="MontageAutoSlot",
		meta=(DisplayName="Forbidden Slot Names",
			  ToolTip="禁止使用的插槽名称列表\n\n提交时会检查蒙太奇是否使用了这些插槽，如果使用则阻止提交"))
	TArray<FName> ForbiddenMontageSlotNames = { FName("DefaultSlot") };

};
