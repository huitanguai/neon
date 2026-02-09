#pragma once
#include "TableExported/Common/TableConfigCommon.h"
#include "KeyRefreshRule_RowStruct.generated.h"



USTRUCT(BlueprintType)
struct FTableCfg_KeyRefreshRule : public FTableRowBase
{
	GENERATED_BODY()
public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 ItemID = -1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 TaskID = -1;
};




