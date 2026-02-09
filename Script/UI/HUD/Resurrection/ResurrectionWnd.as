// Pair of widgets used to represent a single entry in list + map.
struct FResurrectionEntryButtons
{
    UCommonButtonBase ListButton;
    UCommonButtonBase MapButton;
}


class UResurrectionWnd : UWndBase
{

    UResurrectionWidget ResurrectionWidget;

    // 选择队友作为复活依据的时间
    FGameplayMessageListenerHandle SelectTeammatePointHandle;

    //大地图相关
    TWeakObjectPtr<UNeonResurrectionManager> ResurrectionManager;

    // Unified entry state.
    TArray<FResurrectionEntry> Entries;
    TMap<TWeakObjectPtr<AActor>, int32> EntryIndexMap;
    TMap<TWeakObjectPtr<AActor>, FResurrectionViewState> ViewStates;

    // Runtime button tracking (list + map) keyed by entry actor.
    TMap<TWeakObjectPtr<AActor>, FResurrectionEntryButtons> EntryButtons;
    TMap<UCommonButtonBase, TWeakObjectPtr<AActor>> MapButtonToEntryKey;

    FGameplayTag CurrrentReSpawnChannel;
    FLyraVerbMessage CurrentReSpawnPayload;

    UFUNCTION(BlueprintOverride)
    void OnCreated()
    {
        ResurrectionWidget = Cast<UResurrectionWidget>(UMGWidget);
        if (IsValid(ResurrectionWidget.TeammateButtonList))
       {
           ResurrectionWidget.TeammateButtonList.OnEntryCreated.AddUFunction(this, n"OnEntryCreated");
           ResurrectionWidget.TeammateButtonList.OnEntryClicked.AddUFunction(this, n"OnEntryClicked");
           ResurrectionWidget.TeammateButtonList.OnEntryHovered.AddUFunction(this, n"OnEntryHovered");
       }
       SetResurrectMap();
    }

    UFUNCTION(BlueprintOverride)
    void OnPreDestroy()
    {
        if (IsValid(ResurrectionWidget.TeammateButtonList))
        {
            ResurrectionWidget.TeammateButtonList.OnEntryCreated.Unbind(this, n"OnEntryCreated");
            ResurrectionWidget.TeammateButtonList.OnEntryClicked.Unbind(this, n"OnEntryClicked");
            ResurrectionWidget.TeammateButtonList.OnEntryHovered.Unbind(this, n"OnEntryHovered");
        }

       ClearEntryButtons();
    }

    UFUNCTION(BlueprintOverride)
    void OnShow()
    {
        ResetHUDValue();
        BindPossessedDelegate(true);
        BindResurrectionMap();

        if(CurrrentReSpawnChannel == GameplayTags::Event_Respawn_SelectTeammatePoint)
        {
            StartSelectTeammatePointEvent(CurrrentReSpawnChannel, CurrentReSpawnPayload);
        }
        else
        {
            WPStreamingLoad(CurrrentReSpawnChannel, CurrentReSpawnPayload);
        }

    }

    UFUNCTION(BlueprintOverride)
    void OnHide()
    {
        ResetHUDValue();
        BindPossessedDelegate(false);
        UnbindResurrectionMap();
    }


    void BindPossessedDelegate(bool bBind)
    {
        APlayerController PlayerController = ResurrectionWidget.GetOwningPlayer();
        if (!IsValid(PlayerController))
        {
            return;
        }

        if (bBind)
        {
            PlayerController.OnPossessedPawnChanged.AddUFunction(this, n"OnPossessedPawnChangedEvent");
        }
        else
        {
            PlayerController.OnPossessedPawnChanged.Unbind(this, n"OnPossessedPawnChangedEvent");
        }
    }

    void BindResurrectionMap()
    {
        if(ResurrectionManager.Get() == nullptr)
        {
            return;
        }

        ResurrectionManager.Get().OnResurrectionStateChanged.AddUFunction(this, n"HandlePlayerStatesChanged");
        ResurrectionManager.Get().OnResurrectionStateChangedForCC.AddUFunction(this, n"HandleCommandCenterStateChanged");

        ResurrectionManager.Get().StartCapture();
    }

