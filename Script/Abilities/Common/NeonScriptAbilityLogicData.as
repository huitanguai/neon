UCLASS()
class UNeonScriptAbilityLogicConfig : UDataAsset
{
// #region REGION Laser
    // 激光技能装备 Tag
    UPROPERTY(EditAnywhere, Category="Laser|Equip")
	FGameplayTag LaserEquipTag;

    // 控件类
	UPROPERTY(EditAnywhere, Category="Laser|UI")
    TSubclassOf<UUserWidget> LaserWidgetClass;

    UPROPERTY(EditAnywhere, Category="Laser|UI")
    FVector2D LaserWidgetRenderScale = FVector2D(0.3f, 0.3f);

    UPROPERTY(EditAnywhere, Category="Laser|UI")
    FVector2D LaserWidgetRenderTranslation = FVector2D(250.0f, 300.0f);
// #endregion Laser

// #region REGION ElecFence
    // 电网技能装备Tag
    UPROPERTY(EditAnywhere, Category="ElecFence|Equip")
	FGameplayTag ElecFenceEquipTag;
   
    // 预瞄准特效
    UPROPERTY(EditAnywhere, Category = "ElecFence|Effect")
    TSoftObjectPtr<UNiagaraSystem> PreAimingEffect;

    // 电塔预览A特效
    UPROPERTY(EditAnywhere, Category = "ElecFence|Effect")
    TSoftObjectPtr<UNiagaraSystem> EleTowerAEffect;

    // 电塔预览B特效
    UPROPERTY(EditAnywhere, Category = "ElecFence|Effect")
    TSoftObjectPtr<UNiagaraSystem> EleTowerBEffect;

    // 电塔预览C特效
    UPROPERTY(EditAnywhere, Category = "ElecFence|Effect")
    TSoftObjectPtr<UNiagaraSystem> EleTowerCEffect;

    // 预瞄特效尺寸
    UPROPERTY(EditAnywhere, Category = "ElecFence|Effect")
    FVector PreAimingScale = FVector(1.0f, 1.0f, 1.0f);

    // 预瞄特效旋转速度
    UPROPERTY(EditAnywhere, Category = "ElecFence|Effect")
    float PreAimingRotateRate = 1.0f;

    // 预瞄特效垂直偏置
    UPROPERTY(EditAnywhere, Category = "ElecFence|Effect")
    FVector VerticalOffset = FVector::ZeroVector;

    // 命中Pawn时预瞄特性的不透明度
    UPROPERTY(EditAnywhere, Category = "ElecFence|Effect")
    float PreAimingOpacity = 0.3f;

    // 信标系统注册表ID
    UPROPERTY(EditAnywhere, Category = "ElecFence|Detect")
    FDataRegistryId ElecFenceRegistryId;

    // 请求音效
	UPROPERTY(EditAnywhere, Category="ElecFence|Audio")
	TSoftObjectPtr<UAkAudioEvent> RequestAudio;

	// 应答音效
	UPROPERTY(EditAnywhere, Category="ElecFence|Audio")
	TSoftObjectPtr<UAkAudioEvent> RespondAudio;

	// 控件类
	UPROPERTY(EditAnywhere, Category="ElecFence|UI")
    TSubclassOf<UUserWidget> ElecWidgetClass;

    UPROPERTY(EditAnywhere, Category="ElecFence|UI")
    FVector2D ElecWidgetRenderScale = FVector2D(0.3f, 0.3f);

    UPROPERTY(EditAnywhere, Category="ElecFence|UI")
    FVector2D ElecWidgetRenderTranslation = FVector2D(250.0f, 300.0f);
// #endregion ElecFence

// #region REGION Hellfire
    // 控件类
	UPROPERTY(EditAnywhere, Category="Hellfire|UI")
    TSubclassOf<UUserWidget> HellfireWidgetClass;

    UPROPERTY(EditAnywhere, Category="Hellfire|UI")
    FVector2D HellfireWidgetRenderScale = FVector2D(0.3f, 0.3f);

    UPROPERTY(EditAnywhere, Category="Hellfire|UI")
    FVector2D HellfireWidgetRenderTranslation = FVector2D(250.0f, 0.f);
// #endregion Hellfire
}