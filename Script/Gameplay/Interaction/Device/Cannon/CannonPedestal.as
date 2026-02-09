//炮台底座
class ACannonPedestal : ACannonBase
{
    UPROPERTY(DefaultComponent,EditAnywhere,Attach = DefaultSceneRoot)
    UNiagaraComponent BuoyEffect;

    UPROPERTY(DefaultComponent,EditAnywhere,Attach = BuoyEffect)
    UNiagaraComponent NumEffect;

    UMaterialInstanceDynamic DynamicVolMaterial;

    UPROPERTY()
    UMaterialInterface VolMaterial;

    //炮
    UPROPERTY()
    TSoftObjectPtr<ATaskCannon> TaskCannon;

    UPROPERTY(BlueprintReadOnly,Replicated,ReplicatedUsing = OnRep_RepEffectState)
    int32 TaskCannonEffectState = 0;

    // 任务完成 或无需维修后 才可以被攻击
    bool bHasTaskDone = false;

    UFUNCTION(BlueprintOverride)
    void BeginPlay()
    {
        Super::BeginPlay();

        if(DynamicVolMaterial ==  nullptr && VolMaterial != nullptr)
        {
            DynamicVolMaterial = Material::CreateDynamicMaterialInstance(VolMaterial);
            DynamicVolMaterial.SetScalarParameterValue(n"Timer",this.Index + 1);
            NumEffect.SetVariableMaterial(n"NS_Count",DynamicVolMaterial);
        }
        if(bIsInClient)
        {
            ShowCannonPedestalEffect();
        }

        if(!bIsNetClent)
        {
            ETaskItemState CurSate = GetTaskItemState();
            if(CurSate == ETaskItemState::State3 && bHasTaskDone)
            {
                bCanAtk = true;
            }else
            {
                bCanAtk = false;
            }
            if(CurHitMode == ECannonHitMode::NoHit)
            {
                bCanAtk = false;
            }
        }
    }

    UFUNCTION()
    void OnRep_RepEffectState()
    {
        ShowCannonPedestalEffect();
    }

    //服务端调用
    UFUNCTION()
    void SetCannonSatate(int32 State)
    {
        if(TaskCannon.IsValid())
        {
            if(State == 0)
            {
                TaskCannon.Get().SetTaskItemState(ETaskItemState::State1);
                bHasTaskDone = false;
            }else if(State == 1)
            {
                TaskCannon.Get().SetTaskItemState(ETaskItemState::State3);
                bHasTaskDone = true;
                ETaskItemState CurSate = GetTaskItemState();
                if(CurSate == ETaskItemState::State3)
                {
                    bCanAtk = true;
                }else
                {
                    bCanAtk = false;
                }
                if(CurHitMode == ECannonHitMode::NoHit)
                {
                    bCanAtk = false;
                }
            }else if(State == 2)
            {
                TaskCannon.Get().SetTaskItemState(ETaskItemState::State2);
            }else if(State == 3)
            {
                TaskCannon.Get().SetTaskItemState(ETaskItemState::State2);
            }
        }
        
        TaskCannonEffectState = State;
        RpcShowBuoyEffect_NetMulticast(State);
        
    }

    UFUNCTION(NetMulticast)
    void RpcShowBuoyEffect_NetMulticast(int32 State)
    {
        Log(f"ACannonPedestal {this.Index +1},{State}");
        TaskCannonEffectState = State;
        ShowCannonPedestalEffect();
      
    }

    void ShowCannonPedestalEffect()
    {
        Log(f"ACannonPedestal.ShowCannonPedestalEffect {this.Index +1},{TaskCannonEffectState}");
        // 1:正常 2:缺弹药 3.断电缆
        if(TaskCannonEffectState == 0)
        {
            BuoyEffect.SetIntParameter(n"Spawn_NE_Ammo",0);
            BuoyEffect.SetIntParameter(n"Spawn_NE_Electric",0);
            BuoyEffect.SetIntParameter(n"Spawn_NE_Normal",0);
            BuoyEffect.SetActive(false);
            NumEffect.SetActive(false);
        }else if(TaskCannonEffectState == 1)
        {
            BuoyEffect.SetActive(true,true);
            BuoyEffect.SetIntParameter(n"Spawn_NE_Ammo",0);
            BuoyEffect.SetIntParameter(n"Spawn_NE_Electric",0);
            BuoyEffect.SetIntParameter(n"Spawn_NE_Normal",1);
            BuoyEffect.SetColorParameter(n"Color",FLinearColor(1.00, 1.00, 1.00));
            BuoyEffect.SetActive(true,true);

            NumEffect.SetActive(true);
            NumEffect.SetColorParameter(n"Color",FLinearColor(1.00, 1.00, 1.00));
            NumEffect.SetActive(true,true);
            
        }else if(TaskCannonEffectState == 2)
        {
            BuoyEffect.SetActive(true,true);
            BuoyEffect.SetIntParameter(n"Spawn_NE_Ammo",1);
            BuoyEffect.SetIntParameter(n"Spawn_NE_Electric",0);
            BuoyEffect.SetIntParameter(n"Spawn_NE_Normal",0);
            BuoyEffect.SetColorParameter(n"Color",FLinearColor(0.526,0.039,0.053,1));
            BuoyEffect.SetActive(true,true);

            NumEffect.SetActive(true);
            NumEffect.SetColorParameter(n"Color",FLinearColor(0.526,0.039,0.053,1));
            NumEffect.SetActive(true,true);
            
        }else if(TaskCannonEffectState == 3)
        {
            BuoyEffect.SetActive(true,true);
            BuoyEffect.SetIntParameter(n"Spawn_NE_Ammo",0);
            BuoyEffect.SetIntParameter(n"Spawn_NE_Electric",1);
            BuoyEffect.SetIntParameter(n"Spawn_NE_Normal",0);
            BuoyEffect.SetColorParameter(n"Color",FLinearColor(0.526,0.039,0.053,1));
            BuoyEffect.SetActive(true,true);

            NumEffect.SetActive(true);
            NumEffect.SetColorParameter(n"Color",FLinearColor(0.526,0.039,0.053,1));
            NumEffect.SetActive(true,true);
            
        }
        
    }

    UFUNCTION(BlueprintOverride)
    void Tick(float DeltaSeconds)
    {
        if(GetTaskItemState() != ETaskItemState::State1)
        {
            AActor Character = Gameplay::GetPlayerCharacter(0);
            if(Character != nullptr)
            {
                FVector MyLocation = Character.GetActorLocation();
                FVector ActorLocation = this.GetActorLocation();
                
                FRotator DirRotation = Neon::FindLookAtRotation(MyLocation,ActorLocation);
                FRotator NewRotation = FRotator(0,DirRotation.Yaw - this.GetActorRotation().Yaw + 90,0);
                BuoyEffect.SetRelativeRotation(NewRotation);
            }
        }
        
    }

    UFUNCTION(BlueprintOverride)
    void OnStateChanged()
    {
        Super::OnStateChanged();
        ETaskItemState CurSate = GetTaskItemState();
        if(CurSate == ETaskItemState::State1)
        {
            SetCannonSatate(0);
        }

        if(!bIsNetClent)
        {
            if(CurSate == ETaskItemState::State3 && bHasTaskDone)
            {
                bCanAtk = true;
            }else
            {
                bCanAtk = false;
            }
            if(CurHitMode == ECannonHitMode::NoHit)
            {
                bCanAtk = false;
            }
        }
    }
    
}