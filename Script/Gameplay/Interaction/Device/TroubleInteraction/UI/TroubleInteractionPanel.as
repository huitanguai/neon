class UTroubleInteractionPanel : UInteractionPanelBase_AS
{
    void Next() override
    {
        int32 Tmp = CurrentStep + 1;
        int32 Len = WidgetSwitcher.GetNumWidgets();
        bIsComplete = Tmp >= Len;

        Super::Next();
    }
}