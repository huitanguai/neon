#pragma once

#include "TableExported/Common/TableConfigCommon.h"
#include "BoxDropRuleConfig_RowStruct.generated.h"

USTRUCT(BlueprintType)
struct FDropGroupInfoItem
{
	GENERATED_BODY()
public:
	/// 掉落组ID
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (Tooltip = "参考表:/Game/Gameplay/CfgTableExportData/DT_DropGroupConfig"))
	int32 DropGroupID{ 0 };

	///  权重
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 Weight{ 0 };
};

USTRUCT(BlueprintType, meta = (UserTableName = "BoxDropRuleConfig"))
struct FBoxDropRuleConfig : public FTableRowBase
{
	GENERATED_BODY()
public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 BoxRuleID{ 0 };
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	TArray<FDropGroupInfoItem> DropGroupInfos;
};




