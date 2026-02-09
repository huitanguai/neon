class UMiningMachineCfg : UInteractStepDeviceConfigBase
{
    UPROPERTY(EditAnywhere, Category = "Config|NS|Start", meta=(DisplayName="Start特效播放时长"))
    TArray<float> StartNSTime;
    UPROPERTY(EditAnywhere, Category = "Config|NS|Loading", meta=(DisplayName="Loading特效播放时长"))
    TArray<float> LoadingNSTime;

    UPROPERTY(EditAnywhere, Category = "Config|NS|Loading", meta=(DisplayName="加载时长"))
    float LoadingTime = 3.0f;

    UPROPERTY(EditAnywhere, Category = "Config|UI")
    FVector2D ConfirmBtnWidgetSize = FVector2D(2442,1280);

    UPROPERTY(EditAnywhere, Category = "Config|UI")
    FVector2D PositionWidgetSize = FVector2D(2442,1280);
    
}