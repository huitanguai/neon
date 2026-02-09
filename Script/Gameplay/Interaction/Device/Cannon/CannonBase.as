//炮台类交互台
class ACannonBase : ATaskAIItemBase
{

    UPROPERTY(DefaultComponent, RootComponent)
    USceneComponent DefaultSceneRoot;

    UPROPERTY(DefaultComponent, Attach = DefaultSceneRoot)
    UBoxComponent Box;

    UPROPERTY(DefaultComponent, Attach = DefaultSceneRoot)
    //USkeletalMeshComponent SkeletalMesh;
    UStaticMeshComponent StaticMesh;

    UPROPERTY(DefaultComponent)
    UDeviceGiveAbilityComponent_AS SGAC;


    TArray<FGameplayMessageListenerHandle> HandleList;

    // client  start//
    bool bIsInClient;
    ECannonInteration ClientCannonInteration;

    UPROPERTY(DisplayName = "修理按鍵")
	FKey RepairKey = EKeys::F;

    UPROPERTY(DisplayName = "修理提交距离/米")
    float  RepairDistance = 3;

    UPROPERTY(DisplayName = "用于炮台电缆关联 Index")
    int32  Index = 0;
    // client  end//

    UPROPERTY(DisplayName = "受攻模式")
    ECannonHitMode  HitMode = ECannonHitMode::NoHit;

    ECannonHitMode  CurHitMode = ECannonHitMode::NoHit;
    

    float HealthNow;

    bool bCanAtk = true;

    bool bIsNetClent;

    UFUNCTION(BlueprintOverride)
    void BeginPlay()
    {
        this.SetReplicates(true);
        SGAC.OnAbilityEnd.AddUFunction(this, n"OnSubmitFinish");
        bIsInClient = Neon::IsClientOrStandalone(this);
        bIsNetClent = Neon::IsClient(this);
        HealthNow = Health;
        SetHitMode(CurHitMode);
        StaticMesh.SetCollisionProfileName(n"LyraPawnMesh");
        ULocationActorSubsystem LocationActorSubsystem = ULocationActorSubsystem::Get();
        if(LocationActorSubsystem != nullptr)
        {
            LocationActorSubsystem.ReregisterLocationActor(this.ActorId,this);
        }

    }

    UFUNCTION(BlueprintOverride)
	void OnStateChanged()
	{
        ETaskItemState CurSate = GetTaskItemState();
        if(bIsInClient)
        {
            Log(n"LogStateTree", "ACannonBase::OnStateChanged");
            switch(CurSate)
            {
                case ETaskItemState::State1://正常
                    RemoveEvent();
                    ClientShowCannonFault();
                    break;
                case ETaskItemState::State2://故障
                    ClientShowCannonRepair();
                    AddEvent();
                    break;
                case ETaskItemState::State3://恢复
                    ClientShowCannonFault();
                    RemoveEvent();
                    break;
                default :
                    Warning(n"LogStateTree", "ACannonBase::OnStateChanged : unknown state!");
                    break;
            }
        }
        if(!bIsNetClent)
        {
            if(CurSate == ETaskItemState::State2)
            {
                SetHitMode(ECannonHitMode::NoHit);

            }else if(CurSate == ETaskItemState::State3)
            {
                SetHitMode(HitMode);
                HealthNow = Health;
            }
        }
		
	}

    void AddEvent()
    {
        FGameplayMessageListenerHandle InteractEvent1 = UGameplayMessageSubsystem::Get().RegisterOuterLevelInstanceListener(this, GameplayTags::Event_StateTree_Item_GetItem,this,n"OnReciveGetItemTag",TaskStateTreeType::FTaskCollectItemStruct());
        FGameplayMessageListenerHandle InteractEvent2 = UGameplayMessageSubsystem::Get().RegisterOuterLevelInstanceListener(this, GameplayTags::Event_StateTree_Item_ResetItemDevice,this,n"OnReciveResetTag",TaskStateTreeType::FTaskCollectItemStruct());
        HandleList.Add(InteractEvent1);
        HandleList.Add(InteractEvent2);
    }

    void RemoveEvent()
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

    UFUNCTION()
    void OnReciveGetItemTag(FGameplayTag GameTag,TaskStateTreeType::FTaskCollectItemStruct InStruct)
    {
        if(this.ActorId == InStruct.ItemActorId)
        {
            ETaskItemState CurState = GetTaskItemState();
            if(CurState == ETaskItemState::State2)
            {
                SetClientCannonInteration(ECannonInteration::Repair);
            }
        }
        
    }

    UFUNCTION()
    void OnReciveResetTag(FGameplayTag GameTag,TaskStateTreeType::FTaskCollectItemStruct InStruct)
    {
        if(this.ActorId == InStruct.ItemActorId)
        {
            ETaskItemState CurState = GetTaskItemState();
            if(CurState == ETaskItemState::State2)
            {
                SetClientCannonInteration(ECannonInteration::Normal);
            }
        }
        
    }

    UFUNCTION(BlueprintEvent)
    void SetClientCannonInteration(ECannonInteration CannonState)
    {
        ClientCannonInteration = CannonState;
        FString ActorName = Neon::GetActorName(this);
        if(ClientCannonInteration == ECannonInteration::Repair)
        {
            TaskUtil::AddBuoyActor(ActorName,this);
            TaskUtil::BindKey(this,n"KeyboardPress");

        }else
        {
            TaskUtil::RemoveBuoyActor(ActorName);
            TaskUtil::UnBindKey(this,n"KeyboardPress");
        }
    }

