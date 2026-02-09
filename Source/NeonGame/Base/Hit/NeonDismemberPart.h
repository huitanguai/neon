// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Base/Hit/NeonHitCommon.h"
#include "Character/NeonDamageHandlerInterface.h"
#include "NeonDismemberPart.generated.h"

// 前向声明
class UNeonAICorpseManagerSubsystem;

class UDecalComponent;
class UNiagaraComponent;
class UMaterialInterface;
class UNiagaraSystem;

// 残肢Tick状态管理结构（用于替代定时器）
USTRUCT(BlueprintType)
struct FDismemberPartTickState
{
	GENERATED_BODY()

	// 销毁延迟相关
	float DestroyDelayStartTime = -1.0f;  // 延迟销毁的开始时间，-1 表示未设置
	float DestroyDelayDuration = 0.0f;     // 延迟销毁的持续时间

	// 启用物理延迟相关
	float EnablePhysDelayStartTime = -1.0f;   // 延迟启用物理的开始时间，-1 表示未设置
	float EnablePhysDelayDuration = 0.0f;    // 延迟启用物理的持续时间

	// 启用主体物理延迟相关（下一帧执行）
	bool bEnableMainBodyPhysNextTick = false;  // 是否在下一帧启用主体物理

	// 启用物理延迟相关（下一帧执行）
	bool bEnablePhysNextTick = false;  // 是否在下一帧启用物理

	// 延迟执行冲量相关（下一帧执行）
	bool bApplyImpulseNextTick = false;  // 是否在下一帧执行冲量
	FVector PendingImpulse = FVector::ZeroVector;  // 待执行的冲量
	FName PendingBoneName = NAME_None;  // 待执行的骨骼名称
	float PendingUpwardAngle = -1.0f;  // 待执行的向上角度（度），-1表示无效

	// 重置所有状态
	void Reset();

	// ========== 销毁延迟相关方法 ==========
	// 设置销毁延迟
	void SetDestroyDelay(float CurrentTime, float Duration);

	// 按“死亡开始时间 + 持续时长”设置销毁时刻（与 ANeonAICharacter 的 DeathCountdownDuration 对齐）
	void SetDestroyDelayFromStartTime(float StartTime, float Duration);

	// 清理销毁延迟状态
	void ClearDestroyDelay();

	// 检查销毁延迟是否已设置
	bool IsDestroyDelaySet() const;

	// ========== 启用物理延迟相关方法 ==========
	// 设置延迟启用物理
	void SetEnablePhysDelay(float CurrentTime, float Duration);

	// 清理启用物理延迟状态
	void ClearEnablePhysDelay();

	// 检查启用物理延迟是否已设置
	bool IsEnablePhysDelaySet() const;

	// ========== 下一帧执行任务相关方法 ==========
	// 设置下一帧启用主体物理
	void SetEnableMainBodyPhysNextTick();

	// 清理下一帧启用主体物理状态
	void ClearEnableMainBodyPhysNextTick();

	// 检查是否需要在下一帧启用主体物理
	bool IsEnableMainBodyPhysNextTickSet() const;

	// 设置下一帧启用物理
	void SetEnablePhysNextTick();

	// 清理下一帧启用物理状态
	void ClearEnablePhysNextTick();

	// 检查是否需要在下一帧启用物理
	bool IsEnablePhysNextTickSet() const;

	// 设置下一帧执行冲量
	void SetApplyImpulseNextTick(const FVector& Impulse, const FName& BoneName, float UpwardAngle = -1.0f);

	// 清理下一帧执行冲量状态
	void ClearApplyImpulseNextTick();

	// 检查是否需要在下一帧执行冲量
	bool IsApplyImpulseNextTickSet() const;
};

// 贴花信息结构体（用于重新生成）
USTRUCT()
struct NEONGAME_API FDismemberPartDecalInfo
{
	GENERATED_BODY()

	UPROPERTY()
	TObjectPtr<UMaterialInterface> DecalMaterial = nullptr;

	UPROPERTY()
	FName SocketName = NAME_None;

	UPROPERTY()
	FTransform RelativeTransform = FTransform::Identity;

	UPROPERTY()
	FVector DecalSize = FVector(256.0f, 256.0f, 256.0f);

	UPROPERTY()
	float FadeScreenSize = 0.01f;

	UPROPERTY()
	float FadeStartDelay = 0.0f;

	UPROPERTY()
	float FadeDuration = 1.0f;
};

// Niagara特效信息结构体（用于重新生成）
USTRUCT()
struct NEONGAME_API FDismemberPartNiagaraInfo
{
	GENERATED_BODY()

