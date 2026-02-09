// 最大尝试生成位置失败次数
const int32 MaxFailedTryGenerateLocationCountCVar = 10;
// 每帧最大生成AI数量
const int32 CVarMaxSpawnAINumPerFrame = 5;

USTRUCT()
struct FTaskSubjectHandleMessage
{
    FNeonAIHandle ActorHandle;
}
USTRUCT()
struct FInitialDeploySpawnContext
{
    int32 GroupId = -1;
};

USTRUCT()
struct FInitialDeployGroupRuntime
{
    int32 GroupId = -1;
    int32 SquadId = -1;
    TArray<AActor> Members;
    TArray<FMassEntityHandle> EntityHandles;
};

UCLASS(Meta = (DisplayName = "初始布怪"))
class UNeonAIDeliverySpawner_InitialDeploy : UNeonAIInvasionScriptSpawnerBase
{
    UPROPERTY(EditAnywhere, Category = "Config")
    ENeonFormationType SquadFormation = ENeonFormationType::Wedge;

    UPROPERTY(EditAnywhere, Category = "Config")
    float SquadFormationSpacing = 300.f;

    UPROPERTY(EditAnywhere, Category = "Config", Meta = (Categories = "AI.Squad"))
    FGameplayTag SquadTemplateTag;

    UPROPERTY(EditAnywhere, Category = "Config")
    bool bSpawnAsEntity = true;

    //是否覆盖等级
    UPROPERTY(EditAnywhere, Category = "Config")
    bool bOverrideMonsterLevel = false;
    //覆盖等级
    UPROPERTY(EditAnywhere, Category = "Config", Meta=(EditCondition="bOverrideMonsterLevel", ClampMin="1", UIMin="1"))
    int32 OverrideMonsterLevel = 1;

    UPROPERTY(NotVisible, Transient)
    TArray<FInitialDeploySpawnContext> SpawnContexts;

    UPROPERTY(NotVisible, Transient)
    TMap<FMassEntityHandle, FInitialDeploySpawnContext> PendingMassContexts;

    UPROPERTY(NotVisible, Transient)
    TMap<int32, FInitialDeployGroupRuntime> GroupRuntimes;

    UPROPERTY(NotVisible, Transient)
    TMap<AActor, int32> ActorToGroupMap;

    UPROPERTY(NotVisible, Transient)
    TMap<AActor, ANeonAIDeliveryPoint_InitialMonsterDeploy> ActorToDeployPointMap;

    UPROPERTY(NotVisible, Transient)
    TMap<ANeonAIDeliveryPoint_InitialMonsterDeploy, int32> PointToGroupIdMap;

    UPROPERTY(NotVisible, Transient)
    TMap<int32, ANeonAIDeliveryPoint_InitialMonsterDeploy> GroupIdToPointMap;

    UPROPERTY(NotVisible, Transient)
    int32 NextGroupId = 1;
    UFUNCTION(BlueprintOverride)
    void Initialize(UNeonAISpawnerSubsystemBase SpawnerSubsystem)
    {
        TryLoadInitialDeployConfig();
    }

    void TryLoadInitialDeployConfig()
    {
        if (IsValid(CachedSpawnerSubsystem))
        {
            auto _World = FAngelscriptGameThreadScopeWorldContext(CachedSpawnerSubsystem.GetWorld());
            UNeonAIManager AIManager = UNeonAIManager::Get();
            if (IsValid(AIManager) && IsValid(AIManager.InitialDeployConfig))
            {
                Log(f"TryLoadInitialDeployConfig config already loaded: {AIManager.InitialDeployConfig.GetName()}");
                const UObject LoadedObject = Cast<const UObject>(AIManager.InitialDeployConfig);
                OnInitialDeployConfigLoaded(LoadedObject);
                return;
            }
            FNeonAILevelConfigTableRow LevelConfigTableRow;
            if (AIManager.GetLevelConfigTableRow(LevelConfigTableRow))
            {
                LevelConfigTableRow.InitialDeployConfig.LoadAsync(FOnSoftObjectLoaded(this, n"OnInitialDeployConfigLoaded"));
            }
            else
            {
                Error("LevelConfigTableRow is not valid");
            }
        }
        else
        {
            Error("SpawnerSubsystem is not valid");
        }
        
    }
    

