USTRUCT()
struct FEventSelectItemParam
{
    UPROPERTY()
    int32 InIndex;
}

USTRUCT()
struct FEventSelectSubItemParam
{
    UPROPERTY()
    int32 InSubIndex;
}

class UGMpanel : UWndBase
{
    private ULoopScrollBox LoopScrollBox_96;

    private ULoopScrollBox LoopScrollBox_235;

    private UWrapBox WrapBox_111;

    UPROPERTY()
    int32 TabIndex = 0;

    UPROPERTY()
    int32 SubIndex = 0;

    UPROPERTY()
    TArray<FTabInfo> TabList = TArray<FTabInfo>();
    UPROPERTY()
    TArray<FSubTabInfo> SubList = TArray<FSubTabInfo>();
    
    FGameplayMessageListenerHandle EventSelectItemHandle;
    FGameplayMessageListenerHandle EventSelectSubItemHandle;
    FGameplayMessageListenerHandle EventTaskAcceptHandle;
    FGameplayMessageListenerHandle EventTaskActiveChangeHandle;
    FGameplayMessageListenerHandle EventTaskSubmitHandle;

    FGameplayMessageListenerHandle EventHallTaskHandle1;
    FGameplayMessageListenerHandle EventHallTaskHandle2;
    FGameplayMessageListenerHandle EventHallTaskHandle3;
    FGameplayMessageListenerHandle EventHallTaskHandle4;

    UFUNCTION(BlueprintOverride)
    protected void OnCreated()
    {
        Cast<UButton>(UMGWidget.FindChildWidget(n"closeButton")).OnClicked.AddUFunction(this, FName("OnClickCloseButton"));

        LoopScrollBox_96 = Cast<ULoopScrollBox>(UMGWidget.FindChildWidget(n"LoopScrollBox_96"));
        LoopScrollBox_235 = Cast<ULoopScrollBox>(UMGWidget.FindChildWidget(n"LoopScrollBox_235"));
        WrapBox_111 = Cast<UWrapBox>(UMGWidget.FindChildWidget(n"WrapBox_111"));
    }

    UFUNCTION(BlueprintOverride)
    protected void OnShow()
    {
        EventSelectItemHandle = UGameplayMessageSubsystem::Get().RegisterListener( GameplayTags::Event_GM_TabBtn_SelectItem, this, n"EventSelectItem", FEventSelectItemParam());
        EventSelectSubItemHandle = UGameplayMessageSubsystem::Get().RegisterListener( GameplayTags::Event_GM_SubTabBtn_SelectItem, this, n"EventSelectSubItem", FEventSelectSubItemParam());
        EventTaskAcceptHandle = UGameplayMessageSubsystem::Get().RegisterListener(GameplayTags::Event_StateTree_Task_AcceptTask,this,n"TaskInfoUpdate_ST",FTaskMessageStruct());
        EventTaskActiveChangeHandle = UGameplayMessageSubsystem::Get().RegisterListener(GameplayTags::Event_StateTree_Task_TaskActiveUpdate,this,n"TaskInfoUpdate_ST",FTaskMessageStruct());
        EventTaskSubmitHandle = UGameplayMessageSubsystem::Get().RegisterListener(GameplayTags::Event_StateTree_Task_TaskSubmit,this,n"TaskInfoUpdate_ST",FTaskMessageStruct());

        EventHallTaskHandle1 =  UGameplayMessageSubsystem::Get().RegisterListener(GameplayTags::Event_HallTask_TaskActivateNotify,this,n"HallTaskActivateNotify",FHallTaskActivateNotifyMsg());
        EventHallTaskHandle2 =  UGameplayMessageSubsystem::Get().RegisterListener(GameplayTags::Event_HallTask_TaskReward,this,n"HallTaskReward",FHallTaskMsg());
        EventHallTaskHandle3=  UGameplayMessageSubsystem::Get().RegisterListener(GameplayTags::Event_HallTask_TaskFinish,this,n"HallTaskReward",FHallTaskMsg());
        EventHallTaskHandle4=  UGameplayMessageSubsystem::Get().RegisterListener(GameplayTags::Event_HallTask_TaskListRead,this,n"HallTaskReward",FHallTaskMsg());
        
        LoopScrollBox_96.OnRefreshItemByStep.AddUFunction(this, FName("UpdateTabItem"));
        LoopScrollBox_235.OnRefreshItemByStep.AddUFunction(this, FName("UpdateSubTabItem"));
        LoopScrollBox_96.bDelayLoad = false;
        LoopScrollBox_235.bDelayLoad = false;
        InitPanel();
    }

    UFUNCTION(BlueprintOverride)
    void OnHide()
    {
        UGameplayMessageSubsystem::Get().UnregisterListener(EventSelectItemHandle);
        UGameplayMessageSubsystem::Get().UnregisterListener(EventSelectSubItemHandle);
        UGameplayMessageSubsystem::Get().UnregisterListener(EventTaskAcceptHandle);
        UGameplayMessageSubsystem::Get().UnregisterListener(EventTaskActiveChangeHandle);
        UGameplayMessageSubsystem::Get().UnregisterListener(EventTaskSubmitHandle);

        UGameplayMessageSubsystem::Get().UnregisterListener(EventHallTaskHandle1);
        UGameplayMessageSubsystem::Get().UnregisterListener(EventHallTaskHandle2);
        UGameplayMessageSubsystem::Get().UnregisterListener(EventHallTaskHandle3);
        UGameplayMessageSubsystem::Get().UnregisterListener(EventHallTaskHandle4);
        LoopScrollBox_96.SetItemCount(0);
        LoopScrollBox_235.SetItemCount(0);
        LoopScrollBox_96.OnRefreshItemByStep.Unbind(this, FName("UpdateTabItem"));
        LoopScrollBox_235.OnRefreshItemByStep.Unbind(this, FName("UpdateSubTabItem"));
        APlayerController PC = Gameplay::GetPlayerController(0);
        // forced shutdown UDS panel anyway. -----By Zenghuifan.haew
        ViewUtil::HideWnd(GameMainWndName::WBP_GMUDS);
            
    }

