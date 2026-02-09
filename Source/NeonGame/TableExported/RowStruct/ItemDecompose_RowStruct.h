#pragma once
#include "TableExported/Common/TableConfigCommon.h"
#include "ItemDecompose_RowStruct.generated.h"

struct FItemPartsInfo;

USTRUCT(BlueprintType)
struct FTableCfg_ItemDecompose : public  FTableRowBase
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 ItemID = -1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	TArray<FItemPartsInfo> ItemDecomposeParts;
};