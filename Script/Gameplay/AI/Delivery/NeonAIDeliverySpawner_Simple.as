// 简单AI生成器：统一生成流程（流程与InvasionEventV3一致）

UCLASS(meta = (DisplayName = "Simple AI Delivery Spawner"))
class UNeonAIDeliverySpawner_Simple : UNeonAIDeliveryScriptSpawnerBase
{
    // UPROPERTY(EditAnywhere, meta=(RowType = "/Script/Angelscript.NeonAIProcessMonsterGroupTableRow"))
    // FDataTableRowHandle MonsterGroupRow;

    UPROPERTY(EditAnywhere, Meta = (Categories = "AI.Type"))
    FGameplayTagContainer SpawnTags;

    UPROPERTY(EditAnywhere, meta=(ClampMin="0", ClampMax="100", UIMin="1", UIMax="50"))
    int32 SpawnNum = 1;

    // 生成半径范围
    UPROPERTY(EditAnywhere)
    FVector2D SpawnRange = FVector2D(0.f, 3000.f);

    // An optional behavior state to apply to the AI upon spawning.
    UPROPERTY(EditAnywhere, Meta = (Categories = "AI.Behavior"))
    FGameplayTag OverrideBehaviorState;

    UPROPERTY(EditAnywhere)
    ENeonAISpawnType SpawnType = ENeonAISpawnType::Default;

    UPROPERTY(EditAnywhere)
    bool bSpawnAsEntity = true;

    UPROPERTY(EditAnywhere, Meta = (EditCondition = "bSpawnAsEntity", EditConditionHides))
    bool bEntityActorDespawnedNotOccupyCapacity = true;

    // Initial delay before the first spawn check.
    UPROPERTY(EditAnywhere, meta=(ClampMin="0", UIMin="0"))
    float InitialDelay = 0.f;

    UPROPERTY(EditAnywhere, meta=(ClampMin="0.1", ClampMax="60", UIMin="0.1", UIMax="10"))
    float SpawnInterval = 2.f;

    UPROPERTY(EditAnywhere)
    bool bLoopSpawn = false;

    UPROPERTY(EditAnywhere)
    bool bConsiderDeadAsValid = false;

    // 覆盖生成配置
    UPROPERTY(EditAnywhere)
    TArray<TSoftObjectPtr<UNeonAIPrimaryDataAsset>> OverrideSpawnConfigs;

    UPROPERTY(Transient, NotVisible)
    TArray<FNeonAIDeliverySpawnParam> SpawnParams;

    UPROPERTY(Transient, NotVisible)
    TArray<FNeonAIDeliverySpawnResult> SpawnResults;

    UPROPERTY(Transient, NotVisible)
    TMap<FMassEntityHandle, FNeonAIDeliverySpawnParam> SpawnedEntityMap;

    // 运行时数据一定要标上Transient, NotVisible，否则会被保存下来
    UPROPERTY(Transient, NotVisible)
    bool bInitialDelayPassed = false;

    UPROPERTY(Transient, NotVisible)
    float SpawnTimer = 0.f;

    UPROPERTY(Transient, NotVisible)
    bool bTrySpawnLocation = false;

    UFUNCTION(BlueprintOverride)
    void Initialize(UNeonAISpawnerSubsystemBase DeliverySubsystem)
    {
        SpawnParams.Reset();
        SpawnResults.Reset();
		SpawnedEntityMap.Reset();
        SpawnTimer = InitialDelay;
        bInitialDelayPassed = false;
        bTrySpawnLocation = false;
    }

    UFUNCTION(BlueprintOverride)
    void Reset()
    {
        SpawnParams.Reset();
        SpawnResults.Reset();
		SpawnedEntityMap.Reset();
        SpawnTimer = 0.f;
        bInitialDelayPassed = false;
        bTrySpawnLocation = false;
    }

    UFUNCTION(BlueprintOverride)
    bool IsActive() const
    {
        return SpawnResults.Num() < SpawnParams.Num() || SpawnParams.Num() < SpawnNum || bSpawnAsEntity;
    }

