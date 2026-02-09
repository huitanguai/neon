#pragma once

#include "GameFramework/GameMode.h"
#include "TableExported/Common/TableConfigCommon.h"

#include "GameModeMap_RowStruct.generated.h"



USTRUCT(BlueprintType)
struct FTableCfg_GameModeMap : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 MapID = -1;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta=(DisplayName="地图类型"))
	EMapType MapType = EMapType::Normal;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FText MapName = FText();

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	TArray<int32> RelatedDifficultIDs;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FName NormalMapBackgroundIconPath;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FName SelectMapBackgroundIconPath;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FText MapDesc = FText();
};




