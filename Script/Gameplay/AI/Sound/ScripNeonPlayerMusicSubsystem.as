
UCLASS(config = Game, defaultconfig)
class UScriptNeonPlayerMusicSettings : UDeveloperSettings
{

	//角色身上有5名敌人以上怪物的最高仇恨值（数值可调试），目前屏蔽建议默认用0
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Config, Category = "Spawn")
	int32 IdentifiedTargetCount = 0;

	// //角色身上有5名敌人以上怪物的最高仇恨值（数值可调试）
	// UPROPERTY(EditAnywhere, BlueprintReadWrite, Config, Category = "Spawn")
	// int32 HateValue = 0;

	//刷怪点离玩家多远
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Config, Category = "Spawn")
	float32 SpawnableDistanceWithPlayer = 3000.0;
    
    //附近有活动刷怪点的检测间隔
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Meta=(ClampMin=3), Config, Category = "Spawn")
	float32 SpawnableDistanceWithPlayerIntervalTime = 9;

    //检测状态切换的频率，比如进入常规，还是进入idle的检测频率，不影响事件间隔，默认2秒
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Meta=(ClampMin=1), Config, Category = "Spawn")
	float32 CheckSafeStateChangedTime = 2;

    //经过X秒过度变为非战斗音乐，音量逐渐变小到消失			
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Config, Category = "Spawn", meta = (Units = " s"))
	float32 TimeToEventIdle = 10;

    //仇恨的RTPC资源
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Config, Category = "Spawn")
	TSoftObjectPtr<UAkRtpc> AkRtpcHateValue;

	//关卡背景音乐
	UPROPERTY(NotVisible, BlueprintReadWrite, Config, Category = "Spawn")
	TSoftObjectPtr<UAkAudioEvent> AkAudioEventBackground;

	//常规休闲
	UPROPERTY(NotVisible, BlueprintReadWrite, Config, Category = "Spawn")
	TSoftObjectPtr<UAkAudioEvent> AkAudioEventIdle;

	//战斗_野怪+支线
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Config, Category = "Spawn")
	TSoftObjectPtr<UAkAudioEvent> AkAudioEventBranchFight;

	//战斗_主线
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Config, Category = "Spawn")
	TSoftObjectPtr<UAkAudioEvent> AkAudioEventMainFight;

	//强战斗
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Config, Category = "Spawn")
	TSoftObjectPtr<UAkAudioEvent> AkAudioEventIntenseFight;
}

UENUM()
enum EScripNeonPlayerMusicSwitchLogic
{
    //播放背景音乐
    EventBackground,

    //Low Level
    EventBranchFight,

    // 任务结束音乐
    EventIdle,

    //Low Level Main Mission
    EventMainFight,
    //High Level
    EventIntenseFight,
};

// namespace NeonPlayerMusic
// {
// }

UCLASS()
class UScripNeonPlayerMusicSubsystem : UScripNeonPlayerMusicBaseSubsystem
{
    UPROPERTY()
    TWeakObjectPtr<APlayerController> PlayerController;
    
    //当前的切换逻辑
    UPROPERTY(Transient)
    EScripNeonPlayerMusicSwitchLogic SwitchLogic = EScripNeonPlayerMusicSwitchLogic::EventIdle;

    // 当前仇恨值
    UPROPERTY(Transient, BlueprintReadOnly)
    int CurrentHatredCount = -1;

    float LastDeltaSeconds;
    float LastCheckSpawnableTime;
    bool bCannotChangeEventIdle;

    FTimerHandle TimerHandle;
    FGameplayMessageListenerHandle MessageListenerHandle;

    //开机
	UFUNCTION(BlueprintOverride)
	void Initialize()
	{
        
        UScriptNeonPlayerMusicSettings LocalSettings = UScriptNeonPlayerMusicSettings.GetDefaultObject();
        if(!IsValid(LocalSettings))
        {
            Log("UScripNeonPlayerMusicSubsystem.PlayerLevelMusic UScriptNeonPlayerMusicSettings is Null Pointer!");
            return;
        }

        TimerHandle = System::SetTimerByName(this, n"OnTimerTick", LocalSettings.CheckSafeStateChangedTime, true, false, 3.0f);

        //MessageListenerHandle = UGameplayMessageSubsystem::Get().RegisterListener(GameplayTags::Event_Task_SubmitRes, this, n"OnEventTaskSubmitRes",FSubmitTaskServerData());
        //UGameplayMessageSubsystem::Get().BroadcastMessage(GameplayTags::Event_Task_TaskOver, FSubmitTaskServerData());
	}

