#pragma once
#pragma once

#include "TableExported/Common/TableConfigCommon.h"
#include "Talent_RowStruct.generated.h"

USTRUCT(BlueprintType)
struct FUseItemInfo
{
	GENERATED_BODY()
public:
	/// 道具ID
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 PropID{ 0 };

	///  道具数量
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 PropNumber{ 0 };
};

USTRUCT(BlueprintType)
struct FUseItemInfoGroupInfo
{
	GENERATED_BODY()
public:

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	TArray<FUseItemInfo> Items{};

};
USTRUCT(BlueprintType)
struct FTableCfg_Talent : public FTableRowBase
{
	GENERATED_BODY()
public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 TalentId = 0;
 
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (Tooltip = "参考表:/Game/UI/UIConfig/DT_TextureResConfig"))
	FName TalentIcon;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 TalentPageId = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 TalnetPlug = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	TArray<int32> ExTalent;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 TelentMaxLv = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	TArray<int32> UnlockCondition;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 ConditionGroup;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FString From;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 TalentEffect;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FText TalentDesc;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FString TalentName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	TArray<FUseItemInfoGroupInfo> UseItem;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FString vedioID;
};




