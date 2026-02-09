UCLASS(Blueprintable)
class UGeneratorTransformerConfig : UInteractDeviceCompatibleConfigBase
{
// #region REGION UI
    UPROPERTY(EditAnywhere, Category = "Config|UI")
    TArray<FTaskDevice_Step> UIData;
// #endregion REGION UI
    UPROPERTY(EditAnywhere, Category = "Config|Sound")
    TObjectPtr<UAkAudioEvent> RightSound;
    UPROPERTY(EditAnywhere, Category = "Config|Sound")
    TObjectPtr<UAkAudioEvent> ErrorSound;
    UPROPERTY(EditAnywhere, Category = "Config|Sound")
    TObjectPtr<UAkAudioEvent> ActiveSound;

    UPROPERTY(EditAnywhere, Category = "Config|Game", DisplayName = "进度条低数值")
    FLinearColor LowColor = FLinearColor(0.61f, 0.058f, 0.058f, 1.0f);
    UPROPERTY(EditAnywhere, Category = "Config|Game", DisplayName = "色块数量")
    int32 IconCount = 1;
    UPROPERTY(EditAnywhere, Category = "Config|Game", DisplayName = "每个色块长度")
    int32 IconLength = 1;
    //-1表示随机，0-288手动固定
    UPROPERTY(EditAnywhere, Category = "Config|Game", DisplayName = "指针起始角度")
    int32 PtrPoisition = -1;
    UPROPERTY(EditAnywhere, Category = "Config|Game", DisplayName = "指针转动速度")
    float PtrSpeed = 5;
    UPROPERTY(EditAnywhere, Category = "Config|Game", DisplayName = "激活持续时间")
    float ActiveTime = 30;
    UPROPERTY(EditAnywhere, Category = "Config|Game", DisplayName = "UI交互Tag")
    FGameplayTag PlayTag = GameplayTags::InputTag_Interact_Device_S;
    UPROPERTY(EditAnywhere, Category = "Config|Game", DisplayName = "回拉Tag")
    FGameplayTag ResetTag = GameplayTags::InputTag_Interact_Device_W;
};