    //关机
	UFUNCTION(BlueprintOverride)
	void Deinitialize()
	{
        System::ClearAndInvalidateTimerHandle(TimerHandle);

        UGameplayMessageSubsystem::Get().UnregisterListener(MessageListenerHandle);
	}
    
    void RetainPlayerController(APlayerController NewPlayerController)
    {
        // ULocalPlayer LocalPlayer = GetLocalPlayer();
        // if(IsValidMulti(LocalPlayer))
        // {
            //auto NotUse = FAngelscriptGameThreadScopeWorldContext(GetWorld());
            //int LocalControllerId = LocalPlayer.GetControllerId();
            APlayerController LocalPlayerController = NewPlayerController;//Gameplay::GetPlayerControllerFromID(LocalControllerId);
            if(IsValid(LocalPlayerController))
            {
                PlayerController = LocalPlayerController;

                LocalPlayerController.OnPossessedPawnChanged.AddUFunction(this, n"OnPossessedPawnChanged");

            }
            Log("UScripNeonPlayerMusicSubsystem.Initialize LocalPlayerController=" + LocalPlayerController);
        // }
        // Log("UScripNeonPlayerMusicSubsystem.Initialize LocalPlayer=" + LocalPlayer);
    }

    void ReleasePlayerController()
    {
        APlayerController LocalPlayerController = PlayerController;
        if(IsValid(LocalPlayerController))
        { 
            PlayerController = nullptr;

            LocalPlayerController.OnPossessedPawnChanged.UnbindObject(this);

        }
        Log("UScripNeonPlayerMusicSubsystem.Initialize LocalPlayerController=" + LocalPlayerController);
    }
    
    UFUNCTION(BlueprintOverride)
    void PlayerControllerChanged(APlayerController NewPlayerController)
    {
        if(IsValid(NewPlayerController))
        {
            Log("UScripNeonPlayerMusicSubsystem.Initialize NewPlayerController=" + NewPlayerController);
            ReleasePlayerController();
            RetainPlayerController(NewPlayerController);
            this.PlayerLevelMusic(EScripNeonPlayerMusicSwitchLogic::EventBackground, true);
        }
    }

    // 玩家死了复活，可能pawn会改变，所以要重置一些东西
    UFUNCTION()
    void OnPossessedPawnChanged(APawn OldPawn, APawn NewPawn)
    {
        if(IsValid(OldPawn))
        {
            UNeonAIInteractionTargetComponent LocalComponent = Cast<UNeonAIInteractionTargetComponent>(OldPawn.GetComponentByClass(UNeonAIInteractionTargetComponent.Get()));
            if(IsValid(LocalComponent))
            {
                LocalComponent.OnHatredCountChanged.UnbindObject(this);
            }
        }
        Log("UScripNeonPlayerMusicSubsystem.Initialize OldPawn=" + OldPawn);
        
        if(IsValid(NewPawn))
        {
            UNeonAIInteractionTargetComponent LocalComponent = Cast<UNeonAIInteractionTargetComponent>(NewPawn.GetComponentByClass(UNeonAIInteractionTargetComponent.Get()));
            if(IsValid(LocalComponent))
            {
                LocalComponent.OnHatredCountChanged.AddUFunction(this, n"OnPerceptionStateChanged");
            }
        }
        Log("UScripNeonPlayerMusicSubsystem.Initialize NewPawn=" + NewPawn);

        this.LastDeltaSeconds = 0;
        this.CurrentHatredCount = -1;
    }

    // UFUNCTION()
    // void OnEventTaskSubmitRes(FGameplayTag GameTag, FSubmitTaskServerData MsgData)
    // {
    //     UTaskTableMgr TableMgr = UTaskTableMgr::Get();
    //     if(IsValid(TableMgr))
    //     {
    //         FTaskDesc TaskDesc;
    //         if(TableMgr.GetTaskDescCfgDataByKey(MsgData.TaskId,TaskDesc))
    //         {
    //             if(TaskDesc.TaskType == ETaskTypeEnum::MainLine)
    //             {

