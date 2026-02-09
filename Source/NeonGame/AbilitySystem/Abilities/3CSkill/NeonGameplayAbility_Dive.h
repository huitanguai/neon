#pragma once
#include "AbilitySystem/Abilities/LyraGameplayAbility.h"
#include "AbilitySystem/TargetData/NeonGameplayAbilityTargetData_Dive.h"
#include "RootMotion/VMM_Types.h"

#include "NeonGameplayAbility_Dive.generated.h"

class UObject;
struct FFrame;
struct FGameplayAbilityActorInfo;
struct FGameplayTagContainer;
class UCurveFloat;
class ALyraCharacter;
class UAbilityTask;
class UNeonAbilityTask_PlayMontageWaitForEvent;
class UNeonAbilityTask_PlayPredictionMontageWaitForEvent;
class UAkAudioEvent;

USTRUCT(BlueprintType)
struct FDiveInputFilter
{
	GENERATED_USTRUCT_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = Settings)
	int32 HeroID;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = Settings)
	EAngleDirection AngleDirection;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = Settings)
	FGameplayTagContainer RotationMode;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = Settings)
	bool PivotalDiveStart2Targeted;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = Settings)
	ECharacterDiveStep CharacterDiveStep;

	FDiveInputFilter() : 
		HeroID(1002), 
		AngleDirection(EAngleDirection::ForwardLF),
		PivotalDiveStart2Targeted(false),
		CharacterDiveStep(ECharacterDiveStep::DiveStart)
	{
		
	}

	FString ToString() const
	{
		return FString::Printf(TEXT("HeroID:%d, AngleDirection:%d, RotationMode:%s, PivotalDiveStart2Targeted:%d, CharacterDiveStep:%d"),
			HeroID, (int32)AngleDirection, *RotationMode.ToStringSimple(), PivotalDiveStart2Targeted, (int32)CharacterDiveStep);
	}
};

USTRUCT(BlueprintType)
struct FDiveOutputFilter
{
	GENERATED_USTRUCT_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = Settings)
	float FallFloorTime;

	FDiveOutputFilter() : FallFloorTime(0.8f)
	{

	}
};


/*
// ECharacterDiveStep飞扑阶段, 用于业务逻辑:
1.DiveStart->Dive2Land, 贴地飞扑, 进入Dive2Land状态, 等待飞扑OnDiveStartMontageBlendOut结束
2.DiveStart->DivePivotal2Targeted, 飞扑过程中轴向转靶向
3.DiveStart->Dive2Fall, 飞扑过程中有高度差, 进入飞扑跌落状态, 播放跌落蒙太奇
4.Dive2Fall->Fall2Land, (1)飞扑和地面的高度差小于FallDownArray[0],FallDownArray[1], 接贴地蒙太奇
                        (2)前向飞扑和地面的高度差小于FallDownArray[1], 在关键帧触发翻滚
						(3)飞扑和地面的高度差小于FallDownArray[2], 落地时接布娃娃, 死亡走伤害GA
						(4)飞扑和地面的高度差小于FallDownArray[3], 落地时接布娃娃, 死亡走伤害GA
5.DiveStart, Dive2Land, Fall2Land状态时, 接贴地蒙太奇结束时, 进入匍匐;


// ECharacterDiveStep飞扑阶段, 用于动画事件:
1.DiveFallInheritSpeed
这个状态开始跌落时需要继承的速度

2.Dive2Fall
这个状态用于通知开始检测地面是否跌落

2.Dive2Land
这个状态仅在事件开始时有效，会添加镜头Prone的Tag

3.Land2Stand
这个状态仅在事件开始时有效，会删除镜头Prone的Tag

4.DiveGod
这个状态在事件开始时，添加无敌Tag;
这个状态在事件结束时，删除无敌Tag;

5.Dive2ProneStand
这个状态在事件Tick中，有输入立刻进入匍匐起身;
*/

/**
 * UNeonGameplayAbility_Dive
 *
 *	Gameplay ability used for character Dive.
 */
