class UNeonEquipment_Panel : UWndBase
{

//#region REGION BIND WIDGET
    private UNeonEquipment_WeaponSelect_Item WBPWeaponSelect01;
    private UNeonEquipment_WeaponSelect_Item WBPWeaponSelect02;
    private UNeonEquipment_SkillSelect_Button WBPBtnSkill01;
    private UNeonEquipment_SkillSelect_Button WBPBtnSkill02;
    private UNeonEquipment_SkillInfo_Item WBPSkillInfo01;
    private UNeonEquipment_SkillInfo_Item WBPSkillInfo02;
    private UNeonEquipment_ChooseWeapon WBP_Equipment_ChooseWeapon;
    private UNeonEquipment_ChooseSkill WBP_Equipment_ChooseSkill;
    private UNeonEquipment_ChooseSkill WBP_Equipment_ChooseSkill_1;
    private UNeonEquipment_TakeBullet WBP_Equipment_TakeBullet;
    private UNeonEquipmentErrorTips WBPErrorTips_Weapon01;
    private UNeonEquipmentErrorTips WBPErrorTips_Weapon02;
    private UNeonEquipmentErrorTips WBPErrorTips_Bag;
    private UCommonTextBlock TxtName;
    private UCommonTextBlock TxtBtnComplete;
    private UCommonTextBlock TxtValue; //背包携带物品总价值
    private UCommonTextBlock TxtBalance; //当前余额
    private UButton BtnBag;
    private UButton Btn_ShowSkillPanel;
    private UButton Btn_Close_ChooseWeapon;
    private UButton Btn_Close_TakeBullet;
    private UButton Btn_Close_ChooseSkill;
    private UButton Btn_Close_ChooseSkill_Q;
    private UButton BtnComplete;
    private UButton BtnRight;
    private UButton BtnLeft;
    private UButton BtnBack;
    private UImage ImgCurrency;
    private URichTextBox RichTextBox_106;
    

//#endregion REGION BIND WIDGET


//#region REGION PROPERTIES

    //装备子系统
    private UNeonEquipmentSubsystem EquipSys;

    //角色数据子系统
    private UNeonCharDataSubSystem CharDataSys;

    // 角色技能数据子系统（用于获取已解锁角色列表）
    private UNeonRoleDataSubsystem RoleSkillDataSys;

    //装备背包子系统
    private UNeonCombatPrePackSubsystem CombatPrePackSys;

    UCommonItemListPopup ItemListPopup;
    EQuipmentVerifyPopupFrom M_PopupFrom;

    UNeonShoppingCartSubsystem NeonShoppingCartSys;
    UShopDataSystem ShopDataSys;

    private TMap<UUserWidget,bool> SelectedItems;//Key:被选中的控件 Value:是否为子弹   理论上这个Map里只存储一组数据

    // 已解锁角色列表（用于左右切换）
    private TArray<int32> UnlockedRoleIDs;

    private bool _bIsShowShopCartListForAutoEquip = false;

    private const FName _DELAY_CHECK_AUTO_EQUIP_RESULT = n"_DelayToCheckAutoEquip";

//#endregion REGION PROPERTIES
    
    UFUNCTION(BlueprintOverride)
    void OnCreated()
    {
        WBPWeaponSelect01 = Cast<UNeonEquipment_WeaponSelect_Item>(UMGWidget.FindChildWidget(n"WBPWeaponSelect01"));
        WBPWeaponSelect02 = Cast<UNeonEquipment_WeaponSelect_Item>(UMGWidget.FindChildWidget(n"WBPWeaponSelect02"));
        WBPBtnSkill01 = Cast<UNeonEquipment_SkillSelect_Button>(UMGWidget.FindChildWidget(n"WBPBtnSkill01"));
        WBPBtnSkill02 = Cast<UNeonEquipment_SkillSelect_Button>(UMGWidget.FindChildWidget(n"WBPBtnSkill02"));
        WBPSkillInfo01 = Cast<UNeonEquipment_SkillInfo_Item>(UMGWidget.FindChildWidget(n"WBPSkillInfo01"));
        WBPSkillInfo02 = Cast<UNeonEquipment_SkillInfo_Item>(UMGWidget.FindChildWidget(n"WBPSkillInfo02"));
        WBP_Equipment_ChooseWeapon = Cast<UNeonEquipment_ChooseWeapon>(UMGWidget.FindChildWidget(n"WBP_Equipment_ChooseWeapon"));
        WBP_Equipment_ChooseSkill = Cast<UNeonEquipment_ChooseSkill>(UMGWidget.FindChildWidget(n"WBP_Equipment_ChooseSkill"));
        WBP_Equipment_ChooseSkill_1 = Cast<UNeonEquipment_ChooseSkill>(UMGWidget.FindChildWidget(n"WBP_Equipment_ChooseSkill_1"));
        WBP_Equipment_TakeBullet = Cast<UNeonEquipment_TakeBullet>(UMGWidget.FindChildWidget(n"WBP_Equipment_TakeBullet"));
        WBPErrorTips_Weapon01 = Cast<UNeonEquipmentErrorTips>(UMGWidget.FindChildWidget(n"WBPErrorTips_Weapon01"));
        WBPErrorTips_Weapon02 = Cast<UNeonEquipmentErrorTips>(UMGWidget.FindChildWidget(n"WBPErrorTips_Weapon02"));
        WBPErrorTips_Bag = Cast<UNeonEquipmentErrorTips>(UMGWidget.FindChildWidget(n"WBPErrorTips_Bag"));
        TxtName = Cast<UCommonTextBlock>(UMGWidget.FindChildWidget(n"TxtName"));
        TxtBtnComplete = Cast<UCommonTextBlock>(UMGWidget.FindChildWidget(n"TxtBtnComplete"));
        TxtValue = Cast<UCommonTextBlock>(UMGWidget.FindChildWidget(n"TxtValue"));
        TxtBalance = Cast<UCommonTextBlock>(UMGWidget.FindChildWidget(n"TxtBalance"));
        BtnBag = Cast<UButton>(UMGWidget.FindChildWidget(n"BtnBag"));
        Btn_ShowSkillPanel = Cast<UButton>(UMGWidget.FindChildWidget(n"Btn_ShowSkillPanel"));
        Btn_Close_ChooseWeapon = Cast<UButton>(UMGWidget.FindChildWidget(n"Btn_Close_ChooseWeapon"));
        Btn_Close_TakeBullet = Cast<UButton>(UMGWidget.FindChildWidget(n"Btn_Close_TakeBullet"));
        Btn_Close_ChooseSkill = Cast<UButton>(UMGWidget.FindChildWidget(n"Btn_Close_ChooseSkill"));
        Btn_Close_ChooseSkill_Q = Cast<UButton>(UMGWidget.FindChildWidget(n"Btn_Close_ChooseSkill_Q"));
        BtnComplete = Cast<UButton>(UMGWidget.FindChildWidget(n"BtnComplete"));
        BtnRight = Cast<UButton>(UMGWidget.FindChildWidget(n"BtnRight"));
        BtnLeft = Cast<UButton>(UMGWidget.FindChildWidget(n"BtnLeft"));
        BtnBack = Cast<UButton>(UMGWidget.FindChildWidget(n"BtnBack"));
        ImgCurrency = Cast<UImage>(UMGWidget.FindChildWidget(n"ImgCurrency"));
        RichTextBox_106 = Cast<URichTextBox>(UMGWidget.FindChildWidget(n"RichTextBox_106"));

        UMGWidget.bIsFocusable = false;
        RegisterUIInputActionByTag(GameplayTags::UI_Action_Escape);
        RegisterUIInputActionByTag(GameplayTags::UI_Action_SPACE);
    }

