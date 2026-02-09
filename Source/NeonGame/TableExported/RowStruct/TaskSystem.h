#pragma once

#include "TableExported/Common/TableConfigCommon.h"
#include "TaskSystem.generated.h"


USTRUCT(BlueprintType)
struct FTableCfg_MainTask : public FTableRowBase
{
	GENERATED_BODY()
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 ID;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FText TaskName;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FText TaskDesc;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 TaskCategory;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	TArray<int32> PreUnlockID;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 TaskbarPriority;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 NPCID;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 ResetGameCount;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	TArray<int32> SubTaskGroup1;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	TArray<int32> SubTaskGroup2;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 RewardID;
};

USTRUCT(BlueprintType)
struct FTableCfg_SubTask : public FTableRowBase
{
	GENERATED_BODY()
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 ID;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	bool IsTracking;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	bool IsSharable;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	TArray<int32> MapLimit;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 PreUnlockID;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 TemplateID;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 DifficultyLimit;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 ResetGameCount;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 IntParam1;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 IntParam2;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 IntParam3;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FText StrParam1;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FText StrParam2;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FText StrParam3;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FText MapLimitDesc;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FText SubTaskDesc;
};


USTRUCT(BlueprintType)
struct FTableCfg_TaskTemplate : public FTableRowBase
{
	GENERATED_BODY()
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 ID;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	ETaskType TaskType = ETaskType::None;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FText TaskTempDesc;
};
