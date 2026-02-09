UCLASS()
class UBagItem:UUserWidget
{
    UPROPERTY(BindWidget)
    UItemSlot WBP_Com_Frame_ItemGrid;

    UPROPERTY(BindWidget)
    UCanvasPanel FrameSelect;

    UPROPERTY(BindWidget)
    UCanvasPanel FrameDisable;
    
    UPROPERTY(BindWidget)
    UCanvasPanel DargClip;

    UPROPERTY(BindWidget)
    UCanvasPanel FrameDecoNor;

    UPROPERTY(BindWidget)
    UCanvasPanel FrameDecoRight;

    UPROPERTY(BindWidget)
    UCanvasPanel FrameDecoLeft;

    UBackpackItemEntry ItemEntry = nullptr;
    EItemFromtype FromType;
    int32 Index;
    int32 SelectIndex;

    bool bIsPressed = false;
    bool bIsRightPressed = false;
    FVector2D PressPosition;

    TArray<FGameplayMessageListenerHandle> HandleList;

    private TSet<EItemFromtype> _BagItemFromType; //背包类型集合
    private TMap<EItemFromtype, EItemSourceType> _BagItemFrom2SourceDic;//个人背包与共享背包枚举映射

    bool bWaitShowSimpleTip = false;
    int64 ShowSimpleTipTime = 0;

    int64 MouseButtonDownTime = 0;
    // 修改双击 OnMouseButtonDown 只触发一次
    int64 CheckDoubleClickTime = 0;

    int64 ShowTime = 0;

    bool Hasload = false;

    int64 DelayTime = 0;

    int64 OwnerPlayerUID = 0;//拥有者UID

    int64 LocalPlayerUID = 0;//本地玩家UID

    bool HasPlayAnimInactive = false;

    int32 SearchAudioEventID = 0;

    float AnimLoadingTime = -1.f;

    UFUNCTION(BlueprintOverride)
    void Construct()
    {
        RegisterEvent();

        _BagItemFromType.Add(EItemFromtype::TYPE_BAG);
        _BagItemFromType.Add(EItemFromtype::TYPE_SHAREDBAG);

        _BagItemFrom2SourceDic.Add(EItemFromtype::TYPE_BAG, EItemSourceType::Type_Bag);
        _BagItemFrom2SourceDic.Add(EItemFromtype::TYPE_SHAREDBAG, EItemSourceType::Type_SharedBag);

        LocalPlayerUID = BagUtil::GetMyPlayerUID();
    }

    UFUNCTION(BlueprintOverride)
    void Destruct()
    {
        UnRegisterEvent();
    }
    
    void RegisterEvent()
    {
        if(HandleList.Num() == 0)
        {
            FGameplayMessageListenerHandle Handle1 = UGameplayMessageSubsystem::Get().RegisterListener(GameplayTags::Event_Bag_BagItemSelect,this,n"OnEventSelect",FBagItemSelect());
            FGameplayMessageListenerHandle Handle2 = UGameplayMessageSubsystem::Get().RegisterListener(GameplayTags::Event_Bag_BagItemEndDarg,this,n"BagItemEndDarg",FBagItemDargData());
            FGameplayMessageListenerHandle Handle3 = UGameplayMessageSubsystem::Get().RegisterListener(GameplayTags::Event_Bag_BagItemMoveDarg,this,n"BagItemMoveDarg",FBagItemDargData());
            FGameplayMessageListenerHandle Handle4 = UGameplayMessageSubsystem::Get().RegisterListener(GameplayTags::MessageTag_Backpack_ItemChanged,this,n"OnItemChanged",FBackpackItemChangeMessage());
            HandleList.Add(Handle1);
            HandleList.Add(Handle2);
            HandleList.Add(Handle3);
            HandleList.Add(Handle4);
        }
    }

    void UnRegisterEvent()
    {
        UGameplayMessageSubsystem GPMSubSystem = UGameplayMessageSubsystem::Get();
        if(IsValid(GPMSubSystem))
        {
            for(auto KeyValue : HandleList)
            {
                UGameplayMessageSubsystem::Get().UnregisterListener(KeyValue);
            }
        }
        HandleList.Empty();

        ItemEntry = nullptr;
    }

    void OnCustomRelease()
    {
        ShowTime = 0;
        DelayTime = 0;
        AnimLoadingTime = -1.f;
        Hasload = false;
        HasPlayAnimInactive = false;
        WBP_Com_Frame_ItemGrid.StopAllAnimations();
        SetRenderOpacity(1);
		if (SearchAudioEventID != 0)
		{
			Neon::StopSoundEvent(SearchAudioEventID);
			SearchAudioEventID = 0;
		}

        UnRegisterEvent();
    }

    UFUNCTION()
    void SetData(UBackpackItemEntry M_ItemEntry, int32 M_Index, int32 M_SelectIndex, EItemFromtype M_FromType, int64 M_ShowTime = 0, int64 M_delayTime = 0, int64 M_PlayerUID = 0)
    {
        RegisterEvent();
        ItemEntry = M_ItemEntry;
        Index = M_Index;
        SelectIndex = M_SelectIndex;
        FromType = M_FromType;
        ShowTime = M_ShowTime;
        DelayTime = M_delayTime;
        OwnerPlayerUID = M_PlayerUID == 0 ? LocalPlayerUID : M_PlayerUID;//Item拥有者，默认本地玩家
        
        if(ItemEntry == nullptr)
        {
            ViewUtil::SetActive(WBP_Com_Frame_ItemGrid,false);
        }else
        {
            WBP_Com_Frame_ItemGrid.SetData(ItemEntry,FromType,false);
            ViewUtil::SetActive(WBP_Com_Frame_ItemGrid,true);
        }
        ViewUtil::SetActive(DargClip,false);
        ShowItemSelect();

        int64 CurTime = TaskUtil::GetServerMillTime();
        if(ShowTime > CurTime && !HasPlayAnimInactive)
        {
            WBP_Com_Frame_ItemGrid.PlayAnimation(WBP_Com_Frame_ItemGrid.AnimInactive, 0, 0, EUMGSequencePlayMode::Forward, 1, true);
            HasPlayAnimInactive = true;
            SetRenderOpacity(1);
        }
        CheckShowItem();

        SetDecoShow();
    }

