#pragma once
#include "TableExported/Common/TableConfigCommon.h"
#include "ItemCompose_RowStruct.generated.h"



USTRUCT(BlueprintType)
struct FItemPartsInfo
{
	GENERATED_BODY()
public:
	/// 物品ID
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 ItemCfgID{ 0 };

	///  物品数量
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 ItemNum{ 0 };
};



USTRUCT(BlueprintType)
struct FTableCfg_ItemCompose : public  FTableRowBase
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 ItemID = -1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 UnlockItem = -1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	TArray<FItemPartsInfo> ItemComposeParts;
};