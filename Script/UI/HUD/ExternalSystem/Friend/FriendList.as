

class UFriendList : UUserWidget
{
	UPROPERTY(BindWidget)
	private UButton BtnFoldState;
	UPROPERTY(BindWidget)
	private UCommonActivatableWidgetSwitcher ImgArrow;
	UPROPERTY(BindWidget)
	private UCommonTextBlock TxtOnlineStatus;
	UPROPERTY(BindWidget)
	private UDynamicEntryBox ListFriends;
	
	bool bFold = false;

	UFUNCTION(BlueprintOverride)
    void Construct()
    {
		BtnFoldState.OnClicked.AddUFunction(this, n"OnBtnFoldStateClick");
	}

	void SetData(bool InIsOnline, TArray<FFriendInfo> FriendInfos)
	{
		if(InIsOnline)
		{
			TxtOnlineStatus.SetText(NeonL10N::GetCodeText("OnlineFriend"));
			SetIsFold(false);
		}
		else
		{
			TxtOnlineStatus.SetText(NeonL10N::GetCodeText("OfflineFriend"));
			//离线状态默认折叠
			SetIsFold(true);
		}

		ListFriends.Reset();
		for(int i = 0; i< FriendInfos.Num(); i++)
		{
			UFriendListItem Item = Cast<UFriendListItem>(ListFriends.CreateEntry());
			if(IsValid(Item))
			{
				Item.SetData(FriendInfos[i]);
			}
		}
	}

	private void SetIsFold(bool InFold)
	{
		bFold = InFold;
		if(InFold)
		{
			ImgArrow.SetActiveWidgetIndex(1);
			ListFriends.SetVisibility(ESlateVisibility::Collapsed);
		}
		else
		{
			ImgArrow.SetActiveWidgetIndex(0);
			ListFriends.SetVisibility(ESlateVisibility::Visible);
		}
	}


	UFUNCTION()
	private void OnBtnFoldStateClick()
	{
		SetIsFold(!bFold);
	}

}
