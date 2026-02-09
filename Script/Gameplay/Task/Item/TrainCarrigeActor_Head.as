event void FTrainCarriageHeadStateChanged(ATrainCarrigeActor_Head HeadActor, ETaskItemState OldState, ETaskItemState NewState, int32 HeadActorId);
event void FTrainCarriageAllPlayersBoarded(ATrainCarrigeActor_Head HeadActor, int32 HeadActorId);
class ATrainCarrigeActor_Head : ANeonScriptTrainCarriageBase
{
    UPROPERTY(Category = "任务|火车", DisplayName = "车头状态变化事件")
    FTrainCarriageHeadStateChanged OnHeadStateChanged;

    UPROPERTY(Category = "交互", DisplayName = "交互按键")
    FKey InteractKey = EKeys::F;

    UPROPERTY(Category = "交互", DisplayName = "交互距离(m)")
    float InteractDistance = 3.0f;

    UPROPERTY(Category = "任务|火车", DisplayName = "车头上车完成事件")
    FTrainCarriageAllPlayersBoarded OnAllPlayersBoarded;

    UPROPERTY(Category = "交互", DisplayName = "交互播放Sequence")
    TSoftObjectPtr<ULevelSequence> InteractSequence;

    UPROPERTY(Category = "交互", DisplayName = "客户端本地播放(测试用)")
    bool bClientLocalPlaySequenceForTest = false;

    UPROPERTY(Category = "交互", DisplayName = "服务端同步播放")
    bool bServerSyncPlaySequence = true;

    UPROPERTY(Category = "交互", DisplayName = "按玩家防连点间隔(秒)")
    float ServerInteractDebounceSeconds = 0.35f;

    UPROPERTY(Category = "交互", DisplayName = "最大可上车人数(<=0则用对局人数)")
    int32 MaxEvacPlayers = 0;

    UPROPERTY(BlueprintReadOnly, Replicated, Category = "交互", DisplayName = "已上车玩家UID")
    TArray<int64> BoardedPlayerUIDs;

    private bool bIsClient = false;
    private bool bIsNetClient = false;
    private int64 LocalLastPressTimeMs = 0;
    private TMap<int64, int64> LastInteractTimeMsByPlayer;
    private int32 CachedLocationActorId = 0;
    private bool bHasLastAppliedState = false;
    private ETaskItemState LastAppliedState = ETaskItemState::State1;
    private bool bHasLastNotifiedState = false;
    private ETaskItemState LastNotifiedState = ETaskItemState::State1;
    private bool bBuoyVisible = false;
    private FString BuoyActorKey;
    private TArray<FGameplayMessageListenerHandle> HandleList;

    UFUNCTION(BlueprintOverride)
    void BeginPlay()
    {
        bIsNetClient = Neon::ActorIsNetModeClient(this);
        bIsClient = Neon::IsClientOrStandalone(this);
        ULocationActorSubsystem LocationActorSubsystem = ULocationActorSubsystem::Get();
        if(LocationActorSubsystem != nullptr)
        {
            CachedLocationActorId = LocationActorSubsystem.GetActorLocationId(this);
        }
        Log(f"ATrainCarrigeActor_Head::BeginPlay bIsClient:{bIsClient} bIsNetClient:{bIsNetClient} ActorId:{ActorId} LocationActorId:{CachedLocationActorId}");

        if(!bIsNetClient)
        {
            UGameplayMessageSubsystem MessageSubsystem = UGameplayMessageSubsystem::Get();
            if(IsValid(MessageSubsystem))
            {
                HandleList.Add(MessageSubsystem.RegisterOuterLevelInstanceListener(this, GameplayTags::Event_StateTree_Item_General_ChangeState, this, n"OnChangeItemState", FTaskItemChangeStateMsgStruct()));
                HandleList.Add(MessageSubsystem.RegisterListener(GameplayTags::Event_StateTree_Item_General_ChangeState, this, n"OnChangeItemState", FTaskItemChangeStateMsgStruct()));
            }
            else
            {
                Warning(f"ATrainCarrigeActor_Head::BeginPlay GameplayMessageSubsystem invalid ActorId:{ActorId}");
            }
        }
        if(bIsClient)
        {
            TaskUtil::BindKey(this, n"KeyboardPress");
            BuoyActorKey = Neon::GetActorName(this);
            if(BuoyActorKey.IsEmpty())
            {
                BuoyActorKey = GetName().ToString();
            }
            SetBuoyVisible(ShouldShowBuoy());
        }
    }

