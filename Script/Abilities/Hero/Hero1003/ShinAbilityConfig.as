UCLASS(Blueprintable)
class UShinAbilityConfig : UDataAsset
{
// #region REGION 隐身配置
	// 隐身技能CD
	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "隐身配置", meta=(DisplayName="隐身技能CD"))
	float InvisibleSkillCD = 30.f;
	
	// 隐身加速倍率
	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "隐身配置", meta=(DisplayName="隐身加速倍率"))
	float InvisibleAccelerationRate = 1.2f;
	
	// 最小取消技能间隔
	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "隐身配置", meta=(DisplayName="最小取消技能间隔"))
	float MinCancelTime = 0.5f;

	// 隐身持续时间
	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "隐身配置", meta=(DisplayName="隐身持续时间"))
	float InvisibleTime = 8.f;

	// 免死触发隐身持续时间
	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "隐身配置", meta=(DisplayName="免死触发隐身持续时间"))
	float CheatDeathInvisibleTime = 2.f;

	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "隐身配置", meta=(DisplayName="隐身渐隐过渡时间"))
	float InvisibleFadeOutDuration = 3.f;

	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "隐身配置", meta=(DisplayName="隐身渐显过渡时间"))
	float InvisibleFadeInDuration = 3.f;

	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "隐身配置", meta=(DisplayName="隐身触发语音"))
	TObjectPtr<UAkAudioEvent> InvisibleTriggerVoiceAudioEvent;

	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "隐身配置", meta=(DisplayName="进入隐身音效"))
	TSoftObjectPtr<UAkAudioEvent> EnterInvisibleAudioEvent;

	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "隐身配置", meta=(DisplayName="退出隐身音效"))
	TSoftObjectPtr<UAkAudioEvent> ExitInvisibleAudioEvent;

// #endregion 隐身配置

