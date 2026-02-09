struct FItemWheelItemData
{
    int32 Num = 0;
    UBackpackItemEntry ItemEntry;
};
class UItemWheelPanel : UUMGExtUserWidget
{

    UPROPERTY(Category = "Config")
    float AnimOnStartSpeed = 1.0;

    UPROPERTY(Category = "Config")
    float AnimOnOutSpeed = 1.0;

    //每帧插值角度
    UPROPERTY(Category = "Config")
    float PerFramLerpAngle = 20;


    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
    // 轮盘输入映射上下文
    TObjectPtr<UInputMappingContext> WheelHudIMappingContext;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
    // 轮盘输入映射上下文的优先级
    int32 InputMapPriority = 1;
    UPROPERTY(Category = "Input")
    //轮盘控制距离
    float MouseMinTriggerValue = 10;
    bool bStartTrigger = false;

    int32 SelectIndex = 0;
    float ToAngle = 0;

    FKey ItemWheelInKey;
    TArray<FItemWheelItemData> ItemList;

    UPROPERTY(Category = "Input")
    UInputAction MouseAction;

	UPROPERTY()
	TSoftObjectPtr<UTexture2D> HaveLine;

    UPROPERTY()
	TSoftObjectPtr<UTexture2D> NoLine;


    FVector2D FirstPosition = FVector2D::ZeroVector;

    TArray<uint32> ActionEventBindingList;

    UPROPERTY(BindWidget)
    UOverlay FrameRingSelect;

    UPROPERTY(BindWidgetAnim)
    UWidgetAnimation AnimOnStart;

    UPROPERTY(BindWidgetAnim)
    UWidgetAnimation AnimOnOut;

    UPROPERTY(BindWidget)
    UCanvasPanel CanvasPanel;

    UPROPERTY(BindWidget)
    UCanvasPanel Info;

    UPROPERTY(BindWidget)
    UWheelItem WBPRingItem1;

    UPROPERTY(BindWidget)
    UWheelItem WBPRingItem2;

    UPROPERTY(BindWidget)
    UWheelItem WBPRingItem3;

    UPROPERTY(BindWidget)
    UWheelItem WBPRingItem4;

    UPROPERTY(BindWidget)
    UWheelItem WBPRingItem5;

    UPROPERTY(BindWidget)
    UWheelItem WBPRingItem6;


    UPROPERTY(BindWidget)
    UImage ImgRingLine1;

    UPROPERTY(BindWidget)
    UImage ImgRingLine2;

    UPROPERTY(BindWidget)
    UImage ImgRingLine3;

    UPROPERTY(BindWidget)
    UImage ImgRingLine4;

    UPROPERTY(BindWidget)
    UImage ImgRingLine5;

    UPROPERTY(BindWidget)
    UImage ImgRingLine6;


    UPROPERTY(BindWidget)
    UImage ImgSelectIcon;

    UPROPERTY(BindWidget)
    UCommonTextBlock SelectItemInfo;

    UPROPERTY(BindWidget)
    UCommonTextBlock SelectItemName;

    UPROPERTY(BindWidget)
    UCommonTextBlock TxtNum;

}