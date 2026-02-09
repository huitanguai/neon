

/** 展开状态的聊天Item */
class UChatExpandItem : UUserWidget
{
    // 聊天富文本
    UPROPERTY(BindWidget)
    URichTextBox RTetBoxContent;

    private FText CurText;
    private int32 ItemIndex = 0;

    UFUNCTION(BlueprintOverride)
    void Construct()
    {
        RTetBoxContent.OnHyperlinkClicked.AddUFunction(this, FName("OnHyperLinkClick"));
    }

    UFUNCTION(BlueprintOverride)
    void Destruct()
    {
        
    }

    UFUNCTION()
    void SetData(FText InText)
    {
        CurText = InText;
        RTetBoxContent.SetText(CurText);
    }

    UFUNCTION()
    FText GetData()
    {
        return CurText;
    }

    void SetIndex(int32 InIndex)
    {
        ItemIndex = InIndex;
    }

    int32 GetIndex()
    {
        return ItemIndex;
    }

    UFUNCTION()
    void OnHyperLinkClick(const TArray<FString>& InMetadata)
    {
        int32 CurIndex = GetIndex();
        Log(f"---------------UChatExpandItem::OnHyperlinkClick: {CurIndex}");
    }
}