    UFUNCTION(BlueprintOverride)
    void EndPlay(EEndPlayReason EndPlayReason)
    {
        if(bIsClient)
        {
            TaskUtil::UnBindKey(this, n"KeyboardPress");
            SetBuoyVisible(false);
        }

        if(!HandleList.IsEmpty())
        {
            UGameplayMessageSubsystem MessageSubsystem = UGameplayMessageSubsystem::Get();
            if(IsValid(MessageSubsystem))
            {
                for(auto It : HandleList)
                {
                    MessageSubsystem.UnregisterListener(It);
                }
            }
            HandleList.Empty();
        }
    }

    UFUNCTION()
    private void OnChangeItemState(FGameplayTag InTag, FTaskItemChangeStateMsgStruct InMsg)
    {
        if(bIsNetClient)
        {
            return;
        }

        int32 TargetId = InMsg.TaskItemActorId;
        if(TargetId != ActorId && (CachedLocationActorId <= 0 || TargetId != CachedLocationActorId))
        {
            return;
        }

        if(GetTaskItemState() == InMsg.NewState)
        {
            return;
        }

        if(bHasLastAppliedState && LastAppliedState == InMsg.NewState)
        {
            return;
        }
        bHasLastAppliedState = true;
        LastAppliedState = InMsg.NewState;

        Log(f"ATrainCarrigeActor_Head::OnChangeItemState ActorId:{ActorId} TargetId:{TargetId} NewState:{InMsg.NewState}");
        SetTaskItemState(InMsg.NewState);
    }

    UFUNCTION(BlueprintOverride)
    void OnStateChanged()
    {
        ETaskItemState NewState = GetTaskItemState();
        ETaskItemState OldState = bHasLastNotifiedState ? LastNotifiedState : NewState;
        bHasLastNotifiedState = true;
        LastNotifiedState = NewState;

        Log(f"ATrainCarrigeActor_Head::OnStateChanged ActorId:{ActorId} OldState:{OldState} NewState:{NewState} Net:{GetWorld().GetNetMode()}");
        OnHeadStateChanged.Broadcast(this, OldState, NewState, ActorId);
        SetBuoyVisible(ShouldShowBuoy());

        switch(GetTaskItemState())
        {
            //状态1是未进站，状态2是停靠期，状态3为有玩家上车，状态4是出站
            case ETaskItemState::State1:
                BoardedPlayerUIDs.Empty();
                LastInteractTimeMsByPlayer.Empty();
                break;
            case ETaskItemState::State2:
                BoardedPlayerUIDs.Empty();
                LastInteractTimeMsByPlayer.Empty();
                Log(f"ATrainCarrigeActor_Head::OnStateChanged State2");
                break;
            case ETaskItemState::State3:
                Log(f"ATrainCarrigeActor_Head::OnStateChanged State3");
                break;
            case ETaskItemState::State4:
                Log(f"ATrainCarrigeActor_Head::OnStateChanged State4");
                break;
            default:
                break;
        }
    }

    private void SetBuoyVisible(bool bVisible)
    {
        if(!bIsClient)
        {
            return;
        }

        if(bBuoyVisible == bVisible)
        {
            return;
        }
        bBuoyVisible = bVisible;

        if(BuoyActorKey.IsEmpty())
        {
            BuoyActorKey = Neon::GetActorName(this);
            if(BuoyActorKey.IsEmpty())
            {
                BuoyActorKey = GetName().ToString();
            }
        }

        if(bVisible)
        {
            TaskUtil::AddBuoyActor(BuoyActorKey, this);
        }
        else
        {
            TaskUtil::RemoveBuoyActor(BuoyActorKey);
        }

        Log(f"ATrainCarrigeActor_Head::SetBuoyVisible ActorId:{ActorId} Visible:{bVisible} Key:{BuoyActorKey}");
    }

    UFUNCTION()
    private void KeyboardPress(FKey InKey, EInputEvent InInputEvent)
    {
        if(!bIsClient)
        {
            return;
        }

        if(InInputEvent != EInputEvent::IE_Pressed || InKey != InteractKey)
        {
            return;
        }

        if(!CanLocalInteract())
        {
            return;
        }

        int64 LocalPlayerUID = TaskUtil::GetMyPlayerUID();
        FString SequencePath = InteractSequence.ToSoftObjectPath().ToString();
        if(bClientLocalPlaySequenceForTest)
        {
            if(!SequencePath.IsEmpty())
            {
                PlaySequenceLocal(SequencePath);
                Log(f"ATrainCarrigeActor_Head::KeyboardPress LocalPlayForTest ActorId:{ActorId} PlayerUID:{LocalPlayerUID} Sequence:{SequencePath}");
            }
            else
            {
                Warning(f"ATrainCarrigeActor_Head::KeyboardPress LocalPlayForTest SequencePath empty ActorId:{ActorId}");
            }
        }

        RequestInteract_Server(LocalPlayerUID);
    }

