
USTRUCT()
struct FHellFirePreviewConfig
{
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	TObjectPtr<UNiagaraSystem> PreviewEffect;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	FLinearColor PreviewColor = FLinearColor::White;
}

// 子弹的散布和生成参数
USTRUCT()
struct FHellFireSpreadConfig
{
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
    bool bDrawDebug = false;

	// 子弹数量
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	int32 NumOfSubmissiles = 10;

	// 现在多个子弹的落点需要是同一个点, 该变量为true则每个点的子弹数量固定
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	bool bFixedSubmissilesPerPoint = false;

	// 现在多个子弹的落点需要是同一个点, 该变量为true则每个点的子弹数量随机
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	bool bRandomNumOfSubmissilesPerPoint = false;

	// 每个点的子弹数量随机范围, 最小值
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (EditCondition = "bRandomNumOfSubmissilesPerPoint || (!bFixedSubmissilesPerPoint && !bRandomNumOfSubmissilesPerPoint)"))
	int32 MinNumOfSubmissilesPerPoint = 5;

	// 每个点的子弹数量随机范围, 最大值
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (EditCondition = "bRandomNumOfSubmissilesPerPoint || (!bFixedSubmissilesPerPoint && !bRandomNumOfSubmissilesPerPoint)"))
	int32 MaxNumOfSubmissilesPerPoint = 15;

	// Key: 固定数量的子弹落点索引, Value: 子弹数量
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (EditCondition = "!bFixedSubmissilesPerPoint && !bRandomNumOfSubmissilesPerPoint"))
	TMap<int32, int32> FixedNumOfSubmissilesPerPointMap;

	// 每个点的子弹数量, 数组大小必须和NumOfSubmissilesPerPoint相同
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (EditCondition = "bFixedSubmissilesPerPoint"))
	TArray<int32> FixedNumOfSubmissilesPerPointArray;

	// 找不到有效落点时最大尝试次数
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	int32 MaxRetriesPerPoint = 3;

	// 落点选择范围
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	float AreaRange = 6000.0f;

	// 射线检测最大延长检测距离
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (ClampMin = "2000.0"))
	float MaxTraceDistance = 2000.0f;
}

USTRUCT()
struct FHellFireDamageConfig
{
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	bool bDrawDebug = false;

	// 爆炸内圈半径
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "HellFire", meta = (ClampMin = "0.0"))
	float InnerRadius = 150.0f;

	// 爆炸外圈半径
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "HellFire")
	float ExplosionRadius = 800.f;

	// 伤害系数计算曲线
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "HellFire")
	TSoftObjectPtr<UCurveFloat> AttenuationCurve;

	// 公共的业务伤害字段
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Neon|Damage")
	FNeonUnifiedDamageConfig CommonDamageConfig;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Neon|Buff")
	bool bIsApplyBurnBuff = false;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Neon|Buff", meta = (EditCondition = "bIsApplyBurnBuff", DisplayName = "检查燃烧间隔"))
	float CheckBurnedCharactersInterval = 0.2f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Neon|Buff", meta = (EditCondition = "bIsApplyBurnBuff"))
	FBuffConfig BurnBuffConfig;
}

USTRUCT()
struct FHellFireAudioEventConfig
{
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Audio")
	TObjectPtr<UAkAudioEvent> LaunchAudioEvent;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Audio")
	TObjectPtr<UAkAudioEvent> ScatterAudioEvent;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Audio")
	TObjectPtr<UAkAudioEvent> FallingAudioEvent;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Audio")
	TObjectPtr<UAkAudioEvent> BoomAudioEvent;
}

