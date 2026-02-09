#pragma once

#include "TableExported/Common/TableConfigCommon.h"
#include "Item_RowStruct.generated.h"



USTRUCT(BlueprintType)
struct FTableCfg_Item : public FTableRowBase
{
	GENERATED_BODY()
public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 ID = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FText Name;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FText BriefDesc;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FText DetailedDesc;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	EItemType ItemType = EItemType::None; 

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	EItemDetailType DetailType = EItemDetailType::None;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	EItemMinType MinType = EItemMinType::None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta=(Tooltip="参考表:/Game/UI/UIConfig/DT_TextureResConfig"))
	FName SmallIcon;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (Tooltip = "参考表:/Game/UI/UIConfig/DT_TextureResConfig"))
	FName LargeIcon;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (Tooltip = "参考表:/Game/UI/UIConfig/DT_TextureResConfig"))
	FName SilhouetteIcon;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 BaseCoinValue = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	EItemQuality Quality = EItemQuality::None; 

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	EItemGridType GridType = EItemGridType::None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 StackLimit = 0;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	uint8 CanBePutInWareHouse:1 = false;

	// 售价
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 sells = 0;

	// 最大持有数量
	UPROPERTY(EditAnywhere, BlueprintReadOnly) 
	int32 Quantityforsalesss = 0;

	// 初始能量/耐久值
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 MaxDurability = 0;

	// 物品重量
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 Weight = 0;

	// 物品组
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	TArray<int32> ItemGroupID;
};




