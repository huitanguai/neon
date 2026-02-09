// 技能CD控件基类
class UNeonSkillCDWidgetBase: UUserWidget
{
// #region REGION WidgetProperty
    // 利用反射获取控件属性
    UPROPERTY(BindWidget)
    UImage IconCooldown;

    UPROPERTY(BindWidget)
    UImage IconActive;

    UPROPERTY(BindWidget)
    UImage IconActiveGlow;

    UPROPERTY(BindWidget)
    UOverlay FrameCooldown;

    UPROPERTY(BindWidget)
    UImage LeftEffect;

    UPROPERTY(BindWidget)
    UImage RightEffect;

    UPROPERTY(BindWidget)
    UProgressBar BarCDCircleL;

    UPROPERTY(BindWidget)
    UProgressBar BarCDCircle;

    UPROPERTY(BindWidget)
    UProgressBar BarCDCircleR;

    UPROPERTY(BindWidget)
    UCommonNumericTextBlock TextBlock_UltCharges;

    UPROPERTY(BindWidget)
    UHorizontalBox Amount_Box;

    UPROPERTY(BindWidget)
    UOverlay ActivateMontage_Overlay;

    UPROPERTY(BindWidget)
    USizeBox CDIcon_SizeBox;

    UPROPERTY(BindWidget)
    USizeBox ActiveIcon_SizeBox;
// #endregion WidgetProperty

    // 控件笔刷
    UPROPERTY(EditDefaultsOnly, Category="Config")
    FSlateBrush IconBrush;

    // 是否为战略大招冷却UI
    UPROPERTY(EditDefaultsOnly, Category="Config")
    bool bIsUltiWidget = false;

    // 自动充能等待时间Tag: Neon.SkillBar.Message.UltChargesRechargeDuration  此字段每个战略大招都相同
    UPROPERTY(EditDefaultsOnly, Category="Config", Meta=(EditCondition=bIsUltiWidget, EditConditionHides))
    FGameplayTag RechargeDurationTag;

    // 技能次数Tag: Neon.SkillBar.Message.UltChargesChanged, 此字段每个战略大招都相同
    UPROPERTY(EditDefaultsOnly, Category="Config", Meta=(EditCondition=bIsUltiWidget, EditConditionHides))
    FGameplayTag UltChargeChangedTag;

    // 冷却状态标记
    UPROPERTY(BlueprintReadWrite)
    bool bOnCooldown = false;

    // 冷却时长
    float CooldownDuration = 1.0f;
    // 冷却已过时长
    float ElapsedCooldownTime = 0.f;

    // 开始时间戳
    float StartTimestamp = 0.0;

    // 替换技能tag
    FGameplayTag ReplaceableSlotTag = FGameplayTag::RequestGameplayTag(n"HUD.Slot.Skill.Q");
    // 核心技能tag
    FGameplayTag CoreSlotTag = FGameplayTag::RequestGameplayTag(n"HUD.Slot.Skill.E");
    // 大招技能tag
    FGameplayTag UltimatelotTag = FGameplayTag::RequestGameplayTag(n"HUD.Slot.Skill.Z");

    UPROPERTY(EditAnywhere, Category="Config", meta = (Categories = "HUD.Slot.Skill"))
    FGameplayTag CurSkillTag;

    // 缓存配置消息
    FNeonHeroSkillCommonData _SkillCommonData;
    
    // 当前挂载槽位
    FGameplayTag _HUDSlotTag;

    // 激活消息句柄
    FGameplayMessageListenerHandle ActivationHandle;
    // 普通技能冷却消息句柄
    FGameplayMessageListenerHandle NormalCooldownHandle;
    // 大招冷却消息句柄
    FGameplayMessageListenerHandle UltiCooldownHandle;
    // 大招次数消息句柄
    FGameplayMessageListenerHandle UltiChargesHandle;
    // 英雄技能次数消息句柄
    FGameplayMessageListenerHandle HeroSkillChargesHandle;

    // 技能激活时的持续动画控件
    UNeonSkillActiveAnimWidget ActiveWidgetInst;

    // 当前技能的SkillID
    int32 SkillID;

    // 当前技能类型
    ENeonHeroSkillType SkillType = ENeonHeroSkillType::HST_MAX;

