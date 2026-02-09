// 枪械主窗口
class UWeaponPage : UWndBase
{
    // 窗口数据（负责组装页面所需的数据）
    private UWeaponWndData WeaponWndData;
    // UI组件
    private ULoopAutoSizeScrollBox ListTypeTab;      // 左侧分类页签（自动大小滚动列表）
    private ULoopScrollBox ListWeapon;         // 右侧枪械列表
    private ULoopScrollGrid ListWeaponGrid;    // 武器网格列表
    private UCommonBackBtn BtnBack;
    private UCanvasPanel FrameWeaponGrid;
    
    // 武器详情显示组件
    private UImage ImgIcon;                    // 武器图标
    private UWeaponsTypeTagItem WeaponsTypeTagItem; // 武器类型标签
    private ULoopAutoSizeScrollBox ListFeature; // 武器的具体属性数据列表
    private UButton BtnListOn;                 // 控制ListFeature显示与隐藏
    private UCommonBackBtn BtnRepair;          // 维修按钮
    private UCommonBackBtn BtnRepairAll;       // 全部维修按钮
    private UWidgetSwitcher SwitcherStage;    // 0=未解锁, 1=已解锁未装备, 2=已装备
    private UCommonTextBlock TxtPrice;         // 解锁所需价钱
    private UButton BtnUnlock;                 // 解锁按钮（长按2s触发）
    private UProgressBar BarUnlock;           // BtnUnlock长按进度
    private UCommonBackBtn BtnInstall;       // 装备按钮
    private UCommonTextBlock TxtName;          // 武器名称
    private UButton BtnVideo;                 // 视频播放按钮
    private UNeon3DModelShow Neon3DModelShow; // 3D模型展示控件
    
    // 长按解锁相关
    private FTimerHandle UnlockHoldTimerHandle;
    private FTimerHandle UnlockProgressTimerHandle;
    private const float32 UnlockHoldTime = 2.0f;
    private const float32 UnlockProgressUpdateInterval = 0.05f;
    private bool bIsUnlockHolding = false;
    
    // 缓存的子系统引用
    private UNeonWeaponDataSubsystem WeaponDataSys;
    private UNeonEquipmentSubsystem EquipmentSys;
    private UNeonShoppingCartSubsystem ShoppingCartSys;
    private UShopDataSystem ShopDataSys;

    // 辅助函数：获取武器名称
    private FText GetWeaponName(FWeaponData WeaponData)
    {
        if(WeaponData.ItemData.IsValid_())
        {
            return WeaponData.ItemData.GetItemName();
        }
        else if(WeaponData.WeaponCfgID > 0)
        {
            FTableCfg_Item ItemCfg = DTConfigUtil::GetItemCfgByID(WeaponData.WeaponCfgID);
            if(ItemCfg.ID > 0)
            {
                return ItemCfg.Name;
            }
        }
        return FText();
    }

    // 辅助函数：获取武器图标
    private FName GetWeaponIconUIResID(FWeaponData WeaponData)
    {
        if(WeaponData.ItemData.IsValid_())
        {
            return WeaponData.ItemData.GetItemSmallIcon();
        }
        else if(WeaponData.WeaponCfgID > 0)
        {
            FTableCfg_Item ItemCfg = DTConfigUtil::GetItemCfgByID(WeaponData.WeaponCfgID);
            if(ItemCfg.ID > 0)
            {
                return ItemCfg.SmallIcon;
            }
        }
        return FName();
    }

    // 辅助函数：清理进度定时器
    private void ClearProgressTimer()
    {
        if(System::IsTimerActiveHandle(UnlockProgressTimerHandle))
        {
            System::ClearAndInvalidateTimerHandle(UnlockProgressTimerHandle);
        }
    }
    
    // 当前选中的武器配置ID（从窗口数据中同步，避免直接依赖子系统）

