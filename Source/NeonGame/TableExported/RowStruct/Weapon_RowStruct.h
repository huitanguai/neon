#pragma once

#include "GameplayTagContainer.h"
#include "ItemCompose_RowStruct.h"
#include "Weapon_RowStruct.generated.h"

struct FItemPartsInfo;

USTRUCT(BlueprintType)
struct FTableCfg_Weapon : public FTableRowBase
{
	GENERATED_BODY()
	
	//武器ID
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Base")
	int32 ItemID = 0;
	
	//武器描述
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Base")
	FText Description = FText();
		
	//人机工效
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Base")
	int32 Ergonomics = 0;
	
	//穿透等级
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Base")
	int32 PenetrationLevel = 0;
	
	//弹夹容量
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bullet")
	int32 MagazineSize = 0;
	
	//排序ID
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Base")
	int32 SortId = 0;
	
	//武器类型标签索引
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Base")
	int32 WeaponType = 0;
	
	//是否展示 1=展示 , 0=不展示
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Base")
	int32 IsShow = 0;
	
	//武器耐久度上限
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Durability")
	int32 WeaponMaxHp = 0;
	
	//单次维修武器耐久度上限扣除
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Durability")
	int32 WeaponHpDecent = 0;
	
	//单次维修消耗
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Durability")
	TArray<FItemPartsInfo> WeaponFixNeed;
	
	//单次维修恢复
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Durability")
	int32 FixHp = 0;
	
	//VideoTags
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ExcelIgnore), Category = "Video")
	FGameplayTag VideoTag;
	
	//当前武器武器盒子的转换比率
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ExcelIgnore), Category = "Bullet")
	TMap<int32,float> BulletBoxConversionRatio;
};