	UPROPERTY()
	TObjectPtr<UNiagaraSystem> NiagaraSystem = nullptr;

	UPROPERTY()
	FName SocketName = NAME_None;

	UPROPERTY()
	FTransform RelativeTransform = FTransform::Identity;

	UPROPERTY()
	bool bAutoActivate = true;

	UPROPERTY()
	bool bWasActive = false;
};

UCLASS(BlueprintType, meta = (ShortTooltip = "A Dismember Part actor."))
class NEONGAME_API ANeonDismemberPart : public AActor, public INeonDamageHandlerInterface
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	ANeonDismemberPart();

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;

	// 获取Mesh组件
	USkeletalMeshComponent* GetMesh();

	// 获取运行时的状态信息
	const TArray<FBodyPartRuntimeInfo>& GetBodyPartRuntimeInfos() const { return BodyPartRuntimeInfos; }

	// 获取缓存的受击骨骼名称
	FName GetCacheHitBoneName() const { return CacheHitBoneName; }

	// 获取关联的HitReactionData
	UHitReactionDataAsset* GetHitReactionData() const { return HitReactionData; }
	
	EDismemberPartType GetDismemberPartType() const { return DismemberPartType; }

	// 获取DeathRagdollRuntimeInfo（用于检查溶解状态）
	UDeathRagdollRuntimeInfo* GetDeathRagdollRuntimeInfo() const { return DeathRagdollRuntimeInfo; }

	// 动画实例已经初始化
	void OnAnimInstanceInited();

	// 初始化
	void ApplyDismember(UHitReactionDataAsset* InHitReactionData, USkeletalMeshComponent* ParentMesh, const TArray<FName>& IncludedBones, const FName& HitBoneName, const FVector& HitDirection, float DiffImpulse, const TArray<FName>& BrokenBones);

	// 生成主体替身；InOwnerDeathStartTime/InOwnerDeathCountdownDuration 用于与 AI 死亡倒计时对齐销毁时机
	void ApplyMainBodyDismember(UHitReactionDataAsset* InHitReactionData, USkeletalMeshComponent* ParentMesh, const TArray<FBodyPartRuntimeInfo>& InBodyPartRuntimeInfos, const TArray<FName>& BrokenBones, UDeathRagdollRuntimeInfo* InDeathRagdollRuntimeInfo, float InOwnerDeathStartTime = -1.0f, float InOwnerDeathCountdownDuration = 0.0f);

	// 按新的主体死亡倒计时覆盖值，重新对齐当前替身的销毁时间
	void ApplyOwnerDeathCountdownOverride(float NewDuration, bool bFullOverride);

	// 销毁自身（公开接口，供外部调用）
	void DestroySelf();
#pragma region INeonDamageHandlerInterface
	// 收到伤害
	virtual FNeonDamageResult ReceiveDamage(const FNeonDamageContext& DamageContext) override;
	
	// 部位是否可配枪穿透
	virtual bool IsBodyPartCanBePenetrate(int32 HitLevel, const FName& BoneName) override;

	// 是否只在客户端进行伤害判断
	virtual bool IsClientOnlyTarget() override;
#pragma endregion
	void HandleDeathAnimNotify();
