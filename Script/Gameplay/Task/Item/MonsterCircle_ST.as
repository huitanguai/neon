// 怪物圈
class AMonsterCircle_ST:ANeonTaskItemActorBase
{
    UPROPERTY(DefaultComponent, RootComponent)
    USceneComponent DefaultSceneRoot;

    UPROPERTY(DefaultComponent,Attach = DefaultSceneRoot)
    UNiagaraComponent VFXVolume;

    // UPROPERTY(DefaultComponent,Attach = VFXVolume)
    // UCapsuleComponent Capsule;

    UMaterialInstanceDynamic DynamicVolMaterial;

    UPROPERTY()
    UMaterialInterface VolMaterial;


    UMaterialInstanceDynamic DynamicVolMaterial3;

    UPROPERTY()
    UMaterialInterface VolMaterial3;

    bool bIsInClient;

    UPROPERTY(BlueprintReadOnly,Replicated,ReplicatedUsing = OnRep_RepCircleState)
    ETaskkMonsterCircleState CircleState;

    UPROPERTY(BlueprintReadOnly,Replicated,ReplicatedUsing = OnRep_RepTimeRate)
    int32 TimeRate = -1;

    int32 CurTime = -1;

    FTaskMonsterCircleData TaskTimeData;

    int32 TaskTickIndex = 0;

    TArray<FGameplayMessageListenerHandle> HandleList;


    UFUNCTION(BlueprintOverride)
    void BeginPlay()
    {
        this.SetReplicates(true);
        bIsInClient = Neon::ActorIsNetModeClient(this);
        if(DynamicVolMaterial ==  nullptr && VolMaterial != nullptr)
        {
            DynamicVolMaterial = Material::CreateDynamicMaterialInstance(VolMaterial);
        }

        if(DynamicVolMaterial3 ==  nullptr && VolMaterial3 != nullptr)
        {
            DynamicVolMaterial3 = Material::CreateDynamicMaterialInstance(VolMaterial3);
        }

        HandleList.Add(UGameplayMessageSubsystem::Get().RegisterOuterLevelInstanceListener(this, GameplayTags::Event_StateTree_Item_General_Init, this, n"OnInit", FTaskMonsterCircleData()));
    }
    
    UFUNCTION()
    void OnInit(FGameplayTag InTag, FTaskMonsterCircleData InStruct)
    {
        if (ActorId == InStruct.TaskItemId)
        {
            TaskTimeData = InStruct;
            // int32 CircleLen = InStruct.CircleLen;
            // float Scale = float(CircleLen)/float(10);
            this.SetActorScale3D(InStruct.BoxScale);
            //Capsule.OnComponentBeginOverlap.AddUFunction(this,n"TriggeredOnBeginOverlap");
            //Capsule.OnComponentEndOverlap.AddUFunction(this,n"TriggeredOnEndOverlap");
        }
    }

    UFUNCTION(BlueprintOverride)
    void Destroyed()
    {
        UGameplayMessageSubsystem GPMSubSystem = UGameplayMessageSubsystem::Get();
        if(IsValid(GPMSubSystem))
        {
            for(auto KeyValue : HandleList)
            {
                UGameplayMessageSubsystem::Get().UnregisterListener(KeyValue);
            }
        }
        HandleList.Empty();
    }

    // 开始重叠
    UFUNCTION()
    void TriggeredOnBeginOverlap(UPrimitiveComponent OverlappedComponent, AActor OtherActor, UPrimitiveComponent OtherComponent, int OtherBodyIndex, bool bFromSweep, const FHitResult&in Hit)
    {
        if (IsValid(OtherActor))
        {
            SetTimeStop(true);
        }
    }

    // 结束重叠
    UFUNCTION()
    void TriggeredOnEndOverlap(UPrimitiveComponent OverlappedComponent, AActor OtherActor, UPrimitiveComponent OtherComponent, int OtherBodyIndex)
    {
        SetTimeStop(false);
    }

