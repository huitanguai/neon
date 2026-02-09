UCLASS()
class UBagPanel : UWndBase
{
    private ULoopScrollGrid LoopScrollGrid;//个人背包
    private ULoopScrollGrid LoopScrollShared;//共享背包
    private UCommonTextBlock TxtWeightNum;//共享背包总承重
    private UImage ImgBgRight2;
    private UProgressBar BagBar;//共享背包负重进度
    private UButton BtnUnfold; //共享背包展开
    private UCommonActivatableWidgetSwitcher SwitchDeleteMode;
    private UHUDBag_WeaponInfo WBPWeaponInfo_1;
    private UHUDBag_WeaponInfo WBPWeaponInfo_2;
    private UHorizontalBox HBoxValue01;
    private UImage ImgValue01;
    private UCommonTextBlock TxtValue01; 
    private UHorizontalBox HBoxValue02;
    private UImage ImgValue02;
    private UCommonTextBlock TxtValue02; 
    
    int32 SelectIndex = -1;
    UBackpackItemEntry DargItemEntry;
    FBagItemDargData BagItemDargData;

    TArray<FGameplayMessageListenerHandle> HandleList;

    private TMap<EItemFromtype, EItemSourceType> _ItemFrom2SourceDic;//Item来源 - 背包类型映射
    private TMap<EItemSourceType,EItemFromtype> _ItemSource2FromDic;//背包类型 - Item来源映射

    private ALyraPlayerController LPC = nullptr;
    private UUMGExtBagPanel UMGInstance;

    UFUNCTION(BlueprintOverride)
    void OnCreated()
    {
        LoopScrollGrid = Cast<ULoopScrollGrid>(UMGWidget.FindChildWidget(n"LoopScrollGrid"));
        LoopScrollShared = Cast<ULoopScrollGrid>(UMGWidget.FindChildWidget(n"LoopScrollShared"));
        TxtWeightNum = Cast<UCommonTextBlock>(UMGWidget.FindChildWidget(n"TxtWeightNum"));
        ImgBgRight2 = Cast<UImage>(UMGWidget.FindChildWidget(n"ImgBgRight2"));
        BagBar = Cast<UProgressBar>(UMGWidget.FindChildWidget(n"BagBar"));
        BtnUnfold = Cast<UButton>(UMGWidget.FindChildWidget(n"BtnUnfold"));
        SwitchDeleteMode = Cast<UCommonActivatableWidgetSwitcher>(UMGWidget.FindChildWidget(n"SwitchDeleteMode"));
        WBPWeaponInfo_1 = Cast<UHUDBag_WeaponInfo>(UMGWidget.FindChildWidget(n"WBPWeaponInfo_1"));
        WBPWeaponInfo_2 = Cast<UHUDBag_WeaponInfo>(UMGWidget.FindChildWidget(n"WBPWeaponInfo_2"));
        HBoxValue01 = Cast<UHorizontalBox>(UMGWidget.FindChildWidget(n"HBoxValue01"));
        ImgValue01 = Cast<UImage>(UMGWidget.FindChildWidget(n"ImgValue01"));
        TxtValue01 = Cast<UCommonTextBlock>(UMGWidget.FindChildWidget(n"TxtValue01"));
        HBoxValue02 = Cast<UHorizontalBox>(UMGWidget.FindChildWidget(n"HBoxValue02"));
        ImgValue02 = Cast<UImage>(UMGWidget.FindChildWidget(n"ImgValue02"));
        TxtValue02 = Cast<UCommonTextBlock>(UMGWidget.FindChildWidget(n"TxtValue02"));

        UMGInstance =  Cast<UUMGExtBagPanel>(UMGWidget);
        UMGWidget.bIsFocusable = true;

        APlayerController PC = Gameplay::GetPlayerController(0);
        if(IsValid(PC))
        {
            LPC = Cast<ALyraPlayerController>(PC);
        }
    }

