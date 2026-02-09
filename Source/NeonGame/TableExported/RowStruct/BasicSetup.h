#pragma once

#include "TableExported/Common/TableConfigCommon.h"
#include "BasicSetup.generated.h"



USTRUCT(BlueprintType)
struct FTableCfg_BasicSetup : public FTableRowBase
{
	GENERATED_BODY()
public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 Number = -1;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	EItemDetailType AllowType = EItemDetailType::None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 ID = -1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 AcquisitionQuantity = -1;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 IsBankruptcyUse = 0;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 IsBankruptcyRecycle = 0;
};