UCLASS()
class UNeonGameplayAbility_Dive : public ULyraGameplayAbility
{
	GENERATED_BODY()

public:
	UNeonGameplayAbility_Dive(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());
protected:
	virtual void OnGiveAbility(const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilitySpec& Spec) override;
	virtual bool CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayTagContainer* SourceTags, const FGameplayTagContainer* TargetTags, FGameplayTagContainer* OptionalRelevantTags) const override;
	virtual bool ShouldAbilityRespondToEvent(const FGameplayAbilityActorInfo* ActorInfo, const FGameplayEventData* Payload) const override;
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
	virtual bool OnTick(float DeltaTime) override;
	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;

	void OnRotationModeGameplayTagNewOrRemovedCallback(const FGameplayTag InTag, int32 NewCount);

	UFUNCTION()
	void OnCharacterDiveStepEvent(AActor* Actor, ECharacterDiveStep DiveStep);
	// Tick检测碰撞, 要对Mesh进行偏移, 防止穿墙
	void OnTickDiveCollision(float DeltaTime);
	// 飞扑运行时检测
	void OnTickDiveRuntime(float DeltaTime);

	// 飞扑到地面的效果, 音效, 特效
	void PlayDive2FloorEffects(FHitResult& HitResult);

	// 飞扑Start蒙太奇, 对应OnDiveStartMontageBlendOut
	bool PlayDiveStart();

	// 飞扑Start轴向转靶向蒙太奇, 对应OnDivePivotal2TargetedBlendOut
	bool PlayPivotal2Targeted();

	// 飞扑Start->Fall蒙太奇, 对应OnDive2FallMontageBlendOut
	bool PlayDive2Fall();

	// 飞扑Fall->Land蒙太奇, 对应OnDiveFall2LandBlendOut
	bool PlayFall2Land();

	// 飞扑Start->Ragdoll事件
	void SendGameplayEventDive2Ragdoll(FHitResult& HitResult);

	// 旧版本进入Falling, 新版本进入布娃娃
	UFUNCTION()
	void OnDiveStartMontageBlendOut(FGameplayTag EventTag, FGameplayEventData EventData);
	// 旧版本进入Falling, 新版本进入布娃娃
	UFUNCTION()
	void OnDivePivotal2TargetedBlendOut(FGameplayTag EventTag, FGameplayEventData EventData);
	UFUNCTION()
	void OnDive2FallMontageBlendOut(FGameplayTag EventTag, FGameplayEventData EventData);
	// 进入匍匐
	UFUNCTION()
	void OnDiveFall2LandBlendOut(FGameplayTag EventTag, FGameplayEventData EventData);
	
	void ClearAbilityTask();
	void DiveEndAbility(bool bWasCancelled = false);
