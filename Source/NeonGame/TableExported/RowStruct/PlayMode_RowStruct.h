#pragma once

#include "GameFramework/GameMode.h"
#include "TableExported/Common/TableConfigCommon.h"

#include "PlayMode_RowStruct.generated.h"



USTRUCT(BlueprintType)
struct FTableCfg_PlayMode : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 ModeID = -1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	TArray<int32> RelatedMap;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 SelectMode = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FText ModeName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 SelectionPriority = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FText ModeDesc;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FName RouteIcon;
};




