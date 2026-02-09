// /Tools/SpawnFogTool.as
namespace SpawnFogTool
{
    enum FogType
    {
        Fog_Unknown,            // 0
        Fog_Volumetric,         // 1
        Fog_UltraDynamicSky     // 2
    };
    // Configuration paths (centralized for easy maintenance)
    const FString DataAssetPath = "/NeonBaseGame/PCG/Atmosphere/DA_Atmosphere";
    const FString VolumetricFogClassPath = "Blueprint'/Game/Environments/VolumetricFog/BP/BP_VolumetricFog.BP_VolumetricFog_C'";

    const FString UltraDynamicSkyClassPath = "Blueprint'/UltraDynamicSky/Blueprints/Ultra_Dynamic_Sky.Ultra_Dynamic_Sky_C'";
    const FString PCGLevelGlobalConfigSample_DA_Path = "/NeonBaseGame/PCG/Configs/DA_PCGLevelGlobalConfigSample";

    namespace Impl
    {
        void PrintLog(FString Msg,bool OnlyCmd = false)
        {
            if (IsRunningCommandlet())
            {
                Print(Msg);    
            }
            else
            {
                //if(!OnlyCmd)
                //    FMessageDialog::Open(EAppMsgType::Ok, FText::FromString(Msg)); 
                Print(Msg);    
            }
            
        }
        void ClearExistingFogActors(UWorld InWorld,UClass TargetClass)
        {
            if (!IsValid(InWorld))
            {
                return;
            }
                
            TArray<AActor> FoundActors;
            Gameplay::GetAllActorsOfClass(TargetClass, FoundActors);
            
            for (AActor Actor : FoundActors)
            {
                if(IsValid(Actor))
                    Actor.DestroyActor();
            }
        }

        UClass GetCurrentUDSSkyActorBPClass(UWorld InWorld,UClass TargetClass)
        {
            if (!IsValid(InWorld))
            {
                return nullptr;
            }
                
            TArray<AActor> FoundActors;
            Gameplay::GetAllActorsOfClass(TargetClass, FoundActors);
            
            if(FoundActors.Num()>0)
            {
                UClass BPClass = FoundActors[0].GetClass();
                if(IsValid(BPClass))
                {
                    return BPClass;
                }
            }
            
            return nullptr;
        }

        AActor GetCurrentFirstUDSSkyActor(UWorld InWorld,UClass TargetClass)
        {
            if (!IsValid(InWorld))
            {
                return nullptr;
            }
                
            TArray<AActor> FoundActors;
            Gameplay::GetAllActorsOfClass(TargetClass, FoundActors);
            
            if(FoundActors.Num()>0)
            {
                if(IsValid(FoundActors[0]))
                {
                    return FoundActors[0];
                }
            }
            
            return nullptr;
        }

        void SetUDSSkyExpHeightBaseFogDensity(UWorld InWorld,UClass UDSClass,float NewValue)
        {
            if (!IsValid(InWorld)) return;

            //UNeonBlueprintFunctionLibrary::CallBlueprintFunction_Float(UdsSkyActor,VarName,NewValue);
#if EDITOR             
            TArray<AActor> FoundActors;
            Gameplay::GetAllActorsOfClass(UDSClass, FoundActors);
            
            if(FoundActors.Num()>0)
            {
                FName Name = n"Base Fog Density";
                float32 OldValue = 0.0;
                if(Neon::GetActorFloatProperty(FoundActors[0],Name,OldValue))
                {
                    if(OldValue!=NewValue)
                    {
                        if(!Neon::SetActorFloatProperty(FoundActors[0],Name,NewValue))
                        {
                            FString Msg = "SetUDSSkyExpHeightBaseFogDensity error ";
                            //FMessageDialog::Open(EAppMsgType::Ok, FText::FromString(Msg)); 
                            PrintLog(Msg);
                            
                        }
                    }

                }

            }
#endif
        }

