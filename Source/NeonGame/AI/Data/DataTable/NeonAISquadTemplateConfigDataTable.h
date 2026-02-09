#pragma once

#include "CoreMinimal.h"
#include "GameplayTagsManager.h"
#include "NeonAISquadTemplateConfigDataTable.generated.h"

class UNeonAISquadConfigDataAsset;

USTRUCT(BlueprintType, DisplayName = "AI小队模板配置表行结构")
struct FNeonAISquadTemplateConfigTableRow : public FGameplayTagTableRow
{
	GENERATED_BODY()

	// 小队配置资产，由 SquadManager 在创建时读取并应用。
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	TSoftObjectPtr<UNeonAISquadConfigDataAsset> SquadConfigAsset;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FString Description;
};
