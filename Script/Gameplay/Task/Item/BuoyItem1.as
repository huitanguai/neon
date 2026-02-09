class UBuoyItem1 : UItemBase
{
    UPROPERTY(BindWidget)
	UHorizontalBox getClip;

    UPROPERTY(BindWidget)
	UHorizontalBox hasClip;

    UPROPERTY(BindWidget)
	URichTextBox ItemName;

    UPROPERTY(BindWidget)
	UCommonTextBlock CommonTextBlock_0;

    UPROPERTY(BindWidget)
	UImage Image_23;

    UPROPERTY()
    FString IconPath = "";

    float CanGetDis = 2;
    

    UFUNCTION(BlueprintOverride)
    void OnInitialized()
    {
        //Log("UBuoyItem1 Initialized!");
    }

    UFUNCTION(BlueprintOverride)
    void SetBuoyInfo(FBuoyData BuoyInfo)
    {
        if(!BuoyInfo.KeyStr.IsEmpty())
        {
            CommonTextBlock_0.SetText(BuoyInfo.KeyStr);
        }
        if(!BuoyInfo.GetStr.IsEmpty())
        {
            ItemName.SetText(BuoyInfo.GetStr);
        }
        CanGetDis = BuoyInfo.Dis;
    }

    void SetItemLen(float InDis) override
    {
        Super::SetItemLen(InDis);

        bool bCanGet = false;
        if(InDis <= CanGetDis)
        {
            bCanGet = true;
        }

        UItemManagerSubsystem ItemManagerSubsystem = UItemManagerSubsystem::Get();
        if(ItemManagerSubsystem != nullptr && ItemManagerSubsystem.HasInteractItem())
        {
            bCanGet = false;
        }

        if(bCanGet)
        {
            APlayerController PC = TaskUtil::GetPlayerController();
            ALyraPlayerController LPC = IsValid(PC) ? Cast<ALyraPlayerController>(PC) : nullptr;
            //int64 Pid = TaskMgr.GetPlayerUID(LPC);
            //AHellPodBase Actor = Cast<AHellPodBase>(OwnerActor);
            // if(IsValid(Actor) && Actor.PlayerGetList.Contains(Pid) && Actor.PlayerGetList[Pid])
            // {
            //     ViewUtil::SetActive(Image_23, false);
		    //     ViewUtil::SetActive(getClip, false);
		    //     ViewUtil::SetActive(hasClip, true);
            // }
            // else
            // {
                ViewUtil::SetActive(Image_23, false);
		        ViewUtil::SetActive(getClip, true);
		        ViewUtil::SetActive(hasClip, false);
            //}
        }
        else
        {
            ViewUtil::SetActive(Image_23, true);
		    ViewUtil::SetActive(getClip, false);
		    ViewUtil::SetActive(hasClip, false);
        }
    }

    UFUNCTION(BlueprintOverride)
    void SetIemIcon(UTexture2D InIcon)
    {
        if (InIcon != nullptr && Image_23 != nullptr)
        {
            Image_23.SetBrushFromTexture(InIcon, false);
        }
    }

    void SetOwnerActor(AActor InOwnerActor) override
    {
        Super::SetOwnerActor(InOwnerActor);
    }
}