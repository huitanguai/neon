
class UStrategicSkillPage : UWndBase
{
    private UImage ImgSkillBg;
    private UButton BtnPlay;
    private ULoopScrollGrid ListSkill;
    private UCommonTextBlock TxtName;
    private UCommonTextBlock TxtTyep;
    private UCommonTextBlock TxtInfo;
    private ULoopAutoSizeScrollBox ListInfo;

    private UCommonActivatableWidgetSwitcher SwitcherStage;
    private UCommonTextBlock TxtPrice;
    private UButton BtnUnlock;

    private UCommonBackBtn BtnInstall;
    private UCommonBackBtn BtnBack;

    private UWidgetAnimation AnimUnlock;
    private UWidgetAnimation AnimReset;
    private bool bIsUnlockHolding = false;


    private UNeonUltimateSubsystem UltimateMgr = nullptr; 
    private UNeonEquipmentSubsystem EquipMgr = nullptr;
    private UNeonShoppingCartSubsystem ShoppingCartMgr = nullptr;
    private TArray<int32> AllUltimateSkillIDs;
    private int32 CurrentSelectedSkillID = 0;
    private int32 SlotID = 0;

    UFUNCTION(BlueprintOverride)
    void OnCreated()
    {
        ImgSkillBg = Cast<UImage>(UMGWidget.FindChildWidget(n"ImgSkillBg"));
        BtnPlay = Cast<UButton>(UMGWidget.FindChildWidget(n"BtnPlay"));
        ListSkill = Cast<ULoopScrollGrid>(UMGWidget.FindChildWidget(n"ListSkill"));
        TxtName = Cast<UCommonTextBlock>(UMGWidget.FindChildWidget(n"TxtName"));
        TxtTyep = Cast<UCommonTextBlock>(UMGWidget.FindChildWidget(n"TxtTyep"));
        TxtInfo = Cast<UCommonTextBlock>(UMGWidget.FindChildWidget(n"TxtInfo"));
        ListInfo = Cast<ULoopAutoSizeScrollBox>(UMGWidget.FindChildWidget(n"ListInfo"));

        SwitcherStage = Cast<UCommonActivatableWidgetSwitcher>(UMGWidget.FindChildWidget(n"SwitcherStage"));
        TxtPrice = Cast<UCommonTextBlock>(UMGWidget.FindChildWidget(n"TxtPrice"));
        BtnUnlock = Cast<UButton>(UMGWidget.FindChildWidget(n"BtnUnlock"));

        BtnInstall = Cast<UCommonBackBtn>(UMGWidget.FindChildWidget(n"BtnInstall"));
        BtnBack = Cast<UCommonBackBtn>(UMGWidget.FindChildWidget(n"BtnBack"));
        
        AnimUnlock = UMGWidget.GetAnimationByName(n"AnimUnlock");
        AnimReset = UMGWidget.GetAnimationByName(n"AnimReset");

        UMGWidget.bIsFocusable = false;
		RegisterUIInputActionByTag(GameplayTags::UI_Action_Escape);
    }

    UFUNCTION(BlueprintOverride)
    void OnShow()
    {
        UltimateMgr = UNeonClientSysMgr::Get().NeonUltimateSys;
        if(!IsValid(UltimateMgr))
        {
            Warning("UStrategicSkillPage::OnShow UltimateMgr is null");
        }
        UltimateMgr.UltimateSkillListUpdateEvent.AddUFunction(this, n"OnUltimateSkillListUpdate");


        EquipMgr = UNeonClientSysMgr::Get().NeonEquipmentSys;
        if(!IsValid(UltimateMgr))
        {
            Log("UStrategicSkillPage::OnShow EquipMgr is null");
            return;
        }
        SlotID = EquipMgr.UltimateSkillSlotID;
        EquipMgr.SlotEquipEvent.AddUFunction(this, n"OnSlotEquip");
        EquipMgr.SlotListEvent.AddUFunction(this, n"OnSlotListChanged");

        ShoppingCartMgr = UNeonClientSysMgr::Get().NeonShoppingCartSys;
        if(!IsValid(ShoppingCartMgr))
        {
            Log("UStrategicSkillPage::OnShow ShoppingCartMgr is null");
            return;
        }

        //先隐藏显示
        ViewUtil::SetActive(TxtTyep, false);

        InitUltimateSkillIDs();

        ListSkill.OnRefreshItemByStep.AddUFunction(this, n"OnRefreshSkillItem");
        ListInfo.OnRefreshItemByStep.AddUFunction(this, n"OnRefreshSkillInfoItem");
        if(!AllUltimateSkillIDs.IsEmpty())
        {
            ListSkill.SetItemCount(AllUltimateSkillIDs.Num());
            SetSelectedSkill(AllUltimateSkillIDs[0]);
        }

        BtnUnlock.OnPressed.AddUFunction(this, n"OnBtnUnlockPressed");
        BtnUnlock.OnReleased.AddUFunction(this, n"OnBtnUnlockReleased");
        BtnPlay.OnClicked.AddUFunction(this, n"OnBtnPlayClicked");
        BtnInstall.Button.OnClicked.AddUFunction(this, n"OnBtnInstallClicked");
        BtnBack.Button.OnClicked.AddUFunction(this, n"OnBtnBackClicked");

        ShowPageTab();
    }

