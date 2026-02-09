class UShopItemList : UNeonCommonUserWidgetBase
{
	UPROPERTY(BindWidget)
	private UNeonShopItemWidget WBPStoreItem01;

	UPROPERTY(BindWidget)
	private UNeonShopItemWidget WBPStoreItem02;

	UPROPERTY(BindWidget)
	private UNeonShopItemWidget WBPStoreItem03;

	UPROPERTY(BindWidget)
	private UNeonShopItemWidget WBPStoreItem04;

    TArray<UNeonShopItemWidget> ItemUIList;

    UFUNCTION(BlueprintOverride)
    private void Construct()
    {
        ItemUIList.Add(WBPStoreItem01);
        ItemUIList.Add(WBPStoreItem02);
        ItemUIList.Add(WBPStoreItem03);
        ItemUIList.Add(WBPStoreItem04);
    }
}