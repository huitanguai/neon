// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "AkRtpc.h"
#include "Chooser.h"
#include "GameplayTagContainer.h"
#include "NeonWeaponDefine.h"
#include "Animation/AnimMontage.h"
#include "Engine/DataAsset.h"
#include "Inventory/LyraInventoryItemDefinition.h"
#include "NeonGlobalWeaponDataAsset.generated.h"

class UAkAudioEvent;
/**
 * 武器全局DA
 */
UCLASS(BlueprintType, Blueprintable, Category = "Neon|Weapon")
class NEONGAME_API UNeonGlobalWeaponDataAsset : public UDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditDefaultsOnly, Category = "Sound")
	TObjectPtr<UAkRtpc> BulletCountRTPCValue;
	
	// 普通击中音效Event
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sound")
	TObjectPtr<UAkAudioEvent> NormalImpactAudioEvent;
	// 怪物击中音效Event
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sound")
	TObjectPtr<UAkAudioEvent> MonsterImpactAudioEvent;
	//消音枪开 先前条件
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sound")
	TObjectPtr<UAkAudioEvent> MuffleOnAudioEvent;
	//消音枪关 先前条件
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sound")
	TObjectPtr<UAkAudioEvent> MuffleOffAudioEvent;
	

	UPROPERTY(EditDefaultsOnly, Category = "CrossHair")
	FLinearColor CrossHairNormalColor;

	UPROPERTY(EditDefaultsOnly, Category = "CrossHair")
	FLinearColor CrossHairAimColor;

	UPROPERTY(EditDefaultsOnly, Category = "CrossHair")
	float AimDetectRange = 20000.f;

	UPROPERTY(EditDefaultsOnly, Category = "CrossHair")
	float AimDetectInterval = 0.5f;

	UPROPERTY(EditDefaultsOnly, Category = "CrossHair")
	float WidgetPrdictLocationDetectInterval = 0.1f;
	
	//连杀反馈一级数量
	UPROPERTY(EditDefaultsOnly, Category = "ContinueKill")
	int32 ContinueKillLevel1 = 3;

	//连杀反馈二级数量
	UPROPERTY(EditDefaultsOnly, Category = "ContinueKill")
	int32 ContinueKillLevel2 = 5;

	//连杀反馈三级数量
	UPROPERTY(EditDefaultsOnly, Category = "ContinueKill")
	int32 ContinueKillLevel3 = 8;

	//连杀计数重置时间
	UPROPERTY(EditDefaultsOnly, Category = "ContinueKill")
	float ContinueKillResetTime = 5.f;

	//跳弹统一音效
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Bullet|Sound")
	TObjectPtr<UAkAudioEvent> NeonBulletJumpSound = nullptr;

	//跳弹统一英雄语音
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Bullet|Sound")
	TObjectPtr<UAkAudioEvent> NeonBulletJumpHeroSound = nullptr;

	//子弹呼啸统一音效
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Bullet|Sound")
	TObjectPtr<UAkAudioEvent> NeonBulletWhizzSound = nullptr;

	//子弹呼啸统一音效最远触发距离
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Bullet|Sound")
	float NeonBulletWhizzSoundMaxDistance = 1000.f;

	//子弹Block统一音效
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Bullet|Sound")
	TObjectPtr<UAkAudioEvent> NeonBulletBlockSound = nullptr;

	//换弹结束event EndGA的时候触发
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Bullet|Sound")
	TObjectPtr<UAkAudioEvent> NeonBulletReloadStopSound = nullptr;

	// //CE临时奖励的装备
	// UPROPERTY(EditDefaultsOnly, Category = "CETemp")
	// TSubclassOf<ULyraInventoryItemDefinition>  ID_Reward;
	
	//开始掏枪禁止开火的时间
	UPROPERTY(EditDefaultsOnly, Category = "Weapon|State")
	float DefaultForbiddenFireWhenEquipitem = 0.6f;

	//特殊开始掏枪禁止开火的时间
	UPROPERTY(EditDefaultsOnly, Category = "Weapon|State")
	TMap<int32,float> SpecialForbiddenFireWhenEquipitem;

	//开始收枪禁止开火的时间
	UPROPERTY(EditDefaultsOnly, Category = "Weapon|State")
	float DefaultForbiddenFireWhenUnEquipitem = 0.6f;

	//特殊开始收枪禁止开火的时间
	UPROPERTY(EditDefaultsOnly, Category = "Weapon|State")
	TMap<int32,float> SpecialForbiddenFireWhenUnEquipitem;
	
	//GunHold退出保持时间
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Weapon|State")
	float GunHoldExitDelayTime = 0.15f;

	//主端是否启用开火状态tick检测
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Weapon|State")
	bool AutonomousProxEnableTickDetectFireState = false;

	// 子弹等级对应数据查询 Key是子弹ItemID
	UPROPERTY(EditDefaultsOnly, Category = "Weapon|Bullet|Level")
	TMap<int32, FNeonBulletLevelConfig> BulletLevelConfig;

	// 轻型子弹等级优先级（从低到高，装弹时按此优先级查找）
	UPROPERTY(EditDefaultsOnly, Category = "Weapon|Bullet|Level")
	TArray<int32> LightBulletLevelPriority = {50300101, 50300102, 50300103};

	// 重型子弹等级优先级（从低到高，装弹时按此优先级查找）
	UPROPERTY(EditDefaultsOnly, Category = "Weapon|Bullet|Level")
	TArray<int32> HeavyBulletLevelPriority = {50300201, 50300202, 50300203};
	
	// 根据ItemID获取子弹等级配置
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Weapon|Bullet")
	FNeonBulletLevelConfig GetBulletLevelConfigByItemID(int32 ItemID) const;

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Weapon|Bullet")
	TArray<int32> GetBulletLevelPriorityByType(ENeonWeaponBulletType BulletType) const;

	// 检查是否为有效的子弹ItemID
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Weapon|Bullet")
	bool IsValidBulletItemID(int32 ItemID) const;

	//默认当前手持哪把武器
	UPROPERTY(EditDefaultsOnly, Category = "Equip")
	int32 DefalutQuickBarIndex = 2;
	
	//开火禁用检测日志输出时间
	UPROPERTY(EditDefaultsOnly, Category = "Debug")
	float PrintForbiddenFireLogInterval = 0.2f;
};
