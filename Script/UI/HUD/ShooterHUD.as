class UShooterHUD : UWndBase
{
    private UNeonSkillCDWidgetBase SkillQ;
    private UNeonSkillCDWidgetBase SkillE;
    private UNeonSkillCDWidgetBase SkillZ;

    UFUNCTION(BlueprintOverride)
    private void OnCreated()
    {
        Log("UShooterHUD.OnCreated!!!!!");

        SkillQ = Cast<UNeonSkillCDWidgetBase>(UMGWidget.FindChildWidget(n"WBP_NormalSkillCDBase_Q"));
        SkillE = Cast<UNeonSkillCDWidgetBase>(UMGWidget.FindChildWidget(n"WBP_NormalSkillCDBase_E"));
        SkillZ = Cast<UNeonSkillCDWidgetBase>(UMGWidget.FindChildWidget(n"WBP_UltiSkillCDBase_Z"));

        SkillQ.SetVisibility(ESlateVisibility::Collapsed);
        SkillE.SetVisibility(ESlateVisibility::Collapsed);
        SkillZ.SetVisibility(ESlateVisibility::Collapsed);
        
    }

    UFUNCTION(BlueprintOverride)
    private void OnShow()
    {
        Log("UShooterHUD.OnShow!!!!!");
    }

    UFUNCTION(BlueprintOverride)
    private void OnHide()
    {
        Log("UShooterHUD.OnHide!!!!!");
    }

    UFUNCTION(BlueprintOverride)
    private void OnPreDestroy()
    {
        
    }

    void OnReceiveSkillInfoFromServer()
    {
        SkillQ.SetVisibility(ESlateVisibility::SelfHitTestInvisible);
        SkillE.SetVisibility(ESlateVisibility::SelfHitTestInvisible);
        SkillZ.SetVisibility(ESlateVisibility::SelfHitTestInvisible);

        SkillQ.InitSkillCDWidget();
        SkillE.InitSkillCDWidget();
        SkillZ.InitSkillCDWidget();
    }


}