USTRUCT()
struct FHellFireEffectAreaConfig
{
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	bool bDrawDebug = false;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "FireEffectArea", Meta = (DisplayName = "贴花上面的火焰粒子"))
	UNiagaraSystem FlamezNiagaraEffect;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "FireEffectArea", Meta = (DisplayName = "所有贴花生成的延迟时间"))
	float TotalDecalSpawnDelayTime = 10.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "FireEffectArea", Meta = (DisplayName = "玩家中心贴花生成的格子数量半径(例如3x3)"))
	int32 PlayerCentricDecalGridRadius = 3;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "FireEffectArea", Meta = (DisplayName = "玩家周围随机贴花生成的最大数量(不包括中心贴花)"))
	int32 MaxNumOfPlayerRandomDecals = 40;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "FireEffectArea", Meta = (DisplayName = "玩家周围随机贴花选点的格子数量半径(例如8x8范围内选)"))
	int32 PlayerRandomDecalSelectionGridRadius = 8;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "FireEffectArea", Meta = (DisplayName = "贴花随机大小最小比例因子", UIMin = "0.5", UIMax = "1.0"))
	float MinDecalScaleFactor = 0.8f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "FireEffectArea", Meta = (DisplayName = "贴花随机大小最大比例因子", UIMin = "1.0", UIMax = "1.5"))
	float MaxDecalScaleFactor = 1.2f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "FireEffectArea", Meta = (DisplayName = "贴花随机偏移最小值", UIMin = "-100.f", UIMax = "0.f"))
	float MinDecalOffset = -100.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "FireEffectArea", Meta = (DisplayName = "贴花随机偏移最大值", UIMin = "0.f", UIMax = "100.f"))
	float MaxDecalOffset = 100.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "FireEffectArea", Meta = (DisplayName = "贴花剔除因子", UIMin = "0.01", UIMax = "0.3", ClampMin = "0.01", ClampMax = "0.3"))
	float DecalFadeScreenSize = 0.01f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "FireEffectArea", Meta = (DisplayName = "贴花闪烁时间"))
	float FlickerDuration = 0.2f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "FireEffectArea", Meta = (DisplayName = "贴花渐隐渐显时间"))
	float FadeDuration = 1.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "FireEffectArea", Meta = (DisplayName = "贴花渐显曲线表"))
	UCurveFloat FlameFadeCurveTable;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "FireEffectArea", Meta = (DisplayName = "烧焦地面贴花材质"))
	TObjectPtr<UMaterialInterface> ScorchedGroundDecalMaterial;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "FireEffectArea", Meta = (DisplayName = "火焰地面贴花材质"))
	TObjectPtr<UMaterialInterface> FlameGroundDecalMaterial;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "FireEffectArea", Meta = (DisplayName = "地面烧焦贴花大小(默认大小10mx10m)"))
	float ScorchedDecalSize = 1000.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "FireEffectArea", Meta = (DisplayName = "选点网格大小(火焰贴花大小)"))
	float GridCellSize = 200.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "FireEffectArea", Meta = (DisplayName = "射线检测间隔"))
	float TraceInterval = 0.2f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "FireEffectArea", Meta = (DisplayName = "每次间隔射线检测次数"))
	int32 TracesPerInverval = 20;

	// 剔除与Z轴夹角大于abs(MaxWalkableAngleDegrees)之间的贴花
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "FireEffectArea", Meta = (DisplayName = "VerticalToleranceDegrees"))
	float MaxWalkableAngleDegrees = 70.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "FireEffectArea", Meta = (DisplayName = "贴花移动到新位置的最短时间"))
	float MinRandomTime = 3.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "FireEffectArea", Meta = (DisplayName = "贴花移动到新位置的最长时间"))
	float MaxRandomTime = 5.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "FireEffectArea", Meta = (DisplayName = "贴花生成延迟随机范围最小值", UIMin = "0.1", ClampMin = "0.1"))
	float MinDecalSpawnDelay = 0.1f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "FireEffectArea", Meta = (DisplayName = "贴花生成延迟随机范围最大值", UIMin = "0.1", ClampMin = "0.1"))
	float MaxDecalSpawnDelay = 5.f;
}


UCLASS()
class UHellFireSkillConfig : UDataAsset
{
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Config", Meta = (DisplayName = "地狱火最后一发母弹爆炸后地面火焰效果存在时间"))
	float LifeSpan = 15.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "预瞄")
	FHellFirePreviewConfig PreviewConfig;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FireEffectArea")
	FHellFireEffectAreaConfig FireEffectAreaConfig;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spread")
	FHellFireSpreadConfig SpreadConfig;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Damage")
	FHellFireDamageConfig DamageConfig;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Audio")
	FHellFireAudioEventConfig AudioEventConfig;
}