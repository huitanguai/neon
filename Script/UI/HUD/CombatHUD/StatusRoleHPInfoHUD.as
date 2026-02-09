class UStatusRoleHPInfoHUD_as : UUserWidget
{

    UPROPERTY(BindWidgetAnim)
    UWidgetAnimation AnimStart;

    UPROPERTY(BindWidget)
    UNeonCombatHudEP_as WBP_EP;

    UPROPERTY(BindWidget)
    UNeonCombatHudHP_as WBP_HP;

    UPROPERTY(BindWidget)
    UCombatCureItemHud_as WBP_ItemHud;

    UPROPERTY(BindWidget)
    UCombatCureItemHud_as WBP_ItemHud_1;

    UPROPERTY(BindWidget)
    UNeonCombatHUDBuffList_as WBP_Status_RoleBuffList_1;

    UPROPERTY(BindWidget)
    UNeonCombatHUDBuffList_as WBP_Status_RoleBuffList;

    void PlayShowAnimation()
    {
        StopAllAnimations();
        SetVisibility(ESlateVisibility::SelfHitTestInvisible);
        PlayAnimation(AnimStart);
        // WBP_EP.PlayAnimation(WBP_EP.AnimEpStart);
        WBP_HP.PlayAnimation(WBP_HP.AnimHPStart);
        WBP_ItemHud.PlayAnimation(WBP_ItemHud.AnimItemHudStart);
        WBP_ItemHud_1.PlayAnimation(WBP_ItemHud_1.AnimItemHudStart);
        ShowRoleBuffer();
    }

    void PlayHideAnimation()
    {
        PlayAnimation(AnimStart, 0.0, 1, EUMGSequencePlayMode::Reverse);
        // WBP_EP.PlayAnimation(WBP_EP.AnimEpStart, 0.0, 1, EUMGSequencePlayMode::Reverse);
        WBP_HP.PlayAnimation(WBP_HP.AnimHPStart, 0.0, 1, EUMGSequencePlayMode::Reverse, 1);
        WBP_ItemHud.PlayAnimation(WBP_ItemHud.AnimItemHudStart, 0.0, 1, EUMGSequencePlayMode::Reverse);
        WBP_ItemHud_1.PlayAnimation(WBP_ItemHud_1.AnimItemHudStart, 0.0, 1, EUMGSequencePlayMode::Reverse);
        HideRoleBuffer();
    }

    void ShowRoleBuffer()
    {
        ACharacter Pawn = HUDUtil::GetLocalPlayerCharacterByWorld(GetWorld());
	    ULyraHealthComponent LHComp = ULyraHealthComponent::FindHealthComponent(Pawn);
        if(IsValid(LHComp) && LHComp.GetRemainingDownCount() <= 0 && !LHComp.IsDowned())
        {
            if(WBP_Status_RoleBuffList_1.ListBuff.GetNumEntries() == 0)
            {
                WBP_Status_RoleBuffList_1.ListBuff.CreateEntry();
            }
            if(WBP_Status_RoleBuffList.ListBuff.GetNumEntries() == 0)
            {
                WBP_Status_RoleBuffList.ListBuff.CreateEntry();
            }
            WBP_Status_RoleBuffList.SetVisibility(ESlateVisibility::SelfHitTestInvisible);
            WBP_Status_RoleBuffList_1.SetVisibility(ESlateVisibility::SelfHitTestInvisible);
            WBP_Status_RoleBuffList.SetBuffPercent(0);
            WBP_Status_RoleBuffList_1.SetBuffPercent(0);            
        }
        else
        {
            HideRoleBuffer();
        }
    }

    void HideRoleBuffer()
    {
        // WBP_Status_RoleBuffList.ListBuff.Reset(true)
        WBP_Status_RoleBuffList.SetVisibility(ESlateVisibility::Collapsed);
        WBP_Status_RoleBuffList_1.SetVisibility(ESlateVisibility::Collapsed);
    }

};