    void CheckShowItem()
    {
        if(ShowTime > 0)
        {  
            int64 CurTime = TaskUtil::GetServerMillTime();
            if(CurTime < ShowTime)
            {
                
            }
            else if(CurTime < ShowTime + DelayTime)
            {
                float CurRenderOpacity =  this.GetRenderOpacity();
                if(!Hasload && 0 != DelayTime)
                {
                    SetRenderOpacity(1);
                    Hasload = true;
                    WBP_Com_Frame_ItemGrid.StopAnimation(WBP_Com_Frame_ItemGrid.AnimInactive);
                    // UnbindAllFromAnimationFinished(WBP_Com_Frame_ItemGrid.AnimLoadingGlitch);
                    // FWidgetAnimationDynamicEvent InDelegate;
                    // InDelegate.BindUFunction(this,n"OnPlayAnimLoading");
                    // WBP_Com_Frame_ItemGrid.BindToAnimationFinished(WBP_Com_Frame_ItemGrid.AnimLoadingGlitch, InDelegate);
                    // float AnimTime = WBP_Com_Frame_ItemGrid.AnimLoadingGlitch.GetEndTime() - WBP_Com_Frame_ItemGrid.AnimLoadingGlitch.GetStartTime();
                    // float speed = AnimTime * 1000.f / DelayTime;
                    // int64 RemainDelayTime = ShowTime + DelayTime - CurTime;
                    AnimLoadingTime = DelayTime /  1000.f;
                    WBP_Com_Frame_ItemGrid.PlayAnimation(WBP_Com_Frame_ItemGrid.AnimLoadingGlitch, 0, 0, EUMGSequencePlayMode::Forward, 1.0, true);
                    
                    TSoftObjectPtr<UAkAudioEvent> SearchAudioInBox = GetSearchAudioEvent();
                    if(!SearchAudioInBox.IsNull())
                    {
                       UAkAudioEvent Sound = Cast<UAkAudioEvent>(SearchAudioInBox.ToSoftObjectPath().TryLoad());
                        if(nullptr != Sound) 
                        {
                            SearchAudioEventID = AkGameplay::PostEvent(Sound, nullptr, 0, FOnAkPostEventCallback());
                        }
                        //AkGameplay::PostEvent(SearchAudioInBox.Get(), nullptr, 0, FOnAkPostEventCallback());
                    }
                }
            }
        }
        else
        {
            this.SetRenderOpacity(1);
        }
        
    }

    //设置边角线显示
    void SetDecoShow()
    {
        int32 DecoIndex = (Index + 1) % 5;
        ViewUtil::SetActive(FrameDecoNor, DecoIndex > 0);
        ViewUtil::SetActive(FrameDecoRight, DecoIndex == 0);
        ViewUtil::SetActive(FrameDecoLeft, DecoIndex == 1);
    }

    float GetAnimInactiveTime()
    {
        return WBP_Com_Frame_ItemGrid.AnimInactive.GetEndTime() - WBP_Com_Frame_ItemGrid.AnimInactive.GetStartTime();
    }

    TSoftObjectPtr<UAkAudioEvent> GetSearchAudioEvent()
    {   
        if(nullptr == ItemEntry) return nullptr;
        FTableCfg_Item ItemConfig = FTableCfg_Item();
        bool HasGet = Neon::GetFItemConfigByItemID( ItemEntry.GetItemID(), ItemConfig);
        if(!HasGet) return nullptr; 
        
        UItemTableMgr TableMgr = UItemTableMgr::Get();
        if(nullptr == TableMgr) return nullptr;
        FItemQualityLoadingConfig ItemQualityLoadingData;
        bool bHas = TableMgr.GetItemQualityLoadingCfg(ItemQualityLoadingData);  
        if(!bHas)
        {
            return nullptr;
        }

        if(!ItemQualityLoadingData.ItemQualityLoadingConfig.Contains(ItemConfig.Quality))
        {
            return nullptr;
        }
       return ItemQualityLoadingData.ItemQualityLoadingConfig[ItemConfig.Quality].SearchAudioInBox;
    }


    TSoftObjectPtr<UAkAudioEvent> GetLoadingAudioEvent()
    {
        if(nullptr == ItemEntry) return nullptr;
        FTableCfg_Item ItemConfig = FTableCfg_Item();
        bool HasGet = Neon::GetFItemConfigByItemID( ItemEntry.GetItemID(), ItemConfig);
        if(!HasGet) return nullptr; 
        
        UItemTableMgr TableMgr = UItemTableMgr::Get();
        if(nullptr == TableMgr) return nullptr;
        FItemQualityLoadingConfig ItemQualityLoadingData;
        bool bHas = TableMgr.GetItemQualityLoadingCfg(ItemQualityLoadingData);  
        if(!bHas)
        {
            return nullptr;
        }

        if(!ItemQualityLoadingData.ItemQualityLoadingConfig.Contains(ItemConfig.Quality))
        {
            return nullptr;
        }
       return ItemQualityLoadingData.ItemQualityLoadingConfig[ItemConfig.Quality].LoadingAudioInBox;
    }

