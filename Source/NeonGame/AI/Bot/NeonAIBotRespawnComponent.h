#pragma once
#include "Components/ActorComponent.h"
#include "Player/NeonPlayerRespawnComponent.h"
#include "NeonAIBotRespawnComponent.generated.h"

class ANeonAIBotCharacterBase;
class ANeonAIBotControllerBase;
/** 
 * Bot出生复活管理组件, 挂载于NeonAIBotControllerBase
 * 出生: 物品初始化
 * 复活: 物品清理
 */
UCLASS(Blueprintable, meta=(BlueprintSpawnableComponent))
class UNeonAIBotRespawnComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UNeonAIBotRespawnComponent();

	/** UActorComponent */
	virtual void InitializeComponent() override;
	virtual void TickComponent(float DeltaTime, enum ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	/** ~UActorComponent */

	UFUNCTION()
	void OnPossessedPawnChanged(APawn* OldPawn, APawn* NewPawn);

	UFUNCTION()
	void OnDeathStartedEvent(AActor* OwningActor);

	UFUNCTION()
	void OnDeathFinishedEvent(AActor* OwningActor);

	// 死亡清理逻辑
	void OnDeathCleanup();

	// 复活前逻辑
	void OnPreRespawn();

	// 复活逻辑
	void OnRespawn();

	/** 道具装备初始化, 由角色蓝图调用, 以满足时序要求 */
	UFUNCTION(BlueprintCallable, Category="RespawnComp|Init")
	void InitInventoryOnPossessed();

	/** 武器初始化 */
	void InitWeaponItems();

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

	/** 移除装备道具 */
	void RemoveAllInventoryItemsAndEquipItems();

	/** 深度清理装备道具 */
	void DeepCleanAllInventoryItemsAndEquipItems();

	bool GetSkillType(int32 SkillID, ENeonHeroSkillType& SkillType) const;
	
	void ChangeHeroSkill(ENeonHeroSkillType SkillType, int32 NewSkillID);

protected:
	void TryMulticastMessage(const FLyraVerbMessage& Message);

	// 复活次数归零补偿
	void OnZeroResume();

protected:
	/** 复活冷却时间 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Config|Time")
	float RespawnCDTime = 5.0f;

	/** 选择队友作为复活依据的时间 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Config|Time")
	float SelectTeammateTime{ 30.6f };

	/** 复活道具ID */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Config|Respawn")
	int32 RespawnItemID = 50501101;

	/** 复活寻点参数Struct */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Config|Respawn")
	FNeonRespawnLocationParams RespawnLocationParams;

	/** 道具挂载配置 */
	UPROPERTY(EditDefaultsOnly, Category = "Config|ItemInfo")
	TObjectPtr<UNeonPlayerItemConfigData> ItemMountInfo;

	/** 玩家绑定后延迟时间 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Config|Init")
	float AfterPossessedTime = 1.0f;

	/** 局内缓存的技能数据 */
	UPROPERTY(EditDefaultsOnly, Category = "Config|Init")
	FNeonRespawnSkill NeonRespawnSkill;

protected:
	UPROPERTY(Transient)
	TObjectPtr<ANeonAIBotControllerBase> BotController;

	UPROPERTY(Transient)
	TWeakObjectPtr<ANeonAIBotCharacterBase> BotCharacter;

private:
	/** 停止由Ability.Type.StatusChange.Death标记的死亡技能 */
	void EndDeathAbilities();

	/** 清理定时器 */
	void ClearTimerHandle();

	/** 获取装备组件 */
	ULyraInventoryManagerComponent* GetInventorMgrComp();

	/** 获取武器快捷栏组件*/
	ULyraQuickBarComponent* GetQuickBarComp();

	/** 获取技能快捷栏组件*/
	UNeonSkillBarComponent* GetSkillBarComp();

	/** 技能道具初始化内部函数 */
	void InitSkillItemInner(const FNeonHeroConfig* HeroConfig, bool bResetUltCharges);

	// 加载英雄技能数据
	void LoadHeroSkillData(const FName& InRegistryType, int32 SkillID, ENeonHeroSkillType SkillType);
	// 英雄技能数据加载完成回调
	void OnHeroSkillDataLoaded(int32 SkillID, const FNeonHeroSkillData* NeonHeroSkillData, ENeonHeroSkillType SkillType);
	void AddHeroSkillToSlot(const FNeonHeroSkillData* NeonHeroSkillData, ENeonHeroSkillType SkillType);
	void RecordSKill(int32 SkillID, ENeonHeroSkillType SkillType);

	// 加载大招技能数据
	void LoadUltimateSkillData(const FName& InRegistryType, int32 SkillID, ENeonHeroSkillType SkillType, bool bResetUltCharges);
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

	static FName HeroSkillRegistryType;
	static FName UltimateSkillRegistryType;

#pragma region 选择队友附近复活
public:
	// 选择要复活的队友
	UFUNCTION(BlueprintCallable)
	void SetSelectTeammatePlayerUID(int64 PlayerUID);

	// 复活倒计时到达
	void OnRespawnCDTimeArrive();

	int64 GetSelectTeammatePlayerUID() const { return SelectTeammatePlayerUID; }
private:

	// 复活选择队友定时器
	FTimerHandle RespawnSelectTeammateHandle;

	// 选择复活在某个玩家附近复活，的该玩家的playerUID
	int64 SelectTeammatePlayerUID{ -1 };

	// 是否在复活过程中
	bool IsRespawning{ false };
public:
#pragma endregion
};
