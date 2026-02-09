class ULogin_CreateUser : UWndBase
{
    const int32 MinNickNameCharCount = GlobalCfgUtil::GlobalConfigSystemParam.NicknameMinLength;
    const int32 MaxNickNameCharCount = GlobalCfgUtil::GlobalConfigSystemParam.NicknameMaxLength;

    private UEditableTextBox InputUserName;
    private UButton BtnCreate;
    private UCommonTextBlock TxtBtnCreate;

    private FLinearColor TxtBtnCreateHoveredColor;
    private FLinearColor TxtBtnCreateUnHoveredColor;  

    UFUNCTION(BlueprintOverride)
    private void OnCreated()
    {
        InputUserName = Cast<UEditableTextBox>(UMGWidget.FindChildWidget(n"InputUserName"));
        TxtBtnCreate = Cast<UCommonTextBlock>(UMGWidget.FindChildWidget(n"TxtBtnCreate"));

        BtnCreate = Cast<UButton>(UMGWidget.FindChildWidget(n"BtnCreate"));
        BtnCreate.OnClicked.AddUFunction(this, n"OnBtnCreateClicked");
        BtnCreate.OnHovered.AddUFunction(this, n"OnBtnCreateHovered");
        BtnCreate.OnUnhovered.AddUFunction(this, n"OnBtnCreateUnhovered");

        TxtBtnCreateHoveredColor = DTConfigUtil::GetLinearColorByName(n"TextHoverColor");
        TxtBtnCreateUnHoveredColor = DTConfigUtil::GetLinearColorByName(n"TextUnHoverColor");  

        UMGWidget.bIsFocusable = false;
        RegisterUIInputActionByTag(GameplayTags::UI_Action_Confirm);
    }

    UFUNCTION(BlueprintOverride)
    private void OnShow()
    {
        InputUserName.SetText(FText());

        // HUDUtil::ShowMouseAndFocusWidget(this.UMGWidget);

        InputUserName.SetFocus();
    }

    UFUNCTION(BlueprintOverride)
    private void OnHide()
    {
    }
        
    UFUNCTION()
    private void OnBtnCreateHovered()
    {
        TxtBtnCreate.SetColorAndOpacity(TxtBtnCreateHoveredColor);
    }

    UFUNCTION()
    private void OnBtnCreateUnhovered()
    {
        TxtBtnCreate.SetColorAndOpacity(TxtBtnCreateUnHoveredColor);
    }

    UFUNCTION(BlueprintOverride)
    private void OnReceiveInputActionWithTag(FGameplayTag InputTag)
    {
        if(InputTag == GameplayTags::UI_Action_Confirm)
        {
            OnBtnCreateClicked();
        }
    }

    UFUNCTION()
    private void OnBtnCreateClicked()
    {
        FText InUserName = InputUserName.GetText();
        if(InUserName.IsEmptyOrWhitespace())
        {
            ClientGameUitls::ShowCommonTips(NeonL10N::GetCodeText("Mesg_NickNameInputIsEmpty"));
            return;
        }

        auto StrUserName = InUserName.ToString();
        auto CharNum = NeonMisc::GetStrUtf8CharLen(StrUserName);

        Log(f"Login_CreateUser.InputUserName:'{StrUserName}', Len:{StrUserName.Len()}, strLen({String::Len(StrUserName)}), CharLen:{CharNum}");
        if(CharNum < MinNickNameCharCount)
        {
            ClientGameUitls::ShowCommonTips(NeonL10N::GetCodeText("Mesg_NickNameTooShort"));
            return;
        }
        else if(CharNum > MaxNickNameCharCount)
        {
            ClientGameUitls::ShowCommonTips(NeonL10N::GetCodeText("Mesg_NickNameTooLong"));
            return;
        }

        auto MesgObj = NewObject(this, UC2SCreateAccountRoleMsgObject);
        MesgObj.SetNickName(StrUserName);
        ClientGameUitls::SendPbMesgToGameServer(MesgObj);
    }
}