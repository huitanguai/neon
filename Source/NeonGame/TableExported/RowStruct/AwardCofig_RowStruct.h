#pragma once

#include "TableExported/Common/TableConfigCommon.h"
#include "TaskSystem.generated.h"


USTRUCT(BlueprintType)
struct FTableCfg_Reward : public FTableRowBase
{
	GENERATED_BODY()
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 ID;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FText RewardType1;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 Reward1ID;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 Num1;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FText RewardType2;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 Reward2ID;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 Num2;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FText RewardType3;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 Reward3ID;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 Num3;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FText RewardType4;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 Reward4ID;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 Num4;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FText RewardType5;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 Reward5ID;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 Num5;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FText RewardType6;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 Reward6ID;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 Num6;
};
