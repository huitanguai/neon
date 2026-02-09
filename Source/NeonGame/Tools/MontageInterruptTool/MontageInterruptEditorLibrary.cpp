// Copyright 2025-2026 LuoYiyan . All Rights Reserved.

#include "Tools/MontageInterruptTool/MontageInterruptEditorLibrary.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Modules/ModuleManager.h"
#include "Animation/Skeleton.h"
#include "Tools/MontageInterruptTool/MontageSlotInterruptDataAsset.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"
#include "Misc/FileHelper.h"
#include "HAL/PlatformFileManager.h"
#include "Misc/Paths.h"
#include "Tools/NeonLogSetting.h"

// ========== 骨架和插槽管理 ==========


FString UMontageInterruptEditorLibrary::GetSlotDisplayName(FName SlotName, USkeleton* Skeleton)
{
	if (!Skeleton)
	{
		return SlotName.ToString();
	}
	// 由于USkeleton没有标准GetSlotGroupName接口，这里只返回插槽名
	return SlotName.ToString();
}

FString UMontageInterruptEditorLibrary::GetGroupDisplayName(FName GroupName)
{
	if (GroupName == TEXT("FullBody"))
	{
		return TEXT("全身动画");
	}
	else if (GroupName == TEXT("UpperBody"))
	{
		return TEXT("上半身动画");
	}
	else if (GroupName == TEXT("LowerBody"))
	{
		return TEXT("下半身动画");
	}
	else if (GroupName == TEXT("Additive"))
	{
		return TEXT("叠加动画");
	}
	else
	{
		return GroupName.ToString();
	}
}

TArray<FName> UMontageInterruptEditorLibrary::GetAllSlotNamesFromSkeleton(const USkeleton* Skeleton)
{
	TArray<FName> AllSlotNames;
	if (!Skeleton)
	{
		return AllSlotNames;
	}
	
	const TArray<FAnimSlotGroup>& SlotGroups = Skeleton->GetSlotGroups();
	for (const FAnimSlotGroup& Group : SlotGroups)
	{
		for (const FName& SlotName : Group.SlotNames)
		{
			AllSlotNames.AddUnique(SlotName);
		}
	}
	
	return AllSlotNames;
}

// ========== 编辑器工具 ==========

void UMontageInterruptEditorLibrary::BatchAddRules(UMontageSlotInterruptDataAsset* DataAsset, const TArray<FSlotInterruptRule>& Rules)
{
	if (!DataAsset)
	{
		return;
	}
	for (const FSlotInterruptRule& Rule : Rules)
	{
		DataAsset->AddInterruptRule(Rule.SourceSlotName, Rule.TargetSlotName, Rule.bShouldInterrupt, Rule.Description);
	}
}

void UMontageInterruptEditorLibrary::ClearAllRules(UMontageSlotInterruptDataAsset* DataAsset)
{
	if (DataAsset)
	{
		DataAsset->ClearAllRules();
	}
}

// ========== 调试和日志 ==========

void UMontageInterruptEditorLibrary::LogRuleConfiguration(UMontageSlotInterruptDataAsset* DataAsset)
{
	if (!DataAsset)
	{
		NEON_UE_LOG(nullptr, LogNeonTools, Warning, TEXT("数据资产为空"));
		return;
	}
	NEON_UE_LOG(nullptr, LogNeonTools, Log, TEXT("=== 蒙太奇打断规则配置 ==="));
	NEON_UE_LOG(nullptr, LogNeonTools, Log, TEXT("配置名称: %s"), *DataAsset->ConfigName.ToString());
	if (DataAsset->TargetSkeleton)
	{
		NEON_UE_LOG(nullptr, LogNeonTools, Log, TEXT("目标骨架: %s"), *DataAsset->TargetSkeleton->GetPathName());
	}
	else
	{
		NEON_UE_LOG(nullptr, LogNeonTools, Warning, TEXT("未设置目标骨架"));
	}
	NEON_UE_LOG(nullptr, LogNeonTools, Log, TEXT("规则数量: %d"), DataAsset->InterruptRules.Num());
	for (int32 i = 0; i < DataAsset->InterruptRules.Num(); i++)
	{
		const FSlotInterruptRule& Rule = DataAsset->InterruptRules[i];
		NEON_UE_LOG(nullptr, LogNeonTools, Log, TEXT("规则 %d: %s -> %s (%s) %s"),
			i + 1,
			*Rule.SourceSlotName.ToString(),
			*Rule.TargetSlotName.ToString(),
			Rule.bShouldInterrupt ? TEXT("打断") : TEXT("共存"),
			*Rule.Description);
	}
}

