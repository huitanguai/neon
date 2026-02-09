#pragma once

#include "TableExported/Common/TableConfigCommon.h"


#include "ItemContainer_RowStruct.generated.h"



USTRUCT(BlueprintType)
struct FTableCfg_ItemContainer : public FTableRowBase
{
	GENERATED_BODY()
public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 ID = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FText Name;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 ColumnNum = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 CapacityLimit = 0;
};




