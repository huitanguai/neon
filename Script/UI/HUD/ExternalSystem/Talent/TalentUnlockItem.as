
class UTalentUnlockItem : UUserWidget
{

    UPROPERTY(BindWidget)
    private UCommonTextBlock TxtTitle;

    UPROPERTY(BindWidget)
    private ULoopScrollBox ListUnlockInfo;;

    private FTableCfg_ConditionDetail ConditionDetailData;

    UFUNCTION(BlueprintOverride)
    void Construct()
    {
        ViewUtil::BindLoopScrollBox(ListUnlockInfo, this, n"OnListUnlockInfoRefreshItemByStep");
    }

    UFUNCTION(BlueprintOverride)
    void Destruct()
    {
        ViewUtil::UnbindLoopScrollBox(ListUnlockInfo, this, n"OnListUnlockInfoRefreshItemByStep");
    }


    UFUNCTION()
    private void OnListUnlockInfoRefreshItemByStep(UWidget Item, int32 Index)
    {
        UTalentListItem TabItem = Cast<UTalentListItem>(Item);
        if (!IsValid(TabItem))
        {
            return;
        }
        TabItem.SetData(FText::FromString(ConditionDetailData.ConditionDesc));
    }

    void RefreshListUnlockInfo()
    {
        if (!IsValid(ListUnlockInfo))
        {
            return;
        }
        ListUnlockInfo.RefreshAllItems();
    }


    void SetData(FTableCfg_ConditionDetail Data)
    {
        ConditionDetailData = Data;
        TxtTitle.SetText(FText::FromString(Data.ConditionTitle));
        ListUnlockInfo.SetItemCount(1);
        ListUnlockInfo.RefreshAllItems();
    }
     
}