    TSoftObjectPtr<UAkAudioEvent> GetInbagAudioEvent(int32 ItemID)
    {
        FItemData ItemData = FItemData();
        bool HasGet = Neon::GetFItemDataByItemID( ItemID, ItemData);
        if(!HasGet) return nullptr; 
        
        return ItemData.PickedUpSound;
    }

    UFUNCTION()
    void OnPlayAnimLoading()
    {
        WBP_Com_Frame_ItemGrid.StopAnimation(WBP_Com_Frame_ItemGrid.AnimLoadingGlitch);
        if(!Hasload) return;
		if (SearchAudioEventID != 0)
		{
			Neon::StopSoundEvent(SearchAudioEventID);
			SearchAudioEventID = 0;
		}
        PlayAnimationByItemQuality();
        ShowTime = 0;
        TSoftObjectPtr<UAkAudioEvent> LoadingAudioInBox = GetLoadingAudioEvent();
        if(!LoadingAudioInBox.IsNull())
        {
            UAkAudioEvent Sound = Cast<UAkAudioEvent>(LoadingAudioInBox.ToSoftObjectPath().TryLoad());
            if(nullptr != Sound) 
            {
                AkGameplay::PostEvent(Sound, nullptr, 0, FOnAkPostEventCallback());
            }
            //AkGameplay::PostEvent(LoadingAudioInBox.Get(), nullptr, 0, FOnAkPostEventCallback());
        }
    }

    void PlayAnimationByItemQuality()
    {
        if(nullptr == ItemEntry) return;
        FTableCfg_Item ItemConfig = FTableCfg_Item();
        bool HasGet = Neon::GetFItemConfigByItemID( ItemEntry.GetItemID(), ItemConfig);
        if(!HasGet) return;
        
        UItemTableMgr TableMgr = UItemTableMgr::Get();
        if(nullptr == TableMgr) return;
        FItemQualityLoadingConfig ItemQualityLoadingData;
        bool bHas = TableMgr.GetItemQualityLoadingCfg(ItemQualityLoadingData);  
        if(!bHas)
        {
            return;
        }

        if(!ItemQualityLoadingData.ItemQualityLoadingConfig.Contains(ItemConfig.Quality))
        {
            return;
        }
        EItemAnimLoad ItemAnimLoad = ItemQualityLoadingData.ItemQualityLoadingConfig[ItemConfig.Quality].ItemAnimLoad;
        FWidgetAnimationDynamicEvent InDelegate;
        InDelegate.BindUFunction(this,n"OnPlayAnimLoad");
		switch (ItemAnimLoad)
        {
            case EItemAnimLoad::AnimLoadNormal:
                UnbindAllFromAnimationFinished(WBP_Com_Frame_ItemGrid.AnimLoadNormal);
                WBP_Com_Frame_ItemGrid.BindToAnimationFinished(WBP_Com_Frame_ItemGrid.AnimLoadNormal, InDelegate);
                WBP_Com_Frame_ItemGrid.PlayAnimation(WBP_Com_Frame_ItemGrid.AnimLoadNormal, 0, 1, EUMGSequencePlayMode::Forward, 1, true);
                break;
            case EItemAnimLoad::AnimLoadModerate:
                UnbindAllFromAnimationFinished(WBP_Com_Frame_ItemGrid.AnimLoadModerate);
                WBP_Com_Frame_ItemGrid.BindToAnimationFinished(WBP_Com_Frame_ItemGrid.AnimLoadModerate, InDelegate);
                WBP_Com_Frame_ItemGrid.PlayAnimation(WBP_Com_Frame_ItemGrid.AnimLoadModerate, 0, 1, EUMGSequencePlayMode::Forward, 1, true);
                break;
            case EItemAnimLoad::AnimLoadPremium2:
                UnbindAllFromAnimationFinished(WBP_Com_Frame_ItemGrid.AnimLoadPremium2);
                WBP_Com_Frame_ItemGrid.BindToAnimationFinished(WBP_Com_Frame_ItemGrid.AnimLoadPremium2, InDelegate);
                WBP_Com_Frame_ItemGrid.PlayAnimation(WBP_Com_Frame_ItemGrid.AnimLoadPremium2, 0, 1, EUMGSequencePlayMode::Forward, 1, true);
                break;
            case EItemAnimLoad::AnimLoadPremium:
                UnbindAllFromAnimationFinished(WBP_Com_Frame_ItemGrid.AnimLoadPremium);
                WBP_Com_Frame_ItemGrid.BindToAnimationFinished(WBP_Com_Frame_ItemGrid.AnimLoadPremium, InDelegate);
                WBP_Com_Frame_ItemGrid.PlayAnimation(WBP_Com_Frame_ItemGrid.AnimLoadPremium, 0, 1, EUMGSequencePlayMode::Forward, 1, true);
                break;
            default:
                break;
        }
    }

    UFUNCTION()
    void OnPlayAnimLoad()
    {
        
    }


