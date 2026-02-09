#pragma once
#include "NeonShootWeaponDataAsset.h"
#include "NeonPickCardShootWeaponDataAsset.generated.h"

USTRUCT(Blueprintable, BlueprintType)
struct FShootWeaponCard
{
	GENERATED_BODY()
	
	//单子弹是否支持范围伤害
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	bool bCanDamageMulti = false;

	//是否修改该字段
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	bool bChangeCommonDamageConfig = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Damage",meta = (EditCondition = "bChangeCommonDamageConfig"))
	FNeonCommonDamageConfig CommonDamageConfig;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	bool bChangeBaseDamage = false;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	float NewBaseDamage = 1.f;	
};

UCLASS()
class NEONGAME_API UNeonPickCardShootWeaponDataAsset : public UNeonShootWeaponDataAsset
{
	GENERATED_BODY()
public:
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "PickCard")
	TArray<FShootWeaponCard> ShootWeaponCardArray;
};
