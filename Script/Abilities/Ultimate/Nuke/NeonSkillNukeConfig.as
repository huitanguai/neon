// 核弹大招配置
UCLASS()
class UNeonSkillNukeConfig : UDataAsset
{
    // 爆炸内圈半径
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Nuke|Damage", meta = (ClampMin = "0.0"))
	float InnerRadius = 150.0f;

	// 爆炸外圈半径
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Nuke|Damage")
	float ExplosionRadius = 800.f;

	// 伤害系数计算曲线
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Nuke|Damage")
	TSoftObjectPtr<UCurveFloat> AttenuationCurve;

    // 公共的业务伤害字段
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Nuke|Damage")
	FNeonUnifiedDamageConfig CommonDamageConfig;

    // 是否开启距离检测
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Nuke|CameraPost")
	bool bEnableDistCheck = false;

    // 镜头后处理影响范围, 与镜头抖动范围相等
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Nuke|CameraPost")
	float CamaraEffectRadius = 8000.0f;

    /** 核弹爆炸tag */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Nuke|CameraPost")
	FGameplayTag NukeExplosionTag;

	/** 处理核爆后的Bloom */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Nuke|CameraPost")
	FGameplayTag NukeBloomTag;
}