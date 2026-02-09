class UUMGCommonItemListPopup : UUMGExtUserWidget
{
    UPROPERTY(BindWidget)
    UCommonTextBlock TxtTitle;
    UPROPERTY(BindWidget)
    UCommonTextBlock TxtListTitle01;
    UPROPERTY(BindWidget)
    UCommonTextBlock TxtListTitle02;
    UPROPERTY(BindWidget)
    UCommonTextBlock TxtListTitle03;
    UPROPERTY(BindWidget)
    UCommonTextBlock TxtListTitle03_1;
    UPROPERTY(BindWidget)
    UButton BtnEnter;
    UPROPERTY(BindWidget)
    UButton BtnCancel;
    UPROPERTY(BindWidget)
    ULoopScrollBox LoopItem;
    UPROPERTY(BindWidget)
    UCommonTextBlock TxtConfirm; //右侧确认
    UPROPERTY(BindWidget)
    UCommonTextBlock TxtCancel; //左侧取消

    UPROPERTY(EditAnywhere, Category= "Config | BtnColor")
    FLinearColor OnHoveredColor;
    UPROPERTY(EditAnywhere, Category= "Config | BtnColor")
    FLinearColor OnUnHoveredColor;
}