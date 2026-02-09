// 矿机
class AExcavator:ANeonTaskItemActorBase
{
    UPROPERTY(Category = "Task", DisplayName = "矿机钻头")
    TSoftObjectPtr<AExcavatorBit> ExcavatorBit;

    UPROPERTY(Category = "Task", DisplayName = "矿机配重")
    TSoftObjectPtr<AExcavatorCounterWeight> CounterWeight;

    UPROPERTY(Category = "Task", DisplayName = "矿机前侧")
    TSoftObjectPtr<AExcavatorFront> ExcavatorFront;

    UPROPERTY(Category = "Task", DisplayName = "矿机前侧m门柱")
    TSoftObjectPtr<AExFrontGantryCrane> ExFrontGantryCrane;

    UPROPERTY(DefaultComponent, RootComponent)
    USceneComponent DefaultSceneRoot;

    UPROPERTY(DefaultComponent, Attach = DefaultSceneRoot,DisplayName = "SKMesh")
    UPoseableMeshComponent PoseableMesh;

    UPROPERTY(DefaultComponent, Attach = DefaultSceneRoot,DisplayName = "box")
    UBoxComponent Box;

    UPROPERTY(Category = "Task", DisplayName = "门吊线")
    TArray<FLinePointData> LinePointList;

    UPROPERTY(Category = "Task", DisplayName = "线Class")
    TSubclassOf<AExcavatorLine> ExcavatorLineClass;

    UPROPERTY(Category = "Task", DisplayName = "NavModifier")
    TSoftObjectPtr<ANavModifierVolume> NavModifierVolume;

    UPROPERTY(Category = "Task", DisplayName = "单次旋转度数")
    int32 SingleRotation = 10;

    UPROPERTY(Category = "Task", DisplayName = "随机次数 最大值 1-X")
    int32 MaxRandom = 1;

    UPROPERTY(Category = "Task", DisplayName = "单桢旋转度数")
    float MoveRotation = 0.1;

    UPROPERTY(Category = "Task", DisplayName = "摆臂角度")
    float FrontRotation = -15;

    TArray<FGameplayMessageListenerHandle> HandleList;

    //当前移动次数
    UPROPERTY(BlueprintReadOnly,Replicated,ReplicatedUsing = OnRep_RepCurMoveTime)
    int32 CurMoveTime = 0;

    UPROPERTY(BlueprintReadOnly,Replicated,ReplicatedUsing = OnRep_RepOffsetRotation)
    float OffsetRotation = 0;

    UPROPERTY(BlueprintReadOnly,Replicated,ReplicatedUsing = OnRep_RepFrontRotation)
    float CurFrontRotation = 0;


    FRotator InitRotation;

    bool bIsNetClent;
    bool bIsClient;
    bool bServerInit = false;



    TArray<AExcavatorLine> LineList;

    

    UFUNCTION(BlueprintOverride)
    void BeginPlay()
    {
        this.SetReplicates(true);
        InitExcavator();
        
    }

    void InitExcavator()
    {
        bIsNetClent = Neon::ActorIsNetModeClient(this);
        bIsClient = Neon::IsClientOrStandalone(this);
        InitRotation = this.GetActorRotation();
        for(auto Vlaue : LinePointList)
        {
            if(!Vlaue.PointList.IsEmpty())
            {
                AExcavatorLine NewLine = SpawnActor(ExcavatorLineClass, GetActorLocation(), GetActorRotation());
                NewLine.AttachToActor(this,NAME_None,EAttachmentRule :: SnapToTarget);
                if(Vlaue.StaticMesh != nullptr)
                {
                    NewLine.StaticMesh = Vlaue.StaticMesh;
                }

                if(Vlaue.LineMaterial != nullptr)
                {
                    NewLine.LineMaterial = Vlaue.LineMaterial;
                }

                if(!Vlaue.PointList[0].IsNull())
                {
                    NewLine.SetActorRelativeLocation(Vlaue.PointList[0].Get().GetActorRelativeLocation());
                    LineList.Add(NewLine);
                }
                if(Vlaue.PointList.Num() > 2)
                {
                    for(int i = 2; i< Vlaue.PointList.Num() ; i++)
                    {
                        FSplinePoint Point;
                        Point.Type = ESplinePointType::Linear;
                        NewLine.SplineComponent.AddPoint(Point);
                    }
                }
            }
        }
        RefreshLinePoint();

        if(!bIsNetClent)
        {
            if(!bServerInit)
            {
                SetTaskItemState(ETaskItemState::State2);//测试用
                bServerInit = true;
            }
        }

        if(GetTaskItemState() !=  ETaskItemState::State4 && GetTaskItemState() !=  ETaskItemState::State5)
        {
            Box.SetCollisionProfileName(n"BlockAllDynamic");
        }
    }

    void RefreshLinePoint()
    {
        int32 Num = LinePointList.Num();
        for( int32 i = 0 ; i < Num ; i ++)
        {
            if( i < LineList.Num())
            {
                FLinePointData LinePointData = LinePointList[i];
                for(int j = 0 ; j < LinePointData.PointList.Num() ; j++)
                {   
                    TSoftObjectPtr<ATaskLinePoint> TaskLinePoint = LinePointData.PointList[j];
                    FVector CurPoint =  TaskLinePoint.Get().GetActorLocation();
                    LineList[i].SetPointWorldLocation(j,CurPoint);
                }
            }
        }
        
    }

