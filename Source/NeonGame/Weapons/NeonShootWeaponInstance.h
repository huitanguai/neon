// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "LyraRangedWeaponInstance.h"
#include "NeonEquipmentShowActor.h"
#include "NeonGlobalWeaponSubsystem.h"
#include "NeonWeaponDefine.h"
#include "AI/NeonAICommon.h"
#include "GameFramework/GameplayMessageSubsystem.h"
#include "Inventory/LyraInventoryManagerComponent.h"
#include "Item/NeonWeaponAdditionalData.h"
#include "NeonShootWeaponInstance.generated.h"

class UProjectileDefinition;
class UAkComponent;
class ANeonCharacterBase;
class UCameraShakeBase;
class UAkAudioEvent;

USTRUCT(BlueprintType)
struct FNeonShootWeaponPumpReloadFailureMessage
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintReadWrite)
	TObjectPtr<AActor> AvatarActor = nullptr;
};

USTRUCT(BlueprintType)
struct FNeonAIShootTargetInfo
{
	GENERATED_BODY()

	bool bIsShootToLocation = false;

	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	TWeakObjectPtr<AActor> ShootTarget = nullptr;

	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	FVector ShootTargetLocation = FVector::Zero();

	FORCEINLINE bool IsValid() const
	{
		return ShootTarget.IsValid() || ShootTargetLocation != FVector::Zero();
	}
};


class UNiagaraComponent;
class UFXSystemComponent;
class UNeonShootWeaponDataAsset;
class UNeonWeaponStateComponent;
class UNeonShootWeaponBallisticLogic;
/**
 * 远程武器实例基类
 * TODO:因为功能逐步填充，先继承自ULyraRangedWeaponInstance 后续不再使用相关功能后再继承更上层类
 */
UCLASS()
class  UNeonShootWeaponInstance : public ULyraRangedWeaponInstance
{
	GENERATED_BODY()

	TWeakObjectPtr<UNeonShootWeaponBallisticLogic> BallisticLogic;

public:
	virtual void OnStartFire();
	virtual void OnStopFire();
	virtual void OnShoot();
	virtual void DestroyEquipmentActors() override;

	TSubclassOf<UProjectileDefinition> GetProjectileDefinitionClass();
protected:
	virtual void OnEquipped() override;

	virtual void OnUnequipped() override;
	
	virtual void OnInstigatorSet() override;

	virtual void BeginDestroy() override;
	
	virtual void Tick(float DeltaSeconds) override;

	UPROPERTY()
	TSubclassOf<UProjectileDefinition> ProjectileDefinitionClass;
	
	UFUNCTION(BlueprintNativeEvent)
	void InitProjectileDefinition();

	//子弹盒变动刷新事件handle
	FGameplayMessageListenerHandle ItemCountChangeEventHandle;

	UFUNCTION()
	void OnItemCountChange(FGameplayTag Channel, const FLyraInventoryChangeMessage& Message);
	
	//开火计数
	int32 ShootID = 0;

	//主端缓存的预测弹夹子弹数
	int32 LeftBulletNum = 0;

	//分段开火计数
	UPROPERTY()
	int32 SegementShootCount = 0;

	// 记录武器装备时的游戏时间
	float EquipStartTime = 0.0f;

	//同步子弹，余弹，和弹夹（iteminstance owner是 controller 模拟端取不到）
	UPROPERTY(Replicated)
	int32 ReplicatedLeftBulletNum = 0;
	UPROPERTY(Replicated)
	int32 ReplicatedMagazineSize = 0;
	UPROPERTY(ReplicatedUsing=OnRep_ReplicatedSpareBulletNum)
	int32 ReplicatedCurrentMagazineItemIDSpareBulletNum = 0;
	//当前弹夹盒子ItemId by 子弹分级
	UPROPERTY(Replicated)
	int32 CurrentMagazineItemID = -1;

	UFUNCTION()
	void OnRep_ReplicatedSpareBulletNum();
	