        //if not BP_VolumetricFog or Ultra_Dynamic_Sky child class, it will return false
        bool ValidateFogBlueprints(UNeonAtmosphereDataAsset AtmosphereDA, UClass TargetClass,UClass TargetClass2)
        {
            if (!IsValid(AtmosphereDA) || !IsValid(TargetClass)) return false;
#if EDITOR
            FString TargetParentName = TargetClass.GetFullName();
            FString TargetParentName2 = TargetClass2.GetFullName();

            for (int i = 0; i < AtmosphereDA.AtmosphereMasterTable.FogBlueprints.Num(); i++)
            {
                FNeonFogTable Entry = AtmosphereDA.AtmosphereMasterTable.FogBlueprints[i];

                UBlueprint loadedBP = Entry.BlueprintPtr.EditorOnlyLoadSynchronous();
                Print("Loaded:"+loadedBP.GetFullName());

                // 1. Load only the blueprint's class metadata (without loading resource content)
                UObject SoftObj = Entry.BlueprintPtr.Get();
                if (!IsValid(SoftObj))
                {
                    FString Msg = "Invalid Fog Blueprint at index " + (i+1) + ": Empty or invalid path";
                    //FMessageDialog::Open(EAppMsgType::Ok, FText::FromString(Msg)); 
                    PrintLog(Msg);
                    return false;
                }

                //  2. Get the blueprint's generated class (key: load only UClass metadata)
                UBlueprint FogBP = Cast<UBlueprint>(SoftObj);
                UClass GeneratedClass = FogBP.GetGeneratedClass();
                if (!IsValid(GeneratedClass))
                {
                    FString Msg = "Invalid Fog Blueprint at index " + (i+1) + ": get Fog resource error";
                    //FMessageDialog::Open(EAppMsgType::Ok, FText::FromString(Msg));
                    PrintLog(Msg); 
                    return false;
                }

                // 3. Verify inheritance relationship (using only UClass metadata)
                bool IsValidChild = false;
                UClass CurrentClass = GeneratedClass;
                const int32 MaxInheritanceDepth = 1000;
                int32 TraversalDepth = 0;
                while (IsValid(CurrentClass) && TraversalDepth < MaxInheritanceDepth)
                {
                    if (CurrentClass.GetFullName() == TargetParentName || CurrentClass.GetFullName() == TargetParentName2)
                    {
                        IsValidChild = true;
                        break;
                    }
                    CurrentClass = CurrentClass.GetSuperClass(); 
                    if(IsValid(CurrentClass))
                        Print(CurrentClass.GetFullName());
                    TraversalDepth++;
                }

                if (!IsValidChild)
                {
                    FString Msg = "Invalid Fog Blueprint at index " + (i+1) + ": not uds Fog resource";
                    //FMessageDialog::Open(EAppMsgType::Ok, FText::FromString(Msg)); 
                    PrintLog(Msg);
                    return false;
                }
            }
            
#endif
            return true;
        }

        //if current uds sky is in fog datatable
        bool isInFogDataTable(UNeonAtmosphereDataAsset AtmosphereDA,UClass CurrentSkyClass)
        {
            if (!IsValid(AtmosphereDA) || !IsValid(CurrentSkyClass)) return false;
            bool IsFogSky= false;
            FString CurrentSkyClassName = CurrentSkyClass.GetFullName();

#if EDITOR
            for (int i = 0; i < AtmosphereDA.AtmosphereMasterTable.FogBlueprints.Num(); i++)
            {
                FNeonFogTable Entry = AtmosphereDA.AtmosphereMasterTable.FogBlueprints[i];

                UBlueprint loadedBP = Entry.BlueprintPtr.EditorOnlyLoadSynchronous();
                FString loadedBPFullname = loadedBP.GetGeneratedClass().GetFullName();
                if(loadedBPFullname == CurrentSkyClassName)
                {
                    IsFogSky = true;
                    Print("isInFogDataTable found:"+loadedBPFullname + ":" + CurrentSkyClassName);
                    break;
                }
                else
                {
                    Print("isInFogDataTable not same:"+loadedBPFullname + ":" + CurrentSkyClassName);
                }
            }
#endif
            return IsFogSky;
        }

