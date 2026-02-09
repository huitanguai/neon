

UCLASS()
class AScriptNeonAISpawnPatrolPartyActor : ANeonAISpawnPatrolPartyActor
{

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Spawn")
	bool bIsDebug;

	UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category = "Spawn")
	bool bIsPause = false;

	// UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spawn", meta = (AllowedClasses = "/Script/UMGEditor.WidgetBlueprint"))
    // TSoftClassPtr<UUserWidget> DebugIndicatorClass;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spawn")
    bool bMassEntityAI = false;
    //+++ 

	UPROPERTY(VisibleInstanceOnly, Transient, Category = "Spawn")
	UScriptNeonAISpawnPatrolPartyData CurrentPatrolDataAsset = nullptr;

	//当前运行的难度
	UPROPERTY(EditInstanceOnly, Transient, Category = "Spawn")
	EGameDifficultyLevel CurrentDifficultyLevel;

	// + 非配置变量

	//FTimerHandle TimerHandle_DealTrackablePatrol;


	int32		POICapacityNow = 0;

	float TimeInterval;
	float DistanceFromPlayers;

	float CheckInterval;
	TMap<APawn, FOnPatrolCharacterDeathParam> CurrentAISpawnResults;
	TMap<FMassEntityHandle, FOnPatrolCharacterDeathParam> MassEntityHandleParams;
    FNeonAIDifficultyConfig_Patrol PatrolConfig;
	//TMap<ENeonMonsterSizeType, FNeonAIDifficultyConfig_GeneralSpawn> GeneralSpawnConfigs;
	// 
	// AISpawn系统
	//UPROPERTY(Transient)
	//TObjectPtr<UNeonAISpawnSubsystem> AISpawnSubsystem = nullptr;

    //---

    AScriptNeonAISpawnPatrolPartyActor()
    {
    }

    void LoadPatrolConfigs()
    {
        Log("[AScriptNeonAISpawnPatrolActor] 读取 LoadPatrolConfigs 配置");
        CurrentDifficultyLevel = Neon::GetGameDifficultyLevel();
        UNeonAISpawnSubsystem AISpawnSubsystem = UNeonAISpawnSubsystem::Get();
        if(IsValid(AISpawnSubsystem))
        {
            PatrolConfig = AISpawnSubsystem.GetPatrolSpawnConfig();
            Log("[AScriptNeonAISpawnPatrolActor] PatrolConfig InitialCooldownScale=" + PatrolConfig.CooldownInfo.InitialCooldownScale
            + " CooldownScale=" + PatrolConfig.CooldownInfo.CooldownScale);
        }
        else
        {
            Log("[AScriptNeonAISpawnPatrolActor] 读取失败，使用默认值 CurrentDifficultyLevel:" + CurrentDifficultyLevel);
        }
    }

    UFUNCTION(BlueprintOverride)
    void BeginPlay()
    {
        if (HasAuthority())
        {
            LoadPatrolConfigs();
            UWorld LocalWorld = GetWorld();
            if (LocalWorld != nullptr)
            {
                ALyraWorldSettings LyraWorldSettings = Cast<ALyraWorldSettings>(LocalWorld.GetWorldSettings());
                if (LyraWorldSettings != nullptr && !LyraWorldSettings.SpawnPatrolSettingDatas.IsEmpty())
                {
                    //NA_LOG(Error, TEXT("[lvzx] ANeonAIProcessPOIActor: Not Found DifficultyLevel %d class type!"), CurrentDifficultyLevel);
                    int32 LocalRandomSettingIndex = Math::RandHelper(LyraWorldSettings.SpawnPatrolSettingDatas.Num());
                    UScriptNeonAISpawnPatrolSettingData LocalSettingData = Cast<UScriptNeonAISpawnPatrolSettingData>(LyraWorldSettings.SpawnPatrolSettingDatas[LocalRandomSettingIndex].Get());
                    if(LocalSettingData != nullptr)
                    {
                        UScriptNeonAISpawnPatrolPartyData LocalPatrolData;
                        if (!LocalSettingData.SpawnPatrolDatas.Find(CurrentDifficultyLevel, LocalPatrolData))
                        {
                            int32 RandomIndex = Math::RandHelper(LocalSettingData.SpawnPatrolDatas.Num());
                            for (auto LocalIt : LocalSettingData.SpawnPatrolDatas)
                            {
                                    LocalPatrolData = LocalIt.GetValue();
                                    break;
                                // if(RandomIndex >= 0)
                                // {
                                // }
                                // --RandomIndex;
                            }
                        }
                        if (LocalPatrolData != nullptr)
                        {
                            //ProcessData = DuplicateObject(LocalProcessData, this, "ProcessDataCopy");
                            //verify(ProcessData);
                            CurrentPatrolDataAsset = LocalPatrolData;

                            CurrentPatrolDataAsset.ResetMonsterGroupByHandleObjects();
                            this.bIsDebug = CurrentPatrolDataAsset.bIsDebug;
                        }
                    }
                }
            }
        }
    }
    
    UFUNCTION(BlueprintOverride)
    void EndPlay(EEndPlayReason EndPlayReason)
    {
        //NeonAISpawn::CheckAndFixIntValue
    }

	UFUNCTION(BlueprintOverride)
	void Tick(float DeltaTime)
	{
        if (CurrentPatrolDataAsset != nullptr)
        {
            if(!this.bIsPause)
            {
                if (TimeInterval >= 0)
                {
                    TimeInterval = TimeInterval - DeltaTime;
                    if (TimeInterval < 0)
                    {
                        DealTrackablePatrol(DeltaTime);
                    }
                }
            }
            if (CheckInterval >= 0)
            {
                CheckInterval = CheckInterval - DeltaTime;
                if (CheckInterval < 0)
                {
                    CheckAICharacter(DeltaTime);

                    CheckInterval = 0.2f;
                }
            }
        }
	}

	UFUNCTION(BlueprintOverride)
	void SetPause(bool bPause)
	{
        //Super::SetPause(bPause);
        //this.bIsPause = bPause;
	}

    bool TestUpdateTotalCapacity(const FNeonAIProcessMonster& LocalMonster, bool bUpdateValue)
    {
        int32 LocalTotalCapacity = this.POICapacityNow + LocalMonster.MonsterWeigth;

        return false;
    }

    bool TestUpdateTotalCapacity(FNeonAIProcessMonsterGroupTableRow& LocalMonsterGroup, const FNeonAIProcessMonster& LocalMonster,bool bUpdateValue)
    {
        int32 LocalTotalCapacity = LocalMonsterGroup.TotalCapacityNow + LocalMonster.MonsterWeigth;
        if (LocalTotalCapacity <= LocalMonsterGroup.TotalCapacity)
        {
            if (bUpdateValue)
            {
                LocalMonsterGroup.TotalCapacityNow = LocalTotalCapacity;
            }
            Verbose("[lvzx] ANeonAISpawnPatrolActor::TestUpdateTotalCapacity "
            + " bUpdateValue=" + bUpdateValue 
            + " LocalMonsterGroup.TotalCapacityNow/TotalCapacity=" + LocalMonsterGroup.TotalCapacityNow + "/" + LocalMonsterGroup.TotalCapacity
            + " Actor=" + this);
            return true;
        }
        return false;
    }

    bool TestUpdateTotalCapacityAll(FNeonAIProcessMonsterGroupTableRow& LocalMonsterGroup, const FNeonAIProcessMonster& LocalMonster,bool bUpdateValue)
    {   
        bool bIsCanChange = true;
        if(bUpdateValue)
        {
            bIsCanChange = TestUpdateTotalCapacity(LocalMonsterGroup, LocalMonster, false);
            if(bIsCanChange)
            {
                bIsCanChange = TestUpdateTotalCapacity(LocalMonster, false);
            }
        }
        if(bIsCanChange)
        {
            return TestUpdateTotalCapacity(LocalMonsterGroup, LocalMonster, bUpdateValue) && TestUpdateTotalCapacity(LocalMonster, bUpdateValue);
        }
        return false;
    }

    void UpdateCurrentModifierMonster(FNeonAIProcessMonster& LocalMonster, int32 PlayerCount, int32 LocalTotalCapacity/*, float32 OtherSpawnKeepTime*/)
    {
        int32 QuantityRange = Math::RandRange(LocalMonster.QuantityRangeMin, LocalMonster.QuantityRangeMax);
        if (LocalMonster.NumModifier != nullptr)
        {
            LocalMonster.CurrentNumModifier = int32(QuantityRange * LocalMonster.NumModifier.ReturnModifierFunction(PlayerCount));
        }
        else
        {
            LocalMonster.CurrentNumModifier = QuantityRange;
        }

        if (LocalMonster.CountMethod == ECountMethod::WithWeigth)
        {
            //int32 LocalCount = int32(LocalTotalCapacity / LocalMonster.MonsterWeigth);
            int32 LocalCount = Math::IntegerDivisionTrunc(LocalTotalCapacity, LocalMonster.MonsterWeigth);
            if (LocalCount < 1)
            {
                LocalCount = 1;
            }
            LocalMonster.SpawnKeepTimes.SetNum(LocalCount);
        }
        else
        {
            LocalMonster.SpawnKeepTimes.SetNum(LocalMonster.CurrentNumModifier);
        }
        float32 LocalSpawnKeepTime = LocalMonster.SpawnKeepTime /*> 0.0f ? LocalMonster.SpawnKeepTime : OtherSpawnKeepTime*/;
        for (int32 Index = 0; Index < LocalMonster.SpawnKeepTimes.Num(); Index++)
        {
            LocalMonster.SpawnKeepTimes[Index] = Math::RandRange(0.0f, LocalSpawnKeepTime);
        }
    }

        
    void DealTrackablePatrol(float DeltaTime)
    {
        if (CurrentPatrolDataAsset == nullptr)
        {
            return;
        }
        if (!HasAuthority())
        {
            return;
        }
        UNeonAISpawnSubsystem AISpawnSubsystem = UNeonAISpawnSubsystem::Get();
        if(AISpawnSubsystem == nullptr)
        {
            return;
        }
        UWorld LocalWorld = GetWorld();
        //verifyf(World, TEXT("[lvzx] ANeonAISpawnPatrolActor.DealTrackablePatrol: World is null pointer!"));
        if (LocalWorld != nullptr)
        {
            UNavigationSystemV1 NavSystem = NeonAI::GetCurrentNavigationSystem(LocalWorld);//UNavigationSystemV1.GetDefaultObject();
            if (NavSystem == nullptr)
            {
                return;
            }

            //if (CurrentAISpawnResults.Num() >= CurrentPatrolDataAsset.POICapacity)
            // if(this.POICapacityNow >= CurrentPatrolDataAsset.POICapacity)
            // {
            //     return;
            // }

            DistanceFromPlayers = Math::RandRange(CurrentPatrolDataAsset.DistanceFromPlayersMin, CurrentPatrolDataAsset.DistanceFromPlayersMax);

            TArray<AActor> LocalInvailPlayer = GetInvailPlayers();
            TArray<FArrayActor> NearbyActorsGroup = GroupActorsByDistance(LocalInvailPlayer, CurrentPatrolDataAsset.PlayerDistanceInterval);

            if (!NearbyActorsGroup.IsEmpty())
            {
                //NA_LOG(Log, TEXT("NearbyActorsGroup"));
                for (int32 Index = 0; Index < NearbyActorsGroup.Num(); Index++)
                {
                    int32 LocalPatrolCountIndex = NearbyActorsGroup.Num() - 1;// FMath::Min(PatrolCountModifier->ReturnModifierFunction(GetModifierPlayerCount()), NearbyActorsGroup.Num()) - 1;
                    if (LocalPatrolCountIndex >= 0)
                    {
                        const FArrayActor LocalAverageActorDatas = NearbyActorsGroup[Index];
                        TArray<AActor> LocalAverageActors;
                        for(TObjectPtr<AActor> LocalActor : LocalAverageActorDatas.Actors)
                        {
                            LocalAverageActors.Add(LocalActor.Get());
                        }
                        const FVector AverageLocation = Gameplay::GetActorArrayAverageLocation(LocalAverageActors);
                        //随机一个大致方向LocalRandomVector
                        FRotator LocalCheckVector = FRotator(0, Math::RandRange(0, 360), 0);
                        
                        for(int32 PatrolDataIndex = 0; PatrolDataIndex < CurrentPatrolDataAsset.PatrolDatas.Num(); PatrolDataIndex++)
                        {
                            FPatrolPartyData& LocalPatrolData =  CurrentPatrolDataAsset.PatrolDatas[PatrolDataIndex];
                            float32 TestGeneratingWeight = Math::FRand();
                            float32 LocalGeneratingWeight = LocalPatrolData.PatrolSelectgWeight / CurrentPatrolDataAsset.PatrolSelectgWeightAll;
                            //verify(LocalGeneratingWeight <= 1);
                            if (LocalGeneratingWeight > 1)
                            {
                                Error("[lvzx] ANeonAIProcessPOIActor::DealTrackableProcessTableRow LocalGeneratingWeight > 1 : " + LocalGeneratingWeight);
                            }
                            //符合权重百分比就刷怪
                            if (LocalGeneratingWeight >= TestGeneratingWeight)
                            {
                            }
                            else
                            {
                                TestGeneratingWeight = TestGeneratingWeight - LocalGeneratingWeight;
                                Verbose("[lvzx] ANeonAISpawnPOIActor::DealTrackableProcessTableRow LocalGeneratingWeight : " + LocalGeneratingWeight);
                                continue; //如果没有通过继续下一轮
                            }
                            bool Result = false;

                            Verbose("[lvzx] ANeonAISpawnPOIActor::DealTrackableProcessTableRow EntryList Num : " + LocalPatrolData.EntryList.Num());
                            for(FPOIEntry& LocalMonster : LocalPatrolData.EntryList)
                            {
                                // if(!TestUpdateTotalCapacityAll(LocalMonsterGroup, LocalMonster, false))
                                // {
                                //     continue;
                                // }
                                
                                UNeonAIManager Settings = UNeonAIManager.GetDefaultObject();

                                // //随机的生成这批怪物的数量
                                int32 LocalSpawnCount = LocalMonster.NumRange.GetRandomIntValue();
                                FNeonAICharacterConfigTableRow LoaalCharacterConfig;
                                if(Settings.GetCharacterConfigTableRow(LocalMonster.MonsterType, LoaalCharacterConfig))
                                {
                                    FNeonAIDifficultyConfig_GeneralSpawn LocalGeneralSpawn = AISpawnSubsystem.GetGeneralSpawnConfig(LoaalCharacterConfig.Size);
                                    if(LocalGeneralSpawn.SpawnLimitInfo.bEnableSpawn)
                                    {
                                        int32 LocalSpawnCountNew = Math::RoundToInt(LocalSpawnCount * LocalGeneralSpawn.SpawnNumModifyInfo.NumScale);
                                        Log("[lvzx] ANeonAISpawnPatrolActor::DealTrackablePatrol NeonAIDifficultyConfig SpawnLimitInfo "
                                                + " LocalSpawnCountNew="+ LocalSpawnCountNew 
                                                + " LocalSpawnCount="+ LocalSpawnCount
                                                + " Actor=" + this
                                                );
                                        LocalSpawnCount = LocalSpawnCountNew;
                                    }
                                    else
                                    {
                                        LocalSpawnCount = 0;
                                    }
                                }
                                if(LocalSpawnCount <= 0)
                                {
                                    continue;
                                }

                                const int32 KndexCount = 360;
                                //这里开始周边检查是否有合规的出生点
                                float LocalYawDelta = 360.0f / KndexCount;//二分法角度精度
                                for (int32 Kndex = 0; Kndex < KndexCount; Kndex++)
                                {
                                    //二分法左右分离式检测快速获得出生点
                                    //FRotator LocalCheckVector = LocalRandomVector;
                                    const int32 HalfKndex = Kndex >> 1;
                                    if (Kndex % 2 == 0)
                                    {
                                        LocalCheckVector.Yaw += LocalYawDelta * HalfKndex;
                                    }
                                    else
                                    {
                                        LocalCheckVector.Yaw -= LocalYawDelta * HalfKndex;
                                    }
                                    
                                    //float LocalRandomScale = FMath::RandRange(this->DistanceFromPlayersMin, this->DistanceFromPlayersMax);
                                    FVector LocalTargetOffset = Math::VRand() * CurrentPatrolDataAsset.PatrolPositionOffset;
                                    LocalTargetOffset.Z = 0;
                                    FVector LocalRandomPoint = LocalCheckVector.Vector() * CurrentPatrolDataAsset.DistanceFromPlayersMin + AverageLocation;
                                    //LocalRandomPoint.Z = AverageLocation.Z;

                                    bool bLocalHasPlayerNear = false; //在配置忽略玩家范围内是否有玩家,如果有继续重新选点
                                    for (AActor LocalNearPlayer : LocalInvailPlayer)
                                    {
                                        float LocalTestNearLength = (LocalNearPlayer.GetActorLocation() - LocalRandomPoint).Size();
                                        if (LocalTestNearLength < CurrentPatrolDataAsset.IgnoreAnyPlayerDistance)
                                        {
                                            bLocalHasPlayerNear = true;
                                            break;
                                        }
                                    }
                                    if (bLocalHasPlayerNear)
                                    {
                                        continue; //有玩家, 重新选下一个点
                                    }
                                    
                                    float32 LocalRandomSpawnRadius = CurrentPatrolDataAsset.SpawnMonsterRadius;
                                    LocalRandomSpawnRadius = Math::Max(1.0f, LocalRandomSpawnRadius); //防止策划写两个一样的值

                                    const FNavAgentProperties& AgentProperties = AISpawnSubsystem.GetNavAgentPropertiesRefBySpawnTag(LocalMonster.MonsterType);
                                    ANavigationData LocalNavigationData = NeonAI::GetNavDataForProps(NavSystem, AgentProperties);

                                    FVector NavLocation; //判断当前起点是否合法, 否则重新选下一个点
                                    if (LocalNavigationData != nullptr && UNavigationSystemV1::GetRandomReachablePointInRadius(LocalRandomPoint, NavLocation, LocalRandomSpawnRadius, LocalNavigationData))
                                    {
                                        int32 Level = UNeonAIManager::Get().GetDifficultConfigDefaultMonsterLevel();
                                        for (int32 Jndex = 0, JndexCount = LocalSpawnCount << 2; Jndex < LocalSpawnCount && JndexCount > 0; JndexCount--)
                                        {
                                            //第一次没必要选了, 第二次重新在可达的导航点选点
                                            if (Jndex > 0)
                                            {
                                                //判断从固定点随机选的起点导航是否合规
                                                if(!UNavigationSystemV1::GetRandomLocationInNavigableRadius(LocalRandomPoint, NavLocation, LocalRandomSpawnRadius, LocalNavigationData))
                                                {
                                                    continue;
                                                }
                                            }

                                            const FVector LocalStart = NavLocation;
                                            //const FVector LocalOffset = LocalStart - LocalRandomPoint;
                                            const FVector LocalStop = AverageLocation /*+ LocalOffset*/ + LocalTargetOffset;// LocalStart + LocalDirect * this->DistanceFromPlayersMin;// this->DistanceFromPlayersMax * 1;
                                            //FVector LocalDirect = (AverageLocation - LocalRandomPoint).GetSafeNormal2D();
                                            const FVector LocalDirect = (LocalStop - LocalStart).GetSafeNormal2D();
                                            
                                            FVector HitLocation; //判断目标点导航是否可达
                                            if (!UNavigationSystemV1::NavigationRaycast(LocalStart, LocalStop, HitLocation/*, UNavigationQueryFilter::GetQueryFilter(LocalNavigationData, nullptr, nullptr)*/))
                                            //if(!LocalNavigationData.Raycast(LocalStart, LocalStop, HitLocation, UNavigationQueryFilter::GetQueryFilter(LocalNavigationData, nullptr, nullptr)))
                                            {
                                                Jndex++;

                                                FTransform FirstTransform;
                                                FirstTransform.SetLocation(LocalStart);
                                                FirstTransform.SetRotation(FQuat::MakeFromRotator(LocalDirect.Rotation()));

                                                FOnPatrolCharacterDeathParam LocalDeathParam;
                                                LocalDeathParam.PatrolDataIndex = PatrolDataIndex;
                                                LocalDeathParam.PatrolPartyLocation = LocalStop;

                                                bool SpawnResult = SpawnAIActor(LocalMonster, FirstTransform, Level, LocalDeathParam);
                                                
                                                Log("[lvzx] ANeonAISpawnPatrolActor::DealTrackablePatrol SpawnAIActor "
                                                + " PatrolDataIndex="+ PatrolDataIndex 
                                                + " Result="+ SpawnResult
                                                + " Actor=" + this
                                                );
                                                if (SpawnResult)
                                                {	
                                                    Result = SpawnResult;
                                                    //MassEntityHandleParams.Add(Result.EntityHandle, LocalDeathParam);
                                                    // if(!TestUpdateTotalCapacityAll(LocalMonsterGroup, LocalMonster, true))
                                                    // {
                                                    //     break; //刷爆了,break不break都一样要退出二分法, 防止后面修改保留
                                                    // }
                                                    //break;
                                                }
                                            }
                                        }
                                    }
                                    if(Result)
                                    {
                                        //只要有一个怪就不选点了
                                        break;
                                    }
                                }
                            }
                            if(Result)
                            {
                                //只要有一个怪就不选再随机别的队
                                break;
                            }
                        }
                    }
                }
            }
        }
    }

    void CheckAICharacter(float DeltaTime)
    {
        if (CurrentPatrolDataAsset == nullptr)
        {
            return;
        }
        UWorld LocalWorld = GetWorld();
        //verifyf(World, TEXT("[lvzx] ANeonAISpawnPatrolActor.CheckAICharacter: World is null pointer!"));
        if (LocalWorld != nullptr)
        {
            TArray<AActor> LocalInvailPlayer = GetInvailPlayers();
            /*
            for (auto It = LocalWorld->GetPlayerControllerIterator(); It; It++)
            {
                APlayerController LocalController = It->Get();
                APawn LocalCharacter = LocalController ? LocalController->GetPawn() : nullptr;
                if (LocalCharacter)
                {
                    LocalInvailPlayer.Add(LocalCharacter);
                }
            }
            */
            if (LocalInvailPlayer.IsEmpty())
            {
                return;
            }
            for (TMapIterator<APawn, FOnPatrolCharacterDeathParam> LocalAISpawnResult : CurrentAISpawnResults)
            {
                AActor LocakCheckAIPawn = LocalAISpawnResult.GetKey();
                if (LocakCheckAIPawn != nullptr)
                {
                    AActor LocalNearestCharacter = nullptr;
                    double LocalNearestDistance = 9999999999;
                    bool bCanRemove = false;
                    for (AActor LocalCharacter : LocalInvailPlayer)
                    {
                        if (LocalNearestCharacter != nullptr)
                        {
                            double LocalTestDistance = (LocalNearestCharacter.GetActorLocation() - LocalCharacter.GetActorLocation()).SizeSquared2D();
                            if (LocalTestDistance < LocalNearestDistance)
                            {
                                LocalNearestCharacter = LocalCharacter;
                                LocalNearestDistance = LocalTestDistance;
                            }
                        }
                        else
                        {
                            LocalNearestCharacter = LocalCharacter;
                        }
                    }
                    if (LocalNearestCharacter != nullptr)
                    {
                        float LocalSizeSquared = (LocakCheckAIPawn.GetActorLocation() - LocalNearestCharacter.GetActorLocation()).SizeSquared2D();
                        if (LocalSizeSquared > CurrentPatrolDataAsset.DistanceFromPlayersMax * CurrentPatrolDataAsset.DistanceFromPlayersMax * 1.5625)
                        {
                            ANeonAICharacter LocalAICharacter = Cast<ANeonAICharacter>(LocakCheckAIPawn);
                            if (LocalAICharacter != nullptr)
                            {
                                const UNeonAIBehaviorSettings BehaviorSettings = UNeonAIBehaviorSettings.GetDefaultObject();
                                const FGameplayTag BehaviorStateTag = BehaviorSettings.BehaviorPatrolPartyTag;

                                const FGameplayTag LocalBehaviorStateTag = LocalAICharacter.GetCurrentBehaviorStateTag();
                                if (BehaviorStateTag.IsValid() && !LocalBehaviorStateTag.MatchesTag(BehaviorStateTag)/* && !(BehaviorStateTag < LocalBehaviorStateTag)*/)
                                {
                                    //CurrentAISpawnResults.RemoveAt(Index);
                                    LocalAISpawnResult.RemoveCurrent();
                                }
                                else
                                {
                                    //LocalAICharacter.OnDeathStarted(LocalAICharacter.GetOwner());
                                    //LocalAICharacter.OnDeathFinished(LocalAICharacter.GetOwner());
                                    LocalAICharacter.KillSelf("ScriptNeonAISpawnPatrolActor.as: CheckAICharacter Leave fastest for player");
                                }
                                bCanRemove = true;
                            }
                            else
                            {
                                LocakCheckAIPawn.DestroyActor();
                            }
                        }
                    }
                    if (bCanRemove)
                    {
                        //It.RemoveCurrentSwap();
                    }
                }
                else
                {
                    //CurrentAISpawnResults.RemoveAt(Index);
                    LocalAISpawnResult.RemoveCurrent();
                }
            }
        }
    }

    UFUNCTION()
    void OnAICharacterDestroy(AActor DestroyedActor)
    {
        //这里不能用Cast
        FOnPatrolCharacterDeathParam LocalDeathParam;
        if(CurrentAISpawnResults.RemoveAndCopyValue(Cast<ACharacter>(DestroyedActor), LocalDeathParam))//不要用Cast<>
        {
            if(IsValid(CurrentPatrolDataAsset))
            {
                if(CurrentPatrolDataAsset.PatrolDatas.IsValidIndex(LocalDeathParam.PatrolDataIndex))
                {
                    FPatrolPartyData& LocalPatrolData = CurrentPatrolDataAsset.PatrolDatas[LocalDeathParam.PatrolDataIndex];

                    // FNeonAIProcessMonsterGroupTableRow& LocalMonsterGroup = LocalPatrolData.MonsterGroupByHandleObjects;
                    // Verbose("[lvzx] ANeonAISpawnPatrolActor::OnAICharacterDestroy "
                    // + " POICapacityNow/TotalCapacity=" + POICapacityNow + "/" + CurrentPatrolDataAsset.POICapacity
                    // + " LocalMonsterGroup.TotalCapacityNow/TotalCapacity=" + LocalMonsterGroup.TotalCapacityNow + "/" + LocalMonsterGroup.TotalCapacity
                    // + " Actor=" + this);
                }
            }
        }
    }

    UFUNCTION()
    void OnSpawnedAIDead(ACharacter Character)
    {
        OnAICharacterDestroy(Character);
    }
        
    bool SpawnAIActor(const FPOIEntry& LocalSpawnData, FTransform ParamTransform, int32 Level, const FOnPatrolCharacterDeathParam& LocalDeathParam)
    {
        if (LocalSpawnData.MonsterType.IsValid())
        {
            FTransform LocalTransform = ParamTransform;
            FVector LocalScale3D;
            LocalScale3D.X = 1.0;
            LocalScale3D.Y = 1.0;
            LocalScale3D.Z = 1.0;
            LocalTransform.SetScale3D(LocalScale3D);

            
            const UNeonAIBehaviorSettings BehaviorSettings = UNeonAIBehaviorSettings.GetDefaultObject();
            FGameplayTag OverrideTag;
            if(BehaviorSettings != nullptr)
            {
                OverrideTag = BehaviorSettings.BehaviorPatrolPartyTag;
            } 
            else
            {
                //OverrideTag = LocalSpawnData.AIModifier;
            } 

            FNeonAISpawnRuntimeParameters SpawnRuntimeParameters;
            SpawnRuntimeParameters.SpawnTransform = LocalTransform;
            SpawnRuntimeParameters.SpawnType = ENeonAISpawnType::Patrol;
            SpawnRuntimeParameters.OverrideBehavior = OverrideTag;

            if(bMassEntityAI)
            {
                UNeonMassAIEntitySubsystem MassAIEntitySubsystem = UNeonMassAIEntitySubsystem::Get();
                SpawnRuntimeParameters.Level = Level;
                FNeonMassAISpawnResult MassAISpawnResult;
                if (MassAIEntitySubsystem.SpawnEntity(LocalSpawnData.MonsterType, SpawnRuntimeParameters,MassAISpawnResult))
                {
                    MassAIEntitySubsystem.BindEntityActorSpawnedDelegate(MassAISpawnResult.EntityHandle, this, n"OnMassEntitySpawnedComplete");
                }
                if (MassAISpawnResult.bSpawnSuccess)
                {	
                    MassEntityHandleParams.Add(MassAISpawnResult.EntityHandle, LocalDeathParam);
                }
                Log("[ScriptNeonAISpawnPatrolPartyActor SpawnAIActor] SpawnEntity MassAISpawnResult:" + MassAISpawnResult.bSpawnSuccess);
                return MassAISpawnResult.bSpawnSuccess;
            }
            else
            {
                UNeonAISpawnSubsystem AISpawnSubsystem = UNeonAISpawnSubsystem::Get();

                FNeonAISpawnResult NeonAISpawnResult = AISpawnSubsystem.SpawnAIByTag(LocalSpawnData.MonsterType, SpawnRuntimeParameters);
                if (NeonAISpawnResult.SpawnSuccess && NeonAISpawnResult.Pawn != nullptr)
                {
                    SpawnedComplete(NeonAISpawnResult.Pawn, LocalDeathParam);
                }
                Log("[ScriptNeonAISpawnPatrolPartyActor SpawnAIActor] SpawnAI NeonAISpawnResult:" + NeonAISpawnResult.SpawnSuccess);
                return NeonAISpawnResult.SpawnSuccess;
            }
        }
        return false;
    }

    UFUNCTION()
    void OnMassEntitySpawnedComplete(FMassEntityHandle EntityHandle, AActor Actor)
    {
        if(!IsValid(Actor))
        {
            MassEntityHandleParams.Remove(EntityHandle);
            Log("[ScriptNeonAISpawnPatrolPartyActor OnMassEntitySpawnedComplete] not Actor.");
            return;
        }
        if(!HasAuthority())
        {
            MassEntityHandleParams.Remove(EntityHandle);
            Log("[ScriptNeonAISpawnPatrolPartyActor OnMassEntitySpawnedComplete] not Has Authority.");
            return;
        }
        
        FOnPatrolCharacterDeathParam LocalDeathParam;
        if(!MassEntityHandleParams.Find(EntityHandle, LocalDeathParam))
        {
            Log("[ScriptNeonAISpawnPatrolPartyActor OnMassEntitySpawnedComplete] not found EntityHandle.");
            return;
        }
        SpawnedComplete(Actor, LocalDeathParam);
        MassEntityHandleParams.Remove(EntityHandle);

        //必然失败,因为这里是ds
        /*
        //Cast<ALyraPlayerController>(Gameplay::GetPlayerController(0));
        ALyraPlayerController LyraPC = MarkUtil::GetLocalPlayerController(GetWorld());
        if(!IsValid(LyraPC)) 
        {
            return;
        }
        ULyraIndicatorManagerComponent IndicatorManager =  Cast<ULyraIndicatorManagerComponent>(LyraPC.GetComponent(ULyraIndicatorManagerComponent.Get()));
        if (!IsValid(IndicatorManager)) 
        {
            return;
        }
        UIndicatorDescriptor Indicator = Cast<UIndicatorDescriptor>(NewObject(IndicatorManager, UIndicatorDescriptor.Get()));
        
        Indicator.SetSceneComponent(Actor.GetRootComponent());
	    Indicator.SetIndicatorClass(DebugIndicatorClass);
        */
    }

    void SpawnedComplete(AActor Actor, const FOnPatrolCharacterDeathParam& LocalDeathParam)
    {
        Log("[ScriptNeonAISpawnPatrolPartyActor OnMassEntitySpawnedComplete] PatrolDataIndex=" + LocalDeathParam.PatrolDataIndex + " PatrolPartyLocation=" + LocalDeathParam.PatrolPartyLocation.ToString());
        ANeonAICharacter AICharacter = Cast<ANeonAICharacter>(Actor);
        if (AICharacter != nullptr)
        {
            CurrentAISpawnResults.Add(AICharacter, LocalDeathParam);

            AICharacter.OnCharacterDeath.AddUFunction(this, n"OnSpawnedAIDead");
            AICharacter.OnDestroyed.AddUFunction(this, n"OnAICharacterDestroy");	
            
            AAIController LocalAIControlller = Cast<AAIController>(AICharacter.GetController());
            if (LocalAIControlller != nullptr)
            {
                UBrainComponent LocalBrain = LocalAIControlller.BrainComponent;
                UBlackboardComponent LocalBlackboard = LocalAIControlller.Blackboard;
                if (LocalBlackboard != nullptr)
                {
                    LocalBlackboard.SetValueAsVector(n"PatrolPartyLocation", LocalDeathParam.PatrolPartyLocation);
                    
                    //Result.Pawn->GetMovementComponent()->RequestPathMove(LocalStop);
                    //const FNeonAIBehaviorMessage& LocalMessage = FNeonAIBehaviorMessage(LocalSpawnData.Behavior, World->TimeSeconds);
                    //LocalAIPawn->ReceiveBehaviorStateMessage(LocalMessage);
                }
            }
        }
    }
}


