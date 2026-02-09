UCLASS()
class ANeonAIPointBase : AActor
{
    UPROPERTY(DefaultComponent, RootComponent)
    USceneComponent Root;

    UPROPERTY(DefaultComponent, Attach = Root, EditAnywhere)
    UBillboardComponent Sprite;
    
    default bReplicates = true;
    default PrimaryActorTick.bStartWithTickEnabled = false;
    
    UFUNCTION(BlueprintOverride)
    void BeginPlay()
    {
        Log(f"{GetName() : >40} Hello BeginPlay");
        
        if (!NeonAI::IsInEditor())
        {
            SetActorEnableCollision(false);
            SetActorHiddenInGame(true);
        }

        if (bAutoRegisterToPointSubsystem && HasAuthority())
        {
            RegisterToPointSubsystem();
        }
        SetNetDormancy(ENetDormancy::DORM_DormantAll);
        //System::SetTimer(this, "TestReplication", 5.f, true);
    }

    UFUNCTION(BlueprintOverride)
    void EndPlay(EEndPlayReason EndPlayReason)
    {
        UnregisterToPointSubsystem();
    }

    bool CanRegisterToPointSubsystem() const
    {
        return !bRegistered;
    }

    UFUNCTION()
    bool RegisterToPointSubsystem()
    {
        if (HasAuthority() && CanRegisterToPointSubsystem())
        {
            UNeonAIPointSubsystem PointSubsystem = UNeonAIPointSubsystem::Get();
            if (IsValid(PointSubsystem))
            {
                return PointSubsystem.RegisterPoint(this);
            }
        }
        return false;
    }

    bool UnregisterToPointSubsystem()
    {
        if (bRegistered)
        {
            UNeonAIPointSubsystem PointSubsystem = UNeonAIPointSubsystem::Get();
            if (IsValid(PointSubsystem))
            {
                return PointSubsystem.UnregisterPoint(this);
            }
        }
        return false;
    }

    void PreRegister() {}

    void PostRegister()
    {
        if (ensure(!bRegistered))
        {
            bRegistered = true;
        }
    }

    bool IsRegisterd() const
    {
        return bRegistered;
    }

    void PreUnregister() {}

    void PostUnregister()
    {
        if (ensure(bRegistered))
        {
            bRegistered = false;
        }
    }

    int GetID() const
    {
        return ID;
    }

    void SetID(int NewID)
    {
        if (HasAuthority())
        {
            ID = NewID;
            UNetPushModelHelpers::MarkPropertyDirty(this, n"ID");
            FlushNetDormancy();
        }
    }

    UFUNCTION()
    void OnRep_ID(int32 OldID)
    {
        Log(f"{GetName() : >40} OnRep_ID {ID} OldID {OldID}");
        UNeonAIPointSubsystem PointSubsystem = UNeonAIPointSubsystem::Get();
        if (IsValid(PointSubsystem))
        {
            if (bRegistered)
            {
                if (ensure(PointSubsystem.UnregisterPointWithID(OldID)) == false)
                {
                    Error(f"{GetName() : >40} OnRep_ID Unregister Point Failed ID: {OldID}");
                }
            }
            if (ensure(PointSubsystem.RegisterPoint(this)) == false)
            {
                Error(f"{GetName() : >40} OnRep_ID Register Point Failed ID: {ID}");
            }
        }
    }

    UFUNCTION()
    void TestReplication()
    {
        // UnregisterToPointSubsystem();
        // RegisterToPointSubsystem();

        if (!HasAuthority())
        {
            if (!ViewUtil::IsShowWnd(GameMainWndName::AIDebugInfo))
            {
                ViewUtil::ShowWnd(GameMainWndName::AIDebugInfo);
            }
        }
    }

    UPROPERTY(VisibleInstanceOnly, ReplicatedUsing = OnRep_ID, ReplicationPushModel)
    protected int32 ID = -1;

    UPROPERTY(EditAnywhere)
    protected bool bAutoRegisterToPointSubsystem = true;

    protected bool bRegistered = false;
}