    UFUNCTION(BlueprintOverride)
    void OnHide()
    {
        ListSkill.OnRefreshItemByStep.Unbind(this, n"OnRefreshSkillItem");
        ListInfo.OnRefreshItemByStep.Unbind(this, n"OnRefreshSkillInfoItem");

        UltimateMgr.UltimateSkillListUpdateEvent.Unbind(this, n"OnUltimateSkillListUpdate");

        EquipMgr.SlotEquipEvent.Unbind(this, n"OnSlotEquip");
        EquipMgr.SlotListEvent.Unbind(this, n"OnSlotListChanged");

        BtnUnlock.OnPressed.Unbind(this, n"OnBtnUnlockPressed");
        BtnUnlock.OnReleased.Unbind(this, n"OnBtnUnlockReleased");
        BtnInstall.Button.OnClicked.Unbind(this, n"OnBtnInstallClicked");
        BtnBack.Button.OnClicked.Unbind(this, n"OnBtnBackClicked");

        auto ClientSysMgr = UNeonClientSysMgr::Get();
		ClientSysMgr.UIDataObserveSys.RemoveListenerWithDataType(EUIDataEventType::eMainPlayerMoneyChanged, this);

        UltimateMgr = nullptr;
        EquipMgr = nullptr;
        ShoppingCartMgr = nullptr;
        AllUltimateSkillIDs.Empty();
        CurrentSelectedSkillID = 0;
        SlotID = 0;
    }

    private void InitUltimateSkillIDs()
    {
        //大招列表为玩家拥有的大招和商城里的大招
        //添加玩家拥有的大招ID
        AllUltimateSkillIDs.Append(UltimateMgr.GetUltimateSkillIDList());

        //添加商店的大招ID
        auto ShopDataSys = UNeonClientSysMgr::Get().ShopDataSys;
        TSet<EItemDetailType> DetailTypeArr;
        DetailTypeArr.Add(EItemDetailType::Ultimate_Skill);
        TArray<FShopItemQueryData> UltimateShopItemArr = ShopDataSys.QueryDataByItemDetailTypeInShops(DetailTypeArr);
        for(const FShopItemQueryData& ShopItem : UltimateShopItemArr)
        {
            if(ShopItem.ItemCfgID > 0 && !AllUltimateSkillIDs.Contains(ShopItem.ItemCfgID))
            {
                AllUltimateSkillIDs.Add(ShopItem.ItemCfgID);
            }
        }

        //排序
        for(int i = 0; i < AllUltimateSkillIDs.Num(); i++)
        {
            for(int j = i + 1; j < AllUltimateSkillIDs.Num(); j++)
            {
               bool bIUnlock = UltimateMgr.HasUltimateSkill(AllUltimateSkillIDs[i]);
               bool bJUnlock = UltimateMgr.HasUltimateSkill(AllUltimateSkillIDs[j]);
               if(bIUnlock == bJUnlock)
               {
                    if(AllUltimateSkillIDs[i] > AllUltimateSkillIDs[j])
                    {
                        int32 TempSkillIDs = AllUltimateSkillIDs[i];
                        AllUltimateSkillIDs[i] = AllUltimateSkillIDs[j];
                        AllUltimateSkillIDs[j] = TempSkillIDs;
                    }
               }
               else
               {
                    if(bIUnlock)
                    {
                        continue;
                    }
                    else if(bJUnlock)
                    {
                        int32 TempSkillIDs = AllUltimateSkillIDs[i];
                        AllUltimateSkillIDs[i] = AllUltimateSkillIDs[j];
                        AllUltimateSkillIDs[j] = TempSkillIDs;
                    }
               }
            }
        }
    }