    private bool CanLocalInteract()
    {
        int64 LocalPlayerUID = TaskUtil::GetMyPlayerUID();
        if(LocalPlayerUID > 0 && IsPlayerBoarded(LocalPlayerUID))
        {
            return false;
        }

        ETaskItemState CurState = GetTaskItemState();
        if(CurState != ETaskItemState::State2 && CurState != ETaskItemState::State3)
        {
            return false;
        }

        if(HasReachedCapacity_Local())
        {
            return false;
        }

        int64 NowMs = TaskUtil::GetServerMillTime();
        if(NowMs > 0 && LocalLastPressTimeMs > 0 && NowMs - LocalLastPressTimeMs < 200)
        {
            return false;
        }
        LocalLastPressTimeMs = NowMs;

        ACharacter Character = Gameplay::GetPlayerCharacter(0);
        if(Character == nullptr)
        {
            return false;
        }

        if(InteractDistance > 0.0f)
        {
            float64 DistanceM = Character.GetActorLocation().Distance(GetActorLocation()) / 100.0f;
            if(DistanceM > InteractDistance)
            {
                return false;
            }
        }

        return true;
    }

    private bool ShouldShowBuoy() const
    {
        ETaskItemState CurState = GetTaskItemState();
        if(CurState != ETaskItemState::State2 && CurState != ETaskItemState::State3)
        {
            return false;
        }
        return !HasReachedCapacity_Local();
    }

    private bool HasReachedCapacity_Local() const
    {
        int32 Capacity = GetEvacCapacity_Local();
        if(Capacity <= 0)
        {
            return false;
        }
        return BoardedPlayerUIDs.Num() >= Capacity;
    }

    private int32 GetEvacCapacity_Local() const
    {
        int32 PlayerCount = GetCurrentMatchHumanPlayerCount_Local();
        int32 Capacity = (MaxEvacPlayers > 0) ? MaxEvacPlayers : PlayerCount;
        if(Capacity <= 0)
        {
            Capacity = 1;
        }
        return Math::Clamp(Capacity, 1, 4);
    }

    private int32 GetCurrentMatchHumanPlayerCount_Local() const
    {
        int32 Count = 0;
        int32 PlayerNum = Gameplay::GetNumPlayerStates();
        for(int32 Index = 0; Index < PlayerNum; Index++)
        {
            ALyraPlayerState LPS = Cast<ALyraPlayerState>(Gameplay::GetPlayerState(Index));
            if(!IsValid(LPS) || LPS.IsABot())
            {
                continue;
            }
            Count++;
        }
        return Count;
    }

    private bool IsPlayerBoarded(int64 PlayerUID) const
    {
        if(PlayerUID <= 0)
        {
            return false;
        }
        for(int32 Index = 0; Index < BoardedPlayerUIDs.Num(); Index++)
        {
            if(BoardedPlayerUIDs[Index] == PlayerUID)
            {
                return true;
            }
        }
        return false;
    }

    private void PlaySequenceLocal(FString SequencePath)
    {
        if(!bIsClient)
        {
            return;
        }

        if(SequencePath.IsEmpty())
        {
            return;
        }

        ULevelSequence Sequence = Cast<ULevelSequence>(LoadObject(this, SequencePath));
        if(!IsValid(Sequence))
        {
            Error(f"ATrainCarrigeActor_Head::PlaySequenceLocal Sequence invalid ActorId:{ActorId} Path:{SequencePath}");
            return;
        }

        FMovieSceneSequencePlaybackSettings Settings;
        Settings.bAutoPlay = false;
        ALevelSequenceActor SequenceActor = nullptr;
        ULevelSequencePlayer SequencePlayer = ULevelSequencePlayer::CreateLevelSequencePlayer(Sequence, Settings, SequenceActor);
        if(!IsValid(SequencePlayer))
        {
            Error(f"ATrainCarrigeActor_Head::PlaySequenceLocal CreatePlayer failed ActorId:{ActorId} Path:{SequencePath}");
            return;
        }

        SequencePlayer.Play();
    }

