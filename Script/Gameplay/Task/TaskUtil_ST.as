// 针对StateTree新版任务系统，原版的TaskUtil太过臃肿，希望能够只保留使用中的函数。
namespace TaskUtil_ST
{
    UFUNCTION()
    AActor GetNearestLocationActor(FVector Origin, int32 ActorId, float32& Distance)
    {
        return Neon::FindNearestActor(Origin, GetLocationActorList(ActorId), Distance);
    }

    UFUNCTION()
    TArray<AActor> GetLocationActorList(int32 ActorId)
    {
        TArray<AActor> BackData;
        ULocationActorSubsystem LocationActorSubsystem = ULocationActorSubsystem::Get();
        if(LocationActorSubsystem != nullptr)
        {
            TArray<AActor> TempList = LocationActorSubsystem.GetLocationActorsByActorId(ActorId);
            for(auto Value : TempList)
            {
                if(IsValid(Value))
                {
                    BackData.Add(Value);
                }
            }
        }
        return BackData;
    }

    UFUNCTION()
    ANeonPlayerController GetPlayerController()
    {
        ANeonPlayerController BackData;
        APlayerController Pc = Gameplay::GetPlayerController(0);
        if(Pc != nullptr)
        {
            BackData = Cast<ANeonPlayerController>(Pc);
        }
        return BackData;
    }

    UFUNCTION()
    bool GetFirstPlayerIsStandaloneOrAutonomousProxy()
    {
        Log(n"LogStateTree", "TaskUtil_ST::GetFirstPlayerIsStandaloneOrAutonomousProxy");
        if (!IsValid(TaskUtil_ST::GetPlayerController()))
        {
            return false;
        }

        if (!IsValid(TaskUtil_ST::GetPlayerController().GetControlledPawn()))
        {
            return false;
        }

        return Neon::GetPlayerIsStandaloneOrAutonomousProxy(TaskUtil_ST::GetPlayerController().GetControlledPawn());
    }

    UFUNCTION()
    FGuid GetActorOuterLevelInstanceGUID(const AActor InActor)
	{
        Log(n"LogStateTree", "TaskUtil_ST::GetActorOuterLevelInstanceGUID");
		auto LI = Cast<AScriptNeonTaskLevelInstance>(Neon::GetActorOuterLevelInstance(InActor));
		if (!IsValid(LI))
		{
            Warning(n"LogStateTree", "TaskUtil_ST::GetActorOuterLevelInstanceGUID : if (!IsValid(LI))");
			return FGuid();
		}

		return LI.GetTaskContextActorUniqueId();
	}

    UFUNCTION()
    UGameTaskComponent_ST GetTaskComponent()
    {
        UNeonTaskComponent Tp = Neon::GetNeonTaskComponent(GetPlayerController());
        return Cast<UGameTaskComponent_ST>(Tp);
    }

    UFUNCTION()
    int64 GetGameOverTime()
    {
        int64 BackData = 0;
        UTaskGameStateComponent_ST TaskGameStateComponent = GetTaskGameStateComponent();
        if(TaskGameStateComponent != nullptr)
        {
            BackData = TaskGameStateComponent.GetGameOverTime();
        }
        return BackData;
    }

    UTaskGameStateComponent_ST GetTaskGameStateComponent()
    {
        UTaskGameStateComponent_ST BackData;
        AGameStateBase GameState = Gameplay::GetGameState();
        if(GameState != nullptr)
        {
            ALyraGameState LyraGameState = Cast<ALyraGameState>(GameState);
            if(LyraGameState != nullptr)
            {
                BackData = LyraGameState.GetComponentByClass(UTaskGameStateComponent_ST);
            }
        }
        
        return BackData;
    }


     UFUNCTION()
    TArray<AActor> GetNearLocationActorList(FVector Origin, int32 ActorId, float Distance)
    {
        TArray<AActor> BackData;
        TArray<AActor> ActorList = GetLocationActorList(ActorId);
        for(auto Value : ActorList)
        {
            if(!IsValid(Value))
                continue;
            
            FVector ItemLoc = Value.GetActorLocation();
            float Dis = Origin.Distance(ItemLoc) / 100.f;
            if(Dis <= Distance)
            {
                BackData.Add(Value);
            }
        }
        return BackData;
    }

    float GetVectorToScreenLen(FVector ActorLoc)
    {
        float BackData = -1;

        float ScreenScale = WidgetLayout::GetViewportScale();
        FVector2D ViewportSize = WidgetLayout::GetViewportSize();
        FVector2D RealViewportSize = ViewportSize / ScreenScale;
        float ScreenWidth = Math::FloorToFloat(RealViewportSize.X);
        float ScreenHight = Math::FloorToFloat(RealViewportSize.Y);

        ANeonPlayerController PlayerController = GetPlayerController();
        FVector2D ScreenLoc = FVector2D(0, 0);
        bool bHas = PlayerController.ProjectWorldLocationToScreen(ActorLoc, ScreenLoc, true);
        FVector2D ViewPos = FVector2D(ScreenLoc.X /ScreenScale, ScreenLoc.Y /ScreenScale);
        if(bHas &&
            ViewPos.X > 0 &&
            ViewPos.X <= ScreenWidth &&
            ViewPos.Y > 0 &&
            ViewPos.Y < ScreenHight)
        {
            
            BackData = ViewPos.Distance(FVector2D(ScreenWidth/2,ScreenHight/2));
        }
        return BackData;
    }

    //客户端
    UFUNCTION()
    UTaskItemComponent Client_GetTaskItemComponent()
    {
        return GetTaskItemComponent(GetPlayerController());
    }

    //获得任务拾取物品 S or C
    UFUNCTION()
    UTaskItemComponent GetTaskItemComponent(ANeonPlayerController PlayerController)
    {
        UTaskItemComponent BackData;
        if(PlayerController != nullptr)
        {
            BackData = PlayerController.GetComponentByClass(UTaskItemComponent);
        }
        return BackData;
    }

    // 任务地图
    bool IsTaskMap()
    {
        FTaskLevelDesc_ST LevelData ;
        bool bHas = UTaskDataProvider::Get().GetLevelDataRef(LevelData);
        if(bHas)
        {
            return true;
        }
        
        return UTaskDataProvider::Get().IsPCGMap();
    }

}