        bool isUltraDynamicSkyFog(UClass GeneratedClass,UClass UltraDynamicSkyMasterClass)
        {
            FString UDSClassPath = UltraDynamicSkyMasterClass.GetFullName();
            bool IsValidChild = false;
            UClass CurrentClass = GeneratedClass;
            const int32 MaxInheritanceDepth = 1000;
            int32 TraversalDepth = 0;
            while (IsValid(CurrentClass) && TraversalDepth < MaxInheritanceDepth)
            {
                if (CurrentClass.GetFullName() == UDSClassPath)
                {
                    IsValidChild = true;
                    break;
                }
                CurrentClass = CurrentClass.GetSuperClass(); 
                if(IsValid(CurrentClass))
                    Print(CurrentClass.GetFullName());
                TraversalDepth++;
            }

            if (!IsValidChild)
            {
                return false;
            }
            return true;
        }

        UClass GetVolumetricFogClass()
        {
            // 1. 创建软类路径（解析蓝图路径字符串）
            UClass TargetClass = FSoftClassPath(VolumetricFogClassPath).TryLoadClass();
            if (!IsValid(TargetClass))
            {
                return nullptr;
            }
            return TargetClass;
        }

        UClass GetUltraDynamicSkyClass()
        {
            // 1. 创建软类路径（解析蓝图路径字符串）
            UClass TargetClass = FSoftClassPath(UltraDynamicSkyClassPath).TryLoadClass();
            if (!IsValid(TargetClass))
            {
                return nullptr;
            }
            return TargetClass;
        }

        FVector GetLandscapeCenter(UWorld InWorld)
        {
            
            if (!IsValid(InWorld)) return FVector(0, 0, 0);
            
            TArray<AActor> LandscapeActors;
            Gameplay::GetAllActorsOfClass(ALandscape, LandscapeActors);

                
            if (LandscapeActors.Num() == 0)
            {
                FString Msg = "Fatal Error: BP_VolumetricFog class not found ALandscape";
                //FMessageDialog::Open(EAppMsgType::Ok, FText::FromString(Msg)); 
                PrintLog(Msg);
                return FVector(0, 0, 0);
            }
                
            
            return LandscapeActors[0].GetActorLocation();
        }