    UFUNCTION(BlueprintOverride)
    void OnShow()
    {
        BtnBag.OnClicked.AddUFunction(this,n"OnBtnBagClicked");
        WBPBtnSkill01.OnSkillClicked.AddUFunction(this,n"OnBtnSkill01Clicked");
        WBPBtnSkill02.OnSkillClicked.AddUFunction(this,n"OnBtnSkill02Clicked");
        Btn_ShowSkillPanel.OnClicked.AddUFunction(this,n"OnBtnShowSkillPanelClicked");
        Btn_ShowSkillPanel.OnHovered.AddUFunction(this,n"OnBtnShowSkillPanelHovered");
        Btn_ShowSkillPanel.OnUnhovered.AddUFunction(this,n"OnBtnShowSkillPanelUnhovered");
        BtnComplete.OnClicked.AddUFunction(this,n"OnBtnCompleteClicked");
        BtnRight.OnClicked.AddUFunction(this,n"OnBtnRightClicked");
        BtnLeft.OnClicked.AddUFunction(this,n"OnBtnLeftClicked");
        BtnBack.OnClicked.AddUFunction(this,n"OnBtnBackClicked");
        WBPWeaponSelect01.OnWeaponClick.AddUFunction(this,n"OnSmallWeaponInfoClick");
        WBPWeaponSelect02.OnWeaponClick.AddUFunction(this,n"OnHeavyWeaponInfoClick");
        BtnComplete.OnHovered.AddUFunction(this,n"OnBtnCompleteHovered");
        BtnComplete.OnUnhovered.AddUFunction(this,n"OnBtnCompleteUnHovered");

        Btn_Close_ChooseWeapon.SetVisibility(ESlateVisibility::Collapsed);
        Btn_Close_ChooseWeapon.OnClicked.AddUFunction(this, n"_OnClickAtCloseWeaponChooseBtn");

        Btn_Close_TakeBullet.SetVisibility(ESlateVisibility::Collapsed);
        Btn_Close_TakeBullet.OnClicked.AddUFunction(this, n"_OnClickAtCloseTakeBulletBtn");

        Btn_Close_ChooseSkill.SetVisibility(ESlateVisibility::Collapsed);
        Btn_Close_ChooseSkill.OnClicked.AddUFunction(this, n"_OnClickAtCloseChooseSkillBtn");

        Btn_Close_ChooseSkill_Q.SetVisibility(ESlateVisibility::Collapsed);
        Btn_Close_ChooseSkill_Q.OnClicked.AddUFunction(this, n"_OnClickAtCloseChooseSkillQBtn");


        WBP_Equipment_ChooseSkill.OnSkillSelectedEvent.AddUFunction(this,n"OnSkillSelected");
        WBP_Equipment_ChooseSkill_1.OnSkillSelectedEvent.AddUFunction(this,n"OnSkillSelected");

        auto ClientSysMgr = UNeonClientSysMgr::Get();
        EquipSys = ClientSysMgr.NeonEquipmentSys;
        CharDataSys = ClientSysMgr.NeonCharDataSys;
        RoleSkillDataSys = ClientSysMgr.NeonRoleSkillDataSys;
        CombatPrePackSys = ClientSysMgr.NeonCombatPrePackSys;
        NeonShoppingCartSys = ClientSysMgr.NeonShoppingCartSys;
        ShopDataSys = ClientSysMgr.ShopDataSys;
        CharDataSys.OnSelectedHeroChanged.AddUFunction(this, n"OnSelectedHeroChanged");
        EquipSys.SlotListEvent.AddUFunction(this, n"OnSlotListChanged");
        EquipSys.LocalSlotChangedEvent.AddUFunction(this, n"OnLocalSlotChanged");
        EquipSys.SlotEquipEvent.AddUFunction(this, n"OnSlotEquipChanged");
        EquipSys.SlotUnequipEvent.AddUFunction(this, n"OnSlotUnequipChanged");
        EquipSys.bConfirmEquipped = false;
        NeonShoppingCartSys.CartListChangeEvent.AddUFunction(this, n"OnCartListChange");
        CombatPrePackSys.LocalItemChangeEvent.AddUFunction(this, n"OnCombatPreBagItemChanged");
        _bIsShowShopCartListForAutoEquip = false;
        if (IsValid(RoleSkillDataSys))
        {
            RoleSkillDataSys.RoleDataChangedEvent.AddUFunction(this, n"OnRoleSkillDataChanged");
        }
        ClientSysMgr.UIDataObserveSys.AddListenerWithDataType(EUIDataEventType::eMainPlayerMoneyChanged, this, n"_OnMoneyDataChange");
        HideAllSelecPanel();
        RefreshUnlockedRoleList();
        UpdateRoleInfo();
        PlaySequenceAni();
        SetErrorTips();
        SetCompleteText();
        SetCarryingValue();
        SetResurrectCount();
        SelectedItems.Empty();
        HUDUtil::PlayOpenSound(UMGWidget);

        UpdateErrorTips();
    }