    void SetSelectedSkill(int32 InSkillID)
    {
        CurrentSelectedSkillID = InSkillID;
        FNeonUltimateSkillData UltimateSkillCfg = DTConfigUtil::GetUltimateSkillCfgByID(CurrentSelectedSkillID);
        TxtName.SetText(FText::FromString(UltimateSkillCfg.UltiName));
        TxtInfo.SetText(FText::FromString(UltimateSkillCfg.UltiDesc));
        ListInfo.SetItemCount(4);
        int32 SkillPrice = ShoppingCartMgr.GetItemPriceByID(InSkillID);
        TxtPrice.SetText(FText::AsNumber(SkillPrice, FNumberFormattingOptions()));
        FSlotItemInfo SlotItemInfo = EquipMgr.GetLocalSlotItemInfoBySlotID(SlotID);
        if(SlotItemInfo.ItemID == CurrentSelectedSkillID && SlotItemInfo.SlotID == SlotID)    
        {
            SwitcherStage.SetActiveWidgetIndex(2);   //已装备大招
        }
        else
        {
            if(UltimateMgr.HasUltimateSkill(CurrentSelectedSkillID))
            {
                SwitcherStage.SetActiveWidgetIndex(1);   //拥有大招
            }
            else
            {
                SwitcherStage.SetActiveWidgetIndex(0);    //未拥有大招
            }
        }

        ListSkill.RefreshAllItems();
    }

    UFUNCTION(BlueprintOverride)
    void OnReceiveInputActionWithTag(FGameplayTag InputTag)
    {
        if (InputTag == GameplayTags::UI_Action_Escape)
		{
			ViewUtil::HideWnd(GameMainWndName::StrategicSkillPage);
		}
    }

    UFUNCTION()
    void OnBtnPlayClicked()
    {
        FNeonUltimateSkillData UltimateSkillCfg = DTConfigUtil::GetUltimateSkillCfgByID(CurrentSelectedSkillID);
        auto VideoWndData = Cast<UNeonVideoPlayerWndData>(ViewUtil::GetOrCreateWndData(GameMainWndName::NeonVideoPlayer));
        if(IsValid(VideoWndData))
        {
            FGameplayTag VideoTag = UltimateSkillCfg.VideoTag;
            VideoWndData.MediaTagName = VideoTag.GetTagName();
            ViewUtil::ShowWnd(GameMainWndName::NeonVideoPlayer);
        }
    }

    UFUNCTION()
    void OnBtnInstallClicked()
    {
        //Print("装备");
        FSlotItemInfo SlotItemInfo = EquipMgr.GetLocalSlotItemInfoBySlotID(SlotID);
        if(SlotItemInfo.ItemID != -1)
        {
            // 购物车已存在物品，先移除
            ShoppingCartMgr.RemoveItemFromCart(SlotItemInfo.ItemID, 1);

            // 卸下本地装备
            EquipMgr.UnEquipToLocalSlot(SlotID, 1);
        }

        EquipMgr.EquipToSlot(EquipMgr.UltimateSkillSlotID, CurrentSelectedSkillID);
        
    }

    UFUNCTION()
    private void OnSlotEquip()
    {
        FSlotItemInfo SlotItemInfo = EquipMgr.GetLocalSlotItemInfoBySlotID(SlotID);
        if(SlotItemInfo.ItemID == CurrentSelectedSkillID)
        {
            SwitcherStage.SetActiveWidgetIndex(2);
        }
    }

    UFUNCTION()
    void OnBtnBackClicked()
    {
        //Print("返回");
        ViewUtil::HideWnd(GameMainWndName::StrategicSkillPage);
    }

    UFUNCTION()
    void OnBtnUnlockPressed()
    {
        //Print("解锁");
        bIsUnlockHolding = true;
        
        FWidgetAnimationDynamicEvent AnimUnlockDelegate;
        AnimUnlockDelegate.BindUFunction(this, n"OnAnimUnlockFinished");
        UMGWidget.BindToAnimationFinished(AnimUnlock, AnimUnlockDelegate);
        UMGWidget.PlayAnimation(AnimUnlock);
        
    }

    UFUNCTION()
    void OnBtnUnlockReleased()
    {
        if(!bIsUnlockHolding) return;
        UMGWidget.StopAnimation(AnimUnlock);
        UMGWidget.UnbindAllFromAnimationFinished(AnimUnlock);
    }

    UFUNCTION()
    void OnRefreshSkillItem(UWidget InWidget, int32 InIndex)
    {
        UStrategicSkillListItem Item = Cast<UStrategicSkillListItem>(InWidget);
        if(!IsValid(Item)) return;
        Item.SetData(AllUltimateSkillIDs[InIndex]);
        Item.SetItemSelected(CurrentSelectedSkillID == AllUltimateSkillIDs[InIndex]);
        Item.StrategicSkillSelectEvent.AddUFunction(this, n"OnSkillItemSelected");
    }

