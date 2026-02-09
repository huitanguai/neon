#pragma once

#include "TableExported/Common/TableConfigCommon.h"
#include "ShopItem_RowStruct.generated.h"


USTRUCT(BlueprintType)
struct FTableCfg_ShopItem : public FTableRowBase
{
	GENERATED_BODY()
public:
	// 商品CfgID
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 ID = 0;

	// 物品CfgID
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 ItemID = 0;

	// 商店CfgID
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 ShopID = 0;

	//售价
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 Price = 0;

	// 库存数量
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 SellCount = 0;

};




