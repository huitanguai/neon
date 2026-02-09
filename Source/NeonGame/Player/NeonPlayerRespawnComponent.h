#pragma once

#include "CoreMinimal.h"
#include "Components/ControllerComponent.h"
#include "Player/NeonHeroSkillDefine.h"
#include "Messages/LyraVerbMessage.h"
#include "NeonPlayerRespawnComponent.generated.h"


class UAkAudioEvent;
struct FDsItemExportData;
class UNeonProjectileBarComponent;
struct FLyraVerbMessage;
class APlayerController;
class ULyraInventoryItemDefinition;
class ULyraInventoryManagerComponent;
class ULyraQuickBarComponent;
class UNeonSkillBarComponent;
class UNeonBackpackComponent;
class UNeonGameplayGlobalGameSetting;
class UNeonPlayerItemConfigData;
class ANeonAIVolume_BossArea;

// 技能配置参数
USTRUCT(BlueprintType)
struct FNeonRespawnSkill
{
	GENERATED_BODY()
	
	/** 替换技能 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Replaceable")
	int32 ReplaceableSkillID = INDEX_NONE;

	/** 核心技能 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Core")
	int32 CoreSkillID = INDEX_NONE;

	/** 大招技能 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ultimate")
	int32 UltimateSkillID = INDEX_NONE;

	/** 被动技能ID列表 若干个*/
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Passive")
	TArray<int32> PassiveSkillIDs;

public:
	void ResetRecord()
	{
		ReplaceableSkillID = INDEX_NONE;
		CoreSkillID = INDEX_NONE;
		UltimateSkillID = INDEX_NONE;
		PassiveSkillIDs.Empty();
	}
};

// 死亡原因
UENUM(BlueprintType)
enum class EDeathReason : uint8
{
	None = 0			UMETA(DisplayName="无"),
	Boundary = 1		UMETA(DisplayName="超出边界死亡"),
	WaterBoundary = 2	UMETA(DisplayName="深水区死亡"),
};

// 复活选点参数, 运行时不允许修改
USTRUCT(BlueprintType)
struct FNeonRespawnLocationParams
{
	GENERATED_BODY()
	/** 复活寻点: 搜索方向，越大搜索越密集 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Config|Respawn")
	int32 Directions = 4;

	/** 复活寻点: 始步长，每个方向第一次搜索的距离 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Config|Respawn")
	float InitialStep = 200.f;
	
	/** 复活寻点: 初始步长，每个方向第一次搜索的距离 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Config|Respawn")
	float FurtherSteps = 200.f;

	/** 复活寻点: 每个方向最大步数， 越大搜索越多 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Config|Respawn", meta=(ClampMin="1"))
	int32 MaxSteps = 5;

	/** 复活寻点: 复活点最大允许高度差 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Config|Respawn")
	float MaxHeightDelta = 500.f; 

	/** 复活寻点: 最大允许地形突变，单步内超过此值认为是地形差过大 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Config|Respawn")
	float MaxStepHeightDelta  = 250.f;

	/** 复活检测时Capsule提升的距离和复活时角色抬高的距离，越大检测越宽松 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Config|Respawn")
	float CapsuleZOffset  = 10.f;

	/** 复活时是否检测附近敌人 */	
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Config|Respawn")
	bool bDetectEnemy  = true;

	/** 检测敌人半径 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Config|Respawn", meta = (EditCondition = "bDetectEnemy", EditConditionHides))
	float DetectRadius  = 300.f;

	/** 范围内最大敌人数量 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Config|Respawn", meta=(ClampMin="0", EditCondition = "bDetectEnemy", EditConditionHides))
	int32 MaxAllowEnemyNumbers  = 0;

	/** 目标识别使用的物体碰撞通道，默认为Pawn，必须修改为NeonAIPawn */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Config|Respawn", meta = (EditCondition = "bDetectEnemy", EditConditionHides))
	TEnumAsByte<ECollisionChannel> ObjectType = ECC_Pawn;

	/** 是否检测射线垂直方向，室外使用，无视 LineTraceLength 设置*/	
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Config|Respawn")
	bool bTraceVertical = true;

