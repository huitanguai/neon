#pragma once

#include "Engine/DataTable.h"
#include "GameplayTagContainer.h"
#include "NeonWeaponAdditionalData.generated.h"

USTRUCT(BlueprintType)
struct FNeonWeaponAdditionalData : public FTableRowBase
{
	GENERATED_BODY()

	//武器ID
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Base")
	int32 ItemID = 0;

	//武器描述
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Base")
	FText Description = FText();
	
	//武器类型标签索引
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Base")
	int32 AdditionWeaponIndex = 0;

	//弹夹容量
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bullet")
	int32 MagazineSize = 0;

	//当前武器武器盒子的转换比率
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bullet")
	TMap<int32,float> BulletBoxConversionRatio;
	
};
