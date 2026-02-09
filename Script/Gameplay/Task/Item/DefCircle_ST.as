enum ETaskDefCircleState
{
    //未开始
    WaitForStartState,
    //进度推进
    StartState,
    // 进度倒退
    BackState,
    //进度暂停
    PauseState,
}

class ADefCircle_ST:ANeonTaskItemActorBase
{
    UPROPERTY(DefaultComponent, RootComponent)
    USceneComponent DefaultSceneRoot;

    UPROPERTY(DefaultComponent,Attach = DefaultSceneRoot)
    UNiagaraComponent VFXVolume;

    UPROPERTY()
    UMaterialInstanceDynamic DynamicVolMaterial;

    UPROPERTY()
    UMaterialInterface VolMaterial;

    bool bIsInClient;

    UPROPERTY(BlueprintReadOnly,Replicated,ReplicatedUsing = OnRep_RepCircleState)
    ETaskDefCircleState CircleState;

    UPROPERTY(BlueprintReadOnly,Replicated,ReplicatedUsing = OnRep_RepTimeRate)
    int32 TimeRate = -1;

    int32 MaxTimeRate = -1;

    int32 CurTime = -1;
    int32 MaxTime = -1;

    UPROPERTY(BlueprintReadOnly,Replicated)
    float LeftTime;

    UPROPERTY(BlueprintReadOnly,Replicated)
    float OutCircleTime;

    FTaskDefenseTimeData TaskTimeData;
    //ADefenseActor DefenseActor;

    FGameplayTag DownedTag;

    int32 TaskTickIndex = 0;

    TArray<FGameplayMessageListenerHandle> HandleList;

    UFUNCTION(BlueprintOverride)
    void BeginPlay()
    {
        bIsInClient = Neon::ActorInClient(this);
        if (!DownedTag.IsValid())
        {
            DownedTag = FGameplayTag::RequestGameplayTag(n"OwnedTag.Hero.Alive.Active.Downed");
        }
        if(DynamicVolMaterial ==  nullptr && VolMaterial != nullptr)
        {
            DynamicVolMaterial = Material::CreateDynamicMaterialInstance(VolMaterial);
        }

        UGameplayMessageSubsystem::Get().RegisterOuterLevelInstanceListener(this, GameplayTags::Event_StateTree_Item_General_Init, this, n"OnInit", FTaskDefenseTimeData());
    }
    
    UFUNCTION()
    void OnInit(FGameplayTag InTag, FTaskDefenseTimeData InStruct)
    {
        if (ActorId == InStruct.TaskItemId)
        {
            TaskTimeData = InStruct;
            TaskTimeData.LeftTime = TaskTimeData.TotalTime;
            int32 CircleLen = InStruct.CircleLen;
            float Scale = float(CircleLen)/float(10);
            this.SetActorScale3D(FVector(Scale,Scale,Scale));
        }
    }

    UFUNCTION(BlueprintOverride)
	void OnStateChanged()
	{
		Log(n"LogStateTree", "AScriptNeonTaskSpawnerItemActor::OnStateChanged");
		if (!HasAuthority())
		{
			return;
		}

		switch(GetTaskItemState())
		{
			case ETaskItemState::State1:
                SetTimeStop(true);
				break;
			case ETaskItemState::State2:
				SetTimeStop(false);
				break;
			case ETaskItemState::State3:
				SetTimeStop(true);
                RunCircleTimeFuc(0);
                RpcShowTime_NetMulticast(TimeRate,CircleState);
				break;
			default :
				Warning(n"LogStateTree", "AScriptNeonTaskSpawnerItemActor::OnStateChanged : unknown state!");
				break;
		}
	}

    UFUNCTION()
    void OnRep_RepTimeRate()
    {
        ShowTime(TimeRate,CircleState);
    }

    UFUNCTION()
    void OnRep_RepCircleState()
    {
        ShowTime(TimeRate,CircleState);
    }

    // 服务端调用
    UFUNCTION()
    void SetCircleLocation(ADefenseActor M_DefenseActor,FTaskDefenseTimeData M_TaskTimeData)
    {
        // DefenseActor = M_DefenseActor;
        // TaskTimeData = M_TaskTimeData;
        // FVector PosLocation = DefenseActor.GetActorLocation();
        // this.SetActorLocation(PosLocation);
        
        int32 CircleLen = M_TaskTimeData.CircleLen;
        float Scale = float(CircleLen)/float(10);
        this.SetActorScale3D(FVector(Scale,Scale,Scale));
    }

