// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "NeonGlobalWeaponDataAsset.h"
#include "NeonShootWeaponDataAsset.h"
#include "NeonWeaponDefine.h"
#include "Character/LyraCharacter.h"
#include "Engine/HitResult.h"
#include "Equipment/LyraEquipmentInstance.h"
#include "Equipment/NeonEquipmentBaseBarComponent.h"
#include "Subsystems/WorldSubsystem.h"
#include "NeonGlobalWeaponSubsystem.generated.h"

enum class EBIDataType : uint8;
class UBILogFlowObject;

USTRUCT(BlueprintType)
struct FNeonEquipmentBarSlotsChangedMessage
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category=Inventory)
	TObjectPtr<AActor> Owner = nullptr;
	
	UPROPERTY(BlueprintReadOnly, Category = Inventory)
	TObjectPtr<UNeonEquipmentBaseBarComponent> EquipmentBar = nullptr;

	UPROPERTY(BlueprintReadOnly, Category = Inventory)
	TArray<TObjectPtr<ULyraInventoryItemInstance>> Slots;
};
//击中怪物部位细节
USTRUCT(BlueprintType)
struct FNeonWeaponTargetHitStats
{
	GENERATED_BODY()

	//怪物名
	UPROPERTY(BlueprintReadOnly)
	int32 TargetID;

	//击中部位与次数
	UPROPERTY(BlueprintReadOnly)
	TMap<FString,int32> HitCountPerPart;
	
};

USTRUCT(BlueprintType)
struct FNeonWeaponDetailReport
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly)
	FString WeaponId;

	// --- 射击统计 ---

	// 发射总数
	UPROPERTY(BlueprintReadOnly)
	int32 TotalShotsFired = 0;

	// 命中的次数
	UPROPERTY(BlueprintReadOnly)
	int32 TotalShotsHit = 0;

	// 对怪物伤害
	UPROPERTY(BlueprintReadOnly)
	int32 MonsterDamageDealt = 0;

	//对自己造成的伤害
	UPROPERTY(BlueprintReadOnly)
	int32 SelfDamageDealt = 0;

	//对队友造成的伤害
	UPROPERTY(BlueprintReadOnly)
	int32 TeammateDamageDealt = 0;
	

	//装备该武器的时间
	UPROPERTY(BlueprintReadOnly)
	float EquipDurationSeconds = 0;

	//死亡次数
	UPROPERTY(BlueprintReadOnly)
	float DeathTimes = 0;

	// --- 命中率与详情 ---

	//命中死亡怪物次数
	UPROPERTY(BlueprintReadOnly)
	int32 HitDeathMonsterCount = 0;

	UPROPERTY(BlueprintReadOnly)
	float HitPercent = 0;

	//战斗状态下开枪、换弹时间
	UPROPERTY(BlueprintReadOnly)
	float TotalActiveTimeWhenFight = 0;

	// 命中怪物类型和对应的部位
	UPROPERTY(BlueprintReadOnly)
	TArray<FNeonWeaponTargetHitStats> HitTargetStatDetails;
};


USTRUCT(BlueprintType)
struct FNeonPlayerAllWeaponDetailReport
{
	GENERATED_BODY()
	TArray<FNeonWeaponDetailReport> WeaponDetailReports;
};
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FWeaponNormalTwoParamEvent, ALyraCharacter*,FireCharacter,UNeonShootWeaponInstance*, WeaponInstance);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FWeaponStateComponentInitEvent, ALyraCharacter*,FireCharacter,UNeonWeaponStateComponent*, WeaponStateComponent);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FMainHandEquipmentInstanceChangeEvent, ALyraCharacter*,FireCharacter,ULyraEquipmentInstance*, OldEquipmentInstanceInstance,
	ULyraEquipmentInstance*, NewEquipmentInstanceInstance);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FWeaponHitEvent, ALyraCharacter*,FireCharacter,ULyraEquipmentInstance*, WeaponEquipmentInstanceInstance,FHitResult&,HitResult);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FMainHandEquipmentInstanceChangeAnmationDoneEvent, ANeonCharacterBase*,Character,ULyraEquipmentInstance*, EquipmentInstanceInstance);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FNeonEquipmentBarSlotsChangeEvent, FNeonEquipmentBarSlotsChangedMessage&,Message);

/**
 * 武器全局类，负责武器全局的信息查询，事件分发
 */
