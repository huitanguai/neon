// 队伍AI仍手雷配置
USTRUCT()
struct FFriendlyAI_HandGrenadeConfig
{   
    // 手雷重力
    UPROPERTY()
    float GravityZ = 981.f;
    // 预计手雷最小速度
    UPROPERTY()
    float MinSpeed = 1.f;
    // 预计手雷最大速度
    UPROPERTY()
    float MaxSpeed = 10000.f;
    // 预计手雷Up最小角度
    UPROPERTY()
    float MinAngleDegrees = 30.f;
    // 预计手雷Up最大角度
    UPROPERTY()
    float MaxAngleDegrees = 70.f;
    // 仍手雷插槽名字
    UPROPERTY()
    FName HandGrenadeSocketName = n"middle_metacarpal_l";
    // 锁定目标位置插槽
    UPROPERTY()
    FName TargetSocketName = n"Socket_CenterPoint";
    // 手雷注册ID
    UPROPERTY()
    FDataRegistryId ProjectileRegistryId;
    // 仍手雷的蒙太奇
    UPROPERTY()
    TObjectPtr<UAnimMontage> HandGrenadeMontage;
}

UCLASS(Meta = (DisplayName = "队伍AI扔手雷"))
class UGA_FriendlyAI_HandGrenade_AS : UNeonAIAbilityMontageBase
{
    UPROPERTY(NotEditable)
    TObjectPtr<UNeonProjectileComponent> NeonProjectileComponent;

    UPROPERTY(NotVisible)
    TObjectPtr<UNeonAIHatredComponent> AIHatredComponent;

    // 队伍AI仍手雷配置
    FFriendlyAI_HandGrenadeConfig HandGrenadeConfig;

    default bChooseMontagePreActivation = false;
    default bAutoPlayMontageWhenAbilityActivated  = false;

    UFUNCTION(BlueprintOverride)
    void ActivateAbilityFromEvent(FGameplayEventData EventData)
    {
        HandGrenadeConfig = NeonAbilitySystem::GetInstancedStructFormTargetData(EventData.TargetData).Get(FFriendlyAI_HandGrenadeConfig);
        AIHatredComponent = GetControllerFromActorInfo().GetComponentByClass(UNeonAIHatredComponent);
        NeonProjectileComponent = GetOwningActorFromActorInfo().GetComponentByClass(UNeonProjectileComponent);

        if (IsValid(HandGrenadeConfig.HandGrenadeMontage.Get()))
        {
            PlayAbilityMontage(HandGrenadeConfig.HandGrenadeMontage);
        }
        else
        {
            Warning(f"UGA_FriendlyAI_HandGrenade_AS::ActivateAbilityFromEvent HandGrenadeMontage == nullptr");
            CancelAbility();
        }
    }

    UFUNCTION(BlueprintOverride)
    bool K2_ChooseMontageToPlay(FNeonAIAbilityMontageChooseInputParams InputParams,
                                FNeonAIAbilityMontageChooseOutputParams& OutputParams) const
    {
        return true;
    }

    UFUNCTION(BlueprintOverride)
    void OnReceivedGameplayEvent(FGameplayTag EventTag, FGameplayEventData EventData)
    {
        if (EventTag == GameplayTags::TriggerTag_AI_Agent_Friendly_HandGrenade)
        {
            HandGrenade();
        }
    }

    void HandGrenade()
    {
        if (!IsValid(NeonProjectileComponent.Get()))
        {
            Warning(f"UGA_FriendlyAI_HandGrenade_AS::ActivateAbility NeonProjectileComponent == nullptr invalid.");
            CancelAbility();
            return;
        }

        if (!IsValid(AIHatredComponent.Get()))
        {
            Warning(f"UGA_FriendlyAI_HandGrenade_AS::ActivateAbility AIHatredComponent == nullptr invalid.");
            CancelAbility();
            return;
        }


        FNeonAIResultTargetInfo ResultTargetInfo = AIHatredComponent.Get().GetHighestHatredScoreTarget();

        FVector TargetLocation = ResultTargetInfo.TargetLocation;
        if (IsValid(ResultTargetInfo.TargetActor))
        {
            // 获取锁定目标插槽上的位置
            ACharacter TargetCharacter = Cast<ACharacter>(ResultTargetInfo.TargetActor);
            if (IsValid(TargetCharacter) && TargetCharacter.Mesh.DoesSocketExist(HandGrenadeConfig.TargetSocketName))
            {
                TargetLocation = TargetCharacter.Mesh.GetSocketLocation(HandGrenadeConfig.TargetSocketName);
            }
        }

        float OutAngle;
        FVector OutVelocity;

        FVector ProjectileLocation = GetOwningActorFromActorInfo().GetActorLocation();
        FVector ProjectileTargetsPoint = TargetLocation;

        bool bSucceed = NeonProjectilePredictorFunction::CalculateProjectileParams(
                ProjectileLocation,
                ProjectileTargetsPoint,
                HandGrenadeConfig.GravityZ, 
                HandGrenadeConfig.MinSpeed, 
                HandGrenadeConfig.MaxSpeed,
                HandGrenadeConfig.MinAngleDegrees, 
                HandGrenadeConfig.MaxAngleDegrees, 
                OutVelocity,
                OutAngle);

        if (!bSucceed)
        {
            Warning(f"UGA_FriendlyAI_HandGrenade_AS::HandGrenade No effective projection solution");
            CancelAbility();
            return;
        }
        
        // 初始化生成手雷数据
        FProjectileLaunchParams LaunchParam;
        TArray<FProjectileLaunchDiffParams> DiffParams;
        LaunchParam.SpawnTransform.SetLocation(ProjectileLocation);
        LaunchParam.SpawnTransform.SetRotation(OutVelocity.Rotation());
        LaunchParam.LaunchGravityOverride = HandGrenadeConfig.GravityZ;
        LaunchParam.RegistryId = HandGrenadeConfig.ProjectileRegistryId;
        LaunchParam.LaunchVelocity = OutVelocity.Size();
        
        // 生成手雷
        NeonProjectileComponent.Get().PredictLaunchProjectilesBatch(LaunchParam, DiffParams);
    }

    UFUNCTION(BlueprintOverride)
    void OnEndAbility(bool bWasCancelled)
    {

    }
}