    UFUNCTION(BlueprintOverride)
    private void OnCreated()
    {
        // 绑定UI组件
        ListTypeTab = Cast<ULoopAutoSizeScrollBox>(UMGWidget.FindChildWidget(n"ListTypeTab"));
        ListWeapon = Cast<ULoopScrollBox>(UMGWidget.FindChildWidget(n"ListWeapon"));
        ListWeaponGrid = Cast<ULoopScrollGrid>(UMGWidget.FindChildWidget(n"ListWeaponGrid"));
        BtnBack = Cast<UCommonBackBtn>(UMGWidget.FindChildWidget(n"BtnBack"));
        FrameWeaponGrid = Cast<UCanvasPanel>(UMGWidget.FindChildWidget(n"FrameWeaponGrid"));
        
        // 绑定武器详情显示组件
        ImgIcon = Cast<UImage>(UMGWidget.FindChildWidget(n"ImgIcon"));
        WeaponsTypeTagItem = Cast<UWeaponsTypeTagItem>(UMGWidget.FindChildWidget(n"WBP_Weapons_TypeTag_Item"));
        ListFeature = Cast<ULoopAutoSizeScrollBox>(UMGWidget.FindChildWidget(n"ListFeature"));
        BtnListOn = Cast<UButton>(UMGWidget.FindChildWidget(n"BtnListOn"));
        BtnRepair = Cast<UCommonBackBtn>(UMGWidget.FindChildWidget(n"BtnRepair"));
        BtnRepairAll = Cast<UCommonBackBtn>(UMGWidget.FindChildWidget(n"BtnRepairAll"));
        SwitcherStage = Cast<UWidgetSwitcher>(UMGWidget.FindChildWidget(n"SwitcherStage"));
        TxtPrice = Cast<UCommonTextBlock>(UMGWidget.FindChildWidget(n"TxtPrice"));
        BtnUnlock = Cast<UButton>(UMGWidget.FindChildWidget(n"BtnUnlock"));
        BarUnlock = Cast<UProgressBar>(UMGWidget.FindChildWidget(n"BarUnlock"));
        BtnInstall = Cast<UCommonBackBtn>(UMGWidget.FindChildWidget(n"BtnInstall"));
        TxtName = Cast<UCommonTextBlock>(UMGWidget.FindChildWidget(n"TxtName"));
        BtnVideo = Cast<UButton>(UMGWidget.FindChildWidget(n"BtnVidio"));
        Neon3DModelShow = Cast<UNeon3DModelShow>(UMGWidget.FindChildWidget(n"Neon3DModelShow"));
        
		RegisterUIInputActionByTag(GameplayTags::UI_Action_Escape);
        RegisterUIInputActionByTag(GameplayTags::UI_Action_BatchSale);
    }

    UFUNCTION(BlueprintOverride)
    private void OnShow()
    {
        InitWndData();
        InitSubsystemRefs();
        
        RegisterEvent();
        InitData();
        InitUI();
    }

    UFUNCTION(BlueprintOverride)
    void OnHide()
    {
        UnRegisterEvent();
        ClearData();
    }

    // 初始化 WeaponWndData
    void InitWndData()
    {
        if(WeaponWndData.IsValid_())
        {
            return;
        }
        
        auto BaseWndData = ViewUtil::GetOrCreateWndData(GameMainWndName::WeaponPage);
        WeaponWndData = Cast<UWeaponWndData>(BaseWndData);
        if(!WeaponWndData.IsValid_())
        {
            Warning("UWeaponPage::InitWndData WeaponWndData is invalid");
        }
    }
    
    // 初始化子系统引用
    void InitSubsystemRefs()
    {
        WeaponDataSys = UNeonClientSysMgr::Get().NeonWeaponDataSys;
        EquipmentSys = UNeonClientSysMgr::Get().NeonEquipmentSys;
        ShoppingCartSys = UNeonClientSysMgr::Get().NeonShoppingCartSys;
        ShopDataSys = UNeonClientSysMgr::Get().ShopDataSys;
    }

    UFUNCTION(BlueprintOverride)
    private void OnReceiveInputActionWithTag(FGameplayTag InputTag)
	{
		if (InputTag == GameplayTags::UI_Action_Escape)
		{
            OnBtnBackClick();
		}
		else if (InputTag == GameplayTags::UI_Action_BatchSale)
		{
			OnBtnInstallClick();
		}
	}

