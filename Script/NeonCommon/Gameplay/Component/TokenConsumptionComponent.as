/**
 * 组件名称：UTokenConsumptionComponent_AS
 * 功能描述：通用的Token解锁组件。
 * 核心流程：检查背包物品 -> 满足条件 -> (耐久/数量)扣除 -> 修改锁定状态 -> 网络同步 -> 触发回调。
 * 组件技术实现文档 ： https://bytedance.larkoffice.com/wiki/H5kowBFOKiK6aCkD5mvco3CLnvb?from=from_copylink
 */

class UTokenConsumptionComponent_AS : UActorComponent
{
    // =========================================================
    // --- 配置属性 (Designer Settings) ---
    // =========================================================

    UPROPERTY(EditAnywhere, DisplayName = "所需物品ID")
    int32 RequiredKeyID; // Token的配置ID

    UPROPERTY(EditAnywhere, DisplayName = "是否消耗耐久值")
    bool bConsumeDurability = true; // 开启后扣除指定数值，否则直接销毁物品(数量-1)

    UPROPERTY(EditAnywhere, DisplayName = "消耗值", meta = (EditCondition = "bConsumeDurability"))
    int ComsumeValue = 0; // 若勾选消耗耐久，则此处填写的数值会从物品耐久中扣除
    
    // =========================================================
    // --- 内部状态与同步 (Internal State & Replication) ---
    // =========================================================

    /** * 当前锁定状态：使用网络同步变量，并在客户端触发 OnRep 回调以更新UI或特效 
     */
    UPROPERTY(Replicated, ReplicatedUsing=OnRep_UnLock)
    bool bIsLocked = true; 

    bool bConsumeKey = true; // (保留字段) 是否执行实际消耗逻辑

    AActor OwnerActor = nullptr; // 缓存该组件所属的 Actor 

    /** 初始化：确保组件开启同步功能 */
    UFUNCTION(BlueprintOverride)
    void BeginPlay()
    {
        SetIsReplicated(true);
    }

    // =========================================================
    // --- 数据访问与管理 (Data Management) ---
    // =========================================================

    /** 设置并关联所属 Actor */
    void SetOwnerActor(AActor InActor)
    {
        OwnerActor = InActor;
    }

    AActor GetOwner()
    {
        return OwnerActor;
    }

    /** 动态修改解锁所需的 KeyID (例如某些机关中途变换钥匙) */
    void SetRequiredKeyID(int32 InRequiredKeyID)
    {
        RequiredKeyID = InRequiredKeyID;
    }

    /** 动态修改消耗数值 */
    void SetConsumeValue(int InConsumeValue)
    {
        ComsumeValue = InConsumeValue;
    }

    /** * 网络同步回调：当服务器修改了 bIsLocked 后，客户端会自动调用此函数 
     * 用于通过消息系统 (GameplayMessageSubsystem) 通知 UI 或表现层执行开锁动画
     */
    UFUNCTION()
    void OnRep_UnLock()
    {
        FLyraVerbMessage Message;
        Message.Instigator = this;
        Message.Target = GetOwner();
        // 广播解锁事件，由 UI 监听并隐藏“锁定图标”或显示“成功提示”
        UGameplayMessageSubsystem::Get().BroadcastMessage(GameplayTags::Event_Interact_UI_UnLocked, Message);
    }

    // =========================================================
    // 第一组：预判函数 (Check Only - 安全且无副作用)
    // 建议：在 UI 交互显示提示阶段调用
    // =========================================================

    /** 传入玩家 Character 尝试检查是否满足开锁条件 */
    bool AttemptUnlock(ALyraCharacter PlayerActor)
    {
        if(PlayerActor == nullptr) return false;

        ALyraPlayerState PlayerState = PlayerActor.GetLyraPlayerState();
        if(PlayerState == nullptr || PlayerState.IsABot()) return false;
        
        int64 PlayerUID = PlayerState.GetPlayerUID();
        Log(f"Checking Unlock for: {PlayerActor.ActorId}, UID: {PlayerUID}");
        return AttemptUnlock(PlayerUID);
    }
    
