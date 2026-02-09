UCLASS()
class UHUDBag_WeaponInfo:UUserWidget
{
    UPROPERTY(BindWidget)
    UCommonTextBlock TxtName;

    UPROPERTY(BindWidget)
    UImage ImgIconWeapon;


    void SetData(int32 WeaponItemID)
    {
        FTableCfg_Item ItemConfig = DTConfigUtil::GetItemCfgByID(WeaponItemID);
        TxtName.SetText(ItemConfig.Name);
        WidgetFunc::SetImageBrushByUIResID(ImgIconWeapon, ItemConfig.SmallIcon);
    }
}