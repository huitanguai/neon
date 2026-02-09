
class UFriendEntrance : UUserWidget
{
	
	UPROPERTY(BindWidget)
	private UButton BtnFriends;
	UPROPERTY(BindWidget)
	private UCommonTextBlock TxtFriendsQuantity;

	UFUNCTION(BlueprintOverride)
    void Construct()
    {
		UNeonFriendMgrSubsystem FriendMgrSys = UNeonClientSysMgr::Get().FriendMgrSys;
		if(!IsValid(FriendMgrSys))
		{
			 Log("UFriendEntrance::OnShow FriendMgrSys Is InValid");
            return;
		}
		int32 FriendNum = FriendMgrSys.GetOnlineFriendInfoList().Num();
		TxtFriendsQuantity.SetText(FText::FromString(String::Conv_IntToString(FriendNum)));
		Log(f"在线好友数量{FriendNum}");
    }

	UFUNCTION()
	private void OnBtnFriendsClick()
	{
	}

}