    // 注册事件
    void RegisterEvent()
    {
        ViewUtil::BindBtnClick(BtnBack, this, n"OnBtnBackClick");
        ViewUtil::BindLoopScrollBox(ListTypeTab, this, n"UpdateTypeTabItem");
        ViewUtil::BindLoopScrollBox(ListWeapon, this, n"UpdateWeaponListItem");
        ViewUtil::BindLoopScrollBox(ListWeaponGrid, this, n"UpdateWeaponGridItem");
        ViewUtil::BindLoopScrollBox(ListFeature, this, n"UpdateFeatureListItem");
        ViewUtil::BindBtnClick(BtnListOn, this, n"OnBtnListOnClick");
        ViewUtil::BindBtnClick(BtnRepair, this, n"OnBtnRepairClick");
        ViewUtil::BindBtnClick(BtnRepairAll, this, n"OnBtnRepairAllClick");
        if(BtnUnlock.IsValid_())
        {
            BtnUnlock.OnPressed.AddUFunction(this, n"OnBtnUnlockPressed");
            BtnUnlock.OnReleased.AddUFunction(this, n"OnBtnUnlockReleased");
        }
        ViewUtil::BindBtnClick(BtnInstall, this, n"OnBtnInstallClick");
        ViewUtil::BindBtnClick(BtnVideo, this, n"OnBtnVideoClick");
        
        if(WeaponDataSys.IsValid_())
        {
            WeaponDataSys.WeaponDataChangedEvent.AddUFunction(this, n"OnWeaponDataChanged");
        }
        
        if(EquipmentSys.IsValid_())
        {
            EquipmentSys.SlotEquipEvent.AddUFunction(this, n"OnSlotEquipEvent");
        }
    }

    // 取消注册事件
    void UnRegisterEvent()
    {
        ViewUtil::UnbindBtnClick(BtnBack, this, n"OnBtnBackClick");
        ViewUtil::UnbindLoopScrollBox(ListTypeTab, this, n"UpdateTypeTabItem");
        ViewUtil::UnbindLoopScrollBox(ListWeapon, this, n"UpdateWeaponListItem");
        ViewUtil::UnbindLoopScrollBox(ListWeaponGrid, this, n"UpdateWeaponGridItem");
        ViewUtil::UnbindLoopScrollBox(ListFeature, this, n"UpdateFeatureListItem");
        ViewUtil::UnbindBtnClick(BtnListOn, this, n"OnBtnListOnClick");
        ViewUtil::UnbindBtnClick(BtnRepair, this, n"OnBtnRepairClick");
        ViewUtil::UnbindBtnClick(BtnRepairAll, this, n"OnBtnRepairAllClick");
        if(BtnUnlock.IsValid_())
        {
            BtnUnlock.OnPressed.Unbind(this, n"OnBtnUnlockPressed");
            BtnUnlock.OnReleased.Unbind(this, n"OnBtnUnlockReleased");
        }
        ViewUtil::UnbindBtnClick(BtnInstall, this, n"OnBtnInstallClick");
        ViewUtil::UnbindBtnClick(BtnVideo, this, n"OnBtnVideoClick");
        if(WeaponDataSys.IsValid_())
        {
            WeaponDataSys.WeaponDataChangedEvent.UnbindObject(this);
        }
        if(EquipmentSys.IsValid_())
        {
            EquipmentSys.SlotEquipEvent.UnbindObject(this);
        }
        
        ClearUnlockTimers();
    }

    // 初始化数据
    void InitData()
    {
        if(!WeaponWndData.IsValid_())
        {
            return;
        }
        WeaponWndData.InitData();
        WeaponWndData.RefreshWeaponList();
    }

    // 初始化UI
    void InitUI()
    {
        CreateTabList();
        UpdateWeaponList();
    }

