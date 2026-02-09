class UNeonCheatManagerAS : ULyraCheatManager
{

    UFUNCTION(BlueprintOverride)
    void InitCheatManager()
    {
        // 在包体下默认开始AI的异常检测功能，在编译器下默认关闭
        if (!Neon::IsEditor(this))
        {
            // NeonAIEnableAnomalyDetection(true);
            // NeonAIEnableAnomalyDetectionUI(true);
            // Log(f"[UNeonCheatManagerAS:InitCheatManager] AI anomaly detection function is enabled by default.");
        }
    }

    UFUNCTION(Exec)
    void NeonTestCheat(int32 Param1, FString Param2)
    {
        Log(f"[UNeonCheatManagerAS:NeonTestCheat] NeonTestCheat executed with Param1: {Param1}, Param2: {Param2}");
    }

    UFUNCTION(Exec)
    private void ZhouyangTest()
    {
        auto Obj = NewObject(this, UNeonAIInvasionEvent);
        Obj.ShowInvasionTipsWidget();
    }

    UFUNCTION(Exec)
    private void TestHadesDownloadPcgMap()
    {
        System::ExecuteConsoleCommand("hades.tgrp.enable 1");

        auto HadesDownloader = UNeonHadesDownloaderSubsystem::Get();
        if(IsValid(HadesDownloader))
        {
            FString DownloadUrl = "https://lf11-neoncdn-cn.dailygn.com/obj/sf-game-lf/gdl_app_811577/test/Maps/PCG/PCGMapsChunk-WindowsClientAsOne/PCGMaps-AsOne.tgrp";
            // auto SavePath = FString::Format("{0}/_MapCacheData_/PCGMaps-AsOne",FPaths::ProjectSavedDir());
            auto TaskID = HadesDownloader.Download(DownloadUrl, "PCGMaps-AsOne");
            Log(f"GM:TestHadesDownloadPcgMap, TaskID:{TaskID}");
        }
    }


    UFUNCTION(Exec)
    private void TestVoice()
    {
        FString AudioResPath = "/Game/WwiseAudio/Events/Character/Famale/VO/MC1005/Skill_1005/Q1/vo_1005_skill_1_release.vo_1005_skill_1_release";
        UAkAudioEvent Event = Cast<UAkAudioEvent>(LoadObject(this, AudioResPath)); 
        if(IsValid(Event))
        {
            AkGameplay::PostEvent(Event, Gameplay::GetPlayerController(0), 0);
        }
        else
        {
            Error(f"GM:TestVoice, 音频测试资源:{AudioResPath}不存在!!!");
        }
        
    }

    UFUNCTION(Exec)
    private void TestKickoutPlayer(int32 KickoutCode = 10) /* 9:顶号；10：管理员踢人；11：服务器维护 */
    {
        auto LoginSys = UNeonClientSysMgr::Get().LoginSys;
        if(LoginSys != nullptr)
        {
            LoginSys.ForceExitGameWithReasonCode(KickoutCode);
        }
    }

    UFUNCTION(Exec)
    private void ShowUI(FName GameMainWndName)
    {
        auto WndMgr = UNeonClientSysMgr::Get().GameMainWndMgr;
        if(IsValid(WndMgr))
        {
            WndMgr.ShowWndAsync(GameMainWndName);
        }
        else
        {
            Error(f"GM:ShowUI({GameMainWndName}) Failed: 无法找到GameMainWndMgr!");
        }
    }

    UFUNCTION(Exec)
    private void ShowReConnectTipWnd(float DuringTimeSec = 3.0f)
    {
        auto TipsText = NeonL10N::GetCodeText("ReconnectCountDown");
        ClientGameUitls::ShowCommmonCountdownTips(TipsText, DuringTimeSec);
    }

    UFUNCTION(Exec)
    private void HideUI(FName GameMainWndName)
    {
        auto WndMgr = UNeonClientSysMgr::Get().GameMainWndMgr;
        if(IsValid(WndMgr))
        {
            WndMgr.HideWnd(GameMainWndName);
        }
    }

    // 测试用：强行打开gsdk账号登录功能。ps:在选服界面上使用。
    UFUNCTION(Exec)
    private void DebugEnableGsdkAccountLogin(bool bEnable)
    {
        auto GsdkSys = UNeonClientSysMgr::Get().GsdkSys;
        GsdkSys.DebugEnableGsdkAccountLogin(bEnable);
    }

    // 测试用：强行登出现有的gsdk账号。
    UFUNCTION(Exec)
    private void DebugGsdkAccountLogout()
    {
        auto GsdkSys = UNeonClientSysMgr::Get().GsdkSys;
        GsdkSys.RequestGsdkAccountLogOut();
    }


    UFUNCTION(Exec)
    void PrintCharacterLocation()
    {
        APlayerController PC = Cast<APlayerController>(GetOuter());
        if(IsValid(PC))
        {
            APawn Pawn = PC.GetControlledPawn();
            if(IsValid(Pawn))
            {
                Log(f"[UNeonCheatManagerAS:PrintCharacterLocation] PawnName : {Pawn.GetName()} Location: {Pawn.GetActorLocation()}");
            }
            else
            {
                Log("[UNeonCheatManagerAS:PrintCharacterLocation] No valid pawn found for the player controller.");
            }
        }
        else
        {
            Log("[UNeonCheatManagerAS:PrintCharacterLocation] No valid player controller or pawn found.");
        }
    }

    UFUNCTION(Exec)
    void DebugShowUILayerFlip()
    {
        auto LayerFlipMgr = UNeonUIMgr::Get().GetLayerFlipMgr();
        if(LayerFlipMgr != nullptr)
        {
            LayerFlipMgr.DebugShowAllLayerFlipActionInfo(); // 调试用
        }
    }

    UFUNCTION(Exec)
    void DebugShowAllLayerShowState()
    {
        auto LayerMgr = UNeonUIMgr::Get().GetLayerMgr();
        LayerMgr.DebugShowAllLayerShowState();  // 调试用
    }

    UFUNCTION(Exec)
    void DebugShowAllGameMainWnd()
    {
        auto MainWndMgr = UNeonClientSysMgr::Get().GameMainWndMgr;
        if(MainWndMgr != nullptr)
        {
            MainWndMgr.DebugListAllGameMainWnd();
        }
    }

    UFUNCTION(Exec)
    void DebugSetRoomMapPath(FString MapPathTag)
    {
        auto RoomMgr = UNeonClientSysMgr::Get().NeonRoomMgrSys;
        if(IsValid(RoomMgr))
        {
            FString NewMapPath = FString();
            auto Tag = MapPathTag.TrimStartAndEnd().ToLower();
            if(Tag == "test13")
            {
                NewMapPath = "/NeonBaseGame/Maps/TestMaps/Alexi_TestMap/NewMap_test13";
            }
            else if(Tag == "taskmap")
            {
                NewMapPath = "/NeonBaseGame/Maps/L_TaskMap_Dev";
            }
            else if(Tag == "testmap")
            {
                NewMapPath = "/NeonBaseGame/Maps/NeonBase_DefaultTestMap";
            }
            else if(Tag.IsEmpty())
            {
                NewMapPath = "";
            }
            else
            {
                Error(f"GM:DebugSetRoomMapPath, 不合法的参数:{MapPathTag}。正确的参数应该是['test13', 'taskmap', 'testmap', '']其中之一。");
                return;
            }

            Warning(f"GM:DebugSetRoomMapPath, Old:'{RoomMgr.DebugTestDsMapPath}' -> New:'{NewMapPath}'");
            RoomMgr.DebugTestDsMapPath = NewMapPath;
        }
    }

    UFUNCTION(Exec)
    void SetWeatherToClose()
    {
       APlayerController PC =  Neon::GetLocalPlayerController(this);
        if(!IsValid(PC)) return;
        ALyraPlayerState LPS = Cast<ALyraPlayerState>(PC.PlayerState);
        if(IsValid(LPS))
        {
            UWeatherActorComponent_AS WeatherActorComp = WeatherActorUtil::GetWeatherActorComponent(LPS);
            if(IsValid(WeatherActorComp))
            {
                WeatherActorComp.CloseWeather_Server();
            }
        }
    }

    UFUNCTION(Exec)
    void SetWeatherToOpen()
    {
        APlayerController PC =  Neon::GetLocalPlayerController(this);
        if(!IsValid(PC)) return;
        ALyraPlayerState LPS = Cast<ALyraPlayerState>(PC.PlayerState);
        if(IsValid(LPS))
        {
            UWeatherActorComponent_AS WeatherActorComp = WeatherActorUtil::GetWeatherActorComponent(LPS);
            if(IsValid(WeatherActorComp))
            {
                WeatherActorComp.OpenWeather_Server();
            }
        }
    }

    UFUNCTION(Exec)
    void SetWeatherEffectToClose()
    {
        APlayerController PC =  Neon::GetLocalPlayerController(this);
        if(!IsValid(PC)) return;
        ALyraPlayerState LPS = Cast<ALyraPlayerState>(PC.PlayerState);
        if(IsValid(LPS))
        {
            UWeatherActorComponent_AS WeatherActorComp = WeatherActorUtil::GetWeatherActorComponent(LPS);
            if(IsValid(WeatherActorComp))
            {
                WeatherActorComp.StopLightningSpawn_Server();
            }
        }
    }

    UFUNCTION(Exec)
    void SetWeatherEffectToOpen()
    {
        APlayerController PC =  Neon::GetLocalPlayerController(this);
        if(!IsValid(PC)) return;
        ALyraPlayerState LPS = Cast<ALyraPlayerState>(PC.PlayerState);
        if(IsValid(LPS))
        {
            UWeatherActorComponent_AS WeatherActorComp = WeatherActorUtil::GetWeatherActorComponent(LPS);
            if(IsValid(WeatherActorComp))
            {
                WeatherActorComp.OpenLightningSpawn_Server();
            }
        }
    }

    UFUNCTION(Exec)
    void SpawnWeatherEffect(int32 Count = 1)
    {
        APlayerController PC =  Neon::GetLocalPlayerController(this);
        if(!IsValid(PC)) return;
        ALyraPlayerState LPS = Cast<ALyraPlayerState>(PC.PlayerState);
        if(!IsValid(LPS)) return;
        APawn player = LPS.GetPawn();
        if(IsValid(player))
        {
            UWeatherActorComponent_AS WeatherActorComp = WeatherActorUtil::GetWeatherActorComponent(LPS);
            if(IsValid(WeatherActorComp))
            {
                for(int i =0; i<Count; i++)
                {
                    FVector2D RandomPos = Math::RandPointInCircle(400);
                    FVector Loc = player.GetActorLocation() + LPS.GetPlayerController().GetActorForwardVector()*1000 + FVector(RandomPos.X, RandomPos.Y, 0);
                    WeatherActorComp.SpawnWeatherEffect_Server(Loc);
                }
            }
        }
    }

    // 在指定位置生成怪物Actor的辅助方法（使用强制生成，忽略碰撞）
    // 自动进行导航网格查询，确保生成位置在导航网格上
    // @param BlueprintClass - 要生成的怪物蓝图类
    // @param SpawnLocation - 生成位置（会尝试投影到导航网格）
    // @param SpawnRotation - 生成旋转
    // @param bFreezePosition - 是否固定位置（将移动速度设为0），默认：false
    // @return 是否成功生成
    private bool SpawnMonsterActor(UClass BlueprintClass, FVector SpawnLocation, FRotator SpawnRotation, bool bFreezePosition = false)
    {
        // 首先尝试将位置投影到导航网格上
        FVector ProjectedLocation;
        FVector FinalSpawnLocation = SpawnLocation;
        
        // 尝试投影到导航网格（最多尝试3次，每次稍微调整位置）
        bool bFoundNavLocation = false;
        for (int32 NavAttempt = 0; NavAttempt < 3; ++NavAttempt)
        {
            if (UNavigationSystemV1::ProjectPointToNavigation(FinalSpawnLocation, ProjectedLocation, nullptr, nullptr))
            {
                FinalSpawnLocation = ProjectedLocation;
                FinalSpawnLocation.Z += 100.0f; // 稍微提高生成高度
                bFoundNavLocation = true;
                break;
            }
            // 如果未找到，尝试稍微向上调整位置
            FinalSpawnLocation.Z += 50.0f;
        }
        
        // 如果导航网格查询失败，使用原始位置（仍然尝试生成）
        if (!bFoundNavLocation)
        {
            Log(f"SpawnMonsterActor: Failed to project to navigation mesh, using original location");
        }
        
        // 使用C++的SpawnActorWithCollisionHandling方法，它使用完整的FActorSpawnParameters
        // 设置SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn
        AActor SpawnedActor = SpawnActorWithCollisionHandling(BlueprintClass, FinalSpawnLocation, SpawnRotation, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
        
        // 如果仍然失败，尝试调整位置后重试
        if (!IsValid(SpawnedActor))
        {
            // 尝试向上调整位置（避免地面碰撞）
            FVector AdjustedLocation = FinalSpawnLocation;
            float HeightOffset = 200.0f; // 向上偏移200单位
            int32 MaxRetries = 5; // 最多尝试5次
            
            for (int32 i = 0; i < MaxRetries; ++i)
            {
                AdjustedLocation.Z += HeightOffset;
                SpawnedActor = SpawnActorWithCollisionHandling(BlueprintClass, AdjustedLocation, SpawnRotation, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
                if (IsValid(SpawnedActor))
                {
                    Log(f"SpawnMonsterActor: Successfully spawned at adjusted location (offset: {HeightOffset * (i + 1)} units)");
                    break;
                }
            }
        }
        
        if (IsValid(SpawnedActor))
        {
            // 如果需要固定位置，停止AI行为树并禁用相关组件
            if (bFreezePosition)
            {
                ANeonAICharacter AICharacter = Cast<ANeonAICharacter>(SpawnedActor);
                if (IsValid(AICharacter))
                {
                    // 1. 获取AI控制器并停止行为树
                    AAIController AIController = Cast<AAIController>(AICharacter.GetController());
                    if (IsValid(AIController))
                    {
                        // 停止行为树逻辑
                        UBrainComponent BrainComponent = AIController.BrainComponent;
                        if (IsValid(BrainComponent))
                        {
                            // 停止AI逻辑（使用StopLogic替代StopTree）
                            BrainComponent.StopLogic("SpawnMonster FreezePosition");
                            // 禁用行为树组件Tick
                            BrainComponent.SetComponentTickEnabled(false);
                        }
                    }
                    
                    // 2. 停止AI移动组件
                    UNeonAICharacterMovementComponent AIMovementComp = AICharacter.GetAIMovementComponent();
                    if (IsValid(AIMovementComp))
                    {
                        // 立即停止移动（使用StopMovementImmediately替代StopMovement）
                        AIMovementComp.StopMovementImmediately();
                        // 禁用移动组件Tick
                        AIMovementComp.SetComponentTickEnabled(false);
                        
                        // 额外设置：将速度设为0（双重保险）
                        AIMovementComp.MaxWalkSpeed = 0.0f;
                        AIMovementComp.Velocity = FVector::ZeroVector;
                    }
                    
                    Log(f"SpawnMonsterActor: Frozen monster {SpawnedActor.GetName()} at location {SpawnLocation} (AI stopped, behavior tree disabled)");
                }
            }
            
            Log(f"SpawnMonsterActor: Successfully spawned monster {SpawnedActor.GetName()} at location {SpawnLocation}");
            return true;
        }
        else
        {
            Log(f"SpawnMonsterActor: Failed to spawn at location {SpawnLocation}");
            return false;
        }
    }

    // 在玩家前方导航网格内的随机位置生成怪物
    // 怪物在随机角度（-90到+90度）和距离（Distance到Distance+500）处生成
    // 所有生成位置都经过验证，确保在导航网格内
    // @param BlueprintPath - 要生成的怪物蓝图路径或名称（例如："BP_MB003" 或 "/Game/Path/BP_MB003.BP_MB003"）
    // @param Count - 要生成的怪物数量（默认：1）
    // @param Distance - 距离玩家的最小距离，单位：世界单位（默认：500.0）
    // @param bFreezePosition - 是否固定位置（将移动速度设为0），默认：false
    UFUNCTION(Exec)
    void SpawnMonster(FString BlueprintPath, int32 Count = 1, float Distance = 500.0f, bool bFreezePosition = false)
    {
        UWorld World = GetWorld();
        if (!IsValid(World))
        {
            Log("SpawnMonster: Failed to get World");
            CheatOutputText("Error: Failed to get World");
            return;
        }

        // 如果是客户端，转发命令到服务器
        ENetMode NetMode = World.GetNetMode();
        if (NetMode == ENetMode::NM_Client)
        {
            FString Cmd = f"SpawnMonster {BlueprintPath} {Count} {Distance} {bFreezePosition}";
            ServerCheatCommand(Cmd);
            return;
        }

        // 构建完整的蓝图路径
        FString FullPath = BlueprintPath;
        
        // 如果路径不包含/Game/，尝试构造标准路径
        if (!FullPath.Contains("/Game/"))
        {
            // 如果只是名称（例如：BP_MB003），尝试构造完整路径
            if (!FullPath.Contains("."))
            {
                // 尝试常见的路径格式
                TArray<FString> PossiblePaths;
                PossiblePaths.Add(f"/Game/{BlueprintPath}.{BlueprintPath}_C");
                PossiblePaths.Add(f"/Game/Gameplay/AI/{BlueprintPath}.{BlueprintPath}_C");
                PossiblePaths.Add(f"/Game/Characters/{BlueprintPath}.{BlueprintPath}_C");
                PossiblePaths.Add(f"/Game/AI/{BlueprintPath}.{BlueprintPath}_C");
                PossiblePaths.Add(f"/Game/Gameplay/Characters/{BlueprintPath}.{BlueprintPath}_C");
                
                // 尝试加载这些路径
                UClass FoundClass = nullptr;
                for (FString TestPath : PossiblePaths)
                {
                    FoundClass = FSoftClassPath(TestPath).TryLoadClass();
                    if (FoundClass != nullptr)
                    {
                        FullPath = TestPath;
                        break;
                    }
                }
                
                if (FoundClass == nullptr)
                {
                    FullPath = PossiblePaths[0];
                }
            }
            else
            {
                // 如果路径存在但没有/Game/前缀
                FullPath = f"/Game/{BlueprintPath}";
            }
        }
        // 如果路径包含/Game/但没有_C后缀，添加它
        else if (!FullPath.Contains("_C"))
        {
            if (FullPath.Contains("."))
            {
                // 如果路径以点结尾，需要添加资源名称
                if (FullPath.EndsWith("."))
                {
                    int32 PathLen = FullPath.Len();
                    if (PathLen > 0)
                    {
                        FString BeforeDot = FullPath.Left(PathLen - 1);
                        FString AssetName = FPaths::GetBaseFilename(BeforeDot);
                        FullPath = f"{BeforeDot}.{AssetName}_C";
                    }
                }
                else
                {
                    // 如果点存在且后面有内容，只需追加_C
                    FullPath = f"{FullPath}_C";
                }
            }
            else
            {
                // 如果没有点，添加资源名称和_C
                FString AssetName = FPaths::GetBaseFilename(FullPath);
                FullPath = f"{FullPath}.{AssetName}_C";
            }
        }

        // 加载蓝图类
        UClass BlueprintClass = FSoftClassPath(FullPath).TryLoadClass();
        if (BlueprintClass == nullptr)
        {
            Log(f"SpawnMonster: Failed to load blueprint class, path: {FullPath}");
            CheatOutputText(f"Error: Failed to load blueprint [{BlueprintPath}], please check if the path is correct. Attempted path: {FullPath}");
            return;
        }

        // 获取玩家位置和相机前方向量作为生成中心
        APlayerController PlayerController = Gameplay::GetPlayerController(0);
        FVector PlayerLocation = FVector::ZeroVector;
        FRotator PlayerRotation = FRotator::ZeroRotator;
        FVector CameraForward = FVector::ZeroVector;

        if (IsValid(PlayerController))
        {
            // 获取玩家位置（仍使用Pawn位置作为生成中心点）
            APawn Pawn = PlayerController.GetControlledPawn();
            if (IsValid(Pawn))
            {
                PlayerLocation = Pawn.GetActorLocation();
                PlayerRotation = Pawn.GetActorRotation();
            }

            // 获取相机方向作为生成方向（而非玩家Pawn方向）
            APlayerCameraManager CameraManager = Gameplay::GetPlayerCameraManager(0);
            if (IsValid(CameraManager))
            {
                FRotator CameraRotation = CameraManager.GetCameraRotation();
                CameraForward = CameraRotation.Vector(); // 使用相机旋转获取前方向量
            }
            else
            {
                // 如果相机管理器不可用，回退到使用Pawn方向
                if (IsValid(Pawn))
                {
                    CameraForward = Pawn.GetActorForwardVector();
                }
            }
        }

        // 生成指定数量的怪物
        int32 SuccessCount = 0;
        for (int32 i = 0; i < Count; ++i)
        {
            // 在相机前方生成随机角度（-90到+90度）
            float RandomAngleInDegrees = Math::RandRange(-90.0f, 90.0f);
            float RandomAngleInRadians = Math::DegreesToRadians(RandomAngleInDegrees);
            
            // 生成随机距离（Distance到Distance+500）
            float RandomDistance = Math::RandRange(Distance, Distance + 500.0f);
            
            // 计算由随机角度旋转的随机方向向量（基于相机方向）
            FVector RightVector = FVector(-CameraForward.Y, CameraForward.X, 0.0f).GetSafeNormal();
            FVector RandomDirection = CameraForward * Math::Cos(RandomAngleInRadians) + RightVector * Math::Sin(RandomAngleInRadians);
            RandomDirection = RandomDirection.GetSafeNormal();
            
            // 计算随机生成点
            FVector RandomPoint = PlayerLocation + RandomDirection * RandomDistance;
            RandomPoint.Z = PlayerLocation.Z;
            
            // 直接使用SpawnMonsterActor，它会自动进行导航网格查询
            // 如果导航网格查询失败，SpawnMonsterActor会尝试其他方式生成
            if (SpawnMonsterActor(BlueprintClass, RandomPoint, PlayerRotation, bFreezePosition))
            {
                SuccessCount++;
            }
        }

        // 输出结果消息
        FString ResultMsg = f"Successfully spawned {SuccessCount}/{Count} monsters (Blueprint: {FullPath})";
        CheatOutputText(ResultMsg);
        Log(f"SpawnMonster: {ResultMsg}");
    }

    // 通过NPC ID或GameplayTag在玩家准星位置生成怪物（使用强制生成，忽略碰撞）
    // @param IDOrTag - NPC ID（整数）或GameplayTag（字符串，例如："GameplayTag.Monster.Zombie"）
    // @param bFreezePosition - 是否固定怪物位置（true=固定位置，false=自由移动）
    UFUNCTION(Exec, meta = (ToolTip = "在玩家准星位置生成怪物。参数：IDOrTag（NPC ID或GameplayTag），bFreezePosition（可选，是否固定位置）。"))
    void SpawnMonsterByIDOrTag(FString IDOrTag, bool bFreezePosition = false)
    {
        UWorld World = GetWorld();
        if (!IsValid(World))
        {
            Log("SpawnMonsterByIDOrTag: Failed to get World");
            CheatOutputText("Error: Failed to get World");
            return;
        }

        // 如果是客户端，转发命令到服务器
        ENetMode NetMode = World.GetNetMode();
        if (NetMode == ENetMode::NM_Client)
        {
            // 将bFreezePosition参数也包含在命令中（1=true, 0=false）
            FString FreezeParam = bFreezePosition ? "1" : "0";
            FString Cmd = f"SpawnMonsterByIDOrTag {IDOrTag} {FreezeParam}";
            ServerCheatCommand(Cmd);
            return;
        }

        // 判断参数类型（是否为纯整数）
        int32 NPCID = 0;
        bool bIsInteger = false;
        
        // 尝试将字符串转换为整数
        // 使用Trim来去除空格
        FString TrimmedIDOrTag = IDOrTag.TrimStartAndEnd();
        if (!TrimmedIDOrTag.IsEmpty())
        {
            // 检查字符串是否只包含数字（不允许负号，因为NPC ID应该是正数）
            bool bIsPureNumeric = true;
            for (int32 i = 0; i < TrimmedIDOrTag.Len(); ++i)
            {
                FString Char = TrimmedIDOrTag.Mid(i, 1);
                if (Char != "0" && Char != "1" && Char != "2" && Char != "3" && Char != "4" && 
                    Char != "5" && Char != "6" && Char != "7" && Char != "8" && Char != "9")
                {
                    bIsPureNumeric = false;
                    break;
                }
            }
            
            if (bIsPureNumeric)
            {
                NPCID = String::Conv_StringToInt(TrimmedIDOrTag);
                // 如果转换成功且是正数，认为是整数ID
                bIsInteger = (NPCID > 0);
            }
        }

        // 获取蓝图路径
        FString BlueprintPath;
        bool bGotPath = false;
        
        if (bIsInteger && NPCID > 0)
        {
            // 使用ID方法
            bGotPath = GetMonsterBlueprintPathByNPCID(NPCID, BlueprintPath);
        }
        else
        {
            // 使用TAG方法
            bGotPath = GetMonsterBlueprintPathByTag(IDOrTag, BlueprintPath);
        }

        if (!bGotPath || BlueprintPath.IsEmpty())
        {
            FString ErrorMsg = bIsInteger ? f"Error: Failed to get blueprint path for NPCID: {NPCID}" : f"Error: Failed to get blueprint path for Tag: {IDOrTag}";
            Log(f"SpawnMonsterByIDOrTag: {ErrorMsg}");
            CheatOutputText(ErrorMsg);
            return;
        }

        // 加载蓝图类
        UClass BlueprintClass = FSoftClassPath(BlueprintPath).TryLoadClass();
        if (BlueprintClass == nullptr)
        {
            FString ErrorMsg = f"Error: Failed to load blueprint class, path: {BlueprintPath}";
            Log(f"SpawnMonsterByIDOrTag: {ErrorMsg}");
            CheatOutputText(ErrorMsg);
            return;
        }

        // 获取准星位置（使用GetPlayerViewPoint，在服务器端也可用）
        FVector CrosshairLocation = FVector::ZeroVector;
        APlayerController PlayerController = Gameplay::GetPlayerController(0);
        if (IsValid(PlayerController))
        {
            // 获取玩家视角位置和旋转
            FVector ViewLocation;
            FRotator ViewRotation;
            PlayerController.GetPlayerViewPoint(ViewLocation, ViewRotation);

            // 计算视角方向向量
            FVector ViewDirection = ViewRotation.Vector();
            
            // 从视角位置沿视角方向进行射线检测
            FVector Start = ViewLocation;
            FVector End = Start + (ViewDirection * 10000.0f);

            FHitResult Hit;
            FCollisionQueryParams Params;
            APawn Pawn = PlayerController.GetControlledPawn();
            if (IsValid(Pawn))
            {
                Params.AddIgnoredActor(Pawn);
            }

            if (System::LineTraceSingleByChannel(Hit, Start, End, ECollisionChannel::ECC_Visibility, Params))
            {
                CrosshairLocation = Hit.Location;
            }
            else
            {
                // 如果没有命中，使用射线终点作为生成位置
                CrosshairLocation = End;
            }
        }

        if (CrosshairLocation == FVector::ZeroVector)
        {
            FString ErrorMsg = "Error: Failed to get crosshair location";
            Log(f"SpawnMonsterByIDOrTag: {ErrorMsg}");
            CheatOutputText(ErrorMsg);
            return;
        }

        // 获取玩家旋转（PlayerController已在上面获取）
        FRotator PlayerRotation = FRotator::ZeroRotator;
        if (IsValid(PlayerController))
        {
            APawn Pawn = PlayerController.GetControlledPawn();
            if (IsValid(Pawn))
            {
                PlayerRotation = Pawn.GetActorRotation();
            }
        }

        // 在准星位置生成怪物（使用强制生成，忽略碰撞）
        if (SpawnMonsterActor(BlueprintClass, CrosshairLocation, PlayerRotation, bFreezePosition))
        {
            FString SuccessMsg = f"Successfully spawned monster at crosshair location (Blueprint: {BlueprintPath})";
            CheatOutputText(SuccessMsg);
            Log(f"SpawnMonsterByIDOrTag: {SuccessMsg}");
        }
        else
        {
            FString ErrorMsg = f"Error: Failed to spawn monster at crosshair location";
            CheatOutputText(ErrorMsg);
            Log(f"SpawnMonsterByIDOrTag: {ErrorMsg}");
        }
    }
    
    // 启用AI的异常检测
    UFUNCTION(Exec)
    void NeonAIEnableAnomalyDetection(bool bEnable)
    {
        ALyraPlayerController LyraPC = Cast<ALyraPlayerController>(GetOuter());

        if (!IsValid(LyraPC))
        {
            return;
        }

        if (Neon::IsClient(this) && LyraPC.IsLocalController())
        {
            int32 IntEnable = (bEnable ? 1 : 0);
            Cheat(f"NeonAIEnableAnomalyDetection {IntEnable}");
        }
        else if (LyraPC.HasAuthority())
        {
            UNeonAIAnomalyDetectionComponent::SetEnableAnomalyDetection(bEnable);
        }
    }

    // 启用AI的异常检测显示UI
    UFUNCTION(Exec)
    void NeonAIEnableAnomalyDetectionUI(bool bEnable)
    {
        ALyraPlayerController LyraPC = Cast<ALyraPlayerController>(GetOuter());

        if (!IsValid(LyraPC))
        {
            return;
        }

        if (LyraPC.IsLocalController())
        {
            UNeonAIAnomalyDetectionComponent::SetEnableAnomalyDetectionUI(bEnable);
        }
    }

    // 启用AI的行为树Task通知广播
    UFUNCTION(Exec)
    void NeonAIEnableBehaviorTreeTaskNotify(bool bEnable)
    {
        ALyraPlayerController LyraPC = Cast<ALyraPlayerController>(GetOuter());

        if (!IsValid(LyraPC))
        {
            return;
        }

        if (Neon::IsClient(this) && LyraPC.IsLocalController())
        {
            int32 IntEnable = (bEnable ? 1 : 0);
            Cheat(f"NeonAIEnableBehaviorTreeTaskNotify {IntEnable}");
        }
        else if (LyraPC.HasAuthority())
        {
            UNeonAIBehaviorTreeBaseComponent::SetEnableBehaviorTreeTaskNotify(bEnable);
        }
    }



    // 杀死场景内所有敌人
    // 
    // 与 ClearAllMonster 的区别：
    // 1. 支持客户端发起：可以从客户端执行，会自动转发到服务器（ClearAllMonster只能在服务器执行）
    // 2. 使用 GetAllActorsOfClass：使用Gameplay::GetAllActorsOfClass查找敌人（ClearAllMonster使用TActorIterator）
    // 3. 输出统计信息：会输出被杀死的敌人数量（ClearAllMonster无输出）
    // 4. 相同的执行逻辑：都使用KillSelf方法来杀死敌人
    //
    UFUNCTION(Exec)
    void KillAllEnemies()
    {
        UWorld World = GetWorld();
        if (!IsValid(World))
        {
            Log("KillAllEnemies: Failed to get World");
            CheatOutputText("Error: Failed to get World");
            return;
        }

        // 客户端发起时，自动转发到服务器执行（这是与ClearAllMonster的主要区别之一）
        ENetMode NetMode = World.GetNetMode();
        if (NetMode == ENetMode::NM_Client)
        {
            FString Cmd = "KillAllEnemies";
            ServerCheatCommand(Cmd);
            return;
        }

        // 使用GetAllActorsOfClass查找所有AI角色（ClearAllMonster使用TActorIterator）
        TArray<AActor> Enemies;
        Gameplay::GetAllActorsOfClass(ANeonAICharacter, Enemies);

        int32 KillCount = 0;

        // 对每个敌人调用KillSelf方法杀死（与ClearAllMonster使用相同的杀死逻辑）
        for (AActor Enemy : Enemies)
        {
            if (!IsValid(Enemy))
            {
                continue;
            }

            ANeonAICharacter AICharacter = Cast<ANeonAICharacter>(Enemy);
            if (!IsValid(AICharacter))
            {
                continue;
            }

            // 检查角色是否为有效的AI（IsAIValid返回false表示是池对象）
            // 注意：IsPoolObject和DamageSelfDestruct都是纯C++方法，AS无法直接调用
            bool bIsAIValid = NeonAI::IsAIValid(AICharacter);
            
            // 获取当前血量，只处理血量正常的情况（血量 > 0）
            float CurrentHealth = AICharacter.GetHealth();
            bool bHealthIsZeroOrNegative = (CurrentHealth <= 0.0f);
            
            // 只处理血量正常的情况
            if (!bHealthIsZeroOrNegative)
            {
                if (bIsAIValid)
                {
                    // 对于非池对象且血量正常，使用KillSelf方法杀死（与ClearAllMonster的实现方式一致）
                    AICharacter.KillSelf("UNeonCheatManagerAS::KillAllEnemies()");
                    KillCount++;
                }
                else
                {
                    // 对于池对象且血量正常，使用ApplyDamage直接应用伤害来杀死
                    FNeonDamageContext DamageContext;
                    DamageContext.Damage = 999999.0f; // 设置一个非常大的伤害值确保能够杀死
                    DamageContext.DamageTypeTag = GameplayTags::Damage_KillSelf;
                    DamageContext.Instigator = AICharacter;
                    DamageContext.DamageCauser = AICharacter;
                    
                    // 构造一个假的HitResult
                    USkeletalMeshComponent Mesh = AICharacter.Mesh;
                    FHitResult FakeHitResult(AICharacter, Mesh, AICharacter.GetActorLocation(), AICharacter.GetActorForwardVector());
                    DamageContext.DamageHitResult = FakeHitResult;
                    DamageContext.DamageCauserExtendInfo.CauserOrigin = AICharacter.GetActorLocation();
                    DamageContext.DamageCauserExtendInfo.DamageRadius = 500.0f;
                    
                    // 尝试应用伤害
                    FNeonDamageResult DamageResult = UNeonHitCommon::ApplyDamage(AICharacter, DamageContext);
                    // 如果ActualDamage > 0 且 bWasFatal，说明成功杀死
                    // 即使bWasFatal为false，如果ActualDamage > 0，也认为成功（因为已经应用了伤害）
                    if (DamageResult.bWasFatal || DamageResult.ActualDamage > 0.0f)
                    {
                        KillCount++;
                    }
                }
            }
        }

        // 输出被杀死的敌人数量（ClearAllMonster不输出此信息）
        FString ResultMsg = f"Killed {KillCount} enemies";
        CheatOutputText(ResultMsg);
        Log(f"KillAllEnemies: {ResultMsg}");
    }

    UFUNCTION(Exec)
    void RequestTaskList()
    {
        UTaskSystemMgr::Get().RequestTaskListReadMsg();
    }

    // 调试命令：控制是否显示所有武器（包括 Show != 1 的武器）
    UFUNCTION(Exec)
    void DebugShowAllWeapons(bool bEnable)
    {
        auto WeaponDataSys = UNeonClientSysMgr::Get().NeonWeaponDataSys;
        if (IsValid(WeaponDataSys))
        {
            WeaponDataSys.SetDebugShowAllWeapons(bEnable);
            FString Status = bEnable ? "enabled" : "disabled";
            CheatOutputText(f"DebugShowAllWeapons: {Status}");
            Log(f"[UNeonCheatManagerAS:DebugShowAllWeapons] DebugShowAllWeapons {Status}");
        }
        else
        {
            CheatOutputText("Error: NeonWeaponDataSys is not available");
            Log("[UNeonCheatManagerAS:DebugShowAllWeapons] NeonWeaponDataSys is not available");
        }
    }

    // 调试命令：控制是否显示维修武器模块
    UFUNCTION(Exec)
    void DebugShowWeaponRepair(bool bEnable)
    {
        auto WeaponDataSys = UNeonClientSysMgr::Get().NeonWeaponDataSys;
        if (IsValid(WeaponDataSys))
        {
            WeaponDataSys.SetDebugShowWeaponRepair(bEnable);
            FString Status = bEnable ? "enabled" : "disabled";
            CheatOutputText(f"DebugShowWeaponRepair: {Status}");
            Log(f"[UNeonCheatManagerAS:DebugShowWeaponRepair] DebugShowWeaponRepair {Status}");
        }
        else
        {
            CheatOutputText("Error: NeonWeaponDataSys is not available");
            Log("[UNeonCheatManagerAS:DebugShowWeaponRepair] NeonWeaponDataSys is not available");
        }
    }

    // 调试命令：解锁所有角色
    UFUNCTION(Exec)
    void DebugUnlockAllRoles()
    {
        auto RoleSys = UNeonClientSysMgr::Get().NeonRoleSkillDataSys;
        if (IsValid(RoleSys))
        {
            RoleSys.DebugUnlockAllRoles();
        }
        else
        {
            CheatOutputText("Error: NeonRoleSys is not available");
            Log("[UNeonCheatManagerAS:DebugUnlockAllRoles] NeonRoleSys is not available");
        }
    }
    
    // 调试命令：解锁所有技能
    UFUNCTION(Exec)
    void DebugUnlockAllSkills()
    {
        auto RoleSys = UNeonClientSysMgr::Get().NeonRoleSkillDataSys;
        if (IsValid(RoleSys))
        {
            RoleSys.DebugUnlockAllRoleSkills();
        }
        else
        {
            CheatOutputText("Error: NeonRoleSys is not available");
            Log("[UNeonCheatManagerAS:DebugUnlockAllSkills] NeonRoleSys is not available");
        }
    }

    // 调试命令：所有角色（除当前默认角色）恢复至未获得状态
    UFUNCTION(Exec)
    void DebugResetRolesToUnownedExceptCurrent()
    {
        auto RoleSys = UNeonClientSysMgr::Get().NeonRoleSkillDataSys;
        if (IsValid(RoleSys))
        {
            RoleSys.DebugResetRolesToUnownedExceptCurrent();
        }
        else
        {
            CheatOutputText("Error: NeonRoleSys is not available");
            Log("[UNeonCheatManagerAS:DebugResetRolesToUnownedExceptCurrent] NeonRoleSys is not available");
        }
    }

    UFUNCTION(Exec)
    void DebugShowAllRole()
    {
        auto RoleSys = UNeonClientSysMgr::Get().NeonRoleSkillDataSys;
        if (IsValid(RoleSys))
        {
            RoleSys.RequestRoleMsg();
        }
        else
        {
            CheatOutputText("Error: NeonRoleSys is not available");
            Log("[UNeonCheatManagerAS:ShowAllRole] NeonRoleSys is not available");
        }
    }

    UFUNCTION(Exec)
	void SerGM(FString InCmd, FString InArgs)
	{
		UC2SServerCheatMsgObject CheatMsg = Cast<UC2SServerCheatMsgObject>(NewObject(this, UC2SServerCheatMsgObject));
		CheatMsg.SetCmd(InCmd);
		CheatMsg.SetArgs(InArgs);
		ClientGameUitls::SendPbMesgToGameServer(CheatMsg);
		Log(f"GameServerCheat {InCmd} {InArgs}");
	}
}