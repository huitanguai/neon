UCLASS(Blueprintable)
class UAbilityConfig1004 : UDataAsset
{
// #region REGION BombardCommandCenter
    UPROPERTY(EditDefaultsOnly, Category = "BombardCommandCenter")
    bool bDrawDebug = true;

    UPROPERTY(EditDefaultsOnly, Category = "BombardCommandCenter")
    float32 BombardCommandCenterSkillCD = 90.0f;

    UPROPERTY(EditDefaultsOnly, Category = "BombardCommandCenter", Meta = (DisplayName = "技能持续总时长(秒)"))
    float32 TotalActiveDuration = 30.0f;

    UPROPERTY(EditDefaultsOnly, Category = "BombardCommandCenter")
    FDataRegistryId RegistryId;

    UPROPERTY(EditDefaultsOnly, Category = "BombardCommandCenter", Meta = (DisplayName = "导弹生成位置在火车头的偏移"))
    FVector SpawnOffset = FVector(0.f, 0.f, 1500.f);

    UPROPERTY(EditDefaultsOnly, Category = "BombardCommandCenter", Meta = (DisplayName = "追踪目标点的偏移X"))
    float HomingLocOffsetX = 300.f;

    UPROPERTY(EditDefaultsOnly, Category = "BombardCommandCenter", Meta = (DisplayName = "追踪目标点的偏移Y"))
    float HomingLocOffsetY = 300.f;

    UPROPERTY(EditDefaultsOnly, Category = "BombardCommandCenter", Meta = (DisplayName = "散布力度", UIMin = "0.0", UIMax = "0.1", ClampMin = "0.0", ClampMax = "0.1"))
    float32 SpreadIntensity = 0.05f;

    UPROPERTY(EditDefaultsOnly, Category = "BombardCommandCenter", Meta = (DisplayName = "目标区域内圈半径"))
    float32 TargetInnerRadius = 1000.f;

    UPROPERTY(EditDefaultsOnly, Category = "BombardCommandCenter", Meta = (DisplayName = "目标区域外圈半径"))
    float32 TargetOuterRadius = 3000.f;

    UPROPERTY(EditDefaultsOnly, Category = "BombardCommandCenter", Meta = (DisplayName = "每轮齐射弹药数"))
    int32 ShotsPerVolley = 3;

    UPROPERTY(EditDefaultsOnly, Category = "BombardCommandCenter", Meta = (DisplayName = "单发间隔(秒)"))
    float32 ShotInterval = 0.4f;

    UPROPERTY(EditDefaultsOnly, Category = "BombardCommandCenter", Meta = (DisplayName = "最小轮间歇(秒)"))
    float32 MinVolleyInterval = 3.0f;

    UPROPERTY(EditDefaultsOnly, Category = "BombardCommandCenter", Meta = (DisplayName = "最大轮间歇(秒)"))
    float32 MaxVolleyInterval = 6.0f;

    UPROPERTY(EditDefaultsOnly, Category = "BombardCommandCenter", Meta = (DisplayName = "锁定特效 地面的贴花粒子"))
    TObjectPtr<UNiagaraSystem> LockingDecalNiagara;

    UPROPERTY(EditDefaultsOnly, Category = "BombardCommandCenter", Meta = (DisplayName = "锁定特效 空中的粒子"))
    TObjectPtr<UNiagaraSystem> LockingAirNiagara;

    UPROPERTY(EditDefaultsOnly, Category = "BombardCommandCenter", Meta = (DisplayName = "请求轰炸蒙太奇"))
    TObjectPtr<UAnimMontage> RequestBombardmentMontage;

    UPROPERTY(EditDefaultsOnly, Category = "BombardCommandCenter", Meta = (DisplayName = "天线特效"))
    TObjectPtr<UNiagaraSystem> AntennaEffect;

    UPROPERTY(EditDefaultsOnly, Category = "BombardCommandCenter", Meta = (DisplayName = "天线特效颜色"))
    FLinearColor AntennaEffectColor = FLinearColor(1.00, 0.243, 0.243);

    UPROPERTY(EditDefaultsOnly, Category = "BombardCommandCenter", Meta = (DisplayName = "天线特效显示时间"))
    float32 AntennaEffectDuration = 1.0f;
// #endregion REGION BombardCommandCenter

// #region REGION Audio
    // TODO Combined with 
    UPROPERTY(EditAnywhere, Category="Audio|CC")
	UAkAudioEvent AimLoopAudio;

    UPROPERTY(EditAnywhere, Category="Audio|CC")
	UAkAudioEvent AimFinishedAudio;
// #endregion

// #region REGION Voice
    // TODO Combined with 
    UPROPERTY(EditAnywhere, Category="Audio|Voice")
	UAkAudioEvent BombardReleaseAudio;

    
    UPROPERTY(EditAnywhere, Category="Audio|Voice")
	UAkAudioEvent SummonMatesReleaseAudio;

    
    UPROPERTY(EditAnywhere, Category="Audio|CC")
	UAkAudioEvent NiagaraStartAudio;
// #endregion
}