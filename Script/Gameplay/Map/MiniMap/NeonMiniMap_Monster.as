class ANeonMiniMap_Monster : AActor
{

    UPROPERTY(DefaultComponent, RootComponent)
    USceneComponent MiniMapRootComponent;

    UPROPERTY(DefaultComponent, Attach = MiniMapRootComponent)
    USceneCaptureComponent2D Capture;

    UPROPERTY(Category = "Config")
    double MonsterIconDistanceThreshold = 10000.f; //怪物图标显示距离阈值

    UPROPERTY(Category = "Config")
    TSubclassOf<ANeonMiniMap_MonsterItem_Common> CommonMonsterItemClass;

    UPROPERTY(Category = "Config")
    TSubclassOf<ANeonMiniMap_MonsterItem_Elite> EliteMonsterItemClass;

    UPROPERTY(Category = "Config")
    double RemoveUnValidActorTime = 5.f; //移除无效Actor的时间间隔

    UPROPERTY(Category = "Config")
    FVector CommonMonsterItemScale = FVector(1.f, 1.f, 1.f);

    UPROPERTY(Category = "Config")
    FVector EliteMonsterItemScale = FVector(1.f, 1.f, 1.f);

    UPROPERTY(NotVisible, BlueprintHidden)
    float TimeSinceLastUpdate = 0.f;

    UPROPERTY()
    float UpdateInterval = .2f; // 5FPS

    private TMap<ANeonAICharacter,UChildActorComponent> MonsterChildActorMap;

    private APlayerController LocalPlayerController;

    private ALyraCharacter LocalCharacter;

    private float TimeSinceLastRemove = 0.f;

    private UScriptNeonMapComponent MapComponent;

    UFUNCTION(BlueprintOverride)
    void BeginPlay()
    {  
        if(HasAuthority())
        {
            Capture.SetActive(false);
            Capture.SetComponentTickEnabled(false);
        }
        else
        {
            if(!IsValid(Capture))
            {
                UE_LOG(n"LogNeonMap",ELogVerbosity::Warning,"MiniMap SceneCapture is not valid, cannot update render actors.");
                return;
            }
            auto& ShowOnlyList  = Capture.ShowOnlyActors;

            //将小地图自身添加进显示列表
            if(IsValid(this))
            {
                if(!ShowOnlyList.Contains(this))
                {            
                    ShowOnlyList.AddUnique(this);
                    UE_LOG(n"LogNeonMap",ELogVerbosity::Log,"MiniMap ShowOnlyList.AddUnique");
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

    UFUNCTION(BlueprintOverride)
    void Tick(float DeltaSeconds)
    {
        if(MapComponent == nullptr)
        {
            FindMapComponent();
        }

        if(!HasAuthority())
        {
            // TimeSinceLastUpdate += DeltaSeconds;
            // if(TimeSinceLastUpdate >= UpdateInterval)
            // {
            //     UpdateMonsterIcon();
            //     TimeSinceLastUpdate = 0;
            // }
            // TimeSinceLastRemove += DeltaSeconds;
            // if(TimeSinceLastRemove >= RemoveUnValidActorTime)
            // {
            //     RemoveUnvalidChildActor();
            //     TimeSinceLastRemove = 0.f;
            // }

            UpdateMonsterIcon();
            RemoveUnvalidChildActor();
        }
    }


    TArray<FVector> GetPlayerLocations()
    {
        TArray<FVector> PlayerLocations;
        if (MapComponent == nullptr) return PlayerLocations;

        auto PlayerDatas = MapComponent.GetMapPlayerDatas();
        
        for(auto& Data :PlayerDatas)
        {
            ALyraCharacter Character = Data.Player.Get();

            if(!IsValid(Character) || !Character.IsAlive()) continue;

            FNeonMapPlayerMovementData PlayerMovementData = MapComponent.GetMapPlayerMovementData(Character);
            PlayerLocations.Add(PlayerMovementData.Position);
        }
        return PlayerLocations;
    }

    UFUNCTION()
    void UpdateMonsterIcon()
    {
        if (MapComponent == nullptr) return;

        if(!IsValid(LocalPlayerController) || !IsValid(LocalCharacter))
        {
            LocalPlayerController = Gameplay::GetPlayerController(0);
            if(IsValid(LocalPlayerController))
            {
                LocalCharacter = Cast<ALyraCharacter>(LocalPlayerController.GetControlledPawn());
            }
        }
        else
        {
            FVector CharacterLocation = LocalCharacter.GetActorLocation();
            auto PlayerLocations = GetPlayerLocations();
            TArray<AActor> Monsters;
            Gameplay::GetAllActorsOfClass(ANeonAICharacter,Monsters);

            TArray<ANeonAICharacter> VisibleMonsters;
            TArray<ANeonAICharacter> InvisibleMonsters;
            for (AActor Monster : Monsters)
            {
                ANeonAICharacter AICharacter = Cast<ANeonAICharacter>(Monster);
                if (!IsValid(AICharacter) || !AICharacter.IsAlive())
                {
                    continue;
                }

                FVector MonsterLocation = AICharacter.GetActorLocation();

                if (IsValid(MapComponent) && !MapComponent.IsWorldPositionExplored(MonsterLocation))
                {
                    continue;
                }

                bool bVisible = false;
                for(FVector PlayerLocation : PlayerLocations)
                {
                    double Distance = MonsterLocation.Distance(PlayerLocation);
                    if(Distance < MonsterIconDistanceThreshold)
                    {
                        bVisible = true;
                        break;
                    }
                }
                if (bVisible)
                {
                    VisibleMonsters.Add(AICharacter);
                }
                else
                {
                    InvisibleMonsters.Add(AICharacter);
                }
            }

            for (ANeonAICharacter AICharacter : VisibleMonsters)
            {
                FVector WorldOffset = AICharacter.GetActorLocation() - CharacterLocation;
                // 检查是否已经存在ChildActorComponent
                if (MonsterChildActorMap.Contains(AICharacter))
                {
                    double MapSize = 201600.0 * 0.18518f;
                    FVector OffsetScale = WorldOffset/MapSize * Capture.OrthoWidth;
                    MonsterChildActorMap[AICharacter].SetRelativeLocation(FVector(OffsetScale.X, OffsetScale.Y, 0.1f));
                    UpdateRenderActors(MonsterChildActorMap[AICharacter].ChildActor, true);
                }
                else
                {
                    // 根据怪物类型选择合适的图标
                    TSubclassOf<AActor> ActorClass;
                    FVector ActorScale;
                    auto Size = AICharacter.GetMonsterSizeType();
                    if (Size == ENeonMonsterSizeType::Tiny || Size == ENeonMonsterSizeType::Small || Size == ENeonMonsterSizeType::Medium)
                    {
                        ActorClass = CommonMonsterItemClass;
                        ActorScale = CommonMonsterItemScale;
                    }
                    else
                    {
                        ActorClass = EliteMonsterItemClass;
                        ActorScale = EliteMonsterItemScale;
                    }

                    SpawnMonsterChildActor(AICharacter, ActorClass, ActorScale);
                }
            }

            for (ANeonAICharacter AICharacter : InvisibleMonsters)
            {
                if (MonsterChildActorMap.Contains(AICharacter))
                {
                    UpdateRenderActors(MonsterChildActorMap[AICharacter].ChildActor, false);
                }
            }
        }
    }

    UFUNCTION()
    void SpawnMonsterChildActor(ANeonAICharacter AICharacter,TSubclassOf<AActor> ActorClass,FVector ActorScale)
    {
        if (!IsValid(ActorClass))
        {
            return;
        }

        // 创建新的ChildActorComponent
        FName ComponentName = FName("ChildActor_" + 
        AICharacter.GetName() + "_" + FGuid::NewGuid().ToString());
        UChildActorComponent NewChildComponent = Cast<UChildActorComponent>(CreateComponent(UChildActorComponent,ComponentName));
        if (IsValid(NewChildComponent))
        {
            FVector CharacterLocation = LocalCharacter.GetActorLocation();
            FVector WorldOffset = AICharacter.GetActorLocation() - CharacterLocation;

            double MapSize = 201600.0 * 0.18518f;
            FVector OffsetScale = WorldOffset/MapSize * Capture.OrthoWidth;
            NewChildComponent.SetRelativeLocation(FVector(OffsetScale.X, OffsetScale.Y, 0.1f));
        
            NewChildComponent.SetChildActorClass(ActorClass);
            NewChildComponent.SetRelativeScale3D(ActorScale);
            // NewChildComponent.SetRelativeLocation(RelPlayerLoc);
            
            MonsterChildActorMap.Add(AICharacter, NewChildComponent);
            AICharacter.OnCharacterDeath.AddUFunction(this, n"OnMonsterDeath");
            AActor ChildActor = NewChildComponent.ChildActor;
            UpdateRenderActors(ChildActor,true);
        }
    }


    //移除无效的ChildActorComponent
    UFUNCTION()
    void RemoveUnvalidChildActor()
    {
        for(TMapIterator<ANeonAICharacter, UChildActorComponent>& It : MonsterChildActorMap)
        {
            ANeonAICharacter Monster = It.GetKey();
            UChildActorComponent Component = It.GetValue();

            if(!IsValid(Monster) || !Monster.IsAlive())
            {
                UpdateRenderActors(Component.ChildActor, false);
                Component.DestroyComponent();
                It.RemoveCurrent();
            }
        }
    }

    //更新渲染的Actor
    UFUNCTION()
    void UpdateRenderActors(AActor Actor,bool bAddd)
    {
        if(!IsValid(Capture))
        {
            UE_LOG(n"LogNeonMap",ELogVerbosity::Warning,"MiniMap SceneCapture is not valid, cannot update render actors.");
            return;
        }

        auto& ShowOnlyList  = Capture.ShowOnlyActors;

        //将小地图自身添加进显示列表
        if(IsValid(this))
        {
            if(!ShowOnlyList.Contains(this))
            {            
                ShowOnlyList.AddUnique(this);
                UE_LOG(n"LogNeonMap",ELogVerbosity::Log,"MiniMap ShowOnlyList.AddUnique");
            }

        }

        if(!IsValid(Actor))
        {
            UE_LOG(n"LogNeonMap",ELogVerbosity::Warning,"MiniMap UpdateRenderActors Actor is UnValid.");
            return;
        }

        if(bAddd)
        {
            if(!ShowOnlyList.Contains(Actor))
            {
                UE_LOG(n"LogNeonMap",ELogVerbosity::Log," MiniMap ShowOnlyList.AddUnique Actor " + Actor.GetName());
                ShowOnlyList.AddUnique(Actor);
            }
        }
        else
        {
            if(ShowOnlyList.Contains(Actor))
            {
                UE_LOG(n"LogNeonMap",ELogVerbosity::Log," MiniMap ShowOnlyList.RemoveSingle Actor " + Actor.GetName());
                ShowOnlyList.RemoveSingle(Actor);
            }
        }


    }


    UFUNCTION()
    void OnMonsterDeath(ACharacter Character)
    {

        ANeonAICharacter Monster = Cast<ANeonAICharacter>(Character);
        if( Monster == nullptr)
        {
            return;
        }

        if(MonsterChildActorMap.Contains(Monster))
        {
            UpdateRenderActors(MonsterChildActorMap[Monster].ChildActor, false);
            MonsterChildActorMap[Monster].DestroyComponent();
            UE_LOG(n"LogNeonMap",ELogVerbosity::Verbose,"OnMonsterDeath: " + Monster.GetName());
            MonsterChildActorMap.Remove(Monster);
        }
    }

    UFUNCTION()
    void StartCapture()
    {
        if(IsValid(Capture))
        {
            UE_LOG(n"LogNeonMap",ELogVerbosity::Log,"MiniMap StartCapture");
            Capture.SetActive(true);
            Capture.bCaptureEveryFrame = true;
        }
    }

    UFUNCTION()
    void StopCapture()
    {
        if(IsValid(Capture))
        {
            UE_LOG(n"LogNeonMap",ELogVerbosity::Log,"MiniMap StopCapture");
            Capture.SetActive(false);
            Capture.bCaptureEveryFrame = false;
        }
    }
}