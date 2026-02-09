event void FFriendOptionItemClick(FText OptionName);

class UFriendOptionItem : UUserWidget
{
	UPROPERTY(BindWidget)
	private UButton BtnInteractive;
	
	UPROPERTY(BindWidget)
	private UCommonTextBlock TxtTab;

	private bool bInitHide = false;
	private FText OptionName;

	FFriendOptionItemClick FriendOptionItemClick;

	UFUNCTION(BlueprintOverride)
    void Construct()
	{
		BtnInteractive.OnClicked.AddUFunction(this, n"OnBtnInteractiveClick");
	}

	void SetData(FText InOptionName, bool InInitHide = false)
	{
		bInitHide = InInitHide;
		OptionName = InOptionName;
		if(InInitHide)
		{
			TxtTab.SetText(FText::FromString("..."));
		}
		else
		{
			TxtTab.SetText(OptionName);
		}
	}

	UFUNCTION()
	private void OnBtnInteractiveClick()
	{
		if(bInitHide)
		{
			bInitHide = false;
			TxtTab.SetText(OptionName);
		}
		else
		{
			FriendOptionItemClick.Broadcast(OptionName);
		}
	}

}
