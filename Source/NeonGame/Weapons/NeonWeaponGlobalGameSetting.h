// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Engine/DeveloperSettings.h"
#include "Engine/EngineTypes.h"
#include "NeonWeaponGlobalGameSetting.generated.h"

/**
 * 武器全局配置
 */
UCLASS(MinimalAPI, Config = Game, DefaultConfig, meta = (DisplayName = "Neon Game Weapon Global Settings"))
class UNeonWeaponGlobalGameSetting : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UNeonWeaponGlobalGameSetting(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());
	// 子弹的碰撞通道
	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "Bullet")
	TEnumAsByte<ECollisionChannel> BulletCollisionChannel;
	
	// 子弹的范围碰撞通道
	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "Bullet")
	TEnumAsByte<ECollisionChannel> BulletCollisionMultiChannel;

	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "Tag")
	FGameplayTag ADSTag;

	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "Tag")
	FGameplayTag MagazineAmmoTag;

	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "Tag")
	FGameplayTag MagazineSizeTag;
	
	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "Tag")
	FGameplayTag SpareAmmoTag;

	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "Tag")
	FGameplayTag EquipItemTag;

	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "Tag")
	FGameplayTag GunHoldGATriggerTag;

	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "Tag")
	FGameplayTag SwitchEquipItemTag;

	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "Tag")
	FGameplayTag FireGAAssetTag;
	
	//当前武器所使用的子弹盒子的ID Tag
	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "Tag|Ammo")
	FGameplayTag MagazineCurrentAmmoBoxIDTag;

	//武器开火是因为开火冷却没到激活失败的Tag
	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "Tag|Ammo")
	FGameplayTag FailedActiveFireGADueToCDTag;

	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "Effect")
	FString ImpactEffectSurfaceGroupName = TEXT("Surface_Physics");

	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "Effect")
	FString ImpactMonsterEffectSurfaceGroupName = TEXT("Surface_Monster");

	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "Effect")
	FString BulletTypeSurfaceGroupName = TEXT("BulletType");

	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "Report")
	FString TotalShootBulletNumKey = TEXT("TotalShootBulletNum");

	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "Report")
	FString TotalHitBulletNumKey = TEXT("TotalHitBulletNum");

	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "Report")
	FString TotalHitPercentKey = TEXT("TotalHitPercent");

	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "EmptyHand")
	int32 EmptyHandID = 7000;
};