    UFUNCTION()
    void OnInitialDeployConfigLoaded(const UObject LoadedObject)
    {
        if (IsValid(LoadedObject))
        {
            UNeonAIInitialDeployConfigDataAsset InitialDeployConfig = Cast<UNeonAIInitialDeployConfigDataAsset>(LoadedObject);
            if (IsValid(InitialDeployConfig))
            {
                bInitialDepolyConfigLoaded = true;
                CachedInitialDeployConfig = InitialDeployConfig;
                PointTagToDeployEntryName.Reset();
                for (const auto& Entry : InitialDeployConfig.DeployEntries)
                {
                    // for (const auto& PointTag : Entry.SpawnPointTags.GameplayTags)
                    // {
                    //     if (!PointTagToDeployEntryName.Contains(PointTag))
                    //     {
                    //         PointTagToDeployEntryName.Add(PointTag, Entry.Name);
                    //     }
                    //     else
                    //     {
                    //         Error(f"PointTag {PointTag.ToString()} is duplicated in InitialDeployConfig");
                    //     }
                    // }

                    for (const FNeonAIInitialDeployEntryTemplateConfig& TemplateConfig : Entry.TemplateConfigs)
                    {
                        for (const FGameplayTag& PointTag : TemplateConfig.SpawnPointTags.GameplayTags)
                        {
                            if (!PointTagToDeployEntryName.Contains(PointTag))
                            {
                                PointTagToDeployEntryName.Add(PointTag, Entry.Name);
                            }
                            else
                            {
                                Error(f"PointTag {PointTag.ToString()} is duplicated in InitialDeployConfig");
                            }
                        }
                    }
                }
                Log(f"OnInitialDeployConfigLoaded: {LoadedObject.GetName()}");
            }
            else
            {
                Error(f"LoadedObject {LoadedObject.GetName()} is not UNeonAIInitialDeployConfigDataAsset");
            }
        }
        else
        {
            Error("LoadedObject is not valid");
        }
    }

    UFUNCTION(BlueprintOverride)
    void Reset()
    {
        bInitialDepolyConfigLoaded = false;
        bIsDeployFinished = false;
        CachedInitialDeployConfig = nullptr;
        LastDeployPoint = nullptr;
        PointTagToDeployEntryName.Empty();
        SpawnParams.Empty();
        SpawnResults.Empty();
        FailedTryGenerateLocationCount = 0;
        ExcludedPoints.Empty();
        NearbyDeployPoints.Empty();
        NearbyPointRefreshTimer = 0.f;
        LastConsiderDeployFinishedTimeStamp = -1.f;
        
        SpawnContexts.Empty();
        PendingMassContexts.Empty();
        GroupRuntimes.Empty();
        ActorToGroupMap.Empty();
        ActorToDeployPointMap.Empty();
        PointToGroupIdMap.Empty();
        GroupIdToPointMap.Empty();
        NextGroupId = 1;
    }

    UFUNCTION(BlueprintOverride)
    bool IsActive() const
    {
        UWorld World = IsValid(CachedDeliverySubsystem) ? CachedDeliverySubsystem.GetWorld() : nullptr;
        if (World == nullptr)
        {
            return false;
        }
        float CurrentTime = World.GetTimeSeconds();
        bool bRetryCheckDeployFinished = CurrentTime - LastConsiderDeployFinishedTimeStamp > DeployFinishedCheckInterval;
        return bInitialDepolyConfigLoaded && (!bIsDeployFinished || bRetryCheckDeployFinished);
    }

    UFUNCTION(BlueprintOverride)
    void Tick(float DeltaTime)
    {
        UpdateNearbyDeployPoints(DeltaTime);
        CleanupFinishedDeployPoints();

        const bool bHasPendingSpawn = SpawnParams.Num() != SpawnResults.Num();
        bool bHasActivePoint = HasAvailableDeployPoint();
        if (!bHasActivePoint)
        {
            bHasActivePoint = HasAnyPointCanSpawnGlobal();
        }
        bIsDeployFinished = !bHasPendingSpawn && !bHasActivePoint;
        if (bIsDeployFinished)
        {
            UWorld World = IsValid(CachedDeliverySubsystem) ? CachedDeliverySubsystem.GetWorld() : nullptr;
            LastConsiderDeployFinishedTimeStamp = World != nullptr ? World.GetTimeSeconds() : -1.f;
        }
    }

    UFUNCTION(BlueprintOverride)
    bool ShouldGenerateLocation() const
    {
        return IsValid(TransformGenerator);
    }

    UFUNCTION(BlueprintOverride)
    bool ShouldProcessSpawning() const
    {
        return SpawnParams.Num() != SpawnResults.Num();
    }

    // 获取当前需要处理的点
    ANeonAIDeliveryPoint_InitialMonsterDeploy GetProcessDeployPoint()
    {
        if (!CanGenerateFromPoint(LastDeployPoint))
        {
            LastDeployPoint = nullptr;
        }

        // 还是使用固定频率更新附近刷怪点，避免频繁更新导致性能问题
        // // 若当前附近缓存为空，立即刷新一次，避免等到下一次Tick
        // if (NearbyDeployPoints.Num() <= 0)
        // {
        //     RefreshNearbyDeployPoints();
        // }

        if (IsValid(LastDeployPoint))
        {
            return LastDeployPoint;
        }

        for (ANeonAIDeliveryPoint_InitialMonsterDeploy DeployPoint : NearbyDeployPoints)
        {
            if (CanGenerateFromPoint(DeployPoint))
            {
                LastDeployPoint = DeployPoint;
                break;
            }
        }
        return LastDeployPoint;
    }

