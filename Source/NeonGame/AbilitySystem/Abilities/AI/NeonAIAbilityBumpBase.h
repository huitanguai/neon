// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "NeonAIAbilityBase.h"
#include "AbilitySystem/Abilities/Tasks/NeonAbilityTask_TickFunction.h"
#include "AI/Hatred/NeonAIHatredCommon.h"
#include "NeonAIAbilityBumpBase.generated.h"

UENUM(BlueprintType)
enum class EBumpState : uint8
{
	Chasing,        // 正常追击状态
	NearTarget,     // 接近目标，降低旋转速度
	PassedTarget,   // 已经过目标，准备结束，但可被重启
	Ending          // 已经进入结束动画，彻底结束，不能重启
};

class UAbilityTask_PlayMontageAndWait;
class UNeonAbilityTask_TickFunction;
class UAbilityTask_WaitDelay;
class UNiagaraSystem;
class UNeonCharacterMovementComponentBase;
/**
 * 
 */
UCLASS()
class NEONGAME_API UNeonAIAbilityBumpBase : public UNeonAIAbilityBase
{
	GENERATED_BODY()

	virtual bool CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayTagContainer* SourceTags = nullptr, const FGameplayTagContainer* TargetTags = nullptr, FGameplayTagContainer* OptionalRelevantTags = nullptr) const override;
	
// 当前状态
protected:
	EBumpState CurrentState = EBumpState::Chasing;
	
protected:

	//冲刺技能提前检测前方是否有墙
	bool CheckAroundWall(AActor* Self) const;
	
	void InitializeBumpAbility();

	void UpdateBumpMovementParams();

	void PerformCollisionCheck();

	//从移动组件上判定是否碰撞到障碍物
	void CheckObstacle();

	UFUNCTION()
	void OnAICharacterHitSth(UPrimitiveComponent* HitComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit);
	
	UFUNCTION()
	void TickMovement(float DeltaTime);

	UNeonAbilityTask_PlayMontageWaitForEvent* PlayMontage(TArray<TObjectPtr<UAnimMontage>>& MontageArray, const FName& MontageName);

	// Use when ability end with or without Hit based on the montage input
	void HandleAbilityEndWithMontage(TArray<TObjectPtr<UAnimMontage>>& MontageArray);
	
	UPROPERTY()
	TObjectPtr<UNeonCharacterMovementComponentBase> CharacterMovement;
	
// Parameters
protected:
	// 必须设置
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Config|Blackboard", meta = (DisplayName = "Target Actor"))
	FName TargetActorName;

#pragma region Anim
	/** 开始动画 */
	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, Category="Config|Anim")
	TArray<TObjectPtr<UAnimMontage>> StartAnimMontages;

	/** Run动画 */
	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, Category="Config|Anim")
	TArray<TObjectPtr<UAnimMontage>> RunAnimMontages;

	/** 攻击动画，进入 Penetration distance 之后 播放的攻击动画 */
	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, Category="Config|Anim")
	TArray<TObjectPtr<UAnimMontage>> AttackAnimMontages;

	/** 刹车停止动画 */
	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, Category="Config|Anim")
	TArray<TObjectPtr<UAnimMontage>> StopAnimMontages;
	
	/** 受击动画，撞墙动画？ */
	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, Category="Config|Anim")
	TArray<TObjectPtr<UAnimMontage>> HitReactMontages;

	// 攻击动画里的EventTag
	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, Category="Config|Anim")
	FGameplayTag AttackEventTag;

	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, Category="Config|Anim")
	FGameplayTagContainer AnimBlockTags;

