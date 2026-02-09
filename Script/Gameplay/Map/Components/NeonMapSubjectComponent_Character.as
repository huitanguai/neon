class UNeonMapSubjectComponent_Character : UNeonMapSubjectComponent
{

    TArray<FGameplayMessageListenerHandle> DSGPMHandles;

    TArray<FGameplayMessageListenerHandle> GPMHandles;

    bool bOpenLargeMap = false;

    float TimeSinceLastUpdate = 0.f;
    
    UPROPERTY()
    float UpdateInterval = 0.033f; // 30 FPS 

    UPROPERTY()
    TSubclassOf<UNeonGameplayAbility> LargeMapGAClass = nullptr;
 
    private TSoftObjectPtr<ANeonLargeMap> LargeMap;

    private ALyraCharacter OwnerCharacter;
    
    UScriptNeonMapComponent MapComponent;
	
    UFUNCTION(BlueprintOverride)
    void BeginPlay()
    {
        Super::BeginPlay();
        
        OwnerCharacter = Cast<ALyraCharacter>(GetOwner());
        if(Neon::IsDedicatedServerOrStandalone(this))
        {
            UGameplayMessageSubsystem GPMSubSystem = UGameplayMessageSubsystem::Get();
            if(IsValid(GPMSubSystem))
            {
                FGameplayMessageListenerHandle Handle1 = GPMSubSystem.RegisterListener(GameplayTags::Event_Respawn_Complete,this,n"OnPlayerRespawnComplete",FLyraVerbMessage());
                FGameplayMessageListenerHandle Handle2 = GPMSubSystem.RegisterListener(GameplayTags::Event_Player_OnDeathStarted,this,n"OnPlayerDeathStart",FLyraVerbMessage());
                DSGPMHandles.Add(Handle1);
                DSGPMHandles.Add(Handle2);
            }
        }
        else if(Neon::IsClientOrStandalone(this))
        {
            FGameplayTag CommonBackChanel = FGameplayTag::RequestGameplayTag(FName("Event.UI.CommonBack"));
            FGameplayMessageListenerHandle EscapeHandle = UGameplayMessageSubsystem::Get().RegisterListener(
                CommonBackChanel,
                this,
                n"OnLargeMapClosedByEscape",
                FNeonUIStateInfo()
                );

            FGameplayMessageListenerHandle PlayerAttackedHandle = UGameplayMessageSubsystem::Get().RegisterListener(
                GameplayTags::Lyra_Damage_Taken_Message,
                this,
                n"OnPlayerAttacked",
                FLyraVerbMessage()
                );

            GPMHandles.Add(EscapeHandle);
            GPMHandles.Add(PlayerAttackedHandle);
        }
    }


    UFUNCTION(BlueprintOverride)
    void EndPlay(EEndPlayReason EndPlayReason)
    {
        Super::EndPlay(EndPlayReason);

        OwnerCharacter = Cast<ALyraCharacter>(GetOwner());
        if(Neon::IsDedicatedServerOrStandalone(this))
        {
            UGameplayMessageSubsystem GPMSubSystem = UGameplayMessageSubsystem::Get();
            if(IsValid(GPMSubSystem))
            {
                for(auto KeyValue : DSGPMHandles)
                {
                    GPMSubSystem.UnregisterListener(KeyValue);
                }
            } 
            DSGPMHandles.Empty();
        }
        else if(Neon::IsClientOrStandalone(this))
        {
            for(auto KeyValue : GPMHandles)
            {
                UGameplayMessageSubsystem::Get().UnregisterListener(KeyValue);
            }
            if(LargeMap.Get() != nullptr)
            {
                if(bOpenLargeMap)
                {
                    CloseLargeMap();
                }
            }
        }
    }

    UFUNCTION(BlueprintOverride)
    void Tick(float DeltaSeconds)
    {
        if(Neon::IsClientOrStandalone(this))
        {

            TimeSinceLastUpdate += DeltaSeconds;
            if(TimeSinceLastUpdate >= UpdateInterval)
            {
                if(MapComponent!= nullptr)
                {
                    if(OwnerCharacter.IsValid_())
                    {
                        MapComponent.PerformScanFromScanner(OwnerCharacter);
                        TimeSinceLastUpdate = 0.f;
                    }
                }
                else
                {
                    AGameStateBase GameState = GetWorld().GetGameState();
                    if(GameState != nullptr)
                    {
                        TArray<UScriptNeonMapComponent> Components = LyraSystem::FindComponentsByClass(GameState,UScriptNeonMapComponent);
                        if(Components.Num() > 0)
                        {
                            MapComponent = Components[0];
                        }
                    }
                }
            }


        }
    }



    UFUNCTION()
    void OnPlayerRespawnComplete(FGameplayTag Channel,const FLyraVerbMessage& Message)
    {
        if(!IsNetMode(ENetMode::NM_DedicatedServer)) return;

        AActor Owner = GetOwner();
        if (!IsValid(Owner)) return;
        ALyraCharacter Character = Cast<ALyraCharacter>(Owner);
        if (Character != nullptr)
        {
            if (Message.Instigator == Character)
            {
                RegisterPlayer(Character);
            }
        }
    }

    UFUNCTION()
    void OnPlayerDeathStart(FGameplayTag Channel,const FLyraVerbMessage& Message)
    {
        if(!IsNetMode(ENetMode::NM_DedicatedServer)) return;

        AActor Owner = GetOwner();
        if (!IsValid(Owner)) return;
        ALyraCharacter Character = Cast<ALyraCharacter>(Owner);
        if (Character != nullptr)
        {
            if (Message.Instigator == Character)
            {
                UnregisterPlayer(Character);
            }
        }
    }

    void RegisterPlayer(ALyraCharacter Character)
    {
        if(MapComponent != nullptr)
        {
            MapComponent.RegisterPlayer(Character);
            UE_LOG(n"LogNeonMap",ELogVerbosity::Log,"Registered Player to MapComponent");
        }
        else
        {
            AGameStateBase GameState = GetWorld().GetGameState();
            if(GameState != nullptr)
            {
                TArray<UScriptNeonMapComponent> Components = LyraSystem::FindComponentsByClass(GameState,UScriptNeonMapComponent);
                if(Components.Num() > 0)
                {
                    MapComponent = Components[0];
                    MapComponent.RegisterPlayer(Character);
                    UE_LOG(n"LogNeonMap",ELogVerbosity::Log,"Registered Player to MapComponent");
                }
            }
        }
    }


    void UnregisterPlayer(ALyraCharacter Character)
    {
        if(MapComponent != nullptr)
        {
            MapComponent.UnregisterPlayer(Character);
            UE_LOG(n"LogNeonMap",ELogVerbosity::Log,"Unregistered Player from MapComponent");
        }
        else
        {
            AGameStateBase GameState = GetWorld().GetGameState();
            if(GameState != nullptr)
            {
                TArray<UScriptNeonMapComponent> Components = LyraSystem::FindComponentsByClass(GameState,UScriptNeonMapComponent);
                if(Components.Num() > 0)
                {
                    MapComponent = Components[0];
                    MapComponent.UnregisterPlayer(Character);
                    UE_LOG(n"LogNeonMap",ELogVerbosity::Log,"Unregistered Player from MapComponent");
                }
            }
        }
    }

    UFUNCTION(Server)
    void UpdateTaskSubjectDataToServer(FGuid TaskGuid,ENeonMapSubjectState NewState)
    {
        if(MapComponent != nullptr)
        {
            MapComponent.UpdateTaskSubjectData(TaskGuid,NewState);
        }
        else
        {
            AGameStateBase GameState = GetWorld().GetGameState();
            if(GameState != nullptr)
            {
                TArray<UScriptNeonMapComponent> Components = LyraSystem::FindComponentsByClass(GameState,UScriptNeonMapComponent);
                if(Components.Num() > 0)
                {
                    MapComponent = Components[0];
                    MapComponent.UpdateTaskSubjectData(TaskGuid,NewState);
                }
            }
        }
    }


    UScriptNeonMapComponent GetMapComponent()
    {
        if (MapComponent == nullptr)
        {
            AGameStateBase GameState = GetWorld().GetGameState();
            if(GameState != nullptr)
            {
                TArray<UScriptNeonMapComponent> Components = LyraSystem::FindComponentsByClass(GameState,UScriptNeonMapComponent);
                if(Components.Num() > 0)
                {
                    MapComponent = Components[0];
                }
            }
        }

        return MapComponent;
    }

    UFUNCTION(Server)
    void ServerHighlightFogOfWar(FVector Location, float Radius, float Duration)
    {
        auto LocalMapComponent = GetMapComponent();
        if(LocalMapComponent != nullptr)
        {
            LocalMapComponent.AddFogAgentForLocation(Location, Radius, Duration);
        }
    }

    UFUNCTION()
    void OnLargeMapClosedByEscape(FGameplayTag Chanel,const FNeonUIStateInfo& Info)
    {
        UNeonLargeMapUserWidget LargeMapWidget;
        if(Info.Widget == nullptr)
        {
            return;
        }

        LargeMapWidget = Cast<UNeonLargeMapUserWidget>(Info.Widget);
        if(LargeMapWidget != nullptr)
        {
            UE_LOG(n"LogNeonMap",ELogVerbosity::Log,"Script listened for ESC to close UI event");
            CloseLargeMap();
        }
    }

    UFUNCTION()
    void OnPlayerAttacked(FGameplayTag Channel,const FLyraVerbMessage& Message)
    {
        // 由于中毒Buff，11月CE版本临时屏蔽受击关闭大地图   TODO ：重新打开大地图

        // ALyraCharacter Character = Cast<ALyraCharacter>(Message.Target);
        // if(IsValid(Character))
        // {
        //     ALyraCharacter Owner = Cast<ALyraCharacter>(GetOwner());
        //     if(IsValid(Owner) && Owner == Character)
        //     {
        //         if(LargeMap.Get() != nullptr)
        //         {
        //             if(bOpenLargeMap)
        //             {
        //                 CloseLargeMap();
        //                 UE_LOG(n"LogNeonMap",ELogVerbosity::Log,"Player was Attacked, Close LargeMap");
        //             }
        //         }
        //     }
        // }
    }

    UFUNCTION()
    void ControlLargeMap()
    {
        if(LargeMap.Get() != nullptr)
        {
            if(bOpenLargeMap)
            {
                CloseLargeMap();
            }
            else
            {
                OpenLargeMap();
            }
        }
        else
        {
            TArray<AActor> Actors;
            Gameplay::GetAllActorsOfClass(ANeonLargeMap,Actors);
            if(Actors.Num()>0)
            {
                ANeonLargeMap Map = Cast<ANeonLargeMap>(Actors[0]);
                if(Map == nullptr)
                {
                    UE_LOG(n"LogNeonMap",ELogVerbosity::Log,"Not Found BP_LargeMap in Level");
                }
                LargeMap = Map;
                if(bOpenLargeMap)
                {
                    CloseLargeMap();
                }
                else
                {
                    OpenLargeMap();
                }
            }
        }
    }


    UFUNCTION()
    void OpenLargeMap()
    {
        if(OwnerCharacter.IsValid_())
        {
            ULyraAbilitySystemComponent ASC = OwnerCharacter.GetLyraAbilitySystemComponent();
            bOpenLargeMap = ASC.TryActivateAbilityByClass(LargeMapGAClass);
            UE_LOG(n"LogNeonMap",ELogVerbosity::Log,f"Open LargeMap Success: {bOpenLargeMap}");
        }
    }


    void CloseLargeMap()
    {
        if(OwnerCharacter.IsValid_())
        {
            bOpenLargeMap = false;
            ULyraAbilitySystemComponent ASC = OwnerCharacter.GetLyraAbilitySystemComponent();
            ASC.CancelAbility(LargeMapGAClass);
            UE_LOG(n"LogNeonMap",ELogVerbosity::Log,"Close LargeMap");
        }
    }


    //玩家地图标点
    UFUNCTION(Server)
    void Server_AddPlayerMarker(const FNeonPlayerMapMarkerData MarkerData)
    {
        if(MapComponent != nullptr)
        {
            MapComponent.AddOrUpdatePlayerMarker(MarkerData);
        }
    }

    UFUNCTION(Server)
    void Server_RemovePlayerMarker(int64 PlayerUID)
    {
        if(MapComponent != nullptr)
        {
            MapComponent.RemovePlayerMarker(PlayerUID);
        }
    }


}