        void SpawnInternal(UWorld InWorld)
        {
            if (!IsValid(InWorld)) return;

            UClass VolumetricFogClass = GetVolumetricFogClass();
            
            if (!IsValid(VolumetricFogClass))
            {
                // Show error if base class not found (critical configuration issue)
                FString Msg = "Fatal Error: BP_VolumetricFog class not found at configured path"+VolumetricFogClassPath;
                //FMessageDialog::Open(EAppMsgType::Ok, FText::FromString(Msg)); 
                PrintLog(Msg);
                return;
            }

            UClass UltraDynamicSkyClass = GetUltraDynamicSkyClass();
            
            if (!IsValid(UltraDynamicSkyClass))
            {
                // Show error if base class not found (critical configuration issue)
                FString Msg = "Fatal Error: BP_UltraDynamicSky class not found at configured path"+UltraDynamicSkyClassPath;
                //FMessageDialog::Open(EAppMsgType::Ok, FText::FromString(Msg)); 
                PrintLog(Msg);
                return;
            }

            // Load and validate data asset
            UNeonAtmosphereDataAsset AtmosphereDA = Cast<UNeonAtmosphereDataAsset>(LoadObject(nullptr, DataAssetPath));
            if (!IsValid(AtmosphereDA))
            {
                //UKismetSystemLibrary::PrintString(nullptr, "Failed to load atmosphere data asset: " + DataAssetPath, true, true, FLinearColor::Red, 10.0f);
                FString Msg = "Failed to load atmosphere data asset: " + DataAssetPath;
                //FMessageDialog::Open(EAppMsgType::Ok, FText::FromString(Msg)); 
                PrintLog(Msg);
                return;
            }

            // Validate blueprint configurations
            if (!ValidateFogBlueprints(AtmosphereDA,VolumetricFogClass,UltraDynamicSkyClass))
                return;

            // Clear existing weather actors first
            ClearExistingFogActors(InWorld,VolumetricFogClass);
      

            TArray<int> ValidIndices;
            for (int i = 0; i < AtmosphereDA.AtmosphereMasterTable.FogBlueprints.Num(); i++)
            {
                FNeonFogTable FogEntry = AtmosphereDA.AtmosphereMasterTable.FogBlueprints[i];
                if (FogEntry.bIsEnabled && FogEntry.BlueprintPtr.IsValid())
                {
                    ValidIndices.Add(i); 
                }
            }

            if (ValidIndices.IsEmpty())
            {
                FString Msg = "No enabled Fog Blueprints found in data asset";
                //FMessageDialog::Open(EAppMsgType::Ok, FText::FromString(Msg));
                PrintLog(Msg);
                return;
            }

            int RandomIndex = Math::RandRange(0,ValidIndices.Num() - 1);
            int SelectedEntryIndex = ValidIndices[RandomIndex];
            FNeonFogTable SelectedEntry = AtmosphereDA.AtmosphereMasterTable.FogBlueprints[SelectedEntryIndex];

 #if EDITOR     
            // 加载蓝图并生成实例（保持原有逻辑）
            UObject LoadedObj = SelectedEntry.BlueprintPtr.Get();
            UBlueprint SelectedBP = Cast<UBlueprint>(LoadedObj);
            if (IsValid(SelectedBP.GetClass()))
            {

                UClass newClass = SelectedBP.GetGeneratedClass();
                if (!IsValid(newClass))
                {
                    FString Msg = "Invalid Fog Blueprint at index " + (RandomIndex+1) + ": get Fog resource error";
                    //FMessageDialog::Open(EAppMsgType::Ok, FText::FromString(Msg)); 
                    PrintLog(Msg);
                    return;
                }

                //if we get UltraDynamicSkyFog, we need del the UltraDynamicSky
                if(isUltraDynamicSkyFog(newClass,UltraDynamicSkyClass))
                {
                    ClearExistingFogActors(InWorld,UltraDynamicSkyClass);
                }
                else  //we get Vo fog,we need switch the SKY with without fog
                {
                    UClass OldUDSSkyClass = GetCurrentUDSSkyActorBPClass(InWorld,UltraDynamicSkyClass);
                    if(IsValid(OldUDSSkyClass))
                    {
                        if(isInFogDataTable(AtmosphereDA,OldUDSSkyClass))
                        {
                            //cleass current sky,and genarate a new sky without fog
                            ClearExistingFogActors(InWorld,UltraDynamicSkyClass);
                            SpawnSkyTool::Spawn(InWorld);
                        }
                    }
                    //we should enable Exponential height Fog
                    int32 RandomInt = Math::RandRange(475, 525);  // 100到1000
                    float RandomValue = RandomInt / 10000.0f;       // 0.01 到 0.1
                    SetUDSSkyExpHeightBaseFogDensity(InWorld,UltraDynamicSkyClass,RandomValue);

                }

                FVector	Location = GetLandscapeCenter(InWorld);//FVector(0.0f, 0.0f,0.0f);
                Location.X = 0;
                Location.Y = 0;
                Location.Z = Location.Z - 5000.0f;
			    FRotator Rotator = FRotator(0.0f, 0.0f,0.0f);
               
			    //AActor SpawnedActor = SpawnActor(SelectedBP.GetGeneratedClass(), Location);

                AActor SpawnedActor = SpawnActor(SelectedBP.GetGeneratedClass(), Location);
                

                if (IsValid(SpawnedActor))
                {
                    FString Msg = "Successfully spawned: " + SpawnedActor.GetName() + " index:"+ (RandomIndex+1) ;
                    //FMessageDialog::Open(EAppMsgType::Ok, FText::FromString(Msg));
                    PrintLog(Msg);
                }
                
            }
            else
            {
                FString Msg = "Successfully spawned: " + SelectedEntry.BlueprintPtr.GetAssetName();
                //FMessageDialog::Open(EAppMsgType::Ok, FText::FromString(Msg));
                PrintLog(Msg);
            }

#endif

        }

        void PrintAllActorPropertyNames()
        {
            UClass UltraDynamicSkyClass = GetUltraDynamicSkyClass();
            TArray<AActor> FoundActors;
            Gameplay::GetAllActorsOfClass(UltraDynamicSkyClass, FoundActors);
            
            if(FoundActors.Num()>0)
            {
                AActor BPActor = FoundActors[0];
                if(IsValid(BPActor))
                {
                    NeonProperty::PrintAllActorPropertyNames(BPActor);
                }
            }
        }

        //---------------------------------------------------------------------------------------------------------------------
        // 从PCG配置中根据权重随机获取一个weather tag
    