    UFUNCTION(BlueprintEvent)
    void ClientShowCannonFault()
    {
        SetClientCannonInteration(ECannonInteration::Normal);

    }

    UFUNCTION(BlueprintEvent)
    void ClientShowCannonRepair()
    {
        SetClientCannonInteration(ECannonInteration::Normal);
    }

    UFUNCTION()
    void KeyboardPress(FKey InKey, EInputEvent InInputEvent)
    {
        ACharacter Character = Gameplay::GetPlayerCharacter(0);
        if (!IsValid(Character) || !IsValid(this))
        {
            Log(f"ACannonBase::KeyboardPress nullptr");
            return;
        }
        
        if (InKey == RepairKey && InInputEvent == EInputEvent::IE_Pressed)
        {
            if(ClientCannonInteration == ECannonInteration::Repair)
            {
                FVector CharacterLoc = Character.GetActorLocation();
                FVector ItemLoc = this.GetActorLocation();
                float Dis = CharacterLoc.Distance(ItemLoc) / 100.f;
                if(Dis <= RepairDistance )
                {
                    TaskStateTreeType::FTaskCollectItemStruct Msg;
                    Msg.PlayerUID = InteractDeviceUtil::GetLocalPlayerState(GetWorld()).GetPlayerUID();
                    Msg.ItemActorId = this.ActorId;
                    UGameplayMessageSubsystem::Get().BroadcastOuterLevelInstanceMessage(this,GameplayTags::Event_StateTree_Item_SubmitItem,Msg);

                    UTaskItemComponent TaskItemComponent = TaskUtil_ST::Client_GetTaskItemComponent();
                    if(TaskItemComponent != nullptr)
                    {
                        TaskItemComponent.SendSubmitGACannonBase_Server(TaskUtil::GetMyPlayerUID(),this);
                    }
                    SetClientCannonInteration(ECannonInteration::Normal);
                }
            }
           
        }
    }

    UFUNCTION(BlueprintOverride)
    FNeonDamageResult OnReceiveDamage(FNeonDamageContext DamageContext)
    {
        FNeonDamageResult Result;
        if(!bIsNetClent && HealthNow > 0)
        {
            // if( DamageContext.DamageHitResult.GetComponent() == StaticMesh)
            // {
                Log(f"ACannonBase::OnReceiveDamage");
                HealthNow -= DamageContext.Damage;
                Result.ActualDamage = DamageContext.Damage;
                if (HealthNow <= 0)
                {
                    Log(f"ACannonBase::OnReceiveDamage {this.ActorId}");
                    HealthNow = 0;
                    Result.bWasFatal = true;
                    SetTaskItemState(ETaskItemState::State2);

                    FTaskMessageStruct SendStruct;
                    SendStruct.ItemActorId = this.ActorId;
                    SendStruct.TaskActorId = this.GetOuterLevelInstanceOwnerTaskActorGuid();
                    UGameplayMessageSubsystem::Get().BroadcastOuterLevelInstanceMessage(this,GameplayTags::Event_StateTree_Item_CannonUpdate,SendStruct);

                    // TaskStateTreeType::FTaskCollectItemStruct Msg;
                    // Msg.PlayerUID = InteractDeviceUtil::GetLocalPlayerState(GetWorld()).GetPlayerUID();
                    // Msg.ItemActorId = this.ActorId;
                    // UGameplayMessageSubsystem::Get().BroadcastOuterLevelInstanceMessage(this,GameplayTags::Event_StateTree_Item_SubmitItem,Msg);
                }

           // }
        }
        return Result;
    }

    void SetHitMode(ECannonHitMode  M_HitMode)
    {
        CurHitMode = M_HitMode;
        FGenericTeamId NewTeamID;
        switch(CurHitMode)
        {
            case ECannonHitMode::NoHit:
                NewTeamID.TeamID = 1;
                SetTeamId(NewTeamID);
                //ETeamAttitude::Neutral
            break;

            case ECannonHitMode::MonsterCanHit:
                NewTeamID.TeamID = 1;
                SetTeamId(NewTeamID);
            break;

            case ECannonHitMode::PlayerCanHit:
                NewTeamID.TeamID = 120;
                SetTeamId(NewTeamID);
            break;

            case ECannonHitMode::AllCanHit:
                NewTeamID.TeamID = 3;
                SetTeamId(NewTeamID);
            break;
        }
    }

    UFUNCTION(BlueprintOverride)
    bool IsActorAlive() const
    {
        return bCanAtk;
    }

    UFUNCTION()
    void OnSubmitFinish(bool Result)
    {
        if(Neon::IsDedicatedServerOrStandalone(this))
        {
            SetTaskItemState(ETaskItemState::State3);
            FTaskMessageStruct SendStruct;
            SendStruct.ItemActorId = ActorId;
            SendStruct.TaskActorId = GetOuterLevelInstanceOwnerTaskActorGuid();
            UGameplayMessageSubsystem::Get().BroadcastOuterLevelInstanceMessage(this,GameplayTags::Event_StateTree_Task_FinishActorInteraction, SendStruct);
            UGameplayMessageSubsystem::Get().BroadcastOuterLevelInstanceMessage(this,GameplayTags::Event_StateTree_Item_CannonUpdate,SendStruct);
        }
    }

    
}

// 客户端用
enum ECannonInteration
{
    //初始状态
    Normal,
    //修理 装填状态
    Repair,
}

enum ECannonHitMode
{
    // 不受攻击
    NoHit,
    // 怪物可攻击
    MonsterCanHit,
    //角色可攻击
    PlayerCanHit,
    //都可攻击
    AllCanHit,
}
