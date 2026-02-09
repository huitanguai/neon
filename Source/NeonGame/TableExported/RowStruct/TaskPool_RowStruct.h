#pragma once

#include "TableExported/Common/TableConfigCommon.h"
#include "TaskPool_RowStruct.generated.h"



USTRUCT(BlueprintType)
struct FTableCfg_TaskPool : public FTableRowBase
{
	GENERATED_BODY()
public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 ID = 0;

	//任务名称
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FText TaskName;

	//任务描述
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FText TaskDesc;

	//任务模板的ID
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 TaskTempID = 0;

	//参数
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 TParameter1 = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 TParameter2 = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 TParameter3 = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 TParameter4 = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 TParameter5 = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 TParameter6 = 0;

};




