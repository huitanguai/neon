

UCLASS()
class UElectromagneticAnchorDataAsset : UPrimaryDataAsset
{
    //扔技能蒙太奇
	UPROPERTY(EditDefaultsOnly,Category="Montage")
    TObjectPtr<UAnimMontage> AnchorThrowMontage;
    //武器骨骼模型class
    UPROPERTY(EditDefaultsOnly,Category="Weapon")
    TSubclassOf<USkeletalMeshComponent> WeaponComponentClass;
    //原来插槽名
    UPROPERTY(EditDefaultsOnly,Category="Weapon")
    FName HeroAttachSocketName;
    //换绑插槽名
    UPROPERTY(EditDefaultsOnly,Category="Weapon")
    FName AnchorAttachSocketName;
    //抛体注册ID
    UPROPERTY(EditDefaultsOnly,Category="Projectile")
    FDataRegistryId AnchorActorRegistryId;
    //引力范围
    UPROPERTY(EditDefaultsOnly,Category="ElectromagneticAnchor")
    float Radius = 100.f;
    //吸引强度 小于0为吸引，大于0为排斥，单位：cm/s
    UPROPERTY(EditDefaultsOnly,Category="ElectromagneticAnchor")
    float DrawStrength = 1.f;
    //引力模型展开动画
    UPROPERTY(EditDefaultsOnly,Category="ElectromagneticAnchor")
    TObjectPtr<UAnimationAsset> AnchorExpandAnimation;
    //引力模型连接特效
    UPROPERTY(EditDefaultsOnly,Category="Niagara")
    TObjectPtr<UNiagaraSystem> AnchorChainEffect;
    //受击传递特效
    UPROPERTY(EditDefaultsOnly,Category="Niagara")
    TObjectPtr<UNiagaraSystem> DamageTransfer;
    //扔到地面上生成烟雾特效
    UPROPERTY(EditDefaultsOnly,Category="Niagara")
    TObjectPtr<UNiagaraSystem> FogEffect;
    //怪物感电特效
    UPROPERTY(EditDefaultsOnly,Category="Niagara")
    TObjectPtr<UNiagaraSystem> LightningEffect;
    //传导伤害时，电磁锚覆盖材质
    UPROPERTY(EditDefaultsOnly,Category="Niagara")
    TObjectPtr<UMaterialInstance> LightingOverlayMaterial;
    //传导伤害时，怪物受击覆盖材质
    UPROPERTY(EditDefaultsOnly,Category="Niagara")
    TObjectPtr<UMaterialInstance> MonsterLightingOverlayMaterial;
    //移除时间：传导伤害时，怪物受击覆盖材质
    UPROPERTY(EditDefaultsOnly,Category="Niagara")
    float MonsterLightingOverlayMaterialRemoveTime = 1.f;
    //引力模型连接特效绑定点
    UPROPERTY(EditDefaultsOnly,Category="ElectromagneticAnchor")
    FName AnchorChainEffectSocketName = n"AnchorChainSocket";
    //抛物线ID
    UPROPERTY(EditDefaultsOnly,Category="ElectromagneticAnchor")
    FDataRegistryId ProjectilePathRegistryId;
    //拉力曲线
    UPROPERTY(EditDefaultsOnly,Category="ElectromagneticAnchor")
    TObjectPtr<UCurveFloat> DrawStrengthCurve;
    //传递伤害系数
    UPROPERTY(EditDefaultsOnly,Category="ElectromagneticAnchor")
    float DamageTransferScal = 1.f;
    //吸引怪物最小等级
    UPROPERTY(EditDefaultsOnly,Category="ElectromagneticAnchor")
    int32 MinIgnoreAILevel = 1.f;

    UPROPERTY(EditDefaultsOnly,Category="Sound")
    TObjectPtr<UAkAudioEvent> ThrowAnchorSoundEvent;

    UPROPERTY(EditDefaultsOnly,Category="Sound")
    TObjectPtr<UAkAudioEvent> LandAndOpenSoundEvent;

    UPROPERTY(EditDefaultsOnly,Category="Sound")
    TObjectPtr<UAkAudioEvent> EndSoundEvent;

    UPROPERTY(EditDefaultsOnly,Category="Sound")
    TObjectPtr<UAkAudioEvent> LooppingSoundEvent;
    //释放技能角色语音
    UPROPERTY(EditDefaultsOnly,Category="Sound")
    TObjectPtr<UAkAudioEvent> HeroActivateEvent;

};