    void UnbindResurrectionMap()
    {
        if(ResurrectionManager.Get() == nullptr)
        {
            return;
        }

        ResurrectionManager.Get().OnResurrectionStateChanged.Unbind(this, n"HandlePlayerStatesChanged");
        ResurrectionManager.Get().OnResurrectionStateChangedForCC.Unbind(this, n"HandleCommandCenterStateChanged");
        ResurrectionManager.Get().StopCapture();
    }

    // 加载地块
    void WPStreamingLoad(FGameplayTag Channel, const FLyraVerbMessage& Payload)
    {   
        ResurrectionWidget.ResurrectionMap.SetVisibility(ESlateVisibility::Collapsed);
        ResurrectionWidget.TxtTimeTitle.SetVisibility(ESlateVisibility::Collapsed);
        ResurrectionWidget.TxtTimeTitle_1.SetVisibility(ESlateVisibility::SelfHitTestInvisible);
        ResurrectionWidget.TxtTimeTitle_1.SetText(FText::FromString("加载中..."));
    }

    // 等待五秒后开始选择队友复活点
    UFUNCTION()
    void StartSelectTeammatePointEvent(FGameplayTag Channel, const FLyraVerbMessage& Payload)
    {   
        ResurrectionWidget.ResurrectionMap.SetVisibility(ESlateVisibility::SelfHitTestInvisible);
        ResurrectionWidget.TxtTimeTitle.SetVisibility(ESlateVisibility::SelfHitTestInvisible);
        ResurrectionWidget.TxtTimeTitle_1.SetVisibility(ESlateVisibility::Collapsed);
        ResurrectionWidget.CountdownTimer.StartCountdown(30, 1.0f);
    }

    // 初始化复活HUD数据, 五秒之后
    void ResetHUDValue()
    {
        Entries.Empty();
        EntryIndexMap.Empty();
        ViewStates.Empty();
        ClearEntryButtons();
        if (IsValid(ResurrectionWidget.TeammateButtonList))
        {
            ResurrectionWidget.TeammateButtonList.ClearEntries();
        }
        ResurrectionWidget.TxtTimeTitle.SetVisibility(ESlateVisibility::Collapsed);
        ResurrectionWidget.TxtTimeTitle_1.SetVisibility(ESlateVisibility::Collapsed);
    }

    // Randomly choose a teammate state (excluding self) for fallback selection
    TWeakObjectPtr<ALyraPlayerState> PickRandomTeammateState()
    {
        ALyraPlayerState LPState = Cast<ALyraPlayerState>(ResurrectionWidget.GetOwningPlayer().PlayerState);
        if(!IsValid(LPState)) return nullptr;

        TArray<TWeakObjectPtr<ALyraPlayerState>> Candidates;
        for (auto& Entry : Entries)
        {
            ALyraPlayerState PlayerState = Cast<ALyraPlayerState>(Entry.EntryActor.Get());
            if (!IsValid(PlayerState))
            {
                continue;
            }

            if (PlayerState == LPState)
            {
                continue;
            }

            if (Entry.bEnabled)
            {
                Candidates.Add(PlayerState);
            }
        }

        if (Candidates.Num() <= 0)
        {
            return nullptr;
        }

        int32 Index = Math::RandRange(0, Candidates.Num() - 1);
        return Candidates[Index];
    }

    // 30s 倒计时结束后，TODO yk 优先选择随机CommandCenter复活，之后会随机选择队友复活
    UFUNCTION()
    void OnSelectTeammateTimeout()
    {
        TWeakObjectPtr<ALyraPlayerState> TargetState = PickRandomTeammateState();
        if (TargetState.IsValid())
        {
            SendSelectPlayerState(TargetState);
            return;
        }

    }

    // 初始化，玩家掉线重连才会调用 TODO：断线重连
    void RebuildEntries()
    {
        ClearEntryButtons();
        Entries.Empty();
        EntryIndexMap.Empty();

        TArray<FNeonButtonListEntry> ButtonEntries;
        ALyraPlayerState LPState = Cast<ALyraPlayerState>(ResurrectionWidget.GetOwningPlayer().PlayerState);

        // Command centers first, then players for ordering.
        AddEntriesByFilter(ButtonEntries, LPState, true);
        AddEntriesByFilter(ButtonEntries, LPState, false);

        if (IsValid(ResurrectionWidget.TeammateButtonList))
        {
            ResurrectionWidget.TeammateButtonList.SetEntries(ButtonEntries);
        }
    }

