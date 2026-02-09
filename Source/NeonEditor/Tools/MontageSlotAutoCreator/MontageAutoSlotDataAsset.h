// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "MontageAutoSlotDataAsset.generated.h"

/**
 * 插槽关键词配置结构体
 */
USTRUCT(BlueprintType)
struct NEONEDITOR_API FSlotKeywordsConfig
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Keywords",
		meta=(DisplayName="Keywords", ToolTip="映射到该插槽的所有关键词"))
	TArray<FName> Keywords;

	FSlotKeywordsConfig()
	{
		Keywords.Empty();
	}

	FSlotKeywordsConfig(const TArray<FName>& InKeywords)
		: Keywords(InKeywords)
	{
	}
};

/**
 * 蒙太奇自动插槽配置 DataAsset
 */
UCLASS(BlueprintType)
class NEONEDITOR_API UMontageAutoSlotDataAsset : public UDataAsset
{
	GENERATED_BODY()

public:
	UMontageAutoSlotDataAsset();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Slot Mappings",
		meta=(DisplayName="Slot Keywords Mappings", ToolTip="插槽名称到关键词数组的映射关系"))
	TMap<FName, FSlotKeywordsConfig> SlotKeywordMappings;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Slot Mappings",
		meta=(DisplayName="Default Slot", ToolTip="未匹配到关键词时使用的默认插槽"))
	FName DefaultSlotName;

public:
	FName GetSlotNameByNaming(const FString& MontageName) const;
	FName GetValidatedSlotName(const FString& MontageName, class USkeleton* Skeleton) const;

private:
	bool DoesSkeletonHaveSlot(class USkeleton* Skeleton, const FName& SlotName) const;
};
