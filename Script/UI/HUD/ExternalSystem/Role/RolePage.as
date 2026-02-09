// 角色页面主控类
class URolePage : UWndBase
{
    // 角色详情相关控件
    private UImage ImgRole;
    private UCommonTextBlock TxtRoleName;
    private URichTextBox TxtRoleInfo;
    private UCanvasPanel FrameLock; // 角色锁定框
    private UCanvasPanel FrameDefault;  // 已装备角色框
    private UButton BtnName;

    // 角色列表
    private ULoopAutoSizeScrollBox ListMerchantTab;

    // 角色技能按钮
    private URoleSkillButton WBPSkillEquip01; // 主技能
    private URoleSkillButton WBPSkillEquip02; // 辅助技能
    private URoleSkillButton WBPSkillEquip03; // 被动技能

    private ULoopScrollBox ListSkill;
    private UCanvasPanel FrameListSkill;
    private UHorizontalBox HBoxSkillTips; // 提示装备可替换技能（无功能仅展示）

    // 页面操作按钮：返回、状态切换器（解锁/装备/已装备）、解锁按钮、装备按钮
    private UCommonBackBtn BtnBack;
    private UCommonActivatableWidgetSwitcher SwitcherStage;
    private UButton BtnUnlock;
    private UButton BtnInstall;

    // 两个用于长按交互的动画：按下时立即播放，动画结束时判定是否触发动作
    private UWidgetAnimation AnimUnlock;
    private UWidgetAnimation AnimInstall;
    private UWidgetAnimation AnimReset;

    private UNeonRoleDataSubsystem RoleDataSys;

    private TArray<int32> AllRoleIDs;

    int32 SelectedHeroID = -1;          // 当前选择的角色
    int32 PendingUnlockSkillHeroID = -1; // 待解锁技能所属角色
    int32 PendingUnlockSkillID = -1;     // 待解锁技能ID

    // 长按状态标记：按下开始播放动画，抬起时取消。仅当动画播放结束且仍在按下时执行操作。
    private bool bIsUnlockHolding = false;
    private bool bIsInstallHolding = false;

    // 技能列表状态
    private ESkillCategory SelectedSkillCategory = ESkillCategory::Replacable;
    private TArray<int32> SkillListIDs;

    private UTalentDataSystem TalentDataSys = nullptr;

    UFUNCTION(BlueprintOverride)
    void OnCreated()
    {
        ImgRole = Cast<UImage>(UMGWidget.FindChildWidget(n"ImgRole"));
        TxtRoleName = Cast<UCommonTextBlock>(UMGWidget.FindChildWidget(n"TxtRoleName"));
        TxtRoleInfo = Cast<URichTextBox>(UMGWidget.FindChildWidget(n"TxtRoleInfo"));
        FrameLock = Cast<UCanvasPanel>(UMGWidget.FindChildWidget(n"FrameLock"));
        FrameDefault = Cast<UCanvasPanel>(UMGWidget.FindChildWidget(n"FrameDefault"));
        BtnName = Cast<UButton>(UMGWidget.FindChildWidget(n"BtnName"));

        ListMerchantTab = Cast<ULoopAutoSizeScrollBox>(UMGWidget.FindChildWidget(n"ListMerchantTab"));
        WBPSkillEquip01 = Cast<URoleSkillButton>(UMGWidget.FindChildWidget(n"WBPSkillEquip01"));
        WBPSkillEquip02 = Cast<URoleSkillButton>(UMGWidget.FindChildWidget(n"WBPSkillEquip02"));
        WBPSkillEquip03 = Cast<URoleSkillButton>(UMGWidget.FindChildWidget(n"WBPSkillEquip03"));
        ListSkill = Cast<ULoopScrollBox>(UMGWidget.FindChildWidget(n"ListSkill"));
        FrameListSkill = Cast<UCanvasPanel>(UMGWidget.FindChildWidget(n"FrameListSkill"));
        HBoxSkillTips = Cast<UHorizontalBox>(UMGWidget.FindChildWidget(n"HBoxSkillTips"));

        BtnBack = Cast<UCommonBackBtn>(UMGWidget.FindChildWidget(n"BtnBack"));
        SwitcherStage = Cast<UCommonActivatableWidgetSwitcher>(UMGWidget.FindChildWidget(n"SwitcherStage"));
        BtnUnlock = Cast<UButton>(UMGWidget.FindChildWidget(n"BtnUnlock"));
        BtnInstall = Cast<UButton>(UMGWidget.FindChildWidget(n"BtnInstall"));

        AnimUnlock = UMGWidget.GetAnimationByName(n"AnimUnlock");
        AnimInstall = UMGWidget.GetAnimationByName(n"AnimInstall");
        AnimReset = UMGWidget.GetAnimationByName(n"AnimReset");

        UMGWidget.bIsFocusable = false;
        RegisterUIInputActionByTag(GameplayTags::UI_Action_Escape);
    }

