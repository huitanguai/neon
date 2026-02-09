UCLASS()
class UNeonAIBTTask_FriendlyAI_HandGrenade : UNeonBTTask_BlueprintBase
{
    // 手雷重力
    UPROPERTY(Category = "Config")
    float GravityZ = 981.f;
    // 预计仍手雷最小速度
    UPROPERTY(Category = "Config")
    float MinSpeed = 1.f;
    // 预计仍手雷最大速度
    UPROPERTY(Category = "Config")
    float MaxSpeed = 10000.f;
    // 预计仍手雷Up最小角度
    UPROPERTY(Category = "Config")
    float MinAngleDegrees = 30.f;
    // 预计仍手雷Up最大角度
    UPROPERTY(Category = "Config")
    float MaxAngleDegrees = 70.f;
    // 仍手雷使用位置的插槽名字
    UPROPERTY(Category = "Config")
    FName HandGrenadeSocketName = n"middle_metacarpal_l";
    // 手雷锁定目标位置的插槽名字
    UPROPERTY(Category = "Config")
    FName TargetSocketName = n"Socket_CenterPoint";
    // 手雷使用的注册ID
    UPROPERTY(Category = "Config")
    FDataRegistryId ProjectileRegistryId;
    // 仍手雷的蒙太奇
    UPROPERTY(Category = "Config")
    TObjectPtr<UAnimMontage> HandGrenadeMontage;

    default HandGrenadeMontage = Cast<UAnimMontage>(FindObject(f"/Script/Engine.AnimMontage'/Game/Characters/Heroes/Mannequin/Animations/Actions/AM_MM_Rifle_GrenadeToss.AM_MM_Rifle_GrenadeToss'"));

    default ProjectileRegistryId.RegistryType.Name = n"GrenadeType";
    default ProjectileRegistryId.ItemName = n"20022";

    // 已激活的技能句柄
    UPROPERTY(Transient, NotVisible)
    FGameplayAbilitySpecHandle ActivatedAbilityHandle;

    // 缓存的技能系统组件
    UPROPERTY(Transient, NotVisible)
    TWeakObjectPtr<UNeonAIAbilitySystemComponent> CachedNeonAIASC;

