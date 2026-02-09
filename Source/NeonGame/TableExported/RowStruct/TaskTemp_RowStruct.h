#pragma once

#include "TableExported/Common/TableConfigCommon.h"
#include "TaskTemp_RowStruct.generated.h"



USTRUCT(BlueprintType)
struct FTableCfg_TaskTemp : public FTableRowBase
{
	GENERATED_BODY()
public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 ID = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FText TaskTemp;
};




