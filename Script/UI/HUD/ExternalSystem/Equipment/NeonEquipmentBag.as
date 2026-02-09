
class UNeonEquipmentBag : UWndBase
{
    //节点
    private UProgressBar BagBar;
    private ULoopScrollGrid ListBag;
    private UDynamicEntryBox ListTab;
    private ULoopScrollGrid ListItem;
    private UCommonTextBlock TxtValue;//背包携带物品总价值
    private UCommonTextBlock TxtBalance;//当前余额
    private UCommonTextBlock TxtBagNum;
    private UCommonTextBlock TxtBagMaxNum;
    private UButton BtnBack;//返回
    private UButton BtnConfirm;//确认装包
    private UWidgetAnimation AnimStart;
    private UNeonEquipmentErrorTips WBPErrorTips_Bag;


    int32 SelectTabIndex = -1;//缓存数据
    const int32 DefaultTabIndex = 0;

    private UNeonCombatPrePackSubsystem CombatPrePackMgr;

    private UNeonDepotDataSubsystem DepotMgr;

    private UNeonShoppingCartSubsystem NeonShoppingCartSys;

    private UNeonEquipmentSubsystem EquipSys;

    TArray<UNeonTabItemLv3> TabItemWidgetArr;

    TArray<FLocalItem> LocalItemList;//实际数据 + 预购数据

    EQuipmentVerifyPopupFrom M_PopupFrom;
    
    UFUNCTION(BlueprintOverride)
    void OnCreated()
    {
        BagBar = Cast<UProgressBar>(UMGWidget.FindChildWidget(n"BagBar"));
        ListBag = Cast<ULoopScrollGrid>(UMGWidget.FindChildWidget(n"ListBag"));
        ListTab = Cast<UDynamicEntryBox>(UMGWidget.FindChildWidget(n"ListTab"));
        ListItem = Cast<ULoopScrollGrid>(UMGWidget.FindChildWidget(n"ListItem"));
        TxtValue = Cast<UCommonTextBlock>(UMGWidget.FindChildWidget(n"TxtValue"));
        TxtBalance = Cast<UCommonTextBlock>(UMGWidget.FindChildWidget(n"TxtBalance"));
        TxtBagNum = Cast<UCommonTextBlock>(UMGWidget.FindChildWidget(n"TxtBagNum"));
        TxtBagMaxNum = Cast<UCommonTextBlock>(UMGWidget.FindChildWidget(n"TxtBagMaxNum"));
        BtnBack = Cast<UButton>(UMGWidget.FindChildWidget(n"BtnBack"));
        BtnConfirm = Cast<UButton>(UMGWidget.FindChildWidget(n"BtnConfirm"));
        WBPErrorTips_Bag = Cast<UNeonEquipmentErrorTips>(UMGWidget.FindChildWidget(n"WBPErrorTips_Bag"));

        UMGWidget.bIsFocusable = false;
        RegisterUIInputActionByTag(GameplayTags::UI_Action_Escape);
        RegisterUIInputActionByTag(GameplayTags::UI_Action_SPACE);
    }

    UFUNCTION(BlueprintOverride)
    void OnShow()
    {
        CombatPrePackMgr = UNeonClientSysMgr::Get().NeonCombatPrePackSys;
        DepotMgr = UNeonClientSysMgr::Get().NeonDepotSys;
        NeonShoppingCartSys = UNeonClientSysMgr::Get().NeonShoppingCartSys;
        EquipSys = UNeonClientSysMgr::Get().NeonEquipmentSys;

        ANeonLobbyCharacter PerformerChar = UNeonClientSysMgr::Get().NeonCharDataSys.GetPerformerChar();
        if(IsValid(PerformerChar))
        {
            PerformerChar.SetActorHiddenInGame(true);
        }

        Log("UNeonEquipmentBag OnShow");
        RegisterEvent();
        InitData();
        InitUI();

        
        HUDUtil::PlayOpenSound(UMGWidget);
    }

