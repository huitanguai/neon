#pragma once

#include "TableExported/Common/TableConfigCommon.h"
#include "ConditionDetail_RowStruct.generated.h"



USTRUCT(BlueprintType)
struct FTableCfg_ConditionDetail : public FTableRowBase
{
	GENERATED_BODY()

public:

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 ConditionId = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 ConditoinGroup = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 IntParam1 = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 IntParam2 = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FString ConditionDesc;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FString ConditionTitle;
};