void UMontageInterruptEditorLibrary::ValidateRuleExecution(UMontageSlotInterruptDataAsset* DataAsset, FName SourceSlot, FName TargetSlot, bool& bShouldInterrupt, bool& bHasCustomRule)
{
	bShouldInterrupt = false;
	bHasCustomRule = false;
	if (!DataAsset)
	{
		return;
	}
	bHasCustomRule = DataAsset->HasCustomRule(SourceSlot, TargetSlot);
	bShouldInterrupt = DataAsset->ShouldSlotInterrupt(SourceSlot, TargetSlot);
}

FString UMontageInterruptEditorLibrary::GetRuleExecutionPath(UMontageSlotInterruptDataAsset* DataAsset, FName SourceSlot, FName TargetSlot)
{
	if (!DataAsset)
	{
		return TEXT("数据资产为空");
	}
	FString Path = FString::Printf(TEXT("检查规则: %s -> %s\n"), *SourceSlot.ToString(), *TargetSlot.ToString());
	if (DataAsset->HasCustomRule(SourceSlot, TargetSlot))
	{
		const FSlotInterruptRule* Rule = DataAsset->FindRule(SourceSlot, TargetSlot);
		if (Rule)
		{
			Path += FString::Printf(TEXT("找到自定义规则: %s\n"), *Rule->Description);
			Path += FString::Printf(TEXT("结果: %s"), Rule->bShouldInterrupt ? TEXT("打断") : TEXT("共存"));
		}
	}
	else
	{
		Path += TEXT("未找到自定义规则\n");
		Path += TEXT("使用默认组规则\n");
		if (DataAsset->TargetSkeleton)
		{
			FName SourceGroup = NAME_None;
			FName TargetGroup = NAME_None;
			// 这里无法直接获取组名，留空
			Path += FString::Printf(TEXT("源插槽组: %s\n"), *SourceGroup.ToString());
			Path += FString::Printf(TEXT("目标插槽组: %s\n"), *TargetGroup.ToString());
			bool bSameGroup = false;
			Path += FString::Printf(TEXT("结果: %s"), bSameGroup ? TEXT("打断") : TEXT("共存"));
		}
		else
		{
			Path += TEXT("结果: 共存 (无骨架引用)");
		}
	}
	return Path;
}

void UMontageInterruptEditorLibrary::GetAllMontageFromSkeleton(const USkeleton* Skeleton, TArray<FName>& MontageGroupNames)
{
	MontageGroupNames.Empty();
	if (!Skeleton)
	{
		return;
	}
	const TArray<FAnimSlotGroup>& SlotGroups = Skeleton->GetSlotGroups();
	for (const FAnimSlotGroup& Group : SlotGroups)
	{
		MontageGroupNames.Add(Group.GroupName);
	}
	
}

void UMontageInterruptEditorLibrary::GetMontageSlotNamesFromGroup(const USkeleton* Skeleton, const FName& GroupName,
	TArray<FName>& MontageSlotNames)
{
	MontageSlotNames.Empty();
	if (!Skeleton)
	{
		return;
	}
	const TArray<FAnimSlotGroup>& SlotGroups = Skeleton->GetSlotGroups();
	for (const FAnimSlotGroup& Group : SlotGroups)
	{
		if (Group.GroupName == GroupName)
		{
			MontageSlotNames = Group.SlotNames;
			return;
		}
	}
	
	
}