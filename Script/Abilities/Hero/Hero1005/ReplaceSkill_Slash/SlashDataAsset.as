
UCLASS()
class USlashDataAsset : UPrimaryDataAsset
{

	//是否绘制检测体
    UPROPERTY(EditDefaultsOnly,Category = "DrawDebugCollision")
    bool bIsDrawCollision = false;

	//拔武器蒙太奇
    UPROPERTY(EditDefaultsOnly,Category = "GA |  Montage")
    TObjectPtr<UAnimMontage> SmashStart;
    //冲刺蒙太奇
    UPROPERTY(EditDefaultsOnly,Category = "GA |  Montage")
    TObjectPtr<UAnimMontage> SmashLoop;
    //捶地蒙太奇
    UPROPERTY(EditDefaultsOnly,Category = "GA |  Montage")
    TObjectPtr<UAnimMontage> SmashEnd;

    //锤子展开蒙太奇
    UPROPERTY(EditDefaultsOnly,Category = "GA |  Montage")
    TObjectPtr<UAnimMontage> HammerOpen;
    //锤子还原蒙太奇
    UPROPERTY(EditDefaultsOnly,Category = "GA |  Montage")
    TObjectPtr<UAnimMontage> HammerRelease;
    //锤子还原蒙太奇
    UPROPERTY(EditDefaultsOnly,Category = "GA |  Montage")
    TObjectPtr<UAnimMontage> HammerClose;


    

    //瞄准贴花
    UPROPERTY(EditDefaultsOnly,Category = "GA | AimDecalActor")
    TSubclassOf<ADecal_1005> AimDecal;
    //捶地特效
    UPROPERTY(EditDefaultsOnly,Category = "GA | FX")
    TObjectPtr<UNiagaraSystem> SlashEndFX;
    //冲刺砸地特效
    UPROPERTY(EditDefaultsOnly,Category = "GA | FX")
    TObjectPtr<UNiagaraSystem> SlashJetStart;
    //瞄准冲刺砸地特效
    UPROPERTY(EditDefaultsOnly,Category = "GA | FX")
    TObjectPtr<UNiagaraSystem> SlashJetAim;
    //GCTag
    //砸地开始特效tag
    UPROPERTY(EditDefaultsOnly,Category = "GA | Tags")
    FGameplayTag SlashJetAimGCTag;
    //砸地瞄准特效tag
    UPROPERTY(EditDefaultsOnly,Category = "GA | Tags")
    FGameplayTag SlashJetStartGCTag;

    
    //伤害
    UPROPERTY(EditDefaultsOnly,Category = "GA | Damage ")
    float SlashDamage;

    //伤害标签
    UPROPERTY(EditDefaultsOnly,Category = "GA | Damage ")
    FGameplayTag DamageTag;
    // 震慑范围
    UPROPERTY(EditDefaultsOnly,Category = "GA | Damage ")
    float DeterrenceRadius;
    // 伤害半径
    UPROPERTY(EditDefaultsOnly,Category = "GA | Damage ")
    float DamageRadius;
    // 伤害距离衰减曲线（输入：0-1 距离比例）
    UPROPERTY(EditDefaultsOnly,Category = "GA | Damage ")
    TObjectPtr<UCurveFloat> DamageFalloffCurve;
    UPROPERTY(EditDefaultsOnly,Category = "GA | Damage ")
    FNeonCommonDamageConfig SlshCommonDamageConfig;


    // //已弃用 伤害等级
    // UPROPERTY(EditDefaultsOnly,Category = "GA | Damage ")
    // int8 AttackLevel;

    
    
    

    //冲刺点检测间隔（值越低跟随效果越好，性能开销越高， 0.02 = tick）
    UPROPERTY(EditDefaultsOnly,Category = "GA | TraceInterval ")
    float TraceInterval = 0.05f;
    //贴花跟随平滑速度（值越高平滑度越低 ，30 - 50）
    UPROPERTY(EditDefaultsOnly,Category = "GA | SmoothInterp ")
    float Smooth = 30.f;

    //冲刺移动速度（值越大速度越快，值为500在5m高度速度为1s，值为1000在5m高度速度为0.5s）（clamp：0.7 - 2.0）
    UPROPERTY(EditDefaultsOnly,Category = "GA | SlashSpeed | MoveSpeed ")
    float MoveSpeed = 2000.f;
    //冲刺时间最小值
    UPROPERTY(EditDefaultsOnly,Category = "GA | SlashSpeed | MoveSpeed ")
    float MoveSpeedRange_Min = 0.7f;
    //冲刺时间最大值
    UPROPERTY(EditDefaultsOnly,Category = "GA | SlashSpeed | MoveSpeed ")
    float MoveSpeedRange_Max = 2.f;

    //播放捶地蒙太奇时机（自身当前距离到目标点距离）
    UPROPERTY(EditDefaultsOnly,Category = "GA | SlashSpeed ")
    float MontagePlayDistance = 2000.f;

    //离地最小高度
    UPROPERTY(EditDefaultsOnly,Category = "GA | Tigger ")
    float Height = 500.f;

    //下砸角度
    UPROPERTY(EditDefaultsOnly,Category = "GA | Tigger ")
    float SlashAngle = 60.f;
    //音效
    //瞄准音效
    UPROPERTY(EditDefaultsOnly,Category = "GA |Sound")
    TObjectPtr<UAkAudioEvent> AimSound;
    //移动音效
    UPROPERTY(EditDefaultsOnly,Category = "GA |Sound")
    TObjectPtr<UAkAudioEvent> MoveSound;
    //移动角色音效
    UPROPERTY(EditDefaultsOnly,Category = "GA |Sound")
    TObjectPtr<UAkAudioEvent> HeroMoveSound;
    //砸地音效
    UPROPERTY(EditDefaultsOnly,Category = "GA |Sound")
    TObjectPtr<UAkAudioEvent> LandSound;
    //恐惧buff
    UPROPERTY(EditDefaultsOnly,Category = "GA |Buff")
    TSubclassOf<UNeonBuffBase> FearBuffClass;
    //恐惧持续时间
    UPROPERTY(EditDefaultsOnly,Category = "GA |Buff")
    float FearDuration = 1.f;
    //cameratags
    //相机震动tag
    UPROPERTY(EditDefaultsOnly,Category = "GA |Camera")
    FGameplayTag CameraShakeTag;
    //相机模式class
    UPROPERTY(EditDefaultsOnly,Category = "GA |Camera")
    TSubclassOf<UNeonCameraMode> CameraModeClass;
    UPROPERTY(EditDefaultsOnly,Category = "GA |Camera")
    TArray<FCameraType> CurveArray;

    //扰动材质
    UPROPERTY(EditDefaultsOnly,Category = "GA |PostProcess")
    TObjectPtr<UMaterialInterface> DistortionMaterial;
    //捶地材质
    UPROPERTY(EditDefaultsOnly,Category = "GA |PostProcess")
    TObjectPtr<UMaterialInterface> SlashMaterial;

    //后期处理Actor class
    UPROPERTY(EditDefaultsOnly,Category = "GA |PostProcess")
    TSubclassOf<ASkillPostProcessVolumeActor> PostProcessActorClass;
    //后处理参数曲线映射
    UPROPERTY(EditDefaultsOnly,Category = "GA |PostProcess")
    TMap<FName,UCurveFloat> ParameterMap;
};