    //             }
    //             else if(TaskDesc.TaskType == ETaskTypeEnum::Branch)
    //             {

    //             }
    //             else if(TaskDesc.TaskType == ETaskTypeEnum::Daily)
    //             {

    //             }
    //         }
    //     }
    // }

    UFUNCTION(BlueprintCallable)
    EScripNeonPlayerMusicSwitchLogic GetSwitchLogic()
    {
        return this.SwitchLogic;
    }

    //tick manager
    UFUNCTION()
    void OnTimerTick()
    {
        APlayerController LocalPlayerController = PlayerController.Get();
        if(IsValid(LocalPlayerController))
        {
            APawn LocalPawn = LocalPlayerController.GetControlledPawn();
            if(IsValid(LocalPawn))
            {
                bool bReslut = DoPlayerMoveOutSafeRange();
                bReslut = CheckPerceptionStateChanged(LocalPawn) || bReslut;
                // 玩家脱离战斗,音乐状态发生转化
                if(!bReslut && this.SwitchLogic == EScripNeonPlayerMusicSwitchLogic::EventBranchFight)
                {
                    //CheckSwitchToEventIdleTime();
                    // wwise根据仇恨信息自动处理,不需要通知
                    this.SwitchLogic = EScripNeonPlayerMusicSwitchLogic::EventBackground;
                }
            }
        }
    }

    void UpdateSwitchToFightLevelTime(EScripNeonPlayerMusicSwitchLogic LocalSwitchLogic, bool bForcePostEvent = false)
    {
        UWorld LocalWorld = GetWorld();
        if(IsValid(LocalWorld))
        {
            //刷新一下时间，这个是回idle的时间，刷新重新计算x秒后回idle
            this.LastDeltaSeconds = LocalWorld.GetTimeSeconds();
        }
        Verbose("UScripNeonPlayerMusicSubsystem.UpdateSwitchToFightLevelTime LastDeltaSeconds=" + this.LastDeltaSeconds);

        // 正在处理主线任务则不触发野怪音乐
        if ((LocalSwitchLogic == EScripNeonPlayerMusicSwitchLogic::EventBranchFight) && (this.SwitchLogic > EScripNeonPlayerMusicSwitchLogic::EventIdle))
        {
            return;
        }
        PlayerLevelMusic(LocalSwitchLogic, false);
    }

    // 判断是不是能进入非战斗状态时间
    bool CheckSwitchToEventIdleTime()
    {
        if(bCannotChangeEventIdle)
        {
            return false;
        }
        UWorld LocalWorld = GetWorld();
        if(IsValid(LocalWorld))
        {
            UScriptNeonPlayerMusicSettings LocalSettings = UScriptNeonPlayerMusicSettings.GetDefaultObject();

            float LocalTestTime = LocalWorld.GetTimeSeconds() - this.LastDeltaSeconds;
            if(LocalTestTime > LocalSettings.TimeToEventIdle)
            {
                PlayerLevelMusic(EScripNeonPlayerMusicSwitchLogic::EventIdle);
                return true;
            }
            VeryVerbose("UScripNeonPlayerMusicSubsystem.UpdateSwitchToFightLevelTime LastDeltaSeconds=" + this.LastDeltaSeconds + 
                " LocalTestTime=" + LocalTestTime + 
                " GetDeltaSeconds=" + LocalWorld.GetTimeSeconds()
            );
        }
        return false;
    }

    // - 角色身上有5名敌人以上怪物的最高仇恨值（数值可调试） 每次改变仇恨值都判断是不是符合播放音乐
    bool CheckPerceptionStateChanged(AActor OwningActor)
    {
        UNeonAIInteractionTargetComponent LocalComponent = Cast<UNeonAIInteractionTargetComponent>(OwningActor.GetComponentByClass(UNeonAIInteractionTargetComponent.Get()));
        if(IsValid(LocalComponent))
        {
            int LocalHatredCount = LocalComponent.GetHatredCount();
            return DoPerceptionStateChanged(OwningActor, LocalHatredCount);
        }
        return false;
    }

    UFUNCTION()
    void OnPerceptionStateChanged(AActor OwningActor, uint HatredCount)
    {
        DoPerceptionStateChanged(OwningActor, int(HatredCount));
    }

