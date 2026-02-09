UCLASS(Meta = (DisplayName = "MBBoss001进食成功: 飞行怪(进食成功飞行怪技能效果)"))
class UGA_Boss001FlyingMonsterEatingEfffect_AS : UNeonAIAbilityMontageBase
{   
    // boss释放光源的位置插槽
    UPROPERTY(Category = "Config")
    FName BossLightPointSocket;

    // 检查玩家是不是在阴影下的插槽
    UPROPERTY(Category = "Config")
    FName PlayerHeadSocket;

    // 检测频率
    UPROPERTY(Category = "Config")
    float DetectionFrequency = 0.15f;

    // 每次受伤值
    UPROPERTY(Category = "Config")
    float DamageFrequency = 10.f;

    // 伤害类型
    UPROPERTY(Category = "Config")
    FGameplayTag DamageType; 

#if EDITORONLY_DATA
    // 启用调试功能
    UPROPERTY(Category = "Config")
    bool bEnableDebug = false;
#endif 

    UFUNCTION(BlueprintOverride)
    void ActivateAbility()
    {
        System::SetTimer(this, f"OnTracePlayer", DetectionFrequency, true);
    }

    UFUNCTION()
    private void OnTracePlayer()
    {
        ANeonAICharacter OwnerCharacter = GetNeonAICharacter();
        FVector SelfLocation = OwnerCharacter.Mesh.GetSocketLocation(BossLightPointSocket);

        for (APlayerState PlayerState : Gameplay::GetGameState().PlayerArray)
        {
            ALyraCharacter PlayerCharacter = Cast<ALyraCharacter>(PlayerState.GetPawn());

            if (!IsValid(PlayerCharacter))
            {
                continue;
            }

            FVector PlayerLocation = PlayerCharacter.Mesh.GetSocketLocation(PlayerHeadSocket);

            TArray<FHitResult> OutHitResults;
            TArray<EObjectTypeQuery> ObjectTypes;
            ObjectTypes.Add(EObjectTypeQuery::Pawn);
            ObjectTypes.Add(EObjectTypeQuery::WorldStatic);

            EDrawDebugTrace DebugTrace = EDrawDebugTrace::None;
#if EDITOR
#if EDITORONLY_DATA
            if (bEnableDebug)
            {
                DebugTrace = EDrawDebugTrace::ForDuration;
            }
#endif
#endif

            System::LineTraceMultiForObjects(
                 SelfLocation,
                 PlayerLocation, 
                 ObjectTypes, 
                 false, 
                 TArray<AActor>(), 
                 DebugTrace, 
                 OutHitResults, 
                 true, 
                 FLinearColor(1.f, 0.f, 0.f, 1.f), 
                 FLinearColor(0.f, 1.f, 0.f, 1.f), 
                 5.f);

            if (OutHitResults.Num() < 0)
            {
                continue;
            }
            
            bool bHasPlayerCharacter = false;
            bool bShouldDamage = true;
            for (const FHitResult& HitResultes : OutHitResults)
            {
                ALyraCharacter LyraCharacter = Cast<ALyraCharacter>(HitResultes.GetActor());

                if (IsValid(LyraCharacter))
                {
                    if (LyraCharacter == PlayerCharacter)
                    {
                        bHasPlayerCharacter = true;
                    }
                }
                else
                {
                    if (HitResultes.GetActor().ActorHasTag(Boss001BunkerActor::ActorTag))
                    {
                        bShouldDamage = false;
                    }
                }
            }

            // 如果没有检测到这次需要检测的玩家则跳过
            if (!bHasPlayerCharacter)
            {
                continue;
            }
            
            if (!bShouldDamage)
            {
                continue;
            }

            FNeonDamageContext DamageContext;
            DamageContext.Damage = DamageFrequency;
            DamageContext.DamageTypeTag = DamageType;
            UNeonHitCommon::ApplyDamage(PlayerCharacter, DamageContext);
        }
    }
}