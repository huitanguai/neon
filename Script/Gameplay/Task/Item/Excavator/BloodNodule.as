//崇结节
class ABloodNodule:ATaskAIItemBase
{

     UPROPERTY(DefaultComponent, RootComponent)
    USceneComponent DefaultSceneRoot;

    UPROPERTY(DefaultComponent, Attach = DefaultSceneRoot ,Category = "Task" )
    UStaticMeshComponent StaticMesh1;

    UPROPERTY(DefaultComponent, Attach = DefaultSceneRoot,Category = "Task" )
    UStaticMeshComponent StaticMesh2;

    UPROPERTY(DefaultComponent, Attach = DefaultSceneRoot,Category = "Task" )
    UStaticMeshComponent StaticMesh3;

    UPROPERTY(Category = "Task", DisplayName = "关联LevelInstance1")
    TSoftObjectPtr<ALevelInstance> LS1;

    UPROPERTY(Category = "Task", DisplayName = "关联LevelInstance2")
    TSoftObjectPtr<ALevelInstance> LS2;

    UPROPERTY(Category = "Task", DisplayName = "关联LevelInstance3")
    TSoftObjectPtr<ALevelInstance> LS3;

    UPROPERTY(DefaultComponent,EditAnywhere,Attach = DefaultSceneRoot)
    UNiagaraComponent BuoyEffect;

    UPROPERTY(DefaultComponent,Attach = DefaultSceneRoot,Category = "Task" ,DisplayName = "爆炸特效")
    UNiagaraComponent NSRock;

    UPROPERTY(DefaultComponent,Attach = DefaultSceneRoot, Category = "task",DisplayName = "伤害动效")
    UNiagaraComponent Effect;

    UPROPERTY(Category = "Task" ,DisplayName = "爆炸音效")
    TObjectPtr<UAkAudioEvent> RockAudio;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Task" ,DisplayName = "血量配置")
    TArray<FBloodNoduleHealthData> HealthDataList;


    //UBloodNoduleUI BloodNoduleUI;

    int32 CurStage = 0;
    float32 CurArmor = 0;
    float32 CurHealth = 0;
    float32 TatolHealth = 0;


    bool bIsNetClent;
    bool bIsClient;

    FTimerHandle TimeHandle;

    bool bCanAtk = false;
    bool bOverlapFlag = false;

    UFUNCTION(BlueprintOverride)
    void BeginPlay()
    {
        bIsNetClent = Neon::ActorIsNetModeClient(this);
        bIsClient = Neon::IsClientOrStandalone(this);

        FGenericTeamId NewTeamID;
        NewTeamID.TeamID = 120;
        SetTeamId(NewTeamID);
  
    }


    UFUNCTION(BlueprintOverride)
	void OnStateChanged()
	{
        ETaskItemState CurSate = GetTaskItemState();
        switch(CurSate)
        {
            case ETaskItemState::State1:// 初始化
                bCanAtk = false;
                CurStage = 0;
                BuoyEffect.SetActive(false);
                BuoyEffect.SetHiddenInGame(true);
                break;
            case ETaskItemState::State2:// 可被采集
                SetCurStageData();
                bCanAtk = true;
                break;
            case ETaskItemState::State3://阶段损坏
                bCanAtk = false;
                ShowStageEffect();
                bOverlapFlag = true;
                Effect.SetActive(false);
                Effect.SetHiddenInGame(true);
                
                break;
            case ETaskItemState::State4://结束
                bCanAtk = false;
                ShowEndClip();
                Effect.SetActive(false);
                Effect.SetHiddenInGame(true);
                BuoyEffect.SetActive(false);
                BuoyEffect.SetHiddenInGame(true);
                break;
            default :
                Log("AExcavatorBit::OnStateChanged : unknown state!");
                break;
        }
	}

    UFUNCTION(BlueprintOverride)
    FNeonDamageResult OnReceiveDamage(FNeonDamageContext DamageContext)
    {
        FNeonDamageResult Result;
        if(!bIsNetClent && CurHealth > 0)
        {
            Log(f"ABloodNodule::OnReceiveDamage{DamageContext.Damage}");
            Effect.SetActive(true,true);
            Effect.SetHiddenInGame(false);
            if(DamageContext.Damage > CurArmor)
            {
                CurHealth -= DamageContext.Damage;
                Result.ActualDamage = DamageContext.Damage;
                RpcUpdateHealth_NetMulticast(CurStage,CurHealth,TatolHealth);
                if (CurHealth <= 0)
                {
                    Log(f"ABloodNodule::OnReceiveDamage {this.ActorId}");
                    CurHealth = 0;
                    Result.bWasFatal = true;
                    SetTaskItemState(ETaskItemState::State3);
                }

            }
                
        }
        return Result;
    }

    UFUNCTION(NetMulticast)
    void RpcUpdateHealth_NetMulticast(int32 M_CurStage,float32 M_CurHealth, float32 M_TatolHealth)
    {
        // if(BloodNoduleUI != nullptr)
        // {
        //     BloodNoduleUI.UpdateHealth(M_CurStage,M_CurHealth,M_TatolHealth);
        // }
        float Rate = (M_CurHealth/M_TatolHealth + (2 - M_CurStage))/3.0f;
        BuoyEffect.SetFloatParameter(n"Dissolve",Rate);

    }