    bool DoPerceptionStateChanged(AActor OwningActor, int HatredCount)
    { 
        UScriptNeonPlayerMusicSettings LocalSettings = UScriptNeonPlayerMusicSettings.GetDefaultObject();
        if(!IsValid(LocalSettings))
        {
            Log("UScripNeonPlayerMusicSubsystem.OnPerceptionStateChanged UScriptNeonPlayerMusicSettings is Null Pointer!");
            return false;
        }

        // 仇恨值发生变化
        if (this.CurrentHatredCount != HatredCount)
        {
            VeryVerbose("UScripNeonPlayerMusicSubsystem.CheckPerceptionStateChanged LocalHatredCount=" + HatredCount);
            this.SetRTPCValue(LocalSettings.AkRtpcHateValue, HatredCount, 0, nullptr);
            this.CurrentHatredCount = HatredCount;
        }
        // if(LocalHatredCount >= LocalSettings.IdentifiedTargetCount) //&& LocalHateValue >= LocalSettings.HateValue
        // {
        //     UpdateSwitchToFightLevelTime(EScripNeonPlayerMusicSwitchLogic::EventBranchFight);
        //     return true;
        // }
        return HatredCount > LocalSettings.IdentifiedTargetCount;
    }

    // - 角色移动至出怪点附近30m内（数值可调试）判断玩家是不是进入刷怪点附近了
    UFUNCTION(BlueprintCallable)
    bool DoPlayerMoveOutSafeRange()
    {  
        UScriptNeonPlayerMusicSettings LocalSettings = UScriptNeonPlayerMusicSettings.GetDefaultObject();
        if(!IsValid(LocalSettings))
        {
            Log("UScripNeonPlayerMusicSubsystem.OnPlayerMoveOutSafeRange UScriptNeonPlayerMusicSettings is Null Pointer!");
            return false;
        }
        
        APlayerController LocalPlayerController = PlayerController.Get();
        APawn LocalPawn = nullptr; //当前玩家，其它玩家忽略
        if(IsValid(LocalPlayerController))
        { 
            LocalPawn = LocalPlayerController.GetControlledPawn();
            if(!IsValid(LocalPawn))
            {
                Log("UScripNeonPlayerMusicSubsystem.OnPlayerMoveOutSafeRange LocalPawn is Null Pointer!");
                return false;
            }
        }
        else
        {
            Log("UScripNeonPlayerMusicSubsystem.OnPlayerMoveOutSafeRange LocalPlayerController is Null Pointer!");
        }

        bool bHasSpawnable = false;

        TArray<AActor> OutActors;
        Gameplay::GetAllActorsWithInterface(UNeonAISpawnableInterface.Get(), OutActors);
        for(AActor LocalSpawnable : OutActors)
        {
            ANeonAISpawnPoint LocalSpawnPoint = Cast<ANeonAISpawnPoint>(LocalSpawnable);
            if (LocalSpawnPoint != nullptr)
            {
                bHasSpawnable = OnPlayerMoveOutWith(LocalPawn, LocalSpawnPoint);
            }
            else
            {
                ANeonAISpawnArea LocalSpawnArea = Cast<ANeonAISpawnArea>(LocalSpawnable);
                if (LocalSpawnArea != nullptr)
                {
                    bHasSpawnable = OnPlayerMoveOutWith(LocalPawn, LocalSpawnArea);
                }
                else
                { 
                    ANeonAISpawnTroop LocalSpawnTroop = Cast<ANeonAISpawnTroop>(LocalSpawnable);
                    if (LocalSpawnTroop != nullptr)
                    {
                        bHasSpawnable = OnPlayerMoveOutWith(LocalPawn, LocalSpawnTroop);
                    }
                }
            }

            if(bHasSpawnable)
            {
                bool bForcePostEvent = false;
                UWorld LocalWorld = GetWorld();
                if(IsValid(LocalWorld))
                {
                    float LocalTestTime = LocalWorld.GetTimeSeconds() - this.LastCheckSpawnableTime;
                    if(LocalTestTime > LocalSettings.SpawnableDistanceWithPlayerIntervalTime)
                    {
                        bForcePostEvent = true;
                        this.LastCheckSpawnableTime = LocalWorld.GetTimeSeconds();
                    }
                }
                UpdateSwitchToFightLevelTime(EScripNeonPlayerMusicSwitchLogic::EventBranchFight, bForcePostEvent);
                break;
            }
        }

        return bHasSpawnable;
    }