	/** 复活时双向射线检测 */	
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Config|Respawn", meta = (EditCondition = "bTraceVertical", EditConditionHides))
	bool bVerticalBidirectionalTrace  = true;
	
	/** 复活时往垂直方向打射线的距离 */	
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Config|Respawn", meta = (EditCondition = "bTraceVertical", EditConditionHides))
	float VerticalLineTraceLength = 3000.f;
	
	/** 复活时是否检测在封闭空间内，不适合在有石头模型的地图，因为内部可以穿透外部 */	
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Config|Respawn")
	bool bCheckInEnclosedSpace  = false;

	/** 复活时往周围射线的数量 */	
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Config|Respawn", meta = (EditCondition = "bCheckInEnclosedSpace", EditConditionHides))
	int32 HorizontalTraceNumber = 8;

	/** 复活时往周围打射线的距离 */	
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Config|Respawn", meta = (EditCondition = "bCheckInEnclosedSpace", EditConditionHides))
	float LineTraceLength = 1500.f;

	/** 竖直方向射线的数量 */	
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Config|Respawn", meta = (EditCondition = "bCheckInEnclosedSpace", EditConditionHides))
	int32 VerticalTraceNumber = 3;

	/** 复活时竖直角度 */	
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Config|Respawn", meta = (EditCondition = "bCheckInEnclosedSpace", EditConditionHides))
	float MinVerticalAngle = 20.0f;

	/** 复活时竖直角度 */	
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Config|Respawn", meta = (EditCondition = "bCheckInEnclosedSpace", EditConditionHides))
	float MaxVerticalAngle = 80.0f;
};

// 复活运行时参数（一次性状态）
USTRUCT(BlueprintType)
struct FNeonRespawnRuntimeParams
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, Category="Config|Respawn")
	EDeathReason DeathReason = EDeathReason::None;

	UPROPERTY(BlueprintReadWrite, Category="Config|Respawn")
	FVector BoundaryLocation = FVector::ZeroVector;

	UPROPERTY(BlueprintReadWrite, Category="Config|Respawn")
	TWeakObjectPtr<AActor> ForcedSpawnActor;

	UPROPERTY(BlueprintReadWrite, Category="Config|Respawn")
	int64 SelectTeammatePlayerUID{ -1 };

	UPROPERTY(BlueprintReadWrite, Category="Config|Respawn")
	bool bUseSpecialSpawnLocationParams = false;
};

// 死亡原因
UENUM(BlueprintType)
enum class ERespawnState : uint8
{
	NotInRespawn = 0		UMETA(DisplayName = "无"),
	RespawnZeroResumeCD = 1		UMETA(DisplayName = "无复活次数倒计时"),
	RespawnSelectTeamMateCD = 2	UMETA(DisplayName = "选队友倒计时"),
	RespawnStreaming = 3	UMETA(DisplayName = "加载地块")
};

// 复活相关状态同步
USTRUCT(BlueprintType)
struct FNeonRespawnData
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, Category = "Config|Respawn")
	FLyraVerbMessage VerbMessage;
	UPROPERTY(BlueprintReadWrite, Category = "Config|Respawn")
	int32 TimeStamp;
	UPROPERTY(BlueprintReadWrite, Category = "Config|Respawn")
	ERespawnState RespawnState;
};

/** 
 * 玩家出生复活管理组件, 挂载于PlayerController
 * 出生: 物品初始化
 * 复活: 物品清理
 */
UCLASS(Blueprintable, meta=(BlueprintSpawnableComponent))
class NEONGAME_API UNeonPlayerRespawnComponent : public UControllerComponent
{
	GENERATED_BODY()

public:
	UNeonPlayerRespawnComponent(const FObjectInitializer& ObjectInitializer);

	/** UActorComponent */
	virtual void InitializeComponent() override;
	virtual void TickComponent(float DeltaTime, enum ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>&) const override;
	/** ~UActorComponent */
	
	UFUNCTION()
	void OnPossessedPawnChanged(APawn* OldPawn, APawn* NewPawn);

	UFUNCTION()
	void OnDeathStartedEvent(AActor* OwningActor);

