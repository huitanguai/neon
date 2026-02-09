// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "ActorPooling/NeonActorPoolInterface.h"
#include "Components/ActorComponent.h"
#include "Base/Hit/NeonHitCommon.h"
#include "Animation/AnimMontage.h"
#include "Character/NeonDamageHandlerInterface.h"
#include "Character/NeonCharacterDefines.h"
#include "Character/CharacterCompHookInterface.h"
#include "HitReactionComponent.generated.h"

#pragma region ForwardDeclaration
class USkeletalMeshComponent;
class UAnimMontage;
class ANeonCharacterBase;
class UNeonAICorpseManagerSubsystem;
class ANeonDismemberPart;

#pragma endregion

#pragma region StructDefine
// 受击值相关记录
struct FHitValRecord
{
	// 受击伤害值
	float HitVal = 0.0f;

	// 受击时间戳
	double Timestamp = 0.0f;

	FHitValRecord(float InHitVal, double InTimestamp)
	{
		HitVal = InHitVal;
		Timestamp = InTimestamp;
	}
};

// 受击等级相关记录
USTRUCT(BlueprintType)
struct FHitLevelRecord
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FString HitLevel;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 HitFeedbackIndex;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FGameplayTagContainer BehaviorTagContainer;

	// 受击等级比较函数
	// AHitLevel>BHitLevel,  return true
	// AHitLevel<=BHitLevel, return false
	static bool CompareByHitLevel(const FString& AHitLevel, const FString& BHitLevel)
	{
		TArray<FString> AParts;
		AHitLevel.ParseIntoArray(AParts, TEXT("-"), true);
		TArray<FString> BParts;
		BHitLevel.ParseIntoArray(BParts, TEXT("-"), true);
		for (int32 i = 0; i < FMath::Max(AParts.Num(), BParts.Num()); ++i)
		{
			int32 AValue = (i < AParts.Num()) ? FCString::Atoi(*AParts[i]) : 0; // 没有更多部分, 视为0 
			int32 BValue = (i < BParts.Num()) ? FCString::Atoi(*BParts[i]) : 0;
			if (AValue != BValue)
			{
				return AValue > BValue; //降序 
			}
		}
		return false;
	}

	// 定义比较函数
	static bool CompareByHitRecord(const FHitLevelRecord& AParam, const FHitLevelRecord& BParam)
	{
		return CompareByHitLevel(AParam.HitLevel, BParam.HitLevel); // 如果完全相等，返回 false
	}

	// FindByKey/IndexOfByKey 便于在TArray查找
	//inline bool operator==(const FString& InHitLevel) const
	//{
	//	return !InHitLevel.IsEmpty() && InHitLevel == HitLevel;
	//}
};

// 正在播放的受击等级动画记录
USTRUCT(Blueprintable)
struct FHitAnimRecord
{
	GENERATED_BODY()

	// 记录受击动画等级
	//UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HitAnimRecord")
	FString HitAnimLevelName;

	// 记录开始播放动画的起始时间
	//UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HitAnimRecord")
	float HitAnimStartTime = 0.f;

	// 记录播放动画的时长
	//UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HitAnimRecord")
	float HitAnimLength = 2.f;

	// 记录所属受击等级动画的索引
	//UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HitAnimRecord")
	int32 HitFeedbackIndex = -1;

	// 记录HitReactionAnims中的骨骼索引
	//UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HitAnimRecord")
	int32 ReactionAnimBoneIndex = -1;

	
	// 记录HitReactionAnim的方向
	//UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HitAnimRecord")
	EHitAnimDirection HitAnimDirection = EHitAnimDirection::Default;

	// 记录HitReactionAnim的方向
	//UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HitAnimRecord")
	int32 RandomHitAnimIndex = -1;

	int32 CurrentHitAnimPack = -1;

	// CHT full playback info (valid when using CHT system)
	FHitAnimPlaybackParams HitAnimPlaybackInfo;
	
	// CHT selected montage (valid when using CHT system)
	UPROPERTY()
	TObjectPtr<UAnimMontage> CHTSelectedMontage = nullptr;

	/**CHT result index for network replication
	Server stores this after CHT evaluation, client uses it to get result directly*/ 
	int32 CHTResultIndex = 0;

	TMap<int32, int32> CacheHitAnimPacks;

	void Update(float CurrentWorldTime) {
		if(!HitAnimLevelName.IsEmpty() && CurrentWorldTime - HitAnimStartTime > HitAnimLength)
			HitAnimLevelName.Empty();
	}