    // 清理数据
    void ClearData()
    {
         WeaponWndData.ClearData();
        // 清理分类页签
        if(ListTypeTab.IsValid_())
        {
            ListTypeTab.SetItemCount(0);
        }
        
        // 清理列表
        if(ListWeapon.IsValid_())
        {
            ListWeapon.SetItemCount(0);
        }
        
        // 清理网格列表
        if(ListWeaponGrid.IsValid_())
        {
            ListWeaponGrid.SetItemCount(0);
        }
    }

    // 创建分类页签列表
    void CreateTabList()
    {
        if(!ListTypeTab.IsValid_())
            return;
        
        // 设置分类数量，由 ListTypeTab 的刷新委托创建具体的 UI
        ListTypeTab.SetItemCount(WeaponWndData.GetWeaponPageTabDataCount());
    }

    // 更新武器列表UI
    void UpdateWeaponList()
    {
        WeaponWndData.RefreshWeaponList();
        if(ListWeapon.IsValid_())
        {
            int32 ItemCount = WeaponWndData.GetWeaponListCount();
            ListWeapon.SetItemCount(ItemCount);
        }
        
        // 网格列表初始为空，只有选中武器后才显示实例
        if(ListWeaponGrid.IsValid_())
        {
            ListWeaponGrid.SetItemCount(0);
        }

        //临时控制处理隐藏维修模块
        if(WeaponDataSys.IsValid_())
        {
            if(!WeaponDataSys.GetDebugShowWeaponRepair())
            {
                BtnRepair.SetVisibility(ESlateVisibility::Collapsed);
                BtnRepairAll.SetVisibility(ESlateVisibility::Collapsed);
                FrameWeaponGrid.SetVisibility(ESlateVisibility::Collapsed);
            }
            else
            {
                BtnRepair.SetVisibility(ESlateVisibility::SelfHitTestInvisible);
                BtnRepairAll.SetVisibility(ESlateVisibility::SelfHitTestInvisible);
                FrameWeaponGrid.SetVisibility(ESlateVisibility::SelfHitTestInvisible);
            }
        }
        // 自动选中第一把武器（包括未解锁的）
        AutoSelectFirstWeapon();
    }

    // 更新列表项
    UFUNCTION()
    void UpdateWeaponListItem(UWidget InItem, int32 InIndex)
    {
        auto WeaponListItem = Cast<UWeaponListItem>(InItem);
        if(WeaponListItem.IsValid_())
        {
            auto WeaponData = WeaponWndData.GetWeaponDataByIndex(InIndex);
            WeaponListItem.SetItemIndex(InIndex);
            WeaponListItem.SetData(WeaponData);
            WeaponListItem.SetSelectState(WeaponWndData.IsSelectWeaponIndex(InIndex));
            WeaponListItem.OnItemSelectEvent.UnbindObject(this);
            WeaponListItem.OnItemSelectEvent.AddUFunction(this, n"OnWeaponItemSelect");
        }
    }

    // 更新网格列表项（显示选中武器的所有实例）
    UFUNCTION()
    void UpdateWeaponGridItem(UWidget InItem, int32 InIndex)
    {
        auto WeaponGridItem = Cast<UWeaponGridItem>(InItem);
        if(WeaponGridItem.IsValid_())
        {
            auto WeaponInstance = WeaponWndData.GetWeaponInstanceByIndex(InIndex);
            
            // 构建 FWeaponData
            FWeaponData WeaponData;
            if(WeaponInstance.IsValid_())
            {
                WeaponData.ItemData = WeaponInstance;
                WeaponData.WeaponCfgID = WeaponInstance.GetItemCfgId();
                
                // 从配置表获取最大耐久度
                FTableCfg_Item WeaponCfg = DTConfigUtil::GetItemCfgByID(WeaponData.WeaponCfgID);
                WeaponData.MaxDurability = WeaponCfg.MaxDurability;
            }
            else
            {
                WeaponData.WeaponCfgID = 0;
                WeaponData.ItemData = nullptr;
            }
            
            WeaponGridItem.SetItemIndex(InIndex);
            WeaponGridItem.SetData(WeaponData);
            WeaponGridItem.SetSelectState(WeaponWndData.IsSelectWeaponGridIndex(InIndex));
            WeaponGridItem.OnItemSelectEvent.UnbindObject(this);
            WeaponGridItem.OnItemSelectEvent.AddUFunction(this, n"OnWeaponGridItemSelect");
        }
    }

