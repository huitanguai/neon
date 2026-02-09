UCLASS()
class UGuidedStrikeData : UDataAsset
{
    // 是否绘制调试信息
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Config")
    bool bDrawDebug = false;

    UPROPERTY(EditDefaultsOnly,Category, Category = "Config | Missile")
    TSubclassOf<AActor> LaunchClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Config | Missile")
	UNiagaraSystem ExplodeNiagara;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Config | Missile")
	UNiagaraSystem TailNiagara;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Config | Missile")
	UNiagaraSystem TailNiagara_In;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Config | Missile")
	UNiagaraSystem AccelerateNiagara;

    // 巡航阶段速度
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Config | Missile", meta = (DisplayName = "巡航阶段速度"))
	float CruiseSpeed = 12000.f;

    // 追踪阶段速度
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Config | Missile", meta = (DisplayName = "追踪阶段速度"))
	float TrackingSpeed = 12000.f;

    // 转向角速度
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Config | Missile", meta = (DisplayName = "转向角速度"))
	float MaxAngularSpeed = 60.f;
    
    // 巡航结束距离
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Config | Missile", meta = (DisplayName = "巡航结束距离"))
    float CruiseEndDistanceThreshold = 1000.f;

    // 相对于玩家的巡航点高度
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Config | Missile", meta = (DisplayName = "相对于玩家的巡航点高度"))
	float CruiseAltitude = 30000.f;

    // 相对于玩家的巡航点距离
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Config | Missile", meta = (DisplayName = "相对于玩家的巡航点距离"))
	float CruiseDistance = 10000.f;

	//引爆高度
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Config | Missile", meta = (DisplayName = "引爆高度"))
	float ExplodeDistance = 3000.f;
	//引爆速度
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Config | Missile", meta = (DisplayName = "引爆速度"))
	float ExplodeSpeed = 80000.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Config | Damage")
	float DamageRadius = 500;

	UPROPERTY(EditDefaultsOnly,Category = "Config | Damage")
    TArray<EObjectTypeQuery> DamageObjectType;

    UPROPERTY(EditDefaultsOnly,Category = "Config | Damage")
    float DamageValue;

    UPROPERTY(EditDefaultsOnly,Category = "Config | Damage")
    float BlockByGorundDamageRatio = 1.f;

    UPROPERTY(BlueprintReadWrite,Category = "Config | Damage")
	FGameplayTag DamageTypeTag;

    UPROPERTY(BlueprintReadWrite,Category = "Config | Damage")
    FNeonCommonDamageConfig CommonDamageConfig;


	UPROPERTY(BlueprintReadWrite,Category = "Config | Cammera")
	TSubclassOf<UCameraShakeBase> ExplosionCameraShake;

	UPROPERTY(BlueprintReadWrite,Category = "Config | Cammera")
	UCurveFloat IntensityCurve;

	UPROPERTY(EditAnywhere, BlueprintReadOnly,Category = "Config | Cammera")
	float ExplosionShakeRadius = 1000.0f;
}
