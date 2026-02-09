#pragma once

#include "TableExported/Common/TableConfigCommon.h"
#include "EquipmentSelection_RowStruct.generated.h"



USTRUCT(BlueprintType)
struct FTableCfg_EquipmentSelection : public FTableRowBase
{
	GENERATED_BODY()
public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 SlotID = -1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ExcelIgnore))
	FText Name;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	EItemDetailType AllowType = EItemDetailType::None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 UniqueEquipID = -1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 MaxCarryQty = -1;
	
#if WITH_EDITORONLY_DATA
	UPROPERTY(EditAnywhere, meta = (ExcelIgnore))
	FText Remarks;
#endif
};