    UFUNCTION(BlueprintOverride)
    void OnHide()
    {
        BtnBag.OnClicked.Unbind(this,n"OnBtnBagClicked");
        WBPBtnSkill01.OnSkillClicked.Unbind(this,n"OnBtnSkill01Clicked");
        WBPBtnSkill02.OnSkillClicked.Unbind(this,n"OnBtnSkill02Clicked");
        Btn_ShowSkillPanel.OnClicked.Unbind(this,n"OnBtnShowSkillPanelClicked");
        BtnComplete.OnClicked.Unbind(this,n"OnBtnCompleteClicked");
        BtnRight.OnClicked.Unbind(this,n"OnBtnRightClicked");
        BtnLeft.OnClicked.Unbind(this,n"OnBtnLeftClicked");
        BtnBack.OnClicked.Unbind(this,n"OnBtnBackClicked");
        WBPWeaponSelect01.OnWeaponClick.Unbind(this,n"OnSmallWeaponInfoClick");
        WBPWeaponSelect02.OnWeaponClick.Unbind(this,n"OnHeavyWeaponInfoClick");
        BtnComplete.OnHovered.Unbind(this,n"OnBtnCompleteHovered");
        BtnComplete.OnUnhovered.Unbind(this,n"OnBtnCompleteUnHovered");

        EquipSys.LocalSlotChangedEvent.Unbind(this, n"OnLocalSlotChanged");
        EquipSys.SlotEquipEvent.Unbind(this, n"OnSlotEquipChanged");
        EquipSys.SlotUnequipEvent.Unbind(this, n"OnSlotUnequipChanged");
        CombatPrePackSys.LocalItemChangeEvent.Unbind(this, n"OnCombatPreBagItemChanged");
        NeonShoppingCartSys.CartListChangeEvent.Unbind(this, n"OnCartListChange");
        if (IsValid(RoleSkillDataSys))
        {
            RoleSkillDataSys.RoleDataChangedEvent.Unbind(this, n"OnRoleSkillDataChanged");
        }
        _bIsShowShopCartListForAutoEquip = false;
        UNeonClientSysMgr::Get().UIDataObserveSys.RemoveListenerWithDataType(EUIDataEventType::eMainPlayerMoneyChanged, this);
        UnBindItemListPopup();
        RemoveOtherItemSelectState();

        HUDUtil::PlayCloseSound(UMGWidget);
    }

    void UnBindItemListPopup()
    {
        if(ItemListPopup !=nullptr)
        {
            ItemListPopup.OnEnter.Unbind(this, n"OnItemListPopupEnterHandle");
            ItemListPopup.OnCancel.Unbind(this, n"OnItemListPopupCancelHandle");
        }
    }

//#region REGION Button CallBacks
    UFUNCTION()
    void OnSkillSelected(int32 SkillID, bool bIsUltimateSkill)
    {
        if(SkillID <= 0)
            return;

        RemoveOtherItemSelectState();
        // if(bIsUltimateSkill)
        //     WBPBtnSkill01.ResetItemSelectState();
        // else
        //     WBPBtnSkill02.ResetItemSelectState();
    }
    
    UFUNCTION()
    void OnBtnBagClicked()
    {
        Log("UNeonEquipment_Panel OnBtnBagClicked");
        ViewUtil::HideWnd(GameMainWndName::EquipmentPanel);
        ViewUtil::ShowWnd(GameMainWndName::EquipmentBag);
    }

    UFUNCTION()
    private void _OnClickAtCloseWeaponChooseBtn()
    {
        //Warning("_OnClickAtCloseWeaponChooseCloseBtn");
        ViewUtil::SetActive(WBP_Equipment_ChooseWeapon, false);
        Btn_Close_ChooseWeapon.SetVisibility(ESlateVisibility::Collapsed);
    }

    UFUNCTION()
    private void _OnClickAtCloseTakeBulletBtn()
    {
        //Warning("_OnClickAtCloseTakeBulletBtn");
        ViewUtil::SetActive(WBP_Equipment_TakeBullet, false);
        Btn_Close_TakeBullet.SetVisibility(ESlateVisibility::Collapsed);
    }

