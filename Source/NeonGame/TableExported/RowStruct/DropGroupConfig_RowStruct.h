#pragma once

#include "TableExported/Common/TableConfigCommon.h"
#include "DropGroupConfig_RowStruct.generated.h"



USTRUCT(BlueprintType)
struct FItemGroupInfoItem
{
	GENERATED_BODY()
public:
	/// 物品组ID
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 ItemGroupID{ 0 };

	/// 随机数量下限
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 RandomNumMin{ 0 };

	/// 随机数量上限
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 RandomNumMax{ 0 };

	///  概率百分数
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	float Prob{ 0 };
};

USTRUCT(BlueprintType)
struct FItemGroupInfo
{
	GENERATED_BODY()
public:

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	TArray<FItemGroupInfoItem> Items{};
};

USTRUCT(BlueprintType, meta = (UserTableName = "DropGroupConfig"))
struct FDropGroupConfig : public FTableRowBase
{
	GENERATED_BODY()
public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 DropGroupID{ 0 };

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	TArray<FItemGroupInfo> ItemGroupInfos;
};