    UFUNCTION(BlueprintOverride)
    void Tick(FGeometry MyGeometry, float InDeltaTime)
    {
        if(ShowTime > 0)
        {
            CheckShowItem();
            if(AnimLoadingTime > 0.f)
            {
                AnimLoadingTime -= InDeltaTime;
                if(AnimLoadingTime <= 0.f)
                {
                    OnPlayAnimLoading();
                    AnimLoadingTime = -1.f;
                }
            }
        }

    }

//# region 鼠标操作事件
    UFUNCTION(BlueprintOverride)
    void OnMouseEnter(FGeometry InGeometry, FPointerEvent InMouseEvent)
    {
        // Log(f"UBagItem OnMouseEnter{Index}");
        bWaitShowSimpleTip = true;
        ShowSimpleTipTime = TaskUtil::GetServerMillTime();
    }

    UFUNCTION(BlueprintOverride)
    void OnMouseLeave(FPointerEvent InMouseEvent)
    {
        // Log(f"UBagItem OnMouseLeave{Index}");
        bWaitShowSimpleTip = false;
        ShowSimpleTipTime = 0;
        BagUtil::HideItemTips();
    }

    UFUNCTION(BlueprintOverride)
    FEventReply OnMouseButtonDown(FGeometry InGeometry, FPointerEvent InMouseEvent)
    {
        FEventReply BackData;
        // Log(f"UBagItem OnMouseButtonDown{Index}");
        if(InMouseEvent.IsMouseButtonDown(EKeys::LeftMouseButton) && !ShoulDisableInteractItem())
        {
            if(MouseButtonDownTime > 0)
            {
                if(MouseButtonDownTime + 400 > TaskUtil::GetServerMillTime())
                {
                    bIsPressed = false;
                    MouseButtonDownTime = 0;
                    CheckDoubleClickTime = 0;
                    OnLeftDoubleClick();
                    return BackData;
                }
            }
            PressPosition = BagUtil::GetPixelPosition(InGeometry,InMouseEvent);
            bIsPressed = true;
            MouseButtonDownTime = TaskUtil::GetServerMillTime();
        }else if(InMouseEvent.IsMouseButtonDown(EKeys::RightMouseButton))
        {
            bIsRightPressed = true;
        }
        

        return BackData;
    }

    UFUNCTION(BlueprintOverride)
    FEventReply OnMouseMove(FGeometry InGeometry, FPointerEvent InMouseEvent)
    {
        FEventReply BackData;
        // Log(f"UBagItem OnMouseMove{Index}");
        if(bIsPressed && ItemEntry != nullptr && !ShoulDisableInteractItem())
        {
            FVector2D CurPosition = BagUtil::GetPixelPosition(InGeometry,InMouseEvent);
            float Len = CurPosition.Distance(PressPosition);
            if(Len > 10)
            {
                bIsPressed = false;
                FBagItemDargData BagItemDargData;
                BagItemDargData.FromType = FromType;
                BagItemDargData.Index = Index;
                BagItemDargData.ItemEntry = ItemEntry;
                BagItemDargData.Position = CurPosition;
                BagItemDargData.MouseInfo = InMouseEvent;
                BagItemDargData.DropItem = this;
                BagItemDargData.bNeedBack = true;

                UBagDragItemWndData DragItemData = Cast<UBagDragItemWndData>(ViewUtil::GetOrCreateWndData(GameMainWndName::DragItem));
                DragItemData.ItemEntry = ItemEntry;
                DragItemData.FromType = FromType;
                DragItemData.DefaultPosition = CurPosition;
                ViewUtil::ShowWnd(GameMainWndName::DragItem);

                SetStartDarg(true);
                UGameplayMessageSubsystem::Get().BroadcastMessage(GameplayTags::Event_Bag_BagItemStartDarg,BagItemDargData);
                FBagItemSelect BagItemSelect;
                BagItemSelect.FromType = FromType;
                BagItemSelect.SelectIndex = -1;
                BagItemSelect.OwnerPlayerUID = OwnerPlayerUID;
                UGameplayMessageSubsystem::Get().BroadcastMessage(GameplayTags::Event_Bag_BagItemSelect,BagItemSelect);
                MouseButtonDownTime = 0;

                if(_IsLocalPlayerItem())
                {
                    if(ItemEntry.GetItemType() == EItemType::Weapon)
                    {
                        // UAkAudioEvent Event = Cast<UAkAudioEvent>(LoadObject(this, "/Game/WwiseAudio/Events/Default_Work_Unit/UI/Pack/ui_pack_medicine_raise.ui_pack_medicine_raise"));
                        // AkGameplay::PostEvent(Event, nullptr, 0);
                        PlayerAkAudioEvent("/Game/WwiseAudio/Events/Default_Work_Unit/UI/Pack/ui_pack_medicine_raise.ui_pack_medicine_raise");
                    }else if(ItemEntry.GetItemType() == EItemType::CureHp)
                    {
                        // UAkAudioEvent Event = Cast<UAkAudioEvent>(LoadObject(this, "/Game/WwiseAudio/Events/Default_Work_Unit/UI/Pack/ui_pack_medicine_drop.ui_pack_medicine_drop"));
                        // AkGameplay::PostEvent(Event, nullptr, 0);
                        PlayerAkAudioEvent("/Game/WwiseAudio/Events/Default_Work_Unit/UI/Pack/ui_pack_medicine_drop.ui_pack_medicine_drop");
                    }else
                    {
                        // UAkAudioEvent Event = Cast<UAkAudioEvent>(LoadObject(this, "/Game/WwiseAudio/Events/Default_Work_Unit/UI/Pack/ui_pack_plastic_drop.ui_pack_plastic_drop"));
                        // AkGameplay::PostEvent(Event, nullptr, 0);
                        PlayerAkAudioEvent("/Game/WwiseAudio/Events/Default_Work_Unit/UI/Pack/ui_pack_plastic_drop.ui_pack_plastic_drop");
                    }
                }
            }

        }

        if(bWaitShowSimpleTip && IsShowTips())
        {
            int64 Curime = TaskUtil::GetServerMillTime();
            if(Curime > ShowSimpleTipTime + 500)
            {
                if(ItemEntry != nullptr)
                {
                    bWaitShowSimpleTip = false;
                    HoverItem();
                }
            }
        }

        return BackData;
    }

