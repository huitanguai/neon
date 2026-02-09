class ATaskFogActor : ANeonAISceneDestroyable
{

    //UPROPERTY(DefaultComponent, EditAnywhere, Attach = DefaultsRootSceneComponent)
    //UStaticMeshComponent TreeMeshComponent;

    UPROPERTY(DefaultComponent,BlueprintReadWrite,EditAnywhere)
    UMiasmaPoisonFogComponent NsFog;

    UPROPERTY(DefaultComponent,EditAnywhere,Attach = DefaultsRootSceneComponent)
    UNiagaraComponent NSRock;

    UPROPERTY(Category = "Destroyable")
    TObjectPtr<UAkAudioEvent> RockAudio;
    //伤害类型计算衰减系数集合
	UPROPERTY(EditAnywhere, DisplayName = "本体衰减系数集合",Category = "Destroyable")
    TArray<FScriptNeonAISpawnHiveDamageType> DamageTypeCoefficients;

    UPROPERTY(DefaultComponent,EditAnywhere,Attach = DefaultsRootSceneComponent)
    USceneComponent ParticleJetFogRoot;

    UFUNCTION(BlueprintOverride)
    void BeginPlay()
    {
        //RockAudio.LoadAsync(FOnSoftObjectLoaded());
        ExplosionCall.AddUFunction(this,n"OnExplosionCall");
        NSRock.SetHiddenInGame(true);
        PrimitiveComponent.SetHiddenInGame(false);
        NsFog.OpenFog();
        Log(n"MiasmaPoisonFog", "BeginPlay() " + (HasAuthority() ? "MiasmaServer." : "MiasmaClient."));
    }

    UFUNCTION()
    void OnExplosionCall(bool bIsExplosion)
    {
        //TreeMeshComponent.SetHiddenInGame(true,true);
        NSRock.SetHiddenInGame(false);
        NSRock.Activate();
        AkGameplay::PostEvent(RockAudio, this, 0, FOnAkPostEventCallback());

        for(auto np : ParticleJetFogRoot.GetChildrenComponentsByClass(UNiagaraComponent, true))
        {
            np.SetActive(false,true);
            np.SetHiddenInGame(true);
        }

        PrimitiveComponent.DestroyComponent(PrimitiveComponent);
        Log(n"MiasmaPoisonFog", "OnExplosionCall() " + (HasAuthority() ? "MiasmaServer." : "MiasmaClient."));
        NsFog.CloseFog();

        if(HasAuthority())
        {
            FTaskMessageStruct TaskMsgParamData;
            TaskMsgParamData.TaskActorId = TaskUtil_ST::GetActorOuterLevelInstanceGUID(this);
            TaskMsgParamData.ItemActorId = ActorId;
            UGameplayMessageSubsystem::Get().BroadcastOuterLevelInstanceMessage(this, GameplayTags::Event_StateTree_Task_KillSceneDestroyable, TaskMsgParamData);
        }
    }

    UFUNCTION(BlueprintOverride)
    FNeonDamageResult OnReceiveDamage(FNeonDamageContext DamageContext)
    {
        FNeonDamageResult Result;
        if (HasAuthority() && HealthNow >= 0)
        {
            //只有打到这个才算真的打中，其他挂载组件不算
            //if (DamageContext.DamageHitResult.GetComponent() == PrimitiveComponent)
            //{
                float32 LocalDamage = DamageContext.Damage;
                for(const FScriptNeonAISpawnHiveDamageType& LocalDamageTypeCoefficient : DamageTypeCoefficients)
                {
                    if(DamageContext.DamageTypeTag.MatchesAny(LocalDamageTypeCoefficient.DamageTypeContainer))
                    {
                        LocalDamage = LocalDamage * LocalDamageTypeCoefficient.DamageScale;
                    }
                }
                HealthNow -= (LocalDamage);
                Result.ActualDamage = LocalDamage;
                if (HealthNow < 0)
                {
                    //UE_LOG(n"LogTemp", ELogVerbosity::Log, f"{this.GetName()} ::OnReceiveDamage() Damage:{Result.ActualDamage} Net:{GetWorld().GetNetMode()}");
                    Result.bWasFatal = true;
                    OnSetExplosion(true);
                    //UnLua::CallTableFunc(UnLua::GetState(), "CppCallLua", "KillMonster2", DamageContext, this);
                    UGameplayMessageSubsystem MessageSubsystem = UGameplayMessageSubsystem::Get();
                    FGameplayTag MyTag = FGameplayTag::RequestGameplayTag(FName("Event.Task.KillSceneDestroyable"));
                    FLyraLocationActorBaseParam ParamData;
                    ParamData.DamageContext = DamageContext;
                    ParamData.Target = this;
                    MessageSubsystem.BroadcastMessage(MyTag, ParamData);
                }
            //}
        }
        return Result;
    }

    UFUNCTION(BlueprintOverride)
    void Tick(float DeltaSeconds)
    {
        NsFog.MiasmaPoisonFogTick(DeltaSeconds);
    }

    UFUNCTION(CallInEditor, Category = "Destroyable")
    void CloseFog()
    {
        NsFog.CloseFog();
    }
    UFUNCTION(CallInEditor, Category = "Destroyable")
    void OpenFog()
    {
        NsFog.OpenFog();
    }
    UFUNCTION(CallInEditor, Category = "Destroyable")
    void ToLevel01()
    {
        NsFog.TestSetData(EFogLevel::LV1, true);
    }
    UFUNCTION(CallInEditor, Category = "Destroyable")
    void ToLevel02()
    {
        NsFog.TestSetData(EFogLevel::LV2, true);
    }
    UFUNCTION(CallInEditor, Category = "Destroyable")
    void ToLevel03()
    {
        NsFog.TestSetData(EFogLevel::LV3, true);
    }

}