	void Clear() {
		HitAnimLevelName.Empty();
		HitAnimStartTime = 0.f;
		HitAnimLength = 2.f;
		HitFeedbackIndex = -1;
		ReactionAnimBoneIndex = -1;
		HitAnimDirection = EHitAnimDirection::Default;
		RandomHitAnimIndex = -1;
		CurrentHitAnimPack = -1;
		CacheHitAnimPacks.Empty(0);
		HitAnimPlaybackInfo = FHitAnimPlaybackParams();
		CHTSelectedMontage = nullptr;
		CHTResultIndex = 0;
	}
};

// 辅助排序结构体
USTRUCT(BlueprintType)
struct FBodyPartDistanceInfo
{// 部位中满足要求的骨骼信息
	GENERATED_BODY()

	FBodyPartDistanceInfo()
	{
		DistanceSqr = 0.f;
		OriginalIndex = -1;
		SocketName = FName("None");
		SocketPosition = FVector::ZeroVector;
	}

	FBodyPartDistanceInfo(const FBodyPartDistanceInfo& InBodyPartDistanceInfo)
	{
		DistanceSqr = InBodyPartDistanceInfo.DistanceSqr;
		OriginalIndex = InBodyPartDistanceInfo.OriginalIndex;
		SocketName = InBodyPartDistanceInfo.SocketName;
		SocketPosition = InBodyPartDistanceInfo.SocketPosition;
	}

	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	float DistanceSqr = 0.f;

	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	int32 OriginalIndex = -1;

	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	FName SocketName;

	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	FVector SocketPosition;

public:
	bool IsValid()
	{
		return OriginalIndex >= 0;
	}
};

// 死亡信息的网络包体，fix bug 兜底逻辑，后续重构后会去掉
USTRUCT(Blueprintable)
struct FRepDeadInfo
{
	GENERATED_BODY()

	// 是否已经死亡
	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	bool IsDead = false;

	// 服务器判定其死亡时对应的时间戳
	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	float ServerTime = 0.0f;
};

// HitReactionComponent Tick状态管理结构（用于替代定时器）
USTRUCT(BlueprintType)
struct FHitReactionTickState
{
	GENERATED_BODY()

	// 销毁延迟相关
	float DestroyDelayStartTime = -1.0f;  // 延迟销毁的开始时间，-1 表示未设置
	float DestroyDelayDuration = 0.0f;     // 延迟销毁的持续时间

	// 重置所有状态
	void Reset();

	// ========== 销毁延迟相关方法 ==========
	// 设置销毁延迟
	void SetDestroyDelay(float CurrentTime, float Duration);

	// 清理销毁延迟状态
	void ClearDestroyDelay();

	// 检查销毁延迟是否已设置
	bool IsDestroyDelaySet() const;
};
#pragma endregion

#pragma region CommonDelegate
// 受击动画播放事件
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FHitAnimPlayedEvent, const FHitAnimPlayedInfo&, HitAnimPlayedInfo);

// 肢体破坏事件
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FBodyPartDismemberEvent, const FName&, BoneName, const FGameplayTag&, BodyPartDismemberTag);

// Server端伤害计算完成事件
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FNeonPostHitEvent, const FNeonDamageContext&, DamageContext, const FNeonDamageResult&, DamageResult);

// 怪物死亡事件
DECLARE_DYNAMIC_MULTICAST_DELEGATE_FourParams(FNeonHitDeathEvent, AActor*, OwningActor, AActor*, Instigator, const FVector&, AttackImpulse, const FName&, HitBoneName);

// 怪物进入Ragdoll事件
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FEnterRagdollEvent);

// 全端事件，用于别的组件监听，受击事件消息
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnDamageEventReceived, const FRepDamageInfo&, DamageInfo);

// 单个部位的血量耗尽
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnBodyPartHealthDepleted, const FName&, BodyPartName);

//部位破坏状态改变
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnPartDestroyStateChange, const FName&, BodyPartName, bool, State);

// 单个部位的血量变化
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnBodyPartHealthChanged, const FName&, BodyPartName, float, OldValue, float, NewValue);

#pragma endregion

/*
	部位数据变化流程：DS端处理伤害，修改BodyPartRuntimeInfos，然后更新BodyPartNetInfoList
	客户端收到BodyPartNetInfoList同步后，更新BodyPartRuntimeInfos数据，只更新状态，不做表现
	客户端如果收到伤害处理的RPC回调，也会更新BodyPartRuntimeInfos数据，既更新状态也处理表现
*/