    // 循环检查激活动画定时器
    FTimerHandle LoopCheckAnimHanlder;

    // 初始化技能冷却控件, 调用上游为UNeonHUDLayout_as
    UFUNCTION(BlueprintCallable)
    void InitSkillCDWidget(FGameplayTag InTag=FGameplayTag())
    {
        if(InTag.IsValid())
        {
            _HUDSlotTag = InTag;
        }
        else
        {
            _HUDSlotTag = CurSkillTag;
        }
        
        
        // 清理前一个角色绑定的UI数据 
        CleanPrevData();

        // 缓存配置
        SlotTagToSkillID();
        
        // 刷新控件配置
        UpdateWidgetStyle();

        // 监听消息事件
        ListenMessagesAfterLoad();

        // 通知GA侧UI已初始化完成
        NotifyAbilityUIReady();
    }

    UFUNCTION(BlueprintCallable)
    void UnInitSkillCDWidget(FGameplayTag InTag)
    {
    }

    // 获取当前Widget对应的技能
    void SlotTagToSkillID()
    {
        if (_HUDSlotTag.MatchesTag(ReplaceableSlotTag))
        {
            SkillType = ENeonHeroSkillType::HST_Replaceable;
        }
        else if(_HUDSlotTag.MatchesTag(CoreSlotTag))
        {
            SkillType = ENeonHeroSkillType::HST_Core;
        }
        else if(_HUDSlotTag.MatchesTag(UltimatelotTag))
        {
            SkillType = ENeonHeroSkillType::HST_Ultimate;
        }

        // 获取RespawnComp缓存的技能ID
        auto PC = Gameplay::GetPlayerController(0);
        SkillID = Neon::GetHeroSkillIDFromPC(PC, SkillType);
        if (SkillID != -1)
        {
            FindHeroSkillDataByID(SkillType, SkillID);
        }
    }
    
    // 清理前序数据
    void CleanPrevData()
    {
        if (IsValid(ActiveWidgetInst))
        {
            // 避免激活动画控件残留
            ActiveWidgetInst.RemoveFromParent();
            ActiveWidgetInst = nullptr;
        }

        CDIcon_SizeBox.SetVisibility(ESlateVisibility::SelfHitTestInvisible);
        ActiveIcon_SizeBox.SetVisibility(ESlateVisibility::SelfHitTestInvisible);

        // 解注册
        ActivationHandle.Unregister();
        NormalCooldownHandle.Unregister();
        UltiCooldownHandle.Unregister();
        UltiChargesHandle.Unregister();
        HeroSkillChargesHandle.Unregister();
    }

    // 更新控件样式
    void UpdateWidgetStyle()
    {
        if (_SkillCommonData.SkillIcon.IsValid())
        {
            SetIconBrush(_SkillCommonData.SkillIcon);
        }
        else if(_SkillCommonData.SkillIcon.IsPending())
        {
            // 纹理正在加载中, NextTick再尝试
            _SkillCommonData.SkillIcon.LoadAsync(FOnSoftObjectLoaded(this, n"OnBrushTextureLoaded"));
        }
        
        // 创建控件, 添加到指定覆层
        if (_SkillCommonData.ActiveWidget.IsValid())
        {
            auto UserWidget = WidgetBlueprint::CreateWidget(_SkillCommonData.ActiveWidget, GetOwningPlayer());
            ActiveWidgetInst = Cast<UNeonSkillActiveAnimWidget>(UserWidget);
            if (IsValid(ActiveWidgetInst) && IsValid(ActivateMontage_Overlay))
            {
                // 默认设置为隐藏
                ActiveWidgetInst.SetVisibility(ESlateVisibility::Hidden);
                ActivateMontage_Overlay.AddChildToOverlay(ActiveWidgetInst);
            }
        }
    }

    // icon异步加载就行
    UFUNCTION()
	private void OnBrushTextureLoaded(UObject LoadedObject)
	{
		UTexture2D TexturePtr = Cast<UTexture2D>(LoadedObject);
        if (IsValid(TexturePtr))
        {
            SetIconBrush(TexturePtr);
        }
	}