    UFUNCTION(BlueprintOverride)
    bool GenerateLocation_Sync(float DeltaTime)
    {
        ANeonAIDeliveryPoint_InitialMonsterDeploy CurrentDeployPoint = GetProcessDeployPoint();
        if (!IsValid(CurrentDeployPoint))
        {
            return false;
        }

        // 如果已经完成Transform生成，则跳过
        if (CurrentDeployPoint.HasFinishTransformGeneration())
        {
            return false;
        }

        const int32 OldLocationGeneratedNum = SpawnParams.Num();
        const FNeonAITransformGeneratorParam TransformGeneratorParam = CurrentDeployPoint.GetTransformGeneratorParam();
        if (TransformGeneratorParam.AgentParams.Num() <= 0)
        {
            Warning(f"UNeonAIDeliverySpawner_InitialDeploy {GetName()} Point {CurrentDeployPoint.GetName()} PointTag {CurrentDeployPoint.DeployTag.ToString()} GenerateLocation_Sync AgentParams Num <= 0");
            return false;
        }
        TransformGenerator.GenerateTransforms(CachedInvasionSubsystem.GetWorld(), TransformGeneratorParam, SpawnParams);
        const int32 NewLocationGeneratedNum = SpawnParams.Num();

        if (NewLocationGeneratedNum > OldLocationGeneratedNum)
        {
            int32 GroupId = -1;
            if (PointToGroupIdMap.Contains(CurrentDeployPoint))
            {
                GroupId = PointToGroupIdMap[CurrentDeployPoint];
            }
            else
            {
                GroupId = NextGroupId;
                NextGroupId++;
                PointToGroupIdMap.Add(CurrentDeployPoint, GroupId);
            }
            if (!GroupIdToPointMap.Contains(GroupId))
            {
                GroupIdToPointMap.Add(GroupId, CurrentDeployPoint);
            }

            for (int Index = OldLocationGeneratedNum; Index < NewLocationGeneratedNum; Index++)
            {
                FNeonAIDeliverySpawnParam& SpawnParam = SpawnParams[Index];
                SpawnParam.InstigatorObject = CurrentDeployPoint;
                SpawnParam.PostSpawnDelegate.BindUFunction(CurrentDeployPoint, n"OnEntityDeployed");

                FInitialDeploySpawnContext Context;
                Context.GroupId = GroupId;
                SpawnContexts.Add(Context);
            }
        }
        else
        {
            FailedTryGenerateLocationCount++;
            if (FailedTryGenerateLocationCount >= MaxFailedTryGenerateLocationCountCVar)
            {
                Error(f"UNeonAIDeliverySpawner_InitialDeploy {GetName()} Point {CurrentDeployPoint.GetName()} PointTag {CurrentDeployPoint.DeployTag.ToString()} GenerateLocation_Sync FailedTryGenerateLocationCount >= MaxFailedTryGenerateLocationCountCVar");
                // 添加到异常点中
                ExcludedPoints.Add(CurrentDeployPoint);
            }
            Warning(f"UNeonAIDeliverySpawner_InitialDeploy {GetName()} Point {CurrentDeployPoint.GetName()} PointTag {CurrentDeployPoint.DeployTag.ToString()} GenerateLocation_Sync NewLocationGeneratedNum <= OldLocationGeneratedNum");
            return false;
        }

        return true;
    }

    FNeonAIDeliverySpawnParam GetNextSpawnParam()
    {
        if (SpawnParams.Num() <= 0)
        {
            return FNeonAIDeliverySpawnParam();
        }
        if (SpawnResults.Num() < SpawnParams.Num())
        {
            return SpawnParams[SpawnResults.Num()];
        }
        return FNeonAIDeliverySpawnParam();
    }

