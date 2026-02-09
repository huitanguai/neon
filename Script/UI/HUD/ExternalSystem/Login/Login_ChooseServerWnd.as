class ULoginChooseServerWnd : UWndBase
{
    ULoginChooseServer LoginWidget;

//#region 缓存数据
    private TArray<UTabItem> TabItemWidgetArr;
    private TArray<UServerItem> ServerItemArr;
    private TArray<USearchItem> SearchItemWidgetArr;
    private TArray<UCommonTextBlock> TitleInfoWidgetArr;
    private TArray<FText> TitleInfoArr;
    private TArray<FServerDataLocal> ServerDataLocalArr;

    private int32 _SelectedTabIndex = -1;
    private int32 SelectedSubTabIndex = -1;
    private const int32 DefaultSubTabIndex = 0;
    private FServiceData SelectedServerData;
    private int64 ClickTimeStamp = 0;

    ULoginServerMgrSubSystem ServerListMgr;
// #endregion

    UFUNCTION(BlueprintOverride)
    void OnCreated()
    {
        LoginWidget = Cast<ULoginChooseServer>(UMGWidget);
        LoginWidget.bIsFocusable = true;
    }

    UFUNCTION(BlueprintOverride)
    void OnShow()
    {
        LoginWidget.BtnStart.OnClicked.AddUFunction(this, n"_OnClickedEnterGame");
        LoginWidget.BtnStart.OnHovered.AddUFunction(this, n"_OnHoverdEnterGame");
        LoginWidget.BtnStart.OnUnhovered.AddUFunction(this, n"_OnUnHoveredEnterGame");
        LoginWidget.InputSearch.OnTextCommitted.AddUFunction(this, n"_OnTextCommitedHandle");
        
        ServerListMgr = UNeonClientSysMgr::Get().NeonLoginServerSys;
        ServerListMgr.ServerDataReadyEvent.AddUFunction(this, n"OnRefreshUI");
        Log("DiscoverServer, OnShow");
        OnRefreshUI();
    }

    UFUNCTION(BlueprintOverride)
    void OnHide()
    {
        LoginWidget.BtnStart.OnClicked.Unbind(this, n"_OnClickedEnterGame");
        LoginWidget.BtnStart.OnHovered.Unbind(this, n"_OnHoverdEnterGame");
        LoginWidget.BtnStart.OnUnhovered.Unbind(this, n"_OnUnHoveredEnterGame");
        LoginWidget.InputSearch.OnTextCommitted.Unbind(this, n"_OnTextCommitedHandle");
        ServerListMgr.ServerDataReadyEvent.Unbind(this, n"OnRefreshUI");

        _ClearData();
    }

    private void _InitData()
    {
        TitleInfoArr.Empty();
        ServerDataLocalArr = ServerListMgr.ConstructServerData();
        for(int32 i = 0; i < 5; i++)
        {
            TitleInfoArr.Add(FText::FromString("Test" + i));
        }
    }

    private void _InitUI()
    {
        _CreateListTab();
        _InitTitile();
        _SetSearchPanelShow(false);
    }

    private void _ClearData()
    {
        TArray<UUserWidget> UserWidgetArr = LoginWidget.ListTab.GetAllEntries();
        for(auto& Item : UserWidgetArr)
        {
            LoginWidget.ListTab.RemoveEntry(Item);
            LoginWidget.ListTab.Reset();
        } 

        for(auto Item: TabItemWidgetArr)
        {
            Item.RemoveFromParent();
        }
        TabItemWidgetArr.Empty();


        LoginWidget.ListServer.ClearChildren();
        ServerItemArr.Empty();

        ClearSearhItem();

        TitleInfoWidgetArr.Empty();
        TitleInfoArr.Empty();
    }

    void ClearSearhItem()
    {
        TArray<UUserWidget> SearchWidgetArr = LoginWidget.ListSearch.GetAllEntries();
        for(auto& Item : SearchWidgetArr)
        {
            LoginWidget.ListSearch.RemoveEntry(Item);
            LoginWidget.ListSearch.Reset();
        } 
        for(auto Item: SearchItemWidgetArr)
        {
            Item.RemoveFromParent();
        }
        SearchItemWidgetArr.Empty();
    }

    private void _SetSearchPanelShow(bool bVisible)
    {
        ViewUtil::SetActive(LoginWidget.FrameListSearch, bVisible);
    }

    private void _CreateListTab()
    {
        if(ServerDataLocalArr.Num() > 0)
        {
            _SelectedTabIndex = ServerDataLocalArr[0].TabItemData.Index;
        }

        for(const auto& ItemData : ServerDataLocalArr)
        {
            //创建子项
            UUserWidget TmpItem = LoginWidget.ListTab.CreateEntry();
            UTabItem Item = Cast<UTabItem>(TmpItem);
            Item.SetTabData(ItemData.TabItemData);
            Item.OnItemSelected.AddUFunction(this, n"_OnClickedTabItemHandle");
            TabItemWidgetArr.Add(Item);
        }
    
        for(auto TabItem : TabItemWidgetArr)
        {
            TabItem.SetSelectState(TabItem.GetTabIndex() == _SelectedTabIndex);
        }

       _CreateListServer(_SelectedTabIndex, DefaultSubTabIndex); 
    }

    private void _CreateSearchList(TArray<FSearchItemData> Result)
    {
        ClearSearhItem();
        for(const auto& ItemData : Result)
        {
            //创建子项
            UUserWidget TmpItem = LoginWidget.ListSearch.CreateEntry();
            USearchItem Item = Cast<USearchItem>(TmpItem);
            Item.OnItemSelected.AddUFunction(this, n"OnSearchItemSelectedHandle");
            Item.SetData(ItemData);
            SearchItemWidgetArr.Add(Item);
        }
    }

    //TabIndex转为实际Index
    private int32 _ConvertTabIndexToRealIndex(int32 InTabIndex)
    {
        int32 Size = ServerDataLocalArr.Num();
        for(int32 i = 0; i < Size; i++)
        {
            if(ServerDataLocalArr[i].TabItemData.Index == InTabIndex)
            {
                return i;
            }
        }
       
        return 0;
    }

    private void _CreateListServer(int32 TabInIndex, int32 SubTabIndex)
    {
        LoginWidget.ListServer.ClearChildren();
        ServerItemArr.Empty();
        
        int32 RealIndex = _ConvertTabIndexToRealIndex(TabInIndex);
        if(!ServerDataLocalArr.IsValidIndex(RealIndex))
            return;

        TArray<FTabItemData> SubItemDataArr = ServerDataLocalArr[RealIndex].SubItemDataArr;
        if (SubItemDataArr.Num() == 0) return;
        
        APlayerController PC = HUDUtil::GetLocalPC(LoginWidget);
        if(!IsValid(PC)) return;

        int32 MaxData = SubItemDataArr.Num();
        int32 Count = 0;
        int32 MaxRow = Math::FloorToInt((MaxData + 1) * 0.5f);
        Log(f"LogincChooseServer CreateListServer MaxData:{MaxData} MaxRow:{MaxRow}");
        for(int32 Row = 0; Row < MaxRow; ++Row)
        {
            for(int32 Column = 0; Column < LoginWidget.MaxGridColumn; ++ Column)
            {
               
                UServerItem GridItem = Cast<UServerItem>(WidgetBlueprint::CreateWidget(LoginWidget.GridClass, PC));
                GridItem.SetTabData(SubItemDataArr[Count]);
                GridItem.OnItemSelected.AddUFunction(this, n"_OnClickedServerItemHandle");
                LoginWidget.ListServer.AddChildToGrid(GridItem, Row, Column);
                ServerItemArr.Add(GridItem);
                ++Count;
                if (Count >= MaxData)
                    break;
            }
        }  
        
        //下标安全检查
        int TmpSubIndex = SubTabIndex;
        if (TmpSubIndex < 0 || TmpSubIndex > MaxData - 1) 
        {
            TmpSubIndex = 0;
            SelectedSubTabIndex = TmpSubIndex;
        }
        
        

        for(auto ServerItem : ServerItemArr)
        {
            ServerItem.SetSelectState(ServerItem.GetTabIndex() == TmpSubIndex);
        }

        if(ServerItemArr.IsValidIndex(TmpSubIndex))
        {
            FString DefaultServerId = ServerItemArr[TmpSubIndex].GetTabName().ToString();
            SelectedServerData =  ServerListMgr.GetServiceData(DefaultServerId);
        }
        
    }

    private void _InitTitile()
    {
        for(int32 i = 0; i < 5; i++)
        {   
            FName TxtName = String::Conv_StringToName("TxtInfo0" + (i + 1));
            auto TxtWidget = Cast<UCommonTextBlock>(LoginWidget.FindChildWidget(TxtName));
            TitleInfoWidgetArr.Add(TxtWidget);
        }

        for(int32 i =0; i < TitleInfoArr.Num(); i++)
        {
            TitleInfoWidgetArr[i].SetText(TitleInfoArr[i]);
        }
    }

    //注册事件
    UFUNCTION()
    private void _OnClickedEnterGame()
    {  
        Log(f"ULoginChooseServer OnClickEnterGame Address: {SelectedServerData.Address} Port:{SelectedServerData.Port}");
        auto ConnectSubSystem = UNeonClientSysMgr::Get().NetConnectSys;
        ConnectSubSystem.ConnectToGameServer(SelectedServerData.Address, SelectedServerData.Port);
        ServerListMgr.SaveRecentServerData(SelectedServerData);
    }

    UFUNCTION()
    private void _OnHoverdEnterGame()
    {
        LoginWidget.TxtBtnStart.SetColorAndOpacity(LoginWidget.HoveredColor);
    }

    UFUNCTION()
    private void _OnUnHoveredEnterGame()
    {
        LoginWidget.TxtBtnStart.SetColorAndOpacity(LoginWidget.UnHoveredColor);
    }

    UFUNCTION()
    private void _OnTextCommitedHandle(const FText&in InText, ETextCommit Type)
    {
        Log(f"ULoginChooseServer TextCommited: {InText} {Type}");
        if(InText.IsEmpty())
        {
            _SetSearchPanelShow(false);
            return;
        }

        TArray<FSearchItemData> Result = ServerListMgr.GetIndexByServerId(InText);
        if (Result.Num() == 0)
        {
            _SetSearchPanelShow(false);
            return;
        }

        _CreateSearchList(Result);
        _SetSearchPanelShow(true);
        LoginWidget.PlayAnimation(LoginWidget.AnimSearchOn);
    }

    UFUNCTION()
    private void _OnClickedTabItemHandle(UTabItem Item, int32 Index)
    {
        _SelectedTabIndex = Index;
        Log(f"ULoginChooseServer OnClickedTabItemHandle TabIndex: {_SelectedTabIndex} ServerIndex:{SelectedSubTabIndex}");

        OnRefreshAllTabItem();
    }

    UFUNCTION()
    private void _OnClickedServerItemHandle(UTabItem Item, int32 Index)
    {
        FText ItemName = Item.GetTabName();
        //双击
        if(ClickTimeStamp > 0 && SelectedSubTabIndex == Index && ClickTimeStamp + LoginWidget.ClickInterval > TaskUtil::GetServerMillTime())
        {
            SelectedSubTabIndex = Index;
            SelectedServerData =  ServerListMgr.GetServiceData(ItemName.ToString());
            ClickTimeStamp = 0;
             _OnClickedEnterGame();
            return;
        }
        ClickTimeStamp = TaskUtil::GetServerMillTime();

        SelectedSubTabIndex = Index;
        Log(f"ULoginChooseServer OnClickedServerItemHandle TabIndex: {_SelectedTabIndex} ServerIndex:{SelectedSubTabIndex} ItemName:{ItemName}");
        SelectedServerData =  ServerListMgr.GetServiceData(ItemName.ToString());
        Log(f"ULoginChooseServer OnClickedServerItemHandle Address: {SelectedServerData.Address} Port:{SelectedServerData.Port}");
        OnRefreshAllServerItem();
    }

    //搜索框Item
    UFUNCTION()
    void OnSearchItemSelectedHandle(USearchItem Item, int32 InIndex)
    {
        Log(f"ULoginChooseServer OnSearchItemSelectedHandle SearchTabName:{Item.Text} SearchIndex: {InIndex}");
        _SetSearchPanelShow(false);
        LoginWidget.InputSearch.SetText(FText::FromString(""));

        FSearchResult Result =  ServerListMgr.GetSearchIndex(Item.CurrentItemData, ServerDataLocalArr);
        //获取选中的
        _SelectedTabIndex = Result.TabIndex;
        SelectedSubTabIndex = Result.SubIndex;
        for(auto TabItem : TabItemWidgetArr)
        {
            TabItem.SetSelectState(TabItem.GetTabIndex() == _SelectedTabIndex);
        }
        _CreateListServer(_SelectedTabIndex, SelectedSubTabIndex);
    }

    UFUNCTION()
    void OnRefreshUI()
    {
        Log("DiscoverServer, OnRefreshUI");
         _ClearData();
        _InitData();
        _InitUI();
    }

    void OnRefreshAllTabItem()
    {
        TArray<UUserWidget> UserWidgetArr = LoginWidget.ListTab.GetAllEntries();
        for(auto& Tmp : UserWidgetArr)
        {
            UTabItem Item = Cast<UTabItem>(Tmp);
            Item.SetSelectState(Item.GetTabIndex() == _SelectedTabIndex);
        }

        _CreateListServer(_SelectedTabIndex, SelectedSubTabIndex);
    }

    void OnRefreshAllServerItem()
    {
        for(auto& Tmp : ServerItemArr)
        {
            UServerItem Item = Cast<UServerItem>(Tmp);
            Item.SetSelectState(Item.GetTabIndex() == SelectedSubTabIndex);
        }
    }
}