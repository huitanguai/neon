UCLASS()
class AScriptStateTreeStartActor : ANeonTaskContextActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	USceneComponent DefaultSceneRoot;

	// UPROPERTY(DefaultComponent)
	// UNeonMapContributorComponent_POI MapContributorComponent;

	TArray<UNeonTaskStateTreeComponent> StateTreeCompnents;

	TArray<FGameplayMessageListenerHandle> HandleList;

	bool bIsClient = true;

	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		Log(n"LogStateTree", f"AScriptStateTreeStartActor::BeginPlay TaskId : {FText::FromString(String::Conv_IntToString(GetTaskId()))} ");
 		if (Neon::ActorIsNetModeClient(this))
		{
			return;
		}

		if (!TaskUtil_ST::IsTaskMap())
		{
			Warning(n"LogStateTree", "AScriptStateTreeStartActor::BeginPlay : if (!TaskUtil_ST::IsTaskMap())");
			return;
		}

		if (!IsValidTaskActor())
		{
			Warning(n"LogStateTree", "AScriptStateTreeStartActor::BeginPlay if (!IsValidTaskActor())");
			return;
		}

		
		RegisterAll();
		bIsClient = false;

		Log(n"LogStateTree", f"AScriptStateTreeStartActor::BeginPlay Server		GetName : {GetName()}   TaskId : {FText::FromString(String::Conv_IntToString(GetTaskId()))}   GUID : {GetTaskContextActorUniqueId().ToString()}");

		for (auto It : GetComponents())
		{
			if (!IsValid(It))
			{
				continue;
			}

			auto TaskComp = Cast<UNeonTaskStateTreeComponent>(It);
			if (!IsValid(TaskComp))
			{
				continue;
			}

			StateTreeCompnents.Add(TaskComp);
		}

		TryRegisterTask();
	}

	UFUNCTION(BlueprintOverride)
	void OnClientLogin()
	{
		if (!IsValidTaskActor())
		{
			Warning(n"LogStateTree", "AScriptStateTreeStartActor::OnClientLogin if (!IsValidTaskActor())");
			return;
		}
		Log(n"LogStateTree", f"AScriptStateTreeStartActor::OnClientLogin Client :  GetName : {GetName()} TaskId : {FText::FromString(String::Conv_IntToString(GetTaskId()))}  GUID : {GetTaskContextActorUniqueId().ToString()}");
 		UTaskDataProvider::Get().OnClientTaskActorReady(this);
	}

	bool IsValidTaskActor()
	{
		UTaskTableMgr TaskTableMgr = UTaskTableMgr::Get();
        if (!IsValid(TaskTableMgr))
        {
            return false;
        }

		TaskStateTreeType::FTaskDesc_ST OutTaskDesc;
		if (!TaskTableMgr.GetTaskDescCfgDataByKey_ST(GetTaskId(), OutTaskDesc))
		{
			Error(n"LogStateTree", "AScriptStateTreeStartActor::IsValidTaskActor : if (!TaskTableMgr.GetTaskDescCfgDataByKey_ST(GetTaskId(), OutTaskDesc))");
			return false;
		}

		return true;
	}

	UFUNCTION(BlueprintOverride)
	void EndPlay(EEndPlayReason EndPlayReason)
	{
		auto GPMSubsystem = UGameplayMessageSubsystem::Get();
        for (int32 Index = HandleList.Num()-1; Index >= 0; --Index)
		{
			GPMSubsystem.UnregisterListener(HandleList[Index]);
		}
	}

	UFUNCTION(BlueprintOverride)
	void Tick(float DeltaSeconds)
	{
	}

	UFUNCTION()
	void TryRegisterTask()
	{
		Log(n"LogStateTree", "AScriptStateTreeStartActor::TryRegisterTask");
		RegisterToTaskDataProvider();
		if (!IsValid(UTaskDataProvider::Get().GetTaskGameStateComponent()))
		{
			return;
		}

		if (GetTaskId() <= 0)
        {
            Warning(n"LogStateTree", "AScriptStateTreeStartActor::TryRegisterTask : if (GetTaskId() <= 0)");
            return;
        }

		RegisterTaskInfo();
		RegisterAllListener();
		UTaskDataProvider::Get().GetTaskGameStateComponent().TryBuildTaskDependence();
	}

	UFUNCTION()
	void RegisterToTaskDataProvider()
	{
		UTaskDataProvider::Get().OnServerTaskActorReady(this);
		UTaskDataProvider::Get().RegisterPOIIndex(GetTaskContextActorUniqueId(), GetActorLocation(), GetTaskId());
	}

	UFUNCTION()
	void RegisterTaskInfo()
	{
		UTaskDataProvider::Get().RegisterTaskInfo(GetTaskContextActorUniqueId(), GetTaskId());
	}

    UFUNCTION()
	void RegisterAllListener()
	{
        Log(n"LogStateTree", "AScriptStateTreeStartActor::RegisterAllListener");
        if (!IsValid(UTaskTableMgr::Get()))
        {
            Warning(n"LogStateTree", "AScriptStateTreeStartActor::RegisterAllListener : if (!IsValid(UTaskTableMgr::Get()))");
            return;
        }

        TArray<FGameplayTag> TaskStateTreeTags = UTaskTableMgr::Get().GetTaskStateTreeTags();
        if (!IsValid(UGameplayMessageSubsystem::Get()))
        {
            Warning(n"LogStateTree", "AScriptStateTreeStartActor::RegisterAllListener : if (!IsValid(UGameplayMessageSubsystem::Get())))");
            return;
        }

        for (auto Tag : TaskStateTreeTags)
        {
            HandleList.Add(UGameplayMessageSubsystem::Get().RegisterOuterLevelInstanceListener(this, Tag, this, n"MakeEventToSend", FTaskMessageStruct()));
        }
	}

	UFUNCTION()
	void ActiveAllStateTreeComponent()
	{
		Log(n"LogStateTree", "AScriptStateTreeStartActor::ActiveAllStateTreeComponent");
		if (!IsValid(UTaskDataProvider::Get().GetTaskGameStateComponent()))
		{
			Warning(n"LogStateTree", "AScriptStateTreeStartActor::ActiveAllStateTreeComponent : if (!IsValid(UTaskDataProvider::Get().GetTaskGameStateComponent()))");
			return;
		}

		for (auto It : StateTreeCompnents)
		{
			It.StartLogic();
		}
	}

	UFUNCTION()
	void StopAllStateTreeComponent()
	{
		Log(n"LogStateTree", "AScriptStateTreeStartActor::StopAllStateTreeComponent");
		if (!IsValid(UTaskDataProvider::Get().GetTaskGameStateComponent()))
		{
			Warning(n"LogStateTree", "AScriptStateTreeStartActor::StopAllStateTreeComponent : if (!IsValid(UTaskDataProvider::Get().GetTaskGameStateComponent()))");
			return;
		}

		for (auto It : StateTreeCompnents)
		{
			It.StopLogic("GM");
		}
	}

    UFUNCTION()
	void MakeEventToSend(FGameplayTag InGameplayTag, FTaskMessageStruct InMsg)
	{
		FStateTreeEvent StateTreeEvent;
		StateTreeEvent.Tag = InGameplayTag;
		StateTreeEvent.Payload = FInstancedStruct::Make(InMsg);

        SendEventToAllStateTrees(StateTreeEvent);
	}

	UFUNCTION()
	void SendEventToAllStateTrees(FStateTreeEvent InEvent)
	{
		for (UNeonTaskStateTreeComponent It : StateTreeCompnents)
		{
			if (!IsValid(It))
			{
				continue;
			}

			It.SendStateTreeEvent(InEvent);
		}
	}

	UFUNCTION()
	bool TryAcceptTask()
	{
        Log(n"LogStateTree", "AScriptStateTreeStartActor::TryAcceptTask");
        if (!UTaskDataProvider::Get().HasTaskData_ST(GetTaskContextActorUniqueId()))
        {
            Warning(n"LogStateTree", "AScriptStateTreeStartActor::TryAcceptTask : if (!UTaskDataProvider::Get().HasTaskData_ST(GetTaskContextActorUniqueId()))");
            return false;
        }

		AcceptTask();

		return true;
	}

	UFUNCTION()
	void AcceptTask()
	{
		Log(n"LogStateTree", "AScriptStateTreeStartActor::AcceptTask_NetMulticast");

		if (!UTaskDataProvider::Get().HasTaskData_ST(GetTaskContextActorUniqueId()))
		{
			Warning(n"LogStateTree", "AScriptStateTreeStartActor::AcceptTask_NetMulticast : if (!UTaskDataProvider::Get().HasTaskData_ST(GetTaskContextActorUniqueId()))");
			return;
		}

		UTaskDataProvider::Get().GetTaskGameStateComponent().ChangeServerTaskState(GetTaskContextActorUniqueId(), TaskStateTreeType::ETaskState::Accept);
		// SendMsgToAll_NetMulticast(GameplayTags::Event_StateTree_Task_AcceptTask, false);
		// SendMsgToAllPlayer_NetMulticast(GameplayTags::Event_StateTree_Task_AcceptTask, true);
	}

	// UFUNCTION(NetMulticast)
	// void ShowBeamActor_NetMulticast(bool bIsShow)
	// {
	// 	Log(n"LogStateTree", "AScriptStateTreeStartActor::ShowBeamActor_NetMulticast");

	// 	if (!TaskUtil_ST::GetFirstPlayerIsStandaloneOrAutonomousProxy())
	// 	{
	// 		return;
	// 	}

    //     if (!UTaskDataProvider::Get().HasTaskData_ST(GetTaskContextActorUniqueId()))
    //     {
    //         Warning(n"LogStateTree", "AScriptStateTreeStartActor::ShowBeamActor_NetMulticast : if (!UTaskDataProvider::Get().HasTaskData_ST(GetTaskContextActorUniqueId()))");
    //         return;
    //     }

	// 	float32 Distance = 0.f;
    //     TaskStateTreeType::UTaskData_ST& TaskData = UTaskDataProvider::Get().GetTaskDataRef(GetTaskContextActorUniqueId());
	// 	ALocationActorBase BeamActor = TaskUtil_ST::GetNearestLocationActor(GetActorLocation(), TaskData.TaskConfig.BeamId, Distance);
	// 	if (!IsValid(BeamActor))
	// 	{
	// 		Warning(n"LogStateTree", "AScriptStateTreeStartActor::ShowBeamActor_NetMulticast : if (!IsValid(BeamActor))");
	// 		return;
	// 	}

	// 	BeamActor.SetActorHiddenInGame(!bIsShow);
	// }

	UFUNCTION()
	void ChangeActiveState(bool bIsActive)
	{
		Log(n"LogStateTree", "AScriptStateTreeStartActor::ChangeActiveState");
		// 服务器第一次进入通用任务组，不激活，且尝试接取，才是符合预期的行为。
		if (!bIsClient && !bIsActive && TryAcceptTask())
		{
			return;
		}

		UTaskDataProvider::Get().GetTaskGameStateComponent().ChangeServerTaskState(GetTaskContextActorUniqueId(), 
		bIsActive ? TaskStateTreeType::ETaskState::Active : TaskStateTreeType::ETaskState::Accept);

		// SendMsgToAll_NetMulticast(GameplayTags::Event_StateTree_Task_TaskActiveUpdate, false);
		// SendMsgToAllPlayer_NetMulticast(GameplayTags::Event_StateTree_Task_TaskActiveUpdate, true);
	}

	UFUNCTION()
	int32 AddTaskTarget(FTaskTargetCfgParams InTaskTargetParam)
	{
		Log(n"LogStateTree", "AScriptStateTreeStartActor::AddTaskTarget");
		return UTaskDataProvider::Get().RegisterTaskTargetInfo(GetTaskContextActorUniqueId(), InTaskTargetParam);
	}

	UFUNCTION()
	void SubmitRes()
	{
		Log(n"LogStateTree", "AScriptStateTreeStartActor::SubmitRes");
		UTaskDataProvider::Get().SubmitTaskRes(GetTaskContextActorUniqueId());

		//SendMsgToAllPlayer_NetMulticast(GameplayTags::Event_StateTree_Task_TaskSubmit, false);
	}
	
	UFUNCTION()
	void ChangeTargetState(int32 TargetIndex, TaskStateTreeType::ETaskTargetState InState)
	{
		Log(n"LogStateTree", "AScriptStateTreeStartActor::ChangeTargetState");
		UTaskDataProvider::Get().ChangeTargetState(GetTaskContextActorUniqueId(), TargetIndex, InState);
	}

	UFUNCTION()
	void SetTargetStateIntParam1(int32 TargetIndex, int32 InNum)
	{
		Log(n"LogStateTree", "AScriptStateTreeStartActor::SetTargetStateIntParam1");
		UTaskDataProvider::Get().SetServerIntParam1(GetTaskContextActorUniqueId(), TargetIndex, InNum);
	}

	UFUNCTION()
	void SetTargetStateIntParam2(int32 TargetIndex, int32 InNum)
	{
		Log(n"LogStateTree", "AScriptStateTreeStartActor::SetTargetStateIntParam2");
		UTaskDataProvider::Get().SetServerIntParam2(GetTaskContextActorUniqueId(), TargetIndex, InNum);
	}

	UFUNCTION()
	void ChangeTaskTargetWidgetVisiable(int32 TargetIndex, bool bIsShow)
	{
		Log(n"LogStateTree", "AScriptStateTreeStartActor::ChangeTaskTargetWidgetVisiable");
		UTaskDataProvider::Get().ChangeTargetWidgetVisiable(GetTaskContextActorUniqueId(), TargetIndex, bIsShow);
	}

	UFUNCTION()
	void ChangeTaskTargetStr(int32 TargetIndex, int32 InStrKey)
	{
		Log(n"LogStateTree", "AScriptStateTreeStartActor::ChangeTaskTargetStr");
		UTaskDataProvider::Get().ChangeTaskTargetStr(GetTaskContextActorUniqueId(), TargetIndex, InStrKey);
	}

	UFUNCTION()
	void ChangeTaskTargetWidgetType(int32 TargetIndex, TaskStateTreeType::ETaskProgressBarType InType)
	{
		Log(n"LogStateTree", "AScriptStateTreeStartActor::ChangeTaskTargetWidgetType");
		UTaskDataProvider::Get().ChangeTaskTargetWidgetType(GetTaskContextActorUniqueId(), TargetIndex, InType);
	}

	UFUNCTION()
	void ChangeTaskTargetWidgetTimeStyle(int32 TargetIndex, bool bIsRevert)
	{
		Log(n"LogStateTree", "AScriptStateTreeStartActor::ChangeTaskTargetWidgetTimeStyle");
		UTaskDataProvider::Get().ChangeTaskTargetWidgetTimeStyle(GetTaskContextActorUniqueId(), TargetIndex, bIsRevert);
	}

	UFUNCTION()
	void ChangeTaskTargetDescFormat(int32 TargetIndex, TArray<int32> Format)
	{
		Log(n"LogStateTree", "AScriptStateTreeStartActor::ChangeTaskTargetDescFormat");
		UTaskDataProvider::Get().ChangeTaskTargetDescFormat(GetTaskContextActorUniqueId(), TargetIndex, Format);
	}

	UFUNCTION()
	void SendMsgToAllPlayer_NetMulticast(FGameplayTag GameTag, ETaskMessageScope InScope = ETaskMessageScope::LevelInstance)
	{
		Log(n"LogStateTree", "AScriptStateTreeStartActor::SendMsgToAllPlayer_NetMulticast");
		FTaskMessageStruct InStruct;
		InStruct.TaskActorId = GetTaskContextActorUniqueId();
		SendMsg_NetMulticast(GameTag, InStruct, TaskStateTreeType::EMsgSendScore::PlayerOnly, InScope);
	}

	UFUNCTION()
	void SendMsgToAll_NetMulticast(FGameplayTag GameTag, ETaskMessageScope InScope = ETaskMessageScope::LevelInstance)
	{
		Log(n"LogStateTree", "AScriptStateTreeStartActor::SendMsgToAll_NetMulticast");
		FTaskMessageStruct InStruct;
		InStruct.TaskActorId = GetTaskContextActorUniqueId();
		SendMsg_NetMulticast(GameTag, InStruct, TaskStateTreeType::EMsgSendScore::All, InScope);
	}

	UFUNCTION(NetMulticast)
	void SendMsg_NetMulticast(FGameplayTag InGameplayTag, FTaskMessageStruct InStruct, TaskStateTreeType::EMsgSendScore InScore = TaskStateTreeType::EMsgSendScore::ServerOnly, ETaskMessageScope InScope = ETaskMessageScope::LevelInstance)
	{
		Log(n"LogStateTree", "AScriptStateTreeStartActor::SendMsg_NetMulticast");
		bool bSend = false;

		switch (InScore)
		{
			case TaskStateTreeType::EMsgSendScore::ServerOnly:
				if (!bIsClient)
				{
					bSend = true;
				}
				break;
			case TaskStateTreeType::EMsgSendScore::ClientOnly:
				if (bIsClient)
				{
					bSend = true;
				}
				break;
			case TaskStateTreeType::EMsgSendScore::PlayerOnly:
				if (!TaskUtil_ST::GetFirstPlayerIsStandaloneOrAutonomousProxy())
				{
					return;
				}
				bSend = true;
				break;
			case TaskStateTreeType::EMsgSendScore::All:
				bSend = true;
				break;
			default:
				break;
		}

		if (bSend)
		{
			UTaskDataProvider::Get().SendMsg(InGameplayTag, InStruct, InScope, this);
		}
	}

    UFUNCTION(NetMulticast)
    void PlaySequenceInternal_NetMulticast(FString Path)
    {
		if (!TaskUtil_ST::GetFirstPlayerIsStandaloneOrAutonomousProxy())
		{
			return;
		}

        UGameTaskComponent_ST GameTaskComponent = TaskUtil_ST::GetTaskComponent();
        if(GameTaskComponent != nullptr)
        {
            GameTaskComponent.PlaySequence_NetMulticast(Path);
        }
    }

	void EndTaskServer(EGameOverReson Reason)
	{
		UTaskDataProvider::Get().EndTaskServer(Reason);
	}
}