    UFUNCTION(BlueprintOverride)
    void Tick(float DeltaTime)
    {
        // Handle the initial delay before any spawning occurs.
        if (!bInitialDelayPassed)
        {
            SpawnTimer -= DeltaTime;
            if (SpawnTimer <= 0.f)
            {
                bInitialDelayPassed = true;
                SpawnTimer = 0.f; // Ensures the first spawn check happens immediately.
                bTrySpawnLocation = true;
            }
            return; // Still waiting for the initial delay to pass.
        }

        bTrySpawnLocation = false;

        // 每帧尝试生成新参数
        SpawnTimer -= DeltaTime;
        if (SpawnTimer <= 0.f)
        {
            SpawnTimer = SpawnInterval;
            bTrySpawnLocation = true;
        }
    }

    UFUNCTION(BlueprintOverride)
    bool ShouldGenerateLocation() const
    {
        // 检查是否有有效玩家控制器
        bool bHasValidPlayerController = GetFirstPlayerController() != nullptr;
        return bTrySpawnLocation && SpawnParams.Num() < SpawnNum && bHasValidPlayerController;
    }

    UFUNCTION(BlueprintOverride)
    bool ShouldProcessSpawning() const
    {
        return SpawnParams.Num() != SpawnResults.Num();
    }

    UFUNCTION(BlueprintOverride)
    bool GenerateLocation_Sync(float DeltaTime)
    {
        if (SpawnTags.IsEmpty())
        {
            Log("[SimpleSpawner] 配置生成标签为空");
            return false;
        }
        auto _World = FAngelscriptGameThreadScopeWorldContext(CachedDeliverySubsystem.GetWorld());    
        
        // 随机选择一个标签, 并生成一个AgentParam
        FNeonAITransformGeneratorParam_AgentParam AgentParam;
        int32 TotalTagNum = SpawnTags.Num();
        int32 RandomTagIdx = Math::RandRange(0, TotalTagNum - 1);
        FGameplayTag RandomTag = SpawnTags.GameplayTags[RandomTagIdx];
        AgentParam.Type = RandomTag;
        AgentParam.RequestNum = 1;
        UNeonAISpawnSubsystem NeonAISpawnSubsystem = UNeonAISpawnSubsystem::Get();
        if(IsValid(NeonAISpawnSubsystem))
        {
            AgentParam.AgentProperties = NeonAISpawnSubsystem.GetNavAgentPropertiesRefBySpawnTag(AgentParam.Type);
        }

        APlayerController PlayerController = GetFirstPlayerController();
        if (!IsValid(PlayerController))
        {
            Log("[SimpleSpawner] 未找到有效玩家控制器");
            return false;
        }

        FNeonAITransformGeneratorParam TransformParams;
        TransformParams.Center = IsValid(PlayerController.GetControlledPawn()) ? PlayerController.GetControlledPawn().GetActorLocation() : PlayerController.GetActorLocation();
        TransformParams.MinRadius = SpawnRange.X;
        TransformParams.MaxRadius = SpawnRange.Y;
        TransformParams.AgentParams.Add(AgentParam);
        TArray<FNeonAIDeliverySpawnParam> OutSpawnParams;
        TransformGenerator.GenerateTransforms(CachedDeliverySubsystem.GetWorld(), TransformParams, OutSpawnParams);

        if (OutSpawnParams.Num() > 0)
        {
            SpawnParams.Append(OutSpawnParams);
        }
        return true;
    }

