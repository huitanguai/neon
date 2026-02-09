// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "NeonPersistentReticleWidget.h"
#include "NeonShootWeaponInstance.h"
#include "NeonWeaponDefine.h"
#include "Character/NeonCharacterDefines.h"
#include "Components/PawnComponent.h"
#include "NeonWeaponStateComponent.generated.h"

class UNeonPickCardShootWeaponInstance;
class ULyraGameplayAbility;
class UNeonReticleWidgetBase;
class UNeonShootStockpileWeaponInstance;
class ANeonCharacterBase;
class ALyraCharacter;
struct FInputActionValue;
class UInputAction;
class ULyraWeaponInstance;
class UNeonShootWeaponInstance;


//委托定义
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FWeaponSingleParamEvent, UNeonShootWeaponInstance*, WeaponInstance);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FCurrentAimTargetChange, ANeonCharacterBase*, AimCharacter);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FWeaponHitParamEvent, UNeonShootWeaponInstance*, WeaponInstance, AActor*,
                                             HitCharacter);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FWeaponChangedEvent, ULyraWeaponInstance*, OldWeaponInstance,
                                             ULyraWeaponInstance*, NewWeaponInstance);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FWeaponReloadDoneEvent, UNeonShootWeaponInstance*, WeaponInstance, int32,
                                               LeftBulletNum, int32, SpareBulletNum);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FWeaponPredictHitEvent, UNeonShootWeaponInstance*, WeaponInstance,
                                             FHitResult&, HitResult);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FWeaponInputEvent, bool, bPress);