    /** 传入玩家唯一标识符 (UID) 检查背包中是否有足够的 Key */
    bool AttemptUnlock(int64 ActorID)
    {
        // 1. 获取目标玩家的背包组件
        UBackpackComponent BackpackComponent = BagUtil::GetBackpackComponentByPlayerUID(ActorID);

        if(BackpackComponent == nullptr)
        {
            Warning("Unlock Check Failed: Backpack not found for UID: " + ActorID);
            return false;
        }

        // 2. 状态检查：如果已经解锁，直接返回成功
        if(bIsLocked == false)
        {
            OnAlreadyUnlocked();
            return true;
        }

        // 3. 核心逻辑：查询物品总数是否 > 0
        int32 ItemNum = BackpackComponent.GetTotalQuantityByItemID(RequiredKeyID, EItemSourceType::None);
        return ItemNum > 0;
    }

    // =========================================================
    // 第二组：执行逻辑 (Consume & Action - 实质性修改数据)
    // 注意：必须由服务器 (Server Only) 调用
    // =========================================================

    /** 尝试解锁并消耗物品：服务器核心业务逻辑入口 */
    bool AttemptUnlockToConsume(ALyraCharacter PlayerActor)
    { 
        if(PlayerActor == nullptr) return false;
        
        ALyraPlayerState PlayerState = PlayerActor.GetLyraPlayerState();
        if(PlayerState == nullptr || PlayerState.IsABot()) return false;

        return AttemptUnlockToConsume(PlayerState.GetPlayerUID());
    }

    bool AttemptUnlockToConsume(int64 ActorID)
    {
        UBackpackComponent BackpackComponent = BagUtil::GetBackpackComponentByPlayerUID(ActorID);

        // [防崩与权限] 双重检查
        if(BackpackComponent == nullptr || !BackpackComponent.GetOwner().HasAuthority())
        {
            return false;
        }

        // [业务幂等] 防止重复开锁
        if(bIsLocked == false)
        {
            OnAlreadyUnlocked();
            return true;
        }
        
        // 获取背包内指定物品数量
        int32 ItemNum = BackpackComponent.GetTotalQuantityByItemID(RequiredKeyID, EItemSourceType::None);
        
        if(ItemNum > 0)
        {
            bool bConsumeSuccess = false;

            // 分支 A: 扣除耐久值模式
            if(bConsumeDurability)
            {
                bConsumeSuccess = BackpackComponent.ConsumeItemDuraitity(RequiredKeyID, ComsumeValue, EItemSourceType::None);
            }
            // 分支 B: 直接消耗数量模式 (扣除1个)
            else
            {
                bConsumeSuccess = BackpackComponent.ConsumeItemsByConfigID(RequiredKeyID, 1, EInventoryChangeReason::None);
            }

            // --- 消耗成功后的处理逻辑 ---
            if(bConsumeSuccess)
            {
                bIsLocked = false; // 修改该变量会自动触发客户端的 OnRep_UnLock
                OnUnlockSuccess();
                return true;
            }
            
            // 消耗失败 (如并发扣除冲突或耐久不足)
            OnUnlockFailed();
            return false;
        }
        else
        {
            // 数量不足，开锁失败
            OnUnlockFailed();
            return false;
        }
    }

    /** 供外部查询当前锁定状态 */
    bool GetIsLocked()
    {
        return bIsLocked;
    }

    // =========================================================
    // --- 事件回调 (Events & Notifications) ---
    // =========================================================

    /** 解锁成功后续逻辑 */
    void OnUnlockSuccess()
    {
        Log("TokenConsumption: Unlock Success");
    }

    void OnUnlockFailed() 
    {
        Warning("TokenConsumption: Unlock Failed (Missing Key or No Auth)"); 

        // 发送 UI 报警消息，供全局音效或 UI 报警动画使用
        FLyraVerbMessage Msg;
        Msg.Instigator = GetOwner(); 
        UGameplayMessageSubsystem::Get().BroadcastMessage(GameplayTags::Event_Interact_UI_TokenCheckFailed, Msg);
    }

    void OnAlreadyUnlocked()
    {
        Log("TokenConsumption: Status is already Unlocked");
    }
}