    UFUNCTION(BlueprintOverride)
    void ProcessSpawning(float DeltaTime)
    {

        auto _World = FAngelscriptGameThreadScopeWorldContext(CachedDeliverySubsystem.GetWorld()); 
        UNeonAIDeliverySubsystem AIDeliverySubsystem = UNeonAIDeliverySubsystem::Get();
        if (!IsValid(AIDeliverySubsystem)) return;
        int32 NextIdx = SpawnResults.Num();
        // 一次处理一个（可调整批量/全部）
        if (NextIdx < SpawnParams.Num())
        {
            FNeonAIDeliverySpawnAdditionalParams AddParams;
            AddParams.BehaviorState = OverrideBehaviorState;
            AddParams.SpawnType = SpawnType;
            AddParams.bSpawnAsEntity = bSpawnAsEntity;
            for (const auto& ConfigPath : OverrideSpawnConfigs)
            {
                if (!ConfigPath.IsNull())
                {
                    UObject ConfigObject = ConfigPath.ToSoftObjectPath().TryLoad();
                    UNeonAIPrimaryDataAsset PrimaryDataAsset = Cast<UNeonAIPrimaryDataAsset>(ConfigObject);
                    if (IsValid(PrimaryDataAsset))
                    {
                        AddParams.OverrideConfigAssets.Add(PrimaryDataAsset);
                    }
                    else
                    {
                        Error(f"UNeonAIDeliverySpawner_Simple: Failed to load OverrideSpawnConfig: {ConfigPath.ToString()}");
                    }
                }
            }
            FNeonAIDeliverySpawnResult SpawnResult = AIDeliverySubsystem.SpawnAI(SpawnParams[NextIdx], AddParams);
            SpawnResults.Add(SpawnResult);

            if (IsValid(SpawnResult.SpawnedObject.Get()))
            {
                AActor SpawnedActor = Cast<AActor>(SpawnResult.SpawnedObject.Get());
                ANeonAICharacter AICharacter = Cast<ANeonAICharacter>(SpawnedActor);
                if(IsValid(AICharacter))
                {
                    AICharacter.OnCharacterDeath.AddUFunction(this, n"OnSpawnedCharacterDead");
                }

                float TimeStamp = CachedDeliverySubsystem.GetWorld().GetTimeSeconds();
                Log(f"UNeonAIDeliverySpawner_Simple: Spawned AI of type {SpawnParams[NextIdx].Type.GetTagName()} at {SpawnedActor.GetActorLocation()} at time {TimeStamp}");
            }
            else if (NeonMassAI::IsValidEntityHandle(SpawnResult.EntityHandle))
            {
                SpawnedEntityMap.Add(SpawnResult.EntityHandle, SpawnParams[NextIdx]);
                UNeonMassAIEntitySubsystem EntitySubsystem = UNeonMassAIEntitySubsystem::Get();
                if (IsValid(EntitySubsystem))
                {
                    EntitySubsystem.BindEntityActorSpawnedDelegate(SpawnResult.EntityHandle, this, n"OnEntityActorSpawned");
                    EntitySubsystem.BindEntityActorDespawnedDelegate(SpawnResult.EntityHandle, this, n"OnEntityActorDespawned");
                }
            }
            else
            {
                Error(f"UNeonAIDeliverySpawner_Simple: Failed to spawn AI of type {SpawnParams[NextIdx].Type.GetTagName()}");
            }
        }
    }

    UFUNCTION()
    void OnSpawnedCharacterDead(ACharacter DeadCharacter)
    {
        OnActorConsideredNotOccupyCapacity(DeadCharacter);
        OnSpawnedActorInvalid(DeadCharacter);
    }

    UFUNCTION()
    void OnSpawnedActorInvalid(AActor InvalidActor)
    {
        ANeonAICharacter AICharacter = Cast<ANeonAICharacter>(InvalidActor);
        if (IsValid(AICharacter))
        {
            AICharacter.OnCharacterDeath.UnbindObject(this);
        }
    }

