enum EPauseMenuItem
{
    Settings,
    BackToLobby,
    QuitGame,
}

struct FPauseMenuItemData
{
    FText Name;
    EPauseMenuItem Type;
}

class UPauseMenu : UWndBase
{
    private ULoopScrollGrid TabList;

    private UNeonClientSysMgr ClientSysMgr;

    private TArray<FPauseMenuItemData> MenuItems;

    UFUNCTION(BlueprintOverride)
    void OnCreated()
    {
        Log("---------------UPauseMenu::OnCreated");

        TabList = Cast<ULoopScrollGrid>(UMGWidget.FindChildWidget(n"TabList"));
        ViewUtil::BindLoopScrollBox(TabList, this, n"OnRefreshTabItem");

        UMGWidget.bIsFocusable = false;
        RegisterUIInputActionByTag(GameplayTags::UI_Action_Escape);
    }

    UFUNCTION(BlueprintOverride)
    void OnPreDestroy()
    {
        ViewUtil::UnbindLoopScrollBox(TabList, this, n"OnRefreshTabItem");
    }

    UFUNCTION(BlueprintOverride)
    void OnReceiveInputActionWithTag(FGameplayTag InputTag)
    {
        if (InputTag == GameplayTags::UI_Action_Escape)
        {
            Hide();
        }
    }

    UFUNCTION(BlueprintOverride)
    void OnShow()
    {
        Log("---------------UPauseMenu::OnShow");

        ClientSysMgr = UNeonClientSysMgr::Get();
        
        InitMenuItems();
        TabList.SetItemCount(MenuItems.Num());
    }

    UFUNCTION(BlueprintOverride)
    void OnHide()
    {
        Log("---------------UPauseMenu::OnHide");
    }

    private void InitMenuItems()
    {
        MenuItems.Empty();
        
        // Settings
        FPauseMenuItemData SettingsItem;
        SettingsItem.Name = NeonL10N::GetCodeText("PauseMenu_Settings");
        SettingsItem.Type = EPauseMenuItem::Settings;
        MenuItems.Add(SettingsItem);

        // Back to Lobby (如果当前已经在大厅场景，则隐藏返回大厅按钮)
        if (!ClientSysMgr.IsInLobbySceneNow())
        {
            FPauseMenuItemData LobbyItem;
            LobbyItem.Name = NeonL10N::GetCodeText("PauseMenu_BackToLobby");
            LobbyItem.Type = EPauseMenuItem::BackToLobby;
            MenuItems.Add(LobbyItem);
        }

        // Quit Game
        FPauseMenuItemData QuitItem;
        QuitItem.Name = NeonL10N::GetCodeText("PauseMenu_QuitGame");
        QuitItem.Type = EPauseMenuItem::QuitGame;
        MenuItems.Add(QuitItem);
    }

    UFUNCTION()
    private void OnRefreshTabItem(UWidget ItemWidget, int32 ItemIndex)
    {
        UPauseMenuTab TabWidget = Cast<UPauseMenuTab>(ItemWidget);
        if (TabWidget == nullptr)
        {
            return;
        }

        if (ItemIndex < 0 || ItemIndex >= MenuItems.Num())
        {
             return;
        }

        TabWidget.SetData(ItemIndex, MenuItems[ItemIndex].Name);
        TabWidget.OnPauseMenuTabClicked.Clear();
        TabWidget.OnPauseMenuTabClicked.AddUFunction(this, n"OnTabClicked");
    }

    UFUNCTION()
    private void OnTabClicked(UPauseMenuTab Tab)
    {
        if (Tab.ItemIndex < 0 || Tab.ItemIndex >= MenuItems.Num()) return;
        auto Type = MenuItems[Tab.ItemIndex].Type;
        if (Type == EPauseMenuItem::Settings) 
        {
            OnBtn_Settings_Clicked();
        }
        else if (Type == EPauseMenuItem::BackToLobby) 
        {
            OnBtn_BackToLobby_Clicked();
        }
        else if (Type == EPauseMenuItem::QuitGame) 
        {
            OnBtn_QuitGame_Clicked();
        }
    }

