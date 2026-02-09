// Copyright Epic Games, Inc. All Rights Reserved.

#include "EditorValidator_Montages.h"
#include "Animation/AnimMontage.h"
#include "Tools/ToolsSettings/ToolsGeneralSettings.h"
#include "Animation/Skeleton.h"
#include UE_INLINE_GENERATED_CPP_BY_NAME(EditorValidator_Montages)

#define LOCTEXT_NAMESPACE "EditorValidator"

UEditorValidator_Montages::UEditorValidator_Montages()
	: Super()
{
}

bool UEditorValidator_Montages::CanValidateAsset_Implementation(const FAssetData& InAssetData, UObject* InAsset, FDataValidationContext& InContext) const
{
	// 只验证蒙太奇资产
	// return InAsset != nullptr && InAsset->IsA<UAnimMontage>();
	
	//xc 补充剔除指定骨架的隐藏 骨架不在这两个目录下 跳过判断
	///Game/Characters/Monster
	////Game/Characters/Heroes
	////MetaHumanCharacter/Female/Medium/NormalWeight/Body/
	////Game/Characters/Heroes/Male/NewMetaHumanCharacter/Body
	const UAnimMontage* Montage = Cast<UAnimMontage>(InAsset);
	if (!Montage)
	{
		return false;
	}

	const USkeleton* Skel = Montage->GetSkeleton();
	if (!Skel)
	{
		return false;
	}
	
	const FString SkelPath = Skel->GetPathName();

	static const FString PrefixMonster = TEXT("/Game/Characters/Monster/");
	static const FString PrefixHeroes  = TEXT("/Game/Characters/Heroes/");
	static const FString PrefixSkeleton = TEXT("/MetaHumanCharacter/Female/Medium/NormalWeight/Body/");
	
	const bool bUnderAllowedFolders =
		SkelPath.StartsWith(PrefixMonster, ESearchCase::IgnoreCase) ||
		SkelPath.StartsWith(PrefixHeroes,  ESearchCase::IgnoreCase) ||
		SkelPath.StartsWith(PrefixSkeleton,  ESearchCase::IgnoreCase);

	return bUnderAllowedFolders;
}



EDataValidationResult UEditorValidator_Montages::ValidateLoadedAsset_Implementation(const FAssetData& InAssetData, UObject* InAsset, FDataValidationContext& Context)
{
	check(InAsset);

	UAnimMontage* Montage = Cast<UAnimMontage>(InAsset);
	if (!Montage)
	{
		return EDataValidationResult::NotValidated;
	}

	// 获取配置
	const UToolsGeneralSettings* Settings = GetDefault<UToolsGeneralSettings>();
	if (!Settings || !Settings->bValidateMontageSlotOnSubmit)
	{
		// 如果未启用验证，直接通过
		AssetPasses(InAsset);
		return EDataValidationResult::Valid;
	}

	// 检查是否使用了禁止的插槽
	FName ForbiddenSlot;
	if (IsMontageUsingForbiddenSlot(Montage, ForbiddenSlot))
	{
		AssetFails(InAsset,
			FText::Format(LOCTEXT("Montage_ForbiddenSlot",
				"蒙太奇使用了禁止的插槽 '{0}'！\n\n请修改为合适的插槽（如 {1}）后再提交。\n\n可以在 Project Settings -> Tools General Settings -> Montage Auto Slot 中配置允许的插槽。"),
				FText::FromName(ForbiddenSlot),
				FText::FromName(Settings->DefaultMontageSlotName)));
		return EDataValidationResult::Invalid;
	}

	AssetPasses(InAsset);
	return EDataValidationResult::Valid;
}

bool UEditorValidator_Montages::IsMontageUsingForbiddenSlot(UAnimMontage* Montage, FName& OutForbiddenSlot) const
{
	if (!Montage)
	{
		return false;
	}

	const UToolsGeneralSettings* Settings = GetDefault<UToolsGeneralSettings>();
	if (!Settings || Settings->ForbiddenMontageSlotNames.Num() == 0)
	{
		return false;
	}

	// 检查蒙太奇的所有插槽轨道
	for (const FSlotAnimationTrack& SlotTrack : Montage->SlotAnimTracks)
	{
		if (Settings->ForbiddenMontageSlotNames.Contains(SlotTrack.SlotName))
		{
			OutForbiddenSlot = SlotTrack.SlotName;
			return true;
		}
	}

	return false;
}

#undef LOCTEXT_NAMESPACE