    void SetStartDarg(bool bValue)
    {
        if(bValue)
        {
            ViewUtil::SetActive(WBP_Com_Frame_ItemGrid,false);
            ViewUtil::SetActive(DargClip,true);
        }else
        {
            if(ItemEntry == nullptr)
            {
                ViewUtil::SetActive(WBP_Com_Frame_ItemGrid,false);
            }else
            {
                ViewUtil::SetActive(WBP_Com_Frame_ItemGrid,true);
            }
            ViewUtil::SetActive(DargClip,false);
        }
    }

    UFUNCTION(BlueprintOverride)
    FEventReply OnMouseButtonUp(FGeometry InGeometry, FPointerEvent InMouseEvent)
    {
        // Log(f"UBagItem OnMouseButtonUp{Index}");
        FEventReply BackData;
        if(CheckDoubleClickTime > 0)
        {
            if(CheckDoubleClickTime + 400 > TaskUtil::GetServerMillTime())
            {
                bIsPressed = false;
                MouseButtonDownTime = 0;
                CheckDoubleClickTime = 0;
                OnLeftDoubleClick();
                return BackData;
            }
        }

        if(bIsPressed)
        {
            SelectItem();
            bIsPressed = false;
            CheckDoubleClickTime = TaskUtil::GetServerMillTime();
        }

        if(bIsRightPressed)
        {
            if(ItemEntry != nullptr)
            {
                if(FromType == EItemFromtype::TYPE_BAG)
                {
                    //TODO 打开菜单
                    Log(f"UBagItem OnMouseButtonUp RightClick:{Index}");
                    
                }else if(FromType == EItemFromtype::TYPE_PICK)
                {
                    AddToBag(Index,ItemEntry.GetItemID(),ItemEntry.GetEntryStackCount(),-1, EItemSourceType::Type_Bag);
                }
            }
            
            bIsRightPressed = false;
        }
        return BackData;
    }

//# endregion 鼠标操作事件

    //是否禁用交互
    bool ShoulDisableInteractItem()
    {
        if(ViewUtil::IsShowWnd(GameMainWndName::BagSharedDetailsPanel))
        {
            return true;
        }

        if(ViewUtil::IsShowWnd(GameMainWndName::BagSettlement))
        {
            return true;
        }

        return false;
    }

    bool IsCanAddToBag()
    {
        int64 Curime = TaskUtil::GetServerMillTime();
        if(Curime < (ShowTime + DelayTime))
        {
            return false;
        }
       return true;  
    }
    

    bool IsShowTips()
    {

        int64 Curime = TaskUtil::GetServerMillTime();
        if(Curime < (ShowTime + DelayTime))
        {
            return false;
        }
       return true;  
    }

    //添加宝箱物品到背包
    void AddToBag(int32 CurIndex, int32 ItemID, int32 Amount, int32 PosIndex, EItemSourceType ItemSourceType)
    {
        if(!IsCanAddToBag()) return;
        Log(f"UBagItem BagItemEndDarg bInWidget====AddToBag==");
        BagUtil::ApplyAddItem(CurIndex, ItemID, Amount, PosIndex, ItemSourceType);
        
        TSoftObjectPtr<UAkAudioEvent> InbagAudioInBox = GetInbagAudioEvent(ItemID);
        if(!InbagAudioInBox.IsNull())
        {
            UAkAudioEvent Sound = Cast<UAkAudioEvent>(InbagAudioInBox.ToSoftObjectPath().TryLoad());
            if(nullptr != Sound) 
            {
                SearchAudioEventID = AkGameplay::PostEvent(Sound, nullptr, 0, FOnAkPostEventCallback());
            }
        }
    }

    //交换背包与宝箱物品
    void SwitchItemBagToBox(int32 BoxIndex, int32 ItemUID, int32 ItemID, int32 Amount, int32 BagIndex, EItemSourceType ItemSourceType)
    {
        if(!IsCanAddToBag()) return;
        Log(f"AddToPickup BoxIndex:{BoxIndex} ItemUID:{ItemUID} ItemID:{ItemID} Amount:{Amount} BagIndex:{BagIndex} ItemSouceType:{ItemSourceType}");
        //音效
        TSoftObjectPtr<UAkAudioEvent> InbagAudioInBox = GetInbagAudioEvent(ItemID);
        if(!InbagAudioInBox.IsNull())
        {
            UAkAudioEvent Sound = Cast<UAkAudioEvent>(InbagAudioInBox.ToSoftObjectPath().TryLoad());
            if(nullptr != Sound) 
            {
                SearchAudioEventID = AkGameplay::PostEvent(Sound, nullptr, 0, FOnAkPostEventCallback());
            }
        }

        BagUtil::ApplySwitchItemBagToBox(BoxIndex, ItemUID, ItemID, Amount, BagIndex, ItemSourceType);
    }

    //丢弃物品
    UFUNCTION()
    void OnThrowItemClick(EItemSourceType InSourtyType)
    {
        UBackpackComponent BackpackComponent = BagUtil::GetBackpackComponent(BagUtil::GetLyraPlayerState());
        if(BackpackComponent != nullptr && ItemEntry != nullptr)
        {
            BackpackComponent.ThrowAwayItem(ItemEntry.GetUID(), InSourtyType);
        }
    }