	UFUNCTION()
	void OnDeathFinishedEvent(AActor* OwningActor);

	/** 发送消息事件 */
	UFUNCTION(NetMulticast, Reliable, BlueprintCallable)
	void MulticastReliableMessage(const FLyraVerbMessage Message);

	// YK Actor driven spawn override 选择指挥中枢复活, 不消耗复活币
	UFUNCTION(Server, Reliable, BlueprintCallable)
	void ServerSetForcedSpawnActorAndRespawn(AActor* InSpawnActor);

	// Not used
	UFUNCTION(Server, Reliable, BlueprintCallable)
	void ServerRequestRespawnWithRuntimeParams(const FNeonRespawnRuntimeParams& InParams);
	void SetForcedSpawnActor(AActor* InSpawnActor);
	AActor* ConsumeForcedSpawnActor();
	AActor* PeekForcedSpawnActor() const { return RuntimeRespawnParams.ForcedSpawnActor.Get(); }
	// End YK

	// 死亡清理逻辑
	void OnDeathCleanup();

	// 复活前逻辑
	void OnPreRespawn();

	// 复活逻辑
	void OnRespawn();

	void ClientStreamingLoadLevel();

	UFUNCTION()
	void OnStreamComplete(const FVector& Location);

	// 复活次数归零补偿
	void OnZeroResume();
	void EnableCameraModifier(bool bEnable) const;

	/** 道具装备初始化, 由角色蓝图调用, 以满足时序要求 */
	UFUNCTION(BlueprintCallable, Category="RespawnComp|Init")
	void InitInventoryOnPossessed();

	/* 玩家信息初始化*/
	void _InitPlayerInfo();

	/** 武器初始化 */
	void InitWeaponItems();

	/** 手雷等投掷物初始化 */
	void InitProjectileItems();

	/** 常规道具初始化 */
	void InitNormalItems();

	/** 技能道具初始化
	 * param: bResetUltCharges 重置战略大招次数
	*/
	void InitSkillItems(bool bResetUltCharges=false);

	/** 在玩家成功绑定之后执行的事务 */
	void AfterPossessed();

	/** 动态修改挂载的武器ItemID*/
	bool ChangeWeaponItemID(int32 ItemID, int32 SlotIndex);

	/** 移除装备道具, 通过参数控制是否深度清理 */
	void RemoveAllInventoryItemsAndEquipItems(bool bDeepClean=false);

	/** 获取技能类型 */
	ENeonHeroSkillType GetSkillType(int32 SkillID, bool& bFind) const;

	/** 获取角色当前装载的技能ID */
	int32 GetSkillID(ENeonHeroSkillType InSkillType) const;
	
	/** 获取角色技能的通用数据 */
	FNeonHeroSkillCommonData GetSkillCommonData(ENeonHeroSkillType InSkillType) const;

	/** 通过技能ID修改角色技能 */
	void ChangeHeroSkill(ENeonHeroSkillType SkillType, int32 NewSkillID);

	/** 获取复活寻点参数（支持特殊复活定制） */
	UFUNCTION(BlueprintCallable)
	FORCEINLINE FNeonRespawnLocationParams GetRespawnLocationParams() const
	{
		if (RuntimeRespawnParams.bUseSpecialSpawnLocationParams)
		{
			return SpecialRespawnLocationParams;
		}
		return RespawnLocationParams;
	}

	/** 复活运行时参数（边界等一次性状态） */
	UFUNCTION(BlueprintCallable)
	FORCEINLINE FNeonRespawnRuntimeParams GetRespawnRuntimeParams() const
	{
		return RuntimeRespawnParams;
	}

	// ResetRespawnRuntimeParams after respawn
	UFUNCTION(BlueprintCallable)
	FORCEINLINE void SetRespawnRuntimeParams(const FNeonRespawnRuntimeParams& InParams)
	{
		RuntimeRespawnParams = InParams;
	}

	FORCEINLINE void SetSpecialRespawnLocationParams(const FNeonRespawnLocationParams& InParams)
	{
		SpecialRespawnLocationParams = InParams;
	}

