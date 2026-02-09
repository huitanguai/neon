// 天赋页面主控类
class URecordWidget: UWndBase
{
    // private ULoopScrollBox ListSkill;
    // private UCommonBackBtn BtnBack;
    // private URecordMode WBP_Role_RecordMode;
    // private URecordDataSystem RecordDataSys = nullptr;

    // UFUNCTION(BlueprintOverride)
    // void OnCreated()
    // {
    //     ListSkill = Cast<ULoopScrollBox>(UMGWidget.FindChildWidget(n"ListSkill"));
    //     BtnBack = Cast<UCommonBackBtn>(UMGWidget.FindChildWidget(n"BtnBack"));
    //     WBP_Role_RecordMode = Cast<URecordMode>(UMGWidget.FindChildWidget(n"WBP_Role_RecordMode"));
    // }

    // UFUNCTION(BlueprintOverride)
    // void OnShow()
    // {
    //     ShowRecordTab();
    //     BindEvents();
    //     RecordDataSys = UNeonClientSysMgr::Get().RecordDataSys;
    //     if (!IsValid(RecordDataSys))
	// 	{
	// 		Log("UNeonShopItemWidget::Construct RecordDataSys is null");
    //         return;
	// 	}
    //     InitData();
    // }

    // UFUNCTION(BlueprintOverride)
    // void OnHide()
    // {
    //     UnBindEvents();
    //     ViewUtil::HideWnd(GameMainWndName::CommonPageTabPanel);
    // }

    // void ShowRecordTab()
    // {
    //     UCommonPageTabPanelWndData TabPanelWndData = Cast<UCommonPageTabPanelWndData>(ViewUtil::GetOrCreateWndData(GameMainWndName::CommonPageTabPanel));
    //     if (IsValid(TabPanelWndData))
    //     {
    //         TabPanelWndData.SetCurrentGroup(ECommonPageTabGroup::RoleSystem);
    //         TabPanelWndData.SetCurrentWndName(GameMainWndName::Record);
    //     }

    //     ViewUtil::ShowWnd(GameMainWndName::CommonPageTabPanel);
    // }

    // UFUNCTION()
    // void OnRecordDataChanged()
    // {
    //     ListSkill.RefreshAllItems();
    // }

    // UFUNCTION(BlueprintOverride)
    // void OnReceiveInputActionWithTag(FGameplayTag InputTag)
    // {
    //     if (InputTag == GameplayTags::UI_Action_Escape)
    //     {
    //         OnBtnBackClicked();
    //     }
    // }

    // UFUNCTION()
    // void OnBtnBackClicked()
    // {
    //     Hide();
    //     ViewUtil::ShowWnd(GameMainWndName::GameStartLobby);
    // }

    // UFUNCTION()
    // void OnRecordClick()
    // {
    //     Hide();
    //     auto MainWndMgr = UNeonClientSysMgr::Get().GameMainWndMgr;
    //     MainWndMgr.ShowWndAsync(GameMainWndName::PrepareHall);  
    // }


    // UFUNCTION()
    // void OnRecordHovered()
    // {

    // }


    // UFUNCTION()
    // void OnRecordUnHovered()
    // {
    // }
 
    // private void InitData()
    // {
    //     if (ListSkill != nullptr)
    //     {
    //         ListSkill.SetItemCount(RecordDataSys.GroupedByCondition.Num() - 1);
    //     }
    // }

    // // 刷新技能列表项
    // UFUNCTION()
    // void UpdateSkillListItem(UWidget Item, int32 InIndex)
    // {
    //     URecordHeroItem RecordItem = Cast<URecordHeroItem>(Item);
    //     if (!IsValid(RecordItem)) return;
    //     FConditionGroupRecords GroupRecords = RecordDataSys.GetRecordGroupedByRecordTableCfg(InIndex + 1);
    //     RecordItem.SetData(GroupRecords.Records[0],GroupRecords.Records[1]);


    //     FRecordInfo RecordInfo1;
    //     RecordDataSys.RecordId2RecordInfo.Find(GroupRecords.Records[0].RecordId, RecordInfo1);

    //     FRecordInfo RecordInfo2;
    //     RecordDataSys.RecordId2RecordInfo.Find(GroupRecords.Records[1].RecordId, RecordInfo2);
    //     RecordItem.SetState(RecordInfo1.RecordState >= 1,RecordInfo2.RecordState >= 1);
    // }

    // void BindEvents()
    // {
    //     ViewUtil::BindLoopScrollBox(ListSkill, this, n"UpdateSkillListItem");
    //     ViewUtil::BindBtnClick(BtnBack, this, n"OnBtnBackClicked");
    //     if (IsValid(RecordDataSys))
    //     {
    //         RecordDataSys.UpgradeRecordDataEvent.AddUFunction(this, n"OnRecordDataChanged");
    //     }
    // }

    // void UnBindEvents()
    // {
    //     ViewUtil::UnbindLoopScrollBox(ListSkill, this, n"UpdateSkillListItem");
    //     ViewUtil::UnbindBtnClick(BtnBack, this, n"OnBtnBackClicked");
    //     if (IsValid(RecordDataSys))
    //     {
    //         RecordDataSys.UpgradeRecordDataEvent.Unbind(this, n"OnRecordDataChanged");
    //     }
    // }

}