UCLASS()
class  UNeonGlobalWeaponSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	virtual void Deinitialize() override;
	static UNeonGlobalWeaponSubsystem* Get(const UObject* WorldContext);

	// 加载武器弹道数据
	void LoadWeaponBallisticData();

	// 加载ImpactDataTable
	void LoadImpactDataTable();

	// 加载GlobalDa
	void LoadGlobalWeaponDA();
	// 获取弹道
	FWeaponTrajectoryConfig* GetWeaponBallisticInfo(FName nameKey);
	// 获取四元数
	FQuat* GetWeaponBallisticFQuat(FName nameKey, int32 index);
	
	// 弹道数据（Json配置）
	UPROPERTY(BlueprintReadOnly)
	TMap<FName, FWeaponTrajectoryConfig> WeaponBallisticMap;

	// 根据物理表面类型获取效果
	const FSurfaceImpactEffect* GetImpactEffect(EPhysicalSurface SurfaceType) const;

	// 便捷方法：直接从HitResult获取效果
	const FSurfaceImpactEffect* GetImpactEffectFromHit(const FHitResult& Hit) const;

	void PlayImpactEffects(const FHitResult& Hit, EPhysicalSurface OverrideSurfaceType = EPhysicalSurface::SurfaceType_Default, UNeonShootWeaponDataAsset* ShootWeaponDataAsset = nullptr,float Scale = 1.0f, bool bFirstPerson = true,bool bIsSplitBullet = false) const;
	
	void PlayImpactEffects(const FHitResult& Hit, UNeonShootWeaponDataAsset* ShootWeaponDataAsset = nullptr,float Scale = 1.0f, bool bFirstPerson = true,bool bIsSplitBullet = false) const;

	void PlayImpactEffects(const FShootWeaponBulletUploadInfo& Hit, UNeonShootWeaponDataAsset* ShootWeaponDataAsset = nullptr,float Scale = 1.0f, bool bFirstPerson = true) const;

	void PlayImpactEffects(AActor* HitActor,UPrimitiveComponent* Component,FName BoneName,const FVector& Location, const FRotator& Rotation,const FVector& Normal, const FVector& Scale, const FSurfaceImpactEffect& Effect, bool bFirstPerson = true,UNeonShootWeaponDataAsset* ShootWeaponDataAsset = nullptr,bool bIsSplitBullet = false) const;
	
	void PlayDive2FloorEffects(AActor* HitActor, UPrimitiveComponent* Component, FName BoneName, const FVector& Location, const FRotator& Rotation, const FVector& Normal, const FVector& Scale, const FSurfaceImpactEffect& Effect, bool bFirstPerson = true) const;

	void PlayJumpBulletSound(const FVector& Location);

	void PlayJumpBulletSound(AActor* HitActor,const FVector& Location, const FSurfaceImpactEffect& Effect, bool bFirstPerson = true,UNeonShootWeaponDataAsset* ShootWeaponDataAsset = nullptr,bool bIsSplitBullet = false);

	void PlayJumpBulletSound(const FHitResult& Hit, UNeonShootWeaponDataAsset* ShootWeaponDataAsset = nullptr,float Scale = 1.0f, bool bFirstPerson = true,bool bIsSplitBullet = false);

	void PlayJumpBulletSound(const FShootWeaponBulletUploadInfo& Hit, UNeonShootWeaponDataAsset* ShootWeaponDataAsset = nullptr,float Scale = 1.0f, bool bFirstPerson = true);

	void PlayImpactSound(AActor* HitActor,const FVector& Location, const FSurfaceImpactEffect& Effect, bool bFirstPerson = true,UNeonShootWeaponDataAsset* ShootWeaponDataAsset = nullptr,bool bIsSplitBullet = false) const;

	void PlayJumpBulletHeroSound(AActor* Hero);

	void PlayBlockBulletSound(const FVector& Location);

	UNeonGlobalWeaponDataAsset* GetNeonGlobalWeaponData();

	static UNeonGlobalWeaponDataAsset* GetNeonGlobalWeaponData(UObject* WorldContext);
	

	UPROPERTY(BlueprintAssignable, Category = "Neon|Weapon")
	FWeaponNormalTwoParamEvent OnAnyOneOnShoot;

	UPROPERTY(BlueprintAssignable, Category = "Neon|Weapon")
	FWeaponStateComponentInitEvent OnCharacterWeaponStateComponentInit;

	UPROPERTY(BlueprintAssignable, Category = "Neon|Equipment")
	FMainHandEquipmentInstanceChangeEvent OnAnyOneChangeMainHandEquipmentInstance;

	UPROPERTY(BlueprintAssignable, Category = "Neon|Weapon")
	FWeaponHitEvent OnCharacterBulletJump;

	UPROPERTY(BlueprintAssignable, Category = "Neon|Weapon")
	FWeaponNormalTwoParamEvent OnEquipWeaponSpareBulletNumChange;

	UPROPERTY(BlueprintAssignable, Category = "Neon|Weapon")
	FWeaponNormalTwoParamEvent OnServerNotifyClientClearMagazine;

	UPROPERTY(BlueprintAssignable, Category = "Neon|Weapon")
	FMainHandEquipmentInstanceChangeAnmationDoneEvent OnEquipmentInstanceVisualToHand;

	UPROPERTY(BlueprintAssignable, Category = "Neon|Weapon")
	FMainHandEquipmentInstanceChangeAnmationDoneEvent OnEquipmentInstanceVisualToBack;

	UPROPERTY(BlueprintAssignable, Category = "Neon|Equipment")
	FNeonEquipmentBarSlotsChangeEvent OnEquipmentBarSlotsChange;



	UFUNCTION()
	FNeonWeaponDetailReport& GetNeonWeaponDetailReport(int32 InPlayerID,const FString& InWeaponID);


	UFUNCTION(BlueprintCallable, Category = "Neon|DataReport")
	void WeaponBattleDetailReport(EBIDataType DataType,int64 PlayerUID,UBILogFlowObject* LogFlow);
protected:

	UPROPERTY()
	TMap<int32,FNeonPlayerAllWeaponDetailReport> PlayerID2WeaponDetails;
	//物理材质击中数据
	UPROPERTY()
	TMap<TEnumAsByte<EPhysicalSurface>, FSurfaceImpactEffect> ImpactEffectsMap;

	UPROPERTY()
	TObjectPtr<UNeonGlobalWeaponDataAsset> NeonGloablWeaponData;

};