	void ServerUpdateRelicatedItemInstanceData();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	bool UpdateReplicatedCurrentMagazineItemIDSpareBulletNum(int32 MagazineItemID);
	void SetReplicatedCurrentMagazineItemIDSpareBulletNum(int32 NewSpareBulletNum);
	void UpdateCurrentMagazineItemCountAndCapcity();
	void ClearMagazineBulletNumWhenChangeMagazineItemID();

	UPROPERTY()
	TObjectPtr<UNiagaraComponent> ShellEjectNiagara;
	FTimerHandle ShellEjectTimerHandle;

	bool bShellEjectTrigger = false;

	TWeakObjectPtr<UNeonWeaponStateComponent> NeonWeaponStateComponent;

	UNeonWeaponStateComponent* GetWeaponStateComponent();

	 virtual void OnceShootNotify();

	virtual void ServerOnceShootNotify();

	//上次开火的真实时间
	UPROPERTY(BlueprintReadWrite, Category = "Neon|Weapon")
	float LastFireRealTime = 0.f;

	//上次开火的游戏时间
	UPROPERTY(BlueprintReadWrite, Category = "Neon|Weapon")
	float LastFireGameTime = 0.f;

	FName CurrentFireMontageSectionName = TEXT("Start");

	float CurrentKickBackMontageWeight = 0.f;
	float DesiredKickBackMontageWeight = 0.f;
	
	float CurrentLoopFireMontageWeight = 0.f;
	float DesiredLoopFireMontageWeight = 0.f;
	
	float CurrentLoopFirePlayRate = 1.f;
	float DesiredLoopFirePlayRate = 1.f;
	
	float CurrentKickBackAnimPos = 0.f;
	bool bIsStartFire = false;
	bool bEndFireIsContinueShoot = false;
	bool bIsShouldTriggerFireEndBreath = false;

	// 当前枪械动画期望位置
	UPROPERTY()
	float DesiredGunMontagePosition = 0.f;

	// 当前枪械动画实际位置
	UPROPERTY()
	float CurrentGunMontagePosition = 0.f;

	UPROPERTY()
	TObjectPtr<UCameraShakeBase> LastMultiRecoilShake = nullptr;
	
	//热力值
	float CurrentHeatValue = 0.f;
	float AttenuationHeatValueTimer = 0.f;
	float LastHeatValue = 0.f;
	UFUNCTION(BlueprintNativeEvent)
	void AddHeatValue(UNeonShootWeaponDataAsset* ShootWeaponDataAsset);
	UFUNCTION(BlueprintNativeEvent)
	void UpdateHeatValueChangeEvent();
	UFUNCTION(BlueprintNativeEvent)
	void SetCurrentHeatValue(float NewHeatValue);

	UPROPERTY()
	int32 PumpReloadNum = 0;
	UPROPERTY()
	int32 LeftBulletNumBeforePumpReload = 0;
	UPROPERTY()
	int32 SpareBulletNumBeforePumpReload = 0;
	
	virtual float GetDelayTraceScale();

	//当前开火动画的速率
	UPROPERTY()
	float CurrentFireMontagePlayRate = -1.f;

	UFUNCTION(BlueprintNativeEvent)
	void InitFireMontageRate();

	//射出方向 枪口朝向 -> 镜头方向 的百分占比
	UPROPERTY()
	float GunDirLerpToCameraDirRatio = 1.f;
	UPROPERTY()
	float GunDirLerpToCameraDirStartTime = 0.f;
	UPROPERTY()
	bool bStartGunDirLerpToCameraDir = false;
public:
	UFUNCTION(BlueprintCallable,BlueprintPure)
	FName GetCurrentFireMontageSectionName() const
	{
		return CurrentFireMontageSectionName;
	}

	UFUNCTION(BlueprintCallable,BlueprintPure)
	float GetLastFireRealTime() const
	{
		return LastFireRealTime;
	}

	UFUNCTION(BlueprintCallable,BlueprintPure)
	float GetLastFireGameTime() const
	{
		return LastFireGameTime;
	}

	float GetFireMontageRate();

	virtual float GetBulletRaidus();
	
