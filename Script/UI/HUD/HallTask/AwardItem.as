UCLASS()
class UAwardItem:UUserWidget
{
    UPROPERTY(BindWidget)
    UButton BtnItem;

    UPROPERTY(BindWidget)
    UImage ImgItemFrame;

    UPROPERTY(BindWidget)
    UImage ImgItemIcon;

    UPROPERTY(BindWidget)
    UCommonTextBlock TxtItemNum;

    UBackpackItemEntry ItemEntry;
    EItemFromtype FromType;
    bool bShowTip = true;

    UFUNCTION(BlueprintOverride)
    void Construct()
    {
        BtnItem.OnClicked.AddUFunction(this,n"OnitemClicked");
    }

    UFUNCTION(BlueprintOverride)
    void Destruct()
    {
        BtnItem.OnClicked.Unbind(this,n"OnitemClicked");
    }

    UFUNCTION()
    void SetData(UBackpackItemEntry M_ItemEntry,EItemFromtype M_FromType = EItemFromtype::TYPE_OTHER, bool bM_ShowTip = false)
    {
        ItemEntry = M_ItemEntry;
        FromType = M_FromType;
        bShowTip = bM_ShowTip;

        if(bM_ShowTip)
        {
            ViewUtil::SetActive(BtnItem,true,true);
        }else
        {
            ViewUtil::SetActive(BtnItem,true);
        }
        int32 StackCount = ItemEntry.GetEntryStackCount();
        TxtItemNum.SetText(FText::AsNumber(StackCount,FNumberFormattingOptions()));
        ViewUtil::SetActive(TxtItemNum,true);
        
        FName Icon = ItemEntry.GetItemSmallIcon();
        WidgetFunc::SetImageBrushByUIResID(ImgItemIcon, ItemEntry.GetItemSmallIcon(), true);

        FString IconPath = BagUtil::GetItemBgIcon(ItemEntry.GetItemQuality());
        WidgetFunc::SetImageBrushByUIResID(ImgItemFrame, FName(IconPath));

    }

    void SetNumText(FText Txt)
    {
        TxtItemNum.SetText(Txt);
    }

    UFUNCTION()
    void OnitemClicked()
    {
        if(bShowTip)
        {
            SelectItem();
        }
    }

    UFUNCTION()
    void SelectItem()
    {
        BagUtil::HideItemTips();
        FItemTipData ItemTipData;
        ItemTipData.M_ItemEntry = ItemEntry;
        ItemTipData.M_FromItem = this;
        ItemTipData.M_FromType = FromType;
        BagUtil::ShowItemTips(ItemTipData);
    }

}