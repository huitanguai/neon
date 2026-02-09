// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include <AK/SoundEngine/Common/AkTypes.h>

#include "CoreMinimal.h"
#include "NeonWeaponDefine.h"
#include "NeonWeaponStateComponent.h"
#include "Character/LyraCharacter.h"
#include "Subsystems/WorldSubsystem.h"
#include "NeonBulletManager.generated.h"

class UAkComponent;
class ALyraCharacter;
class UNeonBulletManager;

USTRUCT(Blueprintable, BlueprintType)
struct FNeonShootWeaponActualBullet
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite)
	int32 ShootID = 0;

	UPROPERTY(BlueprintReadWrite)
	int32 SegementShootCount = 0;

	// 初始位置
	UPROPERTY(BlueprintReadWrite)
	FVector StartPos = FVector::ZeroVector;

	// 初始速度
	UPROPERTY(BlueprintReadWrite)
	FVector StartVel = FVector::ZeroVector;

	// 位置
	UPROPERTY(BlueprintReadWrite)
	FVector Pos = FVector::ZeroVector;

	//跳弹起始位置
	UPROPERTY(BlueprintReadWrite)
	FVector JumpPos = FVector::ZeroVector;

	// 速度
	UPROPERTY(BlueprintReadWrite)
	FVector Vel = FVector::ZeroVector;

	// 初始特效位置偏移
	UPROPERTY(BlueprintReadWrite)
	FVector ParticleOffset = FVector::ZeroVector;

	// 插值时间
	UPROPERTY(BlueprintReadWrite)
	float LerpTime = 0.f;

	// 重力系数
	UPROPERTY(BlueprintReadWrite)
	float GravityScale = 1.f;

	// 子弹半径
	UPROPERTY(BlueprintReadWrite)
	float BulletRadius = 0.f;

	// 最大飞行距离
	UPROPERTY(BlueprintReadWrite)
	float MaxFlyDist = 20000.f;

	// 飞行时间
	UPROPERTY(BlueprintReadWrite)
	float FlyTime = 0.f;

	// 飞行距离
	UPROPERTY(BlueprintReadWrite)
	float FlyDist = 0.f;

	// 击中距离
	UPROPERTY(BlueprintReadWrite)
	float HitDistance = 0.f;

	// 当前跳弹次数
	UPROPERTY(BlueprintReadWrite)
	int32 CurJumpCount = 0;

	// 当前剩余穿透次数
	UPROPERTY(BlueprintReadWrite)
	int32 CurLeftPenerateCount = 0;

	// 是否是分裂的
	UPROPERTY(BlueprintReadWrite)
	bool bIsSplitBullet = false;

	// 特效
	UPROPERTY(BlueprintReadWrite)
	TObjectPtr<UFXSystemComponent> ParticleSystem =	nullptr;
	
	//是否是AI射出的
	UPROPERTY(BlueprintReadWrite)
	bool bIsTrack = false;
	//如果是AI射出的直接追踪到对应目标的相对位置。
	UPROPERTY(BlueprintReadWrite)
	TWeakObjectPtr<AActor> TrackTarget = nullptr;

	UPROPERTY(BlueprintReadWrite)
	FName TrackHitBoneName = NAME_None;
	
	UPROPERTY(BlueprintReadWrite)
	FVector TrackHitPos = FVector::ZeroVector;
	
	TWeakObjectPtr<ANeonCharacterBase> OwnerCharacter =	 nullptr;
	TWeakObjectPtr<UNeonShootWeaponInstance> Weapon = nullptr;
	TWeakObjectPtr<UNeonWeaponStateComponent> WeaponStateComponent = nullptr;
	TArray<TWeakObjectPtr<const AActor>> MoveIgnoreActors;

	TWeakObjectPtr<AActor> LastJumpBulletActor;

	UPROPERTY()
	uint64 CreateFrameNum = 0;

	bool bHadPostWhizzSound = false;
	
	void Tick(UWorld* World, float DeltaTime, UNeonBulletManager* BulletManager, bool& bNeedRemove);
	void WhenHit(UWorld* World, UNeonBulletManager* BulletManager, FHitResult& HitResult, uint64 CurFrameCount,
	             bool& bIsJumpBullet, bool& bIsPenerate,bool& bIsIgnoreHomingArea);

	void SimulateTick(UWorld* World, float DeltaTime, UNeonBulletManager* BulletManager, bool& bNeedRemove);
	//锁敌子弹命中
	void SimulateTrackHit(UWorld* World,FShootWeaponBulletUploadInfo& HitBulletInfo);
	
	void SimulateHitCycle(UNeonBulletManager* BulletManager);