// 伤害--受击组件
UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class NEONGAME_API UHitReactionComponent : public UActorComponent, public INeonObjectPoolInterface, public ICharacterCompHookInterface
{
	GENERATED_BODY()

#pragma region CompDefault
public:	
	// Sets default values for this component's properties
	UHitReactionComponent();

protected:
	// Called when the game starts
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
public:	
	// Called every frame
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
#pragma endregion

// 此区域放置一些外部模块需要用到的接口
#pragma region PublicFunction
	// 设置受击数据
	void SetHitReactionData(UHitReactionDataAsset* InHitReactionData)
	{
		HitReactionData = InHitReactionData;
	}

	// 获取受击数据
	UFUNCTION(BlueprintCallable, Category = "HitReaction")
	UHitReactionDataAsset* GetHitReactionData() const
	{
		return HitReactionData;
	}

	// 获取生成的替身对象（仅在替身方案中使用）
	UFUNCTION(BlueprintCallable, Category = "HitReaction")
	ANeonDismemberPart* GetSpawnedDoppelgangerPart() const
	{
		return SpawnedDoppelgangerPart.IsValid() ? SpawnedDoppelgangerPart.Get() : nullptr;
	}

	// 重置并重新初始化受击数据（支持运行时安全切换配置）
	void ResetHitReactionData(UHitReactionDataAsset* InHitReactionData = nullptr);

	// 获取最大的护甲等级 【以全身护甲等级最高的部位为主】
	UFUNCTION(BlueprintCallable, Category = "HitReaction")
	int GetMaxArmorLevel() 
	{
		return MaxBodyArmolLevel;
	}	
	
	// 获取当前部位信息
	UFUNCTION(BlueprintCallable, Category = "HitReaction")
	TArray<FBodyPartRuntimeInfo> GetBodyPartRuntimeInfos() const
	{
		return BodyPartRuntimeInfos;
	}
	
	// 获取缓存的断肢和部位破坏(隐藏)的骨骼
	UFUNCTION(BlueprintCallable, Category = "HitReaction")
	const TArray<FName>& GetCacheBrokenBones() const
	{
		return CacheBrokenBones;
	}

	// 是否可以反弹子弹
	UFUNCTION(BlueprintCallable, Category = "HitReaction")
	bool IsBodyPartCanBePenetrate(int32 HitLevel, const FName& BoneName);

	// 是否是弱点部位
	UFUNCTION(BlueprintCallable, Category = "HitReaction")
	bool IsWeakPoint(const FName& BoneName);

	// 是否是弱点部位
	UFUNCTION(BlueprintCallable, Category = "HitReaction")
	bool IsWeakPointByPartRuntimeInfo(const FBodyPartRuntimeInfo& BodyPartRuntimeInfo);
	
	//获取相关联的骨骼 【组合部位是组合的多个骨骼】
	UFUNCTION(BlueprintCallable, Category = "HitReaction")
	TArray<FName> GetAssociatedSocketNamesByPartInfo(const FBodyPartRuntimeInfo& BodyPartRuntimeInfo);
	
	// 是否是可破坏隐藏或者断肢部位
	UFUNCTION(BlueprintCallable, Category = "HitReaction")
	bool IsDismemberOrDestructiblePart(const FName& BoneName);

	UFUNCTION(BlueprintCallable, Category = "HitReaction")
	float GetLevelModifierHealthMultiplier();
	
	// 给某个部位加血，返回加完血后的血量结果，参数是Bodypart Name【如果该部位并未正常配置，则返回0】
	UFUNCTION(BlueprintCallable, Category = "HitReaction")
	int BodyPartHeal(const FName& BodyPartName, float HealAmount);

	// 设置某个部位护甲等级 【如果传入的护甲等级<0，则使用配置中全局默认的护甲等级】
	UFUNCTION(BlueprintCallable, Category = "HitReaction")
	void SetBodyPartArmolLevel(const FName& BodyPartName, int NewArmolLevel);

	// 获取某个部位的最大血量，【如果该部位并未正常配置，则返回0】
	UFUNCTION(BlueprintCallable, Category = "HitReaction")
	int GetMaxBodyPartHealth(const FName& BodyPartName);

	// 获取某个部位的当前血量，【如果该部位并未正常配置，则返回0】
	UFUNCTION(BlueprintCallable, Category = "HitReaction")
	int GetCurrentBodyPartHealth(const FName& BodyPartName);
#pragma endregion

// 此区域放置一些外部模块用到的委托事件
#pragma region PublicEvent
public:
// 受击动画播放事件
	UPROPERTY(BlueprintAssignable)
	FHitAnimPlayedEvent OnHitAnimPlayed;

	// 肢体部位断裂事件
	UPROPERTY(BlueprintAssignable)
	FBodyPartDismemberEvent OnBodyPartDismember;

	// 受击完成事件【目前只在服务器端执行】
	UPROPERTY(BlueprintAssignable)
	FNeonPostHitEvent PostHitEvent;

	// 全端事件 瞬时受击事件
	UPROPERTY(BlueprintAssignable)
	FOnDamageEventReceived OnDamageEventReceived;

	// 某个部位血量耗尽事件
	UPROPERTY(BlueprintAssignable)
	FOnBodyPartHealthDepleted OnBodyPartHealthDepleted;

	// 某个部位的破坏状态变化
	UPROPERTY(BlueprintAssignable)
	FOnPartDestroyStateChange OnPartDestroyStateChangeDelegate;

	// 某个部位的血量变化
	UPROPERTY(BlueprintAssignable)
	FOnBodyPartHealthChanged OnBodyPartHealthChanged;

protected:
	// 进回收池时清掉相关事件
	void ResetPublicEvent();

#pragma endregion

// 此区域存放一些关键数据
#pragma region KeyData
protected:
	// 获取主Mesh
	UFUNCTION(BlueprintCallable, Category = "HitReaction")
	USkeletalMeshComponent* GetMainMeshComponent() 
	{ 
		return RootMeshComponent;
	}
	// 获取Mesh资源
	UFUNCTION(BlueprintCallable, Category = "HitReaction")
	USkeletalMesh* GetMainMeshAsset() 
	{
		return SkeletalMesh;
	}

	// 初始化关键缓存数据
	virtual bool InitKeyCacheData();
protected:
	// 关联的HitReactionData
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "HitReaction")
	TObjectPtr<UHitReactionDataAsset> HitReactionData = nullptr;
	
	// 角色类型
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "HitReaction")
	ERoleType RoleType = ERoleType::Default;

	// 缓存Owner
	UPROPERTY(Transient)
	TObjectPtr<ANeonCharacterBase> NeonCharacterOwner = nullptr;

	// 缓存Owner的位置，避免日志里面频繁获取名字
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "HitReaction")
	FString CharacterOwnerName;

	// 主Mesh组件，分块组装的模式后续再优化
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "HitReaction")
	TObjectPtr<USkeletalMeshComponent> RootMeshComponent = nullptr;

	// 主Mesh资源，分块组装的模式后续再优化
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "HitReaction")
	TObjectPtr<USkeletalMesh> SkeletalMesh = nullptr;

	// Mesh的默认配置
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "HitReaction")
	FName MeshDefaultCollisionProfileName = NAME_None;

	FTransform CachedMeshRelativeTransform;

	ECollisionEnabled::Type CachedMeshCollisionEnabled = ECollisionEnabled::NoCollision;

	// 是否是第一次生成，用来区分首次生成和从回收池重复生成，两者的初始化逻辑有少量区分
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "HitReaction|Runtime")
	bool IsFirstCreate = true;
