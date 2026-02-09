class UEquipmentInfoHUD_as : UUserWidget
{
    UPROPERTY(BindWidgetAnim)
    UWidgetAnimation Start_Vx;

    UPROPERTY(BindWidgetAnim)
    UWidgetAnimation Disappear_VX;

    UPROPERTY(BindWidgetAnim)
    UWidgetAnimation Anim3DEquipmentInfoStart;

    UPROPERTY(BindWidget)
    UCombatGrenadeHud_as WBP_Grenade;

    UPROPERTY(BindWidget)
    UCombatGrenadeHud_as WBP_GrenadeShadow;

    void PlayShowAnimation()
    {
        StopAllAnimations();
        SetVisibility(ESlateVisibility::SelfHitTestInvisible);
        PlayAnimation(Anim3DEquipmentInfoStart);
        WBP_Grenade.PlayAnimation(WBP_Grenade.AnimGrenadeStart);
        WBP_GrenadeShadow.PlayAnimation(WBP_GrenadeShadow.AnimGrenadeStart);
    }

    void PlayHideAnimation()
    {
        PlayAnimation(Anim3DEquipmentInfoStart, 0, 1, EUMGSequencePlayMode::Reverse, 1.0);
        WBP_Grenade.PlayAnimation(WBP_Grenade.AnimGrenadeStart, 0, 1, EUMGSequencePlayMode::Reverse, 1.0);
        WBP_GrenadeShadow.PlayAnimation(WBP_GrenadeShadow.AnimGrenadeStart, 0, 1, EUMGSequencePlayMode::Reverse, 1.0);
    }
};