    //服务端调用
    void ServerSetTime(FTaskDefenseTimeData M_TaskTimeData)
    {

        ETaskDefCircleState M_CircleState = ETaskDefCircleState::WaitForStartState;
        bool bTimeStart = false;
        if(M_TaskTimeData.LeftTime != M_TaskTimeData.TotalTime)
        {
            bTimeStart = true;
        }
        if(bTimeStart)
        {
            if(M_TaskTimeData.bTimeStop)
            {
                M_CircleState = ETaskDefCircleState::PauseState;
            }else
            {
                bool bHasAnyInCircle = false;
                bool bHasAnyValidPlayer = false;
                for (auto It : M_TaskTimeData.TaskPlayer)
                {
                    FTaskTimePlayerData PlayerData = It.GetValue();
                    if (!PlayerData.bInCircle)
                    {
                        continue;
                    }
                    bHasAnyInCircle = true;
                    if (!PlayerData.bPlayIsDead)
                    {
                        bHasAnyValidPlayer = true;
                        break;
                    }
                }

                if (bHasAnyInCircle && !bHasAnyValidPlayer)
                {
                    M_CircleState = ETaskDefCircleState::PauseState;
                }
                else if(M_TaskTimeData.OutCircleTime <= M_TaskTimeData.SurviveOutCircleTime)
                {
                    M_CircleState = ETaskDefCircleState::StartState;
                }else
                {
                    M_CircleState = ETaskDefCircleState::BackState;
                }
            }
        }else
        {
            M_CircleState = ETaskDefCircleState::WaitForStartState;
        }
        if(CircleState != M_CircleState && M_CircleState == ETaskDefCircleState::BackState)
        {
            RpcOutDefCircle_NetMulticast();
        }
        CircleState = M_CircleState;

        float Rate = ((M_TaskTimeData.TotalTime - M_TaskTimeData.LeftTime)/M_TaskTimeData.TotalTime) * 100;

        int32 TempTimeRate = Math::FloorToInt(Rate);
        // if(TimeRate != TempTimeRate)
        // {
        //     if(TempTimeRate > 0 && TempTimeRate > MaxTimeRate)
        //     {
                // FDefTimeRateData DefTimeRateData;
                // DefTimeRateData.TimeRate = TempTimeRate;
                // DefTimeRateData.IntParam1 = Math::FloorToInt(M_TaskTimeData.TotalTime - M_TaskTimeData.LeftTime);
                // DefTimeRateData.IntParam2 = M_TaskTimeData.TotalTime;

                // FTaskMessageStruct InMsg;
                // InMsg.TaskActorId = GetOuterLevelInstanceOwnerTaskActorGuid();
                // InMsg.ItemActorId = ActorId;
                // UGameplayMessageSubsystem::Get().BroadcastOuterLevelInstanceMessage(this, GameplayTags::Event_StateTree_Item_DefCircle_DefTimeRate, InMsg);

                // FStateTreeEvent StateTreeEvent;
                // StateTreeEvent.Tag = GameplayTags::Event_Task_DefTimeRate;
                // StateTreeEvent.Payload = FInstancedStruct::Make(DefTimeRateData);
                // StateTreeEvent.Origin = FName(f"{TempTimeRate}");
                // DefenseActor.SendEventToAllStateTrees(StateTreeEvent);
        //     }
            
        // }

        int32 TempTime = Math::FloorToInt(M_TaskTimeData.TotalTime - M_TaskTimeData.LeftTime);
        if(TempTime != CurTime)
        {
            if(TempTime >= 0 && TempTime > MaxTime)
            {
                FTaskMessageStruct InMsg;
                InMsg.TaskActorId = GetOuterLevelInstanceOwnerTaskActorGuid();
                InMsg.ItemActorId = ActorId;
                UGameplayMessageSubsystem::Get().BroadcastOuterLevelInstanceMessage(this, GameplayTags::Event_StateTree_Item_DefCircle_DefTimeRate, InMsg);
            }
        }

        TimeRate = TempTimeRate;
        MaxTimeRate = Math::Max(MaxTimeRate,TimeRate);
        OutCircleTime = M_TaskTimeData.OutCircleTime;
        LeftTime = M_TaskTimeData.LeftTime;

        CurTime = TempTime;
        MaxTime = Math::Max(MaxTime,CurTime);
        RpcShowTime_NetMulticast(TimeRate,CircleState);
        
    }