    UFUNCTION()
    private void OnClickCloseButton()
    {
        auto MainWndMgr = UNeonClientSysMgr::Get().GameMainWndMgr;
        MainWndMgr.HideWnd(GameMainWndName::GMPanel);
    }

    UFUNCTION()
    void InitPanel()
    {
        InitData();
        LoopScrollBox_96.SetItemCount(TabList.Num());

        ShowGMTabSelect();
    }

    UFUNCTION()
    void UpdateTabItem(UWidget Item, int32 Index)
    {
        UGMTabBtn TabBtn = Cast<UGMTabBtn>(Item);
        if(TabBtn != nullptr)
            TabBtn.SetData(Index, TabIndex, TabList[Index]);
    }

    UFUNCTION()
    void UpdateSubTabItem(UWidget InItem, int32 InIndex)
    {
        UGMSubTabBtn TabBtn = Cast<UGMSubTabBtn>(InItem);
        if(TabBtn != nullptr)
            TabBtn.SetData(InIndex, SubIndex, SubList[InIndex]);
    }

    UFUNCTION()
    void EventSelectItem(FGameplayTag ActualTag, FEventSelectItemParam InParam)
    {
        TabIndex = InParam.InIndex;
        SubIndex = 0;
        ShowGMTabSelect();
    }

    UFUNCTION()
    void ShowGMTabSelect()
    {
        FTabInfo TabInfo = TabList.Num() > TabIndex ? TabList[TabIndex] : FTabInfo();
        if(TabInfo.TabIndex == -1)
            return;

        SubList = TabInfo.ItemList;

        LoopScrollBox_235.SetItemCount(SubList.Num());
        ShowGMDetail();
    }

    UFUNCTION()
    void EventSelectSubItem(FGameplayTag ActualTag, FEventSelectSubItemParam InParam)
    {
        SubIndex = InParam.InSubIndex;
        ShowGMDetail();
    }

    UFUNCTION()
    void ShowGMDetail()
    {
        APlayerController PC = Gameplay::GetPlayerController(0);
        if(PC == nullptr)
            return;

        WrapBox_111.ClearChildren();
        
        FSubTabInfo SubInfo = SubList.Num() > SubIndex ? SubList[SubIndex] : FSubTabInfo();
        if(SubInfo.TabIndex == -1)
            return;

        TArray<FSubTabInfo_Item>& SubItemList = SubInfo.ItemList;
        int32 Len = SubItemList.Num();
        for(int32 i = 0; i < Len; i++)
        {
            UWidget Widget = WidgetBlueprint::CreateWidget(SubItemList[i].BpPath, PC);
            UGMItemBase NewItemUI = Widget != nullptr ? Cast<UGMItemBase>(Widget) : nullptr;
            if(NewItemUI != nullptr)
            {
                NewItemUI.SetData(SubItemList[i]);
                WrapBox_111.AddChild(NewItemUI);
            }
        }
    }

    UFUNCTION()
    void TaskInfoUpdate_ST(FGameplayTag GameTag, FTaskMessageStruct InTaskMessageStruct)
    {
       ShowGMDetail();
    }


    UFUNCTION()
    void HallTaskActivateNotify(FGameplayTag GameTag, FHallTaskActivateNotifyMsg MSG)
    {
       ShowGMDetail();
    }

    UFUNCTION()
    void HallTaskReward(FGameplayTag GameTag, FHallTaskMsg MSG)
    {
       ShowGMDetail();
    }


    UFUNCTION()
    void InitData()
    {
        // TArray<FSubTabInfo> TmpSubList;
        // TArray<FSubTabInfo_Item> TmpSubItemList;
        
        // TabList.Empty();
        // TmpSubList.Empty();
        // TmpSubItemList.Empty();

        // TmpSubList.Add(FSubTabInfo(1, 1, "任务", ))
        // TabList.Add(FTabInfo(0, "系统", TmpSubList));
        // TabList.Add(FTabInfo(1, "战斗", "SubTabInfo_Fight"));
        // TabList.Add(FTabInfo(2, "关卡", "SubTabInfo_Levels"));
        // TabList.Add(FTabInfo(3, "角色", "SubTabInfo_Role"));
        // TabList.Add(FTabInfo(4, "怪物", "SubTabInfo_Monster"));
        // TabList.Add(FTabInfo(5, "性能", "SubTabInfo_Performance"));
        // TabList.Add(FTabInfo(6, "其他", "SubTabInfo_Other"));

        TabList.Empty();
        UObject TempTableObject = LoadObject(this, "/Game/UI/UMG/GM/DT_GMTabInfo.DT_GMTabInfo");
        if(TempTableObject != nullptr)
        {
            UDataTable DataTable = Cast<UDataTable>(TempTableObject);
            DataTable.GetAllRows(TabList);
        }
    }
}