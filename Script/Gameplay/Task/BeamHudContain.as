class UBeamHudContain : UWndBase
{
	private UCanvasPanel Contain;

    TMap<int32, FBuoyDesc> BuoyMap;
    TMap<FString, UUserWidget> BeamItemList;
    TMap<FString, UUserWidget> ItemPool;
    
    APlayerController PlayerController = nullptr;
    
    float ScreenScale = 1;
    float ScreenWidth = 1;
    float ScreenHight = 1;

    FGameplayMessageListenerHandle Handle;

    const FName _TickTag_ShowTaskBeam = n"ShowTaskBeam";

    // UFUNCTION(BlueprintOverride)
    // void OnInitialized()
    // {
    //     Log("BeamHudContain Initialized!");
    //     BeamItemList.Empty();
    //     ItemPool.Empty();
        
    //     InitBuoyMap();
    // }

    UFUNCTION(BlueprintOverride)
    void OnCreated()
    {
        Log("BeamHudContain Initialized!");
        Contain = Cast<UCanvasPanel>(UMGWidget.FindChildWidget(n"Contain"));
        BeamItemList.Empty();
        ItemPool.Empty();
        
        InitBuoyMap();
    }

    UFUNCTION(BlueprintOverride)
    void OnShow()
    {
        PlayerController = Gameplay::GetPlayerController(0);
        ResizeFuc(GameplayTags::Event_UI_OnViewPortResize, FOnViewportResizedParam());

        BindDelegate();

        Handle = UGameplayMessageSubsystem::Get().RegisterListener(
            GameplayTags::Event_UI_OnViewPortResize,
            this,
            n"ResizeFuc",
            FOnViewportResizedParam());

        auto TickMgr = GetOrCreateTickContainer(); 
        TickMgr.UnRegisterTick(_TickTag_ShowTaskBeam); 
        TickMgr.RegisterTick(_TickTag_ShowTaskBeam, 0, FOnCommonTickFired(this, n"Tick"));
    }

    UFUNCTION(BlueprintOverride)
    void OnHide()
    {
        UGameplayMessageSubsystem::Get().UnregisterListener(Handle);
        GetOrCreateTickContainer().UnRegisterTick(_TickTag_ShowTaskBeam);
    }

    UFUNCTION(BlueprintOverride)
    void OnPreDestroy()
    {
        BeamItemList.Empty();
        ItemPool.Empty();
    }

    // UFUNCTION(BlueprintOverride)
    // void Destruct()
    // {
    //     BeamItemList.Empty();
    //     ItemPool.Empty();
    // }

    UFUNCTION()
    void Tick(float32 DeltaTime)
    {
        if(PlayerController != nullptr && PlayerController.GetControlledPawn() != nullptr)
        {
            ShowTaskBeamHud();
        }
    }

    UFUNCTION()
    void BindDelegate()
    {
        ULyraUIManagerSubsystem::Get().OnViewportResizedDelegate.AddUFunction(this, n"OnViewportResized");
    }

    UFUNCTION()
    void OnViewportResized()
    {
        UGameplayMessageSubsystem GPMSubSystem = UGameplayMessageSubsystem::Get();
        if(IsValid(GPMSubSystem))
        {
            GPMSubSystem.BroadcastMessage(GameplayTags::Event_UI_OnViewPortResize, FOnViewportResizedParam());
        }
    }

    UFUNCTION()
    void ResizeFuc(FGameplayTag ActualTag, FOnViewportResizedParam InParam)
    {
        //UWorld World = GetWorld();
        ScreenScale = WidgetLayout::GetViewportScale();
        FVector2D ViewportSize = WidgetLayout::GetViewportSize();
        FVector2D RealViewportSize = ViewportSize / ScreenScale;
        ScreenWidth = Math::FloorToFloat(RealViewportSize.X);
        ScreenHight = Math::FloorToFloat(RealViewportSize.Y);
    }

    UFUNCTION()
    void ShowTaskBeamHud()
    {
        UTaskDataProvider TaskMgr = UTaskDataProvider::Get();

        UTaskTableMgr  TableMgr = UTaskTableMgr::Get();
        if(TaskMgr == nullptr || TableMgr == nullptr)
            return;
        
        TArray<FString> KeyList;
        BeamItemList.GetKeys(KeyList);
        //清除不需要显示的浮标
        for(auto Tmp : KeyList)
        {
            if(!TaskMgr.BeamActorList.Contains(Tmp) || TaskMgr.BeamActorList[Tmp] == nullptr)
            {
                ItemPool.Add(Tmp, BeamItemList[Tmp]);
                if(BeamItemList[Tmp] != nullptr)
                {
                    BeamItemList[Tmp].SetVisibility(ESlateVisibility::Collapsed);
                    BeamItemList.Remove(Tmp);
                }

            }
        }

        //创建需要显示的浮标
        for(auto Tmp : TaskMgr.BeamActorList)
        {
            FString K = Tmp.GetKey();
            auto V = Tmp.GetValue();
            auto CurActorId = ULocationActorSubsystem::Get().GetActorLocationId(Tmp.GetValue());

            FBuoyData BuoyInfo;
            FBuoyDesc Cfg = GetBuoyCfgByID(CurActorId,V,BuoyInfo);
            
            if(!BeamItemList.Contains(K) || BeamItemList[K] == nullptr)
            {
                if(ItemPool.Contains(K) && ItemPool[K] != nullptr)
                {
                    BeamItemList.Add(K,ItemPool[K]);
                    BeamItemList[K].SetVisibility(ESlateVisibility::HitTestInvisible);
                    ItemPool.Remove(K);
                }
                else
                {
                    if(Cfg.ID > 0)
                    {
                        UUserWidget Widget = WidgetBlueprint::CreateWidget(Cfg.BpPath, PlayerController);
                        BeamItemList.Add(K,Widget);
                        if(Widget != nullptr)
                        {
                            Contain.AddChild(Widget);
                            Widget.SetVisibility(ESlateVisibility::HitTestInvisible);
                            UItemBase Item = Cast<UItemBase>(Widget);
                            if(Item != nullptr)
                            {
                                Item.SetOwnerActor(V);
                                Item.SetBuoyInfo(BuoyInfo);
                                Item.SetIemIcon(Cfg.Icon);
                            }
                                
                        }
                    }
                    
                }
            }
        }


        //更新所有浮标的位置
        FVector PlayerLoc = PlayerController.GetControlledPawn().GetActorLocation();
        for(auto Tmp : BeamItemList)
        {
            FString K = Tmp.GetKey();
            UItemBase V = Cast<UItemBase>(Tmp.GetValue());

            if(!TaskMgr.BeamActorList.Contains(K))
                continue;

            auto CurActor = TaskMgr.BeamActorList[K];
            auto CurActorId = ULocationActorSubsystem::Get().GetActorLocationId(CurActor);
            bool CanShow = false;
            if(IsValid(CurActor))
            {
                FVector ActorLoc = CurActor.GetActorLocation();
                FVector ActorPos = CurActor.GetActorLocation();
                FBuoyData BuoyInfo;
                FBuoyDesc Cfg = GetBuoyCfgByID(CurActorId,CurActor,BuoyInfo);

                if(Cfg.ID > 0)
                {
                    FVector XR = CurActor.GetActorRotation().Vector();
                    FVector Df1 = XR * Cfg.Offset.X;
                    FVector Df2 = XR * Cfg.Offset.Y;
                    FVector NewOffset = FVector(Df1.X+ Df2.X ,Df1.Y+ Df2.Y,Cfg.Offset.Z);
                    ActorLoc = FVector(ActorLoc.X+ NewOffset.X, ActorLoc.Y + NewOffset.Y, ActorLoc.Z + NewOffset.Z);
                } 
			
                FVector2D ScreenLoc = FVector2D(0, 0);
                bool Res = PlayerController.ProjectWorldLocationToScreen(ActorLoc, ScreenLoc, true);
                if(Res &&
                    ScreenLoc.X > 0 &&
                    ScreenLoc.X <= ScreenWidth &&
                    ScreenLoc.Y > 0 &&
                    ScreenLoc.Y < ScreenHight)
                {

                    FVector2D NewPos = FVector2D(ScreenLoc.X /ScreenScale, ScreenLoc.Y /ScreenScale);
                    ViewUtil::SetPosition(V,NewPos);

                    float Len = PlayerLoc.Distance(ActorPos)/100.0f;
                    V.SetItemLen(Len);
                    if(Cfg.ID > 0)
                    {
                        CanShow = (Len > Cfg.ShowDistanceMax || Len < Cfg.ShowDistanceMin) ? false : true;
                    }
                    
                }
            }

            if(CanShow)
                V.SetVisibility(ESlateVisibility::HitTestInvisible);
            else
                V.SetVisibility(ESlateVisibility::Collapsed);
        }
    }

    UFUNCTION()
    void InitBuoyMap()
    {
        Log("BeamHudContain InitBuoyMap");

        BuoyMap.Empty();

        UTaskTableMgr  TableMgr = UTaskTableMgr::Get();
        UDataTable DataTable = TableMgr.GetCfgData(n"BuoyDesc");
        if(DataTable != nullptr)
        {
            TArray<FBuoyDesc> TempList;
            DataTable.GetAllRows(TempList);
            for(auto KeyValue : TempList)
            {
                int32 ID = KeyValue.ID;
                if(BuoyMap.Contains(ID))
                {
                    BuoyMap[ID] = KeyValue;
                }
                else
                {
                    BuoyMap.Add(ID, KeyValue);
                }
            }
        }
    }

    UFUNCTION()
    FBuoyDesc GetBuoyCfgByID(int32 InBuoyID,AActor InActor ,FBuoyData& OutBuoyInfo)
    {
        FBuoyDesc BackData = FBuoyDesc();
        if(BuoyMap.Contains(InBuoyID))
        {
            BackData = BuoyMap[InBuoyID];
        }
        if(IsValid(InActor))
        {
            auto LocationActor  = Cast<ANeonTaskItemActorBase>(InActor);
            if(LocationActor != nullptr)
            {
                OutBuoyInfo = LocationActor.BuoyData;

                if(BackData.ID == 0)
                {
                    if(OutBuoyInfo.Type != EBuoyType::None)
                    {
                        int32 NewId = int32(OutBuoyInfo.Type);
                        if(BuoyMap.Contains(NewId))
                        {
                            BackData = BuoyMap[NewId];
                        }
                    }
                } 
            }else
            {
                auto TempActor  = Cast<ATaskAIItemBase>(InActor);
                if(TempActor != nullptr)
                {
                    OutBuoyInfo = TempActor.BuoyData;

                    if(BackData.ID == 0)
                    {
                        if(OutBuoyInfo.Type != EBuoyType::None)
                        {
                            int32 NewId = int32(OutBuoyInfo.Type);
                            if(BuoyMap.Contains(NewId))
                            {
                                BackData = BuoyMap[NewId];
                            }
                        }
                    } 
                }
            }
        }

        return BackData;
    }
    
}