    // 更新属性列表项
    UFUNCTION()
    void UpdateFeatureListItem(UWidget InItem, int32 InIndex)
    {
        auto FeatureItem = Cast<UWeaponFeatureListItem>(InItem);
        if(FeatureItem.IsValid_())
        {
            auto FeatureData = WeaponWndData.GetWeaponFeatureDataByIndex(InIndex);
            
            FeatureItem.SetData(
                FeatureData.Title,
                FeatureData.Value,
                FeatureData.bShowProgressBar,
                FeatureData.ProgressPercent
            );
        }
    }

    // 刷新分类页签 Item
    UFUNCTION()
    void UpdateTypeTabItem(UWidget Item, int32 InIndex)
    {
        auto TabItem = Cast<UNeonTabItemLv1>(Item);
        if(!TabItem.IsValid_())
            return;
        
        // 设置数据与点击事件
        auto TabData = WeaponWndData.GetWeaponPageTabDataByIndex(InIndex);
        TabItem.SetData(FNeonTabItemCfgData(TabData.TabIcon, InIndex));
        TabItem.SetSelectState(WeaponWndData.IsSelectTabIndex(InIndex));
        TabItem.OnClickAtTabItem.UnbindObject(this);
        TabItem.OnClickAtTabItem.AddUFunction(this, n"OnClickedTabItemHandle");
    }

    // 显示武器详情
    void ShowWeaponDetail(int32 ListIndex = 0)
    {           
        WeaponWndData.SetSelectWeaponIndex(ListIndex);
        
        // 更新网格列表，显示选中武器的所有实例（未解锁时为空）
        if(ListWeaponGrid.IsValid_())
        {
            ListWeaponGrid.SetItemCount(WeaponWndData.GetWeaponInstanceCount());
        }
        
        UpdateWeaponGridDetail(0);
    }

    void UpdateWeaponGridDetail(int32 GridIndex)
    {
        WeaponWndData.SetSelectWeaponGridIndex(GridIndex);
        auto WeaponData = WeaponWndData.GetWeaponDataByIndex(WeaponWndData.GetSelectWeaponIndex());
        WeaponData.ItemData = WeaponWndData.GetWeaponInstanceByIndex(GridIndex);
        UpdateWeaponDetailDisplay(WeaponData);
    }

    // 自动选中第一把武器（包括未解锁的）
    void AutoSelectFirstWeapon()
    {
        ShowWeaponDetail();
    }

    // 事件处理：分类页签点击
    UFUNCTION()
    void OnClickedTabItemHandle(UNeonTabItemLv1 Item, int32 Index)
    {
        WeaponWndData.SetSelectTabIndex(Index);

        if(!ListTypeTab.IsValid_() || !WeaponWndData.IsValid_())
        {
            return;
        }
        ListTypeTab.RefreshAllItems();

        UpdateWeaponList();
    }

    // 事件处理：武器项选中
    UFUNCTION()
    void OnWeaponItemSelect(int32 ListIndex)
    {     
        ShowWeaponDetail(ListIndex);
        if(ListWeapon.IsValid_())
        {
            ListWeapon.RefreshAllItems();
        }
    }

    // 事件处理：武器网格项选中
    UFUNCTION()
    void OnWeaponGridItemSelect(int32 GridIndex)
    {
        UpdateWeaponGridDetail(GridIndex);
        if(ListWeaponGrid.IsValid_())
        {
            ListWeaponGrid.RefreshAllItems();
        }
    }

    // 事件处理：返回按钮点击
    UFUNCTION()
    void OnBtnBackClick()
    {
        Hide();
        ViewUtil::ShowWnd(GameMainWndName::GameStartLobby);
    }
    