    //鼠标左键双击
    UFUNCTION()
    void OnLeftDoubleClick()
    {
        Log(f"UBagItem OnLeftDoubleClick:{FromType}");
        if(nullptr != ItemEntry)
        {
            if(_BagItemFrom2SourceDic.Contains(FromType))
            {
                OnThrowItemClick(_BagItemFrom2SourceDic[FromType]);
            }
            else if(FromType == EItemFromtype::TYPE_PICK)
            {
               AddToBag(Index,ItemEntry.GetItemID(),ItemEntry.GetEntryStackCount(),-1,EItemSourceType::Type_Bag);
            }
        }
        BagUtil::HideItemTips();
    }

    void SelectItem()
    {
        if(!_IsLocalPlayerItem()) return;
        FBagItemSelect BagItemSelect;
        BagItemSelect.SelectIndex = Index;
        BagItemSelect.FromType = FromType;
        BagItemSelect.OwnerPlayerUID = OwnerPlayerUID;
        UGameplayMessageSubsystem::Get().BroadcastMessage(GameplayTags::Event_Bag_BagItemSelect,BagItemSelect);
        PlayerAkAudioEvent("/Game/WwiseAudio/Events/Default_Work_Unit/UI/Gec/ui_gec_confirm.ui_gec_confirm");
    }

    /**悬停 */
    void HoverItem()
    {
        if(ItemEntry != nullptr && IsShowTips())
        {
            WBP_Com_Frame_ItemGrid.SelectItem(); 
            PlayerAkAudioEvent("/Game/WwiseAudio/Events/Default_Work_Unit/UI/Gec/ui_gec_hangover.ui_gec_hangover");
        }
    }

    UFUNCTION()
    void OnEventSelect(FGameplayTag GameTag, FBagItemSelect BagItemSelect)
    {
        if(BagItemSelect.OwnerPlayerUID != OwnerPlayerUID) return;

        if(BagItemSelect.FromType == FromType)
        {
            this.SelectIndex = BagItemSelect.SelectIndex;
        }else
        {
            this.SelectIndex = -1;
        }
        
        ShowItemSelect();
    }

    void ShowItemSelect()
    {
        if(this.SelectIndex == Index && ItemEntry != nullptr && _IsLocalPlayerItem())
        {
            ViewUtil::SetActive(this.FrameSelect,true);
            BagUtil::HideOverWeightTips();
        }else
        {
            ViewUtil::SetActive(this.FrameSelect,false);
        }
        ShowItemForbiddenDrag(false);
    }

    //禁止拖拽提示
    void ShowItemForbiddenDrag(bool bShow)
    {   
        if(bShow)
        {
            // BagUtil::ShowOverWeightTips();
        }
       
        ViewUtil::SetActive(this.FrameDisable, bShow);
    }

    //音频播放接口
    void PlayerAkAudioEvent(FString AudioPath)
    {
        UAkAudioEvent Event = Cast<UAkAudioEvent>(LoadObject(this, AudioPath));
        AkGameplay::PostEvent(Event, nullptr, 0);
    }

//# region 拖拽

    //是否可以从背包移动到背包
    bool CanMoveFromBagToBag(FBagItemDargData BagItemDargData)
    {
        //1.跨背包拖拽
        if(BagItemDargData.FromType != FromType)
        {
            //共享(检测被拖拽物品重量)->个人
            if(BagItemDargData.FromType == EItemFromtype::TYPE_SHAREDBAG 
                && FromType == EItemFromtype::TYPE_BAG 
                && BagUtil::CanAddToPersonBag(BagItemDargData.ItemEntry.GetItemID()))
            {
                return true;
            }
                
            //个人->共享(检测当前物品重量)
            if(BagItemDargData.FromType == EItemFromtype::TYPE_BAG && FromType == EItemFromtype::TYPE_SHAREDBAG)
            {
                if(ItemEntry == nullptr)
                {
                    return true;
                }

                if(BagUtil::CanAddToPersonBag(ItemEntry.GetItemID()))
                {
                    return true;
                }
            }
        }

        //2.同背包拖拽
        if(BagItemDargData.FromType == FromType && BagItemDargData.Index != Index)
        {
            return true;
        }

        return false;
    }

    //是否禁入个人背包
    bool ShouldStopInPersonBag(int32 ItemCfgId)
    {
        if(FromType == EItemFromtype::TYPE_BAG && !BagUtil::CanAddToPersonBag(ItemCfgId))
        {
            return true;
        }

        return false;
    }

    //是否禁入共享背包
    bool ShouldStopInSharedBag(FBagItemDargData BagItemDargData)
    {
        //个人->共享(检测当前物品重量)
        if(BagItemDargData.FromType == EItemFromtype::TYPE_BAG && FromType == EItemFromtype::TYPE_SHAREDBAG)
        {
            if(ItemEntry !=nullptr && !BagUtil::CanAddToPersonBag(ItemEntry.GetItemID()))
            {
                return true;
            }
        }

        return false;    
    }

    //数据交换成功才不返回数据
    void SetBagItemDragDataNeedBack(bool bNeedBack = false)
    {
        UWndBase CommonActivatableWidget = ViewUtil::GetWnd(GameMainWndName::BagPanel);
        if(CommonActivatableWidget !=nullptr)
        {
            UBagPanel Bag = Cast<UBagPanel>(CommonActivatableWidget);
            bool bInWidget = BagUtil::TouchInWidget(this, Bag.BagItemDargData.MouseInfo);
            if(bInWidget)
            {
                Bag.SetBagItemDargDataNeedBack(bNeedBack);
            }
        }
    }

