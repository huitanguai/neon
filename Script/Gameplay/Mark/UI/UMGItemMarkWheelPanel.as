class UUMGItemMarkWheelPanel: UUMGExtUserWidget
{
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
    TObjectPtr<UInputMappingContext> WheelHudIMappingContext;// 轮盘输入映射上下文
    UPROPERTY(EditAnywhere, Category = "Input")
    UInputAction MouseAction; //IA输入
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
    int32 InputMapPriority = 2;// 轮盘输入映射上下文的优先级
    UPROPERTY(Category = "Input")
    float MouseMinTriggerValue = 10;

    UPROPERTY()
    TSoftObjectPtr<UAkAudioEvent> AudioEvent;

    UPROPERTY(Category = "Config")
    const int32 MaxItemNum = 5;
    UPROPERTY(Category = "Config")
    float ItemAngle = 72;
    UPROPERTY(Category = "Config")
    float PerFramLerpAngle = 30; 
}