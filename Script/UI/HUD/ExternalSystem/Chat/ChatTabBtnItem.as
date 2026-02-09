event void FOnChatTabBtnSelected(int32 Index);

/** 聊天频道TabItem */
class UChatTabBtnItem : UUserWidget
{
    // 页签按钮
    UPROPERTY(BindWidget)
    UCommonBackBtn WBP_BtnTab;
    UPROPERTY(BindWidgetAnim, Transient)
	private UWidgetAnimation AnimSelect;

    UPROPERTY(BlueprintReadWrite, Category = "Config")
    FLinearColor SelectedColor;
    UPROPERTY(BlueprintReadWrite, Category = "Config")
    FLinearColor UnSelectedColor;
    UPROPERTY(BlueprintReadWrite, Category = "Config")
    bool IsSelected = false;

    private int32 ItemIndex = 0;
    private FText TipsName;
    FOnChatTabBtnSelected OnChatTabBtnSelected;

    UFUNCTION(BlueprintOverride)
    void PreConstruct(bool IsDesignTime)
    {
    }

    UFUNCTION(BlueprintOverride)
    void Construct()
    {
        WBP_BtnTab.Button.OnClicked.AddUFunction(this, n"OnBtnTabClick");
        WBP_BtnTab.Button.OnHovered.AddUFunction(this, n"OnBtnTabHovered");
        WBP_BtnTab.Button.OnUnhovered.AddUFunction(this, n"OnBtnTabUnHovered");
    }

    UFUNCTION()
    void OnBtnTabClick()
    {
        Log(f"---------------UChatTabBtnItem::OnBtnTabClick ItemIndex = {ItemIndex}");
        OnChatTabBtnSelected.Broadcast(ItemIndex);
    }

    UFUNCTION()
    void OnBtnTabHovered()
    {
        FCommonHoverTipData TipData;
        TipData.TxtContent = GetTipsName();
        ClientGameUitls::ShowCommonHoverTips(TipData);
    }

    UFUNCTION()
    void OnBtnTabUnHovered()
    {
        ClientGameUitls::HideCommonHoverTips();
    }

    UFUNCTION()
    void SetIcon(UTexture2D Icon)
    {
        WBP_BtnTab.Image.SetBrushFromTexture(Icon);
    }

    void SetIndex(int32 InIndex)
    {
        ItemIndex = InIndex;
    }

    int32 GetIndex()
    {
        return ItemIndex;
    }

    void SetTipsName(FText InText)
    {
        TipsName = InText;
    }

    FText GetTipsName()
    {
        return TipsName;
    }

    void SetSelectState(bool bIsSelected)
    {
        if(IsSelected == bIsSelected) return;
        IsSelected = bIsSelected;
        if(IsSelected)
        {
            PlayAnimationForward(AnimSelect);
        }
        else
        {
            PlayAnimationReverse(AnimSelect);
        }
    }

}