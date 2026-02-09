class UVerifyPopup : UUserWidget
{
    UPROPERTY(BindWidget)
    UButton BtnEnter;
    UPROPERTY(BindWidget)
    UButton BtnCancel;

    FOnButtonClickedEvent OnEnter;
    FOnButtonClickedEvent OnCancel;

    UFUNCTION(BlueprintOverride)
    void Construct()
    {
        BtnEnter.OnClicked.AddUFunction(this, n"OnBtnEnterClick");
        BtnCancel.OnClicked.AddUFunction(this, n"OnBtnCancelClick");
    }

    UFUNCTION(BlueprintOverride)
    void Destruct()
    {
        BtnEnter.OnClicked.Unbind(this, n"OnBtnEnterClick");
        BtnCancel.OnClicked.Unbind(this, n"OnBtnCancelClick");
    }

    UFUNCTION()
    void OnBtnEnterClick()
    {
        OnEnter.Broadcast();
    }

    UFUNCTION()
    void OnBtnCancelClick()
    {
        OnCancel.Broadcast();
    }
}