        bool GetRandomFogTagFromPCGConfig(UPCGLevelGlobalConfig& PCGLevelGlobalConfig, FGameplayTag& OutFogTag,int Seed)
        {
            if (!IsValid(PCGLevelGlobalConfig))
            {
                return false;
            }
            
            // 假设UPCGLevelGlobalConfig有一个FAtmosphereTagArray类型的成员变量
            FAtmosphereTagArray TagArray = PCGLevelGlobalConfig.AtmosphereTagArray;
            
            if (TagArray.FogTags.Num() == 0)
            {
                return false;
            }
            
            // 计算总权重
            float TotalWeight = 0.0f;
            for (const FAtmosphereFogTag& FogTagConfig : TagArray.FogTags)
            {
                if (FogTagConfig.Weight > 0)
                {
                    TotalWeight += FogTagConfig.Weight;
                }
            }
            
            if (TotalWeight <= 0)
            {
                return false;
            }
            
            // 根据权重随机选择一个tag
            float RandomWeight = PCGUtility::GetDeterministicFloatInRange(Seed,0.0f, TotalWeight);//Math::RandRange(0.0f, TotalWeight);
            float CurrentWeight = 0.0f;
            
            for (const FAtmosphereFogTag& FogTagConfig : TagArray.FogTags)
            {
                if (FogTagConfig.Weight <= 0)
                {
                    continue;
                }
                
                CurrentWeight += FogTagConfig.Weight;
                if (RandomWeight <= CurrentWeight)
                {
                    OutFogTag = FogTagConfig.FogTag;
                    return true;
                }
            }
            return false;
        }

               // 通过单个tag筛选合适的天气蓝图
        TArray<int> FilterFogBlueprintsByTag(UNeonAtmosphereDataAsset AtmosphereDA, const FGameplayTag& RequiredTag)
        {
            TArray<int> ValidIndices;
            
            if (!IsValid(AtmosphereDA) )
            {
                FString Msg = "AtmosphereDA is invalid";
                PrintLog(Msg);
                return ValidIndices;
            }

            if(!RequiredTag.IsValid())
            {
                FString Msg = "RequiredTag is invalid";
                PrintLog(Msg);
                return ValidIndices;
            }
            
            for (int i = 0; i < AtmosphereDA.AtmosphereMasterTable.FogBlueprints.Num(); i++)
            {
                
                FNeonFogTable FogEntry = AtmosphereDA.AtmosphereMasterTable.FogBlueprints[i];
//#if EDITOR
//                FogEntry.BlueprintPtr.EditorOnlyLoadSynchronous();              
//#endif
                System::LoadAsset_Blocking(FogEntry.BlueprintPtr);
                
                // 检查是否启用且路径有效
                if (!FogEntry.bIsEnabled || !FogEntry.BlueprintPtr.IsValid())
                {
                    continue;
                }
                FString Msg = FogEntry.BlueprintPtr.GetAssetName();
                PrintLog(Msg);
                // 检查是否有匹配的tag
                bool HasMatchingTag = false;
                for (const FGameplayTag& FogTag : FogEntry.FogTags)
                {
                    if (FogTag == RequiredTag || FogTag.MatchesTag(RequiredTag))
                    {
                        HasMatchingTag = true;
                        break;
                    }
                }
                
                // 如果没有配置SkyTags，也算匹配（向后兼容）
                if (FogEntry.FogTags.Num() == 0 || HasMatchingTag)
                {
                    ValidIndices.Add(i);
                    FString Msg = "FilterFogBlueprintsByTag add";
                    PrintLog(Msg);
                }
            }
            FString Msg = "FilterFogBlueprintsByTag end";
            PrintLog(Msg);
            return ValidIndices;
        }

        TArray<int> GetAllValidFogBlueprints(UNeonAtmosphereDataAsset AtmosphereDA)
        {
            TArray<int> ValidIndices;
            for (int i = 0; i < AtmosphereDA.AtmosphereMasterTable.FogBlueprints.Num(); i++)
            {
                FNeonFogTable FogEntry = AtmosphereDA.AtmosphereMasterTable.FogBlueprints[i];
                if (FogEntry.bIsEnabled && FogEntry.BlueprintPtr.IsValid())
                {
                    ValidIndices.Add(i); 
                }
            }
            return ValidIndices;
        }