UCLASS(Blueprintable)
class UScriptNeonBTTaskAIPatrolParty : UNeonBTTask_BlueprintBase
{
    
    UPROPERTY(EditAnywhere, meta = (DisplayName="快要到达检测导航的距离", ClampMin = "5.0", ForceUnit = "cm"), Category = "Settings")
	float TargetSizeCheck = 200.f;
    
    UPROPERTY(EditAnywhere, meta = (DisplayName="每次检测导航的距离", ClampMin = "5.0", ForceUnit = "cm"), Category = "Settings")
	float TargetNextMoveRange = 500.f;

    //UPROPERTY(VisibleInstanceOnly)
    //float TargetNextMoveRangeNow = 500.f;

    UPROPERTY(EditAnywhere, meta = (DisplayName="接受半径", ClampMin = "5.0", ForceUnit = "cm"), Category = "Settings")
	float AcceptanceRadius = 25.f;

    UPROPERTY(EditAnywhere, meta = (DisplayName="是否开启尝试延长检测距离（如果没有找到可达路线）"), Category = "Settings")
    bool EnableRangeExtension = true;

    UPROPERTY(EditAnywhere, meta = (DisplayName="如果没有找到可达路线，尝试延长检测次数"), Category = "Settings")
    int32 RequestMoveToCount = 100;

