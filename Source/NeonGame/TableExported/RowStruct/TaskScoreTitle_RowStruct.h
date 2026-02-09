#pragma once

#include "TableExported/Common/TableConfigCommon.h"
#include "TaskScoreTitle_RowStruct.generated.h"


USTRUCT(BlueprintType, meta = (UserTableName = "TaskScoreTitle"))
struct FTaskScoreTitle : public FTableRowBase
{
	GENERATED_BODY();
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 ID;

	//评级
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FText EnGrade;

	//难度
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 Difficulty;

	//评级枚举
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	ETaskEnGradeType GradeType;

	//大于等于
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 OverScore;

	//团队称号
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FText Title;

	//评语
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	TArray<FText> ReMarkList;
};