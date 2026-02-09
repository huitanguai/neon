UCLASS()
class UBagSimpleTip:UUserWidget
{
    UPROPERTY(BindWidget)
    UCommonTextBlock TxtValueHover;

    UBackpackItemEntry ItemEntry;
    UFUNCTION()
    void SetData(UBackpackItemEntry M_ItemEntry)
    {
        ItemEntry = M_ItemEntry;

        int SellPrice = ItemEntry.GetEntryItemSellPrice();
        FString PriceStr = BagUtil::GetNumStr(SellPrice);
        TxtValueHover.SetText(FText::FromString(PriceStr));
    }
}