#pragma endregion

// 此区域存放组件内部一些公共处理函数
#pragma region InnerCommonFunction
// 是否可以射线检测到目标骨骼
protected:
	UFUNCTION(BlueprintCallable, Category = "HitReaction")
	bool IsBoneTraceable(const FNeonDamageContext& DamageContext, const FBodyPartRuntimeInfo& BodyPartRuntimeInfo);

	// 根据输入的骨骼名获取对应的部位运行时信息
	FBodyPartRuntimeInfo* GetBodyPartRuntimeInfo(const FName& SocketName);

	// 根据输入的骨骼名获取对应的部位运行时信息
	UFUNCTION(BlueprintCallable, Category = "HitReaction")
	FBodyPartRuntimeInfo GetBodyPartRuntimeInfoBySocketName(const FName& SocketName);
	
	// 是否是可在范围伤害中计算的部位类型
	bool IsPartInDamageType(const FBodyPartRuntimeInfo& BodyPartRuntimeInfo, const FDamageTypeWithReaction* DamageTypeWithReaction);

	// 计算最终的叠加伤害因子【不包含单独部位的增伤】
	float CalculateDamageMultiplier(const FNeonDamageContext& DamageContext, const FDamageTypeWithReaction* DamageTypeWithReaction);

	// 部位是否在范围内【排除骨骼隐藏的情况】,输出满足要求的骨骼相关信息
	bool IsPartInDamageDis(const FBodyPartRuntimeInfo& BodyPartRuntimeInfo, const FVector& OriginPosition, float DamageDis, FBodyPartDistanceInfo& OutBodyPartDistanceInfo);
