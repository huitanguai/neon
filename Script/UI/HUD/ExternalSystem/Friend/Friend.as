

class UFriend: UUserWidget
{
	UPROPERTY(BindWidget)
	private UButton BtnAdd;
	UPROPERTY(BindWidget)
	private ULoopAutoSizeScrollBox LoopScrollFriendsList;
	
	private UNeonFriendMgrSubsystem FriendMgrSys = nullptr;

	UFUNCTION(BlueprintOverride)
    void Construct()
    {
		FriendMgrSys = UNeonClientSysMgr::Get().FriendMgrSys;
		if(!IsValid(FriendMgrSys))
		{
			Log("UFriend::OnShow FriendMgrSys Is InValid");
            return;
		}
		FriendMgrSys.FriendChangeEvent.AddUFunction(this, n"OnFriendChange");

		BtnAdd.OnClicked.AddUFunction(this, n"OnBtnAddClick");

		LoopScrollFriendsList.OnRefreshItemByStep.AddUFunction(this, n"OnItemFreshed");
		LoopScrollFriendsList.SetItemCount(2);

		//int64 LocalPlayerId = UNeonClientSysMgr::Get().LoginSys.GetPlayerUUID();
		//Print(f"玩家id为：{LocalPlayerId}");
	}


	UFUNCTION()
	private void OnBtnAddClick()
	{
		ViewUtil::ShowWnd(GameMainWndName::FriendApplyList);
	}


	UFUNCTION()
	private void OnItemFreshed(UWidget InItem, int32 InIndex)
	{
		UFriendList FriendList = Cast<UFriendList>(InItem);
		if(!IsValid(FriendList)) return;
		if(InIndex == 0)
		{
			FriendList.SetData(true, FriendMgrSys.GetOnlineFriendInfoList());
		}
		else if(InIndex == 1)
		{
			FriendList.SetData(false, FriendMgrSys.GetOfflineFriendInfoList());
		}
	}

	UFUNCTION()
	private void OnFriendChange()
	{
		LoopScrollFriendsList.SetItemCount(2);
		LoopScrollFriendsList.RefreshAllItems();
	}

}