    UFUNCTION()
    private void _OnClickAtCloseChooseSkillBtn()
    {
        //Warning("_OnClickAtCloseChooseSkillBtn");
        ViewUtil::SetActive(WBP_Equipment_ChooseSkill, false);
        Btn_Close_ChooseSkill.SetVisibility(ESlateVisibility::Collapsed);
    }

    UFUNCTION()
    private void _OnClickAtCloseChooseSkillQBtn()
    {
        //Warning("_OnClickAtCloseChooseSkillQBtn");
        ViewUtil::SetActive(WBP_Equipment_ChooseSkill_1, false);
        Btn_Close_ChooseSkill_Q.SetVisibility(ESlateVisibility::Collapsed);
    }

    UFUNCTION()
    void OnBtnSkill01Clicked(UNeonEquipment_SkillSelect_Button SkillBtn)
    {
        if(SkillBtn != WBPBtnSkill01)
        {
            return;
        }

        if(!IsItemSelected(SkillBtn,false))
        {
            RemoveOtherItemSelectState();
            SkillBtn.PlaySelectAnimation();
            SelectedItems.Add(SkillBtn, false);
        }

        Log("UNeonEquipment_Panel OnBtnSkill01Clicked");
        HideAllSelecPanel();
        WBP_Equipment_ChooseSkill.SetData(EquipSys.UltimateSkillSlotID, true);
        ViewUtil::SetActive(WBP_Equipment_ChooseSkill, true);
        Btn_Close_ChooseSkill.SetVisibility(ESlateVisibility::Visible);
    }

    UFUNCTION()
    void OnBtnSkill02Clicked(UNeonEquipment_SkillSelect_Button SkillBtn)
    {
        if(SkillBtn != WBPBtnSkill02)
        {
            return;
        }

        if(!IsItemSelected(SkillBtn,false))
        {
            RemoveOtherItemSelectState();
            SkillBtn.PlaySelectAnimation();
            SelectedItems.Add(SkillBtn, false);
        }
        
        Log("UNeonEquipment_Panel OnBtnSkill02Clicked");
        HideAllSelecPanel();
        WBP_Equipment_ChooseSkill_1.SetData(EquipSys.CharacterSkillQSlotID, false);
        ViewUtil::SetActive(WBP_Equipment_ChooseSkill_1, true);
        Btn_Close_ChooseSkill_Q.SetVisibility(ESlateVisibility::Visible);
    }

    UFUNCTION()
    void OnBtnShowSkillPanelClicked()
    {
        Log("UNeonEquipment_Panel OnBtnShowSkillPanelClicked");
    }

    UFUNCTION()
    void OnBtnShowSkillPanelHovered()
    {
        Log("UNeonEquipment_Panel OnBtnShowSkillPanelHovered");
        auto CurHeroConfig = CharDataSys.GetCurHeroConfig();
        FItemHoverTipsFrameData HoverTipData;
        HoverTipData.ItemCfgID = CurHeroConfig.ID;
        ClientGameUitls::ShowCommonHoverTipsFrame(HoverTipData);
    }

    UFUNCTION()
    void OnBtnShowSkillPanelUnhovered()
    {
        Log("UNeonEquipment_Panel OnBtnShowSkillPanelUnhovered");
        ClientGameUitls::HideCommonHoverTipsFrame();
    }
    
    UFUNCTION()
    void OnBtnCompleteClicked()
    {
        Log("UNeonEquipment_Panel OnBtnCompleteClicked");
        RemoveOtherItemSelectState();
        //无订单
        TArray<FCommonPopupItemData> ItemArr = NeonShoppingCartSys.GetOrderList();
        if (ItemArr.IsEmpty())
        {
            // bool bHasEquipmentEnough = EquipSys.HasEquipmentEnough();
            // if(bHasEquipmentEnough)
            // {
            //     EquipSys.bConfirmEquipped = true;
            //     BackToRoomTeam();
            //     HidePopup();
            //     return;
            // }
            
            // ShowVerifyPopup(NeonL10N::GetCodeText("1101"), EQuipmentVerifyPopupFrom::EquipCompleteBtn, "EquipCompleteBtn");
            // return;

            if(!EquipSys.HasEquipmentEnough() || !CombatPrePackSys.HasEquipmentEnough())
            {
                // 提示装备不足，是否自动装备
                FMsgBoxData ConfirmAutoEquip;
                ConfirmAutoEquip.BtnNum = 2;
                ConfirmAutoEquip.MsgStr = NeonL10N::GetCodeText("Equipment_DecideAutoEquip"); // 携带道具数量不满足要求，是否执行自动装配流程？ // "Equipment_NotifyFinishAutoEquip"
                ConfirmAutoEquip.ListenerObject = this;
                ConfirmAutoEquip.OnlyOneType = "DecideAutoEquip";
                ConfirmAutoEquip.Btn1Str = NeonL10N::GetCodeText("BtnDesc_StartEquipManually");
                ConfirmAutoEquip.Btn2Str = NeonL10N::GetCodeText("BtnDesc_StartEquipAuto");
                ConfirmAutoEquip.Btn2Fuc = n"_OnConfirmDoAutoEquip";
                ConfirmAutoEquip.bUseBlur = true;

                BagUtil::ShowMsgBox(ConfirmAutoEquip);
            }
            else
            {
                EquipSys.bConfirmEquipped = true;
                HidePopup();
                BackToRoomTeam();
            }
        }
        else
        {
            //有订单
            ShowItemListPopup(ItemArr, false);
        }
    }