    UFUNCTION(BlueprintOverride)
    void ProcessSpawning(float DeltaTime)
    {
        auto _World = FAngelscriptGameThreadScopeWorldContext(CachedSpawnerSubsystem.GetWorld());
        UNeonAISpawnSubsystem SpawnSubsystem = UNeonAISpawnSubsystem::Get();
        if (!IsValid(SpawnSubsystem))
        {
            Error(f"UNeonAIDeliverySpawner_InitialDeploy {GetName()} SpawnSubsystem is not valid");
            return;
        }
        Log(f"InitialDeploy ProcessSpawning {GetName()} Params={SpawnParams.Num()} Results={SpawnResults.Num()}");

        int32 TrySpawnTimes = 0;
        while (TrySpawnTimes < CVarMaxSpawnAINumPerFrame)
        {
            TrySpawnTimes++;
            int32 CurrentIndex = SpawnResults.Num();
            FNeonAIDeliverySpawnParam SpawnParam = GetNextSpawnParam();
            if (!SpawnParam.Type.IsValid())
            {
                FName InstigatorObjectName = IsValid(SpawnParam.InstigatorObject.Get()) ? SpawnParam.InstigatorObject.Get().GetName() : NAME_None;
                Warning(f"UNeonAIDeliverySpawner_InitialDeploy {GetName()} SpawnParam.Type {SpawnParam.Type.ToString()} is not valid InstigatorObject {InstigatorObjectName}");
                break;
            }
            
            FInitialDeploySpawnContext Context;
            if (SpawnContexts.IsValidIndex(CurrentIndex))
            {
                Context = SpawnContexts[CurrentIndex];
            }

            FNeonAIDeliverySpawnAdditionalParams AdditionalSpawnParams;
            ANeonAIDeliveryPoint_InitialMonsterDeploy DepolyPoint = Cast<ANeonAIDeliveryPoint_InitialMonsterDeploy>(SpawnParam.InstigatorObject.Get());
            if (IsValid(DepolyPoint))
            {
                AdditionalSpawnParams.BehaviorState = DepolyPoint.CachedBehaviorTag;
                AdditionalSpawnParams.TerritoryID = DepolyPoint.SavedTerritoryID;
            }
            AdditionalSpawnParams.SpawnType = ENeonAISpawnType::Wild;
            AdditionalSpawnParams.bSpawnAsEntity = bSpawnAsEntity;
            int32 DefaultLevel = 1;
            if (IsValid(CachedSpawnerSubsystem))
            {
                UNeonAIManager AIManager = UNeonAIManager::Get();
                if (IsValid(AIManager))
                {
                    DefaultLevel = AIManager.GetDifficultConfigDefaultMonsterLevel();
                }
            }

            int32 FinalLevel = bOverrideMonsterLevel? CachedDeliverySubsystem.ResolveMonsterLevel(bOverrideMonsterLevel, OverrideMonsterLevel, DefaultLevel): DefaultLevel;
            if (IsValid(DepolyPoint))
            {
                FinalLevel += DepolyPoint.CachedTemplateLevelOffset;
            }
            AdditionalSpawnParams.Level = FinalLevel;
            FNeonAIDeliverySpawnResult SpawnResult = CachedDeliverySubsystem.SpawnAI(SpawnParam, AdditionalSpawnParams);
            if (IsValid(SpawnResult.SpawnedObject.Get()))
            {
                Log(f"UNeonAIDeliverySpawner_InitialDeploy {GetName()} SpawnParam.Type {SpawnParam.Type.ToString()} spawn success at {SpawnParam.Transform}");
            }
            else if (NeonMassAI::IsValidEntityHandle(SpawnResult.EntityHandle))
            {
                Log(f"UNeonAIDeliverySpawner_InitialDeploy {GetName()} SpawnParam.Type {SpawnParam.Type.ToString()} spawn success at {SpawnParam.Transform} as Entity");
            }
            else
            {
                Error(f"UNeonAIDeliverySpawner_InitialDeploy {GetName()} SpawnParam.Type {SpawnParam.Type.ToString()} spawn failed at {SpawnParam.Transform} Skip");
            }
            
            //TODO 发送怪物出生的信息，内部包含权柄
            OnAISpawned(SpawnResult);
            HandlePostSpawn(SpawnResult, Context);
            SpawnResults.Add(SpawnResult);
        }
    }

    void HandlePostSpawn(const FNeonAIDeliverySpawnResult& SpawnResult, const FInitialDeploySpawnContext& Context)
    {
        if (IsValid(SpawnResult.SpawnedObject.Get()))
        {
            AActor SpawnedActor = Cast<AActor>(SpawnResult.SpawnedObject.Get());
            if (IsValid(SpawnedActor))
            {
                RegisterActorToGroup(SpawnedActor, Context.GroupId);
                BindSpawnedActor(SpawnedActor);
            }
        }
        else if (NeonMassAI::IsValidEntityHandle(SpawnResult.EntityHandle))
        {
            UNeonMassAIEntitySubsystem MassSubsystem = UNeonMassAIEntitySubsystem::Get();
            if (IsValid(MassSubsystem))
            {
                PendingMassContexts.Add(SpawnResult.EntityHandle, Context);
                MassSubsystem.BindEntityActorSpawnedDelegate(SpawnResult.EntityHandle, this, n"OnMassEntitySpawned");
            }

            if (GroupRuntimes.Contains(Context.GroupId))
            {
                FInitialDeployGroupRuntime& Runtime = GroupRuntimes[Context.GroupId];
                Runtime.EntityHandles.Add(SpawnResult.EntityHandle);
            }
            else
            {
                FInitialDeployGroupRuntime Runtime;
                Runtime.GroupId = Context.GroupId;
                Runtime.EntityHandles.Add(SpawnResult.EntityHandle);
                GroupRuntimes.Add(Context.GroupId, Runtime);
            }
        }
    }

    UFUNCTION()
    void OnMassEntitySpawned(FMassEntityHandle EntityHandle, AActor Actor)
    {
        if (!PendingMassContexts.Contains(EntityHandle))
        {
            return;
        }
        FInitialDeploySpawnContext Context = PendingMassContexts[EntityHandle];

        if (IsValid(Actor))
        {
            RegisterActorToGroup(Actor, Context.GroupId);
            BindSpawnedActor(Actor);
        }

        PendingMassContexts.Remove(EntityHandle);
    }