    UFUNCTION(BlueprintOverride)
    void OnShow()
    {
        LoopScrollGrid.OnRefreshItemByStep.AddUFunction(this, FName("UpdateBagItem"));
        LoopScrollGrid.OnReleaseItem.AddUFunction(this, FName("ReleasePickItem"));
        LoopScrollShared.OnRefreshItemByStep.AddUFunction(this, FName("UpdateSharedBagItem"));
        LoopScrollShared.OnReleaseItem.AddUFunction(this, FName("ReleasePickItem"));

        FGameplayMessageListenerHandle Handle1 = UGameplayMessageSubsystem::Get().RegisterListener(GameplayTags::Event_Bag_BagItemStartDarg,this,n"OnBagItemStartDarg",FBagItemDargData());
        FGameplayMessageListenerHandle Handle2 = UGameplayMessageSubsystem::Get().RegisterListener(GameplayTags::Event_MouseEvent_MouseUp,this,n"OnEventMouseUp",FPointerEventParam());
        FGameplayMessageListenerHandle Handle3 = UGameplayMessageSubsystem::Get().RegisterListener(GameplayTags::Event_MouseEvent_MouseDown,this,n"OnEventMouseDown",FPointerEventParam());
        FGameplayMessageListenerHandle Handle4 = UGameplayMessageSubsystem::Get().RegisterListener(GameplayTags::MessageTag_Backpack_ItemChanged,this,n"OnItemChanged",FBackpackItemChangeMessage());
        HandleList.Add(Handle1);
        HandleList.Add(Handle2);
        HandleList.Add(Handle3);
        HandleList.Add(Handle4);

        BtnUnfold.OnClicked.AddUFunction(this,n"OnUnfoldTeamSharedBag");
        
        _ItemFrom2SourceDic.Add(EItemFromtype::TYPE_BAG, EItemSourceType::Type_Bag);
        _ItemFrom2SourceDic.Add(EItemFromtype::TYPE_SHAREDBAG, EItemSourceType::Type_SharedBag);

        _ItemSource2FromDic.Add(EItemSourceType::Type_Bag, EItemFromtype::TYPE_BAG);
        _ItemSource2FromDic.Add(EItemSourceType::Type_SharedBag, EItemFromtype::TYPE_SHAREDBAG);
        RegisterWeaponEvent();
        SetData();
    }


    UFUNCTION(BlueprintOverride)
    void OnHide()
    {
        BagUtil::CancelBackpackInteractingAbility();
        LoopScrollGrid.OnRefreshItemByStep.Unbind(this, FName("UpdateBagItem"));
        LoopScrollGrid.OnReleaseItem.Unbind(this, FName("ReleasePickItem"));
        LoopScrollShared.OnRefreshItemByStep.Unbind(this, FName("UpdateSharedBagItem"));
        LoopScrollShared.OnReleaseItem.Unbind(this, FName("ReleasePickItem"));
        DargItemEntry = nullptr;
        
        UGameplayMessageSubsystem GPMSubSystem = UGameplayMessageSubsystem::Get();
        if(IsValid(GPMSubSystem))
        {
            for(auto KeyValue : HandleList)
            {
                UGameplayMessageSubsystem::Get().UnregisterListener(KeyValue);
            }
        }
        HandleList.Empty(); 
        BtnUnfold.OnClicked.Unbind(this,n"OnUnfoldTeamSharedBag");

        ViewUtil::HideWnd(GameMainWndName::DragItem);
        ViewUtil::HideWnd(GameMainWndName::PickContain);
        ViewUtil::HideWnd(GameMainWndName::ItemTip);

        _ItemFrom2SourceDic.Empty();
        _ItemSource2FromDic.Empty();
        UnRegisterWeaponEvent();
    }

    void SetData()
    {
        UBackpackComponent BackpackComponent = BagUtil::GetBackpackComponent(BagUtil::GetLyraPlayerState());
        if(BackpackComponent != nullptr)
        {
            //个人背包
            LoopScrollGrid.SetItemCount(BackpackComponent.Bags[EItemSourceType::Type_Bag].BagCapacity);
            //共享背包
            LoopScrollShared.SetItemCount(BackpackComponent.Bags[EItemSourceType::Type_SharedBag].BagCapacity);
        }
        SetSharedBagWeightProgress();
        SetBagValue();
        InitWeaponInfos();
    }

    private void _SetItemData(UWidget Item, int32 Index, EItemSourceType InSourceType)
    {
        UBackpackComponent BackpackComponent = BagUtil::GetBackpackComponent(BagUtil::GetLyraPlayerState());
        if(BackpackComponent != nullptr)
        {
            UBagItem BagItem = Cast<UBagItem>(Item);
            if(BagItem != nullptr)
            {
                if(BackpackComponent.Bags[InSourceType].BagMap.Contains(Index))
                {
                    BagItem.SetData(BackpackComponent.Bags[InSourceType].BagMap[Index], Index, SelectIndex, _ItemSource2FromDic[InSourceType]);
                }else
                {
                    BagItem.SetData(nullptr, Index, SelectIndex, _ItemSource2FromDic[InSourceType]);
                }
            }
        }
    }