    UFUNCTION(BlueprintOverride)
    void OnShow()
    {
        auto ClientSysMgr = UNeonClientSysMgr::Get();
        RoleDataSys = ClientSysMgr.NeonRoleSkillDataSys;
        ClientSysMgr.UIDataObserveSys.AddListenerWithDataType(EUIDataEventType::eMainPlayerMoneyChanged, this, n"OnMoneyDataChange");

        BindEvents();
        RefreshRoleListData(true);
        UpdateRoleDetail(SelectedHeroID);
        ShowPageTab();
        TalentDataSys = ClientSysMgr.TalentDataSys;
        TalentDataSys.RequestTalentInitDataFromServer();
    }

    UFUNCTION(BlueprintOverride)
    void OnHide()
    {
        UnBindEvents();
        ViewUtil::HideWnd(GameMainWndName::CommonPageTabPanel);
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
    void OnBtnNameHovered()
    {
        if (IsRoleUnlocked(SelectedHeroID))
        {
            return;
        }

        FUnlockItemHoverTipsFrameData HoverTipData;
        bool bHasUnlockData = false;
        if (IsValid(RoleDataSys))
        {
            bHasUnlockData = RoleDataSys.GetRoleUnlockConditionData(SelectedHeroID, HoverTipData);
        }

        if (!bHasUnlockData)
        {
            HoverTipData.CustomTitle = DTConfigUtil::GetItemCfgByID(SelectedHeroID).Name;
            HoverTipData.CustomDesc = NeonL10N::GetCodeText("RoleUnlockTips");

            FItemUnlockDetailsData ItemDetail;
            ItemDetail.DetailsType = EItemUnlockDetailsType::Currency;
            ItemDetail.DetailsTitle = FText::AsNumber(DTConfigUtil::GetItemCfgByID(SelectedHeroID).BaseCoinValue, FNumberFormattingOptions());
            HoverTipData.ItemUnlockDetailsArr.Add(ItemDetail);
        }

        ClientGameUitls::ShowCommonHoverTipsFrame(HoverTipData);
    }

    UFUNCTION()
    void OnBtnNameUnhovered()
    {
        ClientGameUitls::HideCommonHoverTipsFrame();
    }

    void UpdateRoleInfo()
    {
        UpdateRoleDetail(SelectedHeroID);
    }

    private void RefreshRoleListData(bool bResetSelection = false)
    {
        if (IsValid(RoleDataSys))
        {
            AllRoleIDs = RoleDataSys.GetSortedAllRoleIDs();
        }
        else
        {
            AllRoleIDs.Empty();
        }

        int32 EquippedHeroID = IsValid(RoleDataSys) ? RoleDataSys.GetSelectedHeroID() : -1;

        if (bResetSelection || SelectedHeroID <= 0)
        {
            SelectedHeroID = EquippedHeroID > 0 ? EquippedHeroID : (AllRoleIDs.Num() > 0 ? AllRoleIDs[0] : -1);
        }

        if (ListMerchantTab != nullptr)
        {
            ListMerchantTab.SetItemCount(AllRoleIDs.Num());
        }

        RefreshRoleTabSelection();
    }

    private bool IsRoleUnlocked(int32 RoleID) const
    {
        if (RoleID <= 0) return false;
        if (IsValid(RoleDataSys))
        {
            if (RoleID == RoleDataSys.GetSelectedHeroID()) return true;
            return RoleDataSys.IsRoleUnlocked(RoleID);
        }
        return false;
    }

    // 刷新角色Tab列表项
    UFUNCTION()
    void UpdateRoleTabItem(UWidget Item, int32 InIndex)
    {
        URoleTab RoleTab = Cast<URoleTab>(Item);
        if (!IsValid(RoleTab)) return;
        if (InIndex < 0 || InIndex >= AllRoleIDs.Num()) return;

        int32 RoleID = AllRoleIDs[InIndex];
        auto ItemCfg = DTConfigUtil::GetItemCfgByID(RoleID);

        bool bIsUnlocked = IsRoleUnlocked(RoleID);
        bool bIsEquipped = IsValid(RoleDataSys) ? (RoleID == RoleDataSys.GetSelectedHeroID()) : false;

        RoleTab.SetData(RoleID, ItemCfg.SmallIcon, bIsUnlocked, bIsEquipped);
        RoleTab.SetSelectState(RoleID == SelectedHeroID);
        // 列表刷新会重复调用，先解绑再绑定，避免多次触发
        RoleTab.OnClickAtRoleTabItem.Unbind(this, n"OnRoleTabClicked");
        RoleTab.OnClickAtRoleTabItem.AddUFunction(this, n"OnRoleTabClicked");
    }

    UFUNCTION()
    void OnRoleTabClicked(URoleTab Item, int32 RoleID)
    {
        SetSelectedRole(RoleID);
    }

    private void SetSelectedRole(int32 RoleID)
    {
        if (RoleID <= 0 || RoleID == SelectedHeroID) return;
        SelectedHeroID = RoleID;
        RefreshRoleTabSelection();
        UpdateRoleDetail(SelectedHeroID);
    }

    private void RefreshRoleTabSelection()
    {
        if (ListMerchantTab == nullptr) return;
        TArray<UWidget> UserWidgetArr = ListMerchantTab.GetCanvasPanel().GetAllChildren();
        for (auto& Tmp : UserWidgetArr)
        {
            URoleTab TabItem = Cast<URoleTab>(Tmp);
            if (IsValid(TabItem))
            {
                TabItem.SetSelectState(TabItem.GetRoleID() == SelectedHeroID);
            }
        }
    }



    // 刷新右侧详情区域
    private void UpdateRoleDetail(int32 RoleID)
    {
        if (RoleID <= 0) return;
        auto ItemCfg = DTConfigUtil::GetItemCfgByID(RoleID);
        TxtRoleName.SetText(ItemCfg.Name);
        TxtRoleInfo.SetText(ItemCfg.DetailedDesc);

        if (ImgRole != nullptr)
        {
            FName UIResID = ItemCfg.LargeIcon.IsNone() ? ItemCfg.SmallIcon : ItemCfg.LargeIcon;
            WidgetFunc::SetImageBrushByUIResID(ImgRole, UIResID, true);
        }

        FNeonHeroConfig HeroCfg = DTConfigUtil::GetHeroConfigByID(RoleID);
        UpdateSkillEquipArea(HeroCfg);
        UpdateActionButtons(RoleID);
    }

    // 更新技能装备区（三个技能按钮 + 列表）
    private void UpdateSkillEquipArea(const FNeonHeroConfig& HeroCfg)
    {
        UpdateSkillEquipButtons(HeroCfg);

        if (!IsRoleUnlocked(SelectedHeroID))
        {
            if (IsValid(WBPSkillEquip01)) WBPSkillEquip01.SetSelected(false);
            if (IsValid(WBPSkillEquip02)) WBPSkillEquip02.SetSelected(false);
            if (IsValid(WBPSkillEquip03)) WBPSkillEquip03.SetSelected(false);

            if (IsValid(FrameListSkill))
            {
                ViewUtil::SetActive(FrameListSkill, false);
            }
            if (IsValid(HBoxSkillTips))
            {
                ViewUtil::SetActive(HBoxSkillTips, false);
            }
            return;
        }

        SetSkillCategory(SelectedSkillCategory, HeroCfg);
    }

    private void UpdateSkillEquipButtons(const FNeonHeroConfig& HeroCfg)
    {
        // 可替换技能按钮（Q）
        if (IsValid(WBPSkillEquip01))
        {
            int32 ReplaceableSkillID = 0;
            if (IsValid(RoleDataSys))
            {
                ReplaceableSkillID = RoleDataSys.GetEquippedOrDefaultQSkillID(SelectedHeroID);
            }
            else if (HeroCfg.ReplaceableSkillIDs.Num() > 0)
            {
                ReplaceableSkillID = HeroCfg.ReplaceableSkillIDs[0];
            }

            TSoftObjectPtr<UTexture2D> ReplaceableIcon;
            if (ReplaceableSkillID > 0)
            {
                ReplaceableIcon = DTConfigUtil::GetNormalSkillCfgByID(ReplaceableSkillID).SkillCommonData.SkillIcon;
            }

            WBPSkillEquip01.SetIcon(ReplaceableIcon);
            WBPSkillEquip01.SetTipText(FText::FromString("Q"), true); // 先硬编码，后期接入改键位设置
            WBPSkillEquip01.SetInteractable(true);
            WBPSkillEquip01.SetSelected(SelectedSkillCategory == ESkillCategory::Replacable);
        }

        // Core 技能按钮
        if (IsValid(WBPSkillEquip02))
        {
            int32 CoreSkillID = HeroCfg.CoreSkillID;
            TSoftObjectPtr<UTexture2D> CoreIcon;
            if (CoreSkillID > 0)
            {
                CoreIcon = DTConfigUtil::GetNormalSkillCfgByID(CoreSkillID).SkillCommonData.SkillIcon;
            }
            WBPSkillEquip02.SetIcon(CoreIcon);
            WBPSkillEquip02.SetTipText(FText::FromString("E"), true); // 先硬编码，后期接入改键位设置
            WBPSkillEquip02.SetInteractable(true);
            WBPSkillEquip02.SetSelected(SelectedSkillCategory == ESkillCategory::Core);
        }

        // Passive 技能按钮
        if (IsValid(WBPSkillEquip03))
        {
            int32 PassiveSkillID = (HeroCfg.PassiveSkillIDs.Num() > 0) ? HeroCfg.PassiveSkillIDs[0] : 0;
            TSoftObjectPtr<UTexture2D> PassiveIcon;
            if (PassiveSkillID > 0)
            {
                PassiveIcon = DTConfigUtil::GetNormalSkillCfgByID(PassiveSkillID).SkillCommonData.SkillIcon;
            }
            WBPSkillEquip03.SetIcon(PassiveIcon);
            WBPSkillEquip03.SetTipText(FText::FromString(""), false);
            WBPSkillEquip03.SetInteractable(true);
            WBPSkillEquip03.SetSelected(SelectedSkillCategory == ESkillCategory::Passive);
        }
    }

    UFUNCTION()
    void OnSkillEquipButtonClicked(URoleSkillButton InBtn)
    {
        if (!IsRoleUnlocked(SelectedHeroID))
        {
            return;
        }

        FNeonHeroConfig HeroCfg = DTConfigUtil::GetHeroConfigByID(SelectedHeroID);
        if (InBtn == WBPSkillEquip01)
        {
            SetSkillCategory(ESkillCategory::Replacable, HeroCfg);
        }
        else if (InBtn == WBPSkillEquip02)
        {
            SetSkillCategory(ESkillCategory::Core, HeroCfg);
        }
        else if (InBtn == WBPSkillEquip03)
        {
            SetSkillCategory(ESkillCategory::Passive, HeroCfg);
        }
    }

    // 切换技能分类并刷新列表
    private void SetSkillCategory(ESkillCategory InCategory, const FNeonHeroConfig& HeroCfg)
    {
        SelectedSkillCategory = InCategory;

        if (IsValid(WBPSkillEquip01)) WBPSkillEquip01.SetSelected(SelectedSkillCategory == ESkillCategory::Replacable);
        if (IsValid(WBPSkillEquip02)) WBPSkillEquip02.SetSelected(SelectedSkillCategory == ESkillCategory::Core);
        if (IsValid(WBPSkillEquip03)) WBPSkillEquip03.SetSelected(SelectedSkillCategory == ESkillCategory::Passive);

        if (IsValid(FrameListSkill))
        {
            ViewUtil::SetActive(FrameListSkill, true);
        }
        if (IsValid(HBoxSkillTips))
        {
            ViewUtil::SetActive(HBoxSkillTips, SelectedSkillCategory == ESkillCategory::Replacable);
        }

        BuildSkillListIDs(HeroCfg);

        if (ListSkill != nullptr)
        {
            ListSkill.SetItemCount(SkillListIDs.Num());
        }
    }

    // 刷新技能列表项
    UFUNCTION()
    void UpdateSkillListItem(UWidget Item, int32 InIndex)
    {
        URoleSkillListItem SkillItem = Cast<URoleSkillListItem>(Item);
        if (!IsValid(SkillItem)) return;
        if (!SkillListIDs.IsValidIndex(InIndex)) return;

        int32 SkillID = SkillListIDs[InIndex];
        bool bOwned = true;
        bool bEquipped = (SelectedSkillCategory != ESkillCategory::Replacable);

        if (SelectedSkillCategory == ESkillCategory::Replacable)
        {
            bOwned = IsValid(RoleDataSys) ? RoleDataSys.IsSkillOwned(SelectedHeroID, SkillID) : false;
            int32 EquippedID = IsValid(RoleDataSys)
                ? RoleDataSys.GetEquippedOrDefaultQSkillID(SelectedHeroID)
                : (SkillListIDs.Num() > 0 ? SkillListIDs[0] : -1);
            bEquipped = (EquippedID == SkillID);
        }

        SkillItem.SetData(SkillID, false, bOwned, bEquipped);
        SkillItem.OnSkillListItemClickEvent.Unbind(this, n"OnSkillListItemClicked");
        SkillItem.SetInteractable(true);
        SkillItem.OnSkillListItemClickEvent.AddUFunction(this, n"OnSkillListItemClicked");
    }

    UFUNCTION()
    void OnSkillListItemClicked(URoleSkillListItem InItem)
    {
        if (!IsValid(InItem)) return;
        int32 SkillID = InItem.SkillID;
        if (SkillID <= 0) return;

        if (SelectedSkillCategory != ESkillCategory::Replacable)
        {
            ClientGameUitls::ShowCommonTips(FText::FromString("该技能不可替换"));
            return;
        }

        if (!IsValid(RoleDataSys)) return;

        if (!RoleDataSys.IsSkillOwned(SelectedHeroID, SkillID))
        {
            FText FailReason;
            bool bCanUnlock = RoleDataSys.CanUnlockSkill(SelectedHeroID, SkillID, FailReason);
            if (!bCanUnlock)
            {
                ClientGameUitls::ShowCommonTips(FailReason.IsEmptyOrWhitespace()
                    ? FText::FromString("暂不满足解锁条件")
                    : FailReason);
                return;
            }

            PendingUnlockSkillHeroID = SelectedHeroID;
            PendingUnlockSkillID = SkillID;
            ViewUtil::ShowWndBack(GameMainWndName::RolePayUnlockPopup, FOnFinishAsyncCreateAndShowGameMainWnd(this, n"OnFinishCreateSkillUnlockPopup"));
            return;
        }

        int32 EquippedID = RoleDataSys.GetEquippedQSkillID(SelectedHeroID);
        if (EquippedID == SkillID)
        {
            ClientGameUitls::ShowCommonTips(NeonL10N::GetCodeText("Equipment_SkillEquipped"));
            return;
        }

        RoleDataSys.EquipSkill(SelectedHeroID, SkillID);
        if (IsValid(ListSkill))
        {
            ListSkill.RefreshAllItems();
        }
        UpdateRoleDetail(SelectedHeroID);
    }

    UFUNCTION()
    void OnFinishCreateSkillUnlockPopup(UWndBase ConfirmWnd)
    {
        auto Popup = Cast<URolePayUnlockPopup>(ConfirmWnd);
        if (!IsValid(Popup)) return;

        FRolePayUnlockPopupData PopupData;
        PopupData.Currency = ""; // 占位
        PopupData.Value = DTConfigUtil::GetItemCfgByID(PendingUnlockSkillID).BaseCoinValue;
        PopupData.TitleText = FText::Format(NeonL10N::GetCodeText("RoleSkillUnlockTips"), DTConfigUtil::GetItemCfgByID(PendingUnlockSkillID).Name);
        PopupData.BtnEnterText = NeonL10N::GetCodeText("Common_Confirm");
        PopupData.BtnCancelText = NeonL10N::GetCodeText("Common_Back");

        Popup.SetData(PopupData);
        Popup.OnEnter.AddUFunction(this, n"OnConfirmUnlockSkill");
    }

    UFUNCTION()
    void OnConfirmUnlockSkill()
    {
        if (PendingUnlockSkillHeroID <= 0 || PendingUnlockSkillID <= 0) return;
        if (!IsValid(RoleDataSys)) return;

        RoleDataSys.AddOwnedQSkill(PendingUnlockSkillHeroID, PendingUnlockSkillID, true);

        PendingUnlockSkillHeroID = -1;
        PendingUnlockSkillID = -1;

        if (IsValid(ListSkill))
        {
            ListSkill.RefreshAllItems();
        }
        UpdateRoleDetail(SelectedHeroID);
    }

    // 根据角色状态刷新操作按钮与锁定/已装备框
    private void UpdateActionButtons(int32 RoleID)
    {
        bool bUnlocked = IsRoleUnlocked(RoleID);
        bool bEquipped = IsValid(RoleDataSys) ? (RoleID == RoleDataSys.GetSelectedHeroID()) : false;

        // 根据角色状态控制锁定框/已装备框显示
        // 未解锁 -> 显示锁定框；已装备 -> 显示已装备框；其余情况隐藏
        if (FrameLock != nullptr)
        {
            ViewUtil::SetActive(FrameLock, !bUnlocked);
        }
        if (FrameDefault != nullptr)
        {
            ViewUtil::SetActive(FrameDefault, bEquipped);
        }

        // 使用 SwitcherStage 切换按钮组显示状态：
        //  index 0 -> 显示“解锁”按钮
        //  index 1 -> 显示“装备”按钮
        //  index 2 -> 显示“已装备”状态（不可点击）
        if (SwitcherStage != nullptr)
        {
            int32 StageIndex = 0; // 0=解锁,1=装备,2=已装备
            if (bUnlocked)
            {
                StageIndex = bEquipped ? 2 : 1;
            }
            SwitcherStage.SetActiveWidgetIndex(StageIndex);
        }

        if (IsValid(BtnInstall))
        {
            BtnInstall.SetIsEnabled(!bEquipped);
        }
    }

    UFUNCTION()
    void OnBtnUnlockClicked()
    {
        if (SelectedHeroID <= 0) return;
        if (IsRoleUnlocked(SelectedHeroID)) return;

        if (!IsValid(RoleDataSys)) return;

        FText FailReason;
        if (!RoleDataSys.CanUnlockRole(SelectedHeroID, FailReason))
        {
            ClientGameUitls::ShowCommonTips(FailReason.IsEmptyOrWhitespace()
                ? FText::FromString("暂不满足解锁条件")
                : FailReason);
            return;
        }

        bool bUnlocked = RoleDataSys.UnlockRole(SelectedHeroID);
        if (!bUnlocked)
        {
            ClientGameUitls::ShowCommonTips(FText::FromString("解锁失败"));
            return;
        }

        URoleUnlockPopupWndData PopupWndData = Cast<URoleUnlockPopupWndData>(ViewUtil::GetOrCreateWndData(GameMainWndName::RoleUnlockPopup));
        if (IsValid(PopupWndData))
        {
            // 入队：支持一次解锁多个角色时连续展示
            PopupWndData.EnqueueRole(SelectedHeroID);
        }
        ViewUtil::ShowWnd(GameMainWndName::RoleUnlockPopup);

        RefreshRoleListData(false);
        UpdateRoleDetail(SelectedHeroID);
    }

    UFUNCTION()
    void OnBtnUnlockPressed()
    {
        if (SelectedHeroID <= 0) return;
        if (IsRoleUnlocked(SelectedHeroID)) return;

        // 按下时立即标记为按住并开始播放解锁动画（动画长度即长按判定时长）
        bIsUnlockHolding = true;
        PlayUnlockAnimation();
    }

    UFUNCTION()
    void OnBtnUnlockReleased()
    {
        if (!bIsUnlockHolding) return;
        bIsUnlockHolding = false;
        if (IsValid(AnimUnlock))
        {
            // 抬起时取消动画并解绑回调，表示用户未完成长按操作
            UMGWidget.UnbindAllFromAnimationFinished(AnimUnlock);
            UMGWidget.StopAnimation(AnimUnlock);
        }
    }

    UFUNCTION()
    void OnBtnInstallClicked()
    {
        if (SelectedHeroID <= 0) return;
        if (!IsRoleUnlocked(SelectedHeroID)) return;
        if (IsValid(RoleDataSys))
        {
            RoleDataSys.RequestSelectHeroByCfgID(SelectedHeroID);
        }
    }

    UFUNCTION()
    void OnBtnInstallPressed()
    {
        if (SelectedHeroID <= 0) return;
        if (!IsRoleUnlocked(SelectedHeroID)) return;

        // 按下时立即标记为按住并开始播放装备动画（动画结束且仍在按住时触发装备）
        bIsInstallHolding = true;
        PlayInstallAnimation();
    }

    UFUNCTION()
    void OnBtnInstallReleased()
    {
        if (!bIsInstallHolding) return;
        bIsInstallHolding = false;
        if (IsValid(AnimInstall))
        {
            // 抬起时取消动画并解绑回调，表示用户未完成长按操作
            UMGWidget.UnbindAllFromAnimationFinished(AnimInstall);
            UMGWidget.StopAnimation(AnimInstall);
        }
    }

    private void PlayUnlockAnimation()
    {
        if (!IsValid(AnimUnlock))
        {
            // 若动画未配置，直接执行完成回调（兼容性处理）
            OnUnlockAnimFinished();
            return;
        }

        UMGWidget.UnbindAllFromAnimationFinished(AnimUnlock);
        FWidgetAnimationDynamicEvent AnimFinishedDelegate;
        AnimFinishedDelegate.BindUFunction(this, n"OnUnlockAnimFinished");
        // 绑定动画完成回调并播放动画；回调处会根据 bIsUnlockHolding 决定是否触发解锁
        UMGWidget.BindToAnimationFinished(AnimUnlock, AnimFinishedDelegate);
        UMGWidget.PlayAnimation(AnimUnlock);
    }

    private void PlayInstallAnimation()
    {
        if (!IsValid(AnimInstall))
        {
            // 若动画未配置，直接执行完成回调（兼容性处理）
            OnInstallAnimFinished();
            return;
        }

        UMGWidget.UnbindAllFromAnimationFinished(AnimInstall);
        FWidgetAnimationDynamicEvent AnimFinishedDelegate;
        AnimFinishedDelegate.BindUFunction(this, n"OnInstallAnimFinished");
        // 绑定动画完成回调并播放动画；回调处会根据 bIsInstallHolding 决定是否触发装备
        UMGWidget.BindToAnimationFinished(AnimInstall, AnimFinishedDelegate);
        UMGWidget.PlayAnimation(AnimInstall);
    }

    UFUNCTION()
    void OnUnlockAnimFinished()
    {
        if (IsValid(AnimUnlock))
        {
            UMGWidget.UnbindAllFromAnimationFinished(AnimUnlock);
            UMGWidget.StopAnimation(AnimUnlock);
        }
        // 动画结束时如果仍处于按住状态，说明用户完成了长按，执行解锁逻辑
        if (bIsUnlockHolding)
        {
            bIsUnlockHolding = false;
            OnBtnUnlockClicked();
        }
        if(IsValid(AnimReset))
        {
            UMGWidget.PlayAnimation(AnimReset);
        }
    }

    UFUNCTION()
    void OnInstallAnimFinished()
    {
        if (IsValid(AnimInstall))
        {
            UMGWidget.UnbindAllFromAnimationFinished(AnimInstall);
            UMGWidget.StopAnimation(AnimInstall);
        }
        // 动画结束时如果仍处于按住状态，说明用户完成了长按，执行装备逻辑
        if (bIsInstallHolding)
        {
            bIsInstallHolding = false;
            OnBtnInstallClicked();
        }
        if(IsValid(AnimReset))
        {
            UMGWidget.PlayAnimation(AnimReset);
        }
    }

    UFUNCTION()
    void OnSelectedHeroChanged()
    {
        RefreshRoleListData(false);
        UpdateRoleDetail(SelectedHeroID);
    }

    UFUNCTION()
    void OnRoleSkillDataChanged()
    {
        if (IsValid(RoleDataSys))
        {
            SelectedHeroID = RoleDataSys.GetSelectedHeroID();
        }
        RefreshRoleListData(false);
        UpdateRoleDetail(SelectedHeroID);
    }

    // 按当前分类生成技能列表ID
    private void BuildSkillListIDs(const FNeonHeroConfig& HeroCfg)
    {
        SkillListIDs.Empty();
        if (SelectedSkillCategory == ESkillCategory::Replacable)
        {
            for (auto SkillID : HeroCfg.ReplaceableSkillIDs)
            {
                if (SkillID > 0) SkillListIDs.Add(SkillID);
            }
        }
        else if (SelectedSkillCategory == ESkillCategory::Core)
        {
            if (HeroCfg.CoreSkillID > 0)
            {
                SkillListIDs.Add(HeroCfg.CoreSkillID);
            }
        }
        else
        {
            for (auto SkillID : HeroCfg.PassiveSkillIDs)
            {
                if (SkillID > 0) SkillListIDs.Add(SkillID);
            }
        }
    }

    void BindEvents()
    {
        BtnName.OnHovered.AddUFunction(this, n"OnBtnNameHovered");
        BtnName.OnUnhovered.AddUFunction(this, n"OnBtnNameUnhovered");

        if (ListMerchantTab != nullptr)
        {
            ListMerchantTab.OnRefreshItemByStep.AddUFunction(this, n"UpdateRoleTabItem");
        }

        ViewUtil::BindLoopScrollBox(ListSkill, this, n"UpdateSkillListItem");
        ViewUtil::BindBtnClick(BtnBack, this, n"OnBtnBackClicked");

        if (IsValid(BtnUnlock))
        {
            // 长按交互：按下开始播放解锁动画，抬起取消
            BtnUnlock.OnPressed.AddUFunction(this, n"OnBtnUnlockPressed");
            BtnUnlock.OnReleased.AddUFunction(this, n"OnBtnUnlockReleased");
        }

        if (IsValid(BtnInstall))
        {
            // 长按交互：按下开始播放装备动画，抬起取消
            BtnInstall.OnPressed.AddUFunction(this, n"OnBtnInstallPressed");
            BtnInstall.OnReleased.AddUFunction(this, n"OnBtnInstallReleased");
        }

        if (IsValid(WBPSkillEquip01))
        {
            WBPSkillEquip01.OnSkillButtonClicked.AddUFunction(this, n"OnSkillEquipButtonClicked");
        }
        if (IsValid(WBPSkillEquip02))
        {
            WBPSkillEquip02.OnSkillButtonClicked.AddUFunction(this, n"OnSkillEquipButtonClicked");
        }
        if (IsValid(WBPSkillEquip03))
        {
            WBPSkillEquip03.OnSkillButtonClicked.AddUFunction(this, n"OnSkillEquipButtonClicked");
        }

        if (IsValid(RoleDataSys))
        {
            RoleDataSys.RoleDataChangedEvent.AddUFunction(this, n"OnRoleSkillDataChanged");
        }
    }

    void UnBindEvents()
    {
        if (ListMerchantTab != nullptr)
        {
            ListMerchantTab.OnRefreshItemByStep.Unbind(this, n"UpdateRoleTabItem");
        }

        ViewUtil::UnbindLoopScrollBox(ListSkill, this, n"UpdateSkillListItem");
        ViewUtil::UnbindBtnClick(BtnBack, this, n"OnBtnBackClicked");

        if (IsValid(BtnUnlock))
        {
            BtnUnlock.OnPressed.Unbind(this, n"OnBtnUnlockPressed");
            BtnUnlock.OnReleased.Unbind(this, n"OnBtnUnlockReleased");
        }

        if (IsValid(BtnInstall))
        {
            BtnInstall.OnPressed.Unbind(this, n"OnBtnInstallPressed");
            BtnInstall.OnReleased.Unbind(this, n"OnBtnInstallReleased");
        }

        if (IsValid(WBPSkillEquip01))
        {
            WBPSkillEquip01.OnSkillButtonClicked.Unbind(this, n"OnSkillEquipButtonClicked");
        }
        if (IsValid(WBPSkillEquip02))
        {
            WBPSkillEquip02.OnSkillButtonClicked.Unbind(this, n"OnSkillEquipButtonClicked");
        }
        if (IsValid(WBPSkillEquip03))
        {
            WBPSkillEquip03.OnSkillButtonClicked.Unbind(this, n"OnSkillEquipButtonClicked");
        }

        if (IsValid(RoleDataSys))
        {
            RoleDataSys.RoleDataChangedEvent.Unbind(this, n"OnRoleSkillDataChanged");
        }

        UNeonClientSysMgr::Get().UIDataObserveSys.RemoveListenerWithDataType(EUIDataEventType::eMainPlayerMoneyChanged, this);

        // 隐藏页面时确保解绑并停止所有相关动画，避免回调残留
        if (IsValid(AnimUnlock))
        {
            UMGWidget.UnbindAllFromAnimationFinished(AnimUnlock);
            UMGWidget.StopAnimation(AnimUnlock);
        }
        if (IsValid(AnimInstall))
        {
            UMGWidget.UnbindAllFromAnimationFinished(AnimInstall);
            UMGWidget.StopAnimation(AnimInstall);
        }
    }

    void ShowPageTab()
    {
        UCommonPageTabPanelWndData TabPanelWndData = Cast<UCommonPageTabPanelWndData>(ViewUtil::GetOrCreateWndData(GameMainWndName::CommonPageTabPanel));
        if (IsValid(TabPanelWndData))
        {
            TabPanelWndData.SetCurrentGroup(ECommonPageTabGroup::RoleSystem);
            TabPanelWndData.SetCurrentWndName(GameMainWndName::RolePage);
        }

        ViewUtil::ShowWnd(GameMainWndName::CommonPageTabPanel);
    }

}