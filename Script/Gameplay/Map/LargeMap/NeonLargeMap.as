class ANeonLargeMap : AActor
{
    UPROPERTY(DefaultComponent, RootComponent)
    USceneComponent LargeMapRootComponent;

    UPROPERTY(DefaultComponent, Attach = LargeMapRootComponent)
    USceneCaptureComponent2D SceneCapture;

    //大地图相关配置项
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly,Category = "Config | Large Map")
    TSubclassOf<ANeonLargeMap_Player> LocalPlayerClass;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly,Category = "Config | Large Map")
    TSubclassOf<ANeonLargeMap_TeamMate> TeamMateClass;

    //复活选点地图相关配置项
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly,Category = "Config | Resurrection Map")
    TSubclassOf<AResurrectionMap_CommandCenter> CommandCenterMarkerClass;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly,Category = "Config | Resurrection Map")
	TSubclassOf<AResurrectionMap_Point> ResurrectionPointClass;

    //全局变量 Begin
    UPROPERTY(NotVisible)
    private ENeonLargeMapRenderActorType CurrentRenderActorType = ENeonLargeMapRenderActorType::Common; //当前渲染的Actor类型,Common类型永远被渲染

    private TMap<ENeonLargeMapRenderActorType,FNeonMapActorList> RenderActorTypeMap; //根据类型存储渲染的Actor列表

    //全局变量 End

    UPROPERTY(NotVisible,BlueprintReadOnly)
    UScriptNeonMapComponent MapComponent;

    UPROPERTY(NotVisible)
    UNeonResurrectionManager ResurrectionMgr = nullptr; //复活地图管理器，负责管理大地图上的各种复活逻辑，独立于大地图Actor

    float TimeSinceLastUpdate = 0.f;
    
    UPROPERTY()
    float UpdateInterval = 0.033f; // 30 FPS 

    UPROPERTY(NotVisible)
    ALyraCharacter LocalPlayer;

    UPROPERTY(NotVisible)
    AActor LocalPlayerIcon;

    UPROPERTY(NotVisible)
    TMap<AActor,AActor> TeammateToActorIconMap; //队友角色到地图图标Actor的映射

    UPROPERTY()
    double MapSize = 200000.0f;

    UPROPERTY()
    double MapScale = 2000.0f;

    TMap<FGuid,FVector2D> POILocation2D;

    TMap<FGuid,FVector> POILocationCache;

    private TArray<FGameplayMessageListenerHandle> MessageHandleList;

    TWeakObjectPtr<AActor> MapMeshActor; //用于存储地图网格体Actor的引用

    TWeakObjectPtr<UNeonMapSubjectComponent_Character> MapSubjectComp;
    
    UFUNCTION(BlueprintOverride)
    void BeginPlay()
    {  
        SceneCapture.SetActive(false);
        SceneCapture.SetComponentTickEnabled(false);
        
        if(Neon::IsClientOrStandalone(this))
        {
            //初始化复活地图管理器
            ResurrectionMgr = NewObject(this, UNeonResurrectionManager);
            if(ResurrectionMgr.IsValid_())
            {
                ResurrectionMgr.Initialize(this);
            }

            UGameplayMessageSubsystem GPMSubSystem = UGameplayMessageSubsystem::Get();
            if(IsValid(GPMSubSystem))
            {
                FGameplayMessageListenerHandle PlayerDeathStartedHandle = GPMSubSystem.RegisterListener(GameplayTags::Event_Player_OnDeathStarted,this,n"OnPlayerDeathStarted",FLyraVerbMessage());
                MessageHandleList.Add(PlayerDeathStartedHandle);
            }

        }
        
        //查找关卡中的地图MeshActor。优先使用NeonLargeMap_MeshOnly,没有则使用ALargeMapGenerator
        TArray<AActor> FoundActors;
        Gameplay::GetAllActorsOfClass(ANeonLargeMap_MeshOnly,FoundActors);
        if(FoundActors.Num() > 0)
        {
            MapMeshActor = FoundActors[0];
            FVector MeshActorLocation = MapMeshActor.Get().GetActorLocation();
            UE_LOG(n"LogNeonMap",ELogVerbosity::Log,"NeonLargeMap Found NeonLargeMap_MeshOnly Actor: " + MapMeshActor.Get().GetName());
            SetActorLocation(MeshActorLocation);
        }
        else
        {
            FoundActors.Empty();
            Gameplay::GetAllActorsOfClass(ALargeMapGenerator,FoundActors);
            if(FoundActors.Num() > 0)
            {
                MapMeshActor = FoundActors[0];
                FVector MeshActorLocation = MapMeshActor.Get().GetActorLocation();
                UE_LOG(n"LogNeonMap",ELogVerbosity::Log,"NeonLargeMap Found LargeMapGenerator Actor: " + MapMeshActor.Get().GetName());
                SetActorLocation(MeshActorLocation);
            }
        }

        if(MapMeshActor.Get().IsValid_())
        {
            if(Neon::IsClientOrStandalone(this))
            {
                UpdateRenderActors(MapMeshActor.Get(), true);
                UE_LOG(n"LogNeonMap",ELogVerbosity::Log,"NeonLargeMap MapMeshActor Location is " + MapMeshActor.Get().GetActorLocation().ToString());
            }
        }
    }

    UFUNCTION(BlueprintOverride)
    void EndPlay(EEndPlayReason EndPlayReason)
    {
        //清理复活地图管理器
        if(Neon::IsClientOrStandalone(this))
        {
            if(ResurrectionMgr.IsValid_())
            {
                ResurrectionMgr.Deinitialize();
                ResurrectionMgr = nullptr;
            }
        }

        UGameplayMessageSubsystem GPMSubSystem = UGameplayMessageSubsystem::Get();
        if(IsValid(GPMSubSystem))
        { 
            for(auto& KeyValue : MessageHandleList)
            {
                GPMSubSystem.UnregisterListener(KeyValue);
            }
        }
        MessageHandleList.Empty();
    }

    //获取当前渲染的Actor类型
    const ENeonLargeMapRenderActorType GetCurrentRenderActorType()
    {
        return CurrentRenderActorType;
    }

    //设置当前渲染的Actor类型
    void SetCurrentRenderActorType(const ENeonLargeMapRenderActorType NewType)
    {
        UE_LOG(n"LogNeonMap",ELogVerbosity::Log,"LargeMap SetCurrentRenderActorType: " + MapSystemUtil::RenderActorTypeToString(NewType));
        CurrentRenderActorType = NewType;
        //切换渲染类型时，清除非Common和NewType类型的渲染Actor
        ClearAnotherTypeRenderActors(NewType);
    }



    UFUNCTION()
    void StartCapture(const ENeonLargeMapRenderActorType NewType)
    {
        if(IsValid(SceneCapture))
        {
            SetCurrentRenderActorType(NewType);

            UE_LOG(n"LogNeonMap",ELogVerbosity::Log,"LargeMap StartCapture");
            SceneCapture.SetActive(true);
            SceneCapture.bCaptureEveryFrame = true;
        }
    }
    
    UFUNCTION()
    void StopCapture()
    {
        if(IsValid(SceneCapture))
        {
            UE_LOG(n"LogNeonMap",ELogVerbosity::Log,"LargeMap StopCapture");
            SceneCapture.SetActive(false);
            SceneCapture.bCaptureEveryFrame = false;
        }
    }


    UFUNCTION(BlueprintOverride)
    void Tick(float DeltaSeconds)
    {
        //只在客户端更新
        if(Neon::IsClientOrStandalone(this))
        {
            TimeSinceLastUpdate += DeltaSeconds;
            if(TimeSinceLastUpdate >= UpdateInterval)
            {
                if(IsValid(MapComponent))
                {
                    UpdateLargeMap();
                    TimeSinceLastUpdate = 0.f;
                }
                else
                {
                    FindMapComponent();
                }

            }
        }
    }


    UFUNCTION()
    void FindMapComponent()
    {
        AGameStateBase GameState = Gameplay::GetGameState();
        if(IsValid(GameState))
        {
           TArray<UScriptNeonMapComponent> MapComponents = LyraSystem::FindComponentsByClass(GameState,UScriptNeonMapComponent,true);
            if(MapComponents.Num() > 0)
            {
                MapComponent = MapComponents[0];
            }
        }
    }


    UFUNCTION()
    void UpdateLargeMap()
    {
        UpdatePlayerPosition();
        UpdatePOIPosition();
    }