	virtual bool GetIsCanDamageMulti();

	virtual float GetDamage();

	float GetPivotDelayFireTime();

	float GetMultiDamageRadius();
	
	virtual FNeonCommonDamageConfig GetCommonDamageConfig();

	const FNeonWeaponAdditionalData* GetWeaponAdditionalData() const;
	
	void OperatePressGun(const float& DeltaYaw,const float& DeltaPitch);

	//初始化当前弹闸盒子ID
	UFUNCTION(BlueprintCallable)
	void InitSetCurrentMagazineItemID();

	//切换当前弹闸盒子ID
	UFUNCTION(BlueprintCallable)
	bool ChangeCurrentMagazineItemID(int32 ItemID = -1,bool bIsSpawn = false);

	int32 FilterSpareBulletBoxItemID();

	bool ConsumeSpareBulletNum(int32 ConsumeNum);

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	UFXSystemComponent* CreateBulletEffect(const FVector& BulletLocation, const FVector& BulletDir, float RemainEffectTime, const UNeonShootWeaponDataAsset* ShootWeaponData,float HitDistance) const;

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	void CreateBulletWhizzSound(const FVector& BulletLocation, const FVector& BulletDir,float Distance);

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	UFXSystemComponent* ChangeBulletEffectToJumpBulletEffect(UFXSystemComponent* ParticleSystem,const UNeonShootWeaponDataAsset* ShootWeaponData) const;

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	UFXSystemComponent* CreateJumpBulletEffect(FVector Position,FRotator Rotator,const UNeonShootWeaponDataAsset* ShootWeaponData) const;

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	void PlayDelayTraceTailEffect(const FVector& Location, const FRotator& Rotation,const FVector& EndLocation,const UNeonShootWeaponDataAsset* ShootWeaponDataAsset);

	//子类，蓄力武器类修改颜色
	virtual void ConfigureDelayTraceColor(UFXSystemComponent* FXComponent,const UNeonShootWeaponDataAsset* ShootWeaponDataAsset);

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	void PlayAddtionalHitEffect(const FVector& Location, const FRotator& Rotation,const UNeonShootWeaponDataAsset* ShootWeaponDataAsset,bool bIsSplit = false);

	UFUNCTION(BlueprintNativeEvent,BlueprintCallable)
	void GetShootBeginPosAndDir(class ALyraCharacter* Character, FVector& Pos, FVector& Dir, float& HitDistance);

	//temp
	void MoveRecoil(FVector RecoilDir);
	
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	bool GetCameraPositionAndDirection(class ALyraCharacter* Character, FVector& Pos, FVector& Dir);
	
	UFUNCTION(BlueprintCallable,BlueprintNativeEvent)
	bool GetMuzzleCameraAngle(ALyraCharacter* Character, float& OutAngleDegrees);
	
	UFUNCTION(BlueprintNativeEvent,BlueprintCallable)
	bool ShootBullet();

	virtual bool ShootBulletInner();

	void ResetSegementShootCount();
	int32 GetSegementShootCount() const;
	
	UFUNCTION(BlueprintNativeEvent,BlueprintCallable)
	void SegementFireLastShoot();

	virtual void SegementFireLastShootInner();

	UFUNCTION(BlueprintNativeEvent)
	bool GetIsSegementFireLastShoot(int32 SegementFireCount);
	
	//AI射击
	UFUNCTION(BlueprintNativeEvent,BlueprintCallable)
	bool ShootBulletOnce(FNeonAIShootTargetInfo ShootTargetInfo);

	virtual bool ShootBulletOnceInner(FNeonAIShootTargetInfo& ShootTargetInfo);


	
	UFUNCTION(BlueprintNativeEvent,BlueprintCallable)
	void SplitBullet(int32 MotherBulletID,const FVector& SplitPos,FVector HitNormalDir = FVector::ZeroVector);

	virtual void SplitBulletInner(int32 MotherBulletID,const FVector& SplitPos,FVector HitNormalDir = FVector::ZeroVector);

	UFUNCTION(BlueprintNativeEvent)
	void GenerateSplitEffect(const FVector& SplitPos);