    UFUNCTION()
    private void OnBtn_Settings_Clicked()
    {
        Log("---------------UPauseMenu::OnBtn_Settings_Clicked");
        ViewUtil::ShowWnd(GameMainWndName::SettingMenu);
        Hide();
    }

    UFUNCTION()
    private void OnBtn_BackToLobby_Clicked()
    {
        ViewUtil::ShowWndBack(GameMainWndName::CommonVerifyPopup, FOnFinishAsyncCreateAndShowGameMainWnd(this, n"OnFinishCreateBackToLobbyWnd"));
    }

    UFUNCTION()
    private void OnFinishCreateBackToLobbyWnd(UWndBase ConfirmWnd)
    {
        auto CommonVerifyPopup = Cast<UCommonVerifyPopup>(ConfirmWnd);
        if(IsValid(CommonVerifyPopup))
        {
            FCommonVerifyPopupData Data;
            Data.TitleText = NeonL10N::GetCodeText("PauseMenu_ConfirmBackToLobby_Title");
            CommonVerifyPopup.SetData(Data);
            CommonVerifyPopup.OnEnter.AddUFunction(this, n"BacktoLobby");
            CommonVerifyPopup.OnCancel.AddUFunction(this, n"OnVerifyCancelHandle");
        }
    }

    UFUNCTION()
    private void BacktoLobby()
    {
        Hide();
        //退出房间请求
        if(UNeonClientSysMgr::Get() !=nullptr && UNeonClientSysMgr::Get().NeonRoomMgrSys != nullptr)
        {
            UC2SLeaveRoomMsgObject Data = Cast<UC2SLeaveRoomMsgObject>(NewObject(this, UC2SLeaveRoomMsgObject));
            UNeonClientSysMgr::Get().NeonRoomMgrSys.RequestC2SLeaveRoomMsg(Data);
            Log("UPauseMenu OnBtn_BackToLobby_Clicked RequestC2SLeaveRoomMsg");
        }
        TSoftObjectPtr<UWorld> Level = DTConfigUtil::GetLevelByName(n"L_SplashScreen");
        Gameplay::OpenLevelBySoftObjectPtr(Level);
    }

    UFUNCTION()
    private void OnBtn_QuitGame_Clicked()
    {
        if(ClientSysMgr.IsInLobbySceneNow())
        {
            System::QuitGame(nullptr, EQuitPreference::Quit, false);
        }
        else
        {
            ViewUtil::ShowWndBack(GameMainWndName::CommonVerifyPopup, FOnFinishAsyncCreateAndShowGameMainWnd(this, n"OnFinishCreateQuitGameWnd"));
        }
    }

    UFUNCTION()
    private void OnFinishCreateQuitGameWnd(UWndBase ConfirmWnd)
    {
        auto CommonVerifyPopup = Cast<UCommonVerifyPopup>(ConfirmWnd);
        if(IsValid(CommonVerifyPopup))
        {
            FCommonVerifyPopupData Data;
            Data.TitleText = NeonL10N::GetCodeText("PauseMenu_ConfirmQuitGame_Title");
            CommonVerifyPopup.SetData(Data);
            CommonVerifyPopup.OnEnter.AddUFunction(this, n"OnConfirmQuitGame");
            CommonVerifyPopup.OnCancel.AddUFunction(this, n"OnVerifyCancelHandle");
        }
    }

    UFUNCTION()
    private void OnConfirmQuitGame()
    {
        System::QuitGame(nullptr, EQuitPreference::Quit, false);
    }

    UFUNCTION()
    void OnVerifyCancelHandle()
    {
        ViewUtil::HideWnd(GameMainWndName::CommonVerifyPopup);
    }
}