    UFUNCTION(Server)
    private void RequestInteract_Server(int64 PlayerUID)
    {
        if(PlayerUID <= 0)
        {
            return;
        }

        ETaskItemState CurState = GetTaskItemState();
        if(CurState != ETaskItemState::State2 && CurState != ETaskItemState::State3)
        {
            return;
        }

        if(IsPlayerBoarded(PlayerUID))
        {
            return;
        }

        int32 Capacity = GetEvacCapacity_Server();
        if(Capacity > 0 && BoardedPlayerUIDs.Num() >= Capacity)
        {
            return;
        }

        int64 NowMs = TaskUtil::GetServerMillTime();
        if(NowMs > 0 && LastInteractTimeMsByPlayer.Contains(PlayerUID))
        {
            int64 LastMs = LastInteractTimeMsByPlayer[PlayerUID];
            int64 DebounceMs = int64(Math::Max(0.0f, ServerInteractDebounceSeconds) * 1000.0f);
            if(DebounceMs > 0 && NowMs - LastMs < DebounceMs)
            {
                return;
            }
        }
        LastInteractTimeMsByPlayer.Add(PlayerUID, NowMs);

        FString SequencePath = InteractSequence.ToSoftObjectPath().ToString();
        if(SequencePath.IsEmpty())
        {
            Warning(f"ATrainCarrigeActor_Head::RequestInteract_Server SequencePath empty ActorId:{ActorId}");
            return;
        }

        BoardedPlayerUIDs.Add(PlayerUID);

        if(bServerSyncPlaySequence)
        {
            ALyraPlayerController LyraPC = MarkUtil::GetPlayerControllerByPlayerUID(PlayerUID);
            ANeonPlayerController NeonPC = Cast<ANeonPlayerController>(LyraPC);
            UNeonTaskComponent BaseTaskComp = IsValid(NeonPC) ? Neon::GetNeonTaskComponent(NeonPC) : nullptr;
            UGameTaskComponent_ST TaskComponent = Cast<UGameTaskComponent_ST>(BaseTaskComp);
            if(TaskComponent != nullptr)
            {
                TaskComponent.PlaySequence_NetMulticast(SequencePath);
            }
            else
            {
                Warning(f"ATrainCarrigeActor_Head::RequestInteract_Server TaskComponent invalid ActorId:{ActorId} PlayerUID:{PlayerUID}");
            }
        }
        else
        {
            Log(f"ATrainCarrigeActor_Head::RequestInteract_Server SkipServerSyncPlay ActorId:{ActorId} PlayerUID:{PlayerUID} Sequence:{SequencePath}");
        }

        if(CurState == ETaskItemState::State2)
        {
            SetTaskItemState(ETaskItemState::State3);
        }

        SetBuoyVisible(ShouldShowBuoy());
        Log(f"ATrainCarrigeActor_Head::RequestInteract_Server PlayerUID:{PlayerUID} ActorId:{ActorId} Boarded:{BoardedPlayerUIDs.Num()} Capacity:{GetEvacCapacity_Server()} Sequence:{SequencePath}");

        if(GetEvacCapacity_Server() > 0 && BoardedPlayerUIDs.Num() >= GetEvacCapacity_Server())
        {
            HandleAllPlayersBoarded_Server();
        }
    }

    private int32 GetEvacCapacity_Server() const
    {
        int32 PlayerCount = GetCurrentMatchHumanPlayerCount_Server();
        int32 Capacity = (MaxEvacPlayers > 0) ? MaxEvacPlayers : PlayerCount;
        if(Capacity <= 0)
        {
            Capacity = 1;
        }
        return Math::Clamp(Capacity, 1, 4);
    }

    private int32 GetCurrentMatchHumanPlayerCount_Server() const
    {
        int32 Count = 0;
        int32 PlayerNum = Gameplay::GetNumPlayerStates();
        for(int32 Index = 0; Index < PlayerNum; Index++)
        {
            ALyraPlayerState LPS = Cast<ALyraPlayerState>(Gameplay::GetPlayerState(Index));
            if(!IsValid(LPS) || LPS.IsABot())
            {
                continue;
            }
            Count++;
        }
        return Count;
    }

    private void HandleAllPlayersBoarded_Server()
    {
        Log(f"ATrainCarrigeActor_Head::HandleAllPlayersBoarded_Server ActorId:{ActorId} Boarded:{BoardedPlayerUIDs.Num()}");
        OnAllPlayersBoarded.Broadcast(this, ActorId);
    }

}
