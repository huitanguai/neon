//崇血栓
class ABloodThrombus:ATaskAIItemBase
{

    UPROPERTY(DefaultComponent, RootComponent)
    USceneComponent DefaultSceneRoot;

    UPROPERTY(DefaultComponent, Attach = DefaultSceneRoot ,Category = "Task" ,DisplayName = "拼装根")
    USceneComponent AssembleRootMesh;

    UPROPERTY(DefaultComponent,Attach = DefaultSceneRoot,Category = "Task" ,DisplayName = "爆炸特效")
    UNiagaraComponent NSRock;

    UPROPERTY(DefaultComponent,Attach = DefaultSceneRoot, Category = "Task",DisplayName = "受击特效")
    UNiagaraComponent Effect;

    UPROPERTY(Category = "Task" ,DisplayName = "爆炸音效")
    TObjectPtr<UAkAudioEvent> RockAudio;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Task" ,DisplayName = "最大血量")
    float32 MaxHealth = 100;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Task" ,DisplayName = "护甲")
    float32 Armor = 0;

    float32 CurHealth = 0;


    bool bIsNetClent;
    bool bIsClient;

    bool bCanAtk = false;
    bool bOverlapFlag = false;

    bool bHasBroadcastKillSceneDestroyable = false;

    private FNeonDamageContext LastBreakDamageContext;
    private FTimerHandle DestroyFinishTimerHandle;
    private const float32 DestroyVfxDuration = 2.0f;

    private bool bBuoyAdded = false;
    private bool bBuoyRetryTimerActive = false;
    private int32 BuoyRetryCount = 0;
    private const int32 MaxBuoyRetryCount = 30;

    UFUNCTION(BlueprintOverride)
    void BeginPlay()
    {
        bIsNetClent = Neon::ActorIsNetModeClient(this);
        bIsClient = Neon::IsClientOrStandalone(this);

        FGenericTeamId NewTeamID;
        NewTeamID.TeamID = 120;
        SetTeamId(NewTeamID);

        if(bIsClient)
        {
            System::SetTimer(this,f"TempUseSatrt",3,false);
        }else
        {
            SetTaskItemState(ETaskItemState::State2);
        }
        
    }

    UFUNCTION()
    void TempUseSatrt()
    {
        SetTaskItemState(ETaskItemState::State2);
        System::ClearTimer(this,f"TempUseSatrt");
    }


    UFUNCTION(BlueprintOverride)
	void OnStateChanged()
	{
        ETaskItemState CurSate = GetTaskItemState();
        switch(CurSate)
        {
            case ETaskItemState::State1:// 初始化
                bCanAtk = false;
                CurHealth = 0;
                ResetFx();
                SetBuoyShow(false);
                SetActorHiddenInGame(true);
                break;
            case ETaskItemState::State2:// 可被采集
                InitHealthData();
                ResetFx();
                SetActorHiddenInGame(false);
                SetAllStaticMeshesHidden(false);
                bCanAtk = true;
                break;
            case ETaskItemState::State3://被击毁
                bCanAtk = false;
                bOverlapFlag = true;
                if(!bIsNetClent)
                {
                    BroadcastDestroyed_Server();
                    RpcOnDestroyed_NetMulticast();
                    StartDestroyFinishTimer_Server();
                }
                break;
            case ETaskItemState::State4://结束
                bCanAtk = false;
                SetBuoyShow(false);
                StopDestroyFinishTimer();
                ResetFx();
                SetActorHiddenInGame(true);
                break;
            case ETaskItemState::State5: //激活浮标
                SetBuoyShow(true);
                break;
            default :
                Log("AExcavatorBit::OnStateChanged : unknown state!");
                break;
        }
	}

    private void InitHealthData()
    {
        CurHealth = MaxHealth;
        if(CurHealth <= 0)
        {
            CurHealth = 1;
            Log(f"ABloodThrombus::InitHealthData MaxHealth invalid, fallback to 1, ActorId:{ActorId}");
        }

        if(Armor < 0)
        {
            Armor = 0;
        }
    }

    private void ResetFx()
    {
        if(NSRock != nullptr)
        {
            NSRock.SetActive(false);
            NSRock.SetHiddenInGame(true);
        }
        if(Effect != nullptr)
        {
            Effect.SetActive(false);
            Effect.SetHiddenInGame(true);
        }
    }

    private void SetAllStaticMeshesHidden(bool bShouldHidden)
    {
        TArray<UStaticMeshComponent> Meshes = LyraSystem::FindComponentsByClass(this, UStaticMeshComponent, true);
        for(auto MeshComp : Meshes)
        {
            if(MeshComp == nullptr)
            {
                continue;
            }
            if(IsComponentUnderRoot(AssembleRootMesh, MeshComp))
            {
                MeshComp.SetHiddenInGame(bShouldHidden);
            }
        }
    }

    private bool IsComponentUnderRoot(USceneComponent Root, USceneComponent Target) const
    {
        if(Root == nullptr || Target == nullptr)
        {
            return false;
        }

        USceneComponent Current = Target;
        while(Current != nullptr)
        {
            if(Current == Root)
            {
                return true;
            }
            Current = Current.GetAttachParent();
        }
        return false;
    }

    private bool IsTaskBeamHudReady() const
    {
        if(!bIsClient)
        {
            return false;
        }

        auto ClientSysMgr = UNeonClientSysMgr::Get();
        if(ClientSysMgr == nullptr)
        {
            return false;
        }

        return ClientSysMgr.GameMainWndMgr != nullptr;
    }

