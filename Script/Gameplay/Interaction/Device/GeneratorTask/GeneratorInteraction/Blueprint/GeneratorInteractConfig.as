/*
    ZLY:待总结
*/

struct FTaskDevice_Step
{
    //0start 1期间  2结束
    UPROPERTY(EditAnywhere)
    int32 StepEnum;
    UPROPERTY(EditAnywhere)
    FMO_ProgressData StepData;
    UPROPERTY(EditAnywhere)
    bool bShowButton;
}

UCLASS(Blueprintable)
class UGeneratorInteractConfig : UInteractDeviceCompatibleConfigBase
{
// #region REGION UI
    UPROPERTY(EditAnywhere, Category = "Config|UI")
    TArray<FTaskDevice_Step> UIData;
    UPROPERTY(EditAnywhere, Category = "Config|Sound")
    TObjectPtr<UAkAudioEvent> RightSound;
// #endregion REGION UI
    // UPROPERTY(EditAnywhere, Category = "Config|StartNiagara")
    // float Niagara01HidTime = 1;
    // UPROPERTY(EditAnywhere, Category = "Config|StartNiagara")
    // float Niagara01WaitTime = 1;
    // UPROPERTY(EditAnywhere, Category = "Config|StartNiagara")
    // float Niagara02HidTime = 2;
    // UPROPERTY(EditAnywhere, Category = "Config|StartNiagara")
    // float Niagara02WaitTime = 2;
    // UPROPERTY(EditAnywhere, Category = "Config|StartNiagara")
    // float Niagara03HidTime = 2;
    // UPROPERTY(EditAnywhere, Category = "Config|StartNiagara")
    // float Niagara03WaitTime = 2;
    // UPROPERTY(EditAnywhere, Category = "Config|StartNiagara")
    // float Niagara04HidTime = 2;
    // UPROPERTY(EditAnywhere, Category = "Config|StartNiagara")
    // float Niagara04WaitTime = 2;
    UPROPERTY(EditAnywhere, Category = "Config|UIStep")
    float Step1WaitTime = 2;
    UPROPERTY(EditAnywhere, Category = "Config|UIStep")
    float Step2WaitTime = 3;
    UPROPERTY(EditAnywhere, Category = "Config|UIStep")
    float Step4WaitTime = 2;
    UPROPERTY(EditAnywhere, Category = "Config|NS|Start", meta=(DisplayName="Start特效播放时长"))
    TArray<float> StartNSTime;
    UPROPERTY(EditAnywhere, Category = "Config|NS|Loading", meta=(DisplayName="Loading特效播放时长"))
    TArray<float> LoadingNSTime;
    UPROPERTY(EditAnywhere, Category = "Config|NS|Config")
    float TwinkleIntensity = 0.4f;
    UPROPERTY(EditAnywhere, DisplayName = "任务进度配置")
    TMap<int32,int32> SetToUIProgressMap;
};