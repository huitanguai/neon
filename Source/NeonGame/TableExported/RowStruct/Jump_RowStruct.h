#pragma once

#include "GameplayTagContainer.h"
#include "TableExported/Common/TableConfigCommon.h"
#include "Jump_RowStruct.generated.h"


USTRUCT(BlueprintType)
struct FTableCfg_Jump : public FTableRowBase
{
	GENERATED_BODY()
public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 JumpID;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	EJumpType JumpType;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FString UIType;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FString ShowText;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 TabId;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 SubTabId1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 SubTabId2;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	TArray<int32> IntParams;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	TArray<FString> StrParams;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FString URL;
};