        void SpawnInternal(UWorld InWorld, UPCGLevelGlobalConfig& PCGLevelGlobalConfig,int Seed)
        {
            if (!IsValid(InWorld)) return;

            UClass VolumetricFogClass = GetVolumetricFogClass();
            
            if (!IsValid(VolumetricFogClass))
            {
                // Show error if base class not found (critical configuration issue)
                FString Msg = "Fatal Error: BP_VolumetricFog class not found at configured path"+VolumetricFogClassPath;
                //FMessageDialog::Open(EAppMsgType::Ok, FText::FromString(Msg)); 
                PrintLog(Msg);
                return;
            }

            // Clear existing weather actors first
            ClearExistingFogActors(InWorld,VolumetricFogClass);

            UClass UltraDynamicSkyClass = GetUltraDynamicSkyClass();
            
            if (!IsValid(UltraDynamicSkyClass))
            {
                // Show error if base class not found (critical configuration issue)
                FString Msg = "Fatal Error: BP_UltraDynamicSky class not found at configured path"+UltraDynamicSkyClassPath;
                //FMessageDialog::Open(EAppMsgType::Ok, FText::FromString(Msg)); 
                PrintLog(Msg);
                return;
            }

            // Load and validate data asset
            UNeonAtmosphereDataAsset AtmosphereDA = Cast<UNeonAtmosphereDataAsset>(LoadObject(nullptr, DataAssetPath));
            if (!IsValid(AtmosphereDA))
            {
                //UKismetSystemLibrary::PrintString(nullptr, "Failed to load atmosphere data asset: " + DataAssetPath, true, true, FLinearColor::Red, 10.0f);
                FString Msg = "Failed to load atmosphere data asset: " + DataAssetPath;
                //FMessageDialog::Open(EAppMsgType::Ok, FText::FromString(Msg)); 
                PrintLog(Msg);
                return;
            }

            TArray<int> ValidIndices;

            // 尝试从PCG配置获取一个随机Weather tag（根据权重）
            FGameplayTag SelectedWeatherTag;
            bool bHasTagFromConfig = GetRandomFogTagFromPCGConfig(PCGLevelGlobalConfig, SelectedWeatherTag,Seed);
            
            if (bHasTagFromConfig)
            {
                // 如果有配置tag，根据这个tag筛选蓝图
                ValidIndices = FilterFogBlueprintsByTag(AtmosphereDA, SelectedWeatherTag);
                
                if (ValidIndices.Num() == 0)
                {
                    // 如果没有找到匹配tag的蓝图，回退到所有可用蓝图
                    ValidIndices = GetAllValidFogBlueprints(AtmosphereDA);
                    
                    FString Msg = "No matching Sky Blueprints found for tag . Falling back to random selection."+SelectedWeatherTag.ToString();
                    //FMessageDialog::Open(EAppMsgType::Ok, FText::FromString(Msg));
                    PrintLog(Msg);
                }
                else
                {
                    FString Msg = "Found num:"+ValidIndices.Num()+" matching fog Blueprints for tag " + SelectedWeatherTag.ToString();
                    //FMessageDialog::Open(EAppMsgType::Ok, FText::FromString(Msg));
                    PrintLog(Msg,true);
                }
            }
            else
            {
                // 没有配置tag，使用随机选择
                ValidIndices = GetAllValidFogBlueprints(AtmosphereDA);
                
                FString Msg = "No Weather tags configured in PCG config. Using random selection.";
                //FMessageDialog::Open(EAppMsgType::Ok, FText::FromString(Msg));
                PrintLog(Msg);
            }
           
            if (ValidIndices.IsEmpty())
            {
                FString Msg = "No enabled Fog Blueprints found in data asset";
                //FMessageDialog::Open(EAppMsgType::Ok, FText::FromString(Msg));
                PrintLog(Msg);
                return;
            }

            int RandomIndex = PCGUtility::GetDeterministicIntInRange(Seed,0, ValidIndices.Num() - 1);//Math::RandRange(0,ValidIndices.Num() - 1);
            int SelectedEntryIndex = ValidIndices[RandomIndex];
            FNeonFogTable SelectedEntry = AtmosphereDA.AtmosphereMasterTable.FogBlueprints[SelectedEntryIndex];
            
 #if EDITOR     
            // 加载蓝图并生成实例（保持原有逻辑）
            UObject LoadedObj = SelectedEntry.BlueprintPtr.Get();
            UBlueprint SelectedBP = Cast<UBlueprint>(LoadedObj);
            if (IsValid(SelectedBP.GetClass()))
            {
                TArray<FString> PropertyName;
                TArray<FString> PropertyType;

                NeonProperty::GetBlueprintVariablesFromAsset(SelectedBP,PropertyName,PropertyType);

                if(PropertyName.Num() == PropertyType.Num() && PropertyType.Num()>0)
                {
                    AActor OldUDSSkyActor = GetCurrentFirstUDSSkyActor(InWorld,UltraDynamicSkyClass);
                    if(IsValid(OldUDSSkyActor))
                    {
                        for(int i =0;i<PropertyName.Num();i++)
                        {
                            FName pname(PropertyName[i]);
                            if(PropertyType[i] == "Bool")
                            {
                                bool Value = false;
                                NeonProperty::GetBlueprintAssetBoolProperty(SelectedBP,pname,Value);
                                Print("PropertyName:"+PropertyName[i] + "valaue:" + Value);
                                if(NeonProperty::SetActorBoolProperty(OldUDSSkyActor,pname,Value))
                                {
                                    Print("set PropertyName:"+PropertyName[i] + "valaue:" + Value);
                                }
                                
                            }
                            else if (PropertyType[i] == "Float")
                            {
                                float32 Value = 0.0f;
                                if (NeonProperty::GetBlueprintAssetFloatProperty(SelectedBP, pname, Value))
                                {
                                    Print("PropertyName:" + PropertyName[i] + " value:" +Value);
                                    if(NeonProperty::SetActorFloatProperty(OldUDSSkyActor,pname,Value))
                                    {
                                        Print("set PropertyName:"+PropertyName[i] + "valaue:" + Value);
                                    }
                                }
                            }
                            else if (PropertyType[i] == "LinearColor")
                            {
                                FLinearColor Value = FLinearColor::White;
                                if (NeonProperty::GetBlueprintAssetLinearColorProperty(SelectedBP, pname, Value))
                                {
                                    Print("PropertyName:" + PropertyName[i] + 
                                        " value:(R=" + Value.R +
                                        ", G=" + Value.G +
                                        ", B=" + Value.B +
                                        ", A=" + Value.A + ")");

                                    if(NeonProperty::SetActorLinearColorProperty(OldUDSSkyActor,pname,Value))
                                    {
                                        Print("Set PropertyName:" + PropertyName[i] + 
                                            " value:(R=" + Value.R +
                                            ", G=" + Value.G +
                                            ", B=" + Value.B +
                                            ", A=" + Value.A + ")");
                                    }
                                }
                            }
                            
                        }
                    }
                }
            }
            else
            {
                FString Msg = "faild read fog property: " + SelectedEntry.BlueprintPtr.GetAssetName();
                //FMessageDialog::Open(EAppMsgType::Ok, FText::FromString(Msg));
                PrintLog(Msg);
            }

#endif

        }
    }

    void Spawn(UWorld InWorld)
    {
        //Impl::SpawnInternal(InWorld);
        Impl::PrintAllActorPropertyNames();

        UPCGLevelGlobalConfig GlobalConfigDA = Cast<UPCGLevelGlobalConfig>(LoadObject(nullptr, PCGLevelGlobalConfigSample_DA_Path));
        if (!IsValid(GlobalConfigDA))
        {
            FString Msg = "Failed to load UPCGLevelGlobalConfig data asset: " + PCGLevelGlobalConfigSample_DA_Path;
            //FMessageDialog::Open(EAppMsgType::Ok, FText::FromString(Msg)); 
            Impl::PrintLog(Msg);
            return;
        }

        Spawn(InWorld,GlobalConfigDA,100);
    }

    void Spawn(UWorld InWorld, UPCGLevelGlobalConfig& PCGLevelGlobalConfig,int Seed)
    {
        //Impl::SpawnInternal(InWorld);
        //Impl::PrintAllActorPropertyNames();
        Impl::SpawnInternal(InWorld,PCGLevelGlobalConfig,Seed);
    }
}