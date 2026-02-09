class ULoginChooseServer : UUMGExtUserWidget
{
// #region 组件节点
    UPROPERTY(BindWidget)
    UButton BtnStart;

    UPROPERTY(BindWidget)
    UDynamicEntryBox ListTab;

    UPROPERTY(BindWidget)
    UGridPanel ListServer;

    UPROPERTY(BindWidget)
    UEditableTextBox InputSearch;

    UPROPERTY(BindWidget)
    UDynamicEntryBox ListSearch;

    UPROPERTY(BindWidget)
    UCanvasPanel FrameListSearch;

    UPROPERTY(BindWidget)
    UCommonTextBlock TxtBtnStart;

    UPROPERTY(BindWidgetAnim, Transient)
	UWidgetAnimation AnimSearchOn;
// #endregion

    UPROPERTY(EditAnywhere, Category = "Grid|Config")
    const int32 MaxGridColumn = 2;
    UPROPERTY(EditAnywhere, Category = "Grid|Config")
	TSubclassOf<UServerItem> GridClass;
    UPROPERTY(EditAnywhere, Transient, Category = "Config")
    FLinearColor HoveredColor = FLinearColor(1.0, 1.0, 1.0, 1.0);
    UPROPERTY(EditAnywhere, Transient, Category = "Config")
    FLinearColor UnHoveredColor = FLinearColor(0.0, 0.0, 0.0, 1.0);
    UPROPERTY(EditAnywhere, Category = "Config|Click")
    int32 ClickInterval;
}