struct FIndexNSParam
{
    UPROPERTY(EditAnywhere, meta=(DisplayName="炮台颜色特效参数名"))
    FName ColorParamName;

    UPROPERTY(EditAnywhere, meta=(DisplayName="电缆断裂特效参数名"))
    FName CableBrokenParamName;

    UPROPERTY(EditAnywhere, meta=(DisplayName="缺弹药特效参数名"))
    FName LackOfAmmoParamName;
}

struct FDestroyableActorParam
{
    UPROPERTY(EditAnywhere, meta=(DisplayName="祟障对象类型"))
	TSubclassOf<AFortressDestroyableActor> DestroyableActorClass;

    UPROPERTY(EditAnywhere, meta=(DisplayName="变换"))
    FTransform Transform;
}

UCLASS(Blueprintable)
class UFortressInteractDeviceConfig : UInteractStepDeviceConfigBase
{
// #region REGION NS
    UPROPERTY(EditAnywhere, Category = "Config|NS", meta=(DisplayName="炮台Index和对应特效参数"))
    TMap<int32, FIndexNSParam> IndexToNSParamDic;

    UPROPERTY(EditAnywhere, Category = "Config|NS|SmallTurret", meta=(DisplayName="炮台正常特效颜色"))
    FLinearColor NormalColor = FLinearColor(1.0f, 1.0f, 1.0f, 1.0f);

    UPROPERTY(EditAnywhere, Category = "Config|NS|SmallTurret", meta=(DisplayName="炮台损坏特效颜色"))
    FLinearColor BrokenColor = FLinearColor(1.0f, 0.0f, 0.0f, 1.0f);

    UPROPERTY(EditAnywhere, Category = "Config|NS|Start", meta=(DisplayName="Start特效播放时长"))
    TArray<float> StartNSTime;
    UPROPERTY(EditAnywhere, Category = "Config|NS|Loading", meta=(DisplayName="Loading特效播放时长"))
    TArray<float> LoadingNSTime;
// #endregion REGION NS

// #region REGION Other
    UPROPERTY(EditAnywhere, Category = "Config|Other")
    int32 DestroyableActorID = 1111;
    UPROPERTY(EditAnywhere, Category = "Config|Other")
    int32 HugeTurretDoorActorID = 9999;
    UPROPERTY(EditAnywhere, Category = "Config|Other")
    int32 CannonPedestalActorID = 9999;
    UPROPERTY(EditAnywhere, Category = "Config|Other")
    int32 CannonCableActorID = 2222;
    UPROPERTY(EditAnywhere, Category = "Config|Other")
    int32 SearchDistance = 2000;
    UPROPERTY(EditAnywhere, Category = "Config|Other")
    int32 HugeTurretID = 1;
    UPROPERTY(EditAnywhere, Category = "Config|Other")
    int32 SmallTurretID = 2;

    UPROPERTY(EditAnywhere, Category = "Config|Other")
    FVector2D ConfirmBtnWidgetSize = FVector2D(2442,1280);

    UPROPERTY(EditAnywhere, Category = "Config|Other")
    FVector2D PositionWidgetSize = FVector2D(2442,1280);

// #endregion REGION Other

//#region REGION 交互步骤1
    UPROPERTY(EditAnywhere, Category = "Config|Step1", meta=(DisplayName="加载时长"))
    float LoadingTime = 4.0f;
    UPROPERTY(EditAnywhere, Category = "Config|Step1", meta=(DisplayName="加载后退出交互延时"))
    float LoadingDeactiveDelay = 0.0f;
//#endregion REGION 交互步骤1

//#region REGION 交互步骤3-开舱门
    UPROPERTY(EditAnywhere, Category = "Config|Step3", meta=(DisplayName="开舱门倒计时时长(s)"))
    int32 CountDownTime = 2;
    UPROPERTY(EditAnywhere, Category = "Config|Step3", meta=(DisplayName="开舱门特效参数值(Door_Animation)"))
    float Door_AnimationParamValue = 1.0f;
    UPROPERTY(EditAnywhere, Category = "Config|Step3", meta=(DisplayName="开舱门特效播放时间(Door_Animation)"))
    float Door_AnimationTime = 1.0f;
    UPROPERTY(EditAnywhere, Category = "Config|Step3", meta=(DisplayName="开舱门输入后退出交互延时"))
    float OpenDoorDeactiveDelay = 0.0f;
//#endregion REGION 交互步骤3

//#region REGION 交互步骤4-升起巨炮
    UPROPERTY(EditAnywhere, Category = "Config|Step4", meta=(DisplayName="巨炮升起特效参数值(Gun_Anim)"))
    float Gun_AnimParamValue = 1.0f;
    UPROPERTY(EditAnywhere, Category = "Config|Step4", meta=(DisplayName="巨炮升起特效播放时间(Gun_Anim)"))
    float Gun_AnimationTime = 1.0f;
    UPROPERTY(EditAnywhere, Category = "Config|Step4", meta=(DisplayName="巨炮升起动画蒙太奇时间"))
    float RiseAnimMontageTime = 3.0f;
    UPROPERTY(EditAnywhere, Category = "Config|Step4", meta=(DisplayName="巨炮升起动画蒙太奇"))
    TObjectPtr<UAnimMontage> RiseAnimMontage;
    UPROPERTY(EditAnywhere, Category = "Config|Step4", meta=(DisplayName="升巨炮输入后退出交互延时"))
    float RiseDeactiveDelay = 0.0f;
    UPROPERTY(EditAnywhere, Category= "Config|Step4", meta=(DisplayName="巨炮升起音效"))
	TSoftObjectPtr<UAkAudioEvent> TurretRiseAudio;
//#endregion REGION 交互步骤4

//#region REGION 交互步骤5-清除祟障
    UPROPERTY(EditAnywhere, Category = "Config|Step5", meta=(DisplayName="清除所有祟障后退出交互延时"))
    float DestroyAllActorDeactiveDelay = 0.0f;
    UPROPERTY(EditAnywhere, Category = "Config|Step5", meta=(DisplayName="可破坏物参数"))
    TArray<FDestroyableActorParam> DestroyableActorParams;
//#endregion REGION 交互步骤5

//#region REGION 交互步骤6-伸出炮管
    UPROPERTY(EditAnywhere, Category = "Config|Step6", meta=(DisplayName="炮管伸出动画蒙太奇时间"))
    float StretchOutMontageTime = 3.0f;
    UPROPERTY(EditAnywhere, Category = "Config|Step6", meta=(DisplayName="炮管伸出动画蒙太奇"))
    TObjectPtr<UAnimMontage> StretchOutAnimMontage;
    UPROPERTY(EditAnywhere, Category= "Config|Step6", meta=(DisplayName="炮管伸出音效"))
	TSoftObjectPtr<UAkAudioEvent> StretchOutAudio;
    UPROPERTY(EditAnywhere, Category = "Config|Step6", meta=(DisplayName="炮管伸出完成后是否自动激活巨炮"))
    bool bAutoActiveHugeTurret = false;
//#endregion REGION 交互步骤6

//#region REGION 交互步骤7-启动巨炮
    UPROPERTY(EditAnywhere, Category = "Config|Step7", meta=(DisplayName="开启巨炮输入后退出交互延时"))
    float LaunchDeactiveDelay = 0.0f;
//#endregion REGION 交互步骤7
};