    UPROPERTY(VisibleInstanceOnly)
    int32 RequestMoveToCountNow = 0;

    UPROPERTY(EditAnywhere, meta = (ClampMin = "0.0", ForceUnit = "cm", DisplayName="如果没有找到可达路线，尝试延长检测的距离"), Category = "Settings")
    float TargetNextMoveStep = 500.f; 

	// 寻路过程中判断是否接近目标点时是否包含智能体半径
	UPROPERTY(EditAnywhere, Category = "Settings")
	bool bReachTestIncludeAgentRadius = true;

	UPROPERTY(EditAnywhere, Category = "Settings")
	bool bUsePathfinding = true;

	UPROPERTY(EditAnywhere, Category = "Settings")
	TSubclassOf<UNavigationQueryFilter> NavFilterClass;

    FVector StartLocation;
    FVector PatrolPartyLocation;
    FVector MoveDirect;

    	// Called whenever this Task is first executed by the Behavior Tree
	UFUNCTION(BlueprintOverride)
	void ExecuteAI(AAIController OwnerController, APawn ControlledPawn)
	{
		//Print("Executing Example Task!");
		//FinishExecute(true); // Pass false here if this node should inform the Behavior Tree that it failed
        UBlackboardComponent LocalBlackboardComponent = AIHelper::GetBlackboard(ControlledPawn);
        if(IsValid(LocalBlackboardComponent))
        {
            StartLocation = ControlledPawn.GetActorLocation(); //LocalBlackboardComponent.GetValueAsVector(n"StartLocation");
            PatrolPartyLocation = LocalBlackboardComponent.GetValueAsVector(n"PatrolPartyLocation");
            MoveDirect = (PatrolPartyLocation - StartLocation).GetSafeNormal2D();
        }
        //TargetNextMoveRangeNow = TargetNextMoveRange;
        RequestMoveToCountNow = 0;
	}