    UFUNCTION(BlueprintOverride)
    void OnHide()
    {
        Log("UNeonEquipmentBag OnHide");
        UnRegisterEvent();
        ClearData();

        ANeonLobbyCharacter PerformerChar = UNeonClientSysMgr::Get().NeonCharDataSys.GetPerformerChar();
        if(IsValid(PerformerChar))
        {
            PerformerChar.SetActorHiddenInGame(false);
        }

        HUDUtil::PlayCloseSound(UMGWidget);
    }

    void RegisterEvent()
    {
        BtnBack.OnClicked.AddUFunction(this,n"OnBtnBackClick");
        BtnConfirm.OnClicked.AddUFunction(this,n"OnBtnConfirmClick");
        //消耗品列表
        ListItem.OnRefreshItemByStep.AddUFunction(this, FName("UpdateListItem"));
        ListItem.bDelayLoad = false;
        ListItem.ItemSize = FVector2D(648.0, 328.0);

        //装备背包
        CombatPrePackMgr.LocalItemChangeEvent.AddUFunction(this, n"OnGetInventoryListData");
        ListBag.OnRefreshItemByStep.AddUFunction(this, FName("UpdateBagItemList"));
        //金币
        UNeonClientSysMgr::Get().UIDataObserveSys.AddListenerWithDataType(EUIDataEventType::eMainPlayerMoneyChanged, this, n"_OnMoneyDataChange");
        //订单系统
        NeonShoppingCartSys.CartListChangeEvent.AddUFunction(this, n"OnCartListChange");
    }

    void UnRegisterEvent()
    {
        BtnBack.OnClicked.Unbind(this,n"OnBtnBackClick");
        BtnConfirm.OnClicked.Unbind(this,n"OnBtnConfirmClick");
        ListItem.OnRefreshItemByStep.Unbind(this, FName("UpdateListItem"));
        ListBag.OnRefreshItemByStep.Unbind(this, FName("UpdateBagItemList"));
        CombatPrePackMgr.LocalItemChangeEvent.Unbind(this, n"OnGetInventoryListData");
        UNeonClientSysMgr::Get().UIDataObserveSys.RemoveListenerWithDataType(EUIDataEventType::eMainPlayerMoneyChanged, this);
        NeonShoppingCartSys.CartListChangeEvent.Unbind(this, n"OnCartListChange");
    }

    void InitData()
    {
        LocalItemList = CombatPrePackMgr.GetLocalItemList();
        InitBagItemList(LocalItemList);
    }

    void InitUI()
    {
        SetCarryingValue();

        SetBagNum();
        SetMaxBagNum();
        SetBagProgressBar();
        SetErrorTips();

        InitBagGrid();
        InitItemGrid(DefaultTabIndex);
        CreateTabList();
    }

    void ClearData()
    {
        TArray<UUserWidget> UserWidgetArr = ListTab.GetAllEntries();
        for(auto Item : UserWidgetArr)
        {
            ListTab.RemoveEntry(Item);
            ListTab.Reset();
        } 

        for(auto Item: TabItemWidgetArr)
        {
            Item.RemoveFromParent();
        }
        TabItemWidgetArr.Empty();


        ListBag.SetItemCount(0);
        ListItem.SetItemCount(0);

        LocalItemList.Empty();

        CombatPrePackMgr.bConfirmEquipped = false;

        SelectTabIndex = -1;
    }

    void InitBagGrid()
    {
        //装备背包格子数
        int32 Grid = CombatPrePackMgr.GetCombatPreBackCapacity();
        ListBag.SetItemCount(Grid);
    }

    void InitItemGrid(int32 InIndex)
    {
        EItemDetailType ItemType = CombatPrePackMgr.GetItemTypeByTabIndex(InIndex);
        TArray<FQuantityItemData> ItemList = CombatPrePackMgr.GetItemTypeList(ItemType);
        ListItem.SetItemCount(ItemList.Num());
    }

    void InitBagItemList(TArray<FLocalItem> InLocalItemList)
    {
        Log(f"InitBagItemList Container {InLocalItemList.Num()}");
        InitBagGrid();
        SetBagNum();
        SetBagProgressBar();
        SetErrorTips();
        SetCarryingValue();
    }

