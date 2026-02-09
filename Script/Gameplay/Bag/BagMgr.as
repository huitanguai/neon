class UBagMgr : UScriptWorldSubsystem
{
//scriptsystembase
    TArray<FGameplayMessageListenerHandle> HandleList;

    TArray<FMsgBoxData> MsgBoxDataList;
    FMsgBoxData CurMsgBoxData;

    int32 OpenItemWheelTime = 500;

    int64 ItemWheelTime = 0;
    FKey ItemWheelInKey;

    UFUNCTION(BlueprintOverride)
    void Initialize()
    {
        
    }

    void AddEvent()
    {
        RemoveEvent();
        TaskUtil::BindKey(this,n"InputkeyFuc");
        FGameplayMessageListenerHandle Handle1 = UGameplayMessageSubsystem::Get().RegisterListener(GameplayTags::Event_Player_OnDeathStarted,this,n"OnDeathStarted",FLyraVerbMessage());
        HandleList.Add(Handle1);

        FGameplayMessageListenerHandle Handle2 = UGameplayMessageSubsystem::Get().RegisterListener(GameplayTags::MessageTag_HUD_PlayerBeHurt,this,n"PlayerBeHurt",FHUDPlayerBeHurtMessage());
        HandleList.Add(Handle2);

        const UNeonItemGlobalGameSetting ItemGlobalGameSetting = UNeonItemGlobalGameSetting.GetDefaultObject();
        if(nullptr != ItemGlobalGameSetting)
        {
            OpenItemWheelTime = ItemGlobalGameSetting.OpenItemWheelTime;
        }
    }

    void RemoveEvent()
    {
        TaskUtil::UnBindKey(this,n"InputkeyFuc");
        UGameplayMessageSubsystem GPMSubSystem = UGameplayMessageSubsystem::Get();
        if(IsValid(GPMSubSystem))
        {
            for(auto KeyValue : HandleList)
            {
                UGameplayMessageSubsystem::Get().UnregisterListener(KeyValue);
            }
        }
        HandleList.Empty();
    }

    
    UFUNCTION(BlueprintOverride)
    void Deinitialize()
    {
        RemoveEvent();
    }

    UFUNCTION()
    void InputkeyFuc(FKey InKey, EInputEvent InInputEvent)
    {
        
        if(InKey == EKeys::Escape && InInputEvent == EInputEvent::IE_Released)
        {
            if(ViewUtil::IsShowWnd(GameMainWndName::BagSharedDetailsPanel))
            {
                ViewUtil::HideWnd(GameMainWndName::BagSharedDetailsPanel);
                OpenBag();
                return;
            }

            CloseBagPanel();
        }
        if (InKey == EKeys::Tab && InInputEvent == EInputEvent::IE_Released)
        {
            //共享背包详情UI
            if(ViewUtil::IsShowWnd(GameMainWndName::BagSharedDetailsPanel))
            {
                ViewUtil::HideWnd(GameMainWndName::BagSharedDetailsPanel);
                return;
            }

            //结算UI
            if(ViewUtil::IsShowWnd(GameMainWndName::Task_FinishCountUI))
            {
                return;
            }
            if(ViewUtil::IsShowWnd(GameMainWndName::Task_FinishCountListUI))
            {
                return;
            }
            
            //瞄准时关闭背包
            if (ViewUtil::IsShowWnd(GameMainWndName::BagPanel))
            {
                //CloseBagPanel();
                BagUtil::CloseBag();
            }
            else
            {  
                //OpenBag();
                BagUtil::OpenBag();
            }
        }
        else if ((InKey == EKeys::R || InKey == EKeys::Three || InKey == EKeys::Four) && InInputEvent == EInputEvent::IE_Pressed)
        {
            ItemWheelInKey = InKey;
            ItemWheelTime = TaskUtil::GetServerMillTime();
        }
        else if((InKey == EKeys::R || InKey == EKeys::Three || InKey == EKeys::Four) && InInputEvent == EInputEvent::IE_Released)
        {
            if (InKey == EKeys::R && ItemWheelTime > 0)
            {
                //短按 R
                ALyraPlayerController PlayerController = TaskUtil::GetPlayerController();
                if (PlayerController != nullptr)
                {
                    ULyraAbilitySystemComponent LyraAbilitySystemComponent =  PlayerController.GetLyraAbilitySystemComponent();
                    if (LyraAbilitySystemComponent != nullptr)
                    {
                        LyraAbilitySystemComponent.SendGameplayEvent(GameplayTags::TriggerTag_Hero_Action_Weapon_Reload, FGameplayEventData());
                    }
                }
                
            }else if (InKey == EKeys::Three && ItemWheelTime > 0)
            {
                UBackpackComponent BackpackComponent = BagUtil::GetBackpackComponent(BagUtil::GetLyraPlayerState());
                BackpackComponent.EquipmentGrenade();
            }
            else if (InKey == EKeys::Four && ItemWheelTime > 0)
            {
                // 短按4键, 尝试激活GA
                ALyraCharacter Character = TaskUtil::GetLyraCharacter();
                if (Character != nullptr)
                {   
                    ULyraAbilitySystemComponent LyraAbilitySystemComponent = Character.GetLyraAbilitySystemComponent();
                    if (LyraAbilitySystemComponent != nullptr)
                    {
                        // 发送GameplayEvent, 在GA的Ability Triggers设置监听
                        LyraAbilitySystemComponent.SendGameplayEvent(GameplayTags::TriggerTag_Hero_Action_Interact_Item_Use, FGameplayEventData());
                    }
                }
            }
            ItemWheelTime = 0;
            CloseItemWheel();
        }
        else if ((InKey == EKeys::LeftCommand || InKey == EKeys::Tab || InKey == EKeys::LeftAlt || InKey == EKeys::RightAlt) && InInputEvent == EInputEvent::IE_Pressed)
        {
            CloseItemWheel();
        }
        
    }

    UFUNCTION(BlueprintOverride)
    void Tick(float DeltaTime)
    {
        if (ItemWheelTime != 0)
        {
            // 当长按的时间超过阈值, 打开轮盘
            if (TaskUtil::GetServerMillTime() > ItemWheelTime + OpenItemWheelTime)
            {
                ItemWheelTime = 0;
                OpenItemWheel();
            }
        }
    }

    void OpenBag()
    {
        bool bCanOpen = CanOpenBag();
        if(bCanOpen) 
        {
            ViewUtil::ShowWnd(GameMainWndName::BagPanel);
            UAkAudioEvent Event = Cast<UAkAudioEvent>(LoadObject(this, "/Game/WwiseAudio/Events/Default_Work_Unit/UI/Pack/ui_pack_open.ui_pack_open"));
            AkGameplay::PostEvent(Event, nullptr, 0);
        }
    }

    bool CanOpenBag()
    {
        bool bCan = true;
        bool bIsDeath = BagUtil::PlayerIsDeath();
        ETaskStage TaskStage = TaskUtil::GetTaskStage();
        if(bIsDeath || TaskStage == ETaskStage::Other || TaskStage == ETaskStage::Video || TaskStage == ETaskStage::EndUI) 
        {
           bCan = false;
        }
        return bCan;
    }

    void CloseBagPanel()
    {
        if(ViewUtil::IsShowWnd(GameMainWndName::BagPanel))
        {
            ViewUtil::HideWnd(GameMainWndName::BagPanel);
            UAkAudioEvent Event = Cast<UAkAudioEvent>(LoadObject(this, "/Game/WwiseAudio/Events/Default_Work_Unit/UI/Pack/ui_pack_close.ui_pack_close"));
            AkGameplay::PostEvent(Event, nullptr, 0);
        }
    }

    // 打开轮盘UI
    void OpenItemWheel()
    {
        //检查是否倒地,倒地后不能打标记
        ALyraPlayerController PlayerController = TaskUtil::GetPlayerController();
        if(PlayerController !=nullptr)
        {
            APawn Pawn = PlayerController.GetControlledPawn();
            if(IsValid(Pawn))
            {
                ULyraHealthComponent HealthComp = ULyraHealthComponent::FindHealthComponent(Pawn);
                if(IsValid(HealthComp) && HealthComp.IsDowned()) 
                {
                    Log("UBagMgr OpenItemWheel Local Pawn IsDowned, Can't OpenItemWheel!");
                    return;
                }
            }
        }
        
        // 初始化物品列表
        TArray<UBackpackItemEntry> ItemList;
        ItemList.Empty();

        UBackpackComponent BackpackComponent = BagUtil::GetBackpackComponent(BagUtil::GetLyraPlayerState());
        if (BackpackComponent == nullptr)
        {
            return;
        }

        if (ItemWheelInKey == EKeys::R)
        {   
            //获取背包中所有武器弹药
            ALyraCharacter LyraCharacter = TaskUtil::GetLyraCharacter();
            TArray<int32> BulletList = Neon::GetCurrentActiveWeaponBulletItemIDList(LyraCharacter);
            TMap<int32,int32> BulletMap;
            BulletMap.Empty();
            for (auto KeyValue : BulletList)
            {
                BulletMap.Add(KeyValue,KeyValue);
            }
            BackpackComponent.GetBagItemEntryListByType(EItemSourceType::Type_LightBulletBag, EItemDetailType::Small_Weapon_Bullet, ItemList);
            BackpackComponent.GetBagItemEntryListByType(EItemSourceType::Type_HeavyBulletBag, EItemDetailType::Heavy_Weapon_Bullet, ItemList);
            for(int32 i = ItemList.Num() -1; i >= 0; --i)
            {
                int32 ItemID = ItemList[i].GetItemID();
                if (!BulletMap.Contains(ItemID))
                {
                    ItemList.RemoveAt(i);
                }
            }
        }
        else if (ItemWheelInKey == EKeys::Three)
        {   
            //获取背包中所有投掷物(个人+共享)
            BackpackComponent.GetBagItemEntryListByType(EItemSourceType::Type_Bag, EItemDetailType::Throwable_Weapon, ItemList);
            BackpackComponent.GetBagItemEntryListByType(EItemSourceType::Type_SharedBag, EItemDetailType::Throwable_Weapon, ItemList);
        }
        else if (ItemWheelInKey == EKeys::Four)
        {   
            //获取背包中所有回血道具(个人+共享)
            BackpackComponent.GetBagItemEntryListByType(EItemSourceType::Type_Bag, EItemDetailType::Basic_CureHp, ItemList);
            BackpackComponent.GetBagItemEntryListByType(EItemSourceType::Type_SharedBag, EItemDetailType::Basic_CureHp, ItemList);

            //获取背包中ItemID前缀为50502的战术道具(个人+共享)
            BackpackComponent.GetBagItemEntryListByTypeWithFilter(EItemSourceType::Type_Bag, EItemDetailType::Tactics_Supply, 50502, ItemList);
            BackpackComponent.GetBagItemEntryListByTypeWithFilter(EItemSourceType::Type_SharedBag, EItemDetailType::Tactics_Supply, 50502, ItemList);
        }

        //物品列表
        if (ItemList.Num() >0 )
        {
            UItemWheelWndData WndData = Cast<UItemWheelWndData>(ViewUtil::GetOrCreateWndData(GameMainWndName::ItemWheelPanel));
            WndData.ItemWheelInKey = ItemWheelInKey;
            WndData.ItemList = ItemList;
            ViewUtil::ShowWnd(GameMainWndName::ItemWheelPanel);
        }
    }

    void CloseItemWheel()
    {
        UItemWheelPanelWnd wheelPanelWnd= Cast<UItemWheelPanelWnd>(ViewUtil::GetWnd(GameMainWndName::ItemWheelPanel));
        if(nullptr != wheelPanelWnd)
        {
            wheelPanelWnd.CloseUI();
        }
    }

    UFUNCTION()
    void OnDeathStarted(FGameplayTag GameTag,FLyraVerbMessage Message)
    {
        ALyraCharacter Character = Cast<ALyraCharacter>(Message.Instigator);
        if(Character != nullptr)
        {
            ALyraPlayerState PlayerState = Character.GetLyraPlayerState();
            if(PlayerState != nullptr)
            {
                int64 PlayerUID = PlayerState.GetPlayerUID();
                if(PlayerUID == TaskUtil::GetMyPlayerUID())
                {
                    CloseBagPanel();
                } 
            }
        }
    }

    UFUNCTION()
    void PlayerBeHurt(FGameplayTag GameTag,FHUDPlayerBeHurtMessage PlayerBeHurtMessage)
    {
        CloseBagPanel();
    }

    void ShowMsg(FMsgBoxData& MsgBoxData)
    {
        bool bCanAdd = true;
        if(!MsgBoxData.OnlyOneType.IsEmpty())
        {
            if(CurMsgBoxData.bIsDoing && CurMsgBoxData.OnlyOneType.Equals(MsgBoxData.OnlyOneType))
            {
                bCanAdd = false;
            }else if(MsgBoxDataList.Num() > 0)
            {
                for(auto KeyValue : MsgBoxDataList)
                {
                    if(KeyValue.OnlyOneType.Equals(MsgBoxData.OnlyOneType))
                    {
                        bCanAdd = false;
                        break;
                    }
                }
            }
        }

        if(bCanAdd)
        {
            MsgBoxDataList.Add(MsgBoxData);
        }
        if(!CurMsgBoxData.bIsDoing)
        {
            ShowNextMsg();
        }
       
    }

    void ShowNextMsg()
    {
        CurMsgBoxData.bIsDoing = false;
        if(MsgBoxDataList.Num() > 0)
        {
            CurMsgBoxData = MsgBoxDataList[0];
            CurMsgBoxData.bIsDoing = true;
            MsgBoxDataList.RemoveAt(0);

            if(!UNeonUIMgr::Get().IsInWorkingState()) // ui系统已销毁，不应该再显示下一条。
            {
                return;
            }

            auto WndMgr = UNeonClientSysMgr::Get().GameMainWndMgr;
            auto CreatedWndData = WndMgr.GetOrCreateWndData(GameMainWndName::MsgBox);
            auto WndData = Cast<UMSGWndData>(CreatedWndData);
            WndData.MsgBoxData = CurMsgBoxData;
            WndMgr.HideWnd(GameMainWndName::MsgBox);
            WndMgr.ShowWndAsync(GameMainWndName::MsgBox);
        }
    }

    bool HasMsgOnlyOneType(FString OnlyOneType)
    {
        bool bBackData = false;
        if(CurMsgBoxData.bIsDoing && CurMsgBoxData.OnlyOneType.Equals(OnlyOneType))
        {
            bBackData = true;
        }else if(MsgBoxDataList.Num() > 0)
        {
            for(auto KeyValue : MsgBoxDataList)
            {
                if(KeyValue.OnlyOneType.Equals(OnlyOneType))
                {
                    bBackData = true;
                    break;
                }
            }
        }
        return bBackData;
    }

    void ClearMsgBoxData()
    {
        MsgBoxDataList.Empty();
    }
}