    UFUNCTION()
    void OnRefreshSkillInfoItem(UWidget InWidget, int32 InIndex)
    {
        UStrategicSkillInfoItem Item = Cast<UStrategicSkillInfoItem>(InWidget);
        if(!IsValid(Item)) return;
        FNeonUltimateSkillData UltimateSkillCfg = DTConfigUtil::GetUltimateSkillCfgByID(CurrentSelectedSkillID);
        //根据索引设置技能对应功能介绍
        if(InIndex == 0)
        {
            Item.SetData(NeonL10N::GetCodeText("UltimateSkill_FuncDesc"), FText::FromString(UltimateSkillCfg.FuncDesc));
        }
        else if(InIndex == 1)
        {
            Item.SetData(NeonL10N::GetCodeText("UltimateSkill_Belong"), FText::FromString(UltimateSkillCfg.Belong));
        }
        else if(InIndex == 2)
        {
            Item.SetData(NeonL10N::GetCodeText("UltimateSkill_ArmorBreak"), FText::FromString(UltimateSkillCfg.ArmorBreak));
        }
        else if(InIndex == 3)
        {
            Item.SetData(NeonL10N::GetCodeText("UltimateSkill_EffectArea"), FText::FromString(UltimateSkillCfg.EffectArea));
        }
    }

    UFUNCTION()
    void OnSkillItemSelected(int32 InSkillID)
    {
        SetSelectedSkill(InSkillID);
    }

    UFUNCTION()
    void OnSlotListChanged()
    {
        //Print("SlotListChange");
        ListSkill.RefreshAllItems();
    }

    
    void ShowPageTab()
    {
        UCommonPageTabPanelWndData TabPanelWndData = Cast<UCommonPageTabPanelWndData>(ViewUtil::GetOrCreateWndData(GameMainWndName::CommonPageTabPanel));
        if (IsValid(TabPanelWndData))
        {
            TabPanelWndData.SetCurrentGroup(ECommonPageTabGroup::RoleSystem);
            TabPanelWndData.SetCurrentWndName(GameMainWndName::RolePage);
        }

        ViewUtil::ShowWnd(GameMainWndName::CommonPageTabPanel);
    }

    UFUNCTION()
    void OnAnimUnlockFinished()
    {
        UMGWidget.StopAnimation(AnimUnlock);
        UMGWidget.UnbindAllFromAnimationFinished(AnimUnlock);
        UMGWidget.PlayAnimation(AnimReset);
        //Print("解锁完成");
        //尝试购买大招
        // auto ShopMgr = UNeonClientSysMgr::Get().ShopDataSys;
        // int32 ItemGoodsID = ShopMgr.GetItemGoodsIDInShop(CurrentSelectedSkillID);
        // bool bSuccess =  ShopMgr.RequestBuyOneGoodItem(ItemGoodsID, 1, true);
        // if(!bSuccess)
        // {
        //     Warning(f"UStrategicSkillPage::OnAnimUnlockFinished Failed to buy Skill, SkillID:{CurrentSelectedSkillID}");
        // }
        // else
        // {
        //     Log(f"UStrategicSkillPage::OnAnimUnlockFinished Finished to buy Skill, SkillID:{CurrentSelectedSkillID}");
        //     SetSelectedSkill(CurrentSelectedSkillID);
        //     //购买成功，立即设置为未装备
        //     SwitcherStage.SetActiveWidgetIndex(1);
        // }


        //显示解锁界面
        ViewUtil::ShowWndBack(GameMainWndName::RolePayUnlockPopup, FOnFinishAsyncCreateAndShowGameMainWnd(this, n"OnFinishCreateSkillUnlockPopup"));


    }

    UFUNCTION()
    void OnFinishCreateSkillUnlockPopup(UWndBase ConfirmWnd)
    {
        auto Popup = Cast<URolePayUnlockPopup>(ConfirmWnd);
        if (!IsValid(Popup)) return;

        FNeonUltimateSkillData UltimateSkillCfg = DTConfigUtil::GetUltimateSkillCfgByID(CurrentSelectedSkillID);
        
        FRolePayUnlockPopupData PopupData;
        PopupData.Currency = ShoppingCartMgr.GetItemNameByID(CurrentSelectedSkillID).ToString(); // 占位
        PopupData.Value = UltimateSkillCfg.CostNum;
        PopupData.TitleText = FText::Format(NeonL10N::GetCodeText("UnLockSkillTip"), FText::FromString(UltimateSkillCfg.UltiName));
        PopupData.BtnEnterText = NeonL10N::GetCodeText("Common_Confirm");
        PopupData.BtnCancelText = NeonL10N::GetCodeText("Common_Back");

        Popup.SetData(PopupData);
        Popup.OnEnter.AddUFunction(this, n"OnConfirmUnlockSkill");
    }

    UFUNCTION()
    void OnConfirmUnlockSkill()
    {
        Log("请求解锁大招");

        UCSStrategicSkillUnlockReqObject ReqObject = NewObject(this, UCSStrategicSkillUnlockReqObject);
        ReqObject.Setskill_id(CurrentSelectedSkillID);
        ClientGameUitls::SendPbMesgToGameServer(ReqObject);
    }

    UFUNCTION()
    void OnUltimateSkillListUpdate()
    {
        ListSkill.RefreshAllItems();
        SetSelectedSkill(CurrentSelectedSkillID);
    }

}