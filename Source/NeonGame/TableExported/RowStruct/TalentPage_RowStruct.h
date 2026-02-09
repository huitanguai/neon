#pragma once
#pragma once

#include "TableExported/Common/TableConfigCommon.h"
#include "TalentPage_RowStruct.generated.h"



USTRUCT(BlueprintType)
struct FTableCfg_TalentPage : public FTableRowBase
{
	GENERATED_BODY()
public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 TalentPageId = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FString PageAsset;
};




