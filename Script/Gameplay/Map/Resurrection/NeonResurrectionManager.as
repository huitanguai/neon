// View state shared with UI for both players and command centers.
struct FResurrectionViewState
{
    TWeakObjectPtr<AActor> Actor;
    FName DisplayName;
    FVector2D ScreenPosition = FVector2D::ZeroVector;
    bool bEnabled = true;
    bool bCollapsed = false; // for command centers; player buttons never collapse
}

event void FOnResurrectionStateChanged(const TArray<FResurrectionViewState>& States);


//负责复活地图的所有逻辑，避免与大地图耦合，但是使用大地图的SceneCapture组件进行渲染
class UNeonResurrectionManager : UObject
{
    TWeakObjectPtr<ANeonLargeMap> LargeMapActor;

    FTimerHandle TickTimerHandle;

    double MapSize = 200000.0f;

    double MapScale = 2000.0f;

    UPROPERTY(NotVisible,BlueprintReadOnly)
    UScriptNeonMapComponent MapComponent;

	TSubclassOf<AResurrectionMap_Point> ResurrectionPointClass;

	UPROPERTY(NotVisible)
	TMap<ALyraCharacter, AResurrectionMap_Point> PlayerResurrectionPoints;

    TWeakObjectPtr<UNeonPlayerRespawnComponent> RespawnComponentWeakPtr;

    bool bIsCaptureActive = false;

    FGameplayMessageListenerHandle PlayerOnDeathStartedHandle;

    //1004 E技能相关 Begin
    TSubclassOf<AResurrectionMap_CommandCenter> CommandCenterMarkerClass;

    // Active command center marker actors keyed by CC actor.
    UPROPERTY(NotVisible)
    TMap<ANeonCommandCenterAS, AResurrectionMap_CommandCenter> CommandCenterMarkers;

    // Shared cooldown readiness for all CC buttons.
    bool bCCReady = true;

    private FGameplayMessageListenerHandle CCCooldownHandle;
    // Cached CC states used to drive HUD via broadcast.
    TMap<ANeonCommandCenterAS, FResurrectionViewState> CommandCenterStates;

    FOnResurrectionStateChanged OnResurrectionStateChangedForCC;

    FOnResurrectionStateChanged OnResurrectionStateChanged;

    TMap<TWeakObjectPtr<ANeonCommandCenter>, int32> CommandCenterStatesIndexMap;

    private TArray<FGameplayMessageListenerHandle> MessageHandleList;

    //1004 E技能相关 End

    void Initialize(ANeonLargeMap InActor)
    {
        LargeMapActor = InActor;
        CommandCenterMarkerClass = InActor.CommandCenterMarkerClass;
        ResurrectionPointClass = InActor.ResurrectionPointClass;
        MapSize = InActor.MapSize;
        MapScale = InActor.MapScale;
        TickTimerHandle = System::SetTimerByName(this, n"TickTimer", 0.033f, true); //30FPS

        RegisterDeathListener();

    }

    void Deinitialize()
    {
        LargeMapActor = nullptr;
        System::ClearAndInvalidateTimerHandle(TickTimerHandle);
        UnregisterDeathListener();
    }