//武器状态类，用于信息查询，状态变更事件分发等等
UCLASS(BlueprintType)
class UNeonWeaponStateComponent : public UPawnComponent
{
	GENERATED_BODY()

public:
	// Sets default values for this component's properties
	UNeonWeaponStateComponent(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

protected:
	// Called when the game starts
	virtual void BeginPlay() override;
	virtual void GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	//当前装备且激活使用的武器
	UPROPERTY()
	TWeakObjectPtr<ULyraWeaponInstance> ActiveEquipItemInstance = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Neon|Weapon")
	FGameplayTag FireInputTag;

	bool bShouldReleaseFire = true;
	void OnInputFire(FGameplayTag InputTag);
	void OnReleaseFire(FGameplayTag InputTag);

	void TickTryBindFireAction(float DelaTime);
	UFUNCTION(BlueprintNativeEvent)
	void TryBindFireAction();

	TArray<uint32> AblilityBindHandles;

	//瞄准对象检测
	UFUNCTION(BlueprintNativeEvent)
	bool AimTraceDetect(float DeltaTime);

	UFUNCTION(BlueprintNativeEvent)
	void UpdateWidgetPrdictLocation(float DeltaTime);
public:
	// Called every frame
	virtual void TickComponent(float DeltaTime, ELevelTick TickType,
	                           FActorComponentTickFunction* ThisTickFunction) override;

	float PrintLyraCharacterASCGameplayTagsTimer = 0.f;
	bool PrintLyraCharacterASCGameplayTags(const ULyraGameplayAbility* GA,FString& Result,const FGameplayTagContainer* ActivationRequired = nullptr,const FGameplayTagContainer* ActivationBlocked = nullptr);

	UFUNCTION(BlueprintNativeEvent)
	void SetShouldForbiddentReleaseFireByContinueFire(bool bShould);
	
	UFUNCTION(BlueprintPure, Category = "Neon|Weapon")
	static UNeonWeaponStateComponent* FindWeaponStateComponent(const AActor* Actor)
	{
		return (Actor ? Actor->FindComponentByClass<UNeonWeaponStateComponent>() : nullptr);
	}

	UFUNCTION(BlueprintCallable, BlueprintNativeEvent)
	void SetActiveEquipItemInstance(ULyraWeaponInstance* WeaponInstance);

	UFUNCTION(BlueprintCallable, BlueprintPure)
	ULyraWeaponInstance* GetActiveEquipItemInstance();

	UFUNCTION(BlueprintCallable, BlueprintPure)
	USkeletalMeshComponent* GetActiveShowSkeletalMesh();

	UFUNCTION(BlueprintCallable, BlueprintNativeEvent)
	bool GetCurrentShootWeaponBullet3DUILocation(FVector& Location);

	UFUNCTION(BlueprintCallable, BlueprintNativeEvent)
	void SetIsFiring(bool isFiring);

	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, BlueprintPure)
	bool GetIsFiring();

	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, BlueprintPure)
	int32 GetFirePressID();

	UFUNCTION(BlueprintCallable, BlueprintNativeEvent)
	void OnceShootNotify();

	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, BlueprintPure)
	float GetAnimTimePercent();

	UPROPERTY(BlueprintAssignable, Category = "Neon|Weapon")
	FWeaponSingleParamEvent OnWeaponStartFire;
	UFUNCTION(BlueprintNativeEvent)
	void OnWeaponFireAction(UNeonShootWeaponInstance* WeaponInstance);

	UPROPERTY(BlueprintAssignable, Category = "Neon|Weapon")
	FWeaponSingleParamEvent OnWeaponShoot;
	UFUNCTION(BlueprintNativeEvent)
	void  OnWeaponShootAction(UNeonShootWeaponInstance* WeaponInstance);
	void WeaponShootBroadCast(UNeonShootWeaponInstance* WeaponInstance);

	UFUNCTION(BlueprintNativeEvent)
	void  CheckShouldSetFireFalseWhenFireGAEnd(UNeonShootWeaponInstance* WeaponInstance);

	UPROPERTY(BlueprintAssignable, Category = "Neon|Weapon")
	FWeaponPredictHitEvent OnWeaponPredictHit;

	UPROPERTY(BlueprintAssignable, Category = "Neon|Weapon")
	FWeaponSingleParamEvent OnWeaponStopFire;
	UFUNCTION(BlueprintNativeEvent)
	void  OnWeaponStopFireAction(UNeonShootWeaponInstance* WeaponInstance);

	UPROPERTY(BlueprintAssignable, Category = "Neon|Weapon")
	FWeaponHitParamEvent OnWeaponHitTarget;
	virtual void OnWeaponHitNotify(UNeonShootWeaponInstance* WeaponInstance, AActor* HitCharacter);

	UPROPERTY(BlueprintAssignable, Category = "Neon|Weapon")
	FWeaponHitParamEvent OnWeaponKillTarget;
	UFUNCTION()
	void OnDamageKilled(AActor* Target, const FNeonDamageContext& DamageContext, const FNeonDamageResult& DamageResult);

	UFUNCTION(Client, Unreliable)
	void NotifyClientOnDamageKilled(AActor* Target, const FNeonDamageContext& DamageContext);

	UPROPERTY(BlueprintAssignable, Category = "Neon|Weapon")
	FWeaponReloadDoneEvent OnWeaponReloadDone;

	UPROPERTY(BlueprintAssignable, Category = "Neon|Weapon")
	FWeaponSingleParamEvent OnWeaponReloadStart;
	UPROPERTY(BlueprintAssignable, Category = "Neon|Weapon")
	FWeaponSingleParamEvent OnWeaponReloadEnd;
	UFUNCTION(BlueprintNativeEvent)
	void OnReloadDoneAction(int32 ServerNotifyLeftBulletNum, int32 ServerNotifySpareBulletNum,
	                        UNeonShootWeaponInstance* ShootWeaponInstance);
	UFUNCTION(BlueprintNativeEvent)
	void OnReloadStartAction(UNeonShootWeaponInstance* ShootWeaponInstance);
	UFUNCTION(BlueprintNativeEvent)
	void OnReloadEndAction(UNeonShootWeaponInstance* ShootWeaponInstance);
	UFUNCTION(NetMulticast, reliable, BlueprintCallable)
	void NotifySimulateOnReloadStart(UNeonShootWeaponInstance* ShootWeaponInstance);
	UFUNCTION(NetMulticast, reliable, BlueprintCallable)
	void NotifySimulateOnReloadEnd(UNeonShootWeaponInstance* ShootWeaponInstance);
	UFUNCTION(NetMulticast, reliable, BlueprintCallable)
	void NotifySimulateOnReloadDone(int32 ServerNotifyLeftBulletNum, int32 ServerNotifySpareBulletNum,
	                                UNeonShootWeaponInstance* ShootWeaponInstance);
	UFUNCTION(NetMulticast, reliable)
	void NotifySimulatePumpReload(int32 ServerNotifyLeftBulletNum, int32 ServerNotifySpareBulletNum,
	                              int32 ServerNotifyAddBulletNum);

	UPROPERTY(BlueprintAssignable, Category = "Neon|Weapon")
	FWeaponSingleParamEvent OnWeaponJumpBullet;
	UFUNCTION(BlueprintNativeEvent)
	void OnWeaponJumpBulletAction(UNeonShootWeaponInstance* WeaponInstance, FHitResult& HitResult);

	void OnProjectileJumpAction(bool bBlock) const;
	
	UPROPERTY(BlueprintAssignable, Category = "Neon|Weapon")
	FWeaponSingleParamEvent OnWeaponBlockBullet;
	UFUNCTION(BlueprintNativeEvent)
	void  OnWeaponBlockBulletAction(UNeonShootWeaponInstance* WeaponInstance);

	UPROPERTY(BlueprintAssignable, Category = "Neon|Weapon")
	FWeaponSingleParamEvent OnWeaponHeatValueChange;

	UPROPERTY(BlueprintAssignable, Category = "Neon|Weapon")
	FWeaponChangedEvent OnWeaponChanged;

	UPROPERTY(BlueprintAssignable, Category = "Neon|Weapon")
	FWeaponSingleParamEvent OnWeaponInstigatorSet;

	UPROPERTY(BlueprintReadWrite)
	TArray<FNeonShootWeaponUploadSimulateBullet> WaitingUpdateFireBullets;

	UFUNCTION(Reliable, Server)
	void SendSimulateBulletArrayToServer(const TArray<FNeonShootWeaponUploadSimulateBullet>& SimulateBullets);

	UFUNCTION(NetMulticast, Unreliable)
	virtual  void SendSimulateBulletArrayToClient(const TArray<FNeonShootWeaponUploadSimulateBullet>& SimulateBullets);

	UFUNCTION()
	void StartSimulateBullet(const TArray<FNeonShootWeaponUploadSimulateBullet>& SimulateBullets);
	//锁敌子弹用
	UFUNCTION(NetMulticast, Unreliable)
	void SendSimulateBulletHitResultToClient(const TArray<FShootWeaponBulletUploadInfo>& SimulationHitArray);
	
	void UpdatePendingUploadSimulateBullets(float DeltaTime);

	

	UFUNCTION(BlueprintCallable, Server, Reliable)
	void ServerHandleActualBulletUploadInfo(const TArray<FShootWeaponBulletUploadInfo>& Info);

	UFUNCTION()
	void ServerApplyDamageFromHitResult(UNeonShootWeaponInstance* WeaponInstance,
	                                    const FShootWeaponBulletUploadInfo& BulletInfo,
	                                    const FHitResult& HitResult,
	                                    int32 CurrentPenetrateCount,
	                                    float DamageMultiplier = 1.f,
	                                    float StockpileValue = 0.f,
	                                    bool bIsDamgeMulti = false);

	/** 获取当前的额外伤害Tag */
	FGameplayTagContainer GetAdditionalDamageTag(AActor* Instigator, AActor* Target);
	FGameplayTagContainer GetGhostTriggerAdditionalDamageTag(AActor* Instigator, AActor* Target);

	UFUNCTION(BlueprintPure)
	virtual AActor* GetDamageInstigator();

	//反作弊校验
	bool CheckServerShootValid(ALyraCharacter* Self, AActor* Target, UNeonShootWeaponInstance* ShootWeaponInstance,
	                           FVector StartPos, FVector EndPos);

	UFUNCTION(BlueprintCallable, NetMulticast, Unreliable)
	void MulticastHandleActualBulletUploadInfo(const TArray<FShootWeaponBulletUploadInfo>& InUploadInfoList);

	UFUNCTION()
	void ServerReloadDone(int32 ServerCurrentLeftBulletNum, int32 ServerNotifySpareBulletNum,
	                      UNeonShootWeaponInstance* ShootWeaponInstance);
	UFUNCTION(BlueprintCallable, Client, Reliable)
	void NotifyClientServerReloadOver(int32 ServerNotifyLeftBulletNum, int32 ServerNotifySpareBulletNum,
	                                  UNeonShootWeaponInstance* ShootWeaponInstance);

	UFUNCTION(Client, Reliable)
	void NotifyClientClearMagazineFromChangeMagazineItemID(UNeonShootWeaponInstance* ShootWeaponInstance);

	//temp
	UFUNCTION(Client, Reliable)
	void NotifyClientMagazine(UNeonShootWeaponInstance* ShootWeaponInstance,int MagazineNum);

	UFUNCTION(BlueprintCallable, BlueprintPure)
	int32 GetContinueShootCount();

	UFUNCTION(BlueprintCallable, BlueprintPure)
	bool GetIsContinueShootState(bool bIsAfterShoot = false);

	UFUNCTION(BlueprintCallable, BlueprintPure)
	bool GetIsFirstShootState(bool bIsAfterShoot = false);

	UFUNCTION(BlueprintCallable, BlueprintPure)
	ANeonCharacterBase* GetCurrentAimTarget();

	//火箭筒临时击中上报
	UFUNCTION(Server, Reliable)
	void ServerRocketHit(UNeonShootWeaponInstance* Rocket);


	UPROPERTY(BlueprintAssignable, Category = "Neon|Weapon")
	FCurrentAimTargetChange OnAimTargetChange;

	UFUNCTION(BlueprintNativeEvent)
	void CheckCurrentWeaponIsEmptyBulletAndPlayEffect();

	float SimulateAndDSDetectFireStateTimer = 0.f;
	UFUNCTION(BlueprintNativeEvent)
	void TickDetectSimulateAndDSFireState(float DeltaTime);

	FWeaponInputEvent OnWeaponInputChange;
	//蓄力----------------------------------------------
	UFUNCTION(Server, Reliable)
	void NotifyWeaponStartStockpile(UNeonShootStockpileWeaponInstance* WeaponInstance);

	UFUNCTION(NetMulticast, Unreliable)
	void NotifySimulateStartStockpile(UNeonShootStockpileWeaponInstance* WeaponInstance);

	UFUNCTION(Server, Reliable)
	void NotifyWeaponFireStockpile(UNeonShootStockpileWeaponInstance* WeaponInstance, float StockpileValue,
	                               int32 ShootID);

	UFUNCTION(Server, Reliable)
	void NotifyWeaponStopStockpile(UNeonShootStockpileWeaponInstance* WeaponInstance);

	UFUNCTION(NetMulticast, Unreliable)
	void NotifySimulateWeaponStopStockpile(UNeonShootStockpileWeaponInstance* WeaponInstance);

	UFUNCTION(Server, Reliable)
	void NotifyWeaponStockpileBoom(UNeonShootStockpileWeaponInstance* WeaponInstance);

	UFUNCTION(NetMulticast, Unreliable)
	void NotifySimulateWeaponStockpileBoom(UNeonShootStockpileWeaponInstance* WeaponInstance);

	UFUNCTION(BlueprintCallable, BlueprintPure)
	bool GetbIsPressFireBtn();
	//蓄力-----------------end--------------------------
	//卡牌DemoTest
	UFUNCTION(Server, Reliable)
	void ServerSetPickCardID(int32 NewCardID);

	virtual void DisplayDebug(class UCanvas* Canvas, const class FDebugDisplayInfo& DebugDisplay, float& YL,
	                          float& YPos);

	void SetReitcleWidget(UNeonReticleWidgetBase* ReticleWidget);

	void SetPersistentReticleWidget(UNeonPersistentReticleWidget* PersistentReticleWidget);

	void UpdateTaserReitcleWidget(float DeltaTime);

	UFUNCTION(BlueprintCallable, BlueprintPure)
	UNeonReticleWidgetBase* GetReitcleWidget();

