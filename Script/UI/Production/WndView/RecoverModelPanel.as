// 回收模块子面板，对应 WBP_Production_RecoverModel
class URecoverModelPanel : UWndBase
{
    private UImage ImgIcon;
    private UCommonTextBlock TxtName;
    private UCommonTextBlock TxtInfo;
    private UCommonTextBlock TxtHolding;
    private UCommonBackBtn BtnRecover;
    // 获取途径列表（WBP_Production_RecoverModel 中绑定为 ULoopScrollGrid）
    private ULoopScrollGrid ListAcquisition;
    // 数量控制组件
    private UComSetQuantity ComSetQuantity;

    private UNeonProductionSubSystem ProductionSys;
    private FProductionGridItemData CurrentGridItemData;
    private int32 RecoverQuantity = 1;
    private int32 HoldingCount = 0;
    // 分解获取途径展示数据（来自 ItemDecompose.ItemDecomposeParts）
    private TArray<FProductionRewardEntry> _AcquisitionList;

    UFUNCTION(BlueprintOverride)
    void OnCreated()
    {
        ImgIcon = Cast<UImage>(UMGWidget.FindChildWidget(n"ImgIcon"));
        TxtName = Cast<UCommonTextBlock>(UMGWidget.FindChildWidget(n"TxtName"));
        TxtInfo = Cast<UCommonTextBlock>(UMGWidget.FindChildWidget(n"TxtInfo"));
        TxtHolding = Cast<UCommonTextBlock>(UMGWidget.FindChildWidget(n"TxtHolding"));
        BtnRecover = Cast<UCommonBackBtn>(UMGWidget.FindChildWidget(n"BtnRecover"));
        ListAcquisition = Cast<ULoopScrollGrid>(UMGWidget.FindChildWidget(n"ListAcquisition"));
        ComSetQuantity = Cast<UComSetQuantity>(UMGWidget.FindChildWidget(n"ComSetQuantity"));
        ProductionSys = UNeonClientSysMgr::Get().NeonProductionSys;
        ViewUtil::BindBtnClick(BtnRecover, this, n"_OnBtnRecoverClick");
        if(ListAcquisition.IsValid_())
        {
            // 绑定获取途径列表刷新回调
            ViewUtil::BindLoopScrollBox(ListAcquisition, this, n"_OnUpdateAcquisitionItem");
        }
        if(ComSetQuantity.IsValid_())
        {
            // 初始化数量控件，并监听数量变化事件
            ComSetQuantity.SetQuantity(RecoverQuantity);
            ComSetQuantity.QuantityChangedEvent.AddUFunction(this, n"_OnQuantityChanged");
        }
        RegisterUIInputActionByTag(GameplayTags::UI_Action_BatchSale);
        _RefreshDisplay();
    }

    UFUNCTION(BlueprintOverride)
    void OnPreDestroy()
    {
        ViewUtil::UnbindBtnClick(BtnRecover, this, n"_OnBtnRecoverClick");
        if(ListAcquisition.IsValid_())
        {
            ViewUtil::UnbindLoopScrollBox(ListAcquisition, this, n"_OnUpdateAcquisitionItem");
        }
        if(ComSetQuantity.IsValid_())
        {
            ComSetQuantity.QuantityChangedEvent.Unbind(this, n"_OnQuantityChanged");
        }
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
        if(InputTag == GameplayTags::UI_Action_BatchSale)
        {
            _OnBtnRecoverClick();
        }
    }

    void SetCurrentItem(FProductionGridItemData GridItemData)
    {
        CurrentGridItemData = GridItemData;
        RecoverQuantity = 1;
        _RefreshDisplay();
    }

