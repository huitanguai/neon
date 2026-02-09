// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonGlobalWeaponDataAsset.h"

#include "NeonWeaponDefine.h"

FNeonBulletLevelConfig UNeonGlobalWeaponDataAsset::GetBulletLevelConfigByItemID(int32 ItemID) const
{
	if (const FNeonBulletLevelConfig* Config = BulletLevelConfig.Find(ItemID))
	{
		return *Config;
	}

	// 返回默认配置
	FNeonBulletLevelConfig DefaultConfig;
	DefaultConfig.BulletLevel = 1;
	DefaultConfig.DamageMultiplier = 1.0f;
	return DefaultConfig;
}

TArray<int32> UNeonGlobalWeaponDataAsset::GetBulletLevelPriorityByType(ENeonWeaponBulletType BulletType) const
{
	if (BulletType == ENeonWeaponBulletType::Light)
	{
		return LightBulletLevelPriority;
	}
	else if (BulletType == ENeonWeaponBulletType::Heavy)
	{
		return HeavyBulletLevelPriority;
	}
	return TArray<int32>();
}

bool UNeonGlobalWeaponDataAsset::IsValidBulletItemID(int32 ItemID) const
{
	return BulletLevelConfig.Contains(ItemID);
}