    UFUNCTION(BlueprintOverride)
	void OnStateChanged()
	{
        ETaskItemState CurSate = GetTaskItemState();
        Log(f"AExcavator OnStateChanged {CurSate}");
        switch(CurSate)
        {
            case ETaskItemState::State1:// 初始化
                
                break;
            case ETaskItemState::State2://随机旋转角度
                StartRandomRotation();
                break;
            case ETaskItemState::State3://等待指令
                if(!bIsNetClent)
                {
                    ClearEvent();
                    HandleList.Add(UGameplayMessageSubsystem::Get().RegisterListener(GameplayTags::Event_StateTree_Item_Progress,this,n"UpdateProgress",FTaskItemProgressData()));
                }
                break;
            case ETaskItemState::State4://移动完毕  可进入
                Box.SetCollisionProfileName(n"NoCollision");
                break;
            case ETaskItemState::State5://移动完毕 开启挖掘
                ExcavatorFront.Get().SetTaskItemState(ETaskItemState::State2);// 测试用
                ExcavatorBit.Get().SetTaskItemState(ETaskItemState::State2);// 测试用
                break;
            
            default :
                Log(f"AExcavator::OnStateChanged : unknown state :{CurSate}!");
                break;
        }
	}


    UFUNCTION(BlueprintOverride)
    void EndPlay(EEndPlayReason EndPlayReason)
    {
        ClearEvent();
    }


    UFUNCTION(BlueprintOverride)
    void Tick(float DeltaSeconds)
    {
        if(!bIsNetClent)
        {
            if(OffsetRotation > 0 )
            {
                float ToRotation = CurMoveTime * SingleRotation;
                if(OffsetRotation > ToRotation)
                {
                    OffsetRotation = OffsetRotation - MoveRotation;
                    FRotator NewRotation = FRotator(InitRotation.Pitch,InitRotation.Yaw + OffsetRotation,InitRotation.Roll);
                    this.SetActorRotation(NewRotation);
                    if(OffsetRotation <=0)
                    {
                        OffsetRotation = 0;
                    }
                }
               
            }
        }
        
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
    }

    void StartRandomRotation()
    {
        if(!bIsNetClent)
        {
            CurMoveTime =  Math::RandRange(1, MaxRandom);
            float AddRotation = CurMoveTime * SingleRotation;
            OffsetRotation = OffsetRotation + AddRotation;
            CurFrontRotation = FrontRotation;
            RpcSetActorRotation_NetMulticast(OffsetRotation,CurMoveTime,false);
            RpcSetBitRotation_NetMulticast(CurFrontRotation);
        }
    }

    UFUNCTION(NetMulticast)
    void RpcSetActorRotation_NetMulticast(float M_OffsetRotation,int32 M_CurMoveTime,bool bUpdate)
    {
        if(bIsClient)
        {
            OffsetRotation = M_OffsetRotation;
            CurMoveTime = M_CurMoveTime;
            if(!bUpdate)
            {
                SetExcavatorRotation();
            }
        }
        
    }

    UFUNCTION(NetMulticast)
    void RpcSetBitRotation_NetMulticast(float M_FrontRotation)
    {
        SetSetFrontRotation(M_FrontRotation);
    }

    void SetSetFrontRotation(float M_FrontRotation)
    {
        ExcavatorFront.Get().SetActorRelativeRotation(FRotator(0,0,M_FrontRotation));
        ExFrontGantryCrane.Get().SetActorRelativeRotation(FRotator(-M_FrontRotation,90,0));
        RefreshLinePoint();
    }

    void SetExcavatorRotation()
    {
        FRotator NewRotation = FRotator(InitRotation.Pitch,InitRotation.Yaw + OffsetRotation,InitRotation.Roll);
        this.SetActorRotation(NewRotation);
        if(OffsetRotation > 0)
        {
            SetNavEnable(false);
        }else
        {
            SetNavEnable(true);
        }
        
    }


    UFUNCTION()
    void OnRep_RepCurMoveTime()
    {
        SetExcavatorRotation();
    }

    UFUNCTION()
    void OnRep_RepOffsetRotation()
    {
        SetExcavatorRotation();
    }

    UFUNCTION()
    void OnRep_RepFrontRotation()
    {
        SetSetFrontRotation(CurFrontRotation);
    }


    void SetNavEnable(bool bValue)
    {
        if(bValue)
        {
            NavModifierVolume.Get().SetAreaClass(UNavArea_Default);
        }else
        {
            NavModifierVolume.Get().SetAreaClass(UNavArea_Null);
        }
        
    }

    UFUNCTION()
    void UpdateProgress(FGameplayTag GameTag, FTaskItemProgressData TaskItemProgressData)
    {
        Log(f"AExcavator.UpdateProgress:{TaskItemProgressData.ItemActorId}");
        if(!bIsNetClent)
        {
            if(TaskItemProgressData.ItemActorId == this.ActorId)
            {
                if(CurMoveTime > 0 )
                {
                    CurMoveTime = CurMoveTime - 1;
                    RpcSetActorRotation_NetMulticast(OffsetRotation,CurMoveTime,true);
                }
            }
        }   
    }
}

struct FLinePointData
{
    UPROPERTY()
    TArray<TSoftObjectPtr<ATaskLinePoint>> PointList;

    UPROPERTY(Category = "任务", DisplayName = "线mesh")
    UStaticMesh StaticMesh;

    UPROPERTY(Category = "任务", DisplayName = "线Material")
    UMaterialInstance LineMaterial;
}

struct FTaskItemProgressData
{
    int32 ItemActorId = 0;
}