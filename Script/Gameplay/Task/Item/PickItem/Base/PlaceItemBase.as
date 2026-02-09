// 可受击物品拾取放置功能
class APlacedItemBase:ATaskAIItemBase
{
    UPROPERTY(Category = "任务", DisplayName = "拾取按鍵")
	FKey PickKey = EKeys::F;
    UPROPERTY(Category = "任务", DisplayName = "物品挂点骨骼")
	FString SocketName = "hand_rSocket";
    UPROPERTY(Category = "任务", DisplayName = "物品模型挂上后偏移|男")
    FTransform MeshRelativeOffsetMale = FTransform(FRotator(0,0,0), FVector(0,0,0), FVector(1,1,1));
    UPROPERTY(Category = "任务", DisplayName = "物品模型挂上后偏移|女")
    FTransform MeshRelativeOffsetFemale = FTransform(FRotator(0,0,0), FVector(0,0,0), FVector(1,1,1));
    UPROPERTY(Category = "任务", DisplayName = "拾取GA触发标签")
    FGameplayTag PickGATriggerTag;
    UPROPERTY(Category = "任务", DisplayName = "拾取距离(m)")
    float PickDistance = 2.0f;
    
    UPROPERTY(DefaultComponent, RootComponent)
    USceneComponent DefaultSceneRoot;

    UPROPERTY(DefaultComponent, Attach = DefaultSceneRoot,Category = "任务")
    UStaticMeshComponent StaticMesh;

    // 当前血量
    float32 CurHealth = 0;
    // 可受击
    bool bCanAtk = false;

    bool bIsNetClent;
    bool bIsClient;

    UFUNCTION(BlueprintOverride)
    void BeginPlay()
    {
        bIsNetClent = Neon::ActorIsNetModeClient(this);
        bIsClient = Neon::IsClientOrStandalone(this);
    }


    UFUNCTION(BlueprintOverride)
	void OnStateChanged()
	{
        ETaskItemState CurSate = GetTaskItemState();
        Log(f"APlaceItemBase::OnStateChanged :{CurSate},ActorId:{this.ActorId}");
        switch(CurSate)
        {
            case ETaskItemState::State1:// 初始化
                bCanAtk = false;
                break;
            case ETaskItemState::State2:// 可被拾取
                bCanAtk = false;
                ReadToPick();
                break;
            case ETaskItemState::State3://被拾取
                bCanAtk = false;
                HadeGetFuc();
                break;
            case ETaskItemState::State4://放置中
                CurHealth = this.Health;
                bCanAtk = true;
                break;
            case ETaskItemState::State5://被击毁
                bCanAtk = false;
                break;
            default :
                Log("APlaceItemBase::OnStateChanged : unknown state!");
                break;
        }
	}

    UFUNCTION(BlueprintOverride)
    FNeonDamageResult OnReceiveDamage(FNeonDamageContext DamageContext)
    {
        FNeonDamageResult Result;
        if(!bIsNetClent && CurHealth > 0)
        {
            Log(f"APlaceItemBase::OnReceiveDamage{DamageContext.Damage}");
            CurHealth -= DamageContext.Damage;
            Result.ActualDamage = DamageContext.Damage;
            if (CurHealth <= 0)
            {
                Log(f"APlaceItemBase::OnReceiveDamage {this.ActorId}");
                CurHealth = 0;
                Result.bWasFatal = true;
                SetTaskItemState(ETaskItemState::State5);
            }
                
        }
        return Result;
    }

    UFUNCTION(BlueprintOverride)
    bool IsActorAlive() const
    {
        return bCanAtk;
    }

    UFUNCTION(BlueprintEvent)
    void ReadToPick()
    {
        if(bIsClient)
        {
            FPickItemEventData PickItemEventData;
            PickItemEventData.ActorId = this.ActorId;
            PickItemEventData.Key = PickKey;
            PickItemEventData.PickDistance = PickDistance;
            PickItemEventData.InteractionId = 0;
            PickItemEventData.PickGATriggerTag = PickGATriggerTag;
            PickItemEventData.TaskItemType = ETaskItemType::PlacedItem;
            UPickItemMgr::Get().AddPickUpEvent(this.GetOuterLevelInstanceOwnerTaskActorGuid(),PickItemEventData);
            UpdateBuoyShow();
        }
    }

    UFUNCTION(BlueprintEvent)
    void HadeGetFuc()
    {
        UpdateBuoyShow();
    }

    void UpdateBuoyShow()
    {
        if(bIsClient)
        {
            SetBuoyShow(false);
            ETaskItemState CurState = GetTaskItemState();
            if(CurState == ETaskItemState::State2)
            {
                UTaskItemComponent TaskItemComponent = TaskUtil_ST::Client_GetTaskItemComponent();
                if(TaskItemComponent != nullptr)
                {
                    if(!TaskItemComponent.bHasGet)
                    {
                        SetBuoyShow(true);
                    }
                }
            }
        }
       
    }


    void SetBuoyShow(bool bValue)
    {
        FString ActorName = Neon::GetActorName(this);
        if(bValue)
        {
            TaskUtil::AddBuoyActor(ActorName,this);
        }else
        {
            TaskUtil::RemoveBuoyActor(ActorName);
        }
    }






}