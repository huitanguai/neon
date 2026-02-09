#pragma once

#include "TableExported/Common/TableConfigCommon.h"
#include "Color_RowStruct.generated.h"



USTRUCT(BlueprintType)
struct FTableCfg_ColorCfg : public FTableRowBase
{
	GENERATED_BODY()
public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FLinearColor Color = FLinearColor::White;

#if WITH_EDITORONLY_DATA
	UPROPERTY(EditAnywhere, Category="EditorHint", meta=(DisplayName="备注"))
	FString Comment;
#endif
};