protected:
	void PhysicsMove(UWorld* World, float DeltaTime, bool& bOutOfDist);

	void TrackMove(UWorld* World, float DeltaTime,bool& bOutOfDist,bool& bReachedTarget,bool& bNeedRemoveEffect);

	void TryPostWhizzSound(FVector PostPos,FVector CurPos);
};

USTRUCT(Blueprintable, BlueprintType)
struct FNeonShootWeaponServerCacheSingleBulletInfo
{
	GENERATED_BODY()

	//子弹数目
	UPROPERTY()
	int32 BulletNum = 0;

	//子弹还能匹配多少次穿透次数
	UPROPERTY()
	int32 BulletPenetrateNum = 0;

	//子弹每匹配一次能穿透多少次
	UPROPERTY()
	int32 BulletPenetrateBaseValue = 0;

	//子弹实际穿透的Actor个数
	UPROPERTY()
	TMap<int32, int32> BulletActualPenetrateCountMap;

	//子弹匹配上正在使用的穿透次数
	UPROPERTY()
	TMap<int32, int32> UsedBulletPenetrateNum;
};

USTRUCT(Blueprintable, BlueprintType)
struct FNeonShootWeaponServerCacheBulletInfo
{
	GENERATED_BODY()

	//子弹数目map
	UPROPERTY()
	TMap<TObjectPtr<UNeonShootWeaponInstance>, FNeonShootWeaponServerCacheSingleBulletInfo> BulletNumMap;

	void AddBulletNum(UNeonShootWeaponInstance* ShootWeapon, int32 Num, int32 PenetrateNum);
};

USTRUCT(Blueprintable, BlueprintType)
struct FNeonShootWeaponActualSimulateBulletInfo
{
	GENERATED_BODY()

	UPROPERTY()
	TArray<FNeonShootWeaponActualBullet> BulletArray;

	UPROPERTY()
	TArray<FShootWeaponBulletUploadInfo> SimulationHitArray;
};

USTRUCT(Blueprintable, BlueprintType)
struct FNeonShootWeaponPendingDeleteParticleInfo
{
	GENERATED_BODY()

	UPROPERTY()
	int32 AddFrameCount = 0;

	UPROPERTY()
	TWeakObjectPtr<UNeonShootWeaponDataAsset> OwnerWeaponDataAsset = nullptr;

	UPROPERTY()
	bool bHit = false;
};

USTRUCT(Blueprintable, BlueprintType)
struct FNeonShootWeaponPendingSplitBulletInfo
{
	GENERATED_BODY()

	UPROPERTY()
	int32 MotherShooID = 0;

	UPROPERTY()
	FVector SplitPos = FVector::ZeroVector;

	UPROPERTY()
	FVector HitNormalDir = FVector::ZeroVector;

	UPROPERTY()
	TWeakObjectPtr<UNeonShootWeaponInstance> OwnerWeaponInstance = nullptr;
};

class UNeonShootWeaponInstance;
/**
 * 实体子弹管理system
 */
UCLASS()
class NEONGAME_API UNeonBulletManager : public UTickableWorldSubsystem
{
	GENERATED_BODY()

	virtual TStatId GetStatId() const override;

	virtual void Tick(float DeltaTime) override;

protected:
	UPROPERTY()
	TMap<TObjectPtr<ALyraCharacter>, FNeonShootWeaponServerCacheBulletInfo> ServerCacheBulletInfoMap;

	//分裂弹的服务器存储map 跟普通子弹一样的数据结构
	UPROPERTY()
	TMap<TObjectPtr<ALyraCharacter>, FNeonShootWeaponServerCacheBulletInfo> ServerCacheSplitBulletInfoMap;

	UPROPERTY()
	TArray<FNeonShootWeaponActualBullet> ActualBullets;

	//changed for turret
	UPROPERTY()
	TMap<TObjectPtr<ANeonCharacterBase>,FNeonShootWeaponActualSimulateBulletInfo> AllCharacterSimluateBullets;

	// 延迟一帧删除的特效
	UPROPERTY()
	TMap<TObjectPtr<UFXSystemComponent>, FNeonShootWeaponPendingDeleteParticleInfo> PendingDeleteParticleList;
	void ClearPendingDeleteParticle();

	//每帧击中数据
	UPROPERTY()
	TArray<FShootWeaponBulletUploadInfo> CacheUploadInfoList;

	TMap<TWeakObjectPtr<ANeonCharacterBase>,TArray<FShootWeaponBulletUploadInfo>> CacheSimulateHitInfoList;