    void AddEntriesByFilter(TArray<FNeonButtonListEntry>& ButtonEntries, ALyraPlayerState OwnerState, bool bCommandCenter)
    {
        for (auto& Pair : ViewStates)
        {
            FResurrectionEntry Entry;
            if (BuildEntryFromViewState(Pair.GetValue(), OwnerState, bCommandCenter, Entry))
            {
                AddEntry(ButtonEntries, Entry);
            }
        }
    }

    bool BuildEntryFromViewState(const FResurrectionViewState& State, ALyraPlayerState OwnerState, bool bCommandCenterPass, FResurrectionEntry& OutEntry) const
    {
        AActor EntryActor = State.Actor.Get();
        if (!IsValid(EntryActor))
        {
            return false;
        }

        ALyraPlayerState PlayerState = Cast<ALyraPlayerState>(EntryActor);
        if (IsValid(PlayerState))
        {
            if (bCommandCenterPass)
            {
                return false;
            }
            if (IsValid(OwnerState) && PlayerState == OwnerState)
            {
                return false;
            }

            OutEntry.Label = FText::FromString(PlayerState.GetPlayerName());
        }
        else
        {
            ANeonCommandCenterAS CC = Cast<ANeonCommandCenterAS>(EntryActor);
            if (!IsValid(CC))
            {
                return false;
            }

            if (!bCommandCenterPass)
            {
                return false;
            }
            OutEntry.Label = State.DisplayName.IsNone() ? FText::FromString(CC.GetName().ToString()) : FText::FromName(State.DisplayName);
        }

        OutEntry.EntryActor = EntryActor;
        OutEntry.bVisible = !State.bCollapsed;
        OutEntry.bEnabled = State.bEnabled;
        OutEntry.MapPosition = State.ScreenPosition;
        return true;
    }

    void AddEntry(TArray<FNeonButtonListEntry>& ButtonEntries, const FResurrectionEntry& Entry)
    {
        TWeakObjectPtr<AActor> Key = Entry.EntryActor;
        if (!Key.IsValid())
        {
            return;
        }

        Entries.Add(Entry);
        int32 Index = Entries.Num() - 1;
        EntryIndexMap.FindOrAdd(Key) = Index;

        FNeonButtonListEntry ListEntry;
        ListEntry.ButtonId = BuildButtonId(Entry);
        ListEntry.ButtonText = Entry.Label;
        ListEntry.PayloadActor = Key.Get();
        if (Cast<ANeonCommandCenterAS>(Key.Get()) != nullptr && ResurrectionWidget.CommandCenterEntryButtonClass.IsValid())
        {
            ListEntry.ButtonClass = ResurrectionWidget.CommandCenterEntryButtonClass;
        }
        ButtonEntries.Add(ListEntry);
    }

    FName BuildButtonId(const FResurrectionEntry& Entry) const
    {
        if (Entry.EntryActor.IsValid())
        {
            return FName(Entry.EntryActor.Get().GetName());
        }
        return FName("Entry");
    }

    bool FindEntryByPayload(AActor Payload, FResurrectionEntry& OutEntry) const
    {
        if (!IsValid(Payload))
        {
            return false;
        }

        TWeakObjectPtr<AActor> Key = Payload;
        int32 Index;
        if (EntryIndexMap.Find(Key, Index) && Entries.IsValidIndex(Index))
        {
            OutEntry = Entries[Index];
            return true;
        }

        // Allow character payload to resolve to player state.
        ALyraCharacter Character = Cast<ALyraCharacter>(Payload);
        if (IsValid(Character))
        {
            return FindEntryByKey(Character.GetLyraPlayerState(), OutEntry);
        }

        return false;
    }

