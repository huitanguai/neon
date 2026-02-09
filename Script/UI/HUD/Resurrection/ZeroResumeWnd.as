class UZeroResumeWnd: UWndBase
{
    UZeroResumeHUD_as ZeroResumeWidget;

    UFUNCTION(BlueprintOverride)
    void OnCreated()
    {
        ZeroResumeWidget = Cast<UZeroResumeHUD_as>(UMGWidget);
    }

    UFUNCTION(BlueprintOverride)
    void OnShow()
    {
         APlayerController PlayerCController =  ZeroResumeWidget.GetOwningPlayer();
        if(IsValid(PlayerCController)) PlayerCController.OnPossessedPawnChanged.AddUFunction(this,   n"OnPossessedPawnChangedEvent");
        auto ThisWndData = Cast<UZeroResumeWndData>(WndData);
        if (ThisWndData != nullptr)
        {
            ZeroResumeWidget.OnStartReviveCD(ThisWndData.Payload);
        }
    }

    UFUNCTION(BlueprintOverride)
    void OnHide()
    {
        APlayerController PlayerCController =  ZeroResumeWidget.GetOwningPlayer();
        if(IsValid(PlayerCController)) PlayerCController.OnPossessedPawnChanged.Unbind(this,   n"OnPossessedPawnChangedEvent");
    }
        

    UFUNCTION()
    void OnPossessedPawnChangedEvent(APawn OldPawn,  APawn NewPawn)
    {
        if(!IsValid(NewPawn)) return;
        
        Hide();     
    }
};