    void CreateTabList()
    {
        TArray<FNeonTabItemLv3Data> TabDataArr = CombatPrePackMgr.GetTabItemData();
        for (auto TabData : TabDataArr)
        {
            UUserWidget TmpItem = ListTab.CreateEntry();
            UNeonTabItemLv3 Item = Cast<UNeonTabItemLv3>(TmpItem);
            Item.SetData(TabData);
            Item.OnItemSelected.AddUFunction(this, n"OnClickedTabItemHandle");
            TabItemWidgetArr.Add(Item);
        }

        for(auto ItemWidget : TabItemWidgetArr)
        {
            ItemWidget.SetSelectState(ItemWidget.GetTabIndex() == DefaultTabIndex);
        }
    }

    void SetBagNum()
    {
        int32 BagItemNum = LocalItemList.Num();
		TxtBagNum.SetText(FText::FromString(String::Conv_IntToString(BagItemNum)));
    }

    void SetMaxBagNum()
    {
        int32 BagCapacity = CombatPrePackMgr.GetCombatPreBackCapacity();
		TxtBagMaxNum.SetText(FText::FromString(String::Conv_IntToString(BagCapacity)));
    }

    void SetBagProgressBar()
    {
        int32 BagItemNum = LocalItemList.Num();
        int32 BagCapacity = CombatPrePackMgr.GetCombatPreBackCapacity();
        float32 Per = float32(BagItemNum) / float32(BagCapacity);
        BagBar.SetPercent(Per);
    }

    void SetErrorTips()
    {
        FEquipmentErrorData ErrorData = CombatPrePackMgr.GetErrorTipsData();
        ViewUtil::SetActive(WBPErrorTips_Bag, ErrorData.ErrorLevel != -1);
        if(ErrorData.ErrorLevel == -1) return;

        WBPErrorTips_Bag.SetData(ErrorData);
    }

    void SetCarryingValue()
    {
        int32 SlotValue = EquipSys.GetSlotItemCarryingValue();
        int32 TotalValue = CombatPrePackMgr.GetCombatPreBackCarryingValue();
        TxtBalance.SetText(StringUtil::FormatInt(SlotValue + TotalValue));
    }

//#region 事件定义
    UFUNCTION()
    void OnBtnBackClick()
    {
        Log("UNeonEquipmentBag OnBtnBackClick");
        BackToEquipmentPanel();
        // bool bHasSaveEquipment = CombatPrePackMgr.bConfirmEquipped;
        // if (bHasSaveEquipment)
        // {
        //     BackToEquipmentPanel();
        // }
        // else
        // {
        //     ShowVerifyPopup(NeonL10N::GetCodeText("1102"), EQuipmentVerifyPopupFrom::BagEsc, "CombatPreBagSave");
        // }
    }

    UFUNCTION()
    void OnBtnConfirmClick()
    {
        Log("UNeonEquipmentBag OnBtnConfirmClick");
        // bool bHasEquipmentEnough = CombatPrePackMgr.HasEquipmentEnough();
        // if (bHasEquipmentEnough)
        // {
        //     BackToEquipmentPanel();
        // }
        // else
        // {
        //     ShowVerifyPopup(CombatPrePackMgr.GetSpaceBarPopupTitle(), EQuipmentVerifyPopupFrom::BagSpace, "CombatPreBagCheck");
        // }

        // 策划需求：不再check，直接返回。
        BackToEquipmentPanel();
    }

    UFUNCTION()
    void OnClickedTabItemHandle(UNeonTabItemLv3 Item, int32 Index)
    {
        Log(f"OnClickedTabItemHandle======{Index}");
        if (SelectTabIndex == Index) return;
        SelectTabIndex = Index;
        TArray<UUserWidget> UserWidgetArr = ListTab.GetAllEntries();
        for(auto Tmp : UserWidgetArr)
        {
            UNeonTabItemLv3 TmpItem = Cast<UNeonTabItemLv3>(Tmp);
            bool bIsSelected = SelectTabIndex == TmpItem.GetTabIndex() ? true : false;
            TmpItem.SetSelectState(bIsSelected);
        }
        InitItemGrid(SelectTabIndex);
    }

