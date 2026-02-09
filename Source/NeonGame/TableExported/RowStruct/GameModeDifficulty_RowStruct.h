#pragma once

#include "GameFramework/GameMode.h"
#include "TableExported/Common/TableConfigCommon.h"

#include "GameModeDifficulty_RowStruct.generated.h"



USTRUCT(BlueprintType)
struct FTableCfg_GameModeDifficulty : public FTableRowBase
{
	GENERATED_BODY()
public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 ID = -1;
	
#if WITH_EDITORONLY_DATA
	/** 备注信息，方便在DT表中看到技能名称，业务逻辑不应该使用此字段。*/
	UPROPERTY(VisibleAnywhere, meta=(DisplayName="备注的地图名称", ToolTip="DT表中备注用的，正式的业务系统不应该读取此字段!"))
	FName CommentString;
	
	UPROPERTY(EditAnywhere, meta=(DisplayName="备注的难度名称", ToolTip="DT表中备注用的，正式的业务系统不应该读取此字段!"))
	FName CommentString2;
#endif
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 DifficultyID = -1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 TicketValue = -1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 AccessValue = -1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 IsDisplayed = -1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 MaxRoomPlayers = -1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 TaskLineID = -1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "复活次数")
	int32 FreeResurrectCount = 0;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 ConsumeTokenDurability = 0;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 IsBankruptcyMinimum = 0;
};