// #region REGION 诱饵配置
	// 诱饵技能CD
	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "诱饵配置", meta=(DisplayName="诱饵技能CD"))
	float BaitSkillCD = 30.f;

	// 释放诱饵无敌时间
	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "诱饵配置", meta=(DisplayName="释放诱饵无敌时间"))
	float SpawnBaitInvincibleTime = 0.5f;

	// 长短按区分时间
	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "诱饵配置", meta=(DisplayName="长短按区分时间"))
	float SwitchTime = 0.5f;

	// 诱饵引爆最短响应时间
	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "诱饵配置", meta=(DisplayName="诱饵引爆最短响应时间"))
	float MinDetonationTime = 2.f;

	// 诱饵持续时间
	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "诱饵配置", meta=(DisplayName="诱饵持续时间"))
	float BaitSustainTime = 10.f;

	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "诱饵配置", meta=(DisplayName="诱饵材质替换过渡时间"))
	float BaitFadeOutDuration = 3.f;

	// 诱饵移动目标选点最大距离
	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "诱饵配置", meta=(DisplayName="诱饵移动目标选点最大距离"))
	float MaxTargetLocDistance = 1000.f;

	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "诱饵配置", meta=(DisplayName="诱饵选点特效"))
	TObjectPtr<UNiagaraSystem> SelectPointEffect;
	
	// 诱饵移动时间
	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "诱饵配置", meta=(DisplayName="诱饵移动时间"))
	float BaitMoveTime = 3.f;

	// 诱饵移动速度比例
	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "诱饵配置", meta=(DisplayName="诱饵移动速度比例"))
	float BaitSpeedScale = 1.2f;

	// 生成诱饵时检测前方障碍物的距离
	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "诱饵配置", meta=(DisplayName="生成诱饵时检测前方障碍物的距离"))
	float SpawnLength = 200.f;

	// 球体检测半径
	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "诱饵配置", meta=(DisplayName="球体检测半径"))
	float TraceSphereRadius = 10.f;

	// 射线检测后退步长
	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "诱饵配置", meta=(DisplayName="射线检测后退步长"))
	float StepBackDistance = 20.f;

	// 诱饵生成的最近距离
	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "诱饵配置", meta=(DisplayName="诱饵生成的最近距离"))
	float MinTraceDistance = 50.f;

	// 向上检测的步数
	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "诱饵配置", meta=(DisplayName="向上检测的步数"))
	int32 TraceAboveSteps = 5;

	// 诱饵移动向前检测距离
	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "诱饵配置", meta=(DisplayName="诱饵移动向前检测距离"))
	float TraceDistance = 150.f;

	// 生成诱饵时检测前方平台的最大高度
	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "诱饵配置", meta=(ClampMin="30", UIMin="30", DisplayName="生成诱饵时检测前方平台的最大高度"))
	float MaxTryHeightAbove = 60.f;

	// 生成诱饵时检测前方下斜坡的最高落差
	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "诱饵配置", meta=(DisplayName="生成诱饵时检测前方下斜坡的最高落差"))
	float MaxTryHeightBelow = 100.f;

	// 诱饵类
	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "诱饵配置", meta=(DisplayName="诱饵类"))
	TSubclassOf<ANeonAIBotCharacterBase> BaitClass;

	// 诱饵属性表
	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "诱饵配置", meta=(DisplayName="诱饵属性配置表"))
	TObjectPtr<UDataTable> BaitAttributesTable;

	// 诱饵对AI影响的覆盖范围
	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "诱饵配置", meta=(DisplayName="诱饵对AI影响的覆盖范围"))
	float BaitAIOverlapRadius = 5000.f;

	// 诱饵受击材质GlitchFrequency的值
	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "诱饵配置", meta=(DisplayName="诱饵受击材质GlitchFrequency的值"))
	float GlitchFrequencyValue = 2.f;
	
	// 诱饵受击材质变化的时间
	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "诱饵配置", meta=(DisplayName="诱饵受击之后材质变化的时间"))
	float BaitHitFadeOutDuration = 0.5f;

	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "诱饵配置", meta=(DisplayName="释放成功语音"))
	TObjectPtr<UAkAudioEvent> SpawnBaitSuccessVoiceAudioEvent;

	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "诱饵配置", meta=(DisplayName="诱饵爆炸语音"))
	TObjectPtr<UAkAudioEvent> ExplosionVoiceAudioEvent;

	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "诱饵配置", meta=(DisplayName="释放失败音效"))
	TSoftObjectPtr<UAkAudioEvent> SpawnBaitFailedAudioEvent;

	// 爆炸相关配置
	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "诱饵配置", meta=(DisplayName="爆炸相关配置"))
	FBaitExplosionData BaitExplosionData;
// #endregion 诱饵配置