	FORCEINLINE void ResetRespawnRuntimeParams()
	{
		RuntimeRespawnParams = FNeonRespawnRuntimeParams();
		SpecialRespawnLocationParams = FNeonRespawnLocationParams();
		SpawnTransform = FTransform::Identity;
	}

	/** 切换替换技能(三选一), 数组索引从0开始 */
	void SwitchReplaceableSkill(int32 NewIndex=0);

	/** 装载/卸载被动技能 */
	void TogglePassiveSkill(bool bEnable);

	UFUNCTION()
	virtual void OnRep_RespawnData(FNeonRespawnData OldState);

public:
	/** 复活冷却时间 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Config|Time")
	float RespawnCDTime = 1.0f;

	/** 选择队友作为复活依据的时间 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Config|Time")
	float SelectTeammateTime{ 30.6f };

	/** 复活道具ID */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Config|Respawn")
	int32 RespawnItemID = 50501101;

	/** 复活券ID */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Config|Respawn")
	int32 RespawnItemIDFree = 50501102;

	/** 道具挂载配置 */
	UPROPERTY(EditDefaultsOnly, Category = "Config|ItemInfo")
	TObjectPtr<UNeonPlayerItemConfigData> ItemMountInfo;

	/** 玩家绑定后延迟时间 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Config|Init")
	float AfterPossessedTime = 1.0f;

	/** 局内缓存的玩家技能数据 */
	UPROPERTY(Replicated, EditDefaultsOnly, Category = "Config|Init")
	FNeonRespawnSkill NeonRespawnSkill;

	FTransform SpawnTransform = FTransform::Identity;

	// Replicated state used to handle dying.
	UPROPERTY(ReplicatedUsing = OnRep_RespawnData)
	FNeonRespawnData RespawnData;

protected:
	/** 复活寻点参数Struct */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Config|Respawn")
	FNeonRespawnLocationParams RespawnLocationParams;

	/** 特殊复活寻点参数Struct */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Config|Respawn")
	FNeonRespawnLocationParams SpecialRespawnLocationParams;

	/** 复活运行时参数（边界等一次性状态） */
	UPROPERTY(BlueprintReadWrite, Category="Config|Respawn")
	FNeonRespawnRuntimeParams RuntimeRespawnParams;

private:
	/** 停止由Ability.Type.StatusChange.Death标记的死亡技能 */
	void EndDeathAbilities();

	/** 清理定时器 */
	void ClearTimerHandle();

	// Begin YK Command Center
	/** Cooldown duration for command center driven spawns */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Config|Respawn", meta=(AllowPrivateAccess="true"))
	float CCSpawnTimerDuration = 300.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Config|Respawn", meta=(AllowPrivateAccess="true"))
	float SpawnTimerRemainingThreshold = 5.f;
	
	// Command Center Timer, used on server and client
	FTimerHandle CCSpawnTimer;

	UFUNCTION(BlueprintPure, Category="RespawnComp|CommandCenter")
	bool IsCCSpawnCooldown(float& RemainingTime) const;

	// Send UI Message to NeonCommandCenterRespawnButton and Respawn Hud
	UFUNCTION(Client, Reliable)
	void ClientNotifyCommandCenterSpawnReady();

	// TODO make soft
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Config|Respawn", meta=(AllowPrivateAccess))
	TObjectPtr<UAkAudioEvent> VoiceLine_CCRespawn;
	// End YK

	/** 获取装备组件 */
	ULyraInventoryManagerComponent* GetInventorMgrComp();

	/** 获取武器快捷栏组件*/
	ULyraQuickBarComponent* GetQuickBarComp();

	/** 获取技能快捷栏组件*/
	UNeonSkillBarComponent* GetSkillBarComp();

	/** 获取投掷物栏组件*/
	UNeonProjectileBarComponent* GetProjectileBarComp();

	/** 获取背包组件 */
	UNeonBackpackComponent* GetBackpackComp();

	void GetSkillIdFromPS(int32& ReplaceableSkillID, int32& UltimateSkillID) const;

	void GetWeaponIdFromPS(int32& SmallWeaponID, int32& HeavyWeaponID) const;