    void RegisterActorToGroup(AActor Actor, int32 GroupId)
    {
        if (!IsValid(Actor) || GroupId < 0)
        {
            return;
        }

        FInitialDeployGroupRuntime Runtime;
        if (GroupRuntimes.Contains(GroupId))
        {
            Runtime = GroupRuntimes[GroupId];
        }
        else
        {
            Runtime.GroupId = GroupId;
            Runtime.SquadId = -1;
        }

        if (Runtime.Members.Contains(Actor))
        {
            return;
        }

        Runtime.Members.Add(Actor);
        ActorToGroupMap.Add(Actor, GroupId);
        if (GroupIdToPointMap.Contains(GroupId))
        {
            ActorToDeployPointMap.Add(Actor, GroupIdToPointMap[GroupId]);
        }

        if (IsAuthorityWorld())
        {
            UNeonSquadManagerSubsystem SquadManager = GetSquadManager();
            if (IsValid(SquadManager))
            {
                if (Runtime.SquadId == -1)
                {
                    Runtime.SquadId = SquadManager.CreateSquadWithTemplateTag(Runtime.Members, SquadTemplateTag);
                    UNeonSquadController SquadController = SquadManager.GetSquadController(Runtime.SquadId);
                    if (IsValid(SquadController))
                    {
                        SquadController.SetFormationType(SquadFormation);
                        SquadController.SetFormationSpacing(SquadFormationSpacing);
                    }
                }
                else
                {
                    TArray<AActor> NewMember;
                    NewMember.Add(Actor);
                    SquadManager.AddMembersToSquad(Runtime.SquadId, NewMember);
                }
            }
        }

        GroupRuntimes[GroupId] = Runtime;
    }

    void RemoveActorFromGroup(AActor Actor)
    {
        if (!ActorToGroupMap.Contains(Actor))
        {
            return;
        }
        int32 GroupId = ActorToGroupMap[Actor];
        ActorToGroupMap.Remove(Actor);
        ActorToDeployPointMap.Remove(Actor);

        if (!GroupRuntimes.Contains(GroupId))
        {
            return;
        }

        FInitialDeployGroupRuntime Runtime = GroupRuntimes[GroupId];
        Runtime.Members.Remove(Actor);

        if (IsAuthorityWorld())
        {
            UNeonSquadManagerSubsystem SquadManager = GetSquadManager();
            if (IsValid(SquadManager) && Runtime.SquadId != -1)
            {
                SquadManager.RemoveMemberFromSquad(Runtime.SquadId, Actor);
            }
        }

        if (Runtime.Members.IsEmpty())
        {
            if (IsAuthorityWorld())
            {
                UNeonSquadManagerSubsystem SquadManager = GetSquadManager();
                if (IsValid(SquadManager) && Runtime.SquadId != -1)
                {
                    SquadManager.DisbandSquad(Runtime.SquadId);
                }
            }
            GroupRuntimes.Remove(GroupId);
        }
        else
        {
            GroupRuntimes[GroupId] = Runtime;
        }
    }

    UNeonSquadManagerSubsystem GetSquadManager() const
    {
        if (!IsValid(CachedDeliverySubsystem))
        {
            return nullptr;
        }
        UWorld World = CachedDeliverySubsystem.GetWorld();
        auto _World = FAngelscriptGameThreadScopeWorldContext(World);
        return UNeonSquadManagerSubsystem::Get();
    }

    bool IsAuthorityWorld() const
    {
        if (!IsValid(CachedDeliverySubsystem))
        {
            return false;
        }
        UWorld World = CachedDeliverySubsystem.GetWorld();
        return IsValid(World) && World.GetNetMode() != ENetMode::NM_Client;
    }

    void BindSpawnedActor(AActor SpawnedActor)
    {
        if (!IsValid(SpawnedActor))
        {
            return;
        }
        ProcessedDeadActors.Remove(SpawnedActor);
        
        ANeonAICharacter AICharacter = Cast<ANeonAICharacter>(SpawnedActor);
        if (!IsValid(AICharacter))
        {
            return;
        }
        AICharacter.OnCharacterDeath.AddUFunction(this, n"OnSpawnedAIDead");
        AICharacter.OnDestroyed.AddUFunction(this, n"OnSpawnedAIDestroyed");
        AICharacter.RegisterOnActorPooled(this, n"OnSpawnedAIRecycled", true);
    }

    void UnbindSpawnedActor(AActor SpawnedActor)
    {
        if (!IsValid(SpawnedActor))
        {
            return;
        }

        ANeonAICharacter AICharacter = Cast<ANeonAICharacter>(SpawnedActor);
        if (!IsValid(AICharacter))
        {
            return;
        }

        RemoveActorFromGroup(SpawnedActor);
        
        AICharacter.OnCharacterDeath.UnbindObject(this);
        AICharacter.OnDestroyed.UnbindObject(this);
        AICharacter.RegisterOnActorPooled(this, n"OnSpawnedAIRecycled", false);
    }