    UFUNCTION()
    void UpdateBagItem(UWidget Item, int32 Index)
    {
        _SetItemData(Item, Index, EItemSourceType::Type_Bag);
    }

    UFUNCTION()
    void UpdateSharedBagItem(UWidget Item, int32 Index)
    {
        _SetItemData(Item, Index, EItemSourceType::Type_SharedBag);
    }

    UFUNCTION()
    void ReleasePickItem(UWidget Item, int32 Index)
    {
        UBagItem BagItem = Cast<UBagItem>(Item);
        if(nullptr == BagItem) return;
        BagItem.UnRegisterEvent();
    }

    void SetBagItemDargDataNeedBack(bool bValue)
    {
        BagItemDargData.bNeedBack = bValue;
    }

//# region 拖拽
    bool CheckCanDrop()
    {
        //鼠标拖拽不在背包区域
        bool bCanDrop = false;
         //鼠标拖拽不在宝箱区域
        bool bInPickContainZone = false;
        float ScreenScale = WidgetLayout::GetViewportScale();
        auto DragItemWnd = Cast<UBagDragItem>(ViewUtil::GetWndBaseByWndName(GameMainWndName::DragItem));
        if(DragItemWnd !=nullptr)
        {
            FVector2D CurPosition = ViewUtil::GetPosition(DragItemWnd.ContentPanel) * ScreenScale;
            bCanDrop = !BagUtil::PositionInWidget(ImgBgRight2, CurPosition);
            
        }

        auto PickContainWnd = Cast<UPickContain>(ViewUtil::GetWndBaseByWndName(GameMainWndName::PickContain));
        if(PickContainWnd !=nullptr)
        {
            bInPickContainZone = PickContainWnd.GetIsInPickContainZone();
        }
        
        Log(f"UBagPanel CheckCanDrop bInPickContainZone:{bInPickContainZone}");
        return bCanDrop && !bInPickContainZone;
    }

    UFUNCTION()
    void OnBagItemStartDarg(FGameplayTag GameTag, FBagItemDargData M_BagItemDargData)
    {
        if(BagUtil::HasMsgOnlyOneType("ThrowAwayItem"))
        {
            if(M_BagItemDargData.Index != BagItemDargData.Index)
            {
                M_BagItemDargData.DropItem.SetStartDarg(false);
            }
            return; 
        }
        BagItemDargData = M_BagItemDargData;
        DargItemEntry = M_BagItemDargData.ItemEntry;
    }

    void StopDragItem()
    {
        if(DargItemEntry == nullptr) return;
        switch(BagItemDargData.FromType)
        {
            case EItemFromtype::TYPE_BAG:
            case EItemFromtype::TYPE_SHAREDBAG:
                if(CheckCanDrop())
                {
                    OnBtnEnterClick(_ItemFrom2SourceDic[BagItemDargData.FromType]);
                }
                break;
            case EItemFromtype::TYPE_PICK:
                break;
            default:
                break;
        }

        if(BagItemDargData.bNeedBack)
        {
            BagItemDargData.DropItem.SetStartDarg(false);
        }


        SetSwitchDeleteMode();
        BagUtil::HideOverWeightTips();
    }

    //设置可丢弃区域显示
    void SetSwitchDeleteMode()
    {
        if(DargItemEntry ==nullptr)
        {
            SwitchDeleteMode.SetActiveWidgetIndex(0);
            return;
        }

        if(_ItemFrom2SourceDic.Contains(BagItemDargData.FromType))
        {
            SwitchDeleteMode.SetActiveWidgetIndex(CheckCanDrop() ? 1 : 0);
        }
    }
//# endregion 拖拽



    UFUNCTION()
    void OnBtnEnterClick(EItemSourceType InItemSourceType)
    {
        UBackpackComponent BackpackComponent = BagUtil::GetBackpackComponent(BagUtil::GetLyraPlayerState());
        if(BackpackComponent != nullptr)
        {
            BackpackComponent.ThrowAwayItem(BagItemDargData.ItemEntry.GetUID(), InItemSourceType);
            SetBagItemDargDataNeedBack(false);
        }
    }