     UFUNCTION(NetMulticast)
    void RpcShowTime_NetMulticast(float M_TimeRate,ETaskDefCircleState M_CircleState)
    {
        ShowTime(M_TimeRate,M_CircleState);
    }
    UFUNCTION(NetMulticast)
    void RpcOutDefCircle_NetMulticast()
    {
        if(bIsInClient)
        {
            ClientGameUitls::ShowCommonTips(NeonL10N::GetCodeText("Msg_OutDefCircle"));
        }
    }

    //客户端调用
    void ShowTime(float M_TimeRate,ETaskDefCircleState M_CircleState)
    {
        if(DynamicVolMaterial != nullptr)
        {
            float Patternspeed = 0;
            float Blinkscale = 0;
            float OnlyMark = 0;
            float MarkNum = 60;
            FLinearColor CColor = FLinearColor(1, 1, 1, 1);
            switch(M_CircleState)
            {
                case ETaskDefCircleState::WaitForStartState:
                    OnlyMark = 1;
                    MarkNum = 80908;
                    Blinkscale = 1;
                    Patternspeed = 0;
                    CColor = FLinearColor(1, 1, 1,1);
                break;

                case ETaskDefCircleState::StartState:
                    OnlyMark = 0;
                    MarkNum = 60;
                    Blinkscale = 1;
                    Patternspeed = 1;
                    CColor = FLinearColor(1, 1, 1, 1);
                break;

                case ETaskDefCircleState::BackState:
                    OnlyMark = 0;
                    MarkNum = 60;
                    Blinkscale = 0;
                    Patternspeed = 0;
                    CColor = FLinearColor(0.799, 0.156, 0.015, 1);
                break;

                case ETaskDefCircleState::PauseState:
                    OnlyMark = 1;
                    MarkNum = 77777;
                    Blinkscale = 1;
                    Patternspeed = 0;
                    CColor = FLinearColor(0.799, 0.156, 0.015, 1);
                break;
            }
            
            DynamicVolMaterial.SetScalarParameterValue(n"Timer",M_TimeRate);
            DynamicVolMaterial.SetScalarParameterValue(n"OnlyMark",OnlyMark);
            DynamicVolMaterial.SetScalarParameterValue(n"MarkNum",MarkNum);
            VFXVolume.SetVariableMaterial(n"NS_Matertial",DynamicVolMaterial);
            VFXVolume.SetVariableLinearColor(n"Linear Color",CColor);
            VFXVolume.SetFloatParameter(n"Blink_scale",Blinkscale);
            VFXVolume.SetFloatParameter(n"Pattern_speed",Patternspeed);
        }
        
    }

    void RunCircleTimeFuc(float DeltaSeconds)
    {
        if(TaskTimeData.LeftTime > 0)
        {
            if (TaskTickIndex % 10 == 0)
            {
                CheckInSurviveCircle();
            }

            bool bHasAnyInCircle = false;
            bool bHasAnyValidPlayer = false;
            for(auto M_KeyValue:TaskTimeData.TaskPlayer)
            {
                FTaskTimePlayerData PlayerData = M_KeyValue.GetValue();
                if (!PlayerData.bInCircle)
                {
                    continue;
                }

                bHasAnyInCircle = true;
                if(!PlayerData.bPlayIsDead)
                {
                    bHasAnyValidPlayer = true;
                    break;
                }
            }

            if(bHasAnyValidPlayer)
            {
                TaskTimeData.LeftTime = TaskTimeData.LeftTime - DeltaSeconds;
                if(TaskTimeData.LeftTime < 0)
                {
                    TaskTimeData.LeftTime = 0;
                }
                
                TaskTimeData.OutCircleTime = 0;
                TaskTimeData.OneDelTime = 0;
               
            }else if (bHasAnyInCircle)
            {
                TaskTimeData.OutCircleTime = 0;
                TaskTimeData.OneDelTime = 0;
            }
            else
            {
                TaskTimeData.OutCircleTime = TaskTimeData.OutCircleTime + DeltaSeconds;
                if(TaskTimeData.OutCircleTime >= TaskTimeData.SurviveOutCircleTime)
                {
                    float RateTime = TaskTimeData.TotalTime * 0.1f;
                    if(TaskTimeData.LeftTime < TaskTimeData.TotalTime - RateTime && TaskTimeData.OneDelTime < RateTime)
                    {
                        TaskTimeData.OneDelTime = TaskTimeData.OneDelTime + DeltaSeconds;
                        TaskTimeData.LeftTime = TaskTimeData.LeftTime + DeltaSeconds;
                        TaskTimeData.LeftTime =  Math::Min(TaskTimeData.LeftTime,TaskTimeData.TotalTime);
                    }

                }else
                {
                    // TaskTimeData.LeftTime = TaskTimeData.LeftTime - DeltaSeconds;
                    // if(TaskTimeData.LeftTime < 0)
                    // {
                    //     TaskTimeData.LeftTime = 0;
                    // }
                }
                
            }
            ServerSetTime(TaskTimeData);

        }
        
        TaskTickIndex = TaskTickIndex + 1;
    }

