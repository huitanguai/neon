class UWaterBoundaryComponent_As : UBuoyancyComponent
{
//#region Config
    UPROPERTY(EditAnywhere, Category = "Config", meta =(DisplayName = "地表水区深度"))
    float SurfaceWaterDepth = 0.4f; //地表水区
    
    UPROPERTY(EditAnywhere, Category = "Config", meta =(DisplayName = "浅水区深度"))
    float ShallowWaterDepth = 1.2f; //浅水区
    
    UPROPERTY(EditAnywhere, Category = "Config", meta =(DisplayName = "深水区深度"))
    float DeepWaterDepth = 2.0f; //深水区
    
    UPROPERTY(EditAnywhere, Category = "Config", meta =(DisplayName = "重生点X偏移"))
    float RespawnOffsetX = 50000.f;
    
    UPROPERTY(EditAnywhere, Category = "Config", meta =(DisplayName = "重生点Y偏移"))
    float RespawnOffsetY = 50000.f;
    
    UPROPERTY(EditAnywhere, Category = "Config", meta =(DisplayName = "重生点Z偏移"))
    float RespawnOffsetZ = 50000.f;
//#endregion

    UWaterBoundaryMgr BoundaryMgr = nullptr;
    private bool bIsClient = false;
    private bool bSendDeadEvent = false;            //进入死亡区事件
    private bool bSendSurfaceWaterEvent = false;    //进入浅水区事件
    private bool bSendDeepWaterEvent = false;       //进入深水区事件
    private bool bSendInWater = false;

    FGameplayMessageListenerHandle PlayerOnDeathStartedHandle;

    bool bDebug = false;

    UFUNCTION(BlueprintOverride)
    void BeginPlay()
    {
        bIsClient = Neon::IsClientOrStandalone(this.GetOwner());
        if (bIsClient)
        {
            BoundaryMgr = UWaterBoundaryMgr::Get();
            bSendDeadEvent = false;
            PlayerOnDeathStartedHandle = UGameplayMessageSubsystem::Get().RegisterListener(GameplayTags::Event_Respawn_DeathStart, this, n"OnPlayerDeathStarted",FLyraVerbMessage());
        }

        Log(f"UWaterBoundaryComponent_As bIsClient:{bIsClient}");
    }

    UFUNCTION(BlueprintOverride)
    void EndPlay(EEndPlayReason EndPlayReason)
    {
        bSendDeadEvent = false;
        UGameplayMessageSubsystem MessageSubsystem = UGameplayMessageSubsystem::Get();
        if (IsValid(MessageSubsystem))
        {
            MessageSubsystem.UnregisterListener(PlayerOnDeathStartedHandle);
        }
        PlayerOnDeathStartedHandle = FGameplayMessageListenerHandle();
    }

    UFUNCTION(BlueprintOverride)
    void Tick(float DeltaSeconds)
    {
        if(bIsClient)
        {
            bool bInWater = IsOverlappingWaterBody();
            if (bInWater)
            {
                bSendInWater = true;
                // Log(f"UWaterBoundaryComponent_As bInWater:{bInWater} bSendDeadEvent:{bSendDeadEvent}");
                if(BoundaryMgr.CheckInWaterDeadDepth(SurfaceWaterDepth, ShallowWaterDepth, DeepWaterDepth) && BoundaryMgr.CheckPlayerInBoundary() && !bSendDeadEvent)
                {
                    SendBoundaryDeath(true);
                    bSendDeadEvent = true;
                }
                
                // GA水中移速控制
                float RelativeDepth = BoundaryMgr.GetWaterDepth();
                Log(f"UWaterBoundaryComponent_As bInWater:{bInWater} bSendDeadEvent:{bSendDeadEvent} RelativeDepth：{RelativeDepth}");
                if(RelativeDepth > SurfaceWaterDepth && RelativeDepth < ShallowWaterDepth   && bSendDeepWaterEvent && bSendSurfaceWaterEvent)
                {
                    bSendSurfaceWaterEvent = false;
                    bSendDeepWaterEvent = false;
                }

                //取消GA
                if(RelativeDepth <=SurfaceWaterDepth)
                {
                    CancelGA();
                }

                if(RelativeDepth > ShallowWaterDepth && !bSendDeepWaterEvent)
                {
                    Log(f"UScriptGameAbility_WaterWalk_AS ActivateAbility bSendDeepWaterEvent:{RelativeDepth}");
                    CancelGA();
                    SendChangeWaterSpeed(GameplayTags::TriggerTag_Hero_Action_locostate_Special_WaterWalk, RelativeDepth);
                    bSendDeepWaterEvent = true;
                }
                else if (RelativeDepth > SurfaceWaterDepth && !bSendSurfaceWaterEvent)
                {
                    Log(f"UScriptGameAbility_WaterWalk_AS ActivateAbility bSendSurfaceWaterEvent:{RelativeDepth}");
                    CancelGA();
                    SendChangeWaterSpeed(GameplayTags::TriggerTag_Hero_Action_locostate_Special_WaterWalk, RelativeDepth);
                    bSendSurfaceWaterEvent = true;
                }
            }
            else
            {
                bSendInWater = false;
                bSendDeadEvent = false;
                bSendDeepWaterEvent = false;
                bSendSurfaceWaterEvent = false;
                BoundaryMgr.SetPostProcess(1);
                BoundaryMgr.RemovePVolumeActor();
            }
        }
    }

    // 获取边界线上的点
    UFUNCTION()
    FVector FindLocationClosestToWorldLocation(FVector WorldLocation)
    {
        TArray<UWaterBodyComponent>  WaterBodyComponents = GetCurrentWaterBodyComponents();
        int32 Num = WaterBodyComponents.Num();
        if (Num > 0)
        {
            FVector BackData = WaterBodyComponents[Num-1].GetWaterSpline().FindLocationClosestToWorldLocation(WorldLocation, ESplineCoordinateSpace::World);
            Log(f"UWaterBoundaryComponent_As SendBoundaryDeath BackData:{BackData}");
            return BackData;
        }
        
        return FVector::ZeroVector;
    }

    // 发送水体死亡事件
    void SendBoundaryDeath(bool bToDeath)
    {
        ACharacter Character = Gameplay::GetPlayerCharacter(0);
        ALyraPlayerController PlayerController = TaskUtil::GetPlayerController();
        if (Character != nullptr)
        {
            FVector ActorLocation = Character.GetNavAgentLocation();

            // 修改为选择水体区域之外的安全点
            FVector SafePosition = FindSafeRespawnLocationOutsideWater(ActorLocation);
            FVector OutPosition;
            // 判断该点是否具备导航
            bool bHasNavigation = UNavigationSystemV1::ProjectPointToNavigation(SafePosition,OutPosition, nullptr,nullptr);
            if (bHasNavigation)
            {
                if (bDebug)
                {
                    System::DrawDebugSphere(FVector(OutPosition.X, OutPosition.Y, OutPosition.Z+100.0f), 60.f, 12, FLinearColor::Green, 120.f, 1.f);
                }
                SendWaterDeepDeath_Server(PlayerController, OutPosition, bToDeath);
                Log("UWaterBoundaryComponent_As SendBoundaryDeath_Server1 Position:{OutPosition}");
            }
            else
            {
                // 不在导航面内, 重新打射线
                FHitResult HitResult1 = FHitResult();
                // 先向下打射线
                bool bHitFirst = Neon::TraceLine(GetWorld(),HitResult1, 
                    SafePosition+FVector(0.0f, 0.0f, 5000.0f), 
                    SafePosition-FVector(0.0f, 0.0f, 5000.0f), 
                    ECollisionChannel::ECC_Visibility,Character);
                if (bHitFirst)
                {
                    // 第一次打中
                    OutPosition = HitResult1.ImpactPoint;
                }
                else
                {
                    // 第一次没打中, 再打一次
                    FHitResult HitResult2 = FHitResult();
                    bool bHitSecond = Neon::TraceLine(GetWorld(),HitResult2, 
                    SafePosition+FVector(0.0f, 0.0f, 10000.0f), 
                    SafePosition-FVector(0.0f, 0.0f, 5000.0f), 
                    ECollisionChannel::ECC_Visibility,Character);
                    if (bHitSecond)
                    {
                        OutPosition = HitResult2.ImpactPoint;
                    }
                }

                if (bDebug)
                {
                    System::DrawDebugSphere(FVector(OutPosition.X, OutPosition.Y, OutPosition.Z+100.0f), 60.f, 12, FLinearColor::Red, 120.f, 1.f);
                }
                
                SendWaterDeepDeath_Server(PlayerController, OutPosition, bToDeath);
                Log(f"UWaterBoundaryComponent_As SendBoundaryDeath_Server2 Position:{OutPosition}");
            }
        }
    }

    // Server RPC
    UFUNCTION(Server)
    void SendWaterDeepDeath_Server(ALyraPlayerController PlayerController, FVector NewPosition, bool bToDeath, bool bSetSpawnParam=true)
    {
        if (PlayerController != nullptr)
        {
            // 记录死亡原因
            UNeonPlayerRespawnComponent PlayerRespawnComp = PlayerController.GetComponentByClass(UNeonPlayerRespawnComponent);
            if(PlayerRespawnComp != nullptr && bSetSpawnParam)
            {
                Log(f"UWaterBoundaryComponent_As SendWaterDeepDeath_Server {NewPosition}");
                FNeonRespawnRuntimeParams RuntimeParams = PlayerRespawnComp.GetRespawnRuntimeParams();
                RuntimeParams.DeathReason = EDeathReason::WaterBoundary;
                RuntimeParams.BoundaryLocation = NewPosition;
                // 设置运行时参数
                PlayerRespawnComp.SetRespawnRuntimeParams(RuntimeParams);
            }

            // 通过事件Tag触发GA_Hero_Death
            ULyraAbilitySystemComponent LyraAbilitySystemComponent =  PlayerController.GetLyraAbilitySystemComponent();
            if (LyraAbilitySystemComponent!=nullptr && bToDeath)
            {
                LyraAbilitySystemComponent.SendGameplayEvent(GameplayTags::GameplayEvent_Death, FGameplayEventData());
            }
        }        
    }

    //取消激活GA
    void CancelGA()
    {
        Neon::CancelAbilitiesByWithTag(this.GetOwner(), GameplayTags::AbilityTag_Hero_Action_locostate_Special_WaterWalk);
    }

    //发送激活GA事件
    void SendChangeWaterSpeed(FGameplayTag InGameplayTag, float RelativeDepth)
    {
        FGameplayAbilityTargetData_Water TargetData;
        TargetData.WaterDepth = RelativeDepth;
        Neon::TryActiveWater(Gameplay::GetPlayerCharacter(0), InGameplayTag, TargetData);
    }

    // 监听玩家死亡事件: 如果死在水里,需要主动记录一下
    UFUNCTION()
    void OnPlayerDeathStarted(FGameplayTag Channel, const FLyraVerbMessage& Message)
    {
        ALyraPlayerController LPC = Cast<ALyraPlayerController>(Message.Instigator);
        if (!IsValid(LPC)) 
        {
            Log(f"UWaterBoundaryComponent_As SetInWaterDeathReason ALyraPlayerController is NUll");
            return;
        }

        ALyraPlayerState LPS = LPC.GetLyraPlayerState();
        if(!IsValid(LPS))
        {
            Log(f"UWaterBoundaryComponent_As SetInWaterDeathReason ALyraPlayerState is NUll");
        }

        int64 DeadPlayerUID = LPS.GetPlayerUID();
        int64 MyPlayerUID = TaskUtil::GetMyPlayerUID();
        Log(f"UWaterBoundaryComponent_As SetInWaterDeathReason DeadPlayerUID：{DeadPlayerUID} MyPlayerUID:{MyPlayerUID} bIsClient:{bIsClient}");
        if(DeadPlayerUID != MyPlayerUID) return;
        
        ALyraPlayerController PlayerController = TaskUtil::GetPlayerController();
        if (!IsValid(PlayerController)) 
        {
            Log(f"UWaterBoundaryComponent_As SetInWaterDeathReason PlayerController is NUll");
            return;
        }
        
        if(bIsClient && !bSendDeadEvent && bSendInWater)
        {
            Log(f"UWaterBoundaryComponent_As SetInWaterDeathReason bSendDeadEvent:{bSendDeadEvent} bSendInWater:{bSendInWater}");
            // 仅记录死亡参数
            SendBoundaryDeath(false);
        }
    }

    // 寻找在水体之外的安全复活点
    UFUNCTION()
    FVector FindSafeRespawnLocationOutsideWater(const FVector& InWorldLocation, float MinOffsetDistance=800.0f, float MaxOffsetDistance=1600.0f)
    {
        // 获取缓存的水体组件
        TArray<UWaterBodyComponent> WaterBodyComponents = GetCurrentWaterBodyComponents();
         UWaterBodyComponent WaterBodyComp;
        if (WaterBodyComponents.IsEmpty())
        {
            // 查找指定点附近的水体组件
            WaterBodyComp = FindNearWaterBody(InWorldLocation);
        }
        else
        {
            // 水体组件
            WaterBodyComp = WaterBodyComponents[0];
        }
        
        if (WaterBodyComp==nullptr)
        {
            return InWorldLocation;
        }
        
        UWaterSplineComponent SplineComponent = WaterBodyComp.GetWaterSpline();
        if (SplineComponent==nullptr)
        {
            return InWorldLocation;
        }

        // 1. 输入有效性检查
        if (SplineComponent.GetNumberOfSplinePoints()<2)
        {
            // 如果样条线无效，返回原始输入位置作为最安全的备用方案
            return InWorldLocation;
        }

        // 2. 找到样条线上距离世界位置最近的点, 使用InputKey可以方便地获取该点的所有信息（位置、切线、法线等）
        const float ClosestInputKey = SplineComponent.FindInputKeyClosestToWorldLocation(InWorldLocation);
        const FVector ClosestPointOnSpline = SplineComponent.GetLocationAtSplineInputKey(ClosestInputKey, ESplineCoordinateSpace::World);

        // 3. 确定“朝外”的方向
        // a. 获取该点的切线方向和“向上”的方向
        const FVector TangentDirection = SplineComponent.GetTangentAtSplineInputKey(ClosestInputKey, ESplineCoordinateSpace::World).GetSafeNormal();
        const FVector UpDirection = SplineComponent.GetUpVectorAtSplineInputKey(ClosestInputKey, ESplineCoordinateSpace::World).GetSafeNormal();

        // b. 通过叉乘计算出在样条线平面上的法线方向（这个方向可能是朝内也可能是朝外）
        FVector PerpendicularDirection = (TangentDirection.CrossProduct(UpDirection)).GetSafeNormal();

        // c. 通过与“朝向样条线中心”的向量进行点乘，来判断并纠正法线的朝向，确保它指向外部
        // 我们用样条线组件的包围盒中心来近似代表整个区域的几何中心
        const FVector SplineCenter = SplineComponent.GetBounds().GetBox().GetCenter();
        const FVector ToCenterDirection = (SplineCenter - ClosestPointOnSpline).GetSafeNormal();

        // 点积(Dot Product)判断方向
        // 如果PerpendicularDirection与ToCenterDirection的点积为正，说明它们方向大致相同，即PerpendicularDirection指向内部，我们需要将其翻转180度，使其指向外部。
        if (PerpendicularDirection.DotProduct(ToCenterDirection) > 0)
        {
            PerpendicularDirection = -PerpendicularDirection;
        }
        
        // 现在 PerpendicularDirection 就是我们确定的“朝外”方向
        const FVector OutwardDirection = PerpendicularDirection;

        // 4. 在“朝外”方向上进行随机距离的偏移
        const float RandomDistance = Math::RandRange(MinOffsetDistance, MaxOffsetDistance);
        const FVector FinalLocation = ClosestPointOnSpline + OutwardDirection * RandomDistance;

        if (bDebug)
        {
            System::DrawDebugSphere(FinalLocation, 60.f, 12, FLinearColor::Yellow, 120.f, 1.f);
        }
        
        return FinalLocation;
    }

    UWaterBodyComponent FindNearWaterBody(const FVector& InWorldLocation, float Radius=500.0f)
    {
        TArray<EObjectTypeQuery> ObjectTypes;
        ObjectTypes.Add(EObjectTypeQuery::WorldStatic);

        // 获取指定位置的水体组件
		TArray<AActor> OutActors;
		System::SphereOverlapActors(
			InWorldLocation,
			Radius,
			ObjectTypes,
			AWaterBodyLake,
			TArray<AActor>(),
			OutActors);

        if (!OutActors.IsEmpty())
        {
            AWaterBodyLake LakeInst = Cast<AWaterBodyLake>(OutActors[0]);
            if (IsValid(LakeInst))
            {
                return LakeInst.GetWaterBodyComponent();
            }
        }

        return nullptr;
    }
} 