// #region REGION 蓄力军刀配置
	// 蓄力军刀CD
	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "蓄力军刀配置", meta=(DisplayName="蓄力军刀CD"))
	float ChargeAttackSkillCD = 30.f;

	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "蓄力军刀配置", meta=(DisplayName="是否绘制调试框"))
	bool bDrawDebug = false;

	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "蓄力军刀配置", meta=(DisplayName="飞行时间"))
	float DetonationCordFlyTime = 0.4f;

	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "蓄力军刀配置", meta=(DisplayName="蓄力Montage"))
	TObjectPtr<UAnimMontage> ChargeMontage;

	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "蓄力军刀配置", meta=(DisplayName="攻击Montage"))
	TObjectPtr<UAnimMontage> ReleaseAttackMontage;

	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "蓄力军刀配置", meta=(DisplayName="导爆索装置Montage"))
	TObjectPtr<UAnimMontage> DetonationCordMontage;

	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "蓄力军刀配置", meta=(DisplayName="蓄力语音"))
	TObjectPtr<UAkAudioEvent> ChargeAttackStartVoiceAudioEvent;

	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "蓄力军刀配置", meta=(DisplayName="蓄力完成语音"))
	TObjectPtr<UAkAudioEvent> FullChargeVoiceAudioEvent;

	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "蓄力军刀配置", meta=(DisplayName="释放攻击语音"))
	TObjectPtr<UAkAudioEvent> ReleaseAttackVoiceAudioEvent;

	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "蓄力军刀配置", meta=(DisplayName="蓄力前摇音效"))
	TObjectPtr<UAkAudioEvent> WindUpAudioEvent;

	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "蓄力军刀配置", meta=(DisplayName="蓄力音效"))
	TObjectPtr<UAkAudioEvent> ChargingAudioEvent;

	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "蓄力军刀配置", meta=(DisplayName="蓄力完成音效"))
	TObjectPtr<UAkAudioEvent> ChargingFinishAudioEvent;

	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "蓄力军刀配置", meta=(DisplayName="满蓄力音效"))
	TObjectPtr<UAkAudioEvent> FullChargeAudioEvent;

	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "蓄力军刀配置", meta=(DisplayName="释放攻击音效"))
	TObjectPtr<UAkAudioEvent> ReleaseAttackAudioEvent;

	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "蓄力军刀配置", meta=(DisplayName="蓄力特效"))
	TObjectPtr<UNiagaraSystem> ChargingNiagaraEffect;

	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "蓄力军刀配置", meta=(DisplayName="蓄力3DUI特效"))
	TObjectPtr<UNiagaraSystem> ChargingHUDNiagaraEffect;

	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "蓄力军刀配置", meta=(DisplayName="蓄力特效透明度"))
	float ChargingNiagaraAlpha = 1.f;

	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "蓄力军刀配置", meta=(DisplayName="蓄力特效大小"))
	float ChargingNiagaraScale = 1.2f;

	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "蓄力军刀配置", meta=(DisplayName="蓄力特效颜色"))
	TArray<FLinearColor> ChargingNiagaraColors;

	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "蓄力军刀配置", meta=(DisplayName="满蓄力特效"))
	TObjectPtr<UNiagaraSystem> FullChargeNiagaraEffect;

	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "蓄力军刀配置", meta=(DisplayName="一级爆炸特效"))
	TObjectPtr<UNiagaraSystem> FirstLevelExplosionNiagaraEffect;

	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "蓄力军刀配置", meta=(DisplayName="二级爆炸特效"))
	TObjectPtr<UNiagaraSystem> SecondLevelExplosionNiagaraEffect;

	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "蓄力军刀配置", meta=(DisplayName="三级爆炸特效"))
	TObjectPtr<UNiagaraSystem> ThirdLevelExplosionNiagaraEffect;

	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "蓄力军刀配置", meta=(DisplayName="前摇爆炸特效步长"))
	float SmallExplosionStep = 150.f;

	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "蓄力军刀配置", meta=(DisplayName="蓄力爆炸特效步长"))
	float ChargingExplosionStep = 100.f;

	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "蓄力军刀配置", meta=(DisplayName="满蓄爆炸特效步长"))
	float FullChargeExplosionStep = 80.f;

	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "蓄力军刀配置", meta=(DisplayName="前摇爆炸特效ScaleRate"))
	float SmallExplosionScaleRate = 1.2f;

	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "蓄力军刀配置", meta=(DisplayName="蓄力爆炸特效ScaleRate"))
	float ChargingExplosionScaleRate = 1.5f;

	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "蓄力军刀配置", meta=(DisplayName="满蓄爆炸特效ScaleRate"))
	float FullChargeExplosionScaleRate = 2.f;

	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "蓄力军刀配置", meta=(DisplayName="爆炸特效偏移"))
	float DetonationCordExplosionOffset = 50.f;

	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "蓄力军刀配置", meta=(DisplayName="爆炸特效右侧偏移"))
	float DetonationCordExplosionRightOffset = 20.f;

	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "蓄力军刀配置", meta=(DisplayName="爆炸特效时间间隔"))
	float DetonationCordExplosionInterval = 0.05f;

	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "蓄力军刀配置", meta=(DisplayName="爆炸音效"))
	TObjectPtr<UAkAudioEvent> DetonationCordExplosionAudioEvent;

	//相机模式class
    UPROPERTY(BlueprintReadOnly, EditDefaultsOnly,Category = "蓄力军刀配置")
    TSubclassOf<UNeonCameraMode> CameraModeClass;

    UPROPERTY(BlueprintReadOnly, EditDefaultsOnly,Category = "蓄力军刀配置")
    TArray<FCameraType> CurveArray;

	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "蓄力军刀配置|伤害配置", meta=(DisplayName="伤害延迟时间", UIMin = "0", UIMax="0.3"))
	float DamageDelayTime = 0.1f;

	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "蓄力军刀配置|伤害配置", meta=(DisplayName="相机方向距离(用于导爆索飞向准星)"))
	float CameraDistance = 500.f;

	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "蓄力军刀配置|伤害配置", meta=(DisplayName="攻击起始点偏移"))
	float AttackStartOffset = 120.f;

	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "蓄力军刀配置|伤害配置", meta=(DisplayName="基础攻击距离"))
	float BaseAttackRange = 300.f;

	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "蓄力军刀配置|伤害配置", meta=(DisplayName="基础攻击宽度"))
	float BaseAttackWidth = 300.f;

	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "蓄力军刀配置|伤害配置", meta=(DisplayName="基础攻击高度"))
	float BaseAttackHeight = 300.f;

	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "蓄力军刀配置|伤害配置", meta=(DisplayName="满蓄力攻击距离"))
	float FullChargeAttackRange = 600.f;

	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "蓄力军刀配置|伤害配置", meta=(DisplayName="满蓄力攻击宽度"))
	float FullChargeAttackWidth = 300.f;

	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "蓄力军刀配置|伤害配置", meta=(DisplayName="满蓄力攻击高度"))
	float FullChargeAttackHeight = 300.f;

	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "蓄力军刀配置|伤害配置")
	float FullChargeDamage = 2800.f;

	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "蓄力军刀配置|伤害配置")
	int32 FullChargeAttackLevel = 6;

	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "蓄力军刀配置|伤害配置")
	float FullChargeAttackImpulse = 14000.f;

	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "蓄力军刀配置|伤害配置")
	float FullChargeHitVal = 150.f;

	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "蓄力军刀配置|伤害配置")
	float FullChargeSceneDestroyableDamage = 100.0f;

	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "蓄力军刀配置|伤害配置")
	int32 FullChargeSceneDestroyableLevel = 7;

	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "蓄力军刀配置|伤害配置")
	float FullChargeSceneDestroyableMagnitude = 4000.0f;

	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "蓄力军刀配置|伤害配置")
	float FullChargeOverrideSameTeamDamageMultiplier = 0.02f;

	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "蓄力军刀配置|伤害配置", meta=(DisplayName="CommonDamageConfig"))
	FNeonUnifiedDamageConfig CommonDamageConfig;

