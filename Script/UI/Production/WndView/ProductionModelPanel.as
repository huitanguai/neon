// 生产模块子面板，对应 WBP_Production_ProductionModel
class UProductionModelPanel : UWndBase
{
    private UImage ImgIcon;
    private UCommonTextBlock TxtName;
    private UCommonTextBlock TxtInfo;
    private UCommonTextBlock TxtHolding;
    private ULoopScrollBox ListRequirement;
    private UCommonBackBtn BtnTrack;
    private UImage ImgTrack;
    private UButton BtnUnlock;
    private UCommonTextBlock TxtProduction;
    private UCanvasPanel FrameBar;
    // 数量控制组件
    private UComSetQuantity ComSetQuantity;

    private UNeonProductionSubSystem ProductionSys;
    private FProductionGridItemData CurrentGridItemData;
    private int32 ProductionQuantity = 1;
    private TArray<UBackpackItemEntry> _RequirementEntryList;

    UFUNCTION(BlueprintOverride)
    void OnCreated()
    {
        ImgIcon = Cast<UImage>(UMGWidget.FindChildWidget(n"ImgIcon"));
        TxtName = Cast<UCommonTextBlock>(UMGWidget.FindChildWidget(n"TxtName"));
        TxtInfo = Cast<UCommonTextBlock>(UMGWidget.FindChildWidget(n"TxtInfo"));
        TxtHolding = Cast<UCommonTextBlock>(UMGWidget.FindChildWidget(n"TxtHolding"));
        ListRequirement = Cast<ULoopScrollBox>(UMGWidget.FindChildWidget(n"ListRequirement"));
        BtnTrack = Cast<UCommonBackBtn>(UMGWidget.FindChildWidget(n"BtnTrack"));
        ImgTrack = Cast<UImage>(UMGWidget.FindChildWidget(n"ImgTrack"));
        BtnUnlock = Cast<UButton>(UMGWidget.FindChildWidget(n"BtnUnlock"));
        TxtProduction = Cast<UCommonTextBlock>(UMGWidget.FindChildWidget(n"TxtProduction"));
        FrameBar = Cast<UCanvasPanel>(UMGWidget.FindChildWidget(n"FrameBar"));
        ComSetQuantity = Cast<UComSetQuantity>(UMGWidget.FindChildWidget(n"ComSetQuantity"));
        
        ProductionSys = UNeonClientSysMgr::Get().NeonProductionSys;
        if(ProductionSys.IsValid_())
        {
            ProductionSys.CraftItemRspSuccess.AddUFunction(this, n"_OnCraftItemRspSuccess");
        }
        ViewUtil::BindBtnClick(BtnUnlock, this, n"_OnBtnUnlockClick");
        ViewUtil::BindBtnClick(BtnTrack, this, n"_OnBtnTrackClick");
        if(ListRequirement.IsValid_())
        {
            ViewUtil::BindLoopScrollBox(ListRequirement, this, n"_OnUpdateRequirementItem");
        }
        if(ComSetQuantity.IsValid_())
        {
            // 初始化数量控件，并监听数量变化事件
            ComSetQuantity.SetQuantity(ProductionQuantity);
            ComSetQuantity.QuantityChangedEvent.AddUFunction(this, n"_OnQuantityChanged");
        }
        RegisterUIInputActionByTag(GameplayTags::UI_Action_NextTab);
        _RefreshDisplay();
    }

    UFUNCTION(BlueprintOverride)
    void OnPreDestroy()
    {
        if(ProductionSys.IsValid_())
        {
            ProductionSys.CraftItemRspSuccess.Unbind(this, n"_OnCraftItemRspSuccess");
        }
        ViewUtil::UnbindBtnClick(BtnTrack, this, n"_OnBtnTrackClick");
        ViewUtil::UnbindBtnClick(BtnUnlock, this, n"_OnBtnUnlockClick");
        if(ListRequirement.IsValid_())
        {
            ViewUtil::UnbindLoopScrollBox(ListRequirement, this, n"_OnUpdateRequirementItem");
        }
        if(ComSetQuantity.IsValid_())
        {
            ComSetQuantity.QuantityChangedEvent.Unbind(this, n"_OnQuantityChanged");
        }
        _ClearRequirementEntryList();
    }