    UFUNCTION(BlueprintOverride)
    void ExecuteAI(AAIController OwnerController, APawn ControlledPawn)
    {
        TSubclassOf<UGameplayAbility> AbilityClass = UGA_FriendlyAI_HandGrenade_AS;
        ULyraAbilitySystemComponent LASC = NeonAI::GetLyraAbilitySystemComponent(ControlledPawn);
        UNeonAIAbilitySystemComponent NeonAIASC = Cast<UNeonAIAbilitySystemComponent>(LASC);

        if (!IsValid(NeonAIASC))
        {
            Log(f"UNeonAIBTTask_FriendlyAI_HandGrenade::ExecuteAI {ControlledPawn.GetName()} LASC is not NeonAIAbilitySystemComponent");
            FinishExecute(false);
            return;
        }

        FGameplayAbilitySpecHandle AbilitySpecHandle;
        if (!NeonAIASC.GetAbilitySpecHandleByClass(AbilityClass, AbilitySpecHandle))
        {
            Log(f"UNeonAIBTTask_FriendlyAI_HandGrenade::ExecuteAI NeonAIASC does not have ability {AbilityClass.Get().GetName()}");
            FinishExecute(false);
            return;
        }

        if (!NeonAIASC.IsAbilitySpecHandleValid(AbilitySpecHandle))
        {
            Log(f"UNeonAIBTTask_FriendlyAI_HandGrenade::ExecuteAI {ControlledPawn.GetName()} AbilityHandle is not valid");
            FinishExecute(false);
            return;
        }

        FFriendlyAI_HandGrenadeConfig HandGrenadeConfig;
        HandGrenadeConfig.GravityZ = GravityZ;
        HandGrenadeConfig.MinSpeed = MinSpeed;
        HandGrenadeConfig.MaxSpeed = MaxSpeed;
        HandGrenadeConfig.MinAngleDegrees = MinAngleDegrees;
        HandGrenadeConfig.MaxAngleDegrees = MaxAngleDegrees;
        HandGrenadeConfig.HandGrenadeSocketName = HandGrenadeSocketName;
        HandGrenadeConfig.TargetSocketName = TargetSocketName;
        HandGrenadeConfig.ProjectileRegistryId = ProjectileRegistryId;
        HandGrenadeConfig.HandGrenadeMontage = HandGrenadeMontage;

        // 创建要传入的GA的InstancedStruct数据
        FInstancedStruct PassStruct;
        PassStruct.InitializeAs(FFriendlyAI_HandGrenadeConfig());
        PassStruct.GetMutable(FFriendlyAI_HandGrenadeConfig) = HandGrenadeConfig;

        FGameplayEventData EventData;
        EventData.Instigator = OwnerController;
        EventData.TargetData = NeonAbilitySystem::MakeInstancedStructFormTargetData(PassStruct);

        CachedNeonAIASC = NeonAIASC;
        UGameplayAbility InstancedAbility = nullptr;
        bool bSuccess = NeonAIASC.TryActivateAbilityAndReturnInstancedAbility(AbilitySpecHandle, false, InstancedAbility, EventData);

        if (!bSuccess)
        {
            Log(f"UNeonAIBTTask_FriendlyAI_HandGrenade::ActivateAbility {ControlledPawn.GetName()} Failed to activate ability");
            FinishExecute(false);
            return;
        }
        
        if (IsValid(InstancedAbility))
        {
            Log(f"UNeonAIBTTask_FriendlyAI_HandGrenade::ActivateAbility {ControlledPawn.GetName()} InstancedAbility({InstancedAbility.GetName()})");

            ULyraGameplayAbility LyraInstancedAbility = Cast<ULyraGameplayAbility>(InstancedAbility);
            if (IsValid(LyraInstancedAbility))
            {
                if (AbilitySystem::IsGameplayAbilityActive(LyraInstancedAbility))
                {
                    LyraInstancedAbility.OnAbilityEnded.AddUFunction(this, n"OnAbilityEnd");
                }
                else
                {
                    Warning(f"UNeonAIBTTask_FriendlyAI_HandGrenade::ActivateAbility {ControlledPawn.GetName()} InstancedAbility({InstancedAbility.GetName()}) is not active");
                    FinishExecute(false);
                    return;
                }
            }
            else
            {
                Log(f"UNeonAIBTTask_FriendlyAI_HandGrenade::ActivateAbility {ControlledPawn.GetName()} InstancedAbility is not LyraGameplayAbility");
            }
        }
        else
        {
            Log(f"UNeonAIBTTask_FriendlyAI_HandGrenade::ActivateAbility {ControlledPawn.GetName()} InstancedAbility is invalid");
        }
    }

    UFUNCTION()
    void OnAbilityEnd()
    {
        if (IsValid(CachedNeonAIASC.Get()))
        {
            CachedNeonAIASC.Get().ClearAbilityRuntimeOverrideInfo(ActivatedAbilityHandle);
        }

        if (IsTaskExecuting())
        {
            FinishExecute(true);
        }
        else
        {
            Log("UNeonAIBTTask_FriendlyAI_HandGrenade::OnAbilityEnd is not executing or aborting");
        }
    }

    UFUNCTION(BlueprintOverride)
    void AbortAI(AAIController OwnerController, APawn ControlledPawn)
    {
        ULyraAbilitySystemComponent LASC = NeonAI::GetLyraAbilitySystemComponent(ControlledPawn);
        if (IsValid(LASC))
        {
            LASC.CancelAbilityByHandle(ActivatedAbilityHandle);
        }
        FinishAbort();
    }

    UFUNCTION(BlueprintOverride)
    void FinishedAI(AAIController OwnerController, APawn ControlledPawn)
    {
        FName PawnName = IsValid(ControlledPawn) ? ControlledPawn.GetName() : n"InvalidPawn";
        Log(f"UNeonAIBTTask_FriendlyAI_HandGrenade::FinishedAI {PawnName}");
    }
};