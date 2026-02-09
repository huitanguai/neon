UCLASS()
class UElecFenceConfig : UDataAsset
{
    // 电环Socket命名
    UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "Socket|Ring")
    FName ElecRingLow = FName("Low");
    
    // 电环Socket命名
    UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "Socket|Ring")
    FName ElectRingMid = FName("Mid");

    // 电环Socket命名
    UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "Socket|Ring")
    FName ElectRingHigh = FName("High");

    // 电流连接速度, 单位cm/s
    UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "Config|Linking")
    float LinkSpeed = 300.0f;

    // 连接距离阈值
    UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "Config|Linking")
    float LinkedTolerance = 50.0f;

    // 电流连接特效
    UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "Effect|Linking")
    TSoftObjectPtr<UNiagaraSystem> LinkingEffect;

    // 电流爆炸特效
    UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "Effect|Linking")
    TSoftObjectPtr<UNiagaraSystem> ExplosionEffect;

    // 常驻电流特效
    UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "Effect|Linked")
    TSoftObjectPtr<UNiagaraSystem> ResidentEffect;

    // Mid 层电流常驻特效（为空则不生成）
    UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "Effect|Linked")
    TSoftObjectPtr<UNiagaraSystem> LinkingEffectMid;

    // 应激电流特效
    UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "Effect|Touch")
    TSoftObjectPtr<UNiagaraSystem> HitEffect;

    // 触碰爆闪特效
    UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "Effect|Touch")
    TSoftObjectPtr<UNiagaraSystem> TouchEffect;

	// 碰撞检测对象类型
	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "Config|Damage")
	TArray<EObjectTypeQuery> ObjectTypes;

    // 检测胶囊体半径
    UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "Config|Damage")
    float CapsuleRadius = 50.0f;

    // 电网厚度（cm），用于盒体检测的横向厚度
    UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "Config|Detect")
    float FenceThickness = 20.0f;

    // 伤害间隔时间
    UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "Config|Damage")
    float DamageInterval = 0.5f;
    
    // 玩家检测间隔时间
    UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "Config|Detect")
    float PlayerDetectInterval = 0.05f;

    // 公共的业务伤害字段
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Config|Damage")
    FNeonUnifiedDamageConfig CommonDamageConfig;

    // 是否应用Buff
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Config|Buff")
	bool bIsApplyBuff = false;
	
    // 电击减速Buff
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Config|Buff", meta=(EditCondition="bIsApplyBuff"))
	FBuffConfig ElecBuffConfig;

    // 技能持续时间
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Config|Recycle")
    float DurationTime = 10.0f;

    // 电流断开特效
    UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "Effect|Recycle")
    TSoftObjectPtr<UNiagaraSystem> DisconnectEffect;

    // 开始链接时电流音效
    UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "Sound|Linking")
    TSoftObjectPtr<UAkAudioEvent> LinkingAudio;

    // 暂停电流链接音效
    UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "Sound|Linking")
    TSoftObjectPtr<UAkAudioEvent> StopLinkAudio;

    // 链接成功时电火花音效
    UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "Sound|Linking")
    TSoftObjectPtr<UAkAudioEvent> ExplosionAudio;

    // 链接完成时电网常驻音效
    UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "Sound|Linked")
    TSoftObjectPtr<UAkAudioEvent> ResidentAudio;

    // 玩家或怪物触碰电网音效
    UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "Sound|Touch")
    TSoftObjectPtr<UAkAudioEvent> TouchAudio;

    // 回收音效
    UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "Sound|Recycle")
    TSoftObjectPtr<UAkAudioEvent> RecycleAudio;

    // 是否绘制电网调试框
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Config|Debug")
    bool bDrawDebug = false;
}