	//等待分裂的母体子弹数据
	UPROPERTY()
	TArray<FNeonShootWeaponPendingSplitBulletInfo> PendingSplitBulletList;

	TWeakObjectPtr<UNeonWeaponStateComponent> AutonomousWeaponnStateComponent;

public:
	static UNeonBulletManager* Get(const UObject* WorldContext);

	UFUNCTION(BlueprintNativeEvent)
	void ApplyWeaponDamageToLocalActor(
		AActor* TargetActor,
		UNeonShootWeaponInstance* Weapon,
		UNeonShootWeaponDataAsset* ShootWeaponDataAsset,
		const FHitResult& HitResult,
		float DamageMultiplier = 1.0f,
		bool bIsDamageMulti = false,
		FVector CauseOrgin = FVector::ZeroVector,
		float DamageMultiRadius = 1.0f);

	UFUNCTION(BlueprintCallable)
	bool LaunchAutonomousBullet(FNeonShootWeaponActualBullet& Bullet, UNeonShootWeaponInstance* ShootWeapon,
	                            UNeonWeaponStateComponent* WeaponStateComponent);

	void ConstructActualBullet(FNeonShootWeaponActualBullet& ActualBullet, UNeonShootWeaponInstance* ShootWeapon,
	                           UNeonWeaponStateComponent* WeaponStateComponent, ALyraCharacter* TargetCharacter,bool bIgnoreSelf = true);

	UFUNCTION(BlueprintCallable)
	bool LaunchSimulateBullet(const TArray<FNeonShootWeaponUploadSimulateBullet>& SimulateBullets,
	                          UNeonShootWeaponInstance* ShootWeapon, UNeonWeaponStateComponent* WeaponStateComponent);

	UFUNCTION(BlueprintCallable)
	bool FillSimulateHit(ANeonCharacterBase* OwnerCharacter,const TArray<FShootWeaponBulletUploadInfo>& BulletUploadInfoArray);

	UFUNCTION(BlueprintCallable)
	void RemoveSimulateBulletWhenHit(const TArray<FShootWeaponBulletUploadInfo>& RemoveBulletInfo,UNeonWeaponStateComponent* WeaponStateComponent);

	void AddServerCacheBulletStructInnerFunc(
		TMap<TObjectPtr<ALyraCharacter>, FNeonShootWeaponServerCacheBulletInfo>& CacheBulletInfoMap,
		ALyraCharacter* Player, UNeonShootWeaponInstance* ShootWeapon, int32 Num, int32 PenetrateNum = 0);
	bool UseServerCacheBulletStructInnerFunc(
		TMap<TObjectPtr<ALyraCharacter>, FNeonShootWeaponServerCacheBulletInfo>& CacheBulletInfoMap,
		ALyraCharacter* Player, UNeonShootWeaponInstance* ShootWeapon, int32 Num);

	void AddServerCacheBulletNum(ALyraCharacter* Player, UNeonShootWeaponInstance* ShootWeapon, int32 Num,
	                             int32 PenetrateNum = 0);
	bool UseServerCacheBulletNum(ALyraCharacter* Player, UNeonShootWeaponInstance* ShootWeapon, int32 Num);

	void AddServerCacheSplitBulletNum(ALyraCharacter* Player, UNeonShootWeaponInstance* ShootWeapon, int32 Num,
	                                  int32 PenetrateNum = 0);
	bool UseServerCacheSplitBulletNum(ALyraCharacter* Player, UNeonShootWeaponInstance* ShootWeapon, int32 Num);

	bool UseBulletPenetrateNum(ALyraCharacter* Player, UNeonShootWeaponInstance* ShootWeapon, AActor* HitTargetActor,
	                           int32 BulletID);

	int32 GetCurrentBulletPenetrateActualActorNum(ALyraCharacter* Player, UNeonShootWeaponInstance* ShootWeapon,
	                                              int32 BulletID);

	void AddBulletFXToPendingDelete(UFXSystemComponent* ParticleSystem, uint64 CurFrameCount,
	                                UNeonShootWeaponDataAsset* ShootWeaponDataAsset, bool BHit);

	void AddBulletCacheUploadInfo(FShootWeaponBulletUploadInfo& UploadInfo);
	
	void AddBulletCacheSimulateHitInfo(ANeonCharacterBase* Character,int32 ShootID,FVector& newHitPos);


	void AddBulletPendingSplitInfo(FNeonShootWeaponPendingSplitBulletInfo& SplitBulletInfo);
};
