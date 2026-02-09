UCLASS()
class UVoxelLevelInstanceTool : UObject
{
    const int MAX_LEVEL_NUM = 6;

    TArray<FPCGScatterSpawnInfo> ScatterSpawnPOIList = TArray<FPCGScatterSpawnInfo>();;

    UPROPERTY()
    UWorld World;

    UPROPERTY()
    TObjectPtr<AVoxelStampActor>  VoxelStampActor;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Spawn, Meta = (DisplayName="关卡模板"))
	TSubclassOf<ANeonAISpawnLevelInstance> LevelMapInst; 

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spawn")
    UNeonAISpawnLevelData CurrentSpawnLevelData;

    UPROPERTY()
    TArray<ANeonAISpawnLevelInstance> Levels;

    FTimerHandle CheckTimerHandle;

    bool bLevelInited = false;
    
    void Init(UWorld InWorld,TArray<FPCGScatterSpawnInfo> InScatterSpawnPOIList,
              TSubclassOf<ANeonAISpawnLevelInstance> InLevelMapInst,UNeonAISpawnLevelData InCurrentSpawnLevelData)
    {
        Print("Init------------");
        //Impl::SpawnInternal(InWorld);
        ScatterSpawnPOIList.Empty();
        for (int32 i = 0; i < InScatterSpawnPOIList.Num(); i++)
        {
            ScatterSpawnPOIList.Add(InScatterSpawnPOIList[i]);
            Print("i="+i);
        }
        World = InWorld;

        LevelMapInst = InLevelMapInst;

        CurrentSpawnLevelData = InCurrentSpawnLevelData;

        if(!IsValid(VoxelStampActor.Get()))
        {
            TArray<AActor> FoundActors;
            Voxel::GetAllActorsOfClass(InWorld,AVoxelStampActor.Get(), FoundActors);
            
            if(FoundActors.Num()>0)
            {
                VoxelStampActor = Cast<AVoxelStampActor>(FoundActors[0]);
                // 验证转换是否成功
                if (!IsValid(VoxelStampActor.Get()))
                {
                    Print("错误：无法将AActor转换为AVoxelStampActor");
                    return;
                }
            }
        }
        bLevelInited = true;
    }
    
    void DestoryUnUsedActor()
    {
        // 获取ALandscape类
        UClass LandscapeClass = ALandscapeStreamingProxy::StaticClass();
        
        // 存储找到的所有Landscape
        TArray<AActor> FoundLandscapes;
        
        // 获取当前世界中的所有Landscape
        Gameplay::GetAllActorsOfClass(LandscapeClass,FoundLandscapes);
        
        // 遍历并删除所有Landscape
        for (AActor LandscapeActor : FoundLandscapes)
        {
            if (IsValid(LandscapeActor))
            {
                // 销毁Landscape Actor
                LandscapeActor.SetActorHiddenInGame(true);
                LandscapeActor.DestroyActor();
            }
        }
    }

    void DestoryDirectLightActor()
    {
        // 获取ALandscape类
        UClass LightClass = ADirectionalLight::StaticClass();
        
        // 存储找到的所有Landscape
        TArray<AActor> Founds;
        
        // 获取当前世界中的所有Landscape
        Gameplay::GetAllActorsOfClass(LightClass,Founds);
        
        // 遍历并删除所有Landscape
        for (AActor LActor : Founds)
        {
            if (IsValid(LActor))
            {
                // 销毁Landscape Actor
                LActor.SetActorHiddenInGame(true);
                LActor.DestroyActor();
            }
        }
    }

    UFUNCTION()
    void CheckLevelInstance()
    {
        // 第三步：检查是否还有 Actor 存在
        TArray<AActor> RemainingActors;
        Gameplay::GetAllActorsOfClass(LevelMapInst, RemainingActors);
        
        if (RemainingActors.Num() == 0)
        {
            Print("Successfully destroyed all actors");
        }
        else
        {
            Print("actors still exist, forcing removal"+RemainingActors.Num());
            // 如果有残留，强制删除
            for (AActor LActor : RemainingActors)
            {
                LActor.SetActorHiddenInGame(true);
                LActor.DestroyActor();
            }
        }
       
        System::ClearAndInvalidateTimerHandle(CheckTimerHandle);

    }

    void DestoryLevelInstanceActor()
    {
#if EDITOR
        // 获取ALandscape类
        UClass LiClass = LevelMapInst;
        
        // 存储找到的所有Landscape
        TArray<AActor> Founds;
        
        // 获取当前世界中的所有Landscape
        Gameplay::GetAllActorsOfClass(LiClass,Founds);
        
        // 遍历并删除所有Landscape
        for (AActor LActor : Founds)
        {
            if (IsValid(LActor))
            {
                // 销毁Landscape Actor
                LActor.SetActorHiddenInGame(true);
                LActor.DestroyActor();
            }
        }
           // 第二步：等待2秒让 UE 处理销毁
        
        System::ClearAndInvalidateTimerHandle(CheckTimerHandle);
        if(Founds.Num()>0)
        {
            CheckTimerHandle = System::SetTimerByName(this, n"CheckLevelInstance", 2, false);
        }
#else
        if(Levels.Num()>0)
        {
            for(int i = 0; i<Levels.Num(); i++)
            {
                if(IsValid(Levels[i]))
                {
                    Levels[i].UnSetLevelMap();
                }
            }
        }
#endif            

    }

      // 如果知道HDRIBackdrop的具体类
     void HideAndDeleteHDRIBackdropByClass()
     {
         // 注意：这里的"AHDRIBackdrop_C"是蓝图生成类的典型命名
         UClass HDRIBackdropClass = FSoftClassPath("Blueprint'/HDRIBackdrop/Blueprints/HDRIBackdrop.HDRIBackdrop_C'").TryLoadClass();
         TArray<AActor> FoundActors;
         
         if (IsValid(HDRIBackdropClass))
         {
             // 按类查找
             Gameplay::GetAllActorsOfClass(HDRIBackdropClass, FoundActors);

             if (FoundActors.Num() == 0)
             {
                 Print("HideAndDeleteHDRIBackdropByClass FoundActors num=0----------------------------------------------------------------");
                 return;
             }
             
             // 处理所有找到的HDRIBackdrop Actor
             for (AActor HDRIBackdrop : FoundActors)
             {
                 Print("HideAndDeleteHDRIBackdropByClass:" + HDRIBackdrop.GetName());
                 if (IsValid(HDRIBackdrop))
                 {
                     Print("------------------------------- delete HideAndDeleteHDRIBackdropByClass:" + HDRIBackdrop.GetName());
                     HDRIBackdrop.SetActorHiddenInGame(true);
                     HDRIBackdrop.DestroyActor();
                 }
             }
         }
     }

    int32 GetRealSize(ELevelInstanceHierachy Hierachy) 
    {
        int32 MaxAllowedSize = 0;

        switch (Hierachy)
        {

        case ELevelInstanceHierachy::XXLlevel:
            MaxAllowedSize = 256;    // xxl
            break;

        case ELevelInstanceHierachy::XLlevel:
            MaxAllowedSize = 128;    // xl
            break;

        case ELevelInstanceHierachy::Llevel:
            MaxAllowedSize = 110;    // l
            break;

        case ELevelInstanceHierachy::Mlevel:
            MaxAllowedSize = 80;    // M
            break;

        case ELevelInstanceHierachy::Slevel:
            MaxAllowedSize = 32;    // S
            break;

        case ELevelInstanceHierachy::XSlevel:
            MaxAllowedSize = 16;    // xs
            break;

        default:
            return 0;
        }
        return MaxAllowedSize;
    }

    void SpawnLevelsUsingScatter()
    {
        for (int Lv = 0; Lv < MAX_LEVEL_NUM; ++Lv)
        {
            TArray<FScatterPOIInfo> List = ScatterSpawnPOIList[Lv].POISpawnList;
            for (FScatterPOIInfo It : List)
            {
                SpawnSinglePOI(It);
            }
        }
        Print("SpawnLevelsUsingScatter end --------------------------------------------------------------------");

        //DestoryUnUsedActor();

        //HideAndDeleteHDRIBackdropByClass();
    }

    /*--------------------------------------------------
      5. 单个 POI 的 Spawn
    --------------------------------------------------*/
    void SpawnSinglePOI(FScatterPOIInfo It)
    {
        FVector  Loc = It.ScatterPoint.Position;
        FRotator Rot;
        Rot.Pitch = 0;
        Rot.Yaw   = It.ScatterPoint.YawRotation;
        Rot.Roll  = 0;

        FVector WorldPosition;
        AttachLandscapePatch(It,WorldPosition);

        FRotator Rotator = FRotator(0, 0, 0);
        AActor LocalSpawnActor = SpawnActor(LevelMapInst, WorldPosition, Rotator, NAME_None, true);
	    ANeonAISpawnLevelInstance LocalLevelInstance = Cast<ANeonAISpawnLevelInstance>(LocalSpawnActor);

        bool bLandscapePOI = It.ScatterPoint.Grades.Contains(7); // from point scattter library.cpp
        if(LocalLevelInstance != nullptr)
        {
            FString POI_Name = It.POIInfo.POIName.ToString();
            {
                LocalLevelInstance.SetLevelMap(It.POIInfo.POISoftPtr);
                //LocalLevelInstance.SetActorLabel(POI_Name); //EDITOR function
                if(bLandscapePOI)
                {
                    LocalLevelInstance.Tags.Add(FName("LandscapePOI"));
                }
            }
            FinishSpawningActor(LocalLevelInstance);
            Levels.Add(LocalLevelInstance);
        }
    }

    /*--------------------------------------------------
      6. Voxel 高度射线（伪码，按你插件真实接口改）
    --------------------------------------------------*/
    float VoxelTraceHeight(FVector Pos)
    {
        return 0.0; // fallback
    }

    /*--------------------------------------------------
      7. LandscapePatch 逻辑，完全搬原脚本
    --------------------------------------------------*/
    void AttachLandscapePatch(FScatterPOIInfo It,FVector& WorldPosition)
    {
        if(!IsValid(VoxelStampActor.Get()))
        {
            TArray<AActor> FoundActors;
            Gameplay::GetAllActorsOfClass(AVoxelStampActor.Get(), FoundActors);
            
            if(FoundActors.Num()>0)
            {
                VoxelStampActor = Cast<AVoxelStampActor>(FoundActors[0]);
                // 验证转换是否成功
                if (!IsValid(VoxelStampActor.Get()))
                {
                    Print("错误：无法将AActor转换为AVoxelStampActor");
                    return;
                }
            }
        }
        UVoxelHeightmapModifierComponent HeightmapModifier = VoxelStampActor.Get().GetHeightmapModifierComponent();

        if (!IsValid(HeightmapModifier))
        {
            Print("错误：VoxelStampActor没有HeightmapModifierComponent组件");
            return;
        }
        FVector Location = It.ScatterPoint.Position;
        float NetRadius = It.POIInfo.NetRadius;
        
        FVector2D Location2D = FVector2D(Location.X,Location.Y);
        Location2D = Location2D / 100.0f;
        FVector2D Offset = FVector2D(1024,1024);
        FVector2D OffsetLocation = Location2D + Offset;
        //FVector WorldPosition;
        NetRadius = NetRadius/100.0f;

        int32 realsize = GetRealSize(It.POIInfo.Hierachy);

        if(!It.POIInfo.POIHmap.IsValid())
        {
            auto _NoWarningTip = It.POIInfo.POIHmap.ToSoftObjectPath().TryLoad();
        }

        float r = CurrentSpawnLevelData.POILandscape_UnscaledPatchCovergeArray[It.POIInfo.Hierachy]/ 100.f;// - It.ScatterPoint.Radius;

        UTexture2D t=nullptr;
        if (!IsValid(It.POIInfo.POIHmap.Get()))
        {
            // 尝试同步加载
            FString TexturePath = It.POIInfo.POIHmap.ToSoftObjectPath().ToString();
            if (!TexturePath.IsEmpty())
            {
                t= Cast<UTexture2D>(LoadObject(nullptr, TexturePath));
                Print("TexturePath=" + TexturePath);
            }
        }

        if(!IsValid(t) && !IsValid(It.POIInfo.POIHmap.Get()))
        {
            FString POI_Name = It.POIInfo.POIName.ToString();
            Print("POIHmap texture is NULL: X=" + POI_Name);
            return;
        }
        Print("HeightmapModifier.PatchCircular NetRadius=" + NetRadius +" r="+r);
        //HeightmapModifier.PatchCircular(OffsetLocation,r/100.0,It.POIInfo.POIHmap.Get(),NetRadius*2/0.75,WorldPosition);
        HeightmapModifier.PatchCircular(OffsetLocation,NetRadius,!IsValid(It.POIInfo.POIHmap.Get())?t:It.POIInfo.POIHmap.Get(),
             r,WorldPosition);
        Print("OffsetLocation: X=" + OffsetLocation.X + ", Y=" + OffsetLocation.Y);
        Print("NetRadius: " + NetRadius);
        Print("WorldPosition: X=" + WorldPosition.X + ", Y=" + WorldPosition.Y + ", Z=" + WorldPosition.Z);
    }

    void Gen1_VoxelHeightMap()
    {
        DestoryLevelInstanceActor();
        //------------------------------------------------------
        UVoxelHeightmapModifierComponent HeightmapModifier = VoxelStampActor.Get().GetHeightmapModifierComponent();

        if (!IsValid(HeightmapModifier))
        {
            Print("错误：VoxelStampActor没有HeightmapModifierComponent组件");
            return;
        }
        FString PngFileFolder = "Voxel/HeightMap/20251216";
        HeightmapModifier.LoadNextHeightMapInCycle(PngFileFolder);
        HeightmapModifier.Update();
        //--------------------------------------------------------

        SpawnLevelsUsingScatter();
        HeightmapModifier.Update();

#if !EDITOR
        Gen2();
#endif        
        
    }

    void Gen2()
    {

        DestoryUnUsedActor();

        HideAndDeleteHDRIBackdropByClass();

        DestoryDirectLightActor();

        GenerateGrassRock();
    }

    void ReInit()
    {
        if(bLevelInited)
        {
            // 获取当前关卡名
            FString LevelNameFs = Gameplay::GetCurrentLevelName();

            UE_LOG(n"UVoxelLevelInstanceTool",ELogVerbosity::Log,"Current Level Name is " + LevelNameFs);
            
            FName LevelName(LevelNameFs);
            // 重新打开当前关卡
            Gameplay::OpenLevel(LevelName);

            bLevelInited = false;
        }
    }

    void GenerateGrassRock()
    {
        Print("RefreshPCGRuntimeComponent GenerateGrassRock in");
                // 获取ALandscape类
        UClass PCGVolumeClass = APCGVolume::StaticClass();

        
        // 存储找到的所有Landscape
        TArray<AActor> Founds;
        
        // 获取当前世界中的所有Landscape
        Gameplay::GetAllActorsOfClass(PCGVolumeClass,Founds);
        
        // 遍历并删除所有Landscape
        for (AActor PCGVolumeAcctor : Founds)
        {
            Print("RefreshPCGRuntimeComponent find");
            if (IsValid(PCGVolumeAcctor))
            {
                UPCGComponent PCGC = PCGVolumeAcctor.GetComponentByClass(UPCGComponent);
                if(IsValid(PCGC))
                {
                    PCGC.Cleanup(false);
                    PCGC.Generate(true);
                    //PCGC.Activate(true); 
                    //PCGC.RefreshPCGRuntimeComponent(true);
                    Print("RefreshPCGRuntimeComponent11");
                }
            }
        }
        Print("RefreshPCGRuntimeComponent GenerateGrassRock out");
    }
}