    // 事件处理：武器数据变更
    UFUNCTION()
    void OnWeaponDataChanged()
    {
        UpdateWeaponList();
    }
    
    // 事件处理：装备成功（服务器确认装备后触发）
    UFUNCTION()
    void OnSlotEquipEvent()
    {
        WeaponWndData.RefreshWeaponList();
        
        // 更新UI列表显示
        if(ListWeapon.IsValid_())
        {
            ListWeapon.RefreshAllItems();
        }
    }
    
    // 更新武器属性列表
    void UpdateWeaponFeatureList(FWeaponData WeaponData)
    {
        // 让窗口数据负责组装武器属性列表
        WeaponWndData.RefreshWeaponFeatureList(WeaponData);
        
        // 更新列表项数量
        if(ListFeature.IsValid_())
        {
            ListFeature.SetItemCount(WeaponWndData.GetWeaponFeatureListCount());
        }
    }
    
    // 更新武器详情显示
    void UpdateWeaponDetailDisplay(FWeaponData WeaponData)
    {
        // 更新武器图标
        if(ImgIcon.IsValid_())
        {
            auto UIResID = GetWeaponIconUIResID(WeaponData);
            if(!UIResID.IsNone())
            {
                WidgetFunc::SetImageBrushByUIResID(ImgIcon, UIResID, true);
            }
        }

        if(TxtName.IsValid_())
        {
            TxtName.SetText(GetWeaponName(WeaponData));
        }
        
        // 更新武器类型
        if(WeaponsTypeTagItem.IsValid_())
        {
            auto WeaponTypeText = WeaponWndData.GetWeaponPageTabNameByWeaponCfgID(WeaponData.WeaponCfgID);
            WeaponsTypeTagItem.SetWeaponType(WeaponTypeText);
        }
        
        // 更新SwitcherStage状态：0=未解锁, 1=已解锁未装备, 2=已装备
        if(SwitcherStage.IsValid_())
        {
            int32 StageIndex = 0;
            if(WeaponData.ItemData.IsValid_())
            {
                // 直接从WeaponData获取装备状态
                StageIndex = WeaponData.ItemData.GetIsEquipped() ? 2 : 1;
            }
            else
            {
                // 未解锁
                StageIndex = 0;
            }
            SwitcherStage.SetActiveWidgetIndex(StageIndex);
        }
        
        // 更新解锁价格（仅未解锁时显示）
        if(TxtPrice.IsValid_())
        {
            auto PriceText = FText();
            if(!WeaponData.ItemData.IsValid_() && WeaponData.WeaponCfgID > 0)
            {
                if(ShoppingCartSys.IsValid_())
                {
                    int32 Price = ShoppingCartSys.GetItemPriceByID(WeaponData.WeaponCfgID);
                    PriceText = FText::FromString(String::Conv_IntToString(Price));
                }
                else
                {
                    PriceText = FText::FromString("0");
                }
            }
            else
            {
                PriceText = FText::FromString("");
            }
            TxtPrice.SetText(PriceText);
        }
        // 更新ListFeature（武器的具体属性数据列表）
        UpdateWeaponFeatureList(WeaponData);
        
        // 更新解锁按钮和进度条显示状态
        ViewUtil::SetActive(BarUnlock, !WeaponData.ItemData.IsValid_(), true);
        if(BarUnlock.IsValid_() && !WeaponData.ItemData.IsValid_())
        {
            BarUnlock.SetPercent(0.0f);
        }
        
        // 更新装备按钮显示状态（仅已解锁未装备时显示）
        if(BtnInstall.IsValid_())
        {
            auto bShowInstall = WeaponData.ItemData.IsValid_() && !WeaponData.ItemData.GetIsEquipped();
            ViewUtil::SetActive(BtnInstall.Button, bShowInstall, true);
        }
        auto bShowRepair = WeaponData.ItemData.IsValid_();
        if(WeaponDataSys.IsValid_())
        {
            bShowRepair = bShowRepair && WeaponDataSys.GetDebugShowWeaponRepair();
        }
        ViewUtil::SetActive(BtnRepair, bShowRepair, true);
        
    }
    
