class UEquipmentCommonInfo : UWndBase
{
    private UCommonTextBlock TxtName;
    private UCommonTextBlock TxtInfo;

    private UCanvasPanel FrameLock;
    private ULoopAutoSizeScrollBox ListUnlock;

    private TArray<FItemUnlockDetailsData> UnlockDetailsArr;


    UFUNCTION(BlueprintOverride)
    void OnCreated()
    {
        TxtName = Cast<UCommonTextBlock>(UMGWidget.FindChildWidget(n"TxtName"));
        TxtInfo = Cast<UCommonTextBlock>(UMGWidget.FindChildWidget(n"TxtInfo"));
        FrameLock = Cast<UCanvasPanel>(UMGWidget.FindChildWidget(n"FrameLock"));
        ListUnlock = Cast<ULoopAutoSizeScrollBox>(UMGWidget.FindChildWidget(n"ListUnlock"));
        SetDefaultShowVisibility(ESlateVisibility::HitTestInvisible); // 此界面不可交互
        SetCanAutoActivateWidgetOnWndShow(false); // 此界面不需要交互。
    }

    UFUNCTION(BlueprintOverride)
    void OnShow()
    {
        Log("UEquipmentCommonInfo OnShow");

        ListUnlock.OnRefreshItemByStep.AddUFunction(this, n"UpdateUnlockPremiseList");
    }

    UFUNCTION(BlueprintOverride)
    void OnHide()
    {
        Log("UEquipmentCommonInfo OnHide");

        ListUnlock.OnRefreshItemByStep.Unbind(this, n"UpdateUnlockPremiseList");
    }

    UFUNCTION()
    void SetNameText(FText InText)
    {
        if(IsValid(TxtName))
        {
            TxtName.SetText(InText);
        }
    }

    UFUNCTION()
    void SetInfoText(FText InText)
    {
        if(IsValid(TxtInfo))
        {
            TxtInfo.SetText(InText);
        }
    }

    UFUNCTION()
    void UpdateUnlockPremiseList(UWidget InItem, int32 InIndex)
    {
        UItemUnlockDetails UnlockDetailsItem = Cast<UItemUnlockDetails>(InItem);
        if(!IsValid(UnlockDetailsItem))
        {
            return;
        }

        if(UnlockDetailsArr.IsValidIndex(InIndex))
        {
            UnlockDetailsItem.SetData(UnlockDetailsArr[InIndex]);
        }
    }

    UFUNCTION()
    void SetData(FUnlockItemHoverTipsFrameData InData)
    {
        SetNameText(InData.CustomTitle);
        SetInfoText(InData.CustomDesc);

        UnlockDetailsArr = InData.ItemUnlockDetailsArr;
        if(IsValid(ListUnlock))
        {
            ListUnlock.SetItemCount(UnlockDetailsArr.Num());
        }

        if(UnlockDetailsArr.Num() > 0)
        {
            ViewUtil::SetActive(FrameLock, true);
        }
        else
        {
            ViewUtil::SetActive(FrameLock, false);
        }
    }
}