    void _RefreshDisplay()
    {
        int64 ItemUUID = CurrentGridItemData.ItemUUID;

        if(ItemUUID <= 0)
        {
            HoldingCount = 0;
            _AcquisitionList.Empty();
            Hide();
            return;
        }
        Show();
        FTableCfg_Item ItemCfg = DTConfigUtil::GetItemCfgByID(CurrentGridItemData.ItemCfgID);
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
                // 展示与生产面板一致的物品详述
                TxtInfo.SetText(ItemCfg.DetailedDesc);
            }
        }
        HoldingCount = CurrentGridItemData.HoldingCount;
        if(TxtHolding.IsValid_())
        {
            TxtHolding.SetText(FText::FromString(String::Conv_IntToString(HoldingCount)));
        }

        if(ComSetQuantity.IsValid_())
        {
            // 回收数量上限受当前拥有数量限制
            int32 MaxQuantity = Math::Max(1, HoldingCount);
            ComSetQuantity.SetQuantityRange(1, MaxQuantity);
            int32 NewQuantity = Math::Clamp(RecoverQuantity, 1, MaxQuantity);
            RecoverQuantity = NewQuantity;
            ComSetQuantity.SetQuantity(RecoverQuantity);
        }

        if(BtnRecover.IsValid_())
        {
            BtnRecover.SetBtnIsEnabled(HoldingCount > 0);
        }

        if(ListAcquisition.IsValid_())
        {
            _RefreshAcquisitionList();
        }
    }

    // 根据 ItemDecompose 配置和当前 RecoverQuantity 刷新获取途径列表
    void _RefreshAcquisitionList()
    {
        _AcquisitionList.Empty();

        if(!ListAcquisition.IsValid_())
        {
            return;
        }

        int32 ItemCfgID = CurrentGridItemData.ItemCfgID;
        if(ItemCfgID > 0)
        {
            // 在 ItemDecompose 表中找到对应 ItemID 的分解配置
            TArray<FTableCfg_ItemDecompose> AllDecompose = DTConfigUtil::GetAllItemDecomposeCfg();
            for(auto Cfg : AllDecompose)
            {
                if(Cfg.ItemID != ItemCfgID)
                {
                    continue;
                }

                // ItemDecomposeParts 中为分解后获得的道具及数量
                for(auto Part : Cfg.ItemDecomposeParts)
                {
                    FProductionRewardEntry Entry;
                    Entry.ItemCfgID = Part.ItemCfgID;
                    // 实际展示数量 = 配置数量 * 当前回收数量
                    Entry.Count = Part.ItemNum * RecoverQuantity;
                    _AcquisitionList.Add(Entry);
                }
                break;
            }
        }

        ListAcquisition.SetItemCount(_AcquisitionList.Num());
    }

    // ListAcquisition 条目刷新：使用 UItemSlot 展示 FProductionRewardEntry
    UFUNCTION()
    void _OnUpdateAcquisitionItem(UWidget InItem, int32 InIndex)
    {
        UItemSlot ItemSlot = Cast<UItemSlot>(InItem);
        if(!ItemSlot.IsValid_() || !_AcquisitionList.IsValidIndex(InIndex))
        {
            return;
        }
        FProductionRewardEntry Entry = _AcquisitionList[InIndex];
        if(Entry.ItemCfgID <= 0 || Entry.Count <= 0)
        {
            return;
        }
        UBackpackItemEntry EntryObj = NewObject(this, UBackpackItemEntry);
        if(!EntryObj.IsValid_())
        {
            return;
        }
        EntryObj.SetItemID(Entry.ItemCfgID);
        EntryObj.SetItemNum(Entry.Count);
        ItemSlot.SetData(EntryObj, EItemFromtype::TYPE_OTHER, true);
    }

    UFUNCTION()
    void _OnBtnRecoverClick()
    {
        int64 ItemUUID = CurrentGridItemData.ItemUUID;
        if(ItemUUID <= 0 || !ProductionSys.IsValid_())
        {
            return;
        }
        // 发送回收请求，等待子系统回包广播后刷新界面
        bool bSuccess = ProductionSys.RequestRecoverItem(ItemUUID, RecoverQuantity);
        if(!bSuccess)
        {
            return;
        }
    }

    // 数量变更回调：更新当前回收数量（上限由数量控件约束）
    UFUNCTION()
    void _OnQuantityChanged(int32 NewCount, int32 OldCount)
    {
        // 上限由当前持有数量控制
        int32 MaxQuantity = Math::Max(1, HoldingCount);
        RecoverQuantity = Math::Clamp(NewCount, 1, MaxQuantity);
        // 若用户输入被上限截断，同步回写到数量组件
        if(ComSetQuantity.IsValid_())
        {
            ComSetQuantity.SetQuantity(RecoverQuantity);
        }
        // 数量改变时，按最新数量刷新获取途径展示
        if(ListAcquisition.IsValid_())
        {
            _RefreshAcquisitionList();
        }
    }

    UFUNCTION()
    void RefreshDisplay()
    {
        _RefreshDisplay();
    }
}