    UFUNCTION(BlueprintOverride)
    void OnShow()
    {
        _RefreshDisplay();
    }

    UFUNCTION(BlueprintOverride)
    void OnHide()
    {

    }

    UFUNCTION(BlueprintOverride)
    void OnReceiveInputActionWithTag(FGameplayTag InputTag)
    {
        if(InputTag == GameplayTags::UI_Action_NextTab)
        {
            _OnBtnUnlockClick();
        }
    }

    void SetCurrentItem(FProductionGridItemData GridItemData)
    {
        CurrentGridItemData = GridItemData;
        ProductionQuantity = 1;
        if(ComSetQuantity.IsValid_())
        {
            ComSetQuantity.SetQuantity(ProductionQuantity);
        }
        _RefreshDisplay();
    }

    void _RefreshDisplay()
    {
        int32 ItemCfgID = CurrentGridItemData.ItemCfgID;

        if(ItemCfgID <= 0)
        {
            Hide();
            _SetProductionButtonState(false, false, false);
            return;
        }
        Show();
        FTableCfg_Item ItemCfg = DTConfigUtil::GetItemCfgByID(ItemCfgID);
        if(ItemCfg.ID > 0)
        {
            if(TxtName.IsValid_())
            {
                TxtName.SetText(ItemCfg.Name);
            }
            if(ImgIcon.IsValid_())
            {
                WidgetFunc::SetImageBrushByUIResID(ImgIcon, ItemCfg.SmallIcon, true);
                ViewUtil::SetActive(ImgIcon, true);
            }
            if(TxtInfo.IsValid_())
            {
                TxtInfo.SetText(ItemCfg.DetailedDesc);
            }
        }

        

        int32 HoldingCount = 0;
        UNeonDepotDataSubsystem DepotSys = UNeonClientSysMgr::Get().NeonDepotSys;
        if(DepotSys.IsValid_())
        {
            TArray<UItem> ItemList = DepotSys.GetDepotItemListByCfgID(ItemCfgID);
            HoldingCount = ItemList.Num();
        }
        if(TxtHolding.IsValid_())
        {
            TxtHolding.SetText(FText::FromString(String::Conv_IntToString(HoldingCount)));
        }

        _RefreshProductionButtonState();
        _RefreshTrackState();

        _RefreshRequirementEntryList();
    }

    void _ClearRequirementEntryList()
    {
        _RequirementEntryList.Empty();
    }

    // 根据当前生产数量刷新材料需求展示
    void _RefreshRequirementEntryList()
    {
        _ClearRequirementEntryList();

        if(!ListRequirement.IsValid_())
        {
            return;
        }

        int32 ItemCfgID = CurrentGridItemData.ItemCfgID;
        if(ItemCfgID > 0)
        {
            TArray<FItemPartsInfo> PartsList = DTConfigUtil::GetItemComposePartsList(ItemCfgID);
            for(auto Part : PartsList)
            {
                UBackpackItemEntry Entry = NewObject(this, UBackpackItemEntry);
                Entry.SetItemID(Part.ItemCfgID);
                // 按生产数量放大需求数量
                Entry.SetItemNum(Part.ItemNum * ProductionQuantity);
                int32 OwnedNum = ProductionSys.GetOwnedItemNum(Part.ItemCfgID);
                Entry.SetItemNumOwned(OwnedNum);
                _RequirementEntryList.Add(Entry);
            }
            ListRequirement.SetItemCount(_RequirementEntryList.Num());
        }
        else
        {
            ListRequirement.SetItemCount(0);
        }
    }

    UFUNCTION()
    void _OnUpdateRequirementItem(UWidget InItem, int32 InIndex)
    {
        UItemSlot ItemSlot = Cast<UItemSlot>(InItem);
        if(!ItemSlot.IsValid_() || !_RequirementEntryList.IsValidIndex(InIndex))
        {
            return;
        }
        ItemSlot.SetData(_RequirementEntryList[InIndex], EItemFromtype::TYPE_CRAFT_LOBBY, true);
    }