    void CheckInSurviveCircle()
    {
        TArray<ALyraPlayerController> PcList = Neon::FindAllPCList(this);
        for(auto M_KeyValue : PcList)
        {
            AActor Character = M_KeyValue.GetControlledPawn();
            bool bInCircle = false;
            bool bPlayIsDead = true;
            if(Character != nullptr)
            {
                FVector MyLocation = Character.GetActorLocation();
                FVector CircleLocation = this.GetActorLocation();
                float Dis = MyLocation.Distance(CircleLocation)/100;    
                if(TaskTimeData.CircleLen == 0 || Dis <= TaskTimeData.CircleLen)
                {
                    bInCircle = true;
                }

                bool bIsDowned = false;
                if (DownedTag.IsValid())
                {
                    bIsDowned = NeonAbilitySystem::HasMatchingTags(Character, DownedTag);
                }

                if (!bIsDowned)
                {
                    ALyraCharacter LyraCharacter = Cast<ALyraCharacter>(Character);
                    if(LyraCharacter != nullptr)
                    {
                        bPlayIsDead = LyraCharacter.GetHealth() <= 0;
                    }
                    else
                    {
                        bPlayIsDead = false;
                    }
                }
            }

            int64 PlayerUID = TaskUtil::GetPlayerUID(M_KeyValue);
            FTaskTimePlayerData TaskTimePlayerData;
            bool bHasInfo = TaskTimeData.TaskPlayer.Find(PlayerUID,TaskTimePlayerData);
            if(bHasInfo)
            {
                TaskTimePlayerData.bInCircle = bInCircle;
                TaskTimePlayerData.bPlayIsDead = bPlayIsDead;
                TaskTimeData.TaskPlayer[PlayerUID] = TaskTimePlayerData;
            }else
            {
                TaskTimePlayerData.bInCircle = bInCircle;
                TaskTimePlayerData.bPlayIsDead = bPlayIsDead;
                TaskTimeData.TaskPlayer.Add(PlayerUID,TaskTimePlayerData);
            }
            
        }


        

    }


    // 服务端调用
    UFUNCTION()
    void SetTimeStop(bool bValue)
    {
        TaskTimeData.bTimeStop = bValue;
    }

    UFUNCTION(BlueprintOverride)
    void Tick(float DeltaSeconds)
    {
        if(!TaskTimeData.bTimeStop)
        {
            RunCircleTimeFuc(DeltaSeconds);
        }
    }
    
}

struct FDefTimeRateData
{
    UPROPERTY()
    int32 TimeRate = 0;

    UPROPERTY()
    int32 IntParam1;

    UPROPERTY()
    int32 IntParam2;
}

struct FTaskDefenseTimeData
{
    UPROPERTY(DisplayName = "任务物件ID")
    int32 TaskItemId;

    UPROPERTY(DisplayName = "防御时间")
    int32 TotalTime = 180;

    UPROPERTY(DisplayName = "防御圈半径")
    int32 CircleLen = 45;

    UPROPERTY(DisplayName = "出圈重置时间")
    int32 SurviveOutCircleTime = 5;

    float LeftTime = 180;

    TMap<int64,FTaskTimePlayerData> TaskPlayer;

    float OutCircleTime = 0;

    float OneDelTime = 0;

    bool bTimeStop = true;

};

struct FTaskTimePlayerData
{
    UPROPERTY()
    bool bInCircle = false;

    UPROPERTY()
    bool bPlayIsDead = false;

    UPROPERTY()
    bool bIsActive = false;
};
