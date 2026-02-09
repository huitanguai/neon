class USettingMenu : UWndBase
{
    /**
	 * 创建的数据注册表实例
	 * 管理所有Options数据对象
	 * @note 禁止直接访问，通过GetOrCreateDataRegistry()访问
	 */
    UPROPERTY(Transient)
    private UNeonSettingDataRegistry CreatedOwningDataRegistry;

    /** 详情视图Widget（显示选中设置项的详细信息） */
    // private USettingDetails SettingDetailsWidget;

    /** 标签页列表Widget（显示Gameplay/Audio/Video/Control等标签） */
    private ULoopScrollGrid TabList;

    /** 设置项列表Widget（显示具体的设置项） 子控件是USettingList*/
    private ULoopAutoSizeScrollBox FunctionDetailsList;

    /** 按键布局示意图CanvasPanel */
    private UCanvasPanel FrameKeyLayoutDiagram;

    private UCommonBackBtn Btn_Return;
    private UCommonBackBtn Btn_RestoreDefault;
    private UCommonBackBtn Btn_SaveSet;

    /**
	 * 可重置的数据对象数组
	 * 缓存所有可以重置到默认值的数据对象
	 */
	UPROPERTY(Transient)
	private TArray<UDataObject_Base> ResettableDataArray;

    UPROPERTY(Transient)
    private TArray<UDataObject_Collection> CachedTabCollections;

    UPROPERTY(Transient)
    private TArray<UDataObject_Collection> CachedCategoryCollections;

    UPROPERTY(Transient)
    private TArray<UDataObject_Base> CachedAllDataObjects;

    private int32 CurrentTabIndex = -1;

    /**
	 * 是否正在重置数据的标志
	 * 用于避免在批量重置时重复触发事件
	 */
	bool bIsResettingData = false;

    private bool bHasUnsavedChanges = false;

    /** 待确认的数据对象（用于二次确认功能） */
    UPROPERTY(Transient)
    private UDataObject_Base PendingConfirmationDataObject;

    /** 需要重启游戏的数据对象（用于显示重启提示） */
    UPROPERTY(Transient)
    private UDataObject_Base RestartRequiredDataObject;

    /** 确认倒计时剂余时间 */
    private float ConfirmationTimeRemaining = 0.0f;

    /** 是否正在等待确认 */
    private bool bIsWaitingForConfirmation = false;

    /** Tick 标识符 */
    const FName _TickTag_SettingMenu = n"SettingMenu_ConfirmationTick";

    UFUNCTION(BlueprintOverride)
    void OnCreated()
    {
        TabList = Cast<ULoopScrollGrid>(UMGWidget.FindChildWidget(n"TabList"));
        FunctionDetailsList = Cast<ULoopAutoSizeScrollBox>(UMGWidget.FindChildWidget(n"FunctionDetailsList"));
        ViewUtil::BindLoopScrollBox(TabList, this, n"OnRefreshTabItem");
        ViewUtil::BindLoopScrollBox(FunctionDetailsList, this, n"OnRefreshSettingItem");

        Btn_RestoreDefault = Cast<UCommonBackBtn>(UMGWidget.FindChildWidget(n"Btn_RestoreDefault"));
        Btn_Return = Cast<UCommonBackBtn>(UMGWidget.FindChildWidget(n"Btn_Return"));
        Btn_SaveSet = Cast<UCommonBackBtn>(UMGWidget.FindChildWidget(n"Btn_SaveSet"));
        ViewUtil::BindBtnClick(Btn_Return, this, n"OnClickBack");
        ViewUtil::BindBtnClick(Btn_RestoreDefault, this, n"OnClickReset");
        ViewUtil::BindBtnClick(Btn_SaveSet, this, n"OnClickSave");

        FrameKeyLayoutDiagram = Cast<UCanvasPanel>(UMGWidget.FindChildWidget(n"FrameKeyLayoutDiagram"));
        ViewUtil::SetActive(FrameKeyLayoutDiagram, false);

        RegisterUIInputActionByTag(GameplayTags::UI_Action_Escape);
        RegisterUIInputActionByTag(GameplayTags::UI_Action_SPACE);
        RegisterUIInputActionByTag(GameplayTags::UI_Action_Reset);
    }

    UFUNCTION(BlueprintOverride)
    void OnPreDestroy()
    {
        ViewUtil::UnbindBtnClick(Btn_Return, this, n"OnClickBack");
        ViewUtil::UnbindBtnClick(Btn_RestoreDefault, this, n"OnClickReset");
        ViewUtil::UnbindBtnClick(Btn_SaveSet, this, n"OnClickSave");

        ViewUtil::UnbindLoopScrollBox(TabList, this, n"OnRefreshTabItem");
        ViewUtil::UnbindLoopScrollBox(FunctionDetailsList, this, n"OnRefreshSettingItem");

        // 取消 Tick 注册
        auto TickMgr = GetOrCreateTickContainer();
        TickMgr.UnRegisterTick(_TickTag_SettingMenu);

        // 清理确认状态
        ClearConfirmationState();
    }

    UFUNCTION(BlueprintOverride)
    void OnShow()
    {
        Btn_SaveSet.SetIsEnabled(false);

        GetOrCreateDataRegistry();

        CachedTabCollections = CreatedOwningDataRegistry.GetRegisteredSettingMainTabCollections();
        TabList.SetItemCount(CachedTabCollections.Num());

        InitializeResettableDataCache();
        CacheInitialValuesForAllData();
        UpdateSaveButtonState();

        if (CachedTabCollections.IsEmpty())
        {
            FunctionDetailsList.SetItemCount(0);
            CurrentTabIndex = -1;
        }
        else
        {
            SelectTabByIndex(0);
        }

        // 注册 Tick 用于确认倒计时
        auto TickMgr = GetOrCreateTickContainer();
        TickMgr.UnRegisterTick(_TickTag_SettingMenu);
        TickMgr.RegisterTick(_TickTag_SettingMenu, 0, FOnCommonTickFired(this, n"Tick"));
    }

    UFUNCTION(BlueprintOverride)
    void OnHide()
    {
        // 取消 Tick 注册
        auto TickMgr = GetOrCreateTickContainer();
        TickMgr.UnRegisterTick(_TickTag_SettingMenu);

        // 隐藏时取消任何待确认的设置
        ClearConfirmationState();
        ViewUtil::ShowWnd(GameMainWndName::PauseMenu);
    }

    UFUNCTION()
    void Tick(float32 InDeltaTime)
    {
        // 处理确认倒计时
        if (bIsWaitingForConfirmation && ConfirmationTimeRemaining > 0.0f)
        {
            ConfirmationTimeRemaining -= InDeltaTime;
            
            // 更新对话框倒计时显示
            UpdateConfirmationDialogTime();
            
            if (ConfirmationTimeRemaining <= 0.0f)
            {
                // 超时，自动撤回设置
                OnConfirmationTimeout();
            }
        }
    }

    UFUNCTION(BlueprintOverride)
    void OnReceiveInputActionWithTag(FGameplayTag InputTag)
    {
        if (InputTag == GameplayTags::UI_Action_Escape)
        {
            OnClickBack();
        }
        else if (InputTag == GameplayTags::UI_Action_SPACE)
        {
            OnClickSave();
        }
        else if (InputTag == GameplayTags::UI_Action_Reset)
        {
            OnClickReset();
        }
    }

    UNeonSettingDataRegistry GetOrCreateDataRegistry()
    {
        if (CreatedOwningDataRegistry == nullptr)
        {
            CreatedOwningDataRegistry = NewObject(this, UNeonSettingDataRegistry);
            CreatedOwningDataRegistry.InitSettingDataRegistry(UMGWidget.GetOwningLocalPlayer());
        }
        return CreatedOwningDataRegistry;
    }

    UFUNCTION()
    void OnClickBack()
    {
        if (HasUnsavedChanges())
        {
            ShowUnsavedChangesConfirm();
            return;
        }

        Hide();
    }

    UFUNCTION()
    void OnClickReset()
    {
        ShowResetConfirm();
    }

    UFUNCTION()
    void OnClickSave()
    {
        SaveSettings();
    }

    void ResetSettings()
    {
        RefreshResettableForCurrentPage();

        if (ResettableDataArray.IsEmpty())
        {
            return;
        }

        bIsResettingData = true;

        TArray<UDataObject_Base> CachedResetList = ResettableDataArray;
        for (UDataObject_Base DataObject : CachedResetList)
        {
            if (DataObject == nullptr)
            {
                continue;
            }
            DataObject.TryResetBackToDefaultValue();
        }

        bIsResettingData = false;

        ResettableDataArray.Empty();
        Btn_RestoreDefault.SetIsEnabled(false);

        // 重置后自动保存设置，避免退出时提示未保存
        SaveSettings();
    }

    private void ShowResetConfirm()
    {
        ViewUtil::ShowWndBack(GameMainWndName::CommonVerifyPopup, FOnFinishAsyncCreateAndShowGameMainWnd(this, n"OnFinishCreateResetConfirmWnd"));
    }

    UFUNCTION()
    private void OnFinishCreateResetConfirmWnd(UWndBase ConfirmWnd)
    {
        auto CommonVerifyPopup = Cast<UCommonVerifyPopup>(ConfirmWnd);
        if (!IsValid(CommonVerifyPopup))
        {
            return;
        }

        FCommonVerifyPopupData Data;
        Data.TitleText = NeonL10N::GetCodeText("Setting_ResetToDefault_ConfirmTitle");
        CommonVerifyPopup.SetData(Data);
        CommonVerifyPopup.OnEnter.AddUFunction(this, n"OnConfirmResetSettings");
    }

    UFUNCTION()
    private void OnConfirmResetSettings()
    {
        ResetSettings();
    }

    void SaveSettings()
    {
        Neon::GetGameUserSettings().ApplySettings(true);

        CacheInitialValuesForAllData();
        UpdateSaveButtonState();
    }

    void CancelSettings()
    {
        if (CachedAllDataObjects.IsEmpty())
        {
            return;
        }

        bIsResettingData = true;

        for (UDataObject_Base DataObject : CachedAllDataObjects)
        {
            RestoreInitialValueForDataObject(DataObject);
        }

        bIsResettingData = false;

        CacheInitialValuesForAllData();
        InitializeResettableDataCache();
        UpdateSaveButtonState();
    }

    UFUNCTION()
    void OnRefreshTabItem(UWidget Item, int Index)
    {
        USettingMenuTab TabWidget = Cast<USettingMenuTab>(Item);
        if (TabWidget == nullptr)
        {
            return;
        }

        if (!CachedTabCollections.IsValidIndex(Index))
        {
            return;
        }

        UDataObject_Collection TabCollection = CachedTabCollections[Index];
        if (TabCollection == nullptr)
        {
            return;
        }

        TabWidget.SetData(Index, TabCollection.GetDisplayName());
        TabWidget.OnSettingMenuTabClicked.Clear();
        TabWidget.OnSettingMenuTabClicked.AddUFunction(this, n"OnTabClicked");
        
        // 当前选中的Tab设置为禁用状态
        const bool bIsCurrentTab = (CurrentTabIndex == Index);
        TabWidget.SetIsEnabled(!bIsCurrentTab);
    }

    UFUNCTION()
    void OnRefreshSettingItem(UWidget Item, int Index)
    {
        USettingList SettingListWidget = Cast<USettingList>(Item);
        if (SettingListWidget == nullptr)
        {
            return;
        }

        if (!CachedCategoryCollections.IsValidIndex(Index))
        {
            return;
        }

        SettingListWidget.SetData(CachedCategoryCollections[Index]);
    }

    UFUNCTION()
    void OnTabClicked(USettingMenuTab Tab)
    {
        if (Tab == nullptr)
        {
            return;
        }

        SelectTabByIndex(Tab.ItemIndex);
    }

    private void SelectTabByIndex(int32 InTabIndex)
    {
        if (!CachedTabCollections.IsValidIndex(InTabIndex))
        {
            CurrentTabIndex = -1;
            CachedCategoryCollections.Empty();
            FunctionDetailsList.SetItemCount(0);
            ViewUtil::SetActive(FrameKeyLayoutDiagram, false);  // 隐藏按键布局示意图
            Btn_RestoreDefault.SetIsEnabled(false);
            return;
        }

        CurrentTabIndex = InTabIndex;
        
        // 刷新Tab的启用状态
        TabList.RefreshAllItems();

        CachedCategoryCollections.Empty();
        UDataObject_Collection TabCollection = CachedTabCollections[CurrentTabIndex];

        // 当前选中的标签页是“键位说明”时，显示按键布局示意图
        const bool bShowKeyLayout = (TabCollection != nullptr && TabCollection.GetDataID() == n"KeybindsShowcaseTabCollection");
        ViewUtil::SetActive(FrameKeyLayoutDiagram, bShowKeyLayout);

        if (TabCollection != nullptr)
        {
            const TArray<UDataObject_Base> TabChildren = TabCollection.GetAllChildListData();
            for (UDataObject_Base ChildData : TabChildren)
            {
                if (ChildData == nullptr)
                {
                    continue;
                }

                if (ChildData.IsA(UDataObject_Collection.Get()))
                {
                    CachedCategoryCollections.Add(Cast<UDataObject_Collection>(ChildData));
                }
            }
        }

        FunctionDetailsList.SetItemCount(CachedCategoryCollections.Num());
        FunctionDetailsList.RefreshAllItems();

        RefreshResettableForCurrentPage();
    }

    private void InitializeResettableDataCache()
    {
        ResettableDataArray.Empty();
        CachedAllDataObjects.Empty();

        TArray<UDataObject_Base> AllDataObjects;
        for (UDataObject_Collection TabCollection : CachedTabCollections)
        {
            CollectChildDataRecursively(TabCollection, AllDataObjects);
        }

        CachedAllDataObjects = AllDataObjects;

        for (UDataObject_Base DataObject : AllDataObjects)
        {
            if (DataObject == nullptr)
            {
                continue;
            }

            DataObject.OnListDataModified.Unbind(this, n"OnSettingDataModified");
            DataObject.OnListDataModified.AddUFunction(this, n"OnSettingDataModified");
        }

        Btn_RestoreDefault.SetIsEnabled(false);
    }

    private void RefreshResettableForCurrentPage()
    {
        ResettableDataArray.Empty();

        if (CachedCategoryCollections.IsEmpty())
        {
            Btn_RestoreDefault.SetIsEnabled(false);
            return;
        }

        TArray<UDataObject_Base> PageDataObjects;
        for (UDataObject_Collection CategoryCollection : CachedCategoryCollections)
        {
            CollectChildDataRecursively(CategoryCollection, PageDataObjects);
        }

        for (UDataObject_Base DataObject : PageDataObjects)
        {
            if (DataObject == nullptr)
            {
                continue;
            }

            if (DataObject.CanResetBackToDefaultValue())
            {
                ResettableDataArray.AddUnique(DataObject);
            }
        }

        Btn_RestoreDefault.SetIsEnabled(!ResettableDataArray.IsEmpty());
    }

    private void CacheInitialValueForDataObject(UDataObject_Base DataObject)
    {
        if (DataObject == nullptr)
        {
            return;
        }

        if (DataObject.IsA(UDataObject_Value.Get()))
        {
            UDataObject_Value ValueData = Cast<UDataObject_Value>(DataObject);
            ValueData.CacheInitialValueFromGetter();
        }
    }

    private void RestoreInitialValueForDataObject(UDataObject_Base DataObject)
    {
        if (DataObject == nullptr)
        {
            return;
        }

        if (DataObject.IsA(UDataObject_Value.Get()))
        {
            UDataObject_Value ValueData = Cast<UDataObject_Value>(DataObject);
            ValueData.RestoreInitialValue();
        }
    }

    private bool IsDataObjectDifferentFromInitial(UDataObject_Base DataObject) const
    {
        if (DataObject == nullptr)
        {
            return false;
        }

        if (DataObject.IsA(UDataObject_Value.Get()))
        {
            UDataObject_Value ValueData = Cast<UDataObject_Value>(DataObject);
            return ValueData.IsCurrentValueDifferentFromInitial();
        }

        return false;
    }

    private void CacheInitialValuesForAllData()
    {
        if (CachedAllDataObjects.IsEmpty())
        {
            return;
        }

        for (UDataObject_Base DataObject : CachedAllDataObjects)
        {
            CacheInitialValueForDataObject(DataObject);
        }

        bHasUnsavedChanges = false;
    }

    private void UpdateSaveButtonState()
    {
        Btn_SaveSet.SetIsEnabled(HasUnsavedChanges());
    }

    private bool HasUnsavedChanges()
    {
        if (bIsResettingData)
        {
            return false;
        }

        for (UDataObject_Base DataObject : CachedAllDataObjects)
        {
            if (IsDataObjectDifferentFromInitial(DataObject))
            {
                return true;
            }
        }

        return false;
    }

    private void ShowUnsavedChangesConfirm()
    {
        ViewUtil::ShowWndBack(GameMainWndName::CommonVerifyPopup, FOnFinishAsyncCreateAndShowGameMainWnd(this, n"OnFinishCreateUnsavedChangesConfirmWnd"));
    }

    UFUNCTION()
    private void OnFinishCreateUnsavedChangesConfirmWnd(UWndBase ConfirmWnd)
    {
        auto CommonVerifyPopup = Cast<UCommonVerifyPopup>(ConfirmWnd);
        if (!IsValid(CommonVerifyPopup))
        {
            return;
        }

        FCommonVerifyPopupData Data;
        Data.TitleText = NeonL10N::GetCodeText("Setting_UnsavedChanges_ConfirmTitle");
        CommonVerifyPopup.SetData(Data);
        CommonVerifyPopup.OnEnter.AddUFunction(this, n"OnConfirmSaveAndExit");
        CommonVerifyPopup.OnCancel.AddUFunction(this, n"OnConfirmCancelAndExit");
    }

    UFUNCTION()
    private void OnConfirmSaveAndExit()
    {
        SaveSettings();
        Hide();
    }

    UFUNCTION()
    private void OnConfirmCancelAndExit()
    {
        CancelSettings();
        // Hide();
    }

    private void ShowGameRestartRequiredDialog(UDataObject_Base DataObject)
    {
        RestartRequiredDataObject = DataObject;
        ViewUtil::ShowWndBack(GameMainWndName::CommonVerifyPopup, FOnFinishAsyncCreateAndShowGameMainWnd(this, n"OnFinishCreateRestartRequiredWnd"));
    }

    UFUNCTION()
    private void OnFinishCreateRestartRequiredWnd(UWndBase ConfirmWnd)
    {
        auto CommonVerifyPopup = Cast<UCommonVerifyPopup>(ConfirmWnd);
        if (!IsValid(CommonVerifyPopup))
        {
            return;
        }

        FString SettingName = "";
        if (RestartRequiredDataObject != nullptr)
        {
            SettingName = RestartRequiredDataObject.GetDisplayName().ToString();
        }

        FCommonVerifyPopupData Data;
        Data.TitleText = FText::Format(NeonL10N::GetCodeText("Setting_RestartRequired_Message"), FText::FromString(SettingName));
        CommonVerifyPopup.SetData(Data);
        
        // 清理缓存
        RestartRequiredDataObject = nullptr;
    }

    private void ShowConfirmationDialog(UDataObject_Base DataObject)
    {
        ViewUtil::ShowWndBack(GameMainWndName::CommonVerifyPopup, FOnFinishAsyncCreateAndShowGameMainWnd(this, n"OnFinishCreateConfirmationWnd"));
    }

    UFUNCTION()
    private void OnFinishCreateConfirmationWnd(UWndBase ConfirmWnd)
    {
        auto CommonVerifyPopup = Cast<UCommonVerifyPopup>(ConfirmWnd);
        if (!IsValid(CommonVerifyPopup))
        {
            return;
        }

        if (PendingConfirmationDataObject == nullptr)
        {
            return;
        }

        FString SettingName = PendingConfirmationDataObject.GetDisplayName().ToString();
        int32 TimeoutSeconds = Math::CeilToInt(ConfirmationTimeRemaining);
        FString MessageKey = "Setting_ConfirmChange_Message"; // "请确认{0}设置是否正常？{1}秒后将自动撤回"
        
        FCommonVerifyPopupData Data;
        Data.TitleText = FText::Format(NeonL10N::GetCodeText(MessageKey), FText::FromString(SettingName), FText::AsNumber(TimeoutSeconds,FNumberFormattingOptions()));
        Data.BtnEnterText = NeonL10N::GetCodeText("Common_Confirm");
        Data.BtnCancelText = NeonL10N::GetCodeText("Setting_RevertChanges");
        CommonVerifyPopup.SetData(Data);
        CommonVerifyPopup.OnEnter.AddUFunction(this, n"OnConfirmSettingChange");
        CommonVerifyPopup.OnCancel.AddUFunction(this, n"OnRevertSettingChange");
    }

    private void UpdateConfirmationDialogTime()
    {
        auto CommonVerifyPopup = Cast<UCommonVerifyPopup>(ViewUtil::GetWnd(GameMainWndName::CommonVerifyPopup));
        if (!IsValid(CommonVerifyPopup) || PendingConfirmationDataObject == nullptr)
        {
            return;
        }

        FString SettingName = PendingConfirmationDataObject.GetDisplayName().ToString();
        int32 TimeoutSeconds = Math::CeilToInt(ConfirmationTimeRemaining);
        FString MessageKey = "Setting_ConfirmChange_Message";
        
        FCommonVerifyPopupData Data;
        Data.TitleText = FText::Format(NeonL10N::GetCodeText(MessageKey), FText::FromString(SettingName), FText::AsNumber(TimeoutSeconds,FNumberFormattingOptions()));
        CommonVerifyPopup.SetData(Data);
    }

    UFUNCTION()
    private void OnConfirmSettingChange()
    {
        // 用户确认设置，保留修改
        if (PendingConfirmationDataObject != nullptr)
        {
            // 缓存新值为初始值
            CacheInitialValueForDataObject(PendingConfirmationDataObject);
        }
        
        ClearConfirmationState();
    }

    UFUNCTION()
    private void OnRevertSettingChange()
    {
        // 用户取消，撤回设置
        RevertPendingConfirmation();
    }

    private void OnConfirmationTimeout()
    {
        // 超时，自动撤回设置
        RevertPendingConfirmation();
        
        // 关闭弹窗
        auto CommonVerifyPopup = Cast<UCommonVerifyPopup>(ViewUtil::GetWnd(GameMainWndName::CommonVerifyPopup));
        if (IsValid(CommonVerifyPopup))
        {
            CommonVerifyPopup.Hide();
        }
    }

    private void RevertPendingConfirmation()
    {
        if (PendingConfirmationDataObject != nullptr)
        {
            bIsResettingData = true;

            RestoreInitialValueForDataObject(PendingConfirmationDataObject);

            bIsResettingData = false;
        }
        
        ClearConfirmationState();
    }

    private void ClearConfirmationState()
    {
        PendingConfirmationDataObject = nullptr;
        ConfirmationTimeRemaining = 0.0f;
        bIsWaitingForConfirmation = false;
    }

    private void CollectChildDataRecursively(UDataObject_Base ParentData, TArray<UDataObject_Base>& OutDataArray) const
    {
        if (ParentData == nullptr)
        {
            return;
        }

        const TArray<UDataObject_Base> ChildDataList = ParentData.GetAllChildListData();
        for (UDataObject_Base ChildData : ChildDataList)
        {
            if (ChildData == nullptr)
            {
                continue;
            }

            OutDataArray.Add(ChildData);

            if (ChildData.HasAnyChildListData())
            {
                CollectChildDataRecursively(ChildData, OutDataArray);
            }
        }
    }

    UFUNCTION()
    void OnSettingDataModified(UDataObject_Base ModifiedDataObject, EMyOptionsListDataModifyReason ModifyReason)
    {
        if(ModifiedDataObject == nullptr)
        {
            return;
        }

        if (bIsResettingData)
        {
            return;
        }

        // 检查是否需要二次确认
        if (ModifiedDataObject.NeedsConfirmation() && !bIsWaitingForConfirmation)
        {
            // 设置确认状态
            PendingConfirmationDataObject = ModifiedDataObject;
            ConfirmationTimeRemaining = ModifiedDataObject.GetConfirmTimeoutSeconds();
            bIsWaitingForConfirmation = true;

            // 显示确认对话框
            ShowConfirmationDialog(ModifiedDataObject);
        }
        // 检查是否需要重启游戏
        else if (ModifiedDataObject.NeedsGameRestart())
        {
            ShowGameRestartRequiredDialog(ModifiedDataObject);
        }

        bHasUnsavedChanges = HasUnsavedChanges();

        RefreshResettableForCurrentPage();
        UpdateSaveButtonState();
    }
}