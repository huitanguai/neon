
UCLASS()
class UNeonScriptHomingAreaConfig : UDataAsset
{
    UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "HomingArea")
    TArray<int32> TransformWeaponItemID;

    // 索敌区域半径
    UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "HomingArea")
    float AreaRadius = 1000.0f;

    // 索敌区域高度
    UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "HomingArea")
    float AreaHeight = 1000.0f;

    // 保护罩特效
    UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "Effect")
    TSoftObjectPtr<UNiagaraSystem> AreaRangeEffect;

    // 保护罩曲线
    UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "Effect")
    TObjectPtr<UCurveFloat> AreaEffectCurve;

    // 脉冲轨迹特效
    UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "Effect")
    TSoftObjectPtr<UNiagaraSystem> TraceEffect;

    // 轨迹持续时长
    UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "Effect")
    float TraceEffectDuration = 2.0f;

    // 怪物受击特效
    UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "Effect")
    TSoftObjectPtr<UNiagaraSystem> HitEffect;

    // 跳弹特效
    UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "Effect")
    TSoftObjectPtr<UNiagaraSystem> JumpBulletffect;

    // 随机受击点半径
    UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "Effect")
    float RandomRadius = 100.0f;

    // 怪物受击音效
    UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "Sound")
    TSoftObjectPtr<UAkAudioEvent> HitAudio;

    // 跳弹音效
    UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "Sound")
    TSoftObjectPtr<UAkAudioEvent> JumpBulletAudio;

    // 领域激活音效
    UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "Sound")
    TSoftObjectPtr<UAkAudioEvent> AreaActivateAudio;

    // 领域结束音效
    UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "Sound")
    TSoftObjectPtr<UAkAudioEvent> AreaEndAudio;

    // 无人机持续投影和飞行音效
    UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "Sound")
    TSoftObjectPtr<UAkAudioEvent> DronesLoopAudio;

    // 子弹转换音效
    UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "Sound")
    TSoftObjectPtr<UAkAudioEvent> BulletTransAudio;

    // 碰撞检测对象类型
	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "Dete")
	TArray<EObjectTypeQuery> DeteObjectTypes;

    // 射线检测延长距离, 基于入射方向延长
    UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "Dete")
    float ExtendLength = 10000.0f;

    // 伤害业务字段
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Damage")
    FNeonUnifiedDamageConfig CommonDamageConfig;

    // 领域装置回收延迟时间
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Recycle")
    float RecycleDuration = 30.0f;

    // 是否绘制调试信息
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Debug")
    bool bDrawDebug = false;
}