    bool IsSpawnableIsKeepFeeding(AActor LocalSpawnable)
    {
        if(!IsValid(LocalSpawnable))
        {
            return false;
        }
        //只有冒烟的刷怪点才会出现这个组件，而且客户端可以判断是不是还可以冒烟状态，有同步，但是非冒烟版本的不支持
        UNeonAISpawnFeedComponent LocalFeedComponent = Cast<UNeonAISpawnFeedComponent>(LocalSpawnable.GetComponentByClass(UNeonAISpawnFeedComponent.Get()));
        return (IsValid(LocalFeedComponent)  && LocalFeedComponent.bIsKeepFeeding);
        //return IsValid(LocalFeedComponent);
    }

    //判断刷怪点离有多远，目前版本只判断中心点
    bool OnPlayerMoveOutWith(APawn LocalPawn, ANeonAISpawnPoint LocalSpawnPoint)
    {
        if(!IsSpawnableIsKeepFeeding(LocalSpawnPoint))
        {
            return false;
        }
        
        UScriptNeonPlayerMusicSettings LocalSettings = UScriptNeonPlayerMusicSettings.GetDefaultObject();

        FVector LocalStartPos = LocalPawn.GetActorLocation();
        FVector LocalEndPos = LocalSpawnPoint.GetActorLocation();

        FVector LocalDistanceVector = LocalStartPos - LocalEndPos;
        float LocalDistance = LocalDistanceVector.SizeSquared();
        
        if(LocalDistance <= (LocalSettings.SpawnableDistanceWithPlayer * LocalSettings.SpawnableDistanceWithPlayer))
        {
            return true;
        }
        return false;
    }
    
    //判断刷怪区离有多远，目前版本只判断中心点
    bool OnPlayerMoveOutWith(APawn LocalPawn, ANeonAISpawnArea LocalSpawnArea)
    {
        if(!IsSpawnableIsKeepFeeding(LocalSpawnArea))
        {
            return false;
        }

        UScriptNeonPlayerMusicSettings LocalSettings = UScriptNeonPlayerMusicSettings.GetDefaultObject();

        FVector LocalStartPos = LocalPawn.GetActorLocation();
        FVector LocalEndPos = LocalSpawnArea.GetActorLocation();

        FVector LocalDistanceVector = LocalStartPos - LocalEndPos;
        float LocalDistance = LocalDistanceVector.SizeSquared();
        
        if(LocalDistance <= (LocalSettings.SpawnableDistanceWithPlayer * LocalSettings.SpawnableDistanceWithPlayer))
        {
            return true;
        }
        return false;
    }
    
    //判断刷怪线离有多远，目前版本只判断中心点
    bool OnPlayerMoveOutWith(APawn LocalPawn, ANeonAISpawnTroop LocalSpawnTroop)
    {
        if(!IsSpawnableIsKeepFeeding(LocalSpawnTroop))
        {
            return false;
        }
        
        UScriptNeonPlayerMusicSettings LocalSettings = UScriptNeonPlayerMusicSettings.GetDefaultObject();
        
        FVector LocalStartPos = LocalPawn.GetActorLocation();
        FVector LocalEndPos = LocalSpawnTroop.GetActorLocation();

        FVector LocalDistanceVector = LocalStartPos - LocalEndPos;
        float LocalDistance = LocalDistanceVector.SizeSquared();
        
        if(LocalDistance <= (LocalSettings.SpawnableDistanceWithPlayer * LocalSettings.SpawnableDistanceWithPlayer))
        {
            return true;
        }
        return false;
    }

    // - 角色开启常规/支线任务台触发常规战斗状态
    UFUNCTION(BlueprintCallable)
    void DoStartMainMission()
    {
        UpdateSwitchToFightLevelTime(EScripNeonPlayerMusicSwitchLogic::EventMainFight);
        VeryVerbose("UScripNeonPlayerMusicSubsystem.DoStartMainMission");
    }
    
