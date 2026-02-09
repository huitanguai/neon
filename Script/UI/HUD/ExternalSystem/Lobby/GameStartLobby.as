class UGameStartLobby : UWndBase
{
    UButton BtnRole;
    UButton BtnRoom;
    UButton BtnTask;
    UButton BtnWarehouse;
    UButton BtnShop;
    UButton BtnWeapon;
    UButton BtnProduction;
    UButton BtnEdit;
    UCommonTextBlock TxtName;
    UCommonTextBlock TxtMoney;
    UCommonTextBlock TxtBtnRoom;
    UCommonTextBlock TxtBtnTask;
    UCommonTextBlock TxtBtnWarehouse;
    UCommonTextBlock TxtBtnShop;
    UCommonTextBlock TxtBtnWeapon;
    UCommonTextBlock TxtBtnProduction;

    UWidgetAnimation AnimStart;

    TMap<int32, FName> IndexToUIName;
    
    FGameplayMessageListenerHandle OnModifyPlayerNameH;

    FLinearColor HoveredColor;
    FLinearColor UnHoveredColor;

    UHallTaskPanel HallTaskPanel;

    UFUNCTION(BlueprintOverride)
    void OnCreated()
    {
        BtnRole = Cast<UButton>(UMGWidget.FindChildWidget(n"BtnRole"));
        BtnRoom = Cast<UButton>(UMGWidget.FindChildWidget(n"BtnRoom"));
        BtnTask = Cast<UButton>(UMGWidget.FindChildWidget(n"BtnTask"));
        BtnWarehouse = Cast<UButton>(UMGWidget.FindChildWidget(n"BtnWarehouse"));
        BtnShop = Cast<UButton>(UMGWidget.FindChildWidget(n"BtnShop"));
        BtnWeapon = Cast<UButton>(UMGWidget.FindChildWidget(n"BtnWeapon"));
        BtnProduction = Cast<UButton>(UMGWidget.FindChildWidget(n"BtnProduction"));
        BtnEdit = Cast<UButton>(UMGWidget.FindChildWidget(n"BtnEdit"));
        TxtName = Cast<UCommonTextBlock>(UMGWidget.FindChildWidget(n"TxtName"));
        TxtMoney = Cast<UCommonTextBlock>(UMGWidget.FindChildWidget(n"TxtMoney"));
        TxtBtnRoom = Cast<UCommonTextBlock>(UMGWidget.FindChildWidget(n"TxtBtnRoom"));
        TxtBtnTask = Cast<UCommonTextBlock>(UMGWidget.FindChildWidget(n"TxtBtnTask"));
        TxtBtnWarehouse = Cast<UCommonTextBlock>(UMGWidget.FindChildWidget(n"TxtBtnWarehouse"));
        TxtBtnShop = Cast<UCommonTextBlock>(UMGWidget.FindChildWidget(n"TxtBtnShop"));
        TxtBtnWeapon = Cast<UCommonTextBlock>(UMGWidget.FindChildWidget(n"TxtBtnWeapon"));
        TxtBtnProduction = Cast<UCommonTextBlock>(UMGWidget.FindChildWidget(n"TxtBtnProduction"));

        BtnRole.OnClicked.AddUFunction(this, n"OnBtnRoleClick");
        BtnRoom.OnClicked.AddUFunction(this, n"OnBtnRoomClick");
        BtnRoom.OnHovered.AddUFunction(this, n"OnBtnRoomHovered");
        BtnRoom.OnUnhovered.AddUFunction(this, n"OnBtnRoomUnHovered");
        BtnTask.OnClicked.AddUFunction(this, n"OnBtnTaskClick");
        BtnTask.OnHovered.AddUFunction(this, n"OnBtnTaskHovered");
        BtnTask.OnUnhovered.AddUFunction(this, n"OnBtnTaskUnHovered");
        BtnWarehouse.OnClicked.AddUFunction(this, n"OnBtnWarehouseClick");
        BtnWarehouse.OnHovered.AddUFunction(this, n"OnBtnWarehouseHovered");
        BtnWarehouse.OnUnhovered.AddUFunction(this, n"OnBtnWarehouseUnHovered");
        BtnShop.OnClicked.AddUFunction(this, n"OnBtnShopClick");
        BtnShop.OnHovered.AddUFunction(this, n"OnBtnShopHovered");
        BtnShop.OnUnhovered.AddUFunction(this, n"OnBtnShopUnHovered");
        BtnWeapon.OnClicked.AddUFunction(this, n"OnBtnWeaponClick");
        BtnWeapon.OnHovered.AddUFunction(this, n"OnBtnWeaponHovered");
        BtnWeapon.OnUnhovered.AddUFunction(this, n"OnBtnWeaponUnHovered");
        BtnProduction.OnClicked.AddUFunction(this, n"OnBtnProductionClick");
        BtnProduction.OnHovered.AddUFunction(this, n"OnBtnProductionHovered");
        BtnProduction.OnUnhovered.AddUFunction(this, n"OnBtnProductionUnHovered");
        BtnEdit.OnClicked.AddUFunction(this, n"OnBtnEditClick");

        IndexToUIName.Empty();
        IndexToUIName.Add(1, GameMainWndName::PrepareHall);
        IndexToUIName.Add(3, GameMainWndName::Depot);
        IndexToUIName.Add(4, GameMainWndName::Shop);
        IndexToUIName.Add(5, GameMainWndName::WeaponPage);
        IndexToUIName.Add(6, GameMainWndName::RolePage);
        IndexToUIName.Add(7, GameMainWndName::ProductionPage);

        HoveredColor = DTConfigUtil::GetLinearColorByName(n"TextHoverColor");
        UnHoveredColor = DTConfigUtil::GetLinearColorByName(n"TextUnHoverColor");

        UUMGExtUserWidget WBP_Home_GroupTask = Cast<UUMGExtUserWidget>(UMGWidget.FindChildWidget(n"WBP_Home_GroupTask"));
        if(IsValid(WBP_Home_GroupTask))
        {
            HallTaskPanel = Cast<UHallTaskPanel>(UNeonClientSysMgr::Get().UIMgr.CreateWndFromChildUserWidget(UHallTaskPanel.Get(), WBP_Home_GroupTask));
        }
    }

    UFUNCTION(BlueprintOverride)
    void OnShow()
    {
        Neon::SetConsoleVariableBoolForce("r.RayTracing.Enable", true);
        //初始化大厅角色
        auto CharDataSubSystem = UNeonClientSysMgr::Get().NeonCharDataSys;
        CharDataSubSystem.UpdateOnRoleIndexChanged(); // 将模型显示出来

        OnModifyPlayerNameH = UGameplayMessageSubsystem::Get().RegisterListener(GameplayTags::Event_Login_ModifyPlayerName, this, n"OnModifyPlayerName", FS2CModifyPlayerNameMsgData());

        auto LoginSys = UNeonClientSysMgr::Get().LoginSys;
        TxtName.SetText(Text::Conv_StringToText(LoginSys.PlayerName));

        UNeonClientSysMgr::Get().UIDataObserveSys.AddListenerWithDataType(EUIDataEventType::eMainPlayerMoneyChanged, this, n"_OnMoneyDataChange");

        // ViewUtil::SetActive(WBP_Common_InputPopup, false);

        UMGWidget.bIsFocusable = true;
        HallTaskPanel.Show();
    }

    UFUNCTION(BlueprintOverride)
    void OnHide()
    {
        UGameplayMessageSubsystem::Get().UnregisterListener(OnModifyPlayerNameH);

        UNeonClientSysMgr::Get().UIDataObserveSys.RemoveListenerWithDataType(EUIDataEventType::eMainPlayerMoneyChanged, this);

        HallTaskPanel.Hide();
    }

    UFUNCTION(BlueprintOverride)
    void OnPreDestroy()
    {
        HallTaskPanel.HideAndDestroy(true);
    }

    UFUNCTION()
    void OnBtnRoomClick() { OnEntrySelect(BtnRoom, 1); }
    UFUNCTION()
    void OnBtnTaskClick() { Error("暂未实现!!!"); }
    UFUNCTION()
    void OnBtnWarehouseClick() { OnEntrySelect(BtnWarehouse, 3); }
    UFUNCTION()
    void OnBtnShopClick() { OnEntrySelect(BtnShop, 4); }
    UFUNCTION()
    void OnBtnWeaponClick() { OnEntrySelect(BtnWeapon, 5); }
    UFUNCTION()
    void OnBtnRoleClick()  { OnEntrySelect(BtnRole, 6); }
    UFUNCTION()
    void OnBtnProductionClick() { OnEntrySelect(BtnProduction, 7); }
    UFUNCTION()
    void OnBtnEditClick()
    {
        FCommonInputPopupData PopupData;
        PopupData.ListenerObject = this;
        PopupData.BtnEnterFunc = n"OnInputPopupEnter";
        PopupData.BtnBackFunc = n"OnInputPopupBack";
        ClientGameUitls::ShowCommonInputPopup(PopupData);
    }
    UFUNCTION()
    void OnBtnRoomHovered() { TxtBtnRoom.SetColorAndOpacity(HoveredColor); }
    UFUNCTION()
    void OnBtnRoomUnHovered() { TxtBtnRoom.SetColorAndOpacity(UnHoveredColor); }
    UFUNCTION()
    void OnBtnTaskHovered() { TxtBtnTask.SetColorAndOpacity(HoveredColor); }
    UFUNCTION()
    void OnBtnTaskUnHovered() { TxtBtnTask.SetColorAndOpacity(UnHoveredColor); }
    UFUNCTION()
    void OnBtnWarehouseHovered() { TxtBtnWarehouse.SetColorAndOpacity(HoveredColor); }
    UFUNCTION()
    void OnBtnWarehouseUnHovered() { TxtBtnWarehouse.SetColorAndOpacity(UnHoveredColor); }
    UFUNCTION()
    void OnBtnShopHovered() { TxtBtnShop.SetColorAndOpacity(HoveredColor); }
    UFUNCTION()
    void OnBtnShopUnHovered() { TxtBtnShop.SetColorAndOpacity(UnHoveredColor); }
    UFUNCTION()
    void OnBtnWeaponHovered() { TxtBtnWeapon.SetColorAndOpacity(HoveredColor); }
    UFUNCTION()
    void OnBtnWeaponUnHovered() { TxtBtnWeapon.SetColorAndOpacity(UnHoveredColor); }
    UFUNCTION()
    void OnBtnProductionHovered() { TxtBtnProduction.SetColorAndOpacity(HoveredColor); }
    UFUNCTION()
    void OnBtnProductionUnHovered() { TxtBtnProduction.SetColorAndOpacity(UnHoveredColor); }

    UFUNCTION()
    void OnInputPopupEnter(FText InInput)
    {
        auto LoginSys = UNeonClientSysMgr::Get().LoginSys;
        if(IsValid(LoginSys) && !InInput.IsEmptyOrWhitespace())
        {
            auto MesgObj = NewObject(this, UC2SModifyPlayerNameMsgObject);
            MesgObj.SetNickName(InInput.ToString());
            ClientGameUitls::SendPbMesgToGameServer(MesgObj);
        }
    }

    UFUNCTION()
    void OnInputPopupBack(FText InInput)
    {
    }

    UFUNCTION()
    void OnEntrySelect(UWidget InItem, int32 InIndex)
    {
        FName ShowUIName = IndexToUIName.Contains(InIndex) ? IndexToUIName[InIndex] : FName();
        
        if(!ShowUIName.IsNone())
        {
            Hide();
            auto MainWndMgr = UNeonClientSysMgr::Get().GameMainWndMgr;
            MainWndMgr.ShowWndAsync(ShowUIName);  
        }
    }

    UFUNCTION()
    void OnModifyPlayerName(FGameplayTag InTag, const FS2CModifyPlayerNameMsgData& InData)
    {
        if(InData.ErrorCode == 0)
        {
            TxtName.SetText(Text::Conv_StringToText(InData.NickName));
        } 
    }

    UFUNCTION()
	private void _OnMoneyDataChange(int32 IntMoneyType, int32 MoneyCount)
    {
        auto eMoneyType = EMoneyType(IntMoneyType);
        if(eMoneyType == EMoneyType::Common)
        {
            TxtMoney.SetText(FText::AsNumber(MoneyCount, FNumberFormattingOptions())); 
        }
    }
}