    UFUNCTION()
    void TickTimer()
    {
        //只在客户端更新
        if(Neon::IsClientOrStandalone(this))
        {
            if(IsValid(MapComponent))
            {
                UpdatePlayerPosition();
                BroadcastPlayerStates();
            }
            else
            {
                FindMapComponent();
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
    void UpdatePlayerPosition()
    {
        if (!IsValid(MapComponent))
        {
            return;
        }

        TArray<FNeonMapPlayerData> PlayerDatas = MapComponent.GetMapPlayerDatas();
        TArray<ALyraCharacter> LiveCharacters;
        LiveCharacters.Reserve(PlayerDatas.Num());

        for (FNeonMapPlayerData Data : PlayerDatas)
        {
            ALyraCharacter Character = Data.Player.Get();
            if(!IsValid(Character)) continue;
            LiveCharacters.Add(Character);
            FLinearColor PlayerColor = Data.PlayerColor;

            FNeonMapPlayerMovementData MovementData = MapComponent.GetMapPlayerMovementData(Character);
            double ScaleTeamMate = MapScale / MapSize;
            FVector TeamMateLoc = MovementData.Position * ScaleTeamMate;
            SpawnOrUpdatePlayerMarkers(Character, MovementData, PlayerColor, TeamMateLoc);

        }

    }

    void SpawnOrUpdatePlayerMarkers(ALyraCharacter Character, FNeonMapPlayerMovementData MovementData, FLinearColor PlayerColor, const FVector& RelativeLocation)
    {
        UpdateResurrectionPointActor(Character, RelativeLocation);
    }

    void UpdateResurrectionPointActor(ALyraCharacter Character, const FVector& RelativeLocation)
    {
        AResurrectionMap_Point Marker = nullptr;
        if (!PlayerResurrectionPoints.Find(Character, Marker) || !IsValid(Marker))
        {
            Marker = SpawnResurrectionPointMarker(Character);
        }

        if (!IsValid(Marker))
        {
            return;
        }

        Marker.SetActorRelativeLocation(RelativeLocation);
    }

    AResurrectionMap_Point SpawnResurrectionPointMarker(ALyraCharacter Character)
    {
        if (!IsValid(ResurrectionPointClass))
        {
            return nullptr;
        }

        AResurrectionMap_Point Marker = Cast<AResurrectionMap_Point>(SpawnActor(ResurrectionPointClass));
        if (!IsValid(Marker))
        {
            return nullptr;
        }

        Marker.AttachRootComponentTo(LargeMapActor.Get().RootComponent);
        Marker.SetActorRelativeLocation(FVector::ZeroVector);
        Marker.SetActorHiddenInGame(false);
        UpdateRenderActors(Marker, true);
        PlayerResurrectionPoints.Add(Character, Marker);
        return Marker;
    }

    void CleanupPlayerMarker(ALyraCharacter Character)
    {

        AResurrectionMap_Point RespawnMarker = nullptr;
        if (PlayerResurrectionPoints.Find(Character, RespawnMarker) && IsValid(RespawnMarker))
        {
            UpdateRenderActors(RespawnMarker, false);
            RespawnMarker.DestroyActor();
        }
        PlayerResurrectionPoints.Remove(Character);
    }

    void CleanupPlayerMarkers()
    {
        TArray<ALyraCharacter> PointCharacters;
        PlayerResurrectionPoints.GetKeys(PointCharacters);

        for (ALyraCharacter Character : PointCharacters)
        {
            CleanupPlayerMarker(Character);
        }

        PlayerResurrectionPoints.Empty();
    }

    // 要把Actor添加到SceneCapture的ShowOnlyActors列表中，不然不能显示
    UFUNCTION()
    void UpdateRenderActors(AActor Actor,bool bAdd)
    {
        if(!IsValid(LargeMapActor.Get()))
        {
            UE_LOG(n"LogNeonMap",ELogVerbosity::Warning,"UNeonResurrectionManager LargeMapActor is not valid, cannot update render actors.");
            return;
        }
        LargeMapActor.Get().GlobalUpdateRenderActors(Actor,bAdd,ENeonLargeMapRenderActorType::Resurrection);
    }

    void StartCapture()
    {
        if (bIsCaptureActive)
        {
            return;
        }

        LargeMapActor.Get().StartCapture(ENeonLargeMapRenderActorType::Resurrection);

        APlayerController PlayerController = Gameplay::GetPlayerController(0);
        RespawnComponentWeakPtr = PlayerController.GetComponentByClass(UNeonPlayerRespawnComponent);;
        bIsCaptureActive = true;

        CleanupPlayerMarkers();
        CleanupCommandCenterMarkers();
        BindCommandCenterEvents();
        SyncCommandCenterListFromSubsystem();

    }

    void StopCapture()
    {
        if (!bIsCaptureActive)
        {
            return;
        }

        RespawnComponentWeakPtr = nullptr;
        UnbindCommandCenterEvents();
        CommandCenterStates.Empty();
        CleanupCommandCenterMarkers();
        CleanupPlayerMarkers();

        bIsCaptureActive = false;
    }

    void SelectedTeamMate(ALyraPlayerState PlayerState)
    {
        if (!IsValid(PlayerState))
        {
            return;
        }

        SetTeamMateSelected(PlayerState, true);
    }

    void UnSelectedTeamMate(ALyraPlayerState PlayerState)
    {
        if (!IsValid(PlayerState))
        {
            return;
        }

        SetTeamMateSelected(PlayerState, false);
    }

    void SetTeamMateSelected(ALyraPlayerState PlayerState, bool bSelected)
    {
        for (auto& Pair : PlayerResurrectionPoints)
        {
            ALyraCharacter Character = Pair.GetKey();
            if (!IsValid(Character)) continue;
            ALyraPlayerState LyraPlayerState = Character.GetLyraPlayerState();
            if (!IsValid(LyraPlayerState) || LyraPlayerState.IsDeath()) continue;
            if (LyraPlayerState != PlayerState) continue;

            AResurrectionMap_Point ResurrectionPoint = Pair.GetValue();
            if (!IsValid(ResurrectionPoint)) continue;

            if (bSelected)
            {
                ResurrectionPoint.Selected();
            }
            else
            {
                ResurrectionPoint.Deselected();
            }
        }
    }

// #region CommandCenter

    // CC will update location only when its location changed
    void BindCommandCenterEvents()
    {
        UNeonCommandCenterSubsystem CommandCenterSubsystem = UNeonCommandCenterSubsystem::Get();
        if (!IsValid(CommandCenterSubsystem))
        {
            return;
        }

        CommandCenterSubsystem.OnCommandCenterActive.AddUFunction(this, n"OnCommandCenterActive");
        // Shared CC cooldown listener.
        CCCooldownHandle = UGameplayMessageSubsystem::Get().RegisterListener(GameplayTags::MessageTag_Ability_CommandCenterRespawn, this, n"OnCommandCenterRespawnCooldown", FLyraInteractionDurationMessage());
    }

    void UnbindCommandCenterEvents()
    {
        UNeonCommandCenterSubsystem CommandCenterSubsystem = UNeonCommandCenterSubsystem::Get();
        if (!IsValid(CommandCenterSubsystem))
        {
            return;
        }

        CommandCenterSubsystem.OnCommandCenterActive.Unbind(this, n"OnCommandCenterActive");
        UGameplayMessageSubsystem MessageSubsystem = UGameplayMessageSubsystem::Get();
        if (IsValid(MessageSubsystem))
        {
            MessageSubsystem.UnregisterListener(CCCooldownHandle);
        }
    }

    void CleanupCommandCenterMarkers()
    {
        for (TMapIterator<ANeonCommandCenterAS, AResurrectionMap_CommandCenter>& It : CommandCenterMarkers)
        {
            AResurrectionMap_CommandCenter Marker = It.GetValue();
            if (IsValid(Marker))
            {
                UpdateRenderActors(Marker, false);
                Marker.DestroyActor();
            }
        }

        CommandCenterMarkers.Empty();
    }

    FVector GetScaledMapLocation(const FVector& WorldLocation) const
    {
        double Scale = MapScale / MapSize;
        return WorldLocation * Scale;
    }

    void SyncCommandCenterListFromSubsystem()
    {
        UNeonCommandCenterSubsystem CommandCenterSubsystem = UNeonCommandCenterSubsystem::Get();
        if (!IsValid(CommandCenterSubsystem))
        {
            return;
        }

        RefreshCooldownFlag();

        auto ActiveCCs = CommandCenterSubsystem.GetAllActiveCommandCenters();
        int32 Index = 0;
        for (auto CC : ActiveCCs)
        {
            auto CCAS = Cast<ANeonCommandCenterAS>(CC);
            CommandCenterStatesIndexMap.Add(CC, Index);
            SpawnOrUpdateCCMarker(CCAS);
            UpsertCommandCenterState(CCAS, Index);
            Index++;
        }

        BroadcastCCStates();
    }

    // Update CC markers for active CC
    UFUNCTION()
    void OnCommandCenterActive(ANeonCommandCenter CC, bool bIsActive)
    {
        auto CCAS = Cast<ANeonCommandCenterAS>(CC);
        if (!IsValid(CC))
        {
            return;
        }

        if (!bIsActive)
        {
            RemoveCommandCenterMarker(CCAS);
            RemoveCommandCenterState(CCAS);
            BroadcastCCStates();
            return;
        }

        SpawnOrUpdateCCMarker(CCAS);
        int32 Index = 0;
        if (!CommandCenterStatesIndexMap.Find(CC, Index))
        {
            Index = CommandCenterStatesIndexMap.Num();
            CommandCenterStatesIndexMap.Add(CC, Index);
        }

        UpsertCommandCenterState(CCAS, Index);

        BroadcastCCStates();
    }
    // also update CC location
    void SpawnOrUpdateCCMarker(ANeonCommandCenterAS CC)
    {
        if (!IsValid(CC))
        {
            return;
        }

        if (!CommandCenterMarkers.Contains(CC))
        {
            SpawnCommandCenterMarker(CC);
        }
        else
        {
            UpdateCommandCenterMarkerLocation(CC);
        }
    }

    void SpawnCommandCenterMarker(ANeonCommandCenterAS CC)
    {
        if (!IsValid(CC))
        {
            return;
        }

        if (CommandCenterMarkers.Contains(CC))
        {
            return;
        }

        AResurrectionMap_CommandCenter Marker = Cast<AResurrectionMap_CommandCenter>(SpawnActor(CommandCenterMarkerClass));
        if (!IsValid(Marker))
        {
            return;
        }

        FVector MapLocation = GetScaledMapLocation(CC.GetActorLocation());

        Marker.AttachRootComponentTo(LargeMapActor.Get().RootComponent);
        Marker.SetActorRelativeLocation(MapLocation);
        Marker.SetActorHiddenInGame(false);
        UpdateRenderActors(Marker, true);
        CommandCenterMarkers.Add(CC, Marker);
    }

    void UpdateCommandCenterMarkerLocation(ANeonCommandCenterAS CC)
    {
        if (!IsValid(CC))
        {
            return;
        }

        AResurrectionMap_CommandCenter Marker = nullptr;
        if (!CommandCenterMarkers.Find(CC, Marker) || !IsValid(Marker))
        {
            return;
        }

        FVector RelativeLoc = GetScaledMapLocation(CC.GetActorLocation());
        Marker.SetActorRelativeLocation(RelativeLoc);
    }

    void RemoveCommandCenterMarker(ANeonCommandCenterAS CC)
    {
        AResurrectionMap_CommandCenter Marker = nullptr;
        if (!CommandCenterMarkers.Find(CC, Marker))
        {
            return;
        }

        if (IsValid(Marker))
        {
            UpdateRenderActors(Marker, false);
            Marker.DestroyActor();
        }

        CommandCenterMarkers.Remove(CC);
    }

    // Hover bridge from HUD CC buttons to markers.
    void HoverCommandCenter(ANeonCommandCenterAS CC)
    {
        AResurrectionMap_CommandCenter Marker = nullptr;
        if (CommandCenterMarkers.Find(CC, Marker) && IsValid(Marker))
        {
            Marker.SetSelected(true);
        }
    }

    void UnhoverCommandCenter(ANeonCommandCenterAS CC)
    {
        AResurrectionMap_CommandCenter Marker = nullptr;
        if (CommandCenterMarkers.Find(CC, Marker) && IsValid(Marker))
        {
            Marker.SetSelected(false);
        }
    }

    UFUNCTION()
    void OnCommandCenterRespawnCooldown(FGameplayTag Channel, const FLyraInteractionDurationMessage& Payload)
    {
        // Shared cooldown: ready when duration <= 0.
        bCCReady = Payload.Duration <= 0.f;
        UpdateCooldownOnStates();
        BroadcastCCStates();
    }

    void RefreshCooldownFlag()
    {
        bCCReady = true;
        UNeonPlayerRespawnComponent PlayerRespawnComp = RespawnComponentWeakPtr.Get();
        float32 TimeRemaining;
        if (IsValid(PlayerRespawnComp))
        {
            bCCReady = !PlayerRespawnComp.IsCCSpawnCooldown(TimeRemaining);
        }
    }

    // Check whether the owning player has free or paid respawn currency.
    bool HasRespawnCurrency() const
    {
        UNeonPlayerRespawnComponent RespawnComp = RespawnComponentWeakPtr.Get();
        if (!IsValid(RespawnComp))
        {
            return true; // fail open if we cannot resolve inventory
        }

        AController OwnerController = Cast<AController>(RespawnComp.GetOwner());
        if (!IsValid(OwnerController))
        {
            return true;
        }

        ALyraPlayerState PlayerState = Cast<ALyraPlayerState>(OwnerController.PlayerState);
        if (!IsValid(PlayerState))
        {
            return true;
        }

        ULyraInventoryManagerComponent InventoryComp = PlayerState.GetComponentByClass(ULyraInventoryManagerComponent);
        if (!IsValid(InventoryComp))
        {
            return true;
        }

        int32 FreeCount = InventoryComp.GetTotalItemCountByConfigID(RespawnComp.RespawnItemIDFree);
        int32 PaidCount = InventoryComp.GetTotalItemCountByConfigID(RespawnComp.RespawnItemID);
        return FreeCount > 0 || PaidCount > 0;
    }

    void UpdateCooldownOnStates()
    {
        for (auto& Pair : CommandCenterStates)
        {
            FResurrectionViewState& ViewState = Pair.GetValue();
            ViewState.bEnabled = bCCReady && !ViewState.bCollapsed;
        }
    }

    void UpsertCommandCenterState(ANeonCommandCenterAS CC, int32 Index)
    {
        if (!IsValid(CC))
        {
            return;
        }

        RefreshCooldownFlag();

        FResurrectionViewState& ViewState = CommandCenterStates.FindOrAdd(CC);
        ViewState.Actor = CC;
        if (Index <= 0)
        {
            ViewState.DisplayName = FName("指挥中心");
        }
        else
        {
            ViewState.DisplayName = FName("指挥中心 " + Index);
        }

        double WorldToPixelScale;
        ViewState.ScreenPosition = NeonMap::ProjectWorldToCaptureUI(LargeMapActor.Get().SceneCapture, CC.GetActorLocation(), MapScale, MapSize, WorldToPixelScale);
        ViewState.bCollapsed = false;
        ViewState.bEnabled = bCCReady;
    }

    void RemoveCommandCenterState(ANeonCommandCenterAS CC)
    {
        CommandCenterStates.Remove(CC);
    }

    void BroadcastCCStates()
    {
        TArray<FResurrectionViewState> States;
        States.Reserve(CommandCenterStates.Num());

        for (const auto& It : CommandCenterStates)
        {
            States.Add(It.GetValue());
        }

        OnResurrectionStateChangedForCC.Broadcast(States);
    }
// #endregion

    void RegisterDeathListener()
    {
        UGameplayMessageSubsystem GPM = UGameplayMessageSubsystem::Get();
        if (!IsValid(GPM))
        {
            return;
        }
        PlayerOnDeathStartedHandle = GPM.RegisterListener(GameplayTags::Event_Respawn_DeathStart, this, n"OnPlayerDeathStarted",FLyraVerbMessage());
    }

    void UnregisterDeathListener()
    {
        UGameplayMessageSubsystem MessageSubsystem = UGameplayMessageSubsystem::Get();
        if (IsValid(MessageSubsystem))
        {
            MessageSubsystem.UnregisterListener(PlayerOnDeathStartedHandle);
        }
        PlayerOnDeathStartedHandle = FGameplayMessageListenerHandle();
    }
    
    UFUNCTION()
    void OnPlayerDeathStarted(FGameplayTag Channel, const FLyraVerbMessage& Message)
    {
        ALyraCharacter LyraCharacter = Cast<ALyraCharacter>(Message.Instigator);
        if (!IsValid(LyraCharacter)) return;

        CleanupPlayerMarker(LyraCharacter);
        BroadcastPlayerStates();
    }

    void BroadcastPlayerStates()
    {
        if (!IsValid(MapComponent))
        {
            return;
        }

        TArray<FResurrectionViewState> States;
        TArray<FNeonMapPlayerData> PlayerDatas = MapComponent.GetMapPlayerDatas();
        States.Reserve(PlayerDatas.Num());

        // const bool bHasRespawnCurrency = HasRespawnCurrency();

        for (FNeonMapPlayerData Data : PlayerDatas)
        {
            ALyraCharacter Character = Data.Player.Get();
            if(!IsValid(Character)) continue;

            FNeonMapPlayerMovementData MovementData = MapComponent.GetMapPlayerMovementData(Character);
            ALyraPlayerState LyraPlayerState = Character.GetLyraPlayerState();
            if (!IsValid(LyraPlayerState)) continue;

            double WorldToPixelScale;
            FVector2D Position2D = NeonMap::ProjectWorldToCaptureUI(LargeMapActor.Get().SceneCapture, MovementData.Position, MapScale, MapSize, WorldToPixelScale);

            FResurrectionViewState ViewState;
            ViewState.Actor = LyraPlayerState;
            ViewState.DisplayName = FName(LyraPlayerState.GetPlayerName());
            ViewState.ScreenPosition = Position2D;
            ViewState.bEnabled = !LyraPlayerState.IsDeath();
            ViewState.bCollapsed = false;
            States.Add(ViewState);
        }

        OnResurrectionStateChanged.Broadcast(States);
    }

}