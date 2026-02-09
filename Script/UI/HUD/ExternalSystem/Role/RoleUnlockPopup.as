class URoleUnlockPopup : UWndBase
{
    private UButton BtnClose;

    private UImage ImgRole;
    private UCommonTextBlock TxtRoleName;
    private UCommonTextBlock TxtRoleInfo;

    private UImage ImgSkill01; //主技能/Q技能图标
    private UImage ImgSkill02; //辅助技能/E技能图标
    private UImage ImgSkill03; //被动技能图标

    UFUNCTION(BlueprintOverride)
    void OnCreated()
    {
        BtnClose = Cast<UButton>(UMGWidget.FindChildWidget(n"BtnClose"));
        ImgRole = Cast<UImage>(UMGWidget.FindChildWidget(n"ImgRole"));
        TxtRoleName = Cast<UCommonTextBlock>(UMGWidget.FindChildWidget(n"TxtRoleName"));
        TxtRoleInfo = Cast<UCommonTextBlock>(UMGWidget.FindChildWidget(n"TxtRoleInfo"));
        ImgSkill01 = Cast<UImage>(UMGWidget.FindChildWidget(n"ImgSkill01"));
        ImgSkill02 = Cast<UImage>(UMGWidget.FindChildWidget(n"ImgSkill02"));
        ImgSkill03 = Cast<UImage>(UMGWidget.FindChildWidget(n"ImgSkill03"));
    }

    UFUNCTION(BlueprintOverride)
    void OnShow()
    {
        BtnClose.OnClicked.AddUFunction(this, n"OnBtnCloseClick");

        URoleUnlockPopupWndData PopupWndData = Cast<URoleUnlockPopupWndData>(ViewUtil::GetOrCreateWndData(GameMainWndName::RoleUnlockPopup));
        if (!IsValid(PopupWndData))
        {
            return;
        }

        // 若当前为空，尝试从队列取出
        if (PopupWndData.CurrentRoleID <= 0)
        {
            if (!PopupWndData.TryDequeueNext())
            {
                return;
            }
        }

        UpdatePopupContent(PopupWndData.CurrentRoleID);
    }

    UFUNCTION(BlueprintOverride)
    void OnHide()
    {
        if (IsValid(BtnClose))
        {
            BtnClose.OnClicked.Unbind(this, n"OnBtnCloseClick");
        }
    }

    UFUNCTION()
    void OnBtnCloseClick()
    {
        URoleUnlockPopupWndData PopupWndData = Cast<URoleUnlockPopupWndData>(ViewUtil::GetOrCreateWndData(GameMainWndName::RoleUnlockPopup));
        if (IsValid(PopupWndData) && PopupWndData.TryDequeueNext())
        {
            // 还有下一项，直接刷新内容继续展示
            UpdatePopupContent(PopupWndData.CurrentRoleID);
            return;
        }

        if (IsValid(PopupWndData))
        {
            PopupWndData.Reset();
        }
        Hide();
    }

    // 刷新弹窗内容
    private void UpdatePopupContent(int32 RoleID)
    {
        if (RoleID <= 0) return;

        FTableCfg_Item RoleItemCfg = DTConfigUtil::GetItemCfgByID(RoleID);
        if (IsValid(ImgRole))
        {
            FName UIResID = RoleItemCfg.LargeIcon.IsNone() ? RoleItemCfg.SmallIcon : RoleItemCfg.LargeIcon;
            WidgetFunc::SetImageBrushByUIResID(ImgRole, UIResID, true);
        }
        if (IsValid(TxtRoleName))
        {
            TxtRoleName.SetText(RoleItemCfg.Name);
        }
        if (IsValid(TxtRoleInfo))
        {
            TxtRoleInfo.SetText(RoleItemCfg.DetailedDesc);
        }

        FNeonHeroConfig HeroCfg = DTConfigUtil::GetHeroConfigByID(RoleID);

        int32 QSkillID = HeroCfg.ReplaceableSkillIDs.Num() > 0 ? HeroCfg.ReplaceableSkillIDs[0] : -1;
        if (IsValid(ImgSkill01) && QSkillID > 0)
        {
            FNeonHeroSkillData SkillCfg = DTConfigUtil::GetNormalSkillCfgByID(QSkillID);
            ImgSkill01.SetBrushFromSoftTexture(SkillCfg.SkillCommonData.SkillIcon);
        }

        if (IsValid(ImgSkill02) && HeroCfg.CoreSkillID > 0)
        {
            FNeonHeroSkillData CoreCfg = DTConfigUtil::GetNormalSkillCfgByID(HeroCfg.CoreSkillID);
            ImgSkill02.SetBrushFromSoftTexture(CoreCfg.SkillCommonData.SkillIcon);
        }

        int32 PassiveSkillID = HeroCfg.PassiveSkillIDs.Num() > 0 ? HeroCfg.PassiveSkillIDs[0] : -1;
        if (IsValid(ImgSkill03) && PassiveSkillID > 0)
        {
            FNeonHeroSkillData PassiveCfg = DTConfigUtil::GetNormalSkillCfgByID(PassiveSkillID);
            ImgSkill03.SetBrushFromSoftTexture(PassiveCfg.SkillCommonData.SkillIcon);
        }
    }
}