    void _SetProductionButtonState(bool bCraftUnlocked, bool bCanProduce, bool bHasBlueprint)
    {

        bool bEnable = false;
        if(bCraftUnlocked)
        {
            bEnable = bCanProduce;
        }
        else
        {
            if(bHasBlueprint)
            {
                bEnable = true;
            }
        }
        if(BtnUnlock.IsValid_())
        {
            BtnUnlock.SetIsEnabled(bEnable);
        }
        FText BtnText;
        if(bCraftUnlocked)
        {
            
            BtnText = NeonL10N::GetCodeText(bCanProduce ? "ProductionText_1" : "ProductionText_2");
        }
        else
        {
            if(bHasBlueprint)
            {
                BtnText = NeonL10N::GetCodeText("ProductionText_3");
            }
            else
            {
                BtnText = NeonL10N::GetCodeText("ProductionText_4");
            }
        }
        if(TxtProduction.IsValid_())
        {
            TxtProduction.SetText(BtnText);
        }
        ViewUtil::SetActive(FrameBar, bEnable);

    }

    void _RefreshProductionButtonState()
    {
        int32 ItemCfgID = CurrentGridItemData.ItemCfgID;
        if(ItemCfgID <= 0 || !ProductionSys.IsValid_())
        {
            _SetProductionButtonState(false, false, false);
            return;
        }
        bool bCraftUnlocked = ProductionSys.IsCraftUnlocked(ItemCfgID);
        bool bCanProduce = ProductionSys.CanProduceItem(ItemCfgID, ProductionQuantity);
        bool bHasBlueprint = ProductionSys.HasBlueprint(ItemCfgID);
        _SetProductionButtonState(bCraftUnlocked, bCanProduce, bHasBlueprint);
    }

    // 数量变更回调：更新当前生产数量、按钮状态和材料需求显示
    UFUNCTION()
    void _OnQuantityChanged(int32 NewCount, int32 OldCount)
    {
        ProductionQuantity = Math::Max(1, NewCount);
        _RefreshProductionButtonState();
        _RefreshRequirementEntryList();
    }

    // 生产物品成功后的广播回调：刷新按钮状态和已拥有数量等展示
    UFUNCTION()
    void _OnCraftItemRspSuccess()
    {
        _RefreshDisplay();
    }

    // 供 ProductionPage 在收到 CraftUnlockRsp 广播后调用，刷新解锁/制作按钮状态
    void RefreshProductionButtonState()
    {
        _RefreshProductionButtonState();
    }

    UFUNCTION()
    void _OnBtnTrackClick()
    {
        int32 ItemCfgID = CurrentGridItemData.ItemCfgID;
        if(ItemCfgID <= 0 || !ProductionSys.IsValid_())
        {
            return;
        }
        bool bTracked = ProductionSys.IsTracked(ItemCfgID);
        ProductionSys.SetTracked(ItemCfgID, !bTracked);
        _RefreshTrackState();
    }

    void _RefreshTrackState()
    {
        int32 ItemCfgID = CurrentGridItemData.ItemCfgID;
        bool bValidSys = ProductionSys.IsValid_();
        bool bTracked = bValidSys && ProductionSys.IsTracked(ItemCfgID);
        ViewUtil::SetActive(ImgTrack, bTracked);
        if(BtnTrack.IsValid_())
        {
            BtnTrack.SetName(bTracked ? NeonL10N::GetCodeText("ProductionText_5") : NeonL10N::GetCodeText("ProductionText_6"));
        }
    }

    UFUNCTION()
    void _OnBtnUnlockClick()
    {
        int32 ItemCfgID = CurrentGridItemData.ItemCfgID;
        if(ItemCfgID <= 0)
        {
            return;
        }
        bool bSuccess = ProductionSys.RequestProduceItem(ItemCfgID, ProductionQuantity);
        if(bSuccess)
        {
            _RefreshProductionButtonState();  
        }
    }
}
