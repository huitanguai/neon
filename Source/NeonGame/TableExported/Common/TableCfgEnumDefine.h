// 配置表导出的所有的Enum的定义

#pragma once

#include "CoreMinimal.h"
#include "TableCfgEnumDefine.generated.h"


// 物品品级
UENUM(BlueprintType)
enum class EItemQuality : uint8
{
	None = 0 UMETA(Hidden),
	White = 1  UMETA(DisplayName = "D-白"),
	Green = 2  UMETA(DisplayName = "C-绿"),
	Blue = 3   UMETA(DisplayName = "B-蓝"),
	Purple = 4 UMETA(DisplayName = "A-紫"),
	Gold = 5   UMETA(DisplayName = "S-金"),
	Red = 6    UMETA(DisplayName = "SSS-红"),
};

UENUM(BlueprintType)
enum class EItemGridType : uint8
{
	None = 0 UMETA(Hidden),
	X1Y1 = 1,
	X1Y2 = 2,
	X2Y1 = 3,
	X2Y2 = 4,
	X3Y3 = 5,
};

UENUM(BlueprintType)
enum class EItemType : uint8
{
	None = 0 UMETA(Hidden),
	Weapon = 1 UMETA(DisplayName = "武器"),
	CureHp = 2 UMETA(DisplayName = "药品"),
	Currency = 3 UMETA(DisplayName = "货币"),
	Supply = 4 UMETA(DisplayName = "物资"),
	Skin = 5 UMETA(DisplayName = "皮肤"),
	Character = 6 UMETA(DisplayName = "角色"),
	Blueprint = 7 UMETA(DisplayName = "图纸")
};

UENUM(BlueprintType)
enum class EMapDifficultLevel : uint8
{
	None = 0 UMETA(Hidden),
	Easy = 1 UMETA(DisplayName = "见习路线"),
	Normal = 2 UMETA(DisplayName = "常规车路"),
	Hard = 3 UMETA(DisplayName = "高危路段"),
	VeryHard = 4 UMETA(DisplayName = "取死之道"),
};

UENUM(BlueprintType)
enum class EMapType : uint8
{
	None = 0 UMETA(Hidden),
	Normal = 1 UMETA(DisplayName = "常规静态地图"),
	PCG = 2 UMETA(DisplayName = "pcg动态地图"),
};

UENUM(BlueprintType)
enum class EItemDetailType : uint8
{
	None = 0,
	Small_Weapon = 1 UMETA(DisplayName = "轻武器"),
	Small_Weapon_Bullet = 2 UMETA(DisplayName = "轻武器子弹"), 
	Heavy_Weapon = 3 UMETA(DisplayName = "重武器"),
	Heavy_Weapon_Bullet = 4 UMETA(DisplayName = "重武器子弹"),
	Throwable_Weapon = 5 UMETA(DisplayName = "投掷武器"),
	Basic_Character = 6 UMETA(DisplayName = "基础角色"),
	Character_Skin = 7 UMETA(DisplayName = "角色皮肤"),
	Small_Weapon_Skin = 8 UMETA(DisplayName = "轻武器皮肤"),
	Heavy_Weapon_Skin = 9 UMETA(DisplayName = "重武器皮肤"),
	Basic_Currency = 10 UMETA(DisplayName = "基础货币"),
	Basic_Supply = 11 UMETA(DisplayName = "基础物资"),
	Basic_CureHp = 12 UMETA(DisplayName = "基础药品"),
	Ultimate_Skill = 13 UMETA(DisplayName = "战略技能"),
	Character_Skill_Q = 14 UMETA(DisplayName = "角色Q技能"),
	Tactics_Supply = 15 UMETA(DisplayName = "战术物资"),
	TokenCard_Permission = 16 UMETA(DisplayName = "权限卡"),
	Blueprint_Weapon = 17 UMETA(DisplayName = "武器图纸"),
	Blueprint_CureHp = 18 UMETA(DisplayName = "药品图纸"),
	Ammo = 19 UMETA(DisplayName = "子弹"),
};

UENUM(BlueprintType)
enum class EItemContainerType : uint8
{
	None = 0 UMETA(Hidden),

	// 金库
	MoneyHouse = 1, 

	// 仓库
	WareHouse = 2,

	// 商城
	Shop = 3,

	// 搜S打D撤C背包, 备战背包
	SDCBag = 4,

	// 装备系统
	EquipSys = 5,

	// 武将列表/英雄列表/模型列表
	CharList = 6,

	// 战略技能/战略大招
	UltimateSkill = 7	 
};


UENUM(BlueprintType)
enum class ETaskType : uint8
{
	None = 0 UMETA(Hidden),

	Kill = 1 UMETA(DisplayName = "击杀"),
	Collect = 2 UMETA(DisplayName = "收集"),
	Evacuate = 3 UMETA(DisplayName = "撤离"),
	//ConsumeItem = 4 UMETA(DisplayName = "消耗物品"),
	HandInItem = 4 UMETA(DisplayName = "上交物品"),
	ReachMoney = 5  UMETA(DisplayName = "金钱达成"),
	ShopBuyItem = 6 UMETA(DisplayName = "商店购买物品"),
	CraftItem = 7 UMETA(DisplayName = "生产物品"),
	TotalDamageReach = 8 UMETA(DisplayName = "总伤害达成"),
	AccumulatePOITasks = 9 UMETA(DisplayName = "完成 POI 任务"),
	TotalEarningsValue = 10 UMETA(DisplayName = "带出总价值"),
	
	Max UMETA(Hidden)
};

UENUM(BlueprintType)
enum class EJumpType : uint8
{
	None = 0 UMETA(Hidden),
	System,
	Http,
};

UENUM(BlueprintType)
enum class ETaskEnGradeType : uint8
{
	SSS,
	SS,
	S,
	A,
	B,
	C,
	D,
};

UENUM(BlueprintType)
enum class EItemMinType : uint8
{
	None = 0 UMETA(Hidden),
	TempCureHp = 1 UMETA(DisplayName = "药品"),
	TempCurrency = 2 UMETA(DisplayName = "货币"), 
	TempSupply = 3 UMETA(DisplayName = "道具"),
	TempSkin = 4 UMETA(DisplayName = "皮肤"),
	TempCharacter = 5 UMETA(DisplayName = "角色"),
	TemSmallBullet = 6 UMETA(DisplayName = "基础轻型弹药"),
	TemHeavyBullet = 7 UMETA(DisplayName = "基础重型弹药"),
	Grenades = 8 UMETA(DisplayName = "手雷"),
	ShotGun = 9 UMETA(DisplayName = "霰弹枪"),
	Rifle = 10 UMETA(DisplayName = "步枪"),
	Sniper = 11 UMETA(DisplayName = "狙击枪"),
	SubmachineGun = 12 UMETA(DisplayName = "冲锋枪"),
	HeavyWeapon = 13 UMETA(DisplayName = "重武器"),
};

