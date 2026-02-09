event void FBtnAddClickEvent();

class UFriendApplyItem: UUserWidget
{
	UPROPERTY(BindWidget)
	private UButton BtnAdd;
	UPROPERTY(BindWidget)
	private UButton BtnPass;
	UPROPERTY(BindWidget)
	private UButton BtnReject;
	UPROPERTY(BindWidget)
	private UCommonTextBlock PlayName;
	UPROPERTY(BindWidget)
	private UCommonTextBlock PlayState;
	UPROPERTY(BindWidget)
	private UHorizontalBox HBoxBtn;

	private FFriendSearchInfo FriendSearchInfo;
	private int32 Index = -1;


	FBtnAddClickEvent BtnAddClickEvent;

	UFUNCTION(BlueprintOverride)
    void Construct()
	{
		BtnAdd.OnClicked.AddUFunction(this, n"OnBtnAddClick");

		BtnPass.OnClicked.AddUFunction(this, n"OnBtnPassClick");
		BtnReject.OnClicked.AddUFunction(this, n"OnBtnRejectClick");
	}
	

	void SetData(FFriendSearchInfo InSearchInfo)
	{
		FriendSearchInfo = InSearchInfo;
		HBoxBtn.SetVisibility(ESlateVisibility::Collapsed);
		BtnAdd.SetVisibility(ESlateVisibility::Visible);
		//ViewUtil::SetActive(HBoxBtn, false);
		//ViewUtil::SetActive(BtnAdd, true);
		PlayName.SetText(FText::FromString(InSearchInfo.PlayerName));
	}


	void SetData_Index(int32 InIndex)
	{
		UNeonFriendMgrSubsystem FriendMgrSys = UNeonClientSysMgr::Get().FriendMgrSys;
		if(!IsValid(FriendMgrSys))
		{
			Log("UFriendApplyItem::SetData : FriendMgrSys Is Null");
			return;
		}

		Index = InIndex;

		HBoxBtn.SetVisibility(ESlateVisibility::Visible);
		BtnAdd.SetVisibility(ESlateVisibility::Collapsed);
		//ViewUtil::SetActive(HBoxBtn, true);
		//ViewUtil::SetActive(BtnAdd, false);
		PlayName.SetText(FText::FromString(FriendMgrSys.GetApplyFriendInfoByIndex(Index).PlayerName));
		
	}

	
	UFUNCTION()
	void OnBtnAddClick()
	{
		UNeonFriendMgrSubsystem FriendMgrSys = UNeonClientSysMgr::Get().FriendMgrSys;
		FriendMgrSys.RequestAddFriendMsg(FriendSearchInfo.PlayerUUID, FriendSearchInfo.PlayerName);
		BtnAddClickEvent.Broadcast();
	}

	UFUNCTION()
	void OnBtnPassClick()
	{
		UNeonFriendMgrSubsystem FriendMgrSys = UNeonClientSysMgr::Get().FriendMgrSys;
		FApplyFriendInfo ApplyFriendInfo = FriendMgrSys.GetApplyFriendInfoByIndex(Index);
		FriendMgrSys.RequestReplyFriend(ApplyFriendInfo.PlayerUUID, true);
	}

	UFUNCTION()
	void OnBtnRejectClick()
	{
		UNeonFriendMgrSubsystem FriendMgrSys = UNeonClientSysMgr::Get().FriendMgrSys;
		FApplyFriendInfo ApplyFriendInfo = FriendMgrSys.GetApplyFriendInfoByIndex(Index);
		FriendMgrSys.RequestReplyFriend(ApplyFriendInfo.PlayerUUID, false);
	}

}
