#pragma once

#include "TableExported/Common/TableConfigCommon.h"
#include "TaskNormal_RowStruct.generated.h"



USTRUCT(BlueprintType)
struct FTableCfg_TaskNormal : public FTableRowBase
{
	GENERATED_BODY()
public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 ID = 0;

	//前置解锁任务ID
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	TArray<int32> PreUnlockID;
	
	//奖励物品1
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 Reward1ItemID = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 Reward1ItemCount = 0;

	//奖励物品2
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 Reward2ItemID = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 Reward2ItemCount = 0;

	//奖励物品3
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 Reward3ItemID = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 Reward3ItemCount = 0;

	//奖励物品4
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 Reward4ItemID = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 Reward4ItemCount = 0;

	//奖励物品5
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 Reward5ItemID = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 Reward5ItemCount = 0;

};




