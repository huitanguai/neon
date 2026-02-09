// Copyright 2025-2026 LuoYiyan . All Rights Reserved.
#include "Tools/MontageInterruptTool/MontageSlotInterruptDataAsset.h"
#include "Animation/Skeleton.h"

UMontageSlotInterruptDataAsset::UMontageSlotInterruptDataAsset()
{
	ConfigName = TEXT("DefaultConfig");
	TargetSkeleton = nullptr;
}

bool UMontageSlotInterruptDataAsset::ShouldSlotInterrupt(FName SourceSlot, FName TargetSlot) const
{
	// 首先检查是否有自定义规则
	if (HasCustomRule(SourceSlot, TargetSlot))
	{
		const FSlotInterruptRule* Rule = FindRule(SourceSlot, TargetSlot);
		if (Rule)
		{
			return Rule->bShouldInterrupt;
		}
	}
	
	// 如果没有自定义规则，使用默认组规则
	return CheckDefaultGroupRules(SourceSlot, TargetSlot);
}

bool UMontageSlotInterruptDataAsset::HasCustomRule(FName SourceSlot, FName TargetSlot) const
{
	return FindRule(SourceSlot, TargetSlot) != nullptr;
}

TArray<FSlotInterruptRule> UMontageSlotInterruptDataAsset::GetRulesForSlot(FName SlotName) const
{
	TArray<FSlotInterruptRule> Rules;
	
	for (const FSlotInterruptRule& Rule : InterruptRules)
	{
		if (Rule.SourceSlotName == SlotName || Rule.TargetSlotName == SlotName)
		{
			Rules.Add(Rule);
		}
	}
	
	return Rules;
}

void UMontageSlotInterruptDataAsset::AddInterruptRule(FName SourceSlot, FName TargetSlot, bool bInterrupt, const FString& Description)
{
	// 移除已存在的规则
	RemoveInterruptRule(SourceSlot, TargetSlot);
	
	// 添加新规则
	FSlotInterruptRule NewRule(SourceSlot, TargetSlot, bInterrupt, Description);
	InterruptRules.Add(NewRule);
}

void UMontageSlotInterruptDataAsset::RemoveInterruptRule(FName SourceSlot, FName TargetSlot)
{
	for (int32 i = InterruptRules.Num() - 1; i >= 0; i--)
	{
		if (InterruptRules[i].SourceSlotName == SourceSlot && InterruptRules[i].TargetSlotName == TargetSlot)
		{
			InterruptRules.RemoveAt(i);
		}
	}
}

void UMontageSlotInterruptDataAsset::ClearAllRules()
{
	InterruptRules.Empty();
}

const FSlotInterruptRule* UMontageSlotInterruptDataAsset::FindRule(FName SourceSlot, FName TargetSlot) const
{
	for (const FSlotInterruptRule& Rule : InterruptRules)
	{
		if (Rule.SourceSlotName == SourceSlot && Rule.TargetSlotName == TargetSlot)
		{
			return &Rule;
		}
	}
	
	return nullptr;
}

bool UMontageSlotInterruptDataAsset::CheckDefaultGroupRules(FName SourceSlot, FName TargetSlot) const
{
	if (!TargetSkeleton)
	{
		return false; // 没有骨架引用时，默认不打断
	}
	
	FName SourceGroup = TargetSkeleton->GetSlotGroupName(SourceSlot);
	FName TargetGroup = TargetSkeleton->GetSlotGroupName(TargetSlot);
	
	// 同组打断，不同组共存
	return (SourceGroup == TargetGroup && SourceGroup != NAME_None);
}