    UFUNCTION()
    void OnBtnCancelClick()
    {
        BagItemDargData.DropItem.SetStartDarg(false);
        LoopScrollGrid.RefreshAllItems();

    }

    UFUNCTION()
    void OnMsgBoxCloseFuc()
    {
        BagItemDargData.DropItem.SetStartDarg(false);
        LoopScrollGrid.RefreshAllItems();

    }

    UFUNCTION(BlueprintOverride)
    FEventReply OnMouseMove(FGeometry InGeometry, FPointerEvent InMouseEvent)
    {
        FEventReply BackData;
        if(DargItemEntry !=nullptr)
        {
            BagItemDargData.MouseInfo = InMouseEvent;
            UGameplayMessageSubsystem::Get().BroadcastMessage(GameplayTags::Event_Bag_BagItemMoveDarg, BagItemDargData);
            SetSwitchDeleteMode();
        }

        return BackData;
    }

    UFUNCTION()
    void OnEventMouseUp(FGameplayTag GameTag, FPointerEventParam MouseInfo)
    {
        if(DargItemEntry != nullptr)
        {
            BagItemDargData.MouseInfo = MouseInfo.PointerEvent;
            UGameplayMessageSubsystem::Get().BroadcastMessage(GameplayTags::Event_Bag_BagItemEndDarg, BagItemDargData);

            StopDragItem();
            ViewUtil::HideWnd(GameMainWndName::DragItem);
            DargItemEntry = nullptr;
        }

        SetSwitchDeleteMode();
    }

    UFUNCTION()
    void OnEventMouseDown(FGameplayTag GameTag, FPointerEventParam MouseInfo)
    {
        bool bInWidget = BagUtil::TouchInWidget(ImgBgRight2,MouseInfo.PointerEvent);
        if(!bInWidget && !ViewUtil::IsShowWnd(GameMainWndName::PickContain))
        {
            UBagMgr BagMgr = UBagMgr::Get();
            if(BagMgr != nullptr)
            {
                BagMgr.CloseBagPanel();
            }
        }
        
    }

    UFUNCTION(BlueprintOverride)
    void OnMouseLeave(FPointerEvent InMouseEvent)
    {
        Log(f"OnMouseLeave Bagpanel");
    }

    UFUNCTION()
    void OnItemChanged(FGameplayTag GameTag, FBackpackItemChangeMessage ItemChangeMessage)
    {
        if(ItemChangeMessage.BackpackComponent.GetOwner() != LPC.PlayerState)
        {
            return;
        }
        SetSharedBagWeightProgress();
        SetBagValue();
    }

    //共享背包重量进度
    void SetSharedBagWeightProgress()
    {
        UBackpackComponent BackpackComponent = BagUtil::GetBackpackComponent(BagUtil::GetLyraPlayerState());
        if(BackpackComponent != nullptr)
        {
            TArray<UBackpackItemEntry> ItemList = BackpackComponent.GetBagItemEntryList(EItemSourceType::Type_SharedBag);
            float CurWeight = BagUtil::GetBagTotalWeight(ItemList);
            float SharedBagTotalWeight = BagUtil::GetSharedBagTotalWeightLimit();
            float Rate = CurWeight/SharedBagTotalWeight;
            if(Rate > 1.f)
            {
                Rate = 1.f;
            }
            BagBar.SetPercent(Rate);

            float PerWeight = SharedBagTotalWeight / 3;
            if(CurWeight < PerWeight)
            {
                BagBar.SetFillColorAndOpacity(FLinearColor(1.f ,1.f ,1.f ,1.f));
            }
            else if(CurWeight < PerWeight * 2)
            {
                BagBar.SetFillColorAndOpacity(UMGInstance.MidWeightColor);
            }
            else
            {
                BagBar.SetFillColorAndOpacity(UMGInstance.HightWeightColor);
            }

            FString ProgressStr = f"{CurWeight}/{SharedBagTotalWeight}KG";
            TxtWeightNum.SetText(FText::FromString(ProgressStr));
        }
    }

