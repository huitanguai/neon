// 地图系统的操作枚举
enum EMapSyncAction
{
    AddOrUpdate, 
    Remove      
}
struct FMapSyncMessage
{
    UPROPERTY()
    AActor TargetActor; 

    UPROPERTY()
    int32 IconID;

    UPROPERTY()
    EMapSyncAction Action; 
}

UCLASS(Meta = (DisplayName = "修改任务目标地图显示",Category = "任务系统|任务目标|UI|地图图标"))
class USTT_ChangeTargetMapIcon : USTT_TaskBase
{
    
    UPROPERTY(DisplayName = "地图系统通讯频道")
    FGameplayTag MapSystemChannel;

    UPROPERTY(DisplayName = "操作类型")
    EMapSyncAction ActionType = EMapSyncAction::AddOrUpdate;

    UPROPERTY(DisplayName = "需要监听的Tags")
    TArray<FGameplayTag> ListenTags;
    
    UPROPERTY(DisplayName = "任务图标ID")
    int TaskIconID;

    UPROPERTY(DisplayName = "是否Check物体ID")
    bool bIsCheckItemId = true;

    UPROPERTY(DisplayName = "Check物体ID",Meta = (EditCondition = "bIsCheckItemId"))
    TArray<int32> ItemID;

    UPROPERTY(Category = "Output", DisplayName = "地图信息结构体")
    FMapSyncMessage OutMessageStruct;
    
    UPROPERTY(DisplayName = "信息作用域")
    ETaskMessageScope InMsgScope = ETaskMessageScope::LevelInstance;

    UPROPERTY(DisplayName = "触发器")
    FStateTreeDelegateDispatcher Dispatcher;

    TArray<FGameplayMessageListenerHandle> HandleList;

    int32 TragerTime = 0;

    UFUNCTION(BlueprintOverride)
    void LatentEnterState(FStateTreeTransitionResult Transition)
    {
        Super::LatentEnterState(Transition);
        for(auto It : ListenTags)
        {
            switch (InMsgScope)
            {
                case ETaskMessageScope::LevelInstance:
                    HandleList.Add(UGameplayMessageSubsystem::Get().RegisterOuterLevelInstanceListener(GetTaskContextActor(), It, this, n"OnReceivedEvent", FTaskMessageStruct()));
                    break;
                case ETaskMessageScope::World:
                    HandleList.Add(UGameplayMessageSubsystem::Get().RegisterListener(It, this, n"OnReceivedEvent", FTaskMessageStruct()));
                    break;
                case ETaskMessageScope::All:
                    HandleList.Add(UGameplayMessageSubsystem::Get().RegisterOuterLevelInstanceListener(GetTaskContextActor(), It, this, n"OnReceivedEvent", FTaskMessageStruct()));
                    HandleList.Add(UGameplayMessageSubsystem::Get().RegisterListener(It, this, n"OnReceivedEvent", FTaskMessageStruct()));
                    break;
            }
        }

        TragerTime = 0;
    }

    UFUNCTION(BlueprintOverride)
    void ExitState(FStateTreeTransitionResult Transition)
    {
        Super::ExitState(Transition);
        for (auto It : HandleList)
        {
            UGameplayMessageSubsystem::Get().UnregisterListener(It);
        }
    }

    UFUNCTION()
    void OnReceivedEvent(FGameplayTag InGameplayTag, FTaskMessageStruct InMsg)
    {
        Log(n"LogStateTree", "USTT_TaskGeneralTarget::OnReceivedEvent");
        if (bIsCheckItemId && !ItemID.Contains(InMsg.ItemActorId))
        {
            return;
        }

        // if(InMsg.Actor.IsIvalid())
        // {
        //     OutMessageStruct.Action = InMsg.Actor;
        // }

        OutMessageStruct.IconID = TaskIconID;
        OutMessageStruct.Action = ActionType;

        BroadcastDelegate(Dispatcher);
        
        if(MapSystemChannel.IsValid())
        {
             UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"曼波已发送");
            // UGameplayMessageSubsystem::Get().BroadcastMessage(MapSystemChannel,OutMessageStruct);
        }

        if (bAutoFinish)
        {
            FinishTask(true);
        }
    }
}