    // - 角色开启常规/支线任务台触发常规战斗状态
    UFUNCTION(BlueprintCallable)
    void DoStopMainMission()
    {
        UpdateSwitchToFightLevelTime(EScripNeonPlayerMusicSwitchLogic::EventIdle);
        VeryVerbose("UScripNeonPlayerMusicSubsystem.DoStopMainMission");
    }

    
    // - 角色开启常规/支线任务台触发常规战斗状态
    UFUNCTION(BlueprintCallable)
    void DoStartBranchMission()
    {
        //UpdateSwitchToFightLevelTime(EScripNeonPlayerMusicSwitchLogic::EventBranchFight);
        VeryVerbose("UScripNeonPlayerMusicSubsystem.DoStartBranchMission");
    }
    
    // - 角色开启常规/支线任务台触发常规战斗状态
    UFUNCTION(BlueprintCallable)
    void DoStopBranchMission()
    {
        //UpdateSwitchToFightLevelTime(EScripNeonPlayerMusicSwitchLogic::EventIdle);
        VeryVerbose("UScripNeonPlayerMusicSubsystem.DoStopBranchMission");
    }
    
    //开启撤离交互后则触发强战斗状态，变为强战斗音乐（high level）
    UFUNCTION(BlueprintCallable)
    void DoStartLevel()
    {
        //UpdateSwitchToFightLevelTime(EScripNeonPlayerMusicSwitchLogic::EventBackground);
        bCannotChangeEventIdle = false;
        VeryVerbose("UScripNeonPlayerMusicSubsystem.DoStartLevel");
    }

    //开启撤离交互后则触发强战斗状态，变为强战斗音乐（high level）
    UFUNCTION(BlueprintCallable)
    void DoCompletedLevel()
    {
        UpdateSwitchToFightLevelTime(EScripNeonPlayerMusicSwitchLogic::EventIntenseFight);
        bCannotChangeEventIdle = true;
        VeryVerbose("UScripNeonPlayerMusicSubsystem.DoCompletedLevel");
    }


    /*
    * 通用播放高中低的歌
    */
    void PlayerLevelMusic(EScripNeonPlayerMusicSwitchLogic LocalSwitchLogic, bool bForcePostEvent = false)
    {
        bool bIsChangeSwitch = this.SwitchLogic != LocalSwitchLogic;
        this.SwitchLogic = LocalSwitchLogic;

        if(bIsChangeSwitch || bForcePostEvent)
        {
            UAkAudioEvent LocalAkAudioEvent = nullptr;
            UScriptNeonPlayerMusicSettings LocalSettings = UScriptNeonPlayerMusicSettings.GetDefaultObject();
            if(!IsValid(LocalSettings))
            {
                Verbose("UScripNeonPlayerMusicSubsystem.PlayerLevelMusic UScriptNeonPlayerMusicSettings is Null Pointer!");
                return;
            }
            
            Verbose("UScripNeonPlayerMusicSubsystem.PlayerLevelMusic LocalSwitchLogic=" + LocalSwitchLogic + " bIsChangeSwitch=" + bIsChangeSwitch + " bForcePostEvent=" + bForcePostEvent);
            switch(LocalSwitchLogic)
            {
                case EScripNeonPlayerMusicSwitchLogic::EventBackground:
                {
                    //this.PostEvent(LocalSettings.AkAudioEventBackground);
                    break;
                }
                case EScripNeonPlayerMusicSwitchLogic::EventIdle:
                {
                    this.PostEvent(LocalSettings.AkAudioEventIdle);
                    break;
                }
                case EScripNeonPlayerMusicSwitchLogic::EventBranchFight:
                {
                    this.PostEvent(LocalSettings.AkAudioEventBranchFight);
                    break;
                }
                case EScripNeonPlayerMusicSwitchLogic::EventMainFight:
                {
                    this.PostEvent(LocalSettings.AkAudioEventMainFight);
                    break;
                }
                case EScripNeonPlayerMusicSwitchLogic::EventIntenseFight:
                {
                    this.PostEvent(LocalSettings.AkAudioEventIntenseFight);
                    break;
                }
                default:
                {
                    Log("UScripNeonPlayerMusicSubsystem.PlayerLevelMusic Error! LocalSwitchLogic=" + LocalSwitchLogic);
                    break;
                }
            }
        }
    }
    
}