    UFUNCTION()
    private void _OnConfirmDoAutoEquip()
    {
        Log("_OnConfirmDoAutoEquip");

        NeonShoppingCartSys.ClearCart(EQuipmentInCartFrom::All); // 简单起见：先清空购物车。

        if(!EquipSys.HasEquipmentEnough())
        {
            EquipSys.TryDoAutoEquip();
        }
        else
        {
            EquipSys.bConfirmEquipped = true;
        }

        if(!CombatPrePackSys.HasEquipmentEnough())
        {
            CombatPrePackSys.TryDoAutoFillPrePack();
        }

        //有购买订单
        TArray<FCommonPopupItemData> ItemArr = NeonShoppingCartSys.GetOrderList();
        if (!ItemArr.IsEmpty())
        {
            ShowItemListPopup(ItemArr, true);
        }
        else
        {
            ClientGameUitls::ShowCommonTips(NeonL10N::GetCodeText("Mesg_AutoEquip_Succ")); // 一键配装完成。

            HidePopup();
            BackToRoomTeam();
        }
    }
    
    UFUNCTION()
    void OnBtnRightClicked()
    {
        RemoveOtherItemSelectState();
        Log("UNeonEquipment_Panel OnBtnRightClicked");
        SelectNextUnlockedRole(false);
        
    }
    
    UFUNCTION()
    void OnBtnLeftClicked()
    {
        RemoveOtherItemSelectState();
        Log("UNeonEquipment_Panel OnBtnLeftClicked");
        SelectNextUnlockedRole(true);
    }
    
    UFUNCTION()
    void OnBtnBackClicked()
    {
        Log("UNeonEquipment_Panel OnBtnBackClicked");
        // if(EquipSys.bConfirmEquipped)
        // {
        //     BackToRoomTeam();
        //     HidePopup();
        // }
        // else
        // {
        //     ShowVerifyPopup(NeonL10N::GetCodeText("1109"), EQuipmentVerifyPopupFrom::EquipSlotESC, "EquipSlotESC");
        // }
        NeonShoppingCartSys.ClearCart(EQuipmentInCartFrom::All);

        HidePopup();
        BackToRoomTeam();   
    }

    UFUNCTION()
    void OnSmallWeaponInfoClick(UNeonEquipment_WeaponSelect_Item InWidget, bool InIsWeapon)
    {
        //如果当前点击的控件已经被选中，且同属于武器或子弹，则不再播放选中动画
        if(!IsItemSelected(InWidget,InIsWeapon))
        {
            RemoveOtherItemSelectState();
            InWidget.PlaySelectAnimation(InIsWeapon);
            SelectedItems.Add(InWidget, InIsWeapon);
        }

        OnWeaponInfoClick(EquipSys.SmallWeaponSlotID, InWidget, InIsWeapon);
    }

    UFUNCTION()
    void OnHeavyWeaponInfoClick(UNeonEquipment_WeaponSelect_Item InWidget, bool InIsWeapon)
    {
        if(!IsItemSelected(InWidget,InIsWeapon))
        {
            RemoveOtherItemSelectState();
            InWidget.PlaySelectAnimation(InIsWeapon);
            SelectedItems.Add(InWidget, InIsWeapon);
        }
        OnWeaponInfoClick(EquipSys.HeavyWeaponSlotID, InWidget, InIsWeapon);
    }

    //移除其他控件的选中状态
    void RemoveOtherItemSelectState()
    {
        for(auto It : SelectedItems)
        {
            UUserWidget Item = It.GetKey();
            UNeonEquipment_WeaponSelect_Item WeaponInfoItem = Cast<UNeonEquipment_WeaponSelect_Item>(Item);
            if(IsValid(WeaponInfoItem))
            {
                bool bIsWeapon = It.GetValue();
                WeaponInfoItem.ResetItemSelectState(bIsWeapon);
            }
            else
            {
                UNeonEquipment_SkillSelect_Button SkillInfoItem = Cast<UNeonEquipment_SkillSelect_Button>(Item);
                if(IsValid(SkillInfoItem))
                {
                    SkillInfoItem.ResetItemSelectState();
                }
            }
        }
        SelectedItems.Empty();
    }

    //判断当前被点击的Button是否被选中
    bool IsItemSelected(UUserWidget InWidget,bool bIsWeapon)
    {
        return SelectedItems.Contains(InWidget) && SelectedItems[InWidget] == bIsWeapon;
    }
    
    void OnWeaponInfoClick(int32 InSlotID, UNeonEquipment_WeaponSelect_Item InWidget, bool InIsWeapon)
    {
        if(!IsValid(InWidget))
        {
            Log("UNeonEquipment_Panel OnWeaponInfoClick WeaponInfoItem is null");
            return;
        }

        Log(f"UNeonEquipment_Panel OnWeaponInfoClick InIsWeapon:{InIsWeapon}");
        HideAllSelecPanel();
        if(InIsWeapon)
        {
            WBP_Equipment_ChooseWeapon.SetData(InSlotID);
            ViewUtil::SetActive(WBP_Equipment_ChooseWeapon, true);
            Btn_Close_ChooseWeapon.SetVisibility(ESlateVisibility::Visible);
        }
        else
        {
            WBP_Equipment_TakeBullet.SetData(InSlotID);
            ViewUtil::SetActive(WBP_Equipment_TakeBullet, true);
            Btn_Close_TakeBullet.SetVisibility(ESlateVisibility::Visible);
        }
    }