	UFUNCTION(BlueprintNativeEvent)
	void GenerateDamageMultiBoomEffect(const FVector& BoomPos);
	
	// 服务器上记录射出的子弹(如果是GA走Cost消耗一定要在CommitGA成功之后执行，若是其它背包系统，则执行扣除子弹逻辑成功后再执行)
	UFUNCTION(BlueprintCallable)
	void ServerBeginShootBullet();

	virtual void ServerShootBulletInner();

	FNeonWeaponDetailReport* GetDetailReport();
	
	void ReportShoot(int32 ShootNum);
	void ReportHitShoot(int32 HitNum);
	void AddDeathTimes();

	void AddHitDeathMonsters(int32 HitNum);

	//增加该武器造成的伤害
	void RefreshHitDamageDetail(const FNeonDamageResult& DamageResult,ANeonCharacterBase* Character,const ANeonCharacterBase* Causer);
	// void RefreshHitPercent();
	
	TArray<TWeakObjectPtr<const AActor>> GetShootWeaponIgnoreActors(class ALyraCharacter* Character,bool IgnoreSelf = true);

	UFUNCTION(BlueprintNativeEvent,BlueprintCallable)
	void SetLeftBulletNum(int32 num);

	UFUNCTION(BlueprintNativeEvent,BlueprintCallable)
	int32 GetLeftBulletNum();

	void SetCurrentMagazineItemID(int32 ItemID);

	UFUNCTION(BlueprintCallable)
	int32 GetCurrentMagazineItemID();
	
	UFUNCTION(BlueprintNativeEvent,BlueprintCallable)
	int32 GetSpareBulletNum();
	
	int32 GetMagazineSize() const;

	bool bInitPerspective = false;
	void InitPerspective(ANeonEquipmentShowActor* ShootWeaponActor, const ANeonCharacterBase* Owner);
	virtual int32 PostWeaponSoundEvent(UAkAudioEvent* SoundEvent);
	void PlayCameraShake(UNeonShootWeaponDataAsset* ShootWeaponDataAsset, UNeonWeaponStateComponent* WeaponStateComponent, ALyraCharacter* Owner);

	UFUNCTION(BlueprintNativeEvent,BlueprintCallable)
	void PlayFireEffect();

	virtual void PlayFireEffectInner();

	UFUNCTION(BlueprintNativeEvent,BlueprintCallable)
	void PlayFireMontage();

	virtual void PlayFireMontageInner();
	
	UFUNCTION(BlueprintNativeEvent,BlueprintCallable)
	void TriggerSwayMontage();

	UFUNCTION(BlueprintNativeEvent,BlueprintCallable)
	void ClearMontageWhenStopFire();

	UFUNCTION(BlueprintNativeEvent,BlueprintCallable)
	void TriggerKickbackAnimation();

	UFUNCTION(BlueprintNativeEvent)
	bool GetFireGAIsActive();

	float SingleShootKickbackAddTimer = 0.f;
	bool bIsOscillating = false;
	float OscillationDirection = 1.0f; // 1表示正向,-1表示反向
	float CurrentOscillationPosition = 0.0f;
	UFUNCTION(BlueprintNativeEvent,BlueprintCallable)
	void TickKickBackAnimation(float DeltaTime);
	
	UFUNCTION(BlueprintNativeEvent)
	void TickKickbackWeight(float DeltaTime);

	UFUNCTION(BlueprintNativeEvent)
	void AttenuationKickback(float DeltaTime);

	UFUNCTION(BlueprintNativeEvent)
	void TickLoopFireWeight(float DeltaTime);

	UFUNCTION(BlueprintNativeEvent)
	void TickFireEndBreath(float DeltaTime);
	
	UFUNCTION(BlueprintNativeEvent)
	void TickGunFireMontagePosition(float DeltaTime);

	UFUNCTION(BlueprintNativeEvent)
	void TickShootDirState(float DeltaTime);
	
	UFUNCTION(BlueprintNativeEvent)
	void RefreshGunFireMontagePosition(int32 CurrentLeftBulletNum);

