#pragma once
#include "UI/Common/LyraTabButtonBase.h"
#include "BackpackAllow_RowStruct.generated.h"

USTRUCT(BlueprintType)
struct FTableCfg_BackpackAllow : public  FTableRowBase
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 ItemID = -1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 MaxCarryQty = -1;
};