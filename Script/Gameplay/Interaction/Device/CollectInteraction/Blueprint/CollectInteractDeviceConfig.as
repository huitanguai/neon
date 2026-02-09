UCLASS(Blueprintable)
class UCollectInteractDeviceConfig : UInteractDeviceCompatibleConfigBase
{
// #region REGION 音效
    UPROPERTY(EditAnywhere, Category = "Config|Sound")
    TObjectPtr<UAkAudioEvent> RightSound;
    UPROPERTY(EditAnywhere, Category = "Config|Sound")
    TObjectPtr<UAkAudioEvent> WrongSound;
// #endregion REGION 音效

// #region REGION 资源收集步骤1
    UPROPERTY(EditAnywhere, Category = "Config|Step1")
    TArray<FVector2D> InteractRange;
    UPROPERTY(EditAnywhere, Category = "Config|Step1")
    TArray<FGameplayTag> InputTagCfg;
    UPROPERTY(EditAnywhere, Category = "Config|Step1")
    TArray<FSonarData> SonarCfg;
    UPROPERTY(EditAnywhere, Category = "Config|Step1")
    TArray<FCircleData> CircleCfg;
// #endregion REGION 资源收集步骤1

// #region REGION 资源收集步骤2
    UPROPERTY(EditAnywhere, Category = "Config|Step2")
    FGameplayTag UpInputTag;
    UPROPERTY(EditAnywhere, Category = "Config|Step2")
    FGameplayTag DownInputTag;
    UPROPERTY(EditAnywhere, Category = "Config|Step2")
    float MoveSpeed = 100.f;
    UPROPERTY(EditAnywhere, Category = "Config|Step2")
    FVector2D MoveRange = FVector2D(100.f, 450.f);
// #endregion REGION 资源收集步骤2
};