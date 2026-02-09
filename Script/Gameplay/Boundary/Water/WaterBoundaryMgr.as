class UWaterBoundaryMgr : UScriptWorldSubsystem
{   
    private int32 PostProcessIndex = 2;
    private bool bIsClient = false;
    private bool bFirstInDeepWater = false;

    private UNeonCharacterMovementComponentBase CharacterMovementBase;
    private APostProcessVolume PVolumeActor;
    private int32 CurIndex = 0;
    
    UFUNCTION(BlueprintOverride)
    bool ShouldCreateSubsystem(UObject Outer) const
    {
        UWorld World = Cast<UWorld>(Outer);
        if (IsValid(World))
        {
            return World.GetNetMode() != ENetMode::NM_DedicatedServer;
        }
        return false;
    }
    
    UFUNCTION(BlueprintOverride)
    void Initialize()
    {
        bIsClient = Neon::IsClientOrStandalone(this.GetWorld());
    }

    UFUNCTION(BlueprintOverride)
    void Deinitialize()
    {
        SetPostProcess(1);
    }

    /**需要与边界死亡检测互斥 */
    bool CheckPlayerInBoundary()
    {
        ABoundaryLine BoundaryActor = Gameplay::GetActorOfClass(ABoundaryLine);
        if(BoundaryActor !=nullptr)
        {
            return BoundaryActor.CheckPlayerInBoundary();
        }
        return true;
    }

    bool CheckInWaterDeadDepth(float SurfaceWaterDepth, float ShallowWaterDepth, float DeepWaterDepth)
    {
        bool bDeadZone = false;
        if(bIsClient)
        {
            float RelativeDepth = GetWaterDepth(DeepWaterDepth * 100 + 10);
            if(RelativeDepth > SurfaceWaterDepth) //浅水
            {
                if(RelativeDepth > ShallowWaterDepth) //深水
                {
                    if(bFirstInDeepWater == false)
                    {
                        SetPostProcess(2);
                        bFirstInDeepWater = true;
                    }

                    if(RelativeDepth > DeepWaterDepth) //死亡区
                    {
                        bFirstInDeepWater = false;
                        bDeadZone = true;
                        SetPostProcess(1);
                    }
                }
                else
                {
                    SetPostProcess(1);
                    RemovePVolumeActor();
                }
            }
            else
            {
                SetPostProcess(1);
                RemovePVolumeActor();
            }
        }

        return bDeadZone;
    }
    
   /**后处理配置 */
    FRenderStylePostProcessData GetPostProcessConfig(FName Index)
    {
        FRenderStylePostProcessData SData;
        UDTAccessSystem::Get().FindRow(n"RenderStylePostProcessData", Index, SData);

        return SData;
    }

    void SetPostProcess(int32 Value)
    {
        if(Value != CurIndex)
        {
            if(Value == PostProcessIndex)
            {
                AddPVolumeActor();
            }
            if(PVolumeActor != nullptr)
            {
                FString TempString = String::Conv_IntToString(Value);
                FRenderStylePostProcessData SData = GetPostProcessConfig(FName(TempString));
                if(SData.ID > 0)
                {
                    PVolumeActor.Settings = SData.Settings;
                    PVolumeActor.bEnabled = true;
                    PVolumeActor.BlendWeight = 1.0f;
                    PVolumeActor.bUnbound = true;
                }
            }
            
            CurIndex = Value;
            if(Value != PostProcessIndex)
            {
                CurIndex = 0;
            }
        }
    }

    void AddPVolumeActor()
    {
        if(PVolumeActor == nullptr)
        {
            APostProcessVolume WorldPostProcessVolume = Gameplay::GetActorOfClass(APostProcessVolume);
            if(WorldPostProcessVolume != nullptr)
            {
                PVolumeActor = WorldPostProcessVolume;
            }else
            {
                PVolumeActor = SpawnActor(APostProcessVolume);
            }
        }

        FHudUIConfig UIConfig;
        UIConfig.ListenerObject = this;
        UIConfig.ShowFuncName = n"ShowView";
        UIConfig.HideFuncName = n"HideView";
        ViewUtil::ShowHudTipWnd(GameMainWndName::DrowningWarningTip, UIConfig);
    }

    void RemovePVolumeActor()
    {
        CurIndex = 0;
        ViewUtil::HideHudTipWnd(GameMainWndName::DrowningWarningTip);
    }

    //# region 死亡水深提醒
    UFUNCTION()
    void ShowView()
    {
        auto MainWndMgr = UNeonClientSysMgr::Get().GameMainWndMgr;
        if(MainWndMgr.IsWndCreateAndShow(GameMainWndName::DrowningWarningTip))
        {
            UDrowningWarningTips WarningUI = Cast<UDrowningWarningTips>(MainWndMgr.GetWnd(GameMainWndName::DrowningWarningTip));
            if(IsValid(WarningUI))
            {
                WarningUI.ShowWarningUI();
            }
        }
        else
        {
            MainWndMgr.ShowWndAsync(GameMainWndName::DrowningWarningTip);
        }
    }

    UFUNCTION()
    void HideView()
    {
        auto MainWndMgr = UNeonClientSysMgr::Get().GameMainWndMgr;
        UDrowningWarningTips DrowningWarningTip = Cast<UDrowningWarningTips>(MainWndMgr.GetWnd(GameMainWndName::DrowningWarningTip));
        if(DrowningWarningTip != nullptr)
        {
            bFirstInDeepWater = false;
            DrowningWarningTip.CloseUI();
        }
    }

    private APawn _GetPawn()
    {
        APlayerController PC = Gameplay::GetPlayerController(0);
        if(IsValid(PC))
        {
            APawn Pawn = PC.GetControlledPawn();
            if(IsValid(Pawn))
            {
                return Pawn;
            }
        }

        return nullptr;
    }

   /**检测水体相对深度 */
   float GetWaterDepth(float MaxLineRace = 210.f)
   {
        float RelativeDepth = -1;
        auto PC = Gameplay::GetPlayerController(0);
        if(IsValid(PC))
        {
            //1.计算相对水深
            FHitResult HitWaterSurface;//脚底位置向上碰撞水面
            FCollisionQueryParams Params;

            if(IsValid(PC.GetControlledPawn()))
            {
                
                Params.AddIgnoredActor(PC.GetControlledPawn());
                FVector End = PC.GetControlledPawn().GetNavAgentLocation();//脚底
                FVector Start = End + FVector(0, 0, MaxLineRace);//脚底向上5m
                float Distance = Start.Distance(End) / 100.f;
                // Log(f"GetWaterRelativeDepth Start:{Start} End:{End} Distance:{Distance}");
                //如果有水体碰撞
                // System::DrawDebugLine(Start, End, FLinearColor::Blue, 10.0f, 1);
                if (System::LineTraceSingleByProfile(HitWaterSurface, Start, End, n"WaterBodyCollision", Params))
                {
                    if(HitWaterSurface.GetActor() !=nullptr && HitWaterSurface.GetActor().GetComponentByClass(UWaterBodyComponent) !=nullptr)
                    {
                        float StartToWaterSurface = Start.Distance(HitWaterSurface.Location) / 100.f;
                        RelativeDepth = Distance - StartToWaterSurface;
                    }
                    // Log(f"GetWaterRelativeDepth Start:{Start} HitLocation:{HitWaterSurface.Location} RelativeDepth:{RelativeDepth}");
                    // Print(f"GetWaterRelativeDepth Depth:{RelativeDepth}");
                }
                else
                {
                    RelativeDepth = -1;//无水体
                }
            }
            // Log(f"GetWaterRelativeDepth RelativeDepth:{RelativeDepth}");
        }

        return RelativeDepth;
   }

}