    void HideAllSelecPanel()
    {
        ViewUtil::SetActive(WBP_Equipment_ChooseSkill, false);
        Btn_Close_ChooseSkill.SetVisibility(ESlateVisibility::Collapsed);

        ViewUtil::SetActive(WBP_Equipment_ChooseWeapon, false);
        Btn_Close_ChooseWeapon.SetVisibility(ESlateVisibility::Collapsed);

        ViewUtil::SetActive(WBP_Equipment_TakeBullet, false);
        Btn_Close_TakeBullet.SetVisibility(ESlateVisibility::Collapsed);

        ViewUtil::SetActive(WBP_Equipment_ChooseSkill_1, false);
        Btn_Close_ChooseSkill_Q.SetVisibility(ESlateVisibility::Collapsed);
    }

    void BackToRoomTeam()
    {
        ViewUtil::HideWnd(GameMainWndName::EquipmentBag);
        ViewUtil::HideWnd(GameMainWndName::EquipmentPanel);
        ViewUtil::ShowWnd(GameMainWndName::RoomTeam);
        EquipSys.ClearLocalSlotItemList();
    }

    UFUNCTION()
    void OnItemListPopupEnterHandle()
    {
        Log("OnItemListPopupEnterHandle");

        // 检查货币是否足够
        auto ShoppingCarSys = UNeonClientSysMgr::Get().NeonShoppingCartSys;
        auto TotalMoneyCost = ShoppingCarSys.GetTotalCartValue();
        auto CurMoneyHaveCount = ClientGameUitls::GetMoneyCount(EMoneyType::Common);
        if(TotalMoneyCost > CurMoneyHaveCount)
        {
            ClientGameUitls::ShowCommonTips(NeonL10N::GetCodeText("MoneyNotEnough"));
        }
        else
        {
            if(_bIsShowShopCartListForAutoEquip)
            {
                _bIsShowShopCartListForAutoEquip = false;
                GetOrCreateTickContainer().RegisterOnceTick(_DELAY_CHECK_AUTO_EQUIP_RESULT, 0.1, FOnCommonTickFired(this, n"_DelayToCheckAutoEquipFinished"));
            }
            ShopDataSys.RequestC2SShopBatchItemPurchaseMsg();

            UnBindItemListPopup();
            HidePopup();
            BackToRoomTeam();  
        }  
    }

    UFUNCTION()
    void OnItemListPopupCancelHandle()
    {
        Log("OnItemListPopupCancelHandle");
        _bIsShowShopCartListForAutoEquip = false;
        UnBindItemListPopup();
        HidePopup();
    }

    UFUNCTION()
    private void _DelayToCheckAutoEquipFinished(float32 _DeltaTime)
    {
        if(EquipSys.HasEquipmentEnough() && CombatPrePackSys.HasEquipmentEnough())
        {
            ClientGameUitls::ShowCommonTips(NeonL10N::GetCodeText("Mesg_AutoEquip_Succ")); // 一键配装完成。
        }
    }

    UFUNCTION()
    void OnVerifyEnterHandle()
    {
        Log("OnVerifyEnterHandle");
        BackToRoomTeam();
        if(M_PopupFrom == EQuipmentVerifyPopupFrom::EquipCompleteBtn)
        {
            EquipSys.bConfirmEquipped = true;
        }
        else if(M_PopupFrom == EQuipmentVerifyPopupFrom::EquipSlotESC)
        {
            NeonShoppingCartSys.ClearCart(EQuipmentInCartFrom::All);
            
        }
    }
//#endregion REGION Button CallBacks
    
//#region REGION Setter
    
    void SetRoleName(FText Name)
    {
        TxtName.SetText(Name);
    }

    void SetCompleteText()
    {
        int32 TotalCost = NeonShoppingCartSys.GetTotalCartValue();
        int32 TotalCount = NeonShoppingCartSys.GetTotalCartCount();
        if(TotalCost == 0 && TotalCount == 0)
        {
            TxtBtnComplete.SetText(NeonL10N::GetCodeText("EquipComplete"));
            ViewUtil::SetActive(ImgCurrency, false);
            return;
        }
        
        ViewUtil::SetActive(ImgCurrency, true);
        TxtBtnComplete.SetText(Text::Conv_IntToText(TotalCost));
    }

    /**复活次数 */
    void SetResurrectCount()
    {
        int32 FreeResurrctCount = UNeonClientSysMgr::Get().NeonRoomMgrSys.GetCurFreeResurrectCount();
        int32 ResurrectCount = CombatPrePackSys.GetCombatBackItemNumByCfgId(50501101) + NeonShoppingCartSys.GetItemCountInCart(50501101);
        if(ResurrectCount > 0)
        {
            FString Str = f"{FreeResurrctCount}<span color=\"#e5c850\">+{ResurrectCount}</>";
            RichTextBox_106.SetText(FText::FromString(Str));
        }
        else
        {
            RichTextBox_106.SetText(FText::FromString(String::Conv_IntToString(FreeResurrctCount)));
        }
    }

    /**携带价值 */
    void SetCarryingValue()
    {
        int32 SlotValue = EquipSys.GetSlotItemCarryingValue();
        int32 CombatPreBagValue = CombatPrePackSys.GetCombatPreBackCarryingValue();
        TxtValue.SetText(StringUtil::FormatInt(SlotValue + CombatPreBagValue));
    }

    void SetErrorTips()
    {
        FEquipmentErrorData ErrorData = CombatPrePackSys.GetErrorTipsData();
        ViewUtil::SetActive(WBPErrorTips_Bag, ErrorData.ErrorLevel != -1);
        if(ErrorData.ErrorLevel == -1) return;

        WBPErrorTips_Bag.SetData(ErrorData);
    }

