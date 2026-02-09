/** 收缩状态的聊天框 */
class UChatShrinkDetails : UUserWidget
{
    /** 控件 */
    UPROPERTY(BindWidget)
    UChatShrinkItem WBP_Chat_Channel_HUDItem;
    UPROPERTY(BindWidget)
    UChatShrinkItem WBP_Chat_Channel_HUDItem_1;
    UPROPERTY(BindWidget)
    UChatShrinkItem WBP_Chat_Channel_HUDItem_2;

    TArray<UChatShrinkItem> ItemUIList;
    UFUNCTION(BlueprintOverride)
    void Construct()
    {
        Log("---------------UChatShrinkDetails::Construct");
        ItemUIList.Add(WBP_Chat_Channel_HUDItem);
        ItemUIList.Add(WBP_Chat_Channel_HUDItem_1);
        ItemUIList.Add(WBP_Chat_Channel_HUDItem_2);
    }
    
    UFUNCTION(BlueprintOverride)
    void Destruct()
    {
        Log("---------------UChatShrinkDetails::Destruct");
        ItemUIList.Empty();
    }

    // 新增一条数据
    UFUNCTION()
    void AddData(FText InText)
    {
        ItemUIList[0].SetData(ItemUIList[1].GetData());
        ItemUIList[1].SetData(ItemUIList[2].GetData());
        ItemUIList[2].SetData(InText);
    }

    // 清空数据
    UFUNCTION()
    void ResetData()
    {
        for(auto ItemUI : ItemUIList)
        {
            ItemUI.SetData(FText());
        }
    }


}