    // 事件处理：BtnListOn点击（控制ListFeature显示与隐藏）
    UFUNCTION()
    void OnBtnListOnClick()
    {
        auto bIsVisible = ListFeature.GetVisibility() == ESlateVisibility::Visible;
        ViewUtil::SetActive(ListFeature, !bIsVisible, true);
    }
    
    // 事件处理：BtnRepair点击（维修按钮）
	UFUNCTION()
	void OnBtnRepairClick()
	{
        if(WeaponDataSys.IsValid_())
        {
            TArray<int32> Positions;
            Positions.Add(WeaponWndData.GetCurrentSelectedWeaponPos());
            WeaponDataSys.RequestRepairItem(Positions);
        }
	}
    
    // 事件处理：BtnRepairAll点击（全部维修按钮）
    UFUNCTION()
    void OnBtnRepairAllClick()
    {
        if(WeaponDataSys.IsValid_())
        {
            WeaponDataSys.RequestRepairItem(WeaponWndData.GetWeaponInstancePositions());
        }
    }
    
    // 事件处理：BtnUnlock按下（开始长按）
    UFUNCTION()
    void OnBtnUnlockPressed()
    {
        if(WeaponWndData.SelectedWeaponCfgID > 0)
        {
            bIsUnlockHolding = true;
            // 启动定时器，2秒后触发解锁
            UnlockHoldTimerHandle = System::SetTimerByName(this, n"OnUnlockHoldComplete", UnlockHoldTime, false);
            
            // 开始更新进度条
            if(BarUnlock.IsValid_())
            {
                // 使用定时器更新进度条
                UnlockProgressTimerHandle = System::SetTimerByName(this, n"UpdateUnlockProgress", UnlockProgressUpdateInterval, true);
            }
        }
    }
    
    // 清理长按解锁定时器
    private void ClearUnlockTimers()
    {
        if(System::IsTimerActiveHandle(UnlockHoldTimerHandle))
        {
            System::ClearAndInvalidateTimerHandle(UnlockHoldTimerHandle);
        }
        if(System::IsTimerActiveHandle(UnlockProgressTimerHandle))
        {
            System::ClearAndInvalidateTimerHandle(UnlockProgressTimerHandle);
        }
        
        if(BarUnlock.IsValid_())
        {
            BarUnlock.SetPercent(0.0f);
        }
    }

    // 事件处理：BtnUnlock释放（取消长按）
    UFUNCTION()
    void OnBtnUnlockReleased()
    {
        if(bIsUnlockHolding)
        {
            bIsUnlockHolding = false;
            ClearUnlockTimers();
        }
    }
    
    // 长按完成，触发解锁请求
    UFUNCTION()
    void OnUnlockHoldComplete()
    {
        bIsUnlockHolding = false;
        
        ClearUnlockTimers();
        
        // 检查武器配置ID是否有效
        if(WeaponWndData.SelectedWeaponCfgID <= 0)
        {
            return;
        }
        
        if(!ShopDataSys.IsValid_())
        {
            Warning("UWeaponPage OnUnlockHoldComplete: ShopDataSys is invalid");
            return;
        }
        
        auto ShopDataList = ShopDataSys.QueryDataByItemCfgIDInAllShops(WeaponWndData.SelectedWeaponCfgID, true);
        if(ShopDataList.Num() == 0)
        {
            return;
        }
        
        // 使用第一个找到的商店数据
        auto ShopData = ShopDataList[0];
        
        // 检查是否可以购买（数量为1）
        if(ShopData.MaxCanBuyCount <= 0)
        {
            return;
        }
        
        // 调用购买接口（模仿 BuyFromShop.as 的 _OnClickAtBuyBtn）
        auto bSuccess = ShopDataSys.RequestBuyOneGoodItem(ShopData.GoodsCfgID, 1, true);
        if(!bSuccess)
        {
            Warning(f"UWeaponPage OnUnlockHoldComplete: Failed to buy weapon, WeaponCfgID:{WeaponWndData.SelectedWeaponCfgID}");
        }
    }
    