    UFUNCTION(BlueprintOverride)
    bool IsActorAlive() const
    {
        return bCanAtk;
    }

    void SetCurStageData()
    {
        if(CurStage < HealthDataList.Num())
        {
            CurArmor = HealthDataList[CurStage].Armor;
            CurHealth =  HealthDataList[CurStage].Health;
            TatolHealth = HealthDataList[CurStage].Health;
            if(CurStage == 0)
            {
                StaticMesh1.SetHiddenInGame(false);
                StaticMesh2.SetHiddenInGame(true);
                StaticMesh3.SetHiddenInGame(true);
                BuoyEffect.SetActive(true,true);
                BuoyEffect.SetHiddenInGame(false);

                LS1.Get().SetActorHiddenInGame(false);
                LS2.Get().SetActorHiddenInGame(false);
                LS3.Get().SetActorHiddenInGame(false);

            }else if(CurStage == 1)
            {
                StaticMesh1.SetHiddenInGame(true);
                StaticMesh2.SetHiddenInGame(false);
                StaticMesh3.SetHiddenInGame(true);

                LS1.Get().SetActorHiddenInGame(true);
                LS2.Get().SetActorHiddenInGame(false);
                LS3.Get().SetActorHiddenInGame(false);
            }else
            {
                StaticMesh1.SetHiddenInGame(true);
                StaticMesh2.SetHiddenInGame(true);
                StaticMesh3.SetHiddenInGame(false);

                LS1.Get().SetActorHiddenInGame(true);
                LS2.Get().SetActorHiddenInGame(true);
                LS3.Get().SetActorHiddenInGame(false);
                // ALevelInstance LevelInstance;
                // LevelInstance.SetActorHiddenInGame()
            }
            NSRock.SetHiddenInGame(true);
            Effect.SetHiddenInGame(true);

            if(bIsClient)
            {
                // if(!ViewUtil::IsShowWnd(n"BloodNoduleUI"))
                // {
                //     FOnFinishAsyncCreateAndShowGameMainWnd BackCreate;
                //     BackCreate.BindUFunction(this, n"OnBloodNoduleUICreated");
                //     ViewUtil::ShowWndBack(n"BloodNoduleUI", BackCreate);
                // }
                BuoyEffect.SetActive(true);

            }
            
            
        }
    }

    // UFUNCTION()
    // void OnBloodNoduleUICreated(UWndBase NewWndObject)
    // {
    //     BloodNoduleUI = Cast<UBloodNoduleUI>(NewWndObject);
    // }

    void ShowStageEffect()
    {
        NSRock.SetHiddenInGame(false);
        NSRock.SetActive(true,true);
        AkGameplay::PostEvent(RockAudio, this, 0, FOnAkPostEventCallback());
        if(CurStage == 0)
        {
            StaticMesh1.SetHiddenInGame(true);
            StaticMesh2.SetHiddenInGame(false);

            LS1.Get().SetActorHiddenInGame(true);
        }else if(CurStage == 1)
        {
            StaticMesh2.SetHiddenInGame(true);
            StaticMesh3.SetHiddenInGame(false);

            LS2.Get().SetActorHiddenInGame(true);
        }else
        {
            StaticMesh3.SetHiddenInGame(true);
            LS3.Get().SetActorHiddenInGame(true);
        }

        CurStage = CurStage + 1;

        FTaskMessageStruct TaskMessageStruct;
        TaskMessageStruct.ItemActorId = this.ActorId;
        UGameplayMessageSubsystem::Get().BroadcastOuterLevelInstanceMessage(this,GameplayTags::Event_StateTree_Item_Progress,TaskMessageStruct);

        TimeHandle = System::SetTimer(this,f"NextStage",3,false);
    }

    UFUNCTION()
    void NextStage()
    {
        System::ClearTimer(this,f"NextStage");
        System::ClearAndInvalidateTimerHandle(TimeHandle);
        if(CurStage == HealthDataList.Num())
        {
            SetTaskItemState(ETaskItemState::State4);
        }else
        {
            SetTaskItemState(ETaskItemState::State2);
        }
    }

    void ShowEndClip()
    {
        // if(bIsClient)
        // {
        //     ViewUtil::HideWnd(n"BloodNoduleUI");
        // }
        
    }
     
    UFUNCTION(BlueprintOverride)
    void Tick(float DeltaSeconds)
    {
        // if(bIsClient)
        // {
        //      if(GetTaskItemState() == ETaskItemState::State2 || GetTaskItemState() == ETaskItemState::State3)
        //     {
        //         AActor Character = Gameplay::GetPlayerCharacter(0);
        //         if(Character != nullptr)
        //         {
        //             FVector MyLocation = Character.GetActorLocation();
        //             FVector ActorLocation = this.GetActorLocation();
                    
        //             FRotator DirRotation = Neon::FindLookAtRotation(MyLocation,ActorLocation);
        //             FRotator NewRotation = FRotator(0,DirRotation.Yaw - this.GetActorRotation().Yaw,0);
        //             BuoyEffect.SetRelativeRotation(NewRotation);
        //         }
        //     }
        // }
       
     }
    
}

struct FBloodNoduleHealthData
{
    UPROPERTY(DisplayName = "血量")
    float32 Health = 0;

    UPROPERTY(DisplayName = "护甲")
    float32 Armor = 0;
}