    // 设置IconBrush
    void SetIconBrush(TSoftObjectPtr<UTexture2D> IconTexture)
    {
        Widget::SetBrushResourceToTexture(IconBrush, IconTexture.Get());
        IconBrush.ImageSize = FVector2f(128.0, 128.0f);
        IconCooldown.SetBrush(IconBrush);
        IconActive.SetBrush(IconBrush);
        IconActiveGlow.SetBrush(IconBrush);
    }

    // 查找英雄技能配置数据
    void FindHeroSkillDataByID(ENeonHeroSkillType InSkillType, int32 InSkillID)
    {
        FName SkillRowName = FName(f"{InSkillID}");
        if (InSkillType==ENeonHeroSkillType::HST_Ultimate)
        {
            auto UltimateSkillCfg = DTConfigUtil::GetUltimateSkillCfgByID(InSkillID);
            if (UltimateSkillCfg.ID > 0)
            {
                _SkillCommonData = UltimateSkillCfg.SkillCommonData;
            }
        }
        else
        {
            FNeonHeroSkillData NormalSkillData = DTConfigUtil::GetNormalSkillCfgByID(InSkillID);
            _SkillCommonData = NormalSkillData.SkillCommonData;
        }
    }

    // 技能激活时的特效表现
    UFUNCTION(BlueprintCallable)
    void SetSkillActiveState(bool bIsActive)
    {
        // 技能激活时的控件动画
        if (IsValid(ActiveWidgetInst))
        {
            if (bIsActive)
            {
                // 将原先的icon设置为隐藏
                CDIcon_SizeBox.SetVisibility(ESlateVisibility::Hidden);
                ActiveIcon_SizeBox.SetVisibility(ESlateVisibility::Hidden);

                ActiveWidgetInst.SetVisibility(ESlateVisibility::SelfHitTestInvisible);
                ActiveWidgetInst.PlayActiveAnimationByAS();
            }
            else
            {
                ActiveWidgetInst.SetVisibility(ESlateVisibility::Hidden);

                // 将原先的icon设置为显示
                CDIcon_SizeBox.SetVisibility(ESlateVisibility::SelfHitTestInvisible);
                ActiveIcon_SizeBox.SetVisibility(ESlateVisibility::SelfHitTestInvisible);
            }
        }
        else
        {
            // 播放默认的激活特效
            float fOpacity = bIsActive ? 1.0 : 0.0;
            if (IsValid(LeftEffect))
            {
                LeftEffect.SetOpacity(fOpacity);
            }

            if (IsValid(RightEffect))
            {
                RightEffect.SetOpacity(fOpacity);
            }
        }
    }

    UFUNCTION(BlueprintCallable)
    void SetCooldownState(bool bStart)
    {
        if (bStart)
        {
            IconCooldown.SetVisibility(ESlateVisibility::HitTestInvisible);
            FrameCooldown.SetVisibility(ESlateVisibility::HitTestInvisible);

            IconActive.SetVisibility(ESlateVisibility::Hidden);
        }
        else
        {
            IconCooldown.SetVisibility(ESlateVisibility::Hidden);
            FrameCooldown.SetVisibility(ESlateVisibility::Hidden);

            IconActive.SetVisibility(ESlateVisibility::HitTestInvisible);
        }

        bOnCooldown = bStart;

    }

    // 刷新冷却进度
    void RefreshCooldownProgress(float fPercent)
    {
        BarCDCircleL.SetPercent(fPercent);
        BarCDCircle.SetPercent(fPercent);
        BarCDCircleR.SetPercent(fPercent);
    }
// #region REGION NativeFunction
    UFUNCTION(BlueprintOverride)
    void Tick(FGeometry MyGeometry, float DeltaTime)
    {
        // 冷却进度计算逻辑
        if (bOnCooldown)
        {
            float DiffTime = GetWorld().GetTimeSeconds() - StartTimestamp;
            // 冷却百分比 = (已过时间 + 之前已过时间) / 冷却总时长
            float fPercent = (DiffTime + ElapsedCooldownTime) / CooldownDuration;
            RefreshCooldownProgress(fPercent);
            if (fPercent >= 1.0f)
            {
                SetCooldownState(false);
            }
        }
    }

    // 在不杀进程的情况下, 重开游戏时, 这里不会再次被调用
    UFUNCTION(BlueprintOverride)
    void OnInitialized()
    {
    }

    UFUNCTION(BlueprintOverride)
    void PreConstruct(bool IsDesignTime)
    {
        ListenUltiMessagesOnInit();  
    }