#pragma endregion Anim
	// 技能持续时间
	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, Category="Config")
	float AbilityDuration = 8.f;
	
	// 近战伤害
	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, Category="Config")
	float MeleeDamage = 100.f;

	// 冲撞越过目标之后的技能剩余时间
	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, Category="Config")
	float PassTargetAbilityDuration = 3.f;
	
	// 越过目标后 如果目标离自己的距离大于 配置的距离时 则再次进入追击状态 （两个条件满足）
	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, Category="Config")
	float MinResetDistance = 500.f;

	// 移动参数更新时间
	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, Category="Config")
	float MovementParamsUpdateRate = 0.1f;

	// 冲锋开始时的旋转速率，改变Z即改变Yaw
	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, Category="Config")
	FRotator BumpRotationRate = FRotator(0.f, 10.f, 0.0f);

	// 接近玩家之后的旋转速率
	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, Category="Config")
	FRotator NearTargetRotationRate = FRotator(0.f, 0.5f, 0.0f);

	// 穿过玩家之后的旋转速率
	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, Category="Config")
	FRotator PassTargetRotationRate = FRotator(0.f, 5.f, 0.0f);

	// 胶囊碰撞体大小
	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, Category="Config|Collision")
	float CapsuleHalfHeight = 200.f;

	// 胶囊碰撞体大小
	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, Category="Config|Collision")
	float CapsuleRadius = 100.f;

	// 胶囊体的位移偏移（相对于 Actor 本地坐标系） Y 前后，Z上下，X左右
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Config|Collision")
	FVector CapsuleLocationOffset = FVector::ZeroVector;

	// 胶囊体的旋转偏移（相对于 Actor 朝向）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Config|Collision")
	FRotator CapsuleRotationOffset = FRotator::ZeroRotator;

	// 胶囊体向前检测的距离，因为是0.1s检测一次
	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, Category="Config|Collision")
	float CollisionForwardDistance = 200;

	// 判定怪物冲撞  撞墙速度临界值 
	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, Category="Config|Collision", DisplayName = "速度小于 (此值 * 速度百分比)，判定撞墙")
	float Speed = 400.0f;

	//判定怪物冲撞到墙的碰撞类型，在这些类型中才视为墙体
	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, Category = "Config|Collision")
	TArray<TEnumAsByte<ECollisionChannel>>	HitWallCollisions = { ECollisionChannel::ECC_WorldStatic};

	//判定怪物冲撞到墙的最小角度，大于这个角度才会视为撞到墙
	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, Category = "Config|Collision")
	float	HitWallMinAngle = 45.f;

	//能够撞击哪些体型得怪
	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, Category="Config|Collision", DisplayName = "能够撞击哪些体型的怪")
	TSet<ENeonMonsterSizeType> CanHitFlyMonsterSizeTypes;
	
	// 小于此距离即判定  接近目标状态 ， 改变旋转速度为NearTargetRotationRate
	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, Category="Config")
	float NearTargetDistance = 500.f;

	// 越过目标后 如果目标再次出现在了当前角色的 前方配置角度内时 则再次进入追击状态 (两个条件满足)
	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, Category="Config")
	float FacingThresholdDeg = 20.f;

	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, Category="Config|CameraShake")
	float InnerRadius = 0.f;

	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, Category="Config|CameraShake")
	float OuterRadius = 5000.f;

	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, Category="Config|CameraShake")
	float Falloff = 0.5f;

	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, Category="Config|CameraShake")
	float CameraShakeTimeInterval = 0.3f;

	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, Category="Config|CameraShake")
	TSubclassOf<UCameraShakeBase> CameraShakeClass;

	// Minimal Hit level to end ability
	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, Category="Config|Hit")
	int32 MinHitLevel;

	// 牛子击飞小怪时的XY方向击飞冲量
	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, Category="Config|Hit")
	float HitImpulseXY = 300.f;

	// 牛子击飞小怪时的Z方向击飞冲量
	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, Category="Config|Hit")
	float HitImpulseZ = 300.f;

	//是否自定义受击方向
	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, Category="Config|Hit")
	bool bUseCustomHitDirection = false;

	// 自定义受击方向 0-360
	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, Category="Config|Hit")
	float CustomHitDirection = .0f;
	
	// 显示碰撞大小
	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, Category="Config|Debug")
	bool bShowDebug = false;

	//墙的碰撞类型
	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, Category="Config|CheckWall")
	TArray<TEnumAsByte<EObjectTypeQuery>> WallCollisionType;

	//迭代次数
	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, Category="Config|CheckWall")
	int32 MaxSimulationIterations = 10;
	
	//每次迭代搜索的距离
	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, Category="Config|CheckWall")
	float IterationDist = 40.0f;

	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, Category="Config|CheckWall")
	float LimitAngle = 50.0f;
	
	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, Category="Config|CheckWall")
	TEnumAsByte<EDrawDebugTrace::Type> DebugType = EDrawDebugTrace::None;
	
// Timer & callbacks
protected:
    UPROPERTY()
    FTimerHandle EndAbilityTimerHandle;
	UPROPERTY()
	FTimerHandle PassTargetTimerHandle;
	UPROPERTY()
	FTimerHandle UpdateMovementParamsTimerHandle;
	UPROPERTY()
	FTimerHandle CameraShakeTimerHandle;

	
	UFUNCTION()
	void OnHitAnimPlayedCallback(const FHitAnimPlayedInfo& HitAnimPlayedInfo);

	UFUNCTION()
	void OnStartMontageBlendOut(const FGameplayTag EventTag, const FGameplayEventData EventData);
	
	UFUNCTION()
	void EndAbilityCallback(const FGameplayTag EventTag, const FGameplayEventData EventData);

	UFUNCTION()
	void OnPassTargetTimerEnd();
	
	UFUNCTION()
	void OnDurationTimerEnd();

	UFUNCTION()
	void OnTargetActorChangedCallback(const FNeonAIHatredTargetRuntimeData& OldTarget, const FNeonAIHatredTargetRuntimeData& NewTarget);

	// Handle NearTarget condition
	UFUNCTION()
	void OnEventReceivedCallback(const FGameplayTag EventTag, const FGameplayEventData EventData);

	// Callback
	void OnReceivedAttackHitEvent(FGameplayTag EventTag, const FGameplayEventData& EventData);

public:
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;

	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;

	virtual void OnGiveAbility(const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilitySpec& Spec) override;
	
// Private variables
private:
	UPROPERTY()
	TObjectPtr<UNeonAbilityTask_TickFunction> TickTask;
	FTickFunctionDelegate TickDelegate;
	
	FRotator OriginalRotationRate;

	FRotator CurrentRotationRate;

	TWeakObjectPtr<AActor> TargetActor;
	
	TArray<TObjectPtr<AActor>> VisitedActors;

	bool bRotationInputIgnored = false;
	
	//是否已经从越过目标  转向追逐过程  该过程只进行一次
	bool bHasToChase = false;
	bool bHasHitWall = false;

};
