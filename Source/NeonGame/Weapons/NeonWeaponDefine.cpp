// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonWeaponDefine.h"
DEFINE_LOG_CATEGORY(ShootWeaponLog);

// ConsoleVariables.cpp 
TAutoConsoleVariable<int32> CVarWeaponFireLog(
	TEXT("Weapon.FireLog"), 
	0, 
	TEXT("关:0:开: > 0"),
	ECVF_Default
);

TAutoConsoleVariable<int32> CvarShootWeaponBallisticLogicLog(
	TEXT("Weapon.BallisticLogicLog"), 
	0, 
	TEXT("关:0:开: > 0"),
	ECVF_Default
);

TAutoConsoleVariable<int32> CvarShootWeaponBulletLog(
	TEXT("Weapon.BulletLog"), 
	0, 
	TEXT("关:0:开: > 0"),
	ECVF_Default
);

TAutoConsoleVariable<int32> CvarShootWeaponDrawShootLine(
	TEXT("Weapon.DrawShootLine"), 
	0, 
	TEXT("关:0:开: > 0"),
	ECVF_Default
);

TAutoConsoleVariable<int32> CvarShootWeaponDrawBulletLine(
	TEXT("Weapon.DrawBulletLine"), 
	0, 
	TEXT("关:0:开: > 0"),
	ECVF_Default
);


TAutoConsoleVariable<int32> CvarShootWeaponDrawBulletEffectLine(
	TEXT("Weapon.DrawBulletEffectLine"), 
	0, 
	TEXT("关:0:开: > 0"),
	ECVF_Default
);

TAutoConsoleVariable<int32> CvarShootWeaponDrawBulletPredictHit(
	TEXT("Weapon.DrawBulletPredictHit"), 
	0, 
	TEXT("关:0:开: > 0"),
	ECVF_Default
);

TAutoConsoleVariable<int32> CvarShootWeaponDrawBulletMultiDamageSphere(
	TEXT("Weapon.DrawBulletMultiDamageSphere"), 
	0, 
	TEXT("关:0:开: > 0"),
	ECVF_Default
);

TAutoConsoleVariable<int32> CvarShootWeaponDebugLog(
	TEXT("Weapon.WeaponDebugLog"), 
	0, 
	TEXT("关:0:开: > 0"),
	ECVF_Default
);

TAutoConsoleVariable<int32> CvarShootWeaponAnimationDebugLog(
	TEXT("Weapon.ShootWeaponAnimationDebugLog"), 
	0, 
	TEXT("关:0:开: > 0"),
	ECVF_Default
);

TAutoConsoleVariable<int32> CvarShootWepaonStcokpileDebugLog(
	TEXT("Weapon.ShootWepaonStcokpileDebugLog"), 
	0, 
	TEXT("关:0:开: > 0"),
	ECVF_Default
);

TAutoConsoleVariable<int32> CvarShootWepaonDrawPanelDebug(
	TEXT("Weapon.ShootWepaonDrawPanelDebug"), 
	0, 
	TEXT("关:0:开: > 0"),
	ECVF_Default
);

TAutoConsoleVariable<int32> CvarShootWeaponSoundDebugLog(
	TEXT("Weapon.ShootWeaponSoundDebugLog"), 
	0, 
	TEXT("关:0:开: > 0"),
	ECVF_Default
);

TAutoConsoleVariable<int32> CvarShootWeaponImpacEffectDebugLog(
	TEXT("Weapon.ShootWeaponImpacEffectDebugLog"), 
	0, 
	TEXT("关:0:开: > 0"),
	ECVF_Default
);

TAutoConsoleVariable<int32> CvarAIShootWeaponDrawDebug(
	TEXT("Weapon.AIDrawDebug"), 
	0, 
	TEXT("关:0:开: > 0"),
	ECVF_Default
);

TAutoConsoleVariable<int32> CvarShootWeaponDrawVirtualIKPointDebug(
	TEXT("Weapon.DebugDrawShootWeaponVirtualIKPoint"), 
	0, 
	TEXT("关:0:开: > 0"),
	ECVF_Default
);


TAutoConsoleVariable<int32> CvarGlobalShootWeaponUnlimitBullet(
	TEXT("Weapon.GlobalShootWeaponUnlimitBullet"), 
	0, 
	TEXT("全局无限子弹 关:0:开: > 0"),
	ECVF_Default
);

TAutoConsoleVariable<int32> CvarGlobalShootWeaponUnlimitSpareBullet(
	TEXT("Weapon.GlobalShootWeaponUnlimitSpareBullet"), 
	0, 
	TEXT("全局无限备弹 关:0:开: > 0"),
	ECVF_Default
);

TAutoConsoleVariable<int32> CvarShootWeaponSingleContinueShootLog(
	TEXT("Weapon.ShootWeaponSingleContinueShootLog"),
	0, 
	TEXT("武器单连发检查log 关:0 开:1"),
	ECVF_Default
);

// 收枪动画开关
TAutoConsoleVariable<int32> CvarPlayHolsterAnim(
	TEXT("Weapon.PlayHolsterAnim"),
	1,
	TEXT("是否播放收枪动画 关:0 开:1"),
	ECVF_Default
);

// 武器生成特效开关
TAutoConsoleVariable<int32> CvarPlaySpawnEffect(
	TEXT("Weapon.PlaySpawnEffect"),
	1, 
	TEXT("是否播放武器生成特效 关:0 开:1"),
	ECVF_Default
);

FGameplayAbilityTargetDataHandle FNeonGameplayAbilityTargetData_GunFire::MakeTargetDataHandle(int32 InFireCount)
{
	FGameplayAbilityTargetDataHandle ReturnDataHandle;

	FNeonGameplayAbilityTargetData_GunFire* Data = new FNeonGameplayAbilityTargetData_GunFire();
	Data->FireCount = InFireCount;
	ReturnDataHandle.Add(Data);

	return ReturnDataHandle;
}

bool FNeonGameplayAbilityTargetData_GunFire::NetSerialize(FArchive& Ar, UPackageMap* Map, bool& bOutSuccess)
{
	Ar << FireCount;
	
	bOutSuccess = true;
	return true;
}