#pragma endregion

// 此区域存放一些全局初始化相关内容
#pragma region Init
protected:
	// 受击组件是否已经初始化完成
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "HitReaction|Runtime")
	bool IsInitialized = false;
#if HIT_WITH_NEW_PLAN == 0
	// 初始化HitComp
	virtual void InitNeonHitComp();
#endif
	// 新的统一初始化入口
	virtual void Initialize();
#pragma endregion

// 此区域存放伤害计算相关内容
#pragma region Damage
public:
	// 伤害计算相关，统一伤害接口
	UFUNCTION(BlueprintCallable, Category = "HitReaction")
	virtual FNeonDamageResult ReceiveDamage(const FNeonDamageContext& DamageContext);
protected:
	// 部位伤害情况进行计算
	// DamageContext: 伤害上下文信息
	// OutBodypartDamageResults：返回缓存的单独部位伤害信息，主要是对于多个部位伤害会用到
	FBodypartDamageResult BodyPartDamageImpl(float RemainingHP, const FDamageTypeWithReaction* DamageTypeWithReaction, const FNeonDamageContext& DamageContext, float DamageMultiplier, FRepDamageInfo& OutRepDamageInfo, TArray<FBodypartDamageResult>& OutBodypartDamageResults);

	// 针对特定骨骼的部位伤害情况计算
	// DamageContext: 伤害上下文信息
	// bDamageTransferToOwner：是否传递部位伤害给本体
	// SocketName: 对应部位的骨骼名
	// HitDirection: 受击方向
	// OutRepDamageInfo：输出需同步的伤害信息
	FBodypartDamageResult BodyPartDamageImpl(float RemainingHP, const FDamageTypeWithReaction* DamageTypeWithReaction, const FNeonDamageContext& DamageContext, const FName& SocketName, const FVector& HitDirection, float DamageMultiplier, FRepDamageInfo& OutRepDamageInfo);

	// 整体伤害
	FNeonDamageResult OverallDamageImpl(float RemainingHP, const FDamageTypeWithReaction* DamageTypeWithReaction, const FNeonDamageContext& DamageContext, float DamageMultiplier, FRepDamageInfo& OutRepDamageInfo);

	// 默认无伤害配置时执行的整体伤害
	FNeonDamageResult OverallDamageWithoutReactionData(float RemainingHP, const FDamageTypeWithReaction* DamageTypeWithReaction, const FNeonDamageContext& DamageContext, float DamageMultiplier, FRepDamageInfo& OutRepDamageInfo);

	// 获取阵营伤害系数
	float GetTeamDamageMultiplier(const UObject* CauserObject, const UObject* HitObject, float OverrideTeamDamageMultiplier, int32 OverrideTeamId) const;
	// 广播伤害事件，在对应的服务器和客户端做相应表现
	UFUNCTION(NetMulticast, Reliable)
	void MulticastDamageEvent(FRepDamageInfo RepDamageInfo);

#pragma endregion

// 此区域存放网络同步相关内容
#pragma region Network
public:
	// 处理
	void PreReplicatedRemove(const TArrayView<int32> RemovedIndices, int32 FinalSize);
	void PostReplicatedAdd(const TArrayView<int32> AddedIndices, int32 FinalSize);
	void PostReplicatedChange(const TArrayView<int32> ChangedIndices, int32 FinalSize);
protected:
	virtual void GetLifetimeReplicatedProps(TArray< FLifetimeProperty >& OutLifetimeProps) const;

	//更新部位网络数据
	UFUNCTION(BlueprintCallable, Category = "HitReaction")
	void UpdateBodyPartNetInfo(const FBodyPartRuntimeInfo& BodyPartRuntimeInfo, bool MarkDirty);

	// 从网络数据更新部位运行时数据
	void UpdateBodyPartRuntimeInfoFromNet(const FBodyPartNetInfoEntry& BodyPartNetInfoEntry, FBodyPartRuntimeInfo& BodyPartRuntimeInfo);

	UFUNCTION()
	void OnRep_MainPartNetInfo();

	// 存储主体相关网络同步信息数据
	UPROPERTY(ReplicatedUsing = OnRep_MainPartNetInfo)
	FMainPartNetInfo MainPartNetInfo;

	// 存储部位相关网络同步信息数据
	UPROPERTY(Replicated)
	FBodyPartNetInfoList BodyPartNetInfoList;
#pragma endregion

