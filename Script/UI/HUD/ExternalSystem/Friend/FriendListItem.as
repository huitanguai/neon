

class UFriendListItem : UUserWidget
{
	UPROPERTY(BindWidget)
	private UButton BtnClickState;
	UPROPERTY(BindWidget)
	private UButton BtnJoin;
	UPROPERTY(BindWidget)
	private UButton BtnPrivateChat;
	UPROPERTY(BindWidget)
	private UCommonBorder Color;
	UPROPERTY(BindWidget)
	private UCommonTextBlock PlayName;
	UPROPERTY(BindWidget)
	private UCommonTextBlock PlayState;
	UPROPERTY(BindWidget)
	private UCommonActivatableWidgetSwitcher SwitcherState;

	private UNeonFriendMgrSubsystem FriendMgrSys = nullptr;
	private bool IsOnline = false;
	private int64 PlayerUUID = 0;

	UFUNCTION(BlueprintOverride)
    void Construct()
	{
		BtnClickState.OnClicked.AddUFunction(this, n"OnBtnClickStateClick");
		BtnJoin.OnClicked.AddUFunction(this, n"OnBtnJoinClick");
		BtnPrivateChat.OnClicked.AddUFunction(this, n"OnBtnPrivateChatClick");

		FriendMgrSys = UNeonClientSysMgr::Get().FriendMgrSys;
		if(!IsValid(FriendMgrSys))
		{
			Log("UFriend::OnShow FriendMgrSys Is InValid");
            return;
		}
		FriendMgrSys.FriendStatusChangeEvent.AddUFunction(this, n"OnFriendStatusChange");
	}

	void SetData(FFriendInfo FriendInfo)
	{
		IsOnline = FriendInfo.IsOnline;
		PlayerUUID = FriendInfo.PlayerUUID;

		EFriendSceneStatus FriendState = FriendInfo.FriendState;
		SwitcherState.SetActiveWidgetIndex(FriendState == EFriendSceneStatus::Room ? 0 : 1);
		PlayName.SetText(FText::FromString(FriendInfo.PlayerName));
		PlayState.SetText(FriendInfo.MapName);
		if(!IsOnline)
		{
			Color.SetContentColorAndOpacity(FLinearColor::Gray);
			PlayState.SetText(NeonL10N::GetCodeText("FriendStatus_Offline"));
		}
		else
		{
			if(FriendInfo.FriendState == EFriendSceneStatus::InGameMap)
			{
				Color.SetContentColorAndOpacity(FLinearColor::Yellow);
				PlayState.SetText(FText::FromString(f"{FriendInfo.MapName}"));
				SwitcherState.SetVisibility(ESlateVisibility::Collapsed);
			}
			else if(FriendInfo.FriendState == EFriendSceneStatus::Room)
			{
				Color.SetContentColorAndOpacity(FLinearColor::Green);
				PlayState.SetText(FText::Format(NeonL10N::GetCodeText("FriendStatus_Room"), 
				FText::FromString(String::Conv_IntToString(FriendInfo.CurRoomMemberNum)),
				FText::FromString(String::Conv_IntToString(FriendInfo.MaxRoomMemberNum))));
				SwitcherState.SetActiveWidgetIndex(0);
			}
			else if(FriendInfo.FriendState == EFriendSceneStatus::Lobby)
			{
				Color.SetContentColorAndOpacity(FLinearColor::Green);
				PlayState.SetText(NeonL10N::GetCodeText("FriendStatus_Lobby"));
				SwitcherState.SetActiveWidgetIndex(1);
			}
		}
	}

	UFUNCTION(BlueprintOverride)
	FEventReply OnMouseButtonDown(FGeometry InGeometry, FPointerEvent InMouseEvent)
	{
		if (InMouseEvent.IsMouseButtonDown(EKeys::RightMouseButton))
		{
			//ViewUtil::ShowWndAsync(GameMainWndName::FriendOptions);
			FOnFinishAsyncCreateAndShowGameMainWnd BackCreate;
			BackCreate.BindUFunction(this, n"OnCreateFriendOption");
			ViewUtil::ShowWndBack(GameMainWndName::FriendOptions, BackCreate);
			return FEventReply::Handled();
		}
		return FEventReply::Unhandled();
	}

	UFUNCTION()
	void OnCreateFriendOption(UWndBase NewWndObject)
	{
		UFriendOptions FriendOptions = Cast<UFriendOptions>(NewWndObject);
		if (!IsValid(FriendOptions))
			return;
		FriendOptions.SetData(PlayerUUID);
	}

	UFUNCTION()
	private void OnBtnClickStateClick()
	{
	}

	UFUNCTION()
	private void OnBtnJoinClick()
	{
		if(IsOnline)
		{
			if(SwitcherState.GetActiveWidgetIndex() == 0)
			{
				FriendMgrSys.RequestQueryFriendRoomInfoMsg(PlayerUUID);
			}

			if(SwitcherState.GetActiveWidgetIndex() == 1)
			{
				FriendMgrSys.RequestInviteFriend(PlayerUUID);
			}
		}
		else
		{
			Log(n"Friend", "NotInGame");
		}
	}

	UFUNCTION()
	private void OnBtnPrivateChatClick()
	{
		Log(n"Friend", f"PrivateChat PlayerUUID {PlayerUUID}");
		UNeonChatSystem NeonChatSys = UNeonClientSysMgr::Get().NeonChatSys;
		NeonChatSys.EnterFriendChat(PlayerUUID);
	}

	UFUNCTION()
	private void OnFriendStatusChange(FFriendInfo InFriendInfo)
	{
		if(InFriendInfo.PlayerUUID == PlayerUUID)
		{
			SetData(InFriendInfo);
		}
	}

}