    // 每次初始化时都会进入
    UFUNCTION(BlueprintOverride)
    void Construct()
    {
        SetSkillActiveState(false);
        SetCooldownState(false);
        RefreshCooldownProgress(1.0);

        IconCooldown.SetOpacity(0.5f);

        // 监听大招事件
        ListenUltiMessagesOnInit();
        // 初始化大招充能次数
        InitUltimateCharges();

        // 如果缓存数据有效, 则此处调用初始化
        if (_HUDSlotTag.IsValid())
        {
            InitSkillCDWidget(_HUDSlotTag);
        }
    }

    UFUNCTION(BlueprintOverride)
    void Destruct()
    {
        // 激活句柄
        UGameplayMessageSubsystem::Get().UnregisterListener(ActivationHandle);

        if (bIsUltiWidget)
        {//战略大招
            UGameplayMessageSubsystem::Get().UnregisterListener(UltiCooldownHandle);
            UGameplayMessageSubsystem::Get().UnregisterListener(UltiChargesHandle);
        }
        else
        {//QE技能
            UGameplayMessageSubsystem::Get().UnregisterListener(NormalCooldownHandle);
        }
    }
// #endregion NativeFunction

// #region REGION ListenMesages
    void ListenMessagesAfterLoad()
    {
        // 监听激活消息
        if (_SkillCommonData.ActivationEventTag.IsValid())
        {
            ActivationHandle = UGameplayMessageSubsystem::Get().RegisterListener(
                _SkillCommonData.ActivationEventTag,
                this,
                n"HandleSkillActivateEvent",
                FNeonMessageWithBool()
            );
        }

        // 监听替换与核心技能的冷却/充能消息
        if (!bIsUltiWidget && _SkillCommonData.DurationEventTag.IsValid())
        {
            NormalCooldownHandle = UGameplayMessageSubsystem::Get().RegisterListener(
                _SkillCommonData.DurationEventTag,
                this,
                n"HandleSkillCooldownEvent",
                FLyraInteractionDurationMessage()
            );
        }

        // 监听替换与核心技能的充能次数消息
        if (!bIsUltiWidget && _SkillCommonData.ChargeChangeEventTag.IsValid())
        {
            HeroSkillChargesHandle = UGameplayMessageSubsystem::Get().RegisterListener(
                _SkillCommonData.ChargeChangeEventTag,
                this,
                n"HandleSkillChargeChangeEvent",
                FNeonAbilityChargeChangedMessage()
            );
        }
    }

    void ListenUltiMessagesOnInit()
    {
        if (!bIsUltiWidget)
        {
            return;
        }

        // 监听大招充能事件
        if (RechargeDurationTag.IsValid())
        {
            if (UGameplayMessageSubsystem::HasInstance(this))
            {
                UltiCooldownHandle = UGameplayMessageSubsystem::Get().RegisterListener(
                    RechargeDurationTag,
                    this,
                    n"HandleSkillCooldownEvent",
                    FLyraInteractionDurationMessage()
                );
            }
        }

        // 监听大招次数变更事件
        if (UltChargeChangedTag.IsValid())
        {
            if (UGameplayMessageSubsystem::HasInstance(this))
            {
                UltiChargesHandle = UGameplayMessageSubsystem::Get().RegisterListener(
                    UltChargeChangedTag,
                    this,
                    n"HandleUltiSkillChargesEvent",
                    FNeonSkillBarUltChargesChangedMessage()
                );
            }
        }
    }

    // 处理技能激活消息
    UFUNCTION()
    void HandleSkillActivateEvent(FGameplayTag InTag, FNeonMessageWithBool InData)
    {
        if (IsValid(InData.Instigator) && InData.Instigator==GetOwningPlayerPawn())
        {
            // 控制激活控件动画显隐
            SetSkillActiveState(InData.bFlag);

            if (bIsUltiWidget)
            {
                // 循环判断逻辑, 判断玩家是否已装载战略大招
                SetLoopCheckActiveAnim(InData.bFlag);
            }
        }
    }

    void SetLoopCheckActiveAnim(bool bEquip)
    {
        if (bEquip)
        {
            LoopCheckAnimHanlder = System::SetTimerByName(this, n"LoopCheckCallback", 2.0f, bLooping = true);
        }
        else
        {
            // 清理定时器
            System::ClearAndInvalidateTimerHandle(LoopCheckAnimHanlder);
        }
    }