// 此区域存放运行时相关关键数据
#pragma region Runtime
protected:
	// 运行时的部位状态信息
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "HitReaction|Runtime")
	TArray<FBodyPartRuntimeInfo> BodyPartRuntimeInfos;
	
	// 运行时的主体状态信息
	//UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "HitReaction|Runtime")
	//FMainPartRuntimeInfo MainPartRuntimeInfo;

	// 缓存SocketName和对应的RuntimeInfo Index，便于快速定位到
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "HitReaction|Runtime")
	TMap<FName, int32> CacheSocketNameIndexs;

	// 是否包含主体标记部位 【如果有主体部位，则计算部位伤害时，只有命中主体部位才会对总血量造成影响；如果没有主体部位，则每个部位命中的时候都会对总血量造成影响】
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "HitReaction|Runtime")
	bool bHasMainMarkedRegion = false;

	// 当前怪的最大护甲等级【以最大等级的部位为主】
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "HitReaction|Runtime")
	int MaxBodyArmolLevel = 0;

	// 可修改参数的材质实例指针 【新方案，使用爆炸受击、断肢、破甲】
	UPROPERTY(BlueprintReadWrite, Category = "HitReaction|Runtime")
	TMap<FString, TObjectPtr<UMaterialInstanceDynamic>> MaterialMaskMap;
protected:
	// 设置该部位包含哪些部位类型
	void FillBodyPartType(const FBodyPartHitInfo& BodyPartHitInfo, FBodyPartRuntimeInfo& OutBodyPartRuntimeInfo);

	// 初始化材质MaterialMaskMap
	void InitMaterialMaskMap();

	// 初始化一些运行时关键数据和网络数据
	bool InitRuntimeInfoData();
#pragma endregion

// 此区域存放一般受击相关处理
#pragma region NormalHit
public:
	// 处理受击时音效
	void ApplyHitSoundEffect(float CurrentHealthPercent, float CurrentTime, AActor* Owner);

	// 根据骨骼名和受击配置设置Morph对象
	void SetMorphTargetFromBoneName(const FName& TargetBoneName);
protected:
	// 初始化爆炸受击反馈参数
	void InitExplosiveFeedbackRuntimeInfo(USkeletalMeshComponent* MeshComp, const FExplosiveDamageFeedback& ExplosiveDamageFeedback);

	// 应用普通伤害效果
	void ApplyBodyPartNormallyHit(const FRepDamageInfo& RepDamageInfo, const TArray<int32>& TmpHitBones);

	// 应用爆炸物受击反馈效果
	void ApplyExplosiveDamageFeedback(int AttackLevel, const TArray<FName>& HitBoneNames);

	// 初始化一般受击相关数据
	bool InitNormalHitData();

protected:
	// 存放受击音效相关运行时信息
	UPROPERTY(BlueprintReadWrite, Category = "Sound")
	FHitSoundEffectRuntimeInfo HitSoundEffectRuntimeInfo;

	// 存放爆炸受击反馈相关运行时信息
	UPROPERTY(BlueprintReadWrite, Category = "ExplosiveFeedback")
	FExplosiveFeedbackRuntimeInfo ExplosiveFeedbackRuntimeInfo;
#pragma endregion

// 此区域存放冲量反馈相关逻辑，因为策划觉得表现效果不够理想，默认未启用
#pragma region ImpulseFeedback
protected:
	// 应用冲量表现 [之前旧功能，现在暂时未启用]
	void ApplyImpulseFeedback(float HitImpulse, const FVector& HitDirection, const FName& ImpactBoneName = NAME_None);

	// 初始化冲量数据
	bool InitImpulseFeedbackData();
protected:
	// 全局冲量反馈参数对应的Index索引->HitReactionData
	int32 GlobalImpulseFeedbackInfoIndex = -1;

#pragma endregion

// 此区域存放受击动画反馈相关信息
#pragma region HitFeedback
protected:
	// 受击等级按排序记录
	TArray<FHitLevelRecord> HitLevelRecords;

	// 受击事件列表
	TArray<FHitValRecord> HitValRecords;

	// 受击反馈记录 记录不同受击等级的触发历史 key:val = HitLevel:HitTimestamp
	TMap<FString, double> HitFeedbackHistory;

	// 最近一次受击事件的时间戳
	double LastHitTime = 0.0f;

	// 滑动窗口最大值
	float MaxHitWindowTime = 0.0f;

	// 记录当前正在播放的受击等级动画信息
	FHitAnimRecord CurrentHitAnimRecord;

	// 动画播放结束委托
	FOnMontageEnded MontageEndedDelegate;

