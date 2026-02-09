#pragma once

#include "CoreMinimal.h"
#include "DataRegistryId.h"
#include "GameplayTagContainer.h"
#include "Engine/DataAsset.h"
#include "Engine/DataTable.h"
#include "NeonAIInitialDeployConfigDataAsset.generated.h"

USTRUCT(BlueprintType)
struct FNeonAIInitialDeployEntryTemplateItemConfig
{
	GENERATED_BODY()

	FNeonAIInitialDeployEntryTemplateItemConfig()
	{
		Weight = 10.f;
#if WITH_EDITORONLY_DATA
		EstimatedPercentage = 0.f;
#endif
	}
	
	// 模板配置
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (RowType = "/Script/Angelscript.POIGeneralTableRow"))
	FDataTableRowHandle Template;

	// 随机选取权重
	UPROPERTY(EditAnywhere, BlueprintReadWrite, DisplayName = "随机选取权重")
	float Weight;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 LevelOffset = 0;

#if WITH_EDITORONLY_DATA
	// 预估百分比
	UPROPERTY(VisibleAnywhere, DisplayName = "-----预估百分比", meta=(Units="%"))
	float EstimatedPercentage;
#endif
	
};

// 初始布怪模板配置
USTRUCT(BlueprintType)
struct FNeonAIInitialDeployEntryTemplateConfig
{
	GENERATED_BODY()

	// 模板配置
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (RowType = "/Script/Angelscript.POIGeneralTableRow"))
	TArray<FNeonAIInitialDeployEntryTemplateItemConfig> TemplateItemConfigs;
	
	// 领地ID 
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (GameplayTagFilter = "AI.Territory.ID"))
	FGameplayTag TerritoryID;
	
	// 模板生成点标签配置
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FGameplayTagContainer SpawnPointTags;
};

USTRUCT(BlueprintType)
struct FNeonAIInitialDeployEntry
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, DisplayName = "名称")
	FName Name = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, DisplayName = "是否激活")
	bool bEnable = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, DisplayName = "行为描述", meta = (Categories = "AI.Behavior"))
	FGameplayTag BehaviorTag = FGameplayTag::RequestGameplayTag(TEXT("AI.Behavior.Idle"));
	
#if WITH_EDITORONLY_DATA
	UPROPERTY(EditAnywhere, DisplayName = "描述")
	FString Description = TEXT("");
#endif

	// 模板配置
	// UPROPERTY(EditAnywhere, BlueprintReadWrite)
	// TArray<FDataRegistryId> Templates;
	
	// 模板配置
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TArray<FNeonAIInitialDeployEntryTemplateConfig> TemplateConfigs;
	
	// 模板标签配置
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (EditCondition = "!Templates.Num()", EditConditionHides))
	FGameplayTagContainer TemplateTags;
};

UCLASS(DisplayName = "野外初始布怪配置")
class UNeonAIInitialDeployConfigDataAsset : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, DisplayName = "初始布怪条目", meta = (TitleProperty = "{Name} - Active({bEnable})"))
	TArray<FNeonAIInitialDeployEntry> DeployEntries;

#if WITH_EDITOR
	virtual void PostEditChangeChainProperty( struct FPropertyChangedChainEvent& PropertyChangedEvent ) override;
#endif
	
};