// #endregion 蓄力军刀配置

// #region REGION 消音配置
	// 消音CD
	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "消音配置", meta=(DisplayName="消音CD"))
	float GhostTriggerSkillCD = 60.f;

	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "消音配置", meta=(DisplayName="消音持续时间"))
	float GhostTriggerDuration = 10.f;

	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "消音配置", meta=(DisplayName="消音激活动画"))
	TObjectPtr<UAnimMontage> GhostTriggerActivateMontage;

	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "消音配置", meta=(DisplayName="消音无人机动画"))
	TObjectPtr<UAnimMontage> GhostTriggerDroneMontage;

	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "消音配置", meta=(DisplayName="消音无人机特效"))
	TObjectPtr<UNiagaraSystem> GhostTriggerDroneNiagaraEffect;

	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "消音配置", meta=(DisplayName="枪口特效"))
	TObjectPtr<UNiagaraSystem> GhostTriggerMuzzleNiagaraEffect;

	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "消音配置", meta=(DisplayName="消音激活语音"))
	TObjectPtr<UAkAudioEvent> GhostTriggerActivateAudioEvent;

	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "消音配置", meta=(DisplayName="消音结束语音"))
	TObjectPtr<UAkAudioEvent> GhostTriggerEndAudioEvent;

	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "消音配置", meta=(DisplayName="仇恨播报抑制距离"))
	float32 AlertSuppressionDistance = 2000.0f;

	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "消音配置", meta=(DisplayName="伤害仇恨免疫距离"))
	float32 ThreatImmunityDistance = 5000.f;

	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "消音配置", meta=(DisplayName="消音镜头持续时间"))
	float32 CameraEffectDuration = 0.7f;
// #endregion 消音配置


};