public:
	bool SelectDiveMontage(ALyraCharacter* LyraCharacter, FNeonGameplayAbilityTargetData_Dive& DiveData);
	bool SelectAngleDirection2Montage(ALyraCharacter* LyraCharacter, FNeonGameplayAbilityTargetData_Dive& DiveData);
	UAnimMontage* EvaluateDiveMontage(FDiveInputFilter& InDiveInputFilter, FDiveOutputFilter& InDiveOutputFilter, ALyraCharacter* LyraCharacter = nullptr);

	UPROPERTY(EditAnywhere, Category = "Dive | Common")
	float CostEnergy = 0.f;

	// 飞扑最大速度限制
	UPROPERTY(EditAnywhere, Category = "Dive | Common")
	float DiveMaxSpeed = 600.f;

	// 飞扑开始查找地面的时间
	UPROPERTY(EditAnywhere, Category = "Dive | Common")
	float FindFloorTime = 1.3f;

	// 判断输入角度, 策划不需要关心
	UPROPERTY(EditAnywhere, Category = "Dive | Common")
	float AngleTolerance = 22.5f;

	UPROPERTY(EditAnywhere, Category = "Dive | Common")
	TObjectPtr<UCurveFloat> VCCurve;

	// 飞扑跌落到地面布娃娃强度值
	UPROPERTY(EditAnywhere, Category = "Dive | Common")
	TObjectPtr<UCurveFloat> RagDollStrengthCurve; 

	// 飞扑跌落高度到角度曲线
	UPROPERTY(EditAnywhere, Category = "Dive | Common")
	TObjectPtr<UCurveFloat> FallHeight2AngleCurve;

	// 飞扑过程中碰到障碍物调整的Mesh偏移
	UPROPERTY(EditAnywhere, Category = "Dive | Common")
	FVector CollisionHorizontaMeshOffset = FVector::ZeroVector;

	// 飞扑过程中检测障碍物的距离
	UPROPERTY(EditAnywhere, Category = "Dive | Common")
	float CollisionCheckDistance = 35.f;

	UPROPERTY(EditAnywhere, Category = "Dive | Common")
	float MontagePlayRate = 1.f;

	// 飞扑冷却时间(单位秒)
	UPROPERTY(EditAnywhere, Category = "Dive | Common")
	float DiveCoolDownTime = 0.f;

	// 飞扑过程中切换旋转模式成Targeted模式的最小时间
	UPROPERTY(EditAnywhere, Category = "Dive | Common")
	float EnableRotationModeTargetedTime = 0.2f;

	// 飞扑进入轴转靶的插值速度（默认）
	UPROPERTY(EditAnywhere, Category = "Dive | Transition")
	float DiveToTargetedSpeed = 10.f;
	
	// 飞扑进入轴转靶的插值速度（开火）
	UPROPERTY(EditAnywhere, Category = "Dive | Transition")
	float DiveToCombatTargetedSpeed = 0.f;

	// 飞扑开始落下的时间
	UPROPERTY(EditAnywhere, Category = "Dive | Falling")
	float StartFallingTime = 0.8f;

	// 飞扑开始落下时默认的水平方向速度
	UPROPERTY(EditAnywhere, Category = "Dive | Falling")
	float DefaultDive2FallHorizontalSpeed = 500.f;

	// 飞扑开始落下时的重力速度
	UPROPERTY(EditAnywhere, Category = "Dive | Falling")
	float DefaultDive2FallGravitySpeed = -980.f;

	// 飞扑开始落下时的最小重力
	UPROPERTY(EditAnywhere, Category = "Dive | Falling")
	float Dive2FallInheritMinGravitySpeed = -500.f;

	// 飞扑检测地面的误差
	UPROPERTY(EditAnywhere, Category = "Dive | Falling")
	float Dive2FloorHeight = 5.f;

	// 开始进入飞扑时胶囊体调整偏移
	UPROPERTY(EditAnywhere, Category = "Dive | Falling")
	float StartFallingOffset = 0.f;

	UPROPERTY(EditAnywhere, Category = "Dive | Height")
	TArray<float> FallDownArray;

	// 射线检测地面的高度值, 要配置很大
	UPROPERTY(EditAnywhere, Category = "Dive | Height")
	float CheckHeight = 1000000.f;

	// 是否使用默认的英雄ID
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Dive | ChooserTable")
	bool bUseDefaultHeroID = true;

	// 默认选择表只配置英雄ID = 1002的飞扑动画
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Dive | ChooserTable")
	int32 DefaultHeroID = 1002;

	// 飞扑选择表
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Dive | ChooserTable")
	TSoftObjectPtr<UChooserTable> DiveChooserTable;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dive | Sound")
	TObjectPtr<UAkAudioEvent> DiveStartAudioEvent;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dive | Sound")
	TObjectPtr<UAkAudioEvent> Dive2LandAudioEvent;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dive | Sound")
	TObjectPtr<UAkAudioEvent> Land2StandAudioEvent;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dive | Sound")
	float LandAudioLocationOffset = 120.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dive | Effect")
	FName LandEffectAttachSocket = TEXT("pelvis");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dive | Effect")
	float LandEffectTime = 5.f;

	UPROPERTY(EditAnywhere, Category = "Dive | Debug")
	bool bDebug = false;

	UPROPERTY(Transient)
	TObjectPtr<UNeonAbilityTask_PlayPredictionMontageWaitForEvent> AbilityTaskDiveStart;
	UPROPERTY(Transient)
	TObjectPtr<UNeonAbilityTask_PlayPredictionMontageWaitForEvent> AbilityTaskDivePivotal2Targeted;
	UPROPERTY(Transient)
	TObjectPtr<UNeonAbilityTask_PlayPredictionMontageWaitForEvent> AbilityTaskDive2Fall;
	UPROPERTY(Transient)
	TObjectPtr<UNeonAbilityTask_PlayPredictionMontageWaitForEvent> AbilityTaskFall2Land;
	
	FVector StartDiveLocation = FVector::ZeroVector;
	FVector StartLandLocation = FVector::ZeroVector;
	FVector EndLandLocation = FVector::ZeroVector;

	FVector FloorLocation = FVector::ZeroVector;
	FHitResult FloorHitResult;
	float DiffHeight = 0.f;
	bool bMeshOffset = false;
	// 当前飞扑的动画时间
	float CurAnimationRuntime = 0.f;
	// 开始飞扑时的时间
	float DiveStartPlatformRuntime = 0.f;
	FDelegateHandle RotationModeTargetedDelegateHandle;
	// 用于控制飞扑只会轴向转靶向一次, 如果本身就是靶向, 不会在切换
	bool bCurDiveIsTargeted = false;
	// 飞扑使用的动画蒙太奇
	TObjectPtr<UAnimMontage> DiveAnimMontage;
	// 表示当前飞扑处于什么阶段
	ECharacterDiveStep CharacterDiveStep = ECharacterDiveStep::DiveStart;

	// 蒙太奇动画事件通知事件, 通知时要继承了飞扑准备跌落时的速度
	bool bDiveFallInheritSpeed = false;
	// 蒙太奇动画时间通知事件, 通知时要才开始检测跌落
	bool bDive2FallCheck = false;

	bool bLerpWeight = false;
	float LerpWeight = 0.f;
};
