UCLASS()
class UItemSlot:UUserWidget
{
    UPROPERTY(BindWidgetAnim)
    UWidgetAnimation AnimInactive;

    UPROPERTY(BindWidgetAnim)
    UWidgetAnimation AnimLoading;

    UPROPERTY(BindWidgetAnim)
    UWidgetAnimation AnimLoadingGlitch;

    UPROPERTY(BindWidgetAnim)
    UWidgetAnimation AnimLoadNormal;

    UPROPERTY(BindWidgetAnim)
    UWidgetAnimation AnimLoadModerate;

    UPROPERTY(BindWidgetAnim)
    UWidgetAnimation AnimLoadPremium2;

    UPROPERTY(BindWidgetAnim)
    UWidgetAnimation AnimLoadPremium;


    UPROPERTY(BindWidget)
    UButton BtnItem;

    UPROPERTY(BindWidget)
    UImage ImgItemBg;

    UPROPERTY(BindWidget)
    UImage ImgItemShadow;

    UPROPERTY(BindWidget)
    UImage ImgItemIcon;

    UPROPERTY(BindWidget)
    UImage ImgIconType;

    UPROPERTY(BindWidget)
    URichTextBox TxtItemName;

    UPROPERTY(BindWidget)
    UCommonTextBlock TxtItemNum;

    UPROPERTY(BindWidget)
    USizeBox SizeIcon;

    UPROPERTY(BindWidget)
    UCanvasPanel FrameReceived;

    UPROPERTY(BindWidget)
    UCanvasPanel FrameTracking;

    UPROPERTY(BindWidgetOptional)
    UCommonTextBlock TxtItemNumOwned;

    UPROPERTY(BindWidgetOptional)
    UCommonTextBlock TxtSlash;
    
    UBackpackItemEntry ItemEntry;
    EItemFromtype FromType;
    bool bShowTip = true;

    UFUNCTION(BlueprintOverride)
    void Construct()
    {
        BtnItem.OnClicked.AddUFunction(this, n"SelectItem");
    }

    UFUNCTION(BlueprintOverride)
    void Destruct()
    {
        BtnItem.OnClicked.Unbind(this, n"SelectItem");
    }

    UFUNCTION()
    void SetData(UBackpackItemEntry M_ItemEntry,EItemFromtype M_FromType = EItemFromtype::TYPE_OTHER, bool bM_ShowTip = true)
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

        //ULyraInventoryItemInstance LyraInventoryItemInstance = ItemEntry.GetEntryItemInstance();
        int32 StackCount = ItemEntry.GetEntryStackCount();
        TxtItemNum.SetText(FText::AsNumber(StackCount,FNumberFormattingOptions()));
        ViewUtil::SetActive(TxtItemNum,true);
        
        // FItemData ItemData;
        // ItemEntry.GetCacheItemData(ItemData);
        // ImgItemIcon.SetBrush(ItemData.HUDBrush);
        // ImgItemShadow.SetBrush(ItemData.HUDBrush);

        WidgetFunc::SetImageBrushByUIResID(ImgItemIcon, ItemEntry.GetItemSmallIcon(), true);
        WidgetFunc::SetImageBrushByUIResID(ImgItemShadow, ItemEntry.GetItemSmallIcon(), true);


        FString ColorStr = BagUtil::GetItemColorStr(ItemEntry.GetItemQuality());
        //FString NameStr = f"<span color=\"{ColorStr}\">{ItemEntry.GetItemName()}</> ";
        TxtItemName.SetText(ItemEntry.GetItemName());
        FString IconPath = BagUtil::GetItemBgIcon(ItemEntry.GetItemQuality());
        WidgetFunc::SetImageBrushByUIResID(ImgItemBg, FName(IconPath));


        auto ItemTypeIconPath = BagUtil::GetItemTypeIcon(ItemEntry.GetItemType());
        WidgetFunc::SetImageBrushByUIResID(ImgIconType, ItemTypeIconPath);

        if(FromType == EItemFromtype::TYPE_CRAFT_LOBBY)
        {
            if(TxtItemNumOwned.IsValid_() && TxtSlash.IsValid_())
            {
                ViewUtil::SetActive(TxtItemNumOwned,true);
                ViewUtil::SetActive(TxtSlash,true);
                TxtItemNumOwned.SetText(FText::AsNumber(ItemEntry.GetItemNumOwned(),FNumberFormattingOptions()));
                //如果 ItemEntry.GetItemNumOwned() < StackCount,则显示红色
                if(ItemEntry.GetItemNumOwned() < StackCount)
                {
                    TxtItemNumOwned.SetColorAndOpacity(FSlateColor(FLinearColor(1.0f, 0.0f, 0.0f, 1.0f)));
                    TxtSlash.SetColorAndOpacity(FSlateColor(FLinearColor(1.0f, 0.0f, 0.0f, 1.0f)));
                    TxtItemNum.SetColorAndOpacity(FSlateColor(FLinearColor(1.0f, 0.0f, 0.0f, 1.0f)));
                }
                else
                {
                    TxtItemNumOwned.SetColorAndOpacity(FSlateColor(FLinearColor(1.0f, 1.0f, 1.0f, 1.0f)));
                    TxtSlash.SetColorAndOpacity(FSlateColor(FLinearColor(1.0f, 1.0f, 1.0f, 1.0f)));
                    TxtItemNum.SetColorAndOpacity(FSlateColor(FLinearColor(1.0f, 1.0f, 1.0f, 1.0f)));
                }
            } 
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

    void SetIsReceived(const bool bIsReceived)
    {
        ViewUtil::SetActive(FrameReceived, bIsReceived);
    }

}