protected:
	bool Init(UHitReactionDataAsset* InHitReactionData, USkeletalMeshComponent* ParentMesh, const TArray<FName>& IncludedBones);

	FNeonDamageResult DefaultDamageImpl(const FNeonDamageContext& DamageContext);
	FNeonDamageResult BodyPartDamageImpl(const FNeonDamageContext& DamageContext, const FDamageTypeWithReaction* DamageTypeWithReaction);

	// 多长时间后自动消失（仅当未设置 OwnerDeathCountdownDuration 时使用）
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "HitReaction")
	float AliveTime = 15.0f;

	// 主体 AI 死亡开始的世界时间（-1 表示未设置，替身销毁时机与 AI DeathCountdownDuration 对齐）
	float OwnerDeathStartTime = -1.0f;
	// 主体 AI 的死亡倒计时时长（与 OnDeathStarted 传入的 TimeLeft 一致）
	float OwnerDeathCountdownDuration = 0.0f;

	// 关联的HitReactionData
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "HitReaction|Runtime")
	TObjectPtr<UHitReactionDataAsset> HitReactionData = nullptr;

	// 受击组件是否已经初始化完成
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "HitReaction|Runtime")
	bool IsInitialized = false;

	// 运行时的状态信息
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "HitReaction|Runtime")
	TArray<FBodyPartRuntimeInfo> BodyPartRuntimeInfos;

	// 主Mesh组件，分块组装的模式后续再优化
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "HitReaction|Runtime")
	TObjectPtr<USkeletalMeshComponent> RootMeshComponent;

	// 主Mesh资源，分块组装的模式后续再优化
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "HitReaction|Runtime")
	TObjectPtr<USkeletalMesh> SkeletalMesh;

	// 缓存SocketName和对应的RuntimeInfo Index
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "HitReaction|Runtime")
	TMap<FName, int32> CacheSocketNameIndexs;

	// 存储已经断的肢体名
	UPROPERTY(VisibleDefaultsOnly, BlueprintReadOnly, Category = "HitReaction|Runtime")
	TArray<FName> CacheBrokenBones;

	// Tick状态管理（用于替代定时器）
	UPROPERTY()
	FDismemberPartTickState TickState;

	// 有动画的模式下多久后开始物理模拟 【如果==0，则在下一帧开启，如果>0则在延时一段时间后开启】
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "HitReaction", meta = (ClampMin = "0", UIMin = "0"))
	float PhysicsSimulationDelayTime = 0.0f;

	// 上次施加物理冲量的时间（用于冷却时间检查）
	float LastImpulseTime = -1.0f;

	// 缓存Ragdoll需要的中间状态信息（临时运行时变量，不序列化）
	UPROPERTY(Transient)
	TObjectPtr<UDeathRagdollRuntimeInfo> DeathRagdollRuntimeInfo;

	// 当前断肢类型
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "HitReaction|Runtime")
	EDismemberPartType DismemberPartType = EDismemberPartType::Part;

	// 可修改参数的材质实例指针 【新方案，使用爆炸受击、断肢、破甲】
	UPROPERTY(BlueprintReadWrite, Category = "HitReaction|Runtime")
	TMap<FString, TObjectPtr<UMaterialInstanceDynamic>> MaterialMaskMap;

	// 关联的HitReactionComponent（用于尸体管理器关联主体尸体）
	UPROPERTY()
	TWeakObjectPtr<UHitReactionComponent> AssociatedHitReactionComponent = nullptr;

protected:
	// 缓存受击冲量
	UPROPERTY()
	FVector CacheHitImpulse = FVector::ZeroVector;
	
	// 缓存向上角度（度），用于调试显示
	float CacheUpwardAngle = -1.0f;
	
	// 缓存击中的骨骼
	UPROPERTY()
	FName CacheHitBoneName = NAME_None;

	// 启用物理模拟并施加冲量
	UFUNCTION()
	void EnablePhys();

	// 启用冲量
	UFUNCTION()
	void EnableImpulse();

	// 延迟一帧执行冲量（由Tick调用）
	UFUNCTION()
	void ApplyDelayedImpulse(FVector Impulse, FName BoneName, float UpwardAngle = -1.0f);

	// 启用物理模拟并施加冲量
	UFUNCTION()
	void EnableMainBodyPhys();

	// 缓存的贴花信息（用于重新生成）
	UPROPERTY()
	TArray<FDismemberPartDecalInfo> CacheDecalInfos;

	// 缓存的Niagara特效信息（用于重新生成）
	UPROPERTY()
	TArray<FDismemberPartNiagaraInfo> CacheNiagaraInfos;

	// 保存生成的贴花组件引用（用于在溶解时停止）
	UPROPERTY()
	TArray<TObjectPtr<UDecalComponent>> GeneratedDecalComponents;

	// 保存生成的Niagara组件引用（用于在溶解时停止）
	UPROPERTY()
	TArray<TObjectPtr<UNiagaraComponent>> GeneratedNiagaraComponents;

	// 收集并保存贴花和Niagara特效的信息（用于后续重新生成）
	void CollectDecalAndNiagaraInfo(USkeletalMeshComponent* ParentMesh);

	void AttachDecalAndNiagara();

	// 停止所有特效（在溶解开始时调用）
	void StopAllEffects();

	// 当主体的溶解效果启动时调用（通过委托回调）
	// 注意：只有订阅了主体 DeathRagdollRuntimeInfo 的 OnDissolveEffectStarted 才会触发此回调
	UFUNCTION()
	void OnMainBodyDissolveEffectStarted();

	// 当自己的溶解效果启动时调用（用于主体替身）
	UFUNCTION()
	void OnSelfDissolveEffectStarted();

	// 清理资源（定时器和溶解效果），供 EndPlay 和 DestroySelf 调用
	void CleanupResources();
};