//region REGION : Render Actor Management
    //禁止直接调用   更新渲染的Actor，分类去存储渲染
    UFUNCTION()
    void GlobalUpdateRenderActors(AActor Actor,bool bAdd,ENeonLargeMapRenderActorType ActorType)
    {
        if(!IsValid(SceneCapture))
        {
            UE_LOG(n"LogNeonMap",ELogVerbosity::Warning,"LargeMap SceneCapture is not valid, cannot update render actors.");
            return;
        }

        if(!IsValid(Actor))
        {
            UE_LOG(n"LogNeonMap",ELogVerbosity::Warning,"UpdateRenderActors Actor is UnValid.");
            return;
        }

        //先保存分类列表
        SaveRenderActorsByType(Actor,ActorType,bAdd);

        auto Type = GetCurrentRenderActorType();
        if(ActorType != ENeonLargeMapRenderActorType::Common && ActorType != Type)
        {
            //不是Common类型，并且不是当前渲染类型，直接返回
            UE_LOG(n"LogNeonMap",ELogVerbosity::Log,"LargeMap GlobalUpdateRenderActors Skip Actor " + Actor.GetName() + " , ActorType: " + MapSystemUtil::RenderActorTypeToString(ActorType) + " , CurrentType: " + MapSystemUtil::RenderActorTypeToString(Type));
            return;
        }

        auto& ShowOnlyList  = SceneCapture.ShowOnlyActors;

        //将自身添加进显示列表
        if(IsValid(this))
        {
            if(!ShowOnlyList.Contains(this))
            {            
                ShowOnlyList.AddUnique(this);
                UE_LOG(n"LogNeonMap",ELogVerbosity::Log,"ShowOnlyList.AddUnique LargeMap");
            }

        }

        if(bAdd)
        {
            if(!ShowOnlyList.Contains(Actor))
            {
                UE_LOG(n"LogNeonMap",ELogVerbosity::Log,"ShowOnlyList.AddUnique Actor " + Actor.GetName());
                ShowOnlyList.AddUnique(Actor);
            }
        }
        else
        {
            if(ShowOnlyList.Contains(Actor))
            {
                UE_LOG(n"LogNeonMap",ELogVerbosity::Log,"ShowOnlyList.RemoveSingle Actor " + Actor.GetName());
                ShowOnlyList.RemoveSingle(Actor);
            }
        }

    }

    // 根据类型保存渲染Actor列表
    void SaveRenderActorsByType(AActor RenderActor, const ENeonLargeMapRenderActorType ActorType,bool bAdd)
    {
        if(!RenderActorTypeMap.Contains(ActorType))
        {
            FNeonMapActorList NewList;
            RenderActorTypeMap.Add(ActorType,NewList);
        }
    
        FNeonMapActorList& ExistingList = RenderActorTypeMap[ActorType];
        if(bAdd)
        {
            //添加Actor
            if(!ExistingList.ActorList.Contains(RenderActor))
            {
                ExistingList.ActorList.AddUnique(RenderActor);
                UE_LOG(n"LogNeonMap",ELogVerbosity::Log,"SaveRenderActorsByType Add Actor " + RenderActor.GetName() + " to Type " + MapSystemUtil::RenderActorTypeToString(ActorType));
            }
        }
        else
        {
            //移除Actor
            if(ExistingList.ActorList.Contains(RenderActor))
            {
                ExistingList.ActorList.RemoveSingle(RenderActor);
                UE_LOG(n"LogNeonMap",ELogVerbosity::Log,"SaveRenderActorsByType Remove Actor " + RenderActor.GetName() + " from Type " + MapSystemUtil::RenderActorTypeToString(ActorType));
            }
        }
    }

    UFUNCTION()
    void ClearAnotherTypeRenderActors(const ENeonLargeMapRenderActorType NewType)
    {
        UE_LOG(n"LogNeonMap",ELogVerbosity::Log,"LargeMap ClearAnotherTypeRenderActors , NewType: " + MapSystemUtil::RenderActorTypeToString(NewType));
        for(auto& KeyValue : RenderActorTypeMap)
        {
            ENeonLargeMapRenderActorType ActorType = KeyValue.GetKey();
            if(ActorType != ENeonLargeMapRenderActorType::Common && ActorType != NewType)
            {
                FNeonMapActorList& List = KeyValue.GetValue();
                TArray<AActor> CopyActorList = List.ActorList; //复制一份列表，避免遍历时修改列表
                for(auto& Actor : CopyActorList)
                {
                    GlobalUpdateRenderActors(Actor,false,ActorType);
                }
            }
            else if(ActorType == ENeonLargeMapRenderActorType::Common || ActorType == NewType)
            {
                FNeonMapActorList& List = KeyValue.GetValue();
                TArray<AActor> CopyActorList = List.ActorList; //复制一份列表，避免遍历时修改列表
                for(auto& Actor : CopyActorList)
                {
                    GlobalUpdateRenderActors(Actor,true,ActorType);
                }
            }
        }
    }


