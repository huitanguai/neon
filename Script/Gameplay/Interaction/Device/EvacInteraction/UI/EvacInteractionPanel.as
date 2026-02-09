class UEvacInteractionPanel : UInteractionPanelBase_AS
{
    UPROPERTY(BindWidget)
    UCanvasPanel CheckPlayerClip;

    UPROPERTY(BindWidget)
    UCommonTextBlock MsgText;
    

    FName EvacRowName = n"Evac";
    
    void Next() override
    {
        int32 Tmp = CurrentStep + 1;
        int32 Len = WidgetSwitcher.GetNumWidgets();
        bIsComplete = Tmp >= Len;

        Super::Next();
    }

    void SetMsgText(FText Msg)
    {
        MsgText.SetText(Msg);
    }
}