    UFUNCTION()
    void UpdateListItem(UWidget InItem, int32 InIndex)
    {
        Log(f"UpdateListItem: {InIndex}");
        
        int TmpIndex = SelectTabIndex;
        if(TmpIndex < 0)
        {
            TmpIndex = DefaultTabIndex;
        }
        EItemDetailType ItemType = CombatPrePackMgr.GetItemTypeByTabIndex(TmpIndex);
        UNeonQuantityItem ItemQuannityWidget = Cast<UNeonQuantityItem>(InItem);
        if(ItemQuannityWidget !=nullptr)
        {

            TArray<FQuantityItemData> ItemList = CombatPrePackMgr.GetItemTypeList(ItemType);
            FQuantityItemData ItemData = FQuantityItemData();
            if(ItemList.IsValidIndex(InIndex))
            {
                ItemData = ItemList[InIndex];
                ItemQuannityWidget.SetData(ItemData);
            }
        }
    }

    UFUNCTION()
    void UpdateBagItemList(UWidget InItem, int32 InIndex)
    {
        UEquipItemWidget ItemWidget = Cast<UEquipItemWidget>(InItem);
        if(ItemWidget != nullptr)
        {
            FLocalItem ItemData;
            if(LocalItemList.IsValidIndex(InIndex))
            {
                ItemData = LocalItemList[InIndex];
            }
            ItemWidget.SetData(ItemData);
        }
    }

    UFUNCTION()
    void OnGetInventoryListData()
    {
        InitData();
    }

    UFUNCTION()
    void OnCartListChange()
    {
        SetErrorTips();
    }

    UFUNCTION()
	private void _OnMoneyDataChange(int32 IntMoneyType, int32 MoneyCount)
    {
        auto eMoneyType = EMoneyType(IntMoneyType);
        if(eMoneyType == EMoneyType::Common)
        {
            TxtValue.SetText(FText::AsNumber(MoneyCount, FNumberFormattingOptions())); 
        }
    }

    UFUNCTION(BlueprintOverride)
    private void OnReceiveInputActionWithTag(FGameplayTag InputTag)
    {
        if(InputTag == GameplayTags::UI_Action_Escape)
        {
            Log("UNeonEquipmentBag OnKeyDown, Escape");
            OnBtnBackClick();
        }
        else if(InputTag == GameplayTags::UI_Action_SPACE)
        {
            Log("UNeonEquipmentBag OnKeyDown, SpaceBar");
            OnBtnConfirmClick();
        }
    }

    void BackToEquipmentPanel()
    {
        ViewUtil::HideWnd(GameMainWndName::EquipmentBag);
        ViewUtil::ShowWnd(GameMainWndName::EquipmentPanel);
    }

    void ShowVerifyPopup(FText Title, EQuipmentVerifyPopupFrom InPopupFrom, FString OpenReasonStr)
    {
        //Error("ShowVerifyPopup");
        M_PopupFrom = InPopupFrom;
        
        FMsgBoxData MsgBoxData;
        MsgBoxData.ListenerObject = this;
        MsgBoxData.MsgStr = Title;
        MsgBoxData.OnlyOneType = OpenReasonStr;
        MsgBoxData.Btn1Str = NeonL10N::GetCodeText("Confirm");
        MsgBoxData.Btn2Str = NeonL10N::GetCodeText("Cancel");
        MsgBoxData.Btn1Fuc = n"OnVerifyEnterHandle";
        MsgBoxData.Btn2Fuc = n"OnCancelVerify";
        BagUtil::ShowMsgBox(MsgBoxData);
    }

    //弹窗回调
    UFUNCTION()
    void OnVerifyEnterHandle()
    {
        Log("OnVerifyEnterHandle");
       
        // if(M_PopupFrom == EQuipmentVerifyPopupFrom::BagEsc)
        // {
        //     BackToEquipmentPanel();
        //     NeonShoppingCartSys.ClearCart(EQuipmentInCartFrom::CombatPreBag);
        // }

        if(M_PopupFrom == EQuipmentVerifyPopupFrom::BagSpace)
        {
            CombatPrePackMgr.bConfirmEquipped = true;
            BackToEquipmentPanel();
        }
    }

    UFUNCTION()
    void OnCancelVerify()
    {
        // HUDUtil::ShowMouseAndFocusWidget(UMGWidget);
    }
//#endregion 事件定义
}