private:
	int32 PressID = 0;
	bool bIsPressFireBtn = false;
	bool bIsFiring = false;
	bool bIsBindingFireAction = false;
	bool bIsPressFireBtnForFireStateCheck = false;

	//待广播击中数据
	UPROPERTY()
	TArray<FShootWeaponBulletUploadInfo> CacheBroadcastInfoList;

	int32 ContinueShootCount = 0;

	float AimDetectTimer = 0.f;

	float WidgetPrdictLocationDetectTimer = 0.f;

	TWeakObjectPtr<ANeonCharacterBase> CurrentAimTarget;
	TWeakObjectPtr<ANeonCharacterBase> CurrentTaserTarget;
	bool LastFrameIsAimTargetValid = false;

	
	
#pragma region DebugDisplay
	UPROPERTY(Transient)
    TObjectPtr<UNeonReticleWidgetBase> CurrentReticleWidget;

	UPROPERTY(Transient)
	TObjectPtr<UNeonPersistentReticleWidget> CurrentPersistentReticleWidget;

	FVector LookAtLocation = FVector::ZeroVector;

	// 用于跟踪隐藏准心的所有来源
	TSet<EHiddenCrossHairSource> HiddenCrossHairSources;

	float Debug_LastBulletRealDamage = 0.f;
protected:
	UFUNCTION()
	void OnCharacterStateChangeEvent(ENeonCharacterState State, bool bValue);
public:

	UFUNCTION(BlueprintCallable)
	void SetLookAtLocation(const FVector& NewLookAtLocation);

	UFUNCTION(BlueprintCallable,BlueprintPure)
	FVector GetLookAtLocation();
	
	UFUNCTION(Client, Unreliable)
	void ClientSetDebugLastBulletRealDamage(float LastBulletRealDamage);

	UFUNCTION(BlueprintNativeEvent,BlueprintCallable)
	void SetCurrentCrosshairVisible(bool bVisible, EHiddenCrossHairSource HiddenSource);
	
	UFUNCTION(BlueprintCallable)
	bool GetCurrentCrosshairVisible();

	UFUNCTION(BlueprintNativeEvent)
	void RefreshCrosshairVisible();
	
	UFUNCTION(BlueprintNativeEvent)
	void InputOperateCrossHair(const float& DeltaYaw, const float& DeltaPitch);
#pragma endregion
};