    UFUNCTION(BlueprintOverride)
	void OnStateChanged()
	{
		Log(n"LogStateTree", "AMonsterCircle_ST::OnStateChanged");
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
                RpcShowTimeRate_NetMulticast(TimeRate,CircleState);
				break;
			default :
				Warning(n"LogStateTree", "AMonsterCircle_ST::OnStateChanged : unknown state!");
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

    UFUNCTION(NetMulticast)
    void RpcShowTimeRate_NetMulticast(int32 M_TimeRate,ETaskkMonsterCircleState M_CircleState)
    {
        ShowTime(M_TimeRate,M_CircleState);
    }

    UFUNCTION(NetMulticast)
    void RpcMonsterCircleHasMonster_NetMulticast()
    {
        if(bIsInClient)
        {
            ClientGameUitls::ShowCommonTips(NeonL10N::GetCodeText("Msg_MonsterCircleHasMonster")); 
        }
    }


    //服务端调用
    void ServerSetTime(FTaskMonsterCircleData M_TaskTimeData)
    {
        ETaskkMonsterCircleState M_CircleState = ETaskkMonsterCircleState::WaitForStartState;
        bool bTimeStart = false;
        if(M_TaskTimeData.CurTime > 0)
        {
            bTimeStart = true;
        }
        if(bTimeStart)
        {
            if(M_TaskTimeData.bTimeStop)
            {
                M_CircleState = ETaskkMonsterCircleState::PauseState;
            }else
            {
                M_CircleState = ETaskkMonsterCircleState::StartState;
            }
        }else
        {
            M_CircleState = ETaskkMonsterCircleState::WaitForStartState;
        }

        if(CircleState != M_CircleState)        {
            FTaskMessageStruct SendStruct;
            SendStruct.ItemActorId = this.ActorId;
            SendStruct.TaskActorId = this.GetOuterLevelInstanceOwnerTaskActorGuid();
            if(M_CircleState == ETaskkMonsterCircleState::PauseState)
            {
                RpcMonsterCircleHasMonster_NetMulticast();
                UGameplayMessageSubsystem::Get().BroadcastOuterLevelInstanceMessage(this,GameplayTags::Event_StateTree_MonsterCircle_TimePause,SendStruct);
            }else if(M_CircleState == ETaskkMonsterCircleState::StartState)
            {
                UGameplayMessageSubsystem::Get().BroadcastOuterLevelInstanceMessage(this,GameplayTags::Event_StateTree_MonsterCircle_TimeSart,SendStruct);
            }
        }

        CircleState = M_CircleState;

        float Rate = (M_TaskTimeData.CurTime/M_TaskTimeData.TotalTime) * 100;

        int32 TempTimeRate = Math::FloorToInt(Rate);

        int32 TempTime = Math::FloorToInt(M_TaskTimeData.CurTime);
        if(TempTime != CurTime)
        {
            FTaskMessageStruct InMsg;
            InMsg.TaskActorId = GetOuterLevelInstanceOwnerTaskActorGuid();
            InMsg.ItemActorId = ActorId;
            UGameplayMessageSubsystem::Get().BroadcastOuterLevelInstanceMessage(this, GameplayTags::Event_StateTree_Item_CircleTime, InMsg);
        }

        TimeRate = TempTimeRate;
        CurTime = TempTime;
        RpcShowTimeRate_NetMulticast(TimeRate,CircleState);
        
    }

    //客户端调用
    void ShowTime(float M_TimeRate,ETaskkMonsterCircleState M_CircleState)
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
                case ETaskkMonsterCircleState::WaitForStartState:
                    OnlyMark = 1;
                    MarkNum = 80908;
                    Blinkscale = 1;
                    Patternspeed = 0;
                    CColor = FLinearColor(1, 1, 1,1);
                break;

                case ETaskkMonsterCircleState::StartState:
                    OnlyMark = 0;
                    MarkNum = 60;
                    Blinkscale = 1;
                    Patternspeed = 1;
                    CColor = FLinearColor(1, 1, 1, 1);
                break;

                case ETaskkMonsterCircleState::PauseState:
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

            DynamicVolMaterial3.SetScalarParameterValue(n"Timer",M_TimeRate);
            DynamicVolMaterial3.SetScalarParameterValue(n"OnlyMark",OnlyMark);
            DynamicVolMaterial3.SetScalarParameterValue(n"MarkNum",MarkNum);
            VFXVolume.SetVariableMaterial(n"NS_Count",DynamicVolMaterial3);


            VFXVolume.SetVariableLinearColor(n"Linear Color",CColor);
            VFXVolume.SetFloatParameter(n"Blink_scale",Blinkscale);
            VFXVolume.SetFloatParameter(n"Pattern_speed",Patternspeed);
        }
        
    }

    void RunCircleTimeFuc(float DeltaSeconds)
    {
        if(TaskTimeData.CurTime < TaskTimeData.TotalTime)
        {
            if(!TaskTimeData.bTimeStop)
            {
                TaskTimeData.CurTime = TaskTimeData.CurTime + DeltaSeconds;
                if(TaskTimeData.CurTime > TaskTimeData.TotalTime)
                {
                    TaskTimeData.CurTime = TaskTimeData.TotalTime;
                }
               
            }
            ServerSetTime(TaskTimeData);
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
        if(!bIsInClient)
        {
            if(!TaskTimeData.bTimeStop)
            {
                RunCircleTimeFuc(DeltaSeconds);
            }

            if(TaskTickIndex % 10 == 0)
            {
                FVector BoxExtent = FVector(TaskTimeData.BoxScale.X * 2000 ,TaskTimeData.BoxScale.Y * 2000, 400);
                TArray<EObjectTypeQuery> QueryTypes;
                QueryTypes.Add(EObjectTypeQuery::NeonAIPawn);
                QueryTypes.Add(EObjectTypeQuery::NeonHugeAIPawn);
                TArray<AActor> Res = TArray<AActor>();
                System::BoxOverlapActorsWithOrientation(
                    this.GetActorLocation(), 
                    BoxExtent,
                    this.GetActorRotation(),
                    QueryTypes,
                    AActor,
                    TArray<AActor>(),
                    Res);
                if(Res.Num() > 0)
                {
                    bool bHas = false;
                    for(auto Value : Res)
                    {
                        FString ActorName = Neon::GetActorName(Value);
                        Log(f"MonsterCircle ActorName:{ActorName}");
                        ANeonCharacterBase CharacterBase = Cast<ANeonCharacterBase>(Value);
                        if(CharacterBase != nullptr)
                        {
                            if(CharacterBase.RoleType == ERoleType::Monster)
                            {
                                bHas = true;
                                Log(f"MonsterCircle Monster:{ActorName}");
                                break;
                            }
                        }

                    }
                    if(bHas)
                    {
                        SetTimeStop(true);
                        RunCircleTimeFuc(0);
                        RpcShowTimeRate_NetMulticast(TimeRate,CircleState);
                        Log(f"MonsterCircle:{Res.Num()}");
                    }else
                    {
                        SetTimeStop(false);
                    }
                    
                }else
                {
                    SetTimeStop(false);
                }
            }
            TaskTickIndex = TaskTickIndex + 1;
        }
       
    }
    
}

struct FTaskMonsterCircleData
{
    UPROPERTY(DisplayName = "任务物件ID")
    int32 TaskItemId;

    UPROPERTY(DisplayName = "防御时间")
    int32 TotalTime = 180;

    UPROPERTY(DisplayName = "防御框缩放")
    FVector BoxScale = FVector(0.5,0.5,0.5);

    // UPROPERTY(DisplayName = "防御圈半径")
    // int32 CircleLen =  45;

    // 当前进度
    float CurTime = 0;

    // 时间停止
    bool bTimeStop = true;

};


enum ETaskkMonsterCircleState
{
    //未开始
    WaitForStartState,
    //进度推进
    StartState,
    //进度暂停
    PauseState,
}