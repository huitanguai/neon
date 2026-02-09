class UItemPickupTips : UUserWidget
{
    
    UPROPERTY(BindWidget)
	UImage ImgItemFrame;

    UPROPERTY(BindWidget)
	UImage ImgItemIcon;

    UPROPERTY(BindWidgetAnim)
    UWidgetAnimation AnimStart;

    UPROPERTY(BindWidgetAnim)
    UWidgetAnimation AnimOut;


	FTimerHandle MainMainHUDCreateHandle;


    void ChangeIconAndBackground(int32 itemID)
    {
        // FItemData ItemData = FItemData();
        // bool has = Neon::GetFItemDataByItemID( itemID, ItemData);
        // if(!has) return;
        // auto Texture = Widget::GetBrushResourceAsTexture2D(ItemData.SceneBrush);
        // ImgItemIcon.SetBrushFromTexture(Texture);

        FTableCfg_Item ItemConfig = FTableCfg_Item();
        bool has = Neon::GetFItemConfigByItemID( itemID, ItemConfig);
        if(!has) return;
        FName IconName = GetIconByItemType(ItemConfig.ItemType);
        WidgetFunc::SetImageBrushByUIResID(ImgItemIcon, IconName, true);
        FName BackgroundName = GetIconBackgroundByItemQuality(ItemConfig.Quality);
        WidgetFunc::SetImageBrushByUIResID(ImgItemFrame, BackgroundName);
    }


    void Show()
    {
        StopAllAnimations();
        PlayAnimation(AnimStart, 0,1,EUMGSequencePlayMode::Forward, 1, false);
    }


    void Hide()
    {
        StopAllAnimations();
        PlayAnimation(AnimOut);
    }


    FName GetIconBackgroundByItemQuality(EItemQuality eQuality)
    {
        switch(eQuality)
        {
            case EItemQuality::White: return n"T_Item_RhombicBox_White";
            case EItemQuality::Blue: return n"T_Item_RhombicBox_Blue";
            case EItemQuality::Green: return n"T_Item_RhombicBox_Green";
            case EItemQuality::Purple: return n"T_Item_RhombicBox_Purple";
            case EItemQuality::Gold: return n"T_Item_RhombicBox_Gold";
            case EItemQuality::Red: return n"T_Item_RhombicBox_Red";
            default:
                Error(f"UItemPickupTips::GetIconResIDByItemQuality(), invalid quality type:{eQuality}");
                return NAME_None;
        }
    }

    FName GetIconByItemType(EItemType ItemType)
    {
        switch(ItemType)
        {
            case EItemType::Supply: return n"T_ItemType_Sale";
            default:
                Error(f"UItemPickupTips::GetIconByItemType(), invalid quality type:{ItemType}");
                return n"T_ItemType_Sale";
        }
    }
}