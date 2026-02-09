#pragma once

#include "TableExported/Common/TableConfigCommon.h"
#include "Level_RowStruct.generated.h"



USTRUCT(BlueprintType)
struct FTableCfg_LevelCfg : public FTableRowBase
{
	GENERATED_BODY()
public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	TSoftObjectPtr<UWorld> Level;

#if WITH_EDITORONLY_DATA
	UPROPERTY(EditAnywhere, Category="EditorHint", meta=(DisplayName="备注"))
	FString Comment;
#endif
};