    //设置背包价值(个人背包价值 + 共享背包价值)
    void SetBagValue()
    {
        //是否显示
        ViewUtil::SetActive(HBoxValue01, BagUtil::IsShowPersonalBagValue());
        ViewUtil::SetActive(HBoxValue02, BagUtil::IsShowSharedBagValue());

        //价值显示
        int64 LocalPlayerUID = BagUtil::GetMyPlayerUID();
        int32 PersonBagValue = BagUtil::GetPersonalBagBringOutValue(LocalPlayerUID, EGameOverReson::WIN);
        TxtValue01.SetText(StringUtil::FormatInt(PersonBagValue));

        int32 SharedBagValue = BagUtil::GetSharedBagBringOutValue(LocalPlayerUID, EGameOverReson::WIN);
        TxtValue02.SetText(StringUtil::FormatInt(SharedBagValue));

        //货币Icon显示
        FName UIResID = DTConfigUtil::GetItemCfgByID(DTConfigUtil::CommonMoneyItemCfgID).SmallIcon;
        WidgetFunc::SetImageBrushByUIResID(ImgValue01, UIResID, false);
        WidgetFunc::SetImageBrushByUIResID(ImgValue02, UIResID, false);
    }

    UFUNCTION()
    void OnAutoOrganizeBag()
    {
        UBackpackComponent BackpackComponent = BagUtil::GetBackpackComponent(BagUtil::GetLyraPlayerState());
        if(BackpackComponent != nullptr)
        {
            BackpackComponent.AutoOrganizeBag(EItemSourceType::Type_Bag);
        }
        UAkAudioEvent Event = Cast<UAkAudioEvent>(LoadObject(this, "/Game/WwiseAudio/Events/Default_Work_Unit/UI/Pack/ui_pack_rearrange.ui_pack_rearrange"));
        AkGameplay::PostEvent(Event, nullptr, 0);
    }

    //展开队伍共享背包
    UFUNCTION()
    void OnUnfoldTeamSharedBag()
    {
        Log(f"UBagPanel OnUnfoldTeamSharedBag");
        ViewUtil::ShowWnd(GameMainWndName::BagSharedDetailsPanel);
        BagUtil::CloseBag();
    }

    void InitWeaponInfos()
    {
        ULyraQuickBarComponent QuickBarComponent = GetQuickBarComponent();
        if(nullptr == QuickBarComponent)  return;
        UpdateWBPWeaponInfos(QuickBarComponent.GetSlots());
    }

    ULyraQuickBarComponent GetQuickBarComponent()
    {
        APlayerController PC = Gameplay::GetPlayerController(0);
        if(nullptr == PC) return nullptr;
        return PC.GetComponentByClass(ULyraQuickBarComponent);
    }

    void RegisterWeaponEvent()
    {
        UNeonGlobalWeaponSubsystem WeaponSubsystem = UNeonGlobalWeaponSubsystem::Get();
        if (IsValid(WeaponSubsystem))
        {
            WeaponSubsystem.OnEquipmentBarSlotsChange.AddUFunction(this,  n"OnEquipmentBarSlotsChangeEvent");
        }
    }


    void UnRegisterWeaponEvent()
    {
        UNeonGlobalWeaponSubsystem WeaponSubsystem = UNeonGlobalWeaponSubsystem::Get();
        if (IsValid(WeaponSubsystem))
        {
            WeaponSubsystem.OnEquipmentBarSlotsChange.Unbind(this,  n"OnEquipmentBarSlotsChangeEvent");
        }
    }

    UFUNCTION()
    void OnEquipmentBarSlotsChangeEvent(FNeonEquipmentBarSlotsChangedMessage& Message)
    {
        ULyraQuickBarComponent QuickBarComponent = Cast<ULyraQuickBarComponent>(Message.EquipmentBar);
        if(nullptr == QuickBarComponent)  return;
        UpdateWBPWeaponInfos(QuickBarComponent.GetSlots());
    }

    void UpdateWBPWeaponInfos(const TArray<ULyraInventoryItemInstance>& Slots)
    {
        int32 SlotIndex = 0;
        for(int32 i = 0; i < Slots.Num(); ++i)
        {
            if(nullptr == Slots[i]) continue;
            if(0 == i)
            {
                WBPWeaponInfo_1.SetData(Slots[i].GetItemID());
            }
            if(1 == i)
            {
                WBPWeaponInfo_2.SetData(Slots[i].GetItemID());
            }
        }
    }
}