    //设置唯一一个进格子范围的Index
    void SetFirstInWidgetIndex()
    {
        UWndBase CommonActivatableWidget = ViewUtil::GetWnd(GameMainWndName::BagPanel);
        if(CommonActivatableWidget !=nullptr)
        {
            UBagPanel Bag = Cast<UBagPanel>(CommonActivatableWidget);
            Bag.BagItemDargData.InWidgetIndex = Index;
        }
    }

    int32 GetFirstInWidgetIndex()
    {
        UWndBase CommonActivatableWidget = ViewUtil::GetWnd(GameMainWndName::BagPanel);
        if(CommonActivatableWidget !=nullptr)
        {
            UBagPanel Bag = Cast<UBagPanel>(CommonActivatableWidget);
            return Bag.BagItemDargData.InWidgetIndex;
        }

        return -1;
    }


    UFUNCTION()
    void BagItemEndDarg(FGameplayTag GameTag, FBagItemDargData BagItemDargData)
    {
        bool bInWidget = BagUtil::TouchInWidget(this, BagItemDargData.MouseInfo);
        int32 InWidgetIndex = GetFirstInWidgetIndex();
        if(bInWidget && Index == InWidgetIndex)
        {
            Log(f"UBagItem BagItemEndDarg bMouseInWidget:{bInWidget} InWidgetIndex:{InWidgetIndex}");
            // Log(f"UBagItem BagItemEndDarg bInWidget:{bInWidget} bMouseInWidget:{bMouseInWidget}");
            // Log(f"UBackpackComponentas.Server_RemoveItem:{bInWidget} FromType:{FromType} ItemEntry:{ItemEntry} DragFromType:{BagItemDargData.FromType} Index:{Index} ItemUID:{DragItemUID}, DragItemEntry:{BagItemDargData.ItemEntry}");
            //背包->背包
            if(_BagItemFromType.Contains(BagItemDargData.FromType) && _BagItemFromType.Contains(FromType))
            {
                if(CanMoveFromBagToBag(BagItemDargData))
                {
                    UBackpackComponent BackpackComponent = BagUtil::GetBackpackComponent(BagUtil::GetLyraPlayerState());
                    if(BackpackComponent != nullptr)
                    {
                        SetBagItemDragDataNeedBack(false);
                        
                        int32 OldItemUID = BagItemDargData.ItemEntry.GetUID();
                        int32 OldItemID = BagItemDargData.ItemEntry.GetItemID();
                        int32 OldItemNum = BagItemDargData.ItemEntry.GetEntryStackCount();
                        int32 OldSlotIndex = BagItemDargData.ItemEntry.GetEntryItemSlotIndex();
                        EItemSourceType OldItemSourceType = BagItemDargData.ItemEntry.GetEntryItemSourceType();
                        EItemSourceType NewItemSourceType = _BagItemFrom2SourceDic[FromType];
                        Log(f"UBagItem BagItemEndDarg OldUID:{OldItemUID} OldItemID:{OldItemID} OldItemNum:{OldItemNum} OldSlotIndex:{OldSlotIndex} OldItemSource:{OldItemSourceType} NewItemSource:{NewItemSourceType}  NewSlotIndex:{Index}");
                        
                        BackpackComponent.Server_RequestMoveItemPos(OldItemUID, OldItemSourceType, OldSlotIndex, NewItemSourceType, Index);
                    }
                }
                else
                {
                    SetStartDarg(false);
                    ShowItemForbiddenDrag(false);
                }
            }
            //宝箱->背包  
            else if(BagItemDargData.FromType == EItemFromtype::TYPE_PICK && _BagItemFromType.Contains(FromType))
            {
                if(ItemEntry == nullptr || ItemEntry.GetItemID() == BagItemDargData.ItemEntry.GetItemID())
                {
                    //不让进个人背包
                    if(ShouldStopInPersonBag(BagItemDargData.ItemEntry.GetItemID()))
                    {
                        ShowItemForbiddenDrag(false);
                        return;
                    }
                    Print("pick");
                    AddToBag(BagItemDargData.Index,BagItemDargData.ItemEntry.GetItemID(),BagItemDargData.ItemEntry.GetEntryStackCount(),Index, _BagItemFrom2SourceDic[FromType]);
                }else
                {
                    //不让进个人背包
                    if(ShouldStopInPersonBag(BagItemDargData.ItemEntry.GetItemID()))
                    {
                        ShowItemForbiddenDrag(false);
                        return;
                    }

                    //宝箱->背包交换数据: 1.先移除背包数据，2.再添加背包数据 3.更新宝箱数据
                    // AddToBag(BagItemDargData.Index,BagItemDargData.ItemEntry.GetItemID(),BagItemDargData.ItemEntry.GetEntryStackCount(), -1, _BagItemFrom2SourceDic[FromType]);

                    int32 ItemUID = ItemEntry.GetUID();
                    int32 ItemID = ItemEntry.GetItemID();
                    int32 ItemNum = ItemEntry.GetEntryStackCount();
                    SwitchItemBagToBox(BagItemDargData.Index, ItemUID, ItemID, ItemNum, Index, _BagItemFrom2SourceDic[FromType]);
                }

                SetBagItemDragDataNeedBack(false);
            }
            //从背包到宝箱
            else if(_BagItemFromType.Contains(BagItemDargData.FromType) && FromType == EItemFromtype::TYPE_PICK)
            {
                SwitchItemBagToBox(Index, BagItemDargData.ItemEntry.GetUID(),BagItemDargData.ItemEntry.GetItemID(), BagItemDargData.ItemEntry.GetEntryStackCount(), BagItemDargData.Index, _BagItemFrom2SourceDic[BagItemDargData.FromType]);
            }
        }

        ViewUtil::SetActive(this.FrameSelect, false);
    }