protected:
	// 初始化受击动画反馈相关数据
	bool InitHitFeedbackData();

	// 进回收池时清掉相关事件绑定
	void ResetHitFeedbackData();

	// 收集怪物受击事件
	bool CalculateHitAnimEvent(const FDamageTypeWithReaction* DamageTypeWithReaction, float InHitVal, const FName& HitBoneName, const FVector& HitDirection);

	// 触发对应的受击等级动画
	bool TriggerHitAnimEvent(float CurrentTime, const FString& SpecifyHitLevel, const FName& HitBoneName, const FVector& HitDirection, bool UseHitCumulative = false, float InHitVal = 0.f);

	// 触发对应的受击等级动画，具体实现
	bool TriggerHitAnimEventInner(float CurrentTime, int32 HitFeedbackIndex, const FName& HitBoneName, const FVector& HitDirection, bool UseHitCumulative = false, float InHitVal = 0.f);

	// 清除过期的受击事件
	void ClearExpiredHitEvent(float CurrentTime, float MaxTime);

	// 计算指定时间窗口内的受击累计值, 冷却区间内的值不统计
	float CalcCumulativeVal(float CurrentTime, float TimeWindow, float CDTime, double LastFeedbackTime);

	// 计算衰减值,默认步长为0.5s
	float CalcDecayValue(float CurrentTime, const FRichCurve* RichCurve, float StepSize = 0.5);

	// 计算受击方向,获取对应方向的受击动画. 匹配规则:
	// 1.先查找指定肢体是否有对应方向的受击动画,若无则尝试使用该肢体的默认动画
	// 2.肢体受击动画均未匹配时,选择该怪物的默认受击动画,
	// 3.顺序: "肢体方向>肢体默认>整体方向>整体默认"
	bool CalculateDireReactionAnim(const FVector& HitDirection, const FName& HitBoneName, const FHitFeedbackInfo& HitFeedbackInfo, float Threshold = 0.2f);
	
	// 应用受击反馈效果
	void ApplyHitFeedback(const FRepDamageInfo& RepDamageInfo);
public:
	// CHT相关辅助函数
	EHitAnimDirection CalculateHitDirectionEnum(const FVector& HitDirection, float Threshold = 0.2f);
#pragma endregion

// 此区域存放断肢相关的处理内容
#pragma region BoneDismember
public:
	// 从动画通知里面隐藏骨骼，未做同步处理
	void HideBoneFromAnimNotify(const FName& HideBoneName, const TArray<FMaterialMaskConfigInfo>& MaterialMaskConfigInfos);

	// 从动画通知里面恢复某个骨骼的隐藏，未做同步处理
	void UnHideBoneFromAnimNotify(const FName& HideBoneName);

protected:
	// 存储已经断的肢体名(包括部位破坏时的隐藏骨骼)
	UPROPERTY(VisibleDefaultsOnly, BlueprintReadOnly, Category = "HitReaction|Runtime")
	TArray<FName> CacheBrokenBones;

	// 存储这一次触发伤害时造成的断肢骨骼【部位名，对应的断肢Tag】【后续改为只在服务器端需要】
	TMap<FName, FGameplayTag> CacheDismemberBonesEveryDamage;

protected:
	// 初始化断肢相关数据
	bool InitBoneDismemberData();

	// 重置断肢数据
	void ResetBoneDismemberData();

	// 应用断肢效果
	void ApplyBodyPartDismembered(const FRepDamageInfo& RepDamageInfo, const TArray<int32>& TmpDismemberedBones);

	// 处理断肢后造成的伤害，比如多个断肢组合状态下，会导致AI直接死亡
	void HandleLimbDismembermentDamage(float RemainingHP, FNeonDamageResult& DamageResult);
#pragma endregion

// 此区域处理部位破坏相关逻辑，包括普通的部位隐藏以及破甲
#pragma region BoneDestory
protected:
	// 存储这一次触发伤害时造成的破坏部位【部位名，对应的部位破坏Tag】【后续改为只在服务器端需要】
	TMap<FName, FGameplayTag> CacheDestoriedBodyPartEveryDamage;
protected:
	// 初始化部位破坏相关数据
	bool InitBoneDestoryData();

	// 重置相关部位破坏数据
	void ResetBoneDestoryData();

	// 应用部位破坏的效果
	void ApplyBodyPartDestoried(const FRepDamageInfo& RepDamageInfo, const TArray<int32>& TmpDestorieBones);

	// 处理部位破坏后造成的伤害，比如多个部位破坏组合状态下，会导致AI直接死亡
	void HandleBodyPartDestoriedDamage(float RemainingHP, FNeonDamageResult& DamageResult);
#pragma endregion