	void GetItemIDsFromPS(TArray<FDsItemExportData>& ItemIDs) const;
	
	/** 技能道具初始化内部函数 */
	void InitSkillItemInner(const FNeonHeroConfig* HeroConfig, bool bResetUltCharges);

	//加载并挂载替换技能模型
	void AttachReplaceableSkillMeshesToSlots(const FNeonHeroSkillData* NeonHeroSkillData, ENeonHeroSkillType SkillType);

	// 加载英雄技能数据
	void LoadHeroSkillData(int32 SkillID, ENeonHeroSkillType SkillType);
	
	// 英雄技能数据加载完成回调
	void OnHeroSkillDataLoaded(int32 SkillID, const FNeonHeroSkillData* NeonHeroSkillData, ENeonHeroSkillType SkillType);

	/** 添加角色技能到槽位 */
	void AddHeroSkillToSlot(const FNeonHeroSkillData* NeonHeroSkillData, ENeonHeroSkillType SkillType);

	/** 记录角色当前挂载的技能道具 */
	void RecordSKill(int32 SkillID, ENeonHeroSkillType SkillType);

	// 加载大招技能数据
	void LoadUltimateSkillData(int32 SkillID, ENeonHeroSkillType SkillType, bool bResetUltCharges);

	// 大招技能数据加载完成回调
	void OnUltimateSkillDataLoaded(int32 SkillID, const FNeonUltimateSkillData* UltimateSkillData, ENeonHeroSkillType SkillType, bool bResetUltCharges);
	void AddUltimateSkillToSlot(bool bResetUltCharges, const FNeonUltimateSkillData* UltimateSkillData, ENeonHeroSkillType SkillType);

	void AddSkillItemToSlot(ULyraInventoryManagerComponent* InventorMgrComp, UNeonSkillBarComponent* SkillBarComp, const TSubclassOf<ULyraInventoryItemDefinition>& SkillDefinition, ENeonHeroSkillType SkillType);

	// 切换车厢
	void SwitchTrainCarriage(int32 SkillID);
	
	// 死亡清理延迟时间
	float CleanupDelayDuration = 2.0f;

	// 死亡清理定时器
	FTimerHandle CleanupHandle;

	// 复活CD定时器
	FTimerHandle RespawnHandle;

	// 归零补偿定时器
	FTimerHandle ZeroResumeHandle;

	// 归零补偿定时器
	FTimerHandle AfterPossessedHandle;

	/** 运行时副本 Runtime Copy */
	UPROPERTY()
	TObjectPtr<UNeonPlayerItemConfigData> CacheItemMountInfo;

	FName HeroConfigType = FName("HeroConfig");
	FName HeroSkillRegistryType = FName("HeroSkillData");
	FName UltimateSkillRegistryType = FName("UltimateSkillData");

	// 替换技能的附加模型
	UPROPERTY()
	TArray<TObjectPtr<UMeshComponent>> SkillAttachComponents;

#pragma region 选择队友附近复活
public:
	// 选择要复活的队友
	UFUNCTION(Server, Reliable, BlueprintCallable)
	void SetSelectTeammatePlayerUID(int64 PlayerUID);

	// 复活倒计时到达回调函数
	void OnRespawnCDTimeArrive();

	int64 GetSelectTeammatePlayerUID() const { return RuntimeRespawnParams.SelectTeammatePlayerUID; }

	//收集死亡玩家
	void CollectDeathPlayerUID();

	//清理收集的死亡玩家
	void UnCollectDeathPlayerUID();

	// 清理一些数据
	void ClearSelectTeammateData();

	// 强制复活第一个死亡的玩家
	void ForcedResurrectionFirstPlayer();
	// 复活选择队友定时器
	FTimerHandle RespawnSelectTeammateHandle;

	// 是否在复活过程中
	bool IsRespawning{ false };
#pragma endregion

#pragma region 重新登录
	UFUNCTION()
	void OnServerReLoginFinished(AActor* InPlayerController);

	UFUNCTION()
	void OnClientReLoginFinished(AActor* InPlayerController);
#pragma endregion

};