	// Called while this Task is active in the Behavior Tree
	UFUNCTION(BlueprintOverride)
	void TickAI(AAIController OwnerController, APawn ControlledPawn, float DeltaSeconds)
	{
        UBlackboardComponent LocalBlackboardComponent = AIHelper::GetBlackboard(ControlledPawn);
        if(IsValid(LocalBlackboardComponent))
        {
            UObject TargetObject = LocalBlackboardComponent.GetValueAsObject(n"TargetActor");
            if(IsValid(TargetObject))
            {
                FinishExecute(true);
                return;
            }

            bool bIsChange = false;

            EPathFollowingRequestResult RequestResult = OwnerController.MoveToLocation(PatrolPartyLocation, AcceptanceRadius, bReachTestIncludeAgentRadius, bUsePathfinding, true, true, NavFilterClass, true);
            if(RequestResult == EPathFollowingRequestResult::Failed)
            {
                if(!EnableRangeExtension || RequestMoveToCountNow > RequestMoveToCount)
                {
                    FinishExecute(true);
                    return;
                }
                if(RequestMoveToCountNow <= RequestMoveToCount)
                {
                    //TargetNextMoveRangeNow += TargetNextMoveStep;
                    
                    RequestMoveToCountNow = RequestMoveToCountNow + 1;


                    //PatrolPartyLocation = PatrolPartyLocation + MoveDirect * TargetNextMoveRangeNow;
                    //RequestResult = OwnerController.MoveToLocation(PatrolPartyLocation, AcceptanceRadius, bReachTestIncludeAgentRadius, bUsePathfinding, true, true, NavFilterClass, false);
                    
                    bIsChange = true;
                }
            }
            else
            {
                //TargetNextMoveRangeNow = TargetNextMoveRange;
                RequestMoveToCountNow = 0;
            }

            if(RequestResult == EPathFollowingRequestResult::AlreadyAtGoal)
            {
                bIsChange = true;
            }
            else if(RequestResult == EPathFollowingRequestResult::RequestSuccessful)
            {
                float LocalSizeCheck = (ControlledPawn.GetActorLocation() - PatrolPartyLocation).Size();
                if(LocalSizeCheck < TargetSizeCheck)
                {
                    bIsChange = true;
                }
            }
            if(bIsChange)
            {
                //MoveDirect = ControlledPawn.GetActorForwardVector();
                StartLocation = ControlledPawn.GetActorLocation();
                //PatrolPartyLocation = PatrolPartyLocation + MoveDirect * TargetNextMoveRangeNow;
                PatrolPartyLocation = StartLocation + MoveDirect * TargetNextMoveRange * (RequestMoveToCountNow + 1) ;
                LocalBlackboardComponent.SetValueAsVector(n"PatrolPartyLocation", PatrolPartyLocation);
                //MoveDirect = (PatrolPartyLocation - StartLocation).GetSafeNormal2D(0.0001);
            }
        }
	}

	// Called when the Behavior Tree aborts this Task's execution
	UFUNCTION(BlueprintOverride)
	void AbortAI(AAIController OwnerController, APawn ControlledPawn)
	{
        FinishAbort();
	}
}
