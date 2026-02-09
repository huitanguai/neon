//炮台电缆
class ACannonCable : ACannonBase
{
    UPROPERTY(DefaultComponent,BlueprintReadWrite,EditAnywhere)
    UNiagaraComponent DsEffect;

    UPROPERTY(DefaultComponent,BlueprintReadWrite,EditAnywhere)
    UNiagaraComponent DsEffect2;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "task")
    UAnimationAsset Animation_Link;

    USkeletalMeshComponent SKMesh;

    ETaskItemState OldSate = ETaskItemState::State1;

    // 任务完成 或无需维修后 才可以被攻击
    bool bHasTaskDone = false;


    UFUNCTION(BlueprintOverride)
    void BeginPlay()
    {
        Super::BeginPlay();

        SKMesh = GetComponent(USkeletalMeshComponent, n"SKM_Prop_Cable_Junctionbox");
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
        if(bIsInClient)
        {
            ShowCannonCableEffect();
        }
    }

    //服务端调用 炮状态
    UFUNCTION()
    void SetCannonSatate(int32 State)
    {
        // 1:正常 2:缺弹药 3.断电缆
        if(State == 0)
        {
            bHasTaskDone = false;
        }else if(State == 1)
        {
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
        }
        
    }

    UFUNCTION(BlueprintOverride)
	void OnStateChanged()
	{
        Super::OnStateChanged();
        ETaskItemState CurSate = GetTaskItemState();
        if(!bIsNetClent)
        {
            if(CurSate == ETaskItemState::State2)
            {
                //StaticMesh.SetHiddenInGame(true);
                SKMesh.SetHiddenInGame(true,true);

            }else if(CurSate == ETaskItemState::State3)
            {
                //StaticMesh.SetHiddenInGame(false);
                SKMesh.SetHiddenInGame(false,true);
            }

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
        if(bIsInClient)
        {
            if(OldSate != CurSate && CurSate == ETaskItemState::State2)
            {
                DsEffect.SetActive(true,false);
            }else
            {
                DsEffect.SetActive(false,false);
            }
            
            OldSate = CurSate;
            ShowCannonCableEffect();
        }
		
	}

    void ShowCannonCableEffect()
    {
        ETaskItemState CurSate = GetTaskItemState();
        if(CurSate == ETaskItemState::State2)
        {
            DsEffect2.SetActive(true,true);
            //StaticMesh.SetHiddenInGame(true);
            SKMesh.SetHiddenInGame(true,true);
        }else
        {
            DsEffect2.SetActive(false,false);
            //StaticMesh.SetHiddenInGame(false);
            SKMesh.SetHiddenInGame(false,true);
            SKMesh.PlayAnimation(Animation_Link,false);
        }
    }

}