#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Base/NeonGameTypes.h"
#include "NeonItemMountInfo.generated.h"


// 玩家首次出生与复活重生
UENUM(BlueprintType)
enum class ENeonRespawnType : uint8
{
	InitSpawn = 0  UMETA(DisplayName = "InitSpawn"),
	Respawn	  = 1  UMETA(DisplayName = "Respawn")
};

// 道具重置数量配置
USTRUCT(BlueprintType)
struct FNeonItemResetConfig
{
	GENERATED_BODY()

	// 首次出生或复活重生阶段的道具数量配置
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Reset")
	TMap<ENeonRespawnType, int32> ItemQuantity;

	// 道具描述
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Desc")
	FString ItemDesc;

	FNeonItemResetConfig()
	{
		ItemQuantity.Add(ENeonRespawnType::InitSpawn, 1);
	}
};

// 物品挂载信息
USTRUCT(BlueprintType)
struct FNeonItemMountData
{
	GENERATED_BODY()

	// 武器道具ID列表
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Weapn")
	TArray<int32> WeaponItemIDs;

	// 常规道具ID列表, 复活阶段对应不同的数量配置
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Normal")
	TMap<int32, FNeonItemResetConfig> NormalItemIDs;

	/** 复活次数归零补偿时间 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Revive")
	float ZeroResumeTime = 10.0f;

	// 描述备注
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Desc")
	FString DevDesc;
};

// 临时CE添加 用于给局内对应武器默认添加对应的子弹盒子
USTRUCT(BlueprintType)
struct FWeaponExtraAdditionalItemData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Weapon")
	TMap<int32,int32> ExtraAdditionalItemIDs;
};


/** 道具挂载配置 */
UCLASS(BlueprintType)
class NEONGAME_API UNeonPlayerItemConfigData : public UDataAsset
{
	GENERATED_BODY()

public:
	// 区分难度的道具挂载列表
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Config")
	TMap<EGameDifficultyLevel, FNeonItemMountData> MountInfos;

	// 临时手持雷的配置  ItemID
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Config")
	int32 TempHandProjectileID = 2701;

	// 临时手持雷的配置 数量
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Config")
	int32 TempHandProjectileCount = 5;

	/** 获取武器道具ID */
	TArray<int32> GetWeaponItemIDs(EGameDifficultyLevel DifLevel=EGameDifficultyLevel::None);

	/** 获取常规道具ID以及数量 */
	TMap<int32, int32> GetNormalItemIDs(EGameDifficultyLevel DifLevel=EGameDifficultyLevel::None, ENeonRespawnType RespawnType=ENeonRespawnType::InitSpawn);

	float GetZeroResumeTime(EGameDifficultyLevel DifLevel = EGameDifficultyLevel::None);

	/** 动态修改拾取的武器 */
	bool ChangeWeaponItemID(int32 ItemID, int32 SlotIndex, EGameDifficultyLevel DifLevel=EGameDifficultyLevel::None);

	// 临时CE添加 用于给局内对应武器默认添加对应的子弹盒子
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Config")
	TMap<int32, FWeaponExtraAdditionalItemData> WeaponExtraAdditionalItemData;
};