    void OnActorConsideredNotOccupyCapacity(AActor InActor)
    {
        // 循环生成模式下，需要移除死亡AI的生成结果
        if (!bLoopSpawn) return;

        if (SpawnParams.Num() == SpawnNum)
        {
            // 重新开始生成时，重新设置定时器
            SpawnTimer = SpawnInterval;
        }

        // The main Tick loop will handle respawning. We just need to remove the dead actor from our list.
        for (int32 Idx = SpawnResults.Num() - 1; Idx >= 0; Idx--)
        {
            FNeonAIDeliverySpawnResult& R = SpawnResults[Idx];
            if (IsValid(R.SpawnedObject.Get()))
            {
                AActor Actor = Cast<AActor>(R.SpawnedObject.Get());
                if (IsValid(Actor) && Actor == InActor)
                {
                    SpawnResults.RemoveAt(Idx); // 移除死亡AI的生成结果
                    SpawnParams.RemoveAt(Idx); // 移除对应的生成参数
                    break;
                }
            }
            else if (NeonMassAI::IsValidEntityHandle(R.EntityHandle))
            {
                ANeonAICharacter AICharacter = Cast<ANeonAICharacter>(InActor);
                FMassEntityHandle DeadEntityHandle;
                if (IsValid(AICharacter) && AICharacter.GetMassEntity(DeadEntityHandle))
                {
                    if (NeonMassAI::IsEntityHandleEqual(DeadEntityHandle, R.EntityHandle))
                    {
                        SpawnResults.RemoveAt(Idx); // 移除死亡AI的生成结果
                        SpawnParams.RemoveAt(Idx); // 移除对应的生成参数
                        break;
                    }
                }
            }
        }
    }

    APlayerController GetFirstPlayerController() const
    {
        UWorld World = CachedDeliverySubsystem.GetWorld();
        if (!IsValid(World)) return nullptr;

        auto _World = FAngelscriptGameThreadScopeWorldContext(World);
        TArray<AActor> AllPlayerControllers;
        GetAllActorsOfClass(APlayerController, AllPlayerControllers);
        int32 PlayerControllerNum = AllPlayerControllers.Num();
        if (PlayerControllerNum > 0)
        {
            return Cast<APlayerController>(AllPlayerControllers[0]);
        }
        return nullptr;
    }

    UFUNCTION()
    void OnEntityActorSpawned(FMassEntityHandle EntityHandle, AActor SpawnedActor)
    {
        if (!NeonMassAI::IsValidEntityHandle(EntityHandle)) return;

        if (!IsValid(SpawnedActor)) return;
        
        if (!SpawnedEntityMap.Contains(EntityHandle))
        {
            Warning(f"UNeonAIDeliverySpawner_Simple: Received OnEntityActorSpawned for unknown entity handle: {NeonMassAI::GetEntityHandleDebugString(EntityHandle)}");
            return;
        }

        Log(f"UNeonAIDeliverySpawner_Simple: Received OnEntityActorSpawned for entity handle: {NeonMassAI::GetEntityHandleDebugString(EntityHandle)}, SpawnedActor: {SpawnedActor.GetName()}");

        ANeonAICharacter AICharacter = Cast<ANeonAICharacter>(SpawnedActor);
        if(IsValid(AICharacter))
        {
            AICharacter.OnCharacterDeath.AddUFunction(this, n"OnSpawnedCharacterDead");
        }
    }

    UFUNCTION()
    void OnEntityActorDespawned(FMassEntityHandle EntityHandle, AActor Actor)
    {
        if (!NeonMassAI::IsValidEntityHandle(EntityHandle)) return;

        if (!IsValid(Actor)) return;
        
        if (!SpawnedEntityMap.Contains(EntityHandle))
        {
            Warning(f"UNeonAIDeliverySpawner_Simple: Received OnEntityActorDespawned for unknown entity handle: {NeonMassAI::GetEntityHandleDebugString(EntityHandle)}");
            return;
        }

        Log(f"UNeonAIDeliverySpawner_Simple: Received OnEntityActorDespawned for entity handle: {NeonMassAI::GetEntityHandleDebugString(EntityHandle)}, Actor: {Actor.GetName()}");

        if (bEntityActorDespawnedNotOccupyCapacity)
        {
            OnActorConsideredNotOccupyCapacity(Actor);
        }
        OnSpawnedActorInvalid(Actor);
    }
}
