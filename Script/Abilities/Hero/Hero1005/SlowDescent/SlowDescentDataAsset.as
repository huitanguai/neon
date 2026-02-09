


UCLASS()
class USlowDescentDataAsset_AS : USlowDescentDataAsset
{

	//是否绘制检测
    default bIsDrawCollision = false;
    //检测轮询间隔
    default CustomTickInterval = 0.1f;

    //判断高度(高度低于这个数值则会激活)
	default TraceHeght = 500.f;

    default NetDelay = 20.f;
    //缓降后平移速度
    UPROPERTY(EditDefaultsOnly,Category = "Params")
    float MoveSpeed = 200.f;
    //缓降（被动1）下降速度
    UPROPERTY(EditDefaultsOnly,Category = "Params")
    float SlowDescentSpeed = -200.f;

    //缓降（被动1）回正速度
    UPROPERTY(EditDefaultsOnly,Category = "Params")
    float SlowDescentReturnSpeed = 500.f;

    //缓降（被动1）平移最大速度
    UPROPERTY(EditDefaultsOnly,Category = "Params")
    float SlowDescentMaxMoveSpeed = 800.f;


    //紧急缓降（被动2）技能取消插值速度
    UPROPERTY(EditDefaultsOnly,Category = "Params")
    float CancelEmergencyDescentLerpSpeed = -50.f;
    //紧急缓降（被动2）缓降时间
    UPROPERTY(EditDefaultsOnly,Category = "Params")
    float EmergencyDescentDuration = 0.3f;

    //紧急缓降（被动2）是否插值水平速度到0
    UPROPERTY(EditDefaultsOnly,Category = "Params")
    bool bIsApplyHorizontalLerp = true;

    //起跳效果tag
    UPROPERTY(EditDefaultsOnly,Category = "Params|GC")
    FGameplayTag GCDescentTag;

    //被动一效果tag
    UPROPERTY(EditDefaultsOnly,Category = "Params|GC")
    FGameplayTag SlowDescentJetGCTag;

    //紧急缓降（被动1）喷气特效
    UPROPERTY(EditDefaultsOnly,Category = "Params|FX")
    TObjectPtr<UNiagaraSystem> SlowDescentJetFX;

    //紧急缓降（被动2）喷气特效TAG
    UPROPERTY(EditDefaultsOnly,Category = "Params|FX")
    FGameplayTag JetFXTag;
    //紧急缓降（被动2）烟雾特效TAG
    UPROPERTY(EditDefaultsOnly,Category = "Params|FX")
    FGameplayTag FogFXTag;

    //紧急缓降（被动2）喷气特效
    UPROPERTY(EditDefaultsOnly,Category = "Params|FX")
    TObjectPtr<UNiagaraSystem> JetFX;

    //紧急缓降（被动2）烟雾特效
    UPROPERTY(EditDefaultsOnly,Category = "Params|FX")
    TObjectPtr<UNiagaraSystem> FogFX;

    //紧急缓降（被动2）未持枪开始动作
    UPROPERTY(EditDefaultsOnly,Category = "Params|Montage|Emergency")
    TObjectPtr<UAnimMontage> JetMontage;
    //紧急缓降（被动2）持枪开始动作
    UPROPERTY(EditDefaultsOnly,Category = "Params|Montage|Emergency")
    TObjectPtr<UAnimMontage> JetMontage_Gun;
    //紧急缓降（被动2）未持枪落地动作
    UPROPERTY(EditDefaultsOnly,Category = "Params|Montage|Emergency")
    TObjectPtr<UAnimMontage> LandMontage;
    //紧急缓降（被动2）持枪落地动作
    UPROPERTY(EditDefaultsOnly,Category = "Params|Montage|Emergency")
    TObjectPtr<UAnimMontage> LandMontage_Gun;

    //缓降（被动1）横移动作
    UPROPERTY(EditDefaultsOnly,Category = "Params|Montage|Slow")
    TArray<TObjectPtr<UAnimMontage>> SlowDescentMontages;

    //音效
    //缓降开始音效
    UPROPERTY(EditDefaultsOnly,Category = "Params|Sound")
    TObjectPtr<UAkAudioEvent> SlowDescentSound_Start;
    //缓降结束音效
    UPROPERTY(EditDefaultsOnly,Category = "Params|Sound")
    TObjectPtr<UAkAudioEvent> SlowDescentSound_End;
    //被动2 紧急缓降结束音效
    UPROPERTY(EditDefaultsOnly,Category = "Params|Sound")
    TObjectPtr<UAkAudioEvent> EmergencyDescentSound;

    // 按下多长时间判定为“长按”，建议 0.2s - 0.3s
    UPROPERTY(EditDefaultsOnly, Category = "Params|Duration")
    float LongPressThreshold = 0.25f;
};