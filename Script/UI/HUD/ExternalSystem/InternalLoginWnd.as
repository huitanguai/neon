class UInternalLoginWnd : UWndBase
{
    private UEditableTextBox InputUserName;

    UFUNCTION(BlueprintOverride)
    private void OnCreated()
    {
        InputUserName = Cast<UEditableTextBox>(UMGWidget.FindChildWidget(n"InputUserName"));
        InputUserName.OnTextCommitted.AddUFunction(this, n"_OnComfirmInputUserName");

        auto BtnLogin = Cast<UButton>(UMGWidget.FindChildWidget(n"BtnLogin"));
        BtnLogin.OnClicked.AddUFunction(this, n"_OnLoginBtnClicked");

        UMGWidget.bIsFocusable = false;
        RegisterUIInputActionByTag(GameplayTags::UI_Action_Confirm);
    }

    UFUNCTION(BlueprintOverride)
    private void OnShow()
    {
        InputUserName.SetFocus();
        ULoginServerMgrSubSystem ServerMgr = UNeonClientSysMgr::Get().NeonLoginServerSys;
        FString RecentAccount = ServerMgr.GetRecentAccount();
        if (!RecentAccount.IsEmpty())
        {
            InputUserName.SetText(FText::FromString(RecentAccount));
        }
        else
        {
            InputUserName.SetText(FText());
        }
    }

    UFUNCTION(BlueprintOverride)
    private void OnHide()
    {
    }

    UFUNCTION(BlueprintOverride)
    private void OnPreDestroy()
    {   
    }

    UFUNCTION(BlueprintOverride)
    private void OnReceiveInputActionWithTag(FGameplayTag InputTag)
    {
        if(InputTag == GameplayTags::UI_Action_Confirm)
        {
            _OnLoginBtnClicked();
        }
    }

    UFUNCTION()
    private void _OnComfirmInputUserName(const FText&in NewText, ETextCommit eCommitType)
    {
        if(eCommitType == ETextCommit::OnEnter)
        {
            _OnLoginBtnClicked();
        }  
    }

    UFUNCTION()
    private void _OnLoginBtnClicked()
    {
        FText AccountText = InputUserName.GetText();
        if(AccountText.IsEmptyOrWhitespace())
        {
            return;
        }

        FString AccountStr = AccountText.ToString();
        ULoginServerMgrSubSystem ServerMgr = UNeonClientSysMgr::Get().NeonLoginServerSys;
        ServerMgr.SaveRecentAccount(AccountStr);

        auto LoginSys = UNeonClientSysMgr::Get().LoginSys;
        LoginSys.RequestInternalLogin(AccountStr);
    }
}