    UFUNCTION()
    void OnAISpawned(FNeonAIDeliverySpawnResult SpawnResult)
    {
        if(IsAuthorityWorld())
        {
            BroadcastSpawnMessage(SpawnResult.SpawnedObject);
        }
    }

    UFUNCTION()
    void OnSpawnedAIDead(ACharacter DeadCharacter)
    {
        if (!IsValid(DeadCharacter))
        {
            return;
        }
        ANeonAICharacter AICharacter = Cast<ANeonAICharacter>(DeadCharacter);
        if (!IsValid(AICharacter))
        {
            return;
        }
        if (ProcessedDeadActors.Contains(DeadCharacter))
        {
            return;
        }
        ProcessedDeadActors.Add(DeadCharacter);

        if (IsAuthorityWorld())
        {
            BroadcastDeathMessage(AICharacter);
        }

        UnbindSpawnedActor(DeadCharacter);
    }

    UFUNCTION()
    void OnSpawnedAIRecycled(ACharacter RecycledCharacter)
    {
        if (!IsValid(RecycledCharacter))
        {
            return;
        }
        ProcessedDeadActors.Remove(RecycledCharacter);
        UnbindSpawnedActor(RecycledCharacter);
    }

    UFUNCTION()
    void OnSpawnedAIDestroyed(AActor DestroyedActor)
    {
        ANeonAICharacter DeadCharacter = Cast<ANeonAICharacter>(DestroyedActor);
        if (IsValid(DeadCharacter) && !DeadCharacter.IsAlive())
        {
            OnSpawnedAIDead(DeadCharacter);
        }
    }

    ANeonAIDeliveryPoint_InitialMonsterDeploy GetDeployPointForActor(AActor Actor) const
    {
        if (!IsValid(Actor))
        {
            return nullptr;
        }
        if (ActorToDeployPointMap.Contains(Actor))
        {
            return ActorToDeployPointMap[Actor];
        }
        if (ActorToGroupMap.Contains(Actor))
        {
            int32 GroupId = ActorToGroupMap[Actor];
            if (GroupIdToPointMap.Contains(GroupId))
            {
                return GroupIdToPointMap[GroupId];
            }
        }
        return nullptr;
    }

    bool TryBuildDeathTag(FGameplayTag& OutDeathTag)
    {
        OutDeathTag = CachedDeathTag;
        if (!OutDeathTag.IsValid())
        {
            OutDeathTag = FGameplayTag::RequestGameplayTag(n"Event.AI.Agent.Common.Death");
        }
        return OutDeathTag.IsValid();
    }
    
    bool TryBuildSpawnTag(FGameplayTag& OutSpawnTag)
    {
        OutSpawnTag = CachedSpawnTag;
        if(!OutSpawnTag.IsValid())
        {
            OutSpawnTag = FGameplayTag::RequestGameplayTag(n"Event.AI.Agent.Common.Spawn");
        }
        return OutSpawnTag.IsValid();
    }

    bool TryGetMonsterTypeId(ANeonAICharacter AICharacter, int32& OutMonsterTypeId)
    {
        OutMonsterTypeId = 0;
        if (!IsValid(AICharacter))
        {
            return false;
        }
        auto _World = FAngelscriptGameThreadScopeWorldContext(AICharacter.GetWorld());
        if (!IsValid(CachedAIManager))
        {
            CachedAIManager = UNeonAIManager::Get();
        }
        if (!IsValid(CachedAIManager))
        {
            return false;
        }
        FNeonAICharacterConfigTableRow ConfigRow;
        if (!CachedAIManager.GetCharacterConfigTableRow(AICharacter.AITag, ConfigRow))
        {
            return false;
        }
        OutMonsterTypeId = ConfigRow.ID;
        return OutMonsterTypeId > 0;
    }

    bool TryBuildTaskMessage(ANeonAIDeliveryPoint_InitialMonsterDeploy DeployPoint, FTaskMessageStruct& OutTaskMsg) const
    {
        if (!IsValid(DeployPoint))
        {
            return false;
        }
        int32 TaskItemId = DeployPoint.GetID();
        if (DeployPoint.TaskItemId > 0)
        {
            TaskItemId = DeployPoint.TaskItemId;
        }
        OutTaskMsg.TaskActorId = TaskUtil_ST::GetActorOuterLevelInstanceGUID(DeployPoint);
        OutTaskMsg.ItemActorId = TaskItemId;
        return true;
    }

