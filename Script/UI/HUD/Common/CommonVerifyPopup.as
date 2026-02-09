
struct FCommonVerifyPopupData
{
    FText TitleText;
    FText BtnEnterText;
    FText BtnCancelText;
}

class UCommonVerifyPopup : UWndBase
{
    protected UButton BtnEnter;
    protected UButton BtnCancel;
    protected UCommonTextBlock TxtTitle;
    protected UCommonTextBlock TxtConfirm;
    protected UCommonTextBlock TxtCancel;

    FOnButtonClickedEvent OnEnter;
    FOnButtonClickedEvent OnCancel;

    UFUNCTION(BlueprintOverride)
    protected void OnCreated()
    {
        BtnEnter = Cast<UButton>(UMGWidget.FindChildWidget(n"BtnEnter"));
        BtnCancel = Cast<UButton>(UMGWidget.FindChildWidget(n"BtnCancel"));
        TxtTitle = Cast<UCommonTextBlock>(UMGWidget.FindChildWidget(n"TxtTitle"));
        TxtConfirm = Cast<UCommonTextBlock>(UMGWidget.FindChildWidget(n"TxtConfirm"));
        TxtCancel = Cast<UCommonTextBlock>(UMGWidget.FindChildWidget(n"TxtCancel"));

        BtnEnter.OnClicked.AddUFunction(this, n"OnBtnEnterClick");
        BtnCancel.OnClicked.AddUFunction(this, n"OnBtnCancelClick");
        UMGWidget.bIsFocusable = false;
        RegisterUIInputActionByTag(GameplayTags::UI_Action_Escape);
    }

    UFUNCTION(BlueprintOverride)
    protected void OnShow()
    {
        
    }

    UFUNCTION(BlueprintOverride)
    protected void OnHide()
    {
        OnEnter.Clear();

        if(OnCancel.IsBound())
        {
            auto TempDelegate = OnCancel;
            OnCancel = FOnButtonClickedEvent();
            TempDelegate.Broadcast();
        }
    }

    void SetData(const FCommonVerifyPopupData& InData)
    {
        TxtTitle.SetText(InData.TitleText.IsEmptyOrWhitespace() ? NeonL10N::GetCodeText("Common_ReadyOperator") : InData.TitleText);
        TxtConfirm.SetText(InData.BtnEnterText.IsEmptyOrWhitespace() ? NeonL10N::GetCodeText("Common_Confirm") : InData.BtnEnterText);
        TxtCancel.SetText(InData.BtnCancelText.IsEmptyOrWhitespace() ? NeonL10N::GetCodeText("Common_Back") : InData.BtnCancelText);
    }

    UFUNCTION(BlueprintOverride)
    private void OnReceiveInputActionWithTag(FGameplayTag InputTag)
	{
		if (InputTag == GameplayTags::UI_Action_Escape)
		{
			Log(f"UCommonVerifyPopup inputaction, Escape");
            Hide();	
		}
	}

    UFUNCTION()
    private void OnBtnEnterClick()
    {
        auto TempDelegate = OnEnter;
        OnEnter = FOnButtonClickedEvent();
        OnCancel.Clear();
        Hide();
        TempDelegate.Broadcast();
    }

    UFUNCTION()
    private void OnBtnCancelClick()
    {
        auto TempDelegate = OnCancel;
        OnCancel = FOnButtonClickedEvent();
        OnEnter.Clear();
        Hide();
        TempDelegate.Broadcast();
    }
}