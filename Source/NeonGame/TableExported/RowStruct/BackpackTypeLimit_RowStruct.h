#pragma once
#include "TableExported/Common/TableCfgEnumDefine.h"
#include "UI/Common/LyraTabButtonBase.h"
#include "BackpackTypeLimit_RowStruct.generated.h"

USTRUCT(BlueprintType)
struct FTableCfg_BackpackTypeLimit : public FTableRowBase
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 ID = -1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	EItemDetailType AllowType = EItemDetailType::None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 MinCarryQty = -1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 LessQtyWarn = -1;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 DefaultItemID = -1;
};
