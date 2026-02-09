
// MBBoss001进食技能（蒙太奇配置）
struct FBoss001Eating_MontageConfig
{
    // 抓取蒙太奇
	UPROPERTY()
	TSoftObjectPtr<UAnimMontage> GrabMontage;

    // 冲刺起手蒙太奇
	UPROPERTY()
	TSoftObjectPtr<UAnimMontage> DashStartMontage;

    // 爬墙蒙太奇
    UPROPERTY()
    TArray<TSoftObjectPtr<UAnimMontage>> WallClimbMontage;

    // 吞噬怪物蒙太奇
    UPROPERTY()
    TSoftObjectPtr<UAnimMontage> DevourMonster;

    // 吞噬玩家蒙太奇
    UPROPERTY()
    TSoftObjectPtr<UAnimMontage> DevourPlayer;

    // 吞噬玩家打断动画
    UPROPERTY()
    TSoftObjectPtr<UAnimMontage> DevourPlayerInterrupted;
}

UCLASS(Meta = (DisplayName = "MBBoss001进食技能"))
class UGA_Boss001Eating_AS : UNeonAIAbilityMontageBase
{
    // 抓取玩家距离
    UPROPERTY()
    float GetPlayerDistance = 300.f;

    // 检测墙范围
    UPROPERTY()
    float WallDetectionRange = 1000.f;

    // 该GA不自动激活播放动画
    // default bAutoPlayMontageWhenAbilityActivated = false;

    // 蒙太奇配置
    UPROPERTY()
    FBoss001Eating_MontageConfig MontageConfig;

    UPROPERTY(NotEditable)
    TObjectPtr<AActor> TargetLockActor;

    UFUNCTION(BlueprintOverride)
    void ActivateAbility()
    {
        TargetLockActor = GetLocaPlayerActor();
        AlertPlayer(TargetLockActor);

        if (!IsValid(TargetLockActor.Get()))
        {
            return;
        }

        // 与玩家距离
        float TargetPlayerDistance = GetOwningActorFromActorInfo().GetActorLocation().Dist2D(TargetLockActor.Get().GetActorLocation());

        // 是否满足爬取玩家距离
        bool bInGetPlayerDistance = TargetPlayerDistance < GetPlayerDistance;
    }

    // 当冲刺完成了
    UFUNCTION()
    void OnDashFinished()
    {

    }

    // 当技能中断了
    UFUNCTION()
    void OnAbilityInterruption()
    {

    }

    // 对玩家进行预警
    void AlertPlayer(AActor InPlayerActor)
    {

    }

    // 取消对玩家预警
    void CancelAlertPlayer(AActor InPlayerActor)
    {

    }

    // 检查有玩家在范围内不
    void CheckPlayersInRange()
    {

    }

    // 检查符合条件的怪物，并进行击杀
    void CheckToKillMonster()
    {

    }

    // 获取可用触手数量
    int32 GetTentaclesReadyNumber()
    {
        return 0;
    }

    // 是否有怪物被吃了
    bool IsMonsterEaten()
    {
        return false;
    }

    // 玩家是否死亡
    bool IsPlayerDead(AActor InPlayeractor)
    {
        return false;
    }

    // 在范围内有怪物吗
    bool HasMonsterInRange()
    {
        return false;
    }

    // 有墙吗
    bool HasAnyWalls()
    {
        return false;
    }

    // 获取技能锁定的玩家Actor
    AActor GetLocaPlayerActor()
    {
        ANeonAIController NeonAIController = GetNeonAIController();

        if (!IsValid(NeonAIController))
        {
            return nullptr;
        }

        TArray<AActor> IdentifiedActors = NeonAIController.GetAIHatredComponent().GetAllIdentifiedActors();

        if (IdentifiedActors.Num() == 0)
        {
            Warning(f"UGA_Boss001Eating_AS::ActivateAbility No target locked.");
            return nullptr;
        }

        // 随机获取锁定目标
        int32 RandomIndex = Math::RandRange(0, (IdentifiedActors.Num() - 1));
        return IdentifiedActors[RandomIndex];
    }
}