UCLASS()
class UNeonAIBTTask_FriendlyAI_Fire : UNeonBTTask_BlueprintBase
{
	// 开火间隔
    UPROPERTY(Category = "Config")
	float FiringInterval = 0.5f;
	// 开火次数
    UPROPERTY(Category = "Config")
	int32 NumberOfShots = 5;
	// 启用循环开火
    UPROPERTY(Category = "Config")
	bool bEnableCycling = false;
	// 开火循环间隔
    UPROPERTY(Category = "Config")
	float FiringCycleInterval = 1.f;
	// 强制开火，不管能不能攻击到目标
    UPROPERTY(Category = "Config")
	bool bForceFire = false;
    // // 开火动画
    // UPROPERTY(Category = "Config")
    // TObjectPtr<UAnimMontage> FireMontage;

    // default FireMontage = Cast<UAnimMontage>(FindObject(nullptr, f"/Script/Engine.AnimMontage'/Game/Gameplay/AI/DevOnlyAssets/AIPreResearch/FriendlyAI/Animations/Action/AM_MM_Rifle_Fire.AM_MM_Rifle_Fire'"));

    UFUNCTION(BlueprintOverride)
    void ExecuteAI(AAIController OwnerController, APawn ControlledPawn)
    {
        UNeonAIFiringManagementComponent AIFiringManagementComponent = ControlledPawn.GetComponentByClass(UNeonAIFiringManagementComponent);

        if (!IsValid(AIFiringManagementComponent))
        {
            FinishExecute(false);
            return;
        }

        FNeonAIFiringConfig FireConfig;
        FireConfig.FiringInterval = FiringInterval;
        FireConfig.NumberOfShots = NumberOfShots;
        FireConfig.bEnableCycling = bEnableCycling;
        FireConfig.FiringCycleInterval = FiringCycleInterval;
        FireConfig.bForceFire = bForceFire;

        AIFiringManagementComponent.StartFire(FireConfig);
        FinishExecute(true);
    }
};