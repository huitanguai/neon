// Copyright 2025-2026 LuoYiyan . All Rights Reserved.
#pragma once

#include "CoreMinimal.h"
#include "Animation/Skeleton.h"
#include "Engine/DataAsset.h"
#include "MontageSlotInterruptDataAsset.generated.h"

/** 插槽打断规则数据 */
USTRUCT(BlueprintType)
struct NEONGAME_API FSlotInterruptRule
{
	GENERATED_USTRUCT_BODY()

	/** 源插槽名称（新播放的插槽） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rule")
	FName SourceSlotName;

	/** 目标插槽名称（被打断的插槽） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rule")
	FName TargetSlotName;

	/** 是否打断（true=打断，false=共存） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rule")
	bool bShouldInterrupt;

	/** 规则描述 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rule")
	FString Description;

	FSlotInterruptRule()
		: SourceSlotName(NAME_None)
		, TargetSlotName(NAME_None)
		, bShouldInterrupt(true)
		, Description(TEXT(""))
	{}

	FSlotInterruptRule(FName InSource, FName InTarget, bool bInInterrupt, const FString& InDesc = TEXT(""))
		: SourceSlotName(InSource)
		, TargetSlotName(InTarget)
		, bShouldInterrupt(bInInterrupt)
		, Description(InDesc)
	{}
};

/**
 * 蒙太奇插槽打断配置数据资产
 * 规则：自定义规则 > UE5默认行为（同组打断，跨组共存）
 */
UCLASS(BlueprintType)
class NEONGAME_API UMontageSlotInterruptDataAsset : public UDataAsset
{
	GENERATED_BODY()

public:
	UMontageSlotInterruptDataAsset();

	/** 配置名称 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Config")
	FName ConfigName;

	/** 作用的骨架资产 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skeleton")
	TObjectPtr<USkeleton> TargetSkeleton;

	/** 插槽打断规则列表 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interrupt Rules", meta = (TitleProperty = "Description"))
	TArray<FSlotInterruptRule> InterruptRules;

public:
	/** 检查源插槽是否应该打断目标插槽 */
	UFUNCTION(BlueprintPure, Category = "Interrupt Rules")
	bool ShouldSlotInterrupt(FName SourceSlot, FName TargetSlot) const;

	/** 检查是否存在指定插槽对的自定义规则 */
	UFUNCTION(BlueprintPure, Category = "Interrupt Rules")
	bool HasCustomRule(FName SourceSlot, FName TargetSlot) const;

	/** 获取所有涉及指定插槽的规则 */
	UFUNCTION(BlueprintPure, Category = "Interrupt Rules")
	TArray<FSlotInterruptRule> GetRulesForSlot(FName SlotName) const;

	/** 添加打断规则 */
	UFUNCTION(BlueprintCallable, Category = "Interrupt Rules")
	void AddInterruptRule(FName SourceSlot, FName TargetSlot, bool bInterrupt, const FString& Description = TEXT(""));

	/** 移除指定插槽对的规则 */
	UFUNCTION(BlueprintCallable, Category = "Interrupt Rules")
	void RemoveInterruptRule(FName SourceSlot, FName TargetSlot);

	/** 清空所有规则 */
	UFUNCTION(BlueprintCallable, Category = "Interrupt Rules")
	void ClearAllRules();

	/** 查找指定插槽对的规则 */
	const FSlotInterruptRule* FindRule(FName SourceSlot, FName TargetSlot) const;

	/** 检查默认组规则 */
	bool CheckDefaultGroupRules(FName SourceSlot, FName TargetSlot) const;
};