	UFUNCTION(BlueprintNativeEvent)
	void AttenuationHeatValue(float DeltaTime);

	UFUNCTION(BlueprintNativeEvent)
	float GetBulletFireLaunchSpeed();

	UFUNCTION(BlueprintNativeEvent,BlueprintCallable)
	float GetFireInterval();

	UFUNCTION(BlueprintNativeEvent,BlueprintCallable)
	float GetCurrentHeatValue();

	UFUNCTION(BlueprintNativeEvent,BlueprintCallable)
	float GetMaxHeatValue();

	UFUNCTION(BlueprintNativeEvent,BlueprintCallable)
	int32 GetActorPenerateCount(AActor* TargetActor,int32 LeftValue);

	UFUNCTION(BlueprintNativeEvent,BlueprintCallable)
	bool GetIsAiming() const;

	UFUNCTION(BlueprintNativeEvent,BlueprintCallable)
	bool GetIsSingleFireGun() const;
	
	bool bIsFireMontageClear = true;
	UFUNCTION(BlueprintNativeEvent)
	void ClearMontageWhenStopFireDetect(float DeltaTime);

	UFUNCTION(BlueprintCallable,BlueprintPure)
	bool CheckNeedReload();
	
	UFUNCTION(BlueprintNativeEvent)
	void OnReloadDone(int32 ServerNotifyLeftBulletNum,int32 ServerNotifySpareBulletNum);
	virtual void OnReload(int32 ServerNotifyLeftBulletNum,int32 ServerNotifySpareBulletNum);

	UFUNCTION(BlueprintNativeEvent)
	void OnReloadStart();
	virtual void OnReloadStartInner();

	UFUNCTION(BlueprintNativeEvent)
	void OnReloadEnd();
	virtual void OnReloadEndInner();

	void StopReloadSound();

	//停止角色和枪械的装弹动画
	void StopAllReloadMontage();

	UAnimMontage* GetReloadMontage();
	
	FTimerHandle PumpReloadTimerHandle;
	UFUNCTION(BlueprintNativeEvent)
	bool CallStartPumpReload();

	UFUNCTION(BlueprintNativeEvent)
	void CallStopPumpReload();
	
	UFUNCTION(BlueprintNativeEvent)
	bool StartPumpReload(int32 Num,int32 CurrentLeftBulletNum,int32 CurrentSpareBulletNum);

	UFUNCTION(BlueprintNativeEvent)
	bool LoopPumpReload();

	UFUNCTION(BlueprintNativeEvent)
	void PumpReloadEndPhase();

	UFUNCTION(BlueprintNativeEvent)
	void NotifyGAPumpLoadFailed();

	UFUNCTION(BlueprintNativeEvent)
	void NotifyGAPumpLoadSuccessed();

	UFUNCTION(BlueprintNativeEvent)
	bool PumpReloadAddBulletNum(int32 Num);
	
	UFUNCTION(BlueprintNativeEvent)
	UAnimMontage* GetFireOnceShootMontage();

	UFUNCTION(BlueprintNativeEvent)
	UAnimMontage* GetFireKickBackMontage();

	UFUNCTION(BlueprintNativeEvent)
	UAnimMontage* GetFireSwayMontage();

	UFUNCTION(BlueprintNativeEvent)
	UAnimMontage* GetFireEndBreathMontage();

	UFUNCTION(BlueprintNativeEvent)
	FNeonWeaponMontageInFilter ConstructWeapontageFilter(ENeonWeaponMontageState MontageState);
	
	UFUNCTION(BlueprintNativeEvent)
	UAnimMontage* GetMontageByMontageStateFromCHT(ENeonWeaponMontageState MontageState);

	virtual UAnimMontage* GetEquipMontageInternal() override;
	virtual UAnimMontage* GetUnequipMontageInternal() override;

	bool GetIsOwnerIs1P() const;

protected:
	FNeonAIFireContext MakeFireContext(const FNeonAIShootTargetInfo& ShootTarget);


};