//endregion REGION : Render Actor Management


    UFUNCTION()
    void UpdateRenderActors(AActor Actor,bool bAdd,bool bCommon = true)
    {
        if(bCommon)
        {
            GlobalUpdateRenderActors(Actor,bAdd,ENeonLargeMapRenderActorType::Common);
        }
        else
        {
            //目前只有本地玩家的扇形表现不需要在复活选点地图上看到
            GlobalUpdateRenderActors(Actor,bAdd,ENeonLargeMapRenderActorType::LargeMap);
        }
    }


    //更新玩家位置
    UFUNCTION()
    void UpdatePlayerPosition()
    {
        auto CharacterDatas = MapComponent.GetMapPlayerDatas();
        for(auto& Data : CharacterDatas)
        {
            ALyraCharacter Character = Data.Player.Get();
            if(!IsValid(Character) ) continue;
            if(!Character.IsAlive()) continue;
            FLinearColor PlayerColor = Data.PlayerColor;

            if(!IsValid(LocalPlayer))
            {
                ALyraPlayerController LPC = Cast<ALyraPlayerController>(Character.GetController());
                if(IsValid(LPC))
                {
                    LocalPlayer = Character;
                    SpawnLocalPlayerActor(Character,PlayerColor);
                }
            }
            FNeonMapPlayerMovementData MovementData = MapComponent.GetMapPlayerMovementData(Character);
            if(LocalPlayer == Character)
            {
                UpdateLocalPlayerTransform(MovementData);
            }
            else
            {
                UpdateTeamMateTransform(Character,MovementData,PlayerColor);
            }
        }
    }

    //监听玩家死亡事件
    UFUNCTION()
    void OnPlayerDeathStarted(FGameplayTag GameTag,FLyraVerbMessage Message)
    {
        ALyraCharacter Character = Cast<ALyraCharacter>(Message.Instigator);
        if(IsValid(Character) )
        {
             //如果是本地玩家，清除本地玩家指针
             if(Character == LocalPlayer)
            {
                LocalPlayer = nullptr;
                if(LocalPlayerIcon.IsValid_())
                {
                    UpdateRenderActors(LocalPlayerIcon,false,false);
                    LocalPlayerIcon.DestroyActor();
                }
            }
            //移除对应的ChildActor
            if(TeammateToActorIconMap.Contains(Character))
            {
                AActor Actor = TeammateToActorIconMap[Character];
                if(IsValid(Actor))
                {
                    UpdateRenderActors(Actor,false);
                    Actor.DestroyActor();
                }
                TeammateToActorIconMap.Remove(Character);
            }
        }
    }


    UFUNCTION()
    void UpdateLocalPlayerTransform(FNeonMapPlayerMovementData Data)
    {
        FVector PlayerLoc = NeonMap::ProjectWorldToMapLocal(Data.Position,MapScale,MapSize);
        FRotator PlayerRot = FRotator::ZeroRotator;
        PlayerRot.Yaw = Data.FacingDirection;
        if(LocalPlayerIcon.IsValid_())
        {
            LocalPlayerIcon.SetActorRelativeLocation(PlayerLoc);
            LocalPlayerIcon.SetActorRelativeRotation(PlayerRot);
        }
        
    }

    UFUNCTION()
    void UpdateTeamMateTransform(ALyraCharacter Character,FNeonMapPlayerMovementData MovementData,FLinearColor PlayerColor)
    {
        if(TeammateToActorIconMap.Contains(Character))
        {
            FVector TeamMateLoc = NeonMap::ProjectWorldToMapLocal(MovementData.Position,MapScale,MapSize);
            FRotator TeamMateRot = FRotator::ZeroRotator;
            TeamMateRot.Yaw = MovementData.FacingDirection;
            TeammateToActorIconMap[Character].SetActorRelativeLocation(TeamMateLoc);
            TeammateToActorIconMap[Character].SetActorRelativeRotation(TeamMateRot);
        }
        else
        {
            RemoveUnValidTeamMateChildActor();
            SpawnTeamMateActor(Character,PlayerColor);
        }
    }

    //移除无用的ChildActor，并且在RenderOnlyActors中剔除
    UFUNCTION()
    void RemoveUnValidTeamMateChildActor()
    {
        if (TeammateToActorIconMap.Num() <= 0)
        {
            return;
        }
    
        for(TMapIterator<AActor,AActor>& It : TeammateToActorIconMap)
        {
            AActor Key = It.GetKey();
            if (!IsValid(Key))
            {
                AActor Actor = It.GetValue();
                if(IsValid(Actor))
                {
                    UpdateRenderActors(Actor,false);
                    Actor.DestroyActor();
                }
                It.RemoveCurrent();
            }
        }
    }

    UFUNCTION()
    void SpawnLocalPlayerActor(AActor Actor,FLinearColor PlayerColor)
    {
        if (!IsValid(LocalPlayerClass))
        {
            UE_LOG(n"LogNeonMap",ELogVerbosity::Warning,"SpawnLocalPlayerActor LocalPlayerClass is not valid.");
            return;
        }

        ANeonLargeMap_Player Player = Cast<ANeonLargeMap_Player>(SpawnActor(LocalPlayerClass));
        if (!IsValid(Player))
        {
            return;
        }

        FVector ActorLoc = Actor.GetActorLocation();
        double Scale  = MapScale / MapSize;
        FVector RelPlayerLoc = ActorLoc * Scale;

        Player.AttachRootComponentTo(RootComponent);
        Player.SetActorRelativeLocation(RelPlayerLoc);
        Player.SetActorHiddenInGame(false);
        Player.UpdatePlayerIconInfo(PlayerColor);
        UpdateRenderActors(Player, true,false);
        LocalPlayerIcon = Player;
    }

    UFUNCTION()
    void SpawnTeamMateActor(AActor Actor,FLinearColor PlayerColor)
    {
        if (!IsValid(TeamMateClass))
        {
            UE_LOG(n"LogNeonMap",ELogVerbosity::Warning,"SpawnTeamMateActor TeamMateClass is not valid.");
            return;
        }

        ANeonLargeMap_TeamMate Teammate = Cast<ANeonLargeMap_TeamMate>(SpawnActor(TeamMateClass));
        if (!IsValid(Teammate))
        {
            return;
        }

        FVector ActorLoc = Actor.GetActorLocation();
        double Scale  = MapScale / MapSize;
        FVector RelPlayerLoc = ActorLoc * Scale;

        Teammate.AttachRootComponentTo(RootComponent);
        Teammate.SetActorRelativeLocation(RelPlayerLoc);
        Teammate.SetActorHiddenInGame(false);
        Teammate.UpdateTeamMateIconInfo(PlayerColor);
        UpdateRenderActors(Teammate, true);
        TeammateToActorIconMap.Add(Actor, Teammate);

    }


    UFUNCTION()
    void UpdateTeammateActorIconInfo(AActor ChildActor,FLinearColor PlayerColor)
    {
        ANeonLargeMap_TeamMate TeamMateActor = Cast<ANeonLargeMap_TeamMate>(ChildActor);
        if(IsValid(TeamMateActor))
        {
            TeamMateActor.UpdateTeamMateIconInfo(PlayerColor);
        }
    }

    UFUNCTION()
    void UpdatePOIPosition()
    {
        auto TaskDatas = MapComponent.GetMapTaskSubjectDatas();
        for(auto& Data : TaskDatas)
        {
            FGuid TaskGuid = Data.GetKey();
            double WorldToPixelScale;

            //缓存POI位置
            FVector POILoc;
            if(POILocationCache.Contains(TaskGuid))
            {
                POILoc = POILocationCache[TaskGuid];
            }
            else
            {
                auto TaskData = UTaskDataProvider::Get().GetTaskData(TaskGuid);
                POILoc = TaskData.TaskActorServerLocation;
                POILocationCache.Add(TaskGuid, POILoc);
            }
            FVector2D POI2DPosition = NeonMap::ProjectWorldToCaptureUI(SceneCapture,POILoc,MapScale,MapSize,WorldToPixelScale);

            if(POILocation2D.Contains(TaskGuid))
            {
                POILocation2D[TaskGuid] = POI2DPosition;
            }
            else
            {
                POILocation2D.Add(TaskGuid,POI2DPosition);
            }
        }
    }

    void AddPlayerMarker(FNeonPlayerMapMarkerData& MarkerData)
    {
        APlayerController PC = Gameplay::GetPlayerController(0);
        if(!IsValid(PC)) return;
        
        ALyraPlayerController LyraPC = Cast<ALyraPlayerController>(PC);
        if(!IsValid(LyraPC)) return;

        APawn Pawn = LyraPC.GetControlledPawn();
        if(!IsValid(Pawn)) return;

        ALyraCharacter Character = Cast<ALyraCharacter>(Pawn);
        if(!IsValid(Character)) return;

        auto LyraPS = LyraPC.GetLyraPlayerState();
        if(!IsValid(LyraPS)) return;

        int64 PlayerUID = LyraPS.GetPlayerUID();
        FLinearColor PlayerColor = LyraPS.GetPlayerNameColor();
        
        MarkerData.PlayerUID = PlayerUID;
        MarkerData.MarkerColor = PlayerColor;

        if(IsValid(MapSubjectComp.Get()))
        {
            MapSubjectComp.Get().Server_AddPlayerMarker(MarkerData);
        }
        else
        {
            if(FindMapSubjectComp())
            {
                MapSubjectComp.Get().Server_AddPlayerMarker(MarkerData);
            }
        }
    }

    void ClearPlayerMarkers()
    {
        APlayerController PC = Gameplay::GetPlayerController(0);
        if(!IsValid(PC)) return;
        
        ALyraPlayerController LyraPC = Cast<ALyraPlayerController>(PC);
        if(!IsValid(LyraPC)) return;

        APawn Pawn = LyraPC.GetControlledPawn();
        if(!IsValid(Pawn)) return;

        ALyraCharacter Character = Cast<ALyraCharacter>(Pawn);
        if(!IsValid(Character)) return;

        auto LyraPS = LyraPC.GetLyraPlayerState();
        if(!IsValid(LyraPS)) return;

        int64 PlayerUID = LyraPS.GetPlayerUID();

        if(IsValid(MapSubjectComp.Get()))
        {
            MapSubjectComp.Get().Server_RemovePlayerMarker(PlayerUID);
        }
        else
        {
            if(FindMapSubjectComp())
            {
                MapSubjectComp.Get().Server_RemovePlayerMarker(PlayerUID);
            }
        }
    }


    bool FindMapSubjectComp()
    {
        APlayerController PC = Gameplay::GetPlayerController(0);
        if(!IsValid(PC)) return false;
        
        ALyraPlayerController LyraPC = Cast<ALyraPlayerController>(PC);
        if(!IsValid(LyraPC)) return false;

        APawn Pawn = LyraPC.GetControlledPawn();
        if(!IsValid(Pawn)) return false;

        ALyraCharacter Character = Cast<ALyraCharacter>(Pawn);
        if(!IsValid(Character)) return false;

        auto Components = LyraSystem::FindComponentsByClass(Character,UNeonMapSubjectComponent_Character,true);
        if(Components.Num() > 0)
        {
            MapSubjectComp = Components[0];
        }

        return IsValid(MapSubjectComp.Get());
    }


}