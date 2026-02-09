








UCLASS()
class UFlashDataAsset : UPrimaryDataAsset
{
	


	//是否绘制检测体
    UPROPERTY(EditDefaultsOnly,Category = "DrawDebugCollision")
    bool bIsDrawCollision = false;


	//俯冲蒙太奇
    UPROPERTY(EditDefaultsOnly,Category = "GA | MonsterAdvance | Montage")
    TObjectPtr<UAnimMontage> AdvanceMontage;
    //蓄力蒙太奇
    UPROPERTY(EditDefaultsOnly,Category = "GA | MonsterAdvance | Montage")
    TObjectPtr<UAnimMontage> ChargeMontage;
    
	//蓄力检测类
    UPROPERTY(EditDefaultsOnly,Category = "GA | MonsterAdvance | CollisionActorClass")
    TSubclassOf<AAIChargeActor_AS> CollisionActorClass;
    //蓄力打爆后触发的GA类
    UPROPERTY(EditDefaultsOnly,Category = "GA | MonsterAdvance | AbilityClass")
    TSubclassOf<UGameplayAbility> BangAbilityClass;
    //闪光类
    UPROPERTY(EditDefaultsOnly,Category = "GA | MonsterAdvance | AbilityClass")
    TSubclassOf<AActor> FlashClass;

    
	//闪光裁决角度
    UPROPERTY(EditDefaultsOnly,Category = "GA | MonsterAdvance | Angle ")
    float DeterminationAngle = 90.f;
	//角色背闪角度（参数 * 2 是角度区间）
    UPROPERTY(EditDefaultsOnly,Category = "GA | MonsterAdvance | Angle ")
    float BackFlashAngle = 5.f;
    //蓄力Actor生命值
    UPROPERTY(EditDefaultsOnly,Category = "GA | MonsterAdvance | ChargeActorHealth ")
    float ChargeActorHealth = 100.f;

    //蓄力特效GC
    UPROPERTY(EditDefaultsOnly,Category = "GA | MonsterAdvance | GameplayCueTag ")
    FGameplayTag ChargeGameplayCueTag;
    //打爆GC
    UPROPERTY(EditDefaultsOnly,Category = "GA | MonsterAdvance | GameplayCueTag ")
    FGameplayTag ExplodeGameplayCueTag;
    //闪光GC
    UPROPERTY(EditDefaultsOnly,Category = "GA | MonsterAdvance | GameplayCueTag ")
    FGameplayTag FlashGameplayCueTag;
   


	//被打爆的被击动画
    UPROPERTY(EditDefaultsOnly,Category = "GA | MonsterExplode | Montage")
    TObjectPtr<UAnimMontage> ExplodeMontage;
    //相机抖动类
    UPROPERTY(EditDefaultsOnly,Category = "GA | MonsterExplode | CameraShake")
    TSubclassOf<UCameraShakeBase> CameraShake;
    //爆炸范围
    UPROPERTY(EditDefaultsOnly,Category = "GA | MonsterExplode | ExplodeRange")
    float ExplodeRange = 3000.f;
    //爆炸伤害
    UPROPERTY(EditDefaultsOnly,Category = "GA | MonsterExplode | ExplodeRange")
    float ExplodeDamage = 10.f;

	//被闪光材质实例
    UPROPERTY(EditDefaultsOnly,Category = " FlashActor | MaterialInst")
    TObjectPtr<UObject> MaterialInst;
    //闪光持续时间
    UPROPERTY(EditDefaultsOnly,Category = " FlashActor | Time")
    float FlashDuration = 3.f;




    //蓄力特效
    UPROPERTY(EditDefaultsOnly,Category = "ChargeActor | SystemTemplate ")
    TSoftObjectPtr<UNiagaraSystem> ChargeFX;

    //爆炸特效
    UPROPERTY(EditDefaultsOnly,Category = "ChargeActor | SystemTemplate ")
    TSoftObjectPtr<UNiagaraSystem> ExplodeFX;

    //照相闪光特效
    UPROPERTY(EditDefaultsOnly,Category = "ChargeActor | SystemTemplate ")
    TSoftObjectPtr<UNiagaraSystem> FlashFX;

};