    void BroadcastSpawnMessage(TWeakObjectPtr<UObject> SpawnedObject)
    {   
        FGameplayTag SpawnTag;
        if(!TryBuildSpawnTag(SpawnTag))
        {
            return;
        }
        FNeonAIHandle MonsterHandle = Cast<ANeonAICharacter>(SpawnedObject.Get()).GetAIHandle();
        FTaskSubjectHandleMessage TaskMsg;
        TaskMsg.ActorHandle = MonsterHandle;
        UGameplayMessageSubsystem::Get().BroadcastMessage(SpawnTag,TaskMsg);


    }
    void BroadcastDeathMessage(ANeonAICharacter AICharacter)
    {
        ANeonAIDeliveryPoint_InitialMonsterDeploy DeployPoint = GetDeployPointForActor(AICharacter);
        if (!IsValid(DeployPoint))
        {
            return;
        }

        FGameplayTag DeathTag;
        if (!TryBuildDeathTag(DeathTag))
        {
            return;
        }

        FTaskMessageStruct TaskMsgParamData;
        if (!TryBuildTaskMessage(DeployPoint, TaskMsgParamData))
        {
            return;
        }
        int32 MonsterTypeId = 0;
        if (!TryGetMonsterTypeId(AICharacter, MonsterTypeId))
        {
            return;
        }
        TaskMsgParamData.IntParams.Empty();
        TaskMsgParamData.IntParams.Add(MonsterTypeId);

        UWorld MsgWorld = DeployPoint.GetWorld();
        if (!IsValid(MsgWorld))
        {
            MsgWorld = AICharacter.GetWorld();
        }
        if (!IsValid(MsgWorld))
        {
            Warning(n"LogNeonAI", "InitialDeploy DeathEvent invalid world, skip Broadcast");
            return;
        }

        auto _World = FAngelscriptGameThreadScopeWorldContext(MsgWorld);
        UGameplayMessageSubsystem MessageSubsystem = UGameplayMessageSubsystem::Get();
        if (!IsValid(MessageSubsystem))
        {
            Warning(n"LogNeonAI", "InitialDeploy DeathEvent MessageSubsystem invalid, skip Broadcast");
            return;
        }

        MessageSubsystem.BroadcastOuterLevelInstanceMessage(DeployPoint, DeathTag, TaskMsgParamData);
        Log("InitialDeploy DeathEvent Send Point=" + DeployPoint.GetName()
            + " TaskActorId=" + TaskMsgParamData.TaskActorId.ToString()
            + " ItemActorId=" + String::Conv_IntToString(TaskMsgParamData.ItemActorId)
            + " MonsterTypeId=" + String::Conv_IntToString(MonsterTypeId));
    }

    UPROPERTY(NotVisible, Transient, NotEditable)
    TArray<FNeonAIDeliverySpawnParam> SpawnParams;

    UPROPERTY(NotVisible, Transient, NotEditable)
    TArray<FNeonAIDeliverySpawnResult> SpawnResults;

    UPROPERTY(NotVisible, Transient, NotEditable)
    FGameplayTag CachedDeathTag;

    UPROPERTY(NotVisible,Transient,NotEditable)
    FGameplayTag CachedSpawnTag;

    UPROPERTY(NotVisible, Transient, NotEditable)
    UNeonAIManager CachedAIManager;

    UPROPERTY(NotVisible, Transient, NotEditable)
    TSet<AActor> ProcessedDeadActors;

    UPROPERTY(NotVisible, Transient)
    ANeonAIDeliveryPoint_InitialMonsterDeploy LastDeployPoint = nullptr;

    UPROPERTY(NotVisible, Transient)
    bool bIsDeployFinished = false;

    // 上次认为投放结束时间戳
    UPROPERTY(NotVisible, Transient)
    float LastConsiderDeployFinishedTimeStamp = -1.f;

    UPROPERTY(NotVisible, Transient)
    bool bInitialDepolyConfigLoaded = false;

    UPROPERTY(NotVisible, Transient)
    TMap<FGameplayTag, FName> PointTagToDeployEntryName;

    UPROPERTY(NotVisible, Transient)
    const UNeonAIInitialDeployConfigDataAsset CachedInitialDeployConfig = nullptr;

    UPROPERTY(NotVisible, Transient)
    int32 FailedTryGenerateLocationCount = 0;

    // 异常点集合
    UPROPERTY(NotVisible, Transient)
    TSet<ANeonAIDeliveryPoint_InitialMonsterDeploy> ExcludedPoints;

    // 玩家附近刷怪点检查范围
    UPROPERTY(EditDefaultsOnly)
    float PlayerNearbySearchRange = 5000.f;

    // 刷新附近刷怪点的间隔（秒）
    UPROPERTY(EditDefaultsOnly)
    float NearbyPointRefreshInterval = 1.f;

    // 再次尝试检查是否投放完毕间隔时间(秒)
    UPROPERTY(EditDefaultsOnly)
    float DeployFinishedCheckInterval = 1.f;

    UPROPERTY(NotVisible, Transient)
    float NearbyPointRefreshTimer = 0.f;

    UPROPERTY(NotVisible, Transient)
    TArray<ANeonAIDeliveryPoint_InitialMonsterDeploy> NearbyDeployPoints;

    void UpdateNearbyDeployPoints(float DeltaTime)
    {
        NearbyPointRefreshTimer -= DeltaTime;
        if (NearbyPointRefreshTimer <= 0.f)
        {
            RefreshNearbyDeployPoints();
            NearbyPointRefreshTimer = NearbyPointRefreshInterval;
        }
    }