    // 循环检测函数
    UFUNCTION()
    void LoopCheckCallback()
    {
        UNeonSkillBarComponent SkillBarComp = UNeonSkillBarComponent::FindSkillBarComp(GetOwningPlayer());
        if (IsValid(SkillBarComp))
        {
            if (!SkillBarComp.IsEquipUltiSkill())
            {
                // 大招已卸载
                SetSkillActiveState(false);
                System::ClearAndInvalidateTimerHandle(LoopCheckAnimHanlder);
            }
        }
    }

    // 处理充能技能次数改变消息
    UFUNCTION()
    void HandleSkillChargeChangeEvent(FGameplayTag InTag, FNeonAbilityChargeChangedMessage InData)
    {
        RefreshChargeTimes(InData.NewChargeCount);
    }

    // 处理技能冷却/充能恢复消息: TAG_Neon_SkillBar_Message_UltChargesRechargeDuration
    UFUNCTION()
    void HandleSkillCooldownEvent(FGameplayTag InTag, FLyraInteractionDurationMessage InData)
    {
        float Duration = InData.Duration;
        float ElapsedTime = InData.ElapsedTime;
        if (Duration > 0.0f)
        {
            ElapsedCooldownTime = ElapsedTime;
            CooldownDuration = Duration;
            SetCooldownState(true);
            StartTimestamp = GetWorld().GetTimeSeconds();
        }
        else if (Duration == 0.0f)
        {
            SetCooldownState(false);
            RefreshCooldownProgress(1.0f);
        }
    }

    // 处理大招技能次数变更消息
    UFUNCTION()
    void HandleUltiSkillChargesEvent(FGameplayTag InTag, FNeonSkillBarUltChargesChangedMessage InData)
    {
        TextBlock_UltCharges.SetText(FText::FromString(f"{InData.CurUltChargesRemaining}"));
        if (InData.bIsUltChargeRecharged)
        {
            PlayAnimationByAS();
        }
    }

    // 刷新充能次数
    void RefreshChargeTimes(int32 ChargeCount)
    {
        bool bAmountSizeBoxVisible = Amount_Box.IsVisible();
        if (!bAmountSizeBoxVisible)
        {
            Amount_Box.SetVisibility(ESlateVisibility::HitTestInvisible);
        }
        TextBlock_UltCharges.SetText(FText::FromString(f"{ChargeCount}"));
    }
// #endregion ListenMesages

    // 播放控件动画
    UFUNCTION(BlueprintEvent, BlueprintCallable)
    void PlayAnimationByAS()
    {
    }

    // 初始化大招次数
    void InitUltimateCharges()
    {
        // 判断是否为战略大招
        if (!bIsUltiWidget)
        {
            return;
        }
        UNeonSkillBarComponent SkillBarComp = UNeonSkillBarComponent::FindSkillBarComp(GetOwningPlayer());
        if (IsValid(SkillBarComp))
        {
            // 由于时序问题, OnRep函数可能发生在UI初始化之前, 所以这里也需要手动设置一下次数显示
            int32 Charges = SkillBarComp.GetTotalUltChargesRemaining();
            TextBlock_UltCharges.SetText(FText::FromString(f"{Charges}"));

            // 如果此时客户端能拿到>0的值，那么说明BroadcastStartRechargeUltChargeDuration已经被调用了一次，需要一开始就恢复次数
            float ChargeDuration = SkillBarComp.GetUltChargeAutoRechargeTime();
            SkillBarComp.BroadcastStartRechargeUltChargeDuration(ChargeDuration);
        }
    }

    // 通知GA侧UI已初始化完成
    void NotifyAbilityUIReady()
    {
        if (UGameplayMessageSubsystem::HasInstance(this))
        {
            // 传入ChargeChangeEventTag作为标识, 通知对应GA侧UI已准备好
            FLyraVerbMessage VerbMessage;
            VerbMessage.Verb = _SkillCommonData.ChargeChangeEventTag;

            UGameplayMessageSubsystem::Get().BroadcastMessage(
                GameplayTags::Event_Skill_NotifyUIReady,
                VerbMessage
            );
        }
        
    }
}