    /**装备确认弹窗 */
    void ShowVerifyPopup(FText Title, EQuipmentVerifyPopupFrom InPopupFrom, FString OpenReasonStr)
    {
        M_PopupFrom = InPopupFrom;

        FMsgBoxData MsgBoxData;
        MsgBoxData.ListenerObject = this;
        MsgBoxData.MsgStr = Title;
        MsgBoxData.OnlyOneType = "ShowEquipVerify";
        MsgBoxData.Btn1Str = NeonL10N::GetCodeText("Confirm");
        MsgBoxData.Btn2Str = NeonL10N::GetCodeText("Cancel");
        MsgBoxData.Btn1Fuc = n"OnVerifyEnterHandle";
        MsgBoxData.Btn2Fuc = n"HidePopUp";
        BagUtil::ShowMsgBox(MsgBoxData);
    }

    //订单弹窗
    private void ShowItemListPopup(TArray<FCommonPopupItemData> ItemArr, bool bIsDoAutoEquip)
    {
        _bIsShowShopCartListForAutoEquip = bIsDoAutoEquip;

        FCommonPopupItemListPopupCfg TitleData;
        TitleData.TxtCancel = NeonL10N::GetCodeText("ContinueChoose");
        TitleData.TxtConfirm = NeonL10N::GetCodeText("ConfirmBuy");

        FFShowCommonPopupItemListEventData OnEnterData;
        OnEnterData.Obj = this;
        OnEnterData.FuncName = n"OnItemListPopupEnterHandle";
        FFShowCommonPopupItemListEventData OnCancelData;
        OnCancelData.Obj = this;
        OnCancelData.FuncName = n"OnItemListPopupCancelHandle";

        FShowCommonPopupItemListData ShowData;
        ShowData.TitleData = TitleData;
        ShowData.ItemList = ItemArr;
        ShowData.OnEnter = OnEnterData;
        ShowData.OnCancel = OnCancelData;

        ViewUtil::ShowCommonPopupItemList(ShowData);
    }

    UFUNCTION()
    void HidePopup()
    {
        ViewUtil::HideWnd(GameMainWndName::CommonPopupItemList);
    }
//#endregion REGION Setter

    UFUNCTION(BlueprintOverride)
	private void OnReceiveInputActionWithTag(FGameplayTag InputTag)
	{
		if (InputTag == GameplayTags::UI_Action_Escape)
		{
			Log(f"UNeonEquipment_Panel OnKeyDown, Escape, IsConfirm:{EquipSys.bConfirmEquipped}");
            // if(EquipSys.bConfirmEquipped)
            // {
            //     BackToRoomTeam();
            //     HidePopup();
            // }
            // else
            // {
            //     RemoveOtherItemSelectState();
            //     ShowVerifyPopup(NeonL10N::GetCodeText("1109"), EQuipmentVerifyPopupFrom::EquipSlotESC, "EquipSlotESC");
            // }

            // 新需求，esc不再弹二次确认框。
            NeonShoppingCartSys.ClearCart(EQuipmentInCartFrom::All);
            BackToRoomTeam();
            HidePopup();
		}
        else if(InputTag == GameplayTags::UI_Action_SPACE)
        {
            Log("UNeonEquipment_Panel OnKeyDown, SpaceBar");
            OnBtnCompleteClicked();
        }
	}

    UFUNCTION()
    void OnSelectedHeroChanged()
    {
        UpdateRoleInfo();
    }

    UFUNCTION()
    void OnRoleSkillDataChanged()
    {
        RefreshUnlockedRoleList();
    }

    UFUNCTION()
    void OnSlotEquipChanged()
    {
        UpdateSlots();
        UpdateErrorTips();
        SetCarryingValue();
    }

    UFUNCTION()
    void OnSlotUnequipChanged()
    {
        UpdateSlots();
        UpdateErrorTips();
        SetCarryingValue();
    }

    UFUNCTION()
    void OnSlotListChanged()
    {
        UpdateSlots();
        UpdateErrorTips();
        SetCarryingValue();
    }

    UFUNCTION()
    void OnLocalSlotChanged()
    {
        UpdateSlots();
        UpdateErrorTips();
        SetCarryingValue();
    }

    UFUNCTION()
    void OnCartListChange()
    {
        //配置完成按钮
        SetCompleteText();
        //告警提示
        SetErrorTips();
        SetCarryingValue();
    }

    void UpdateRoleInfo()
    {
        auto CurHeroConfig = CharDataSys.GetCurHeroConfig();
        SetRoleName(DTConfigUtil::GetItemCfgByID(CurHeroConfig.ID).Name); // 英雄的名称读物品表。

        int32 CoreSkillID = CharDataSys.GetCurHeroConfig().CoreSkillID;
        if(CoreSkillID > 0)
        {
            WBPSkillInfo01.SetData(CoreSkillID,NeonL10N::GetCodeText("Skill_type_Charge"));
        }

        TArray<int32> PassiveSkillIDs = CharDataSys.GetCurHeroConfig().PassiveSkillIDs;
        if(PassiveSkillIDs.Num() > 0)
        {
            WBPSkillInfo02.SetData(PassiveSkillIDs[0],NeonL10N::GetCodeText("Skill_type_Passive"));
        }
        UpdateSlots();
        OnLocalSlotChanged();
    }

    // 刷新已解锁角色列表
    private void RefreshUnlockedRoleList()
    {
        UnlockedRoleIDs.Empty();
        if (IsValid(RoleSkillDataSys))
        {
            UnlockedRoleIDs = RoleSkillDataSys.GetUnlockedRoleIDs();
        }
    }