// 此区域处理特殊死亡相关逻辑
#pragma region SpecialDeath
protected:
	// 初始化特殊死亡流程相关数据
	bool InitSpecialDeathData();

// 阻止死亡流程表现 仅处理数据
	void BlockDeathAppearance();
	
// 应用特殊死亡特效
	void ApplySpecialDeathEffect(EHitReactionEffectType InSpecialDeathEffectType = EHitReactionEffectType::DeathExplode);
protected:
	// 避免重复执行
	bool SpecialDeathEffectExecuted = false;
#pragma endregion

// 此区域处理一些死亡相关内容
#pragma region Death
public:
	// 处理死亡动画里面的通知事件
	void HandleDeathAnimNotify();

	// 获取 DeathRagdollRuntimeInfo（供外部使用，如 ANeonDismemberPart）
	UFUNCTION(BlueprintPure, Category = "HitReaction")
	UDeathRagdollRuntimeInfo* GetDeathRagdollRuntimeInfo() const { return DeathRagdollRuntimeInfo; }

	// 完成溶解效果（清理资源，供外部调用，如 OnDeathFinished）
	UFUNCTION(BlueprintCallable, Category = "HitReaction")
	void FinishDissolveEffect();

	// 设置死亡倒计时覆盖值（供外部/脚本调用，内部在 CalculateDeathCountdownDuration 中统一生效）
	void SetDeathCountdownDurationOverride(float NewDuration, bool bFullOverride);

protected:
	// 初始化死亡流程相关数据
	bool InitDeathData();

	// Reset死亡流程[进回收池时调用]
	void ResetDeathData();

	UFUNCTION()
	void OnRep_ReplicatedDeadInfo();

	// 处理死亡逻辑
	void ApplyDeathReaction(const FGameplayTag& GameplayTag = FGameplayTag::EmptyTag, AActor* DamageInstigator = nullptr, 
					const FVector& HitDirection = FVector::ZeroVector, float HitImpulse = 0.0f, const FName& HitBoneName = FName("None"));

	void SpawnDoppelgangerDeath();

	void ApplyMainBodyDeath();

	// 计算死亡倒计时时长（考虑溶解配置）
	float CalculateDeathCountdownDuration(const FDeathRagdollInfo& DeathRagdollInfo) const;

	// 销毁自身
	UFUNCTION()
	void KillSelf();
protected:
	UPROPERTY(Transient, ReplicatedUsing = OnRep_ReplicatedDeadInfo)
	FRepDeadInfo ReplicatedDeadInfo;

	// 死亡事件
	//UPROPERTY(BlueprintAssignable)
	//FNeonHitDeathEvent HitDeathEvent;

	// 死亡动画播放结束委托
	FOnMontageEnded DeathMontageEndedDelegate;

	// Blendout委托
	FOnMontageBlendingOutStarted DeathMontageBlendingOutDelegate;

	//UPROPERTY(BlueprintAssignable, Category = "HitReaction")
	//FEnterRagdollEvent EnterRagdollEvent;

	//UPROPERTY(BlueprintAssignable, Category = "HitReaction")
	//FEnterRagdollEvent ExitRagdollEvent;

	// 避免重复执行
	bool ApplyDeathExecuted = false;

	// Tick状态管理（用于替代定时器）
	UPROPERTY()
	FHitReactionTickState TickState;

	// 缓存Ragdoll需要的中间状态信息
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "HitReaction|Runtime")
	TObjectPtr<UDeathRagdollRuntimeInfo> DeathRagdollRuntimeInfo;

	// 替身对象弱引用（仅在替身方案中使用，使用弱引用防止内存泄漏）
	UPROPERTY()
	TWeakObjectPtr<ANeonDismemberPart> SpawnedDoppelgangerPart = nullptr;
#pragma endregion

// 此区域处理回收池相关逻辑
#pragma region [Actor Pool]
public:
	virtual void PrepareForGame(const ENeonPoolingRequestType PoolingRequestType) override;
	virtual void PrepareForPooling(const ENeonPoolingRequestType PoolingRequestType) override;
protected:
	// 进/出池共享的运行时状态清理
	void ResetHitRuntimeStateForPooling();

	void AfterInitBodyPartRuntimeInfo();
#pragma endregion 

// 此区域处理一些相机相关依赖逻辑
#pragma region Camera
protected:
	// 应用受击对应的相机后处理效果
	void ApplyCameraPostProcess(const FRepDamageInfo& RepDamageInfo);
#pragma endregion 

#pragma region CharacterCompHook
	virtual void OnCharacterRespawn() override;
#pragma endregion
};
