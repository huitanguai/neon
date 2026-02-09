#pragma once

#include "TableExported/Common/TableConfigCommon.h"
#include "NPC_RowStruct.generated.h"



USTRUCT(BlueprintType)
struct FTableCfg_NPC : public FTableRowBase
{
	GENERATED_BODY()
public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 ID = 0;
 
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FText NPCName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (Tooltip = "参考表:/Game/UI/UIConfig/DT_TextureResConfig"))
	FName NPCSmallIcon;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (Tooltip = "参考表:/Game/UI/UIConfig/DT_TextureResConfig"))
	FName NPCLargeIcon;
};




