// 天赋页面主控类
class UTalentWidget: UWndBase
{
    private ULoopScrollBox ListSkill;
    private UCommonBackBtn BtnBack;
    private UTalentMode WBP_Role_TalentMode;
    private UTalentDataSystem TalentDataSys = nullptr;

    UFUNCTION(BlueprintOverride)
    void OnCreated()
    {
        ListSkill = Cast<ULoopScrollBox>(UMGWidget.FindChildWidget(n"ListSkill"));
        BtnBack = Cast<UCommonBackBtn>(UMGWidget.FindChildWidget(n"BtnBack"));
        WBP_Role_TalentMode = Cast<UTalentMode>(UMGWidget.FindChildWidget(n"WBP_Role_TalentMode"));

        
    }

    UFUNCTION(BlueprintOverride)
    void OnShow()
    {
        ShowTalentTab();
        BindEvents();
        TalentDataSys = UNeonClientSysMgr::Get().TalentDataSys;
        if (!IsValid(TalentDataSys))
		{
			Log("UNeonShopItemWidget::Construct TalentDataSys is null");
            return;
		}
        InitData();

    }

    UFUNCTION(BlueprintOverride)
    void OnHide()
    {
        UnBindEvents();
        ViewUtil::HideWnd(GameMainWndName::CommonPageTabPanel);
    }

    void ShowTalentTab()
    {
        UCommonPageTabPanelWndData TabPanelWndData = Cast<UCommonPageTabPanelWndData>(ViewUtil::GetOrCreateWndData(GameMainWndName::CommonPageTabPanel));
        if (IsValid(TabPanelWndData))
        {
            TabPanelWndData.SetCurrentGroup(ECommonPageTabGroup::RoleSystem);
            TabPanelWndData.SetCurrentWndName(GameMainWndName::Talent);
        }

        ViewUtil::ShowWnd(GameMainWndName::CommonPageTabPanel);
    }

    UFUNCTION()
    void OnTalentDataChanged()
    {
        ListSkill.RefreshAllItems();
    }

    UFUNCTION(BlueprintOverride)
    void OnReceiveInputActionWithTag(FGameplayTag InputTag)
    {
        if (InputTag == GameplayTags::UI_Action_Escape)
        {
            OnBtnBackClicked();
        }
    }

    UFUNCTION()
    void OnBtnBackClicked()
    {
        Hide();
        ViewUtil::ShowWnd(GameMainWndName::GameStartLobby);
    }

    UFUNCTION()
    void OnTalentClick()
    {
        Hide();
        auto MainWndMgr = UNeonClientSysMgr::Get().GameMainWndMgr;
        MainWndMgr.ShowWndAsync(GameMainWndName::PrepareHall);  
    }


    UFUNCTION()
    void OnTalentHovered()
    {

    }


    UFUNCTION()
    void OnTalentUnHovered()
    {
    }
 
    private void InitData()
    {
        if (ListSkill != nullptr)
        {
            ListSkill.SetItemCount(TalentDataSys.GroupedByCondition.Num() - 1);
        }
    }

    // 刷新技能列表项
    UFUNCTION()
    void UpdateSkillListItem(UWidget Item, int32 InIndex)
    {
        UTalentHeroItem TalentItem = Cast<UTalentHeroItem>(Item);
        if (!IsValid(TalentItem)) return;
        FConditionGroupTalents GroupTalents = TalentDataSys.GetTalentGroupedByTalentTableCfg(InIndex + 1);
        TalentItem.SetData(GroupTalents.Talents[0],GroupTalents.Talents[1]);


        FTalentInfo TalentInfo1;
        TalentDataSys.TalentId2TalentInfo.Find(GroupTalents.Talents[0].TalentId, TalentInfo1);

        FTalentInfo TalentInfo2;
        TalentDataSys.TalentId2TalentInfo.Find(GroupTalents.Talents[1].TalentId, TalentInfo2);
        TalentItem.SetState(TalentInfo1.TalentState >= 1,TalentInfo2.TalentState >= 1);
    }

    void BindEvents()
    {
        ViewUtil::BindLoopScrollBox(ListSkill, this, n"UpdateSkillListItem");
        ViewUtil::BindBtnClick(BtnBack, this, n"OnBtnBackClicked");
        if (IsValid(TalentDataSys))
        {
            TalentDataSys.UpgradeTalentDataEvent.AddUFunction(this, n"OnTalentDataChanged");
        }
    }

    void UnBindEvents()
    {
        ViewUtil::UnbindLoopScrollBox(ListSkill, this, n"UpdateSkillListItem");
        ViewUtil::UnbindBtnClick(BtnBack, this, n"OnBtnBackClicked");
        if (IsValid(TalentDataSys))
        {
            TalentDataSys.UpgradeTalentDataEvent.Unbind(this, n"OnTalentDataChanged");
        }
    }

}