    void RefreshNearbyDeployPoints()
    {
        NearbyPointRefreshTimer = NearbyPointRefreshInterval;
        TArray<FVector> PlayerLocations;
        CollectPlayerLocations(PlayerLocations);

        if (PlayerLocations.Num() <= 0)
        {
            NearbyDeployPoints.Reset();
            LastDeployPoint = nullptr;
            return;
        }

        auto _World = FAngelscriptGameThreadScopeWorldContext(CachedSpawnerSubsystem.GetWorld());
        UNeonAIPointSubsystem PointSubsystem = UNeonAIPointSubsystem::Get();
        if (!IsValid(PointSubsystem))
        {
            return;
        }

        TSet<ANeonAIDeliveryPoint_InitialMonsterDeploy> UniquePoints;
        for (const FVector& PlayerLocation : PlayerLocations)
        {
            TArray<ANeonAIPointBase> DeployPoints = PointSubsystem.FindPoints(PlayerLocation, PlayerNearbySearchRange, ANeonAIDeliveryPoint_InitialMonsterDeploy);
            for (ANeonAIPointBase& Point : DeployPoints)
            {
                ANeonAIDeliveryPoint_InitialMonsterDeploy DeployPoint = Cast<ANeonAIDeliveryPoint_InitialMonsterDeploy>(Point);
                if (CanPointSpawn(DeployPoint))
                {
                    UniquePoints.Add(DeployPoint);
                }
            }
        }

        // ToArray
        NearbyDeployPoints.Empty(UniquePoints.Num());
        for (ANeonAIDeliveryPoint_InitialMonsterDeploy DeployPoint : UniquePoints)
        {
            NearbyDeployPoints.Add(DeployPoint);
        }

        if (!NearbyDeployPoints.Contains(LastDeployPoint))
        {
            LastDeployPoint = nullptr;
        }
    }

    void CollectPlayerLocations(TArray<FVector>& OutLocations) const
    {
        auto _World = FAngelscriptGameThreadScopeWorldContext(CachedSpawnerSubsystem.GetWorld());
        int32 PlayerNum = Gameplay::GetNumPlayerStates();
        for (int32 Index = 0; Index < PlayerNum; Index++)
        {
            APlayerController PlayerController = Gameplay::GetPlayerController(Index);
            if (!IsValid(PlayerController))
            {
                continue;
            }
            FVector PlayerLocation = PlayerController.GetActorLocation();
            APawn ControlledPawn = PlayerController.GetControlledPawn();
            if (IsValid(ControlledPawn))
            {
                PlayerLocation = ControlledPawn.GetActorLocation();
            }
            OutLocations.Add(PlayerLocation);
        }
    }

    void CleanupFinishedDeployPoints()
    {
        for (int32 Index = NearbyDeployPoints.Num() - 1; Index >= 0; Index--)
        {
            if (!CanPointSpawn(NearbyDeployPoints[Index]))
            {
                NearbyDeployPoints.RemoveAt(Index);
            }
        }

        if (!CanGenerateFromPoint(LastDeployPoint))
        {
            LastDeployPoint = nullptr;
        }
    }

    bool HasAvailableDeployPoint() const
    {
        for (ANeonAIDeliveryPoint_InitialMonsterDeploy DeployPoint : NearbyDeployPoints)
        {
            if (CanPointSpawn(DeployPoint))
            {
                return true;
            }
        }
        return false;
    }

    bool HasAnyPointCanSpawnGlobal() const
    {
        auto _World = FAngelscriptGameThreadScopeWorldContext(CachedSpawnerSubsystem.GetWorld());
        UNeonAIPointSubsystem PointSubsystem = UNeonAIPointSubsystem::Get();
        if (!IsValid(PointSubsystem))
        {
            return false;
        }

        TArray<ANeonAIPointBase> DeployPoints = PointSubsystem.GetAllPointsByClass(ANeonAIDeliveryPoint_InitialMonsterDeploy);
        for (ANeonAIPointBase& Point : DeployPoints)
        {
            ANeonAIDeliveryPoint_InitialMonsterDeploy DeployPoint = Cast<ANeonAIDeliveryPoint_InitialMonsterDeploy>(Point);
            if (CanPointSpawn(DeployPoint))
            {
                return true;
            }
        }
        return false;
    }

    bool CanPointSpawn(ANeonAIDeliveryPoint_InitialMonsterDeploy DeployPoint) const
    {
        return IsValid(DeployPoint)
            && !ExcludedPoints.Contains(DeployPoint)
            && DeployPoint.bHasValidTemplate
            && DeployPoint.TotalEntityNum > DeployPoint.DeployedEntityNum;
    }

    bool CanGenerateFromPoint(ANeonAIDeliveryPoint_InitialMonsterDeploy DeployPoint) const
    {
        return CanPointSpawn(DeployPoint) && !DeployPoint.HasFinishTransformGeneration() && DeployPoint.CanGenerateTransform();
    }
}
