

class UFriendInvitation: UWndBase
{

	UPROPERTY()
	private UCommonTextBlock PlayState;
	UPROPERTY()
	private UButton BtnSure;
	UPROPERTY()
	private UButton BtnCancel;
	
	private FFriendInvitationInfo FriendInvitationInfo;
	private UNeonFriendMgrSubsystem FriendMgrSys = nullptr;

	UFUNCTION(BlueprintOverride)
	private void OnCreated()
	{	
		PlayState = Cast<UCommonTextBlock>(UMGWidget.FindChildWidget(n"PlayState"));
		BtnSure = Cast<UButton>(UMGWidget.FindChildWidget(n"BtnSure"));
		BtnSure.OnClicked.AddUFunction(this, n"OnBtnSureClick");
		BtnCancel = Cast<UButton>(UMGWidget.FindChildWidget(n"BtnCancel"));
		BtnCancel.OnClicked.AddUFunction(this, n"OnBtnCancelClick");

		UMGWidget.bIsFocusable = false;
        RegisterUIInputActionByTag(GameplayTags::UI_Action_Accept);
		RegisterUIInputActionByTag(GameplayTags::UI_Action_Refuse);
	}

	UFUNCTION(BlueprintOverride)
	private void OnShow()
	{	
		FriendMgrSys = UNeonClientSysMgr::Get().FriendMgrSys;
		if(!IsValid(FriendMgrSys))
		{
			Log("UFriendInvitation::OnShow FriendMgrSys Is InValid");
            return;
		}

		System::SetTimerByName(this, n"HideInvitationWnd", 15, false);
	}

	UFUNCTION(BlueprintOverride)
	void OnHide()
	{

	}

	UFUNCTION()
    void HideInvitationWnd()
    {
       ViewUtil::HideWnd(GameMainWndName::FriendInvitation);
    }

	void SetData(FFriendInvitationInfo InFriendInvitationInfo)
	{
		FriendInvitationInfo = InFriendInvitationInfo;
	}

	void AcceptInvitation()
	{
		FriendMgrSys.RequestReplyFriendInvitation(FriendInvitationInfo, true);
		ViewUtil::HideWnd(GameMainWndName::FriendInvitation);
	}

	void RefuseInvitation()
	{
		FriendMgrSys.RequestReplyFriendInvitation(FriendInvitationInfo, false);
		ViewUtil::HideWnd(GameMainWndName::FriendInvitation);
	}

	UFUNCTION()
	private void OnBtnSureClick()
	{
		AcceptInvitation();
	}

	UFUNCTION()
	private void OnBtnCancelClick()
	{
		RefuseInvitation();
	}

	UFUNCTION(BlueprintOverride)
	private void OnReceiveInputActionWithTag(FGameplayTag InputTag)
	{
		if (InputTag == GameplayTags::UI_Action_Accept)
		{
			AcceptInvitation();
		}
		else if (InputTag == GameplayTags::UI_Action_Refuse)
		{
			RefuseInvitation();
		}
	}

}
