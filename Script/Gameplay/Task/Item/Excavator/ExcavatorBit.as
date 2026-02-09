// 矿机钻头
class AExcavatorBit:ATaskAIItemBase
{
    //钻头
    UStaticMeshComponent BitStaticMesh;
    UStaticMeshComponent BitStaticMesh1;
    // 钻头SK
    USkeletalMeshComponent BitSKMesh;


    // 公共的业务伤害字段
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "task")
	FNeonUnifiedDamageConfig CommonDamageConfig;

    // 护甲
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "task")
    int32 Armor = 0;

     // 伤害间隔 毫秒
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "task")
    float HitTime = 1000;

    // 伤害动效
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "task")
    UNiagaraSystem EffectAsset;

    // 伤害动效显示时间 毫秒
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "task")
    float EffectShowTime = 300;

    //// 钻头动画
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "task")
    TArray<TSoftObjectPtr<UAnimationAsset>> BitAnimList;


    bool bCanAtk = false;

    bool bIsNetClent;
    bool bIsClient;

    float32 HealthNow = 0;

    int64 OverlapBloodNoduleTime = 0;
    FExDamageContext BloodNoduleDamageContext;

    TMap<FString,FExBitHitEffectData> HitTimeList;

    bool bCheckAnimation = false;


    UFUNCTION(BlueprintOverride)
    void BeginPlay()
    {
        bIsNetClent = Neon::ActorIsNetModeClient(this);
        bIsClient = Neon::IsClientOrStandalone(this);

        FGenericTeamId NewTeamID;
        NewTeamID.TeamID = 3;
        SetTeamId(NewTeamID);
        BitStaticMesh = GetComponent(UStaticMeshComponent,n"Cylinder");
        BitStaticMesh1 = GetComponent(UStaticMeshComponent,n"Cylinder1");
        BitStaticMesh1.OnComponentHit.AddUFunction(this,n"TriggeredOnComponentHit");
        BitStaticMesh.OnComponentBeginOverlap.AddUFunction(this,n"TriggeredOnComponentBeginOverlap");
        BitStaticMesh.OnComponentEndOverlap.AddUFunction(this,n"TriggeredOnComponentEndOverlap");

        BitSKMesh = GetComponent(USkeletalMeshComponent,n"SKM_MiningMachine");
    }


    // 开始hit
    UFUNCTION()
    void TriggeredOnComponentHit(UPrimitiveComponent HitComponent, AActor OtherActor, UPrimitiveComponent OtherComp, FVector NormalImpulse, const FHitResult&in Hit)
    {
        FExDamageContext ExDamageContext;
        ExDamageContext.Hit = Hit;
        ExDamageContext.OtherActor = OtherActor;
        ExTakeDamage(ExDamageContext);
       
    }



    UFUNCTION()
    void TriggeredOnComponentBeginOverlap(UPrimitiveComponent OverlappedComponent, AActor OtherActor, UPrimitiveComponent OtherComponent, int OtherBodyIndex, bool bFromSweep, const FHitResult&in Hit)
    {
        FExDamageContext ExDamageContext;
        ExDamageContext.Hit = Hit;
        ExDamageContext.OtherActor = OtherActor;
        ExTakeDamage(ExDamageContext);
        if(IsValid(ExDamageContext.OtherActor))
        {
            ABloodNodule BloodNodule = Cast<ABloodNodule>(ExDamageContext.OtherActor);
            if(BloodNodule != nullptr)
            {
                OverlapBloodNoduleTime = TaskUtil::GetServerMillTime();
                BloodNoduleDamageContext = ExDamageContext;

            }
        }
    }

     // 结束重叠
    UFUNCTION()
    void TriggeredOnComponentEndOverlap(UPrimitiveComponent OverlappedComponent, AActor OtherActor, UPrimitiveComponent OtherComponent, int OtherBodyIndex)
    {
        if(IsValid(OtherActor))
        {
            ABloodNodule BloodNodule = Cast<ABloodNodule>(OtherActor);
            if(BloodNodule != nullptr)
            {
                OverlapBloodNoduleTime = 0;
            }
        }
    }

    void ExTakeDamage(FExDamageContext ExDamageContext)
    {
        if (IsValid(ExDamageContext.OtherActor))
        {
            ETaskItemState CurState = GetTaskItemState();
            FString ActorName = Neon::GetActorName(ExDamageContext.OtherActor);
            if(CurState == ETaskItemState::State2)
            {
                bool bCanHit = true;
                if(HitTimeList.Contains(ActorName))
                {
                    FExBitHitEffectData& ExBitHitEffectData = HitTimeList[ActorName];
                    if(ExBitHitEffectData.StartTime + HitTime >TaskUtil::GetServerMillTime())
                    {
                        bCanHit = false;
                    }
                    if(bIsClient)
                    {
                         if(ExBitHitEffectData.Effect != nullptr)
                         {
                            ExBitHitEffectData.Effect.SetWorldLocation(ExDamageContext.Hit.ImpactPoint);
                         }
                    }
                }
                
                if(bCanHit)
                {
                    if(HitTimeList.Contains(ActorName))
                    {
                        FExBitHitEffectData& ExBitHitEffectData = HitTimeList[ActorName];
                        ExBitHitEffectData.StartTime = TaskUtil::GetServerMillTime();
                        
                    }else
                    {
                        FExBitHitEffectData ExBitHitEffectData;
                        ExBitHitEffectData.StartTime = TaskUtil::GetServerMillTime();
                        HitTimeList.Add(ActorName,ExBitHitEffectData);
                    }

                    if(bIsClient)
                    {
                        if(HitTimeList.Contains(ActorName))
                        {
                            FExBitHitEffectData& ExBitHitEffectData = HitTimeList[ActorName];
                            if(ExBitHitEffectData.Effect == nullptr)
                            {
                                UNiagaraComponent Effect = UNiagaraComponent::Create(this);
                                Effect.SetMobility(EComponentMobility::Movable);
                                Effect.AttachToComponent(this.RootComponent);
                                Effect.SetAsset(EffectAsset);
                                Effect.SetWorldLocation(ExDamageContext.Hit.ImpactPoint);
                                Effect.SetActive(true);
                                ExBitHitEffectData.Effect = Effect;
                            }
                        }
                        

                    }else
                    {
                        FNeonDamageContext DamageContext;
                        DamageContext.Instigator = this;
                        //DamageContext.DamageCauser = nullptr;
                        DamageContext.DamageHitResult = ExDamageContext.Hit;
                        DamageContext.Damage = CommonDamageConfig.Damage;
                        DamageContext.CommonDamageInfo = CommonDamageConfig.CommonDamageInfo;

                        DamageContext.DamageTypeTag = CommonDamageConfig.DamageTypeTag;

                        DamageContext.DamageCauserExtendInfo.CauserOrigin = ExDamageContext.Hit.TraceStart;
                        UNeonHitCommon::ApplyDamage(ExDamageContext.OtherActor, DamageContext);
                        Log(f"AExcavatorBit.ExTakeDamage:{ActorName},DamageContext.Damage:{CommonDamageConfig.Damage}");
                    }
                    
                }
            }

            Log(f"AExcavatorBit.ExTakeDamage:{ActorName},Damage:{CommonDamageConfig.Damage},CurState:{CurState}");

                // ALyraCharacter Character = Cast<ALyraCharacter>(OtherActor);
                // if(Character != nullptr)
                // {
                //     AActor PCActor = Character.GetOwner();
                //     ANeonPlayerController PlayerController = Cast<ANeonPlayerController>(PCActor);
                //     if(PlayerController != nullptr)
                //     {
                //         ULyraAbilitySystemComponent LyraAbilitySystemComponent =  PlayerController.GetLyraAbilitySystemComponent();
                //         if (LyraAbilitySystemComponent != nullptr)
                //         {
                //             LyraAbilitySystemComponent.SendGameplayEvent(GameplayTags::TriggerTag_Ability_Neon_Ragdoll, FGameplayEventData());
                //         }
                            
                //     }
                    
                // }
        }
    }
    

    UFUNCTION(BlueprintOverride)
	void OnStateChanged()
	{
        ETaskItemState CurSate = GetTaskItemState();
        switch(CurSate)
        {
            case ETaskItemState::State1:
                bCanAtk = false;
                break;
            case ETaskItemState::State2:// 运行
                HealthNow = Health;
                bCanAtk = true;
                BitPlayStart();
                break;
            case ETaskItemState::State3://损坏
                bCanAtk = false;
                BitPlayDty();
                break;
            case ETaskItemState::State4://停止
                bCanAtk = false;
                BitPlayEnd();
                break;
            default :
                Log("AExcavatorBit::OnStateChanged : unknown state!");
                break;
        }
	}

    void BitPlayStart()
    {
        UObject Obj = BitAnimList[0].ToSoftObjectPath().TryLoad();
        if(Obj != nullptr)
        {
            UAnimationAsset StartAn = Cast<UAnimationAsset>(Obj);
            BitSKMesh.PlayAnimation(StartAn,false);
            bCheckAnimation = true;
            
        }
        
    }

    void BitPlayDty()
    {
        UObject Obj = BitAnimList[3].ToSoftObjectPath().TryLoad();
        if(Obj != nullptr)
        {
            UAnimationAsset StartAn = Cast<UAnimationAsset>(Obj);
            BitSKMesh.PlayAnimation(StartAn,true);
        }
    }

    void BitPlayEnd()
    {
        UObject Obj = BitAnimList[2].ToSoftObjectPath().TryLoad();
        if(Obj != nullptr)
        {
            UAnimationAsset StartAn = Cast<UAnimationAsset>(Obj);
            BitSKMesh.PlayAnimation(StartAn,false);
        }
    }

    UFUNCTION(BlueprintOverride)
    void Tick(float DeltaSeconds)
    {
        if(GetTaskItemState() == ETaskItemState::State2)
        {
            // CurRotator = FRotator(CurRotator.Pitch - 1,CurRotator.Yaw,CurRotator.Roll);
            // this.SetActorRelativeRotation(CurRotator);
            if(bIsClient)
            {
                for(auto KeyValue : HitTimeList)
                {
                    FExBitHitEffectData& ExBitHitEffectData = KeyValue.GetValue();
                    if(ExBitHitEffectData.Effect != nullptr)
                    {
                        if(ExBitHitEffectData.StartTime + EffectShowTime < TaskUtil::GetServerMillTime())
                        {
                            ExBitHitEffectData.Effect.DestroyComponent(ExBitHitEffectData.Effect);
                            ExBitHitEffectData.Effect = nullptr;
                        }
                    }
                    
                }
            }

        }
        if(OverlapBloodNoduleTime > 0)
        {
            if(OverlapBloodNoduleTime + HitTime < TaskUtil::GetServerMillTime())
            {
                OverlapBloodNoduleTime = TaskUtil::GetServerMillTime();
                ExTakeDamage(BloodNoduleDamageContext);
            }
            if (IsValid(BloodNoduleDamageContext.OtherActor))
            {
                ABloodNodule BloodNodule = Cast<ABloodNodule>(BloodNoduleDamageContext.OtherActor);
                if(BloodNodule != nullptr)
                {
                    if(BloodNodule.bOverlapFlag)
                    {
                        OverlapBloodNoduleTime = 0;
                        BloodNodule.bOverlapFlag = false;
                    }
                    
                }
            }

        }
        if(bIsClient && bCheckAnimation)
        {
            if(!BitSKMesh.IsPlaying())
            {
                bCheckAnimation = false;
                UObject Obj = BitAnimList[2].ToSoftObjectPath().TryLoad();
                if(Obj != nullptr)
                {
                    UAnimationAsset StartAn = Cast<UAnimationAsset>(Obj);
                    BitSKMesh.PlayAnimation(StartAn,true);
                }
            }
            
        }
                    
        
    }

    UFUNCTION(BlueprintOverride)
    bool IsActorAlive() const
    {
        return bCanAtk;
    }


    UFUNCTION(BlueprintOverride)
    FNeonDamageResult OnReceiveDamage(FNeonDamageContext DamageContext)
    {
        FNeonDamageResult Result;
        if(!bIsNetClent && HealthNow > 0)
        {
            // if( DamageContext.DamageHitResult.GetComponent() == BitStaticMesh)
            // {
                Log(f"AExcavatorBit::OnReceiveDamage{DamageContext.Damage}");
                if(DamageContext.Damage > Armor)
                {
                    float32 RealDamage = DamageContext.Damage - Armor;
                    HealthNow -= RealDamage;
                    Result.ActualDamage = RealDamage;
                    if (HealthNow <= 0)
                    {
                        Log(f"AExcavatorBit::OnReceiveDamage {this.ActorId}");
                        HealthNow = 0;
                        Result.bWasFatal = true;
                        SetTaskItemState(ETaskItemState::State3);
                    }

                }
                
           // }
        }
        return Result;
    }
}

struct FExBitHitEffectData
{
    int64 StartTime = 0;
    UNiagaraComponent Effect;
}

struct FExDamageContext
{
    AActor OtherActor;
    FHitResult Hit;
}