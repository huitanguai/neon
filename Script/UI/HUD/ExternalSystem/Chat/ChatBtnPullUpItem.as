event void FOnPullUpItemClick(UChatBtnPullUpItem PullUpItem, int32 Index);

/** 聊天频道的邀请组队按钮 */
class UChatBtnPullUpItem : UUserWidget
{
    // 列表按钮
    UPROPERTY(BindWidget)
    UCommonBackBtn WBP_TipsListBtn;

    private int32 ItemIndex = 0;
    FOnPullUpItemClick OnPullUpItemClick;

    UFUNCTION(BlueprintOverride)
    void Construct()
    {
        WBP_TipsListBtn.Button.OnClicked.AddUFunction(this, n"OnBtnListClick");
    }

    UFUNCTION(BlueprintOverride)
    void Destruct()
    { 
    }

    UFUNCTION()
    void OnBtnListClick()
    {
        Log(f"---------------UChatBtnPullUpItem::OnBtnListClick ItemIndex = {ItemIndex}");
        OnPullUpItemClick.Broadcast(this, ItemIndex);
    }

    UFUNCTION()
    void SetData(FText InText)
    {
        WBP_TipsListBtn.SetName(InText);
    }

    void SetIndex(int32 InIndex)
    {
        ItemIndex = InIndex;
    }

    int32 GetIndex()
    {
        return ItemIndex;
    }

}