    UFUNCTION()
    void BagItemMoveDarg(FGameplayTag GameTag, FBagItemDargData BagItemDargData)
    {
        bool bInWidget = BagUtil::TouchInWidget(this, BagItemDargData.MouseInfo);
        if(bInWidget)
        {
            SetFirstInWidgetIndex();
            //宝箱的格子
            if(FromType == EItemFromtype::TYPE_PICK)
            {
                ShowItemForbiddenDrag(false);
                if(BagItemDargData.FromType == EItemFromtype::TYPE_PICK)
                {
                    ViewUtil::SetActive(this.FrameSelect, false);
                }
                else if(_BagItemFromType.Contains(BagItemDargData.FromType))
                {
                    if(ItemEntry == nullptr || ItemEntry.GetItemID() == BagItemDargData.ItemEntry.GetItemID())
                    {
                        ViewUtil::SetActive(this.FrameSelect, true);
                    }
                    else
                    {
                        ViewUtil::SetActive(this.FrameSelect, false);
                    }
                }
                
            }
            //背包的格子
            else if(_BagItemFromType.Contains(FromType))
            {
                //宝箱->背包
                if(BagItemDargData.FromType == EItemFromtype::TYPE_PICK)
                {
                    if(ItemEntry == nullptr || ItemEntry.GetItemID() == BagItemDargData.ItemEntry.GetItemID())
                    {
                        if(ShouldStopInPersonBag(BagItemDargData.ItemEntry.GetItemID()))
                        {
                            ShowItemForbiddenDrag(true);
                        }
                        else
                        {
                            ViewUtil::SetActive(this.FrameSelect,true);
                            BagUtil::HideOverWeightTips();
                        }
                    }else
                    {
                        if(ShouldStopInPersonBag(BagItemDargData.ItemEntry.GetItemID()))
                        {
                            ShowItemForbiddenDrag(true);
                        }
                        ViewUtil::SetActive(this.FrameSelect,false);
                    }
                }else
                {
                    if(ShouldStopInPersonBag(BagItemDargData.ItemEntry.GetItemID()) || ShouldStopInSharedBag(BagItemDargData))
                    {
                        ShowItemForbiddenDrag(true);
                    }
                    else
                    {
                        ViewUtil::SetActive(this.FrameSelect,true);
                        BagUtil::HideOverWeightTips();
                    }
                }
            }
        }else
        {
            ViewUtil::SetActive(this.FrameSelect,false);
            ShowItemForbiddenDrag(false);
        }
    }

//# endregion 拖拽

    UFUNCTION()
    void OnItemChanged(FGameplayTag GameTag, FBackpackItemChangeMessage ItemChangeMessage)
    {
        APlayerController Controller =  GetOwningPlayer();
        if (!IsValid(Controller)) return;
        if(ItemChangeMessage.BackpackComponent.GetOwner() != Controller.PlayerState)
        {
            return;
        }

        SetBagData(FromType, ItemChangeMessage);
    }

    //用于判断是否是本地玩家所有
    private bool _IsLocalPlayerItem()
    {
        if(_BagItemFromType.Contains(FromType))
        {
            if(OwnerPlayerUID == LocalPlayerUID)
            {
                return true;
            }
            return false;
        }
        else
        {
            return true;
        }
    }

    private bool _bHasItem(EItemSourceType InSourceType, int32 InSlotIndex)
    {
        UBackpackComponent BackpackComponent = BagUtil::GetBackpackComponent(BagUtil::GetLyraPlayerState());
        if(BackpackComponent != nullptr && BackpackComponent.Bags.IsValidIndex(InSourceType) && BackpackComponent.Bags[InSourceType].BagMap.Contains(InSlotIndex))
        {
            return true;
        }
        return false;
    }

    void SetBagData(EItemFromtype InFromType, FBackpackItemChangeMessage ItemChangeMessage)
    {
        if((InFromType == EItemFromtype::TYPE_BAG && ItemChangeMessage.ItemSourceType == EItemSourceType::Type_Bag) ||
            (InFromType == EItemFromtype::TYPE_SHAREDBAG && ItemChangeMessage.ItemSourceType == EItemSourceType::Type_SharedBag))
        {
            if(ItemChangeMessage.SlotIndex == Index)
            {
                EItemSourceType ItemSourceType = _BagItemFrom2SourceDic[InFromType];
                UBackpackComponent BackpackComponent = BagUtil::GetBackpackComponent(BagUtil::GetLyraPlayerState());
                if(BackpackComponent != nullptr)
                {
                    SetBagItemDragDataNeedBack();
                    if(_bHasItem(ItemSourceType, ItemChangeMessage.SlotIndex) && ItemChangeMessage.NewCount > 0)
                    {
                        SetData(BackpackComponent.Bags[ItemSourceType].BagMap[Index],Index,SelectIndex,FromType,0,0, OwnerPlayerUID);
                    }else
                    {
                        SetData(nullptr,Index,SelectIndex,FromType,0,0, OwnerPlayerUID);
                    }
                }
                if(Index == SelectIndex)
                {
                    SelectIndex = -1;
                    ShowItemSelect();
                }
            }
        }
    }
    
}