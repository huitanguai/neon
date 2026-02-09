// 自动生成，请勿修改！
#pragma once
#include "CoreMinimal.h"
#include "UProtoInventoryType.generated.h"

UCLASS(Blueprintable, BlueprintType)
class NEONGAME_API UProtoInventoryType : public UObject
{
    GENERATED_BODY()
public:
	// 占位，无意义。
	static constexpr int32 _Invalid = 0;
	UFUNCTION(BlueprintCallable)
	static int32 Invalid() { return _Invalid; }

	// 金库
	static constexpr int32 _MoneyHouse = 1;
	UFUNCTION(BlueprintCallable)
	static int32 MoneyHouse() { return _MoneyHouse; }

	// 仓库
	static constexpr int32 _WareHouse = 2;
	UFUNCTION(BlueprintCallable)
	static int32 WareHouse() { return _WareHouse; }

	// 商城
	static constexpr int32 _Shop = 3;
	UFUNCTION(BlueprintCallable)
	static int32 Shop() { return _Shop; }

	// 搜打撤备战背包
	static constexpr int32 _SDCBag = 4;
	UFUNCTION(BlueprintCallable)
	static int32 SDCBag() { return _SDCBag; }

	// 装备系统
	static constexpr int32 _EquipSys = 5;
	UFUNCTION(BlueprintCallable)
	static int32 EquipSys() { return _EquipSys; }

	// 模型列表
	static constexpr int32 _CharList = 6;
	UFUNCTION(BlueprintCallable)
	static int32 CharList() { return _CharList; }

	// 战略技能
	static constexpr int32 _StrategicSkill = 7;
	UFUNCTION(BlueprintCallable)
	static int32 StrategicSkill() { return _StrategicSkill; }

	// 最大值
	static constexpr int32 _Max = 8;
	UFUNCTION(BlueprintCallable)
	static int32 Max() { return _Max; }

};