    // 更新解锁进度条
    UFUNCTION()
    void UpdateUnlockProgress()
    {
        if(!bIsUnlockHolding || !BarUnlock.IsValid_())
        {
            ClearProgressTimer();
            return;
        }

        auto CurrentPercent = BarUnlock.GetPercent();
        auto Increment = UnlockProgressUpdateInterval / UnlockHoldTime;
        CurrentPercent += Increment;

        if(CurrentPercent >= 1.0f)
        {
            CurrentPercent = 1.0f;
            ClearProgressTimer();
        }

        BarUnlock.SetPercent(CurrentPercent);
    }
    
    // 事件处理：BtnInstall点击（装备按钮）
    UFUNCTION()
    void OnBtnInstallClick()
    {
        if(!EquipmentSys.IsValid_())
        {
            return;
        }
        int32 SlotID = EquipmentSys.GetSlotIDByItemID(WeaponWndData.SelectedWeaponCfgID);
        if(SlotID <= 0)
        {
            return;
        }
        
        auto NewSlotItemInfo = EquipmentSys.GetAllSlotItemInfoBySlotID(SlotID);
        if(NewSlotItemInfo.ItemID != WeaponWndData.SelectedWeaponCfgID)
        {
            EquipmentSys.EquipToSlot(SlotID, WeaponWndData.SelectedWeaponCfgID, 1);
        }
    }
    
    // 事件处理：BtnVideo点击（打开视频播放窗口）
    UFUNCTION()
    void OnBtnVideoClick()
    {
        auto VideoWndData = Cast<UNeonVideoPlayerWndData>(ViewUtil::GetOrCreateWndData(GameMainWndName::NeonVideoPlayer));
        if(!VideoWndData.IsValid_())
        {
            return;
        }

        if(WeaponWndData.SelectedWeaponCfgID <= 0)
        {
            return;
        }

        auto WeaponCfgData = DTConfigUtil::GetWeaponCfgByID(WeaponWndData.SelectedWeaponCfgID);
        if(!WeaponCfgData.VideoTag.IsValid())
        {
            return;
        }

        FName VideoTagName = WeaponCfgData.VideoTag.GetTagName();
        if(VideoTagName == NAME_None)
        {
            return;
        }

        // 设置视频标签并打开视频播放窗口
        VideoWndData.MediaTagName = VideoTagName;
        ViewUtil::ShowWnd(GameMainWndName::NeonVideoPlayer);
    }
    
    // 鼠标按下事件
    UFUNCTION(BlueprintOverride)
    FEventReply OnMouseBtnDown(FGeometry InGeometry, FPointerEvent InMouseEvent)
    {
        if (InMouseEvent.IsMouseButtonDown(EKeys::LeftMouseButton))
        {
             if (Neon3DModelShow.IsValid_())
            {
                Neon3DModelShow.SetCaptureTarger(InMouseEvent.GetScreenSpacePosition());
            }
            return FEventReply::Handled();
        }
        return FEventReply::Unhandled();
    }
    
    // 鼠标移动事件
    UFUNCTION(BlueprintOverride)
    FEventReply OnMouseMove(FGeometry MyGeometry, FPointerEvent MouseEvent)
    {
        if (Neon3DModelShow.IsValid_())
        {
            Neon3DModelShow.SetCaptureCurrentPos(MouseEvent.GetScreenSpacePosition());
            return FEventReply::Handled();
        }
        return FEventReply::Unhandled();
    }
    
    // 鼠标释放事件
    UFUNCTION(BlueprintOverride)
    FEventReply OnMouseBtnUp(FGeometry InGeometry, FPointerEvent InMouseEvent)
    {
        if (!InMouseEvent.IsMouseButtonDown(EKeys::LeftMouseButton))
        {
             if (Neon3DModelShow.IsValid_())
            {
                Neon3DModelShow.SetCaptureEnd();
            }
            return FEventReply::Handled();
        }
        return FEventReply::Unhandled();
    }
}