    private void SetBuoyShow(bool bValue)
    {
        if(!bIsClient)
        {
            return;
        }

        if(bValue)
        {
            TryAddBuoy();
        }
        else
        {
            RemoveBuoy();
        }
    }

    private void TryAddBuoy()
    {
        if(bBuoyAdded)
        {
            return;
        }

        if(!IsTaskBeamHudReady())
        {
            StartRetryAddBuoy();
            return;
        }

        FString ActorName = Neon::GetActorName(this);
        TaskUtil::AddBuoyActor(ActorName, this);
        bBuoyAdded = true;

        StopRetryAddBuoy();
    }

    private void RemoveBuoy()
    {
        StopRetryAddBuoy();

        if(!bBuoyAdded)
        {
            return;
        }

        FString ActorName = Neon::GetActorName(this);
        TaskUtil::RemoveBuoyActor(ActorName);
        bBuoyAdded = false;
    }

    private void StartRetryAddBuoy()
    {
        if(bBuoyRetryTimerActive)
        {
            return;
        }

        bBuoyRetryTimerActive = true;
        BuoyRetryCount = 0;
        System::SetTimer(this, f"RetryAddBuoy", 0.5f, true);
    }

    private void StopRetryAddBuoy()
    {
        if(!bBuoyRetryTimerActive)
        {
            return;
        }

        bBuoyRetryTimerActive = false;
        System::ClearTimer(this, f"RetryAddBuoy");
    }

    UFUNCTION()
    private void RetryAddBuoy()
    {
        if(!bIsClient)
        {
            StopRetryAddBuoy();
            return;
        }

        BuoyRetryCount++;
        if(BuoyRetryCount > MaxBuoyRetryCount)
        {
            StopRetryAddBuoy();
            Log(f"ABloodThrombus::RetryAddBuoy reach max retry, ActorId:{ActorId}");
            return;
        }

        if(IsTaskBeamHudReady())
        {
            TryAddBuoy();
        }
    }

    UFUNCTION(BlueprintOverride)
    FNeonDamageResult OnReceiveDamage(FNeonDamageContext DamageContext)
    {
        FNeonDamageResult Result;
        if(!bIsNetClent && CurHealth > 0)
        {
            Log(f"ABloodThrombus::OnReceiveDamage Damage:{DamageContext.Damage} ActorId:{ActorId}");

            float32 RealDamage = DamageContext.Damage - Armor;
            if(RealDamage <= 0)
            {
                return Result;
            }

            CurHealth -= RealDamage;
            Result.ActualDamage = RealDamage;
            RpcPlayHitFx_NetMulticast();

            if (CurHealth <= 0)
            {
                CurHealth = 0;
                Result.bWasFatal = true;
                LastBreakDamageContext = DamageContext;
                SetTaskItemState(ETaskItemState::State3);
            }
                
        }
        return Result;
    }

    UFUNCTION(NetMulticast)
    void RpcPlayHitFx_NetMulticast()
    {
        if(Effect != nullptr)
        {
            Effect.SetActive(true,true);
            Effect.SetHiddenInGame(false);
        }
    }

    UFUNCTION(BlueprintOverride)
    bool IsActorAlive() const
    {
        return bCanAtk;
    }

    private void StopDestroyFinishTimer()
    {
        System::ClearTimer(this, f"FinishDestroy_Server");
        System::ClearAndInvalidateTimerHandle(DestroyFinishTimerHandle);
    }

    private void StartDestroyFinishTimer_Server()
    {
        StopDestroyFinishTimer();
        DestroyFinishTimerHandle = System::SetTimer(this, f"FinishDestroy_Server", DestroyVfxDuration, false);
    }

    UFUNCTION()
    private void FinishDestroy_Server()
    {
        StopDestroyFinishTimer();
        if(!bIsNetClent)
        {
            SetTaskItemState(ETaskItemState::State4);
        }
    }

    private void BroadcastDestroyed_Server()
    {
        if(bHasBroadcastKillSceneDestroyable)
        {
            return;
        }
        bHasBroadcastKillSceneDestroyable = true;

        FLyraLocationActorBaseParam ParamData;
        ParamData.DamageContext = LastBreakDamageContext;
        ParamData.ActorTarget = this;
        ParamData.Target = Cast<ALocationActorBase>(this);
        UGameplayMessageSubsystem::Get().BroadcastMessage(GameplayTags::Event_Task_KillSceneDestroyable, ParamData);

        FTaskMessageStruct TaskMsgParamData;
        TaskMsgParamData.TaskActorId = TaskUtil_ST::GetActorOuterLevelInstanceGUID(this);
        TaskMsgParamData.ItemActorId = ActorId;
        UGameplayMessageSubsystem::Get().BroadcastOuterLevelInstanceMessage(this, GameplayTags::Event_StateTree_Task_KillSceneDestroyable, TaskMsgParamData);

        Log(f"ABloodThrombus::BroadcastDestroyed ActorId:{ActorId}");
    }

    UFUNCTION(NetMulticast)
    void RpcOnDestroyed_NetMulticast()
    {
        if(bIsClient)
        {
            SetBuoyShow(false);
        }

        SetAllStaticMeshesHidden(true);

        if(Effect != nullptr)
        {
            Effect.SetActive(false);
            Effect.SetHiddenInGame(true);
        }

        if(NSRock != nullptr)
        {
            NSRock.SetHiddenInGame(false);
            NSRock.SetActive(true,true);
        }

        if(RockAudio != nullptr)
        {
            AkGameplay::PostEvent(RockAudio, this, 0, FOnAkPostEventCallback());
        }
    }
    
}
