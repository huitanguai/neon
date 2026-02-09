
class UFriendApplyList: UWndBase
{
	UPROPERTY()
	private UButton BtnSearch;
	UPROPERTY()
	private ULoopAutoSizeScrollBox LoopScrollApplyList;
	UPROPERTY()
	private UEditableTextBox TextBoxEnter;

	UPROPERTY()
	private UButton TabBtnAddFriends;
	UPROPERTY()
	private UButton TabBtnInvite;

	UPROPERTY()
	private UButton BtnClose;

	UNeonFriendMgrSubsystem FriendMgrSys = nullptr;
	private bool bBySearch = false;
	private FFriendSearchInfo SearchInfo;


	UFUNCTION(BlueprintOverride)
	private void OnCreated()
	{	
		BtnSearch = Cast<UButton>(UMGWidget.FindChildWidget(n"BtnSearch"));
		BtnSearch.OnClicked.AddUFunction(this, n"OnBtnSearchClick");
		LoopScrollApplyList = Cast<ULoopAutoSizeScrollBox>(UMGWidget.FindChildWidget(n"LoopScrollApplyList"));

		TextBoxEnter = Cast<UEditableTextBox>(UMGWidget.FindChildWidget(n"TextBoxEnter"));
		TextBoxEnter.OnTextCommitted.AddUFunction(this, n"OnTextCommited");

		TabBtnAddFriends = Cast<UButton>(UMGWidget.FindChildWidget(n"TabBtnAddFriends"));
		TabBtnAddFriends.OnClicked.AddUFunction(this, n"OnTabBtnAddFriendsClick");
		TabBtnInvite = Cast<UButton>(UMGWidget.FindChildWidget(n"TabBtnInvite"));
		TabBtnInvite.OnClicked.AddUFunction(this, n"OnTabBtnInviteClick");

		BtnClose = Cast<UButton>(UMGWidget.FindChildWidget(n"BtnClose"));
		BtnClose.OnClicked.AddUFunction(this, n"OnBtnCloseClick");

	}

	UFUNCTION(BlueprintOverride)
	private void OnShow()
	{	
		FriendMgrSys = UNeonClientSysMgr::Get().FriendMgrSys;
		if(!IsValid(FriendMgrSys))
		{
			Log("UFriendApplyList::OnShow FriendMgrSys Is InValid");
            return;
		}
		FriendMgrSys.ReceiveApplyFriendInfoEvent.AddUFunction(this, n"OnReceiveApplyFriendInfo");
		FriendMgrSys.FriendSearchEvent.AddUFunction(this, n"OnSearchFriend");

		LoopScrollApplyList.OnRefreshItemByStep.AddUFunction(this, n"OnItemFreshed");

		bBySearch = true;
	}

	UFUNCTION(BlueprintOverride)
	void OnHide()
	{
		FriendMgrSys.ReceiveApplyFriendInfoEvent.Unbind(this, n"OnReceiveApplyFriendInfo");
		FriendMgrSys.FriendSearchEvent.Unbind(this, n"OnSearchFriend");

		LoopScrollApplyList.OnRefreshItemByStep.Unbind(this, n"OnItemFreshed");
		LoopScrollApplyList.SetItemCount(0);
		LoopScrollApplyList.ReleaseAllItems();
	}

	UFUNCTION()
	private void OnItemFreshed(UWidget InItem, int32 InIndex)
	{
		UFriendApplyItem FriendApplyItem = Cast<UFriendApplyItem>(InItem);
		if(!IsValid(FriendApplyItem)) return;
		FriendApplyItem.BtnAddClickEvent.AddUFunction(this, n"OnItemBtnAddClick");
		if(bBySearch)
		{
			FriendApplyItem.SetData(SearchInfo);
		}
		else
		{
			FriendApplyItem.SetData_Index(InIndex);
		}

	}

	UFUNCTION()
	private void OnBtnSearchClick()
	{
		FString SearchName = TextBoxEnter.GetText().ToString();
		FriendMgrSys.RequestSearchFriendMsg(SearchName);
	}

	UFUNCTION()
	private void OnTabBtnAddFriendsClick()
	{
		bBySearch = true;
		TextBoxEnter.SetVisibility(ESlateVisibility::Visible);
		BtnSearch.SetVisibility(ESlateVisibility::Visible);
		LoopScrollApplyList.SetItemCount(0);
	}

	UFUNCTION()
	private void OnTabBtnInviteClick()
	{
		bBySearch = false;
		TextBoxEnter.SetVisibility(ESlateVisibility::Collapsed);
		BtnSearch.SetVisibility(ESlateVisibility::Collapsed);
		LoopScrollApplyList.SetItemCount(0);
		FriendMgrSys.RequestApplyFriendListMsg();
	}

	UFUNCTION()
	private void OnBtnCloseClick()
	{
		ViewUtil::HideWnd(GameMainWndName::FriendApplyList);
	}

	UFUNCTION()
	private void OnReceiveApplyFriendInfo()
	{
		if(!bBySearch)
		{
			LoopScrollApplyList.SetItemCount(FriendMgrSys.GetApplyFriendList().Num());
		}
		
	}

	UFUNCTION()
	private void OnSearchFriend(FFriendSearchInfo InSearchInfo)
	{
		if(bBySearch)
		{
			SearchInfo = InSearchInfo;
			LoopScrollApplyList.SetItemCount(1);
		}
	}

	UFUNCTION()
	private void OnItemBtnAddClick()
	{
		LoopScrollApplyList.SetItemCount(0);
	}

	UFUNCTION()
	private void OnTextCommited(const FText&in Text, ETextCommit CommitMethod)
	{
	}

}
