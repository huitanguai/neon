
class UFriendOptions: UWndBase
{
	UPROPERTY(BindWidget)
	private UDynamicEntryBox ListFriends;
	
	private UNeonFriendMgrSubsystem FriendMgrSys;

	private int64 PlayerUUID = 0;
	private int64 RoomID = 0;

	UFUNCTION(BlueprintOverride)
	private void OnCreated()
	{	
		ListFriends = Cast<UDynamicEntryBox>(UMGWidget.FindChildWidget(n"ListFriends"));
	}

	UFUNCTION(BlueprintOverride)
	private void OnShow()
	{	
		FriendMgrSys = UNeonClientSysMgr::Get().FriendMgrSys;
		if(!IsValid(FriendMgrSys))
		{
			Log("UFriendOptions::OnShow FriendMgrSys Is InValid");
            return;
		}

        UpdateWidgetPos();
	}

	UFUNCTION(BlueprintOverride)
	void OnHide()
	{
		ListFriends.Reset();
	}

	UFUNCTION()
    private void UpdateWidgetPos()
    {
        FVector2D MousePos = WidgetLayout::GetMousePositionOnViewport();
        ViewUtil::SetPosition(ListFriends, FVector2D(MousePos.X, MousePos.Y));
    }

	void SetData(int64 InPlayerUUID)
	{
		PlayerUUID = InPlayerUUID;

		for(int i = 0; i < 4; i++)
		{
			UFriendOptionItem Item = Cast<UFriendOptionItem>(ListFriends.CreateEntry());
			if(!IsValid(Item))
				continue;
			if(i == 0)
			{
				Item.SetData(NeonL10N::GetCodeText("PrivateMessage"));
			}
			else if( i == 1)
			{
				Item.SetData(NeonL10N::GetCodeText("Invite"));
			}
			else if( i == 2)
			{
				Item.SetData(NeonL10N::GetCodeText("Join"));
			}
			else if( i == 3)
			{
				Item.SetData(NeonL10N::GetCodeText("Delete"), true);
			}

			Item.FriendOptionItemClick.AddUFunction(this, n"OnFriendOptionItemClick");
		}
	}

	UFUNCTION(BlueprintOverride)
	FEventReply OnMouseBtnDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
	{
		ViewUtil::HideWnd(GameMainWndName::FriendOptions);
	 	return FEventReply::Handled();
	}

	UFUNCTION()
	private void OnFriendOptionItemClick(FText InOptionName)
	{
		if(InOptionName.EqualTo(NeonL10N::GetCodeText("PrivateMessage")))
		{
			
		}
		else if(InOptionName.EqualTo(NeonL10N::GetCodeText("Invite")))
		{
			FriendMgrSys.RequestInviteFriend(PlayerUUID);
		}
		else if(InOptionName.EqualTo(NeonL10N::GetCodeText("Join")))
		{
			FriendMgrSys.RequestQueryFriendRoomInfoMsg(PlayerUUID);
		}
		else if(InOptionName.EqualTo(NeonL10N::GetCodeText("Delete")))
		{
			FriendMgrSys.RequestRemoveFriendMsg(PlayerUUID);
		}
		ViewUtil::HideWnd(GameMainWndName::FriendOptions);
	}
}