    bool FindEntryByKey(TWeakObjectPtr<AActor> Key, FResurrectionEntry& OutEntry) const
    {
        int32 Index;
        if (!EntryIndexMap.Find(Key, Index) || !Entries.IsValidIndex(Index))
        {
            return false;
        }

        OutEntry = Entries[Index];
        return true;
    }

    // 通过Entry更新Button状态
    void ApplyEntryStateToListButton(const FResurrectionEntry& Entry, UCommonButtonBase Button)
    {
        if (!IsValid(Button))
        {
            return;
        }

        bool bVisible = Entry.bVisible;
        bool bEnabled = Entry.bEnabled && bVisible;
        Button.SetVisibility(bVisible ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
        Button.SetIsEnabled(bEnabled);

        UNeonButtonBase NeonButton = Cast<UNeonButtonBase>(Button);
        if (IsValid(NeonButton))
        {
            NeonButton.SetButtonText(Entry.Label);
        }
    }

    void ApplyEntryStateToMapButton(const FResurrectionEntry& Entry, UCommonButtonBase Button)
    {
        if (!IsValid(Button))
        {
            return;
        }

        bool bVisible = Entry.bVisible;
        bool bEnabled = Entry.bEnabled && bVisible;
        Button.SetVisibility(bVisible ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
        Button.SetIsEnabled(bEnabled);
        Button.SetRenderTranslation(Entry.MapPosition);
    }

    void ApplyEntryStateToButtons(const FResurrectionEntry& Entry, TWeakObjectPtr<AActor> EntryKey)
    {
        FResurrectionEntryButtons Buttons;
        if (!EntryButtons.Find(EntryKey, Buttons))
        {
            return;
        }

        ApplyEntryStateToListButton(Entry, Buttons.ListButton);
        ApplyEntryStateToMapButton(Entry, Buttons.MapButton);
    }

    bool TryGetEntryKeyFromButton(UCommonButtonBase Button, const TMap<UCommonButtonBase, TWeakObjectPtr<AActor>>& InMap, TWeakObjectPtr<AActor>& OutKey) const
    {
        return InMap.Find(Button, OutKey);
    }

    UFUNCTION()
    void OnEntryCreated(AActor Payload, UCommonButtonBase Button)
    {
        FResurrectionEntry Entry;
        if (!FindEntryByPayload(Payload, Entry))
        {
            return;
        }

        TWeakObjectPtr<AActor> Key = Entry.EntryActor;
        if (!Key.IsValid() || !IsValid(Button))
        {
            return;
        }

        FResurrectionEntryButtons& Buttons = EntryButtons.FindOrAdd(Key);
        Buttons.ListButton = Button;
        ApplyEntryStateToListButton(Entry, Button);

        UCommonButtonBase MapButton = EnsureMapButton(Entry);
        Buttons.MapButton = MapButton;
        ApplyEntryStateToMapButton(Entry, MapButton);
    }

    UFUNCTION()
    void OnEntryClicked(AActor Payload, UCommonButtonBase Button)
    {
        HandleEntryClicked(Payload);
    }

    // List button hover, do not use select mode
    UFUNCTION()
    void OnEntryHovered(AActor Payload, UCommonButtonBase Button, bool bIsHover)
    {
        HandleEntryHover(Payload, bIsHover, true);
    }

    // Map button hovered, use select mode temporarily TODO YK
    UFUNCTION()
    void OnMapButtonHovered(UCommonButtonBase Button)
    {
        TWeakObjectPtr<AActor> Key;
        if (!TryGetEntryKeyFromButton(Button, MapButtonToEntryKey, Key))
        {
            return;
        }
        HandleEntryHover(Key, true);
    }

    UFUNCTION()
    void OnMapButtonUnhovered(UCommonButtonBase Button)
    {
        TWeakObjectPtr<AActor> Key;
        if (!TryGetEntryKeyFromButton(Button, MapButtonToEntryKey, Key))
        {
            return;
        }
        HandleEntryHover(Key, false);
    }

    UFUNCTION()
    void OnMapButtonClicked(UCommonButtonBase Button)
    {
        TWeakObjectPtr<AActor> Key;
        if (!TryGetEntryKeyFromButton(Button, MapButtonToEntryKey, Key))
        {
            return;
        }
        HandleEntryClicked(Key);
    }

    // List button entry hovered
    void HandleEntryHover(TWeakObjectPtr<AActor> EntryKey, bool bHover, bool bMarkerOnly = false)
    {
        FResurrectionEntry Entry;
        if (!FindEntryByKey(EntryKey, Entry))
        {
            return;
        }
        
        if (!bMarkerOnly) HighlightEntryVisuals(Entry, bHover);
        HighlightMapMarkerVisuals(Entry, bHover);
    }

    // List button entry clicked
    void HandleEntryClicked(TWeakObjectPtr<AActor> EntryKey)
    {
        FResurrectionEntry Entry;
        if (!FindEntryByKey(EntryKey, Entry))
        {
            return;
        }

        HandleActorClicked(Entry.EntryActor);
    }

    void HandleActorClicked(TWeakObjectPtr<AActor> EntryActor)
    {
        if (!EntryActor.IsValid())
        {
            return;
        }
        // TODO yk 同样的复活逻辑
        ALyraPlayerState PlayerState = Cast<ALyraPlayerState>(EntryActor.Get());
        if (IsValid(PlayerState))
        {
            SendSelectPlayerState(PlayerState);
            return;
        }

        ANeonCommandCenterAS CC = Cast<ANeonCommandCenterAS>(EntryActor.Get());
        if (IsValid(CC))
        {
            ExecuteCCClick(CC);
        }
    }

    // List Entry button hover visual
    void HighlightEntryVisuals(const FResurrectionEntry& Entry, bool bHover)
    {
        TWeakObjectPtr<AActor> Key = Entry.EntryActor;

        FResurrectionEntryButtons Buttons;
        if (EntryButtons.Find(Key, Buttons))
        {
            UNeonButtonBase NeonButton = Cast<UNeonButtonBase>(Buttons.ListButton);
            if (IsValid(NeonButton))
            {
                NeonButton.SetHoverVisuals(bHover);
            }
        }
    }

    void HighlightMapMarkerVisuals(const FResurrectionEntry& Entry, bool bHover)
    {
        if (ResurrectionManager.Get() == nullptr || !Entry.EntryActor.IsValid())
        {
            return;
        }

        ALyraPlayerState PlayerState = Cast<ALyraPlayerState>(Entry.EntryActor.Get());
        if (IsValid(PlayerState))
        {
            if (bHover)
            {
                ResurrectionManager.Get().SelectedTeamMate(PlayerState);
            }
            else
            {
                ResurrectionManager.Get().UnSelectedTeamMate(PlayerState);
            }
            return;
        }

        ANeonCommandCenterAS CC = Cast<ANeonCommandCenterAS>(Entry.EntryActor.Get());
        if (IsValid(CC))
        {
            if (bHover)
            {
                ResurrectionManager.Get().HoverCommandCenter(CC);
            }
            else
            {
                ResurrectionManager.Get().UnhoverCommandCenter(CC);
            }
        }
    }

    UCommonButtonBase EnsureMapButton(const FResurrectionEntry& Entry)
    {
        TWeakObjectPtr<AActor> Key = Entry.EntryActor;
        if (!Key.IsValid())
        {
            return nullptr;
        }

        FResurrectionEntryButtons& Buttons = EntryButtons.FindOrAdd(Key);
        if (IsValid(Buttons.MapButton))
        {
            return Buttons.MapButton;
        }

        bool bIsPlayer = Cast<ALyraPlayerState>(Key.Get()) != nullptr;
        TSubclassOf<UCommonButtonBase> ButtonClass = bIsPlayer ? ResurrectionWidget.TeammateMapButtonClass : ResurrectionWidget.CCMapButtonClass;
        if (!ButtonClass.IsValid() || !IsValid(ResurrectionWidget.ResurrectionMap))
        {
            return nullptr;
        }

        UCommonButtonBase NewButton = Cast<UCommonButtonBase>(WidgetBlueprint::CreateWidget(ButtonClass, ResurrectionWidget.GetOwningPlayer()));
        if (!IsValid(NewButton))
        {
            return nullptr;
        }

        UCanvasPanelSlot CanvasSlot = Cast<UCanvasPanelSlot>(ResurrectionWidget.ResurrectionMap.AddChild(NewButton));
        if (IsValid(CanvasSlot))
        {
            CanvasSlot.SetAutoSize(true);
            CanvasSlot.SetZOrder(2);
            CanvasSlot.SetAlignment(FVector2D(0.5f, 0.5f));
            CanvasSlot.SetAnchors(FAnchors(0.5f, 0.5f, 0.5f, 0.5f));
        }

        NewButton.OnButtonBaseHovered.AddUFunction(this, n"OnMapButtonHovered");
        NewButton.OnButtonBaseUnhovered.AddUFunction(this, n"OnMapButtonUnhovered");
        NewButton.OnButtonBaseClicked.AddUFunction(this, n"OnMapButtonClicked");
        NewButton.SetVisibility(ESlateVisibility::Visible);

        Buttons.MapButton = NewButton;
        MapButtonToEntryKey.FindOrAdd(NewButton) = Key;
        return NewButton;
    }

    void ClearEntryButtons()
    {
        for (auto& Pair : EntryButtons)
        {
            FResurrectionEntryButtons Buttons = Pair.GetValue();
            if (IsValid(Buttons.MapButton))
            {
                Buttons.MapButton.OnButtonBaseHovered.Unbind(this, n"OnMapButtonHovered");
                Buttons.MapButton.OnButtonBaseUnhovered.Unbind(this, n"OnMapButtonUnhovered");
                Buttons.MapButton.OnButtonBaseClicked.Unbind(this, n"OnMapButtonClicked");
                Buttons.MapButton.RemoveFromParent();
            }
        }

        EntryButtons.Empty();
        MapButtonToEntryKey.Empty();
    }


    void SendSelectPlayerState(TWeakObjectPtr<ALyraPlayerState> PlayerState)
    {
        if(!PlayerState.IsValid()) return;
        ALyraPlayerController PlayerController =  Cast<ALyraPlayerController>(ResurrectionWidget.GetOwningPlayer());
        if(!IsValid(PlayerController)) return;
        UNeonPlayerRespawnComponent PlayerRespawnComponent =  PlayerController.GetComponentByClass(UNeonPlayerRespawnComponent);
        if(!IsValid(PlayerRespawnComponent)) return;

        // Convert to UID for the respawn component; UI stores only state references.
        PlayerRespawnComponent.SetSelectTeammatePlayerUID(PlayerState.Get().GetPlayerUID());
        Log(n"LogNeonBase", "PlayerRespawnComponent SetSelectTeammatePlayerUID");

        Hide();
    }

    // 设置复活大地图
    void SetResurrectMap()
    {
        if(ResurrectionManager.Get() != nullptr) return;
        TArray<AActor> Actors;
        Gameplay::GetAllActorsOfClass(ANeonLargeMap,Actors);
        if(Actors.Num()>0)
        {
            ANeonLargeMap Map = Cast<ANeonLargeMap>(Actors[0]);
            if(Map == nullptr)
            {
                Log(n"LogNeonMap","Not Found ANeonLargeMap in Level");
            }
            ResurrectionManager = Map.ResurrectionMgr;
        }
    }

    // 玩家控制的Pawn变化时，关闭复活选择界面
    UFUNCTION()
    void OnPossessedPawnChangedEvent(APawn OldPawn,  APawn NewPawn)
    {
        if(!IsValid(NewPawn)) return;
        
        Hide();  
    } 

// #region State Handlers
    // Only trigger a full rebuild when there is CC not tracked.
    UFUNCTION()
    void HandleCommandCenterStateChanged(const TArray<FResurrectionViewState>& States)
    {
        TArray<TWeakObjectPtr<AActor>> SeenKeys;
        bool bNeedsRebuild = false;
        for (auto State : States)
        {
            ANeonCommandCenterAS CC = Cast<ANeonCommandCenterAS>(State.Actor.Get());
            if (!IsValid(CC))
            {
                continue;
            }

            SeenKeys.Add(CC);
            bNeedsRebuild = UpdateEntryState(State) || bNeedsRebuild;
        }

        ApplyMissingEntryFallbacks(true, SeenKeys);
        if (bNeedsRebuild)
        {
            RebuildEntries();
        }
    }

    UFUNCTION()
    void HandlePlayerStatesChanged(const TArray<FResurrectionViewState>& States)
    {
        TArray<TWeakObjectPtr<AActor>> SeenKeys;
        bool bNeedsRebuild = false;
        for (auto State : States)
        {
            ALyraPlayerState PlayerState = Cast<ALyraPlayerState>(State.Actor.Get());
            if (!IsValid(PlayerState))
            {
                continue;
            }

            SeenKeys.Add(PlayerState);
            bNeedsRebuild = UpdateEntryState(State) || bNeedsRebuild;
        }

        ApplyMissingEntryFallbacks(false, SeenKeys);
        if (bNeedsRebuild)
        {
            RebuildEntries();
        }
    }

    bool UpdateEntryState(const FResurrectionViewState& State)
    {
        AActor EntryActor = State.Actor.Get();
        if (!IsValid(EntryActor))
        {
            return false;
        }

        TWeakObjectPtr<AActor> EntryKey = EntryActor;
        ViewStates.FindOrAdd(EntryKey) = State;

        int32 Index;
        if (EntryIndexMap.Find(EntryKey, Index) && Entries.IsValidIndex(Index))
        {
            ApplyStateToEntry(State, Entries[Index]);
            ApplyEntryStateToButtons(Entries[Index], EntryKey);
        }
        else
        {
            return true;
        }

        return false;
    }

    void ApplyStateToEntry(const FResurrectionViewState& State, FResurrectionEntry& Entry)
    {
        Entry.bEnabled = State.bEnabled;
        Entry.bVisible = !State.bCollapsed;
        Entry.MapPosition = State.ScreenPosition;
        Entry.EntryActor = State.Actor;

        AActor EntryActor = State.Actor.Get();
        ALyraPlayerState PlayerState = Cast<ALyraPlayerState>(EntryActor);
        if (IsValid(PlayerState))
        {
            Entry.Label = FText::FromString(PlayerState.GetPlayerName());
        }
        else
        {
            ANeonCommandCenterAS CC = Cast<ANeonCommandCenterAS>(EntryActor);
            if (IsValid(CC))
            {
                Entry.Label = State.DisplayName.IsNone() ? FText::FromString(CC.GetName().ToString()) : FText::FromName(State.DisplayName);
            }
        }
    }

    void ApplyMissingEntryFallbacks(bool bCommandCenter, const TArray<TWeakObjectPtr<AActor>>& SeenKeys)
    {
        for (auto& Pair : ViewStates)
        {
            TWeakObjectPtr<AActor> Key = Pair.GetKey();
            AActor Actor = Key.Get();
            if (!IsValid(Actor))
            {
                continue;
            }

            bool bMatchesType = bCommandCenter ? Cast<ANeonCommandCenterAS>(Actor) != nullptr : Cast<ALyraPlayerState>(Actor) != nullptr;
            if (!bMatchesType)
            {
                continue;
            }

            if (!SeenKeys.Contains(Key))
            {
                FResurrectionViewState& State = Pair.GetValue();
                if (bCommandCenter)
                {
                    State.bCollapsed = true;
                    State.bEnabled = false;
                }
                else
                {
                    State.bEnabled = false;
                }

                int32 Index;
                if (EntryIndexMap.Find(Key, Index) && Entries.IsValidIndex(Index))
                {
                    ApplyStateToEntry(State, Entries[Index]);
                    ApplyEntryStateToButtons(Entries[Index], Key);
                }

            }
        }
    }

    // Map button click bridge: reuse list button's click logic.
    void ExecuteCCClick(ANeonCommandCenterAS CC)
    {
        if (!IsValid(CC))
        {
            return;
        }

        UNeonPlayerRespawnComponent PlayerRespawnComponent = ResurrectionWidget.GetOwningPlayer().GetComponentByClass(UNeonPlayerRespawnComponent);
        if (!IsValid(PlayerRespawnComponent))
        {
            return;
        }
        PlayerRespawnComponent.ServerSetForcedSpawnActorAndRespawn(CC);
    }

// #endregion 

}
