

UCLASS()
class USuperJumpDataAsset : UPrimaryDataAsset
{

    UPROPERTY(BlueprintReadWrite,Category = "Config")
    TSoftObjectPtr<UCurveFloat> VerticalSpeedCurve;

    UPROPERTY(BlueprintReadWrite,Category = "Config")
    TSoftObjectPtr<UCurveFloat> HorizontalSpeedCurve;

    UPROPERTY(BlueprintReadWrite,Category = "Config")
    float SkillLastTime = 1.f;

    UPROPERTY(BlueprintReadWrite,Category = "Config")
    float EndVeloZ = 6.f;

    //起跳蒙太奇
    UPROPERTY(EditDefaultsOnly,Category = "Config")
    TObjectPtr<UAnimMontage> JumpMontage;
    //起跳蒙太奇(空手)
    UPROPERTY(EditDefaultsOnly,Category = "Config")
    TObjectPtr<UAnimMontage> JumpMontageWithoutGun;
    //起跳效果tag
    UPROPERTY(EditDefaultsOnly,Category = "Config")
    FGameplayTag GCJumpTag;
    //即将结束跳跃效果tag
    UPROPERTY(EditDefaultsOnly,Category = "Config")
    FGameplayTag GCJumpEndTag;
    //起跳特效
    UPROPERTY(EditDefaultsOnly,Category = "Config")
    TSoftObjectPtr<UNiagaraSystem> JumpFX;
    //即将结束跳跃特效
    UPROPERTY(EditDefaultsOnly,Category = "Config")
    TSoftObjectPtr<UNiagaraSystem> JumpEndFX;

    //音效
    //起跳音效
    UPROPERTY(EditDefaultsOnly,Category = "Config|Sound")
    TObjectPtr<UAkAudioEvent> SuperJumpSound_Jump; 
    //起跳音效2
    UPROPERTY(EditDefaultsOnly,Category = "Config|Sound")
    TObjectPtr<UAkAudioEvent> SuperJumpSound_JumpStart; 
    //起跳英雄语音
    UPROPERTY(EditDefaultsOnly,Category = "Config|Sound")
    TObjectPtr<UAkAudioEvent> HeroJumpEventSound; 

    //相机模式class
    UPROPERTY(EditDefaultsOnly,Category = "GA |Camera")
    TSubclassOf<UNeonCameraMode> CameraModeClass;
    UPROPERTY(EditDefaultsOnly,Category = "GA |Camera")
    TArray<FCameraType> CurveArray;
    


};