    // 左右切换角色：仅在已解锁角色中循环
    private void SelectNextUnlockedRole(bool bLeft)
    {
        if (UnlockedRoleIDs.Num() <= 0)
        {
            return;
        }

        int32 CurHeroID = CharDataSys.GetCurHeroConfigID();
        int32 CurIndex = UnlockedRoleIDs.FindIndex(CurHeroID);
        if (CurIndex < 0)
        {
            CurIndex = 0;
        }

        int32 NextIndex = CurIndex;
        if (UnlockedRoleIDs.Num() > 1)
        {
            NextIndex = bLeft
                ? (CurIndex - 1 + UnlockedRoleIDs.Num()) % UnlockedRoleIDs.Num()
                : (CurIndex + 1) % UnlockedRoleIDs.Num();
        }

        int32 TargetRoleID = UnlockedRoleIDs[NextIndex];
        if (TargetRoleID > 0 && TargetRoleID != CurHeroID)
        {
            CharDataSys.RequestSelectHeroByCfgID(TargetRoleID);
        }
    }

    /** 更新槽 */
    void UpdateSlots()
    {
        FSlotItemInfo SlotItemInfo = FSlotItemInfo();
        
        SlotItemInfo = EquipSys.GetAllSlotItemInfoBySlotID(EquipSys.SmallWeaponSlotID);
        WBPWeaponSelect01.SetData(SlotItemInfo.ItemID, true); 
        
        SlotItemInfo = EquipSys.GetAllSlotItemInfoBySlotID(EquipSys.HeavyWeaponSlotID);
        WBPWeaponSelect02.SetData(SlotItemInfo.ItemID, false); 

        SlotItemInfo = EquipSys.GetLocalSlotItemInfoBySlotID(EquipSys.UltimateSkillSlotID);
        DTConfigUtil::GetUltimateSkillCfgByID(SlotItemInfo.ItemID).SkillCommonData.SkillIcon.LoadAsync(FOnSoftObjectLoaded(this, n"OnUltimateSkillIconLoaded"));
        
        SlotItemInfo = EquipSys.GetLocalSlotItemInfoBySlotID(EquipSys.CharacterSkillQSlotID);
        DTConfigUtil::GetNormalSkillCfgByID(SlotItemInfo.ItemID).SkillCommonData.SkillIcon.LoadAsync(FOnSoftObjectLoaded(this, n"OnNormalSkillIconLoaded"));
        
        //Log(f"[Equipment] UpdateSlots NormalSkillIcon={NormalSkillIcon.GetName()}");
    }

    UFUNCTION()
	private void OnNormalSkillIconLoaded(UObject LoadedObject)
    {
        UTexture2D NormalSkillIcon = Cast<UTexture2D>(LoadedObject);
        WBPBtnSkill02.SetData(NormalSkillIcon,NeonL10N::GetCodeText("Skill_type_tactical"));
    }

    UFUNCTION()
	private void OnUltimateSkillIconLoaded(UObject LoadedObject)
    {
        UTexture2D UltimateSkillIcon = Cast<UTexture2D>(LoadedObject);
        WBPBtnSkill01.SetData(UltimateSkillIcon,NeonL10N::GetCodeText("Skill_type_Ultimate"));
    }

    /** 红点更新 */
    void UpdateErrorTips()
    {
        FEquipmentErrorData ErrorData = EquipSys.GetErrorTipsDataBySlotID(EquipSys.SmallWeaponSlotID);
        ViewUtil::SetActive(WBPErrorTips_Weapon01, ErrorData.ErrorLevel >= 0);
        WBPErrorTips_Weapon01.SetData(ErrorData);

        ErrorData = EquipSys.GetErrorTipsDataBySlotID(EquipSys.HeavyWeaponSlotID);
        ViewUtil::SetActive(WBPErrorTips_Weapon02, ErrorData.ErrorLevel >= 0);
        WBPErrorTips_Weapon02.SetData(ErrorData);
    }

    UFUNCTION()
    void OnCombatPreBagItemChanged()
    {
        SetErrorTips();
        SetResurrectCount();
    }

    UFUNCTION()
    private void _OnMoneyDataChange(int32 IntMoneyType, int32 MoneyCount)
    {
        auto eMoneyType = EMoneyType(IntMoneyType);
        if(eMoneyType == EMoneyType::Common)
        {
            TxtBalance.SetText(FText::AsNumber(MoneyCount, FNumberFormattingOptions())); 
        }
    }

    private void PlaySequenceAni()
	{
		ALevelSequenceActor EnterSequenceActor;
		TArray<AActor> ActorList;
		Gameplay::GetAllActorsOfClass(ALevelSequenceActor, ActorList);
		for (AActor& SceneActor : ActorList)
		{
			auto SequenceActor = Cast<ALevelSequenceActor>(SceneActor);
			if (SequenceActor != nullptr && IsValid(SequenceActor.LevelSequenceAsset) && SequenceActor.LevelSequenceAsset.GetName().IsEqual(n"SEQ_Transition02"))
			{
				EnterSequenceActor = SequenceActor;
				break;
			}
		}

		if (EnterSequenceActor != nullptr)
		{
			auto Player = EnterSequenceActor.GetSequencePlayer();
			Player.Play();
		}
		else
		{
			Error("Can't find enter sequence actor in level!");
		}
	}

    UFUNCTION()
    void OnBtnCompleteHovered()
    {
        FLinearColor HoverColor = DTConfigUtil::GetLinearColorByName(n"TextHoverColor");
        TxtBtnComplete.SetColorAndOpacity(HoverColor);
    }

    UFUNCTION()
    void OnBtnCompleteUnHovered()
    {
        FLinearColor UnHoverColor = DTConfigUtil::GetLinearColorByName(n"TextUnHoverColor");
        TxtBtnComplete.SetColorAndOpacity(UnHoverColor);
    }
}