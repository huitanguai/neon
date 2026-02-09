//陷阱
class AExTrap:ANeonTaskItemActorBase
{
    UPROPERTY(DefaultComponent, RootComponent)
    USceneComponent DefaultSceneRoot;

    UPROPERTY(DefaultComponent, Attach = DefaultSceneRoot, DisplayName = "陷阱门左")
    UStaticMeshComponent LeftDoor;

    UPROPERTY(DefaultComponent, Attach = DefaultSceneRoot, DisplayName = "陷阱门右")
    UStaticMeshComponent RightDoor;

    UPROPERTY(DefaultComponent, Attach = DefaultSceneRoot, DisplayName = "陷阱框")
    UStaticMeshComponent Frame;

    //TSoftObjectPtr<ASkeletalMeshActor> DoorMesh;

    
    UPROPERTY(DefaultComponent, Attach = DefaultSceneRoot,DisplayName = "伤害盒子")
    UBoxComponent DamageBox;

    UPROPERTY(DefaultComponent, Attach = DefaultSceneRoot,DisplayName = "怪物死亡延长盒子")
    UBoxComponent MonsterDeathTimeBox;

    TMap<FString,ANeonAICharacter> DropMonsterList;
    TMap<FString,ANeonAICharacter> DeathpMonsterList;

    // 公共的业务伤害字段
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "task")
	FNeonUnifiedDamageConfig CommonDamageConfig;

    // 陷阱关闭时间
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "task")
	int32 CloseTime = 30;
    float LeftCloseTime = 0;

    ETaskExTrapDoorState ExTrapDoorState = ETaskExTrapDoorState::Normal;
    float Speed = 0;
    float AddRate = 0.2f;
    float CurRoll = 0;
    float ToRoll = 0;
    

    // 当前
    UPROPERTY(BlueprintReadOnly,Replicated,ReplicatedUsing = OnRep_RepDropNum)
    int32 CurDropNum;

    bool bIsNetClent;
    bool bIsClient;
    

    TArray<FGameplayMessageListenerHandle> HandleList;

    FVector MenLoction;

    UFUNCTION(BlueprintOverride)
    void BeginPlay()
    {
        bIsNetClent = Neon::ActorIsNetModeClient(this);
        bIsClient = Neon::IsClientOrStandalone(this);
        SetTaskItemState(ETaskItemState::State3);
        
    }

    UFUNCTION(BlueprintOverride)
    void EndPlay(EEndPlayReason EndPlayReason)
    {
        
        ClearEvent();
    }

    void ClearEvent()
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
        DamageBox.OnComponentBeginOverlap.Clear();
    }

    UFUNCTION(BlueprintOverride)
	void OnStateChanged()
	{
        ETaskItemState CurSate = GetTaskItemState();
        ClearEvent();
        Log(f"AExTrap OnStateChanged {CurSate}");
        switch(CurSate)
        {
            case ETaskItemState::State1:// 初始化
                
                CurDropNum = 0;
                break;
            case ETaskItemState::State2://陷阱任务开始

                break;
            case ETaskItemState::State3://打开陷阱
                LeftCloseTime = CloseTime;
                OPenDoor();
                break;
            case ETaskItemState::State4://关闭陷阱
                DropMonsterList.Empty();
                CloseDoor();
                break;
            case ETaskItemState::State5://结束任务
                DropMonsterList.Empty();
                DeathpMonsterList.Empty();
                break;
            default :
                Log(f"AExTrap::OnStateChanged : unknown state :{CurSate}!");
                break;
        }
        if(!bIsNetClent)
        {
            if(CurSate == ETaskItemState::State2 || CurSate == ETaskItemState::State3 || CurSate == ETaskItemState::State4)
            {
                HandleList.Add(UGameplayMessageSubsystem::Get().RegisterListener(GameplayTags::Event_Task_KillMonster,this,n"TaskKillMonster",FLyraLocationActorBaseParam()));
                if(CurSate == ETaskItemState::State3)
                {
                    DamageBox.OnComponentBeginOverlap.AddUFunction(this,n"TriggeredOnComponentBeginOverlap");
                }
            }
        }
	}

    UFUNCTION(BlueprintOverride)
    void Tick(float DeltaSeconds)
    {
        if(!bIsNetClent)
        {
            if(LeftCloseTime > 0)
            {
                LeftCloseTime = LeftCloseTime - DeltaSeconds;
                if(LeftCloseTime <= 0)
                {
                    LeftCloseTime = 0;
                    SetTaskItemState(ETaskItemState::State4);
                }
            }
        }
        if(bIsClient)
        {
            if(ExTrapDoorState == ETaskExTrapDoorState::Open)
            {
                Speed = Speed + AddRate;
                CurRoll = CurRoll - Speed;
                if(CurRoll <= ToRoll)
                {
                    CurRoll = ToRoll;
                    ExTrapDoorState = ETaskExTrapDoorState::Normal;
                }
                LeftDoor.SetRelativeRotation(FRotator(0,0,CurRoll));
                RightDoor.SetRelativeRotation(FRotator(0,0,-CurRoll));

            }else if(ExTrapDoorState == ETaskExTrapDoorState::close)
            {
                Speed = Speed - AddRate;
                CurRoll = CurRoll + Speed;
                if(CurRoll >= ToRoll)
                {
                    CurRoll = ToRoll;
                    ExTrapDoorState = ETaskExTrapDoorState::Normal;
                }
                LeftDoor.SetRelativeRotation(FRotator(0,0,CurRoll));
                RightDoor.SetRelativeRotation(FRotator(0,0,-CurRoll));
            }
        }

    }

    void OPenDoor()
    {
        CurRoll = LeftDoor.GetRelativeRotation().Roll;
        ToRoll = -90;
        Speed = 0;
        ExTrapDoorState = ETaskExTrapDoorState::Open;
    }

    void CloseDoor()
    {
        CurRoll = LeftDoor.GetRelativeRotation().Roll;
        ToRoll = 0;
        Speed = 14;
        ExTrapDoorState = ETaskExTrapDoorState::close;
    }


    UFUNCTION()
    void TaskKillMonster(FGameplayTag GameTag,FLyraLocationActorBaseParam& Param)
    {
        Log(f"TaskKillMonster{Param.ActorTarget}");
        if(Param.ActorTarget != nullptr)
        {
            ANeonAICharacter Monster = Cast<ANeonAICharacter>(Param.ActorTarget);
            if(Monster != nullptr)
            {
                FVector MonsterLocation =  Monster.GetActorLocation();
                bool bInbox = Math::IsPointInBox(MonsterLocation,MonsterDeathTimeBox.GetWorldLocation(),MonsterDeathTimeBox.GetBoundsExtent());
                if(bInbox)
                {
                    FString ActorName = Neon::GetActorName(Monster);
                    // 设置怪物死亡时间
                    //Monster.DeathCountdownDuration = 500;
                    if(DeathpMonsterList.Contains(ActorName))
                    {
                        DeathpMonsterList[ActorName] = Monster;
                    }else
                    {
                        DeathpMonsterList.Add(ActorName,Monster);
                    }
                }
                
            }
        }
    }


    UFUNCTION()
    void TriggeredOnComponentBeginOverlap(UPrimitiveComponent OverlappedComponent, AActor OtherActor, UPrimitiveComponent OtherComponent, int OtherBodyIndex, bool bFromSweep, const FHitResult&in Hit)
    {
        FExDamageContext ExDamageContext;
        ExDamageContext.Hit = Hit;
        ExDamageContext.OtherActor = OtherActor;
        ExTakeDamage(ExDamageContext);
    }

    void ExTakeDamage(FExDamageContext ExDamageContext)
    {
        if (IsValid(ExDamageContext.OtherActor))
        {
            ETaskItemState CurState = GetTaskItemState();
            FString ActorName = Neon::GetActorName(ExDamageContext.OtherActor);
            if(CurState == ETaskItemState::State3)
            {
                ANeonAICharacter Monster = Cast<ANeonAICharacter>(ExDamageContext.OtherActor);
                if(Monster != nullptr)
                {
                    Log(f"ExTakeDamage Monster:{ActorName}");
                    if(!DropMonsterList.Contains(ActorName))
                    {
                        DropMonsterList.Add(ActorName,Monster);
                        CurDropNum = CurDropNum + 1;
                        RpcUpdateDropNum_NetMulticast();
                        FTaskItemProgressData TaskItemProgressData;
                        TaskItemProgressData.ItemActorId = this.ActorId;
                        UGameplayMessageSubsystem::Get().BroadcastMessage(GameplayTags::Event_StateTree_Item_Progress, TaskItemProgressData);
                    }

                    if(DeathpMonsterList.Contains(ActorName))
                    {
                        // 设置怪物死亡时间
                        //Monster.DeathCountdownDuration = 5;
                        DeathpMonsterList.Remove(ActorName);
                    }
                }

                FNeonDamageContext DamageContext;
                DamageContext.Instigator = this;
                //DamageContext.DamageCauser = nullptr;
                DamageContext.DamageHitResult = ExDamageContext.Hit;
                DamageContext.Damage = CommonDamageConfig.Damage;
                DamageContext.CommonDamageInfo = CommonDamageConfig.CommonDamageInfo;

                DamageContext.DamageTypeTag = CommonDamageConfig.DamageTypeTag;

                DamageContext.DamageCauserExtendInfo.CauserOrigin = ExDamageContext.Hit.TraceStart;
                UNeonHitCommon::ApplyDamage(ExDamageContext.OtherActor, DamageContext);
                Log(f"AExTrap.ExTakeDamage:{ActorName},DamageContext.Damage:{CommonDamageConfig.Damage}");
                
            }
            Log(f"AExTrap.ExTakeDamage:{ActorName},Damage:{CommonDamageConfig.Damage},CurState:{CurState}");
        }
    }



    UFUNCTION()
    void OnRep_RepDropNum()
    {
        UpdateDropNum();
    }

    UFUNCTION(NetMulticast)
    void RpcUpdateDropNum_NetMulticast()
    {
        if(bIsClient)
        {
            UpdateDropNum();
        }
    }

    void UpdateDropNum()
    {
        
    }


}

enum ETaskExTrapDoorState
{
	Normal,
	Open,
	close,
};

