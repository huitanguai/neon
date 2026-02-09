// /Tools/SpawnWeatherTool.as
namespace SpawnWeatherTool
{
    // Configuration paths (centralized for easy maintenance)
    const FString DataAssetPath = "/NeonBaseGame/PCG/Atmosphere/DA_Atmosphere";
    const FString UltraDynamicWeatherClassPath = "Blueprint'/UltraDynamicSky/Blueprints/Ultra_Dynamic_Weather.Ultra_Dynamic_Weather_C'";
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

        void ClearExistingWeatherActors(UWorld InWorld,UClass TargetClass)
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


        bool ValidateWeatherBlueprints(UNeonAtmosphereDataAsset AtmosphereDA, UClass TargetClass)
        {
            if (!IsValid(AtmosphereDA) || !IsValid(TargetClass)) return false;
#if EDITOR
            FString TargetParentName = TargetClass.GetFullName();

            for (int i = 0; i < AtmosphereDA.AtmosphereMasterTable.WeatherBlueprints.Num(); i++)
            {
                FNeonWeatherTable Entry = AtmosphereDA.AtmosphereMasterTable.WeatherBlueprints[i];

                UBlueprint loadedBP = Entry.BlueprintPtr.EditorOnlyLoadSynchronous();
                Print("Loaded:"+loadedBP.GetFullName());
                // 1. Load only the blueprint's class metadata (without loading resource content)
                UObject SoftObj = Entry.BlueprintPtr.Get();
                if (!IsValid(SoftObj))
                {
                    FString Msg = "Invalid Weather Blueprint at index " + (i+1) + ": Empty or invalid path";
                    //FMessageDialog::Open(EAppMsgType::Ok, FText::FromString(Msg)); 
                    PrintLog(Msg);
                    return false;
                }

                //  2. Get the blueprint's generated class (key: load only UClass metadata)
                UBlueprint WeatherBP = Cast<UBlueprint>(SoftObj);
                UClass GeneratedClass = WeatherBP.GetGeneratedClass();
                if (!IsValid(GeneratedClass))
                {
                    FString Msg = "Invalid Weather Blueprint at index " + (i+1) + ": get Weather resource error";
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
                    if (CurrentClass.GetFullName() == TargetParentName)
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
                    FString Msg = "Invalid Weather Blueprint at index " + (i+1) + ": not uds Weather resource";
                    //FMessageDialog::Open(EAppMsgType::Ok, FText::FromString(Msg)); 
                    PrintLog(Msg);
                    return false;
                }
            }
            
#endif
            return true;
        }

        UClass GetUltraDynamicWeatherClass()
        {
            // 1. 创建软类路径（解析蓝图路径字符串）
            UClass TargetClass = FSoftClassPath(UltraDynamicWeatherClassPath).TryLoadClass();
            if (!IsValid(TargetClass))
            {
                return nullptr;
            }
            return TargetClass;
        }

        void SpawnInternal(UWorld InWorld)
        {
            if (!IsValid(InWorld)) return;

            UClass TargetClass = GetUltraDynamicWeatherClass();
            
            if (!IsValid(TargetClass))
            {
                // Show error if base class not found (critical configuration issue)
                FString Msg = "Fatal Error: Ultra_Dynamic_Weather class not found at configured path"+UltraDynamicWeatherClassPath;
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
            if (!ValidateWeatherBlueprints(AtmosphereDA,TargetClass))
                return;

            // Clear existing weather actors first
            ClearExistingWeatherActors(InWorld,TargetClass);

            TArray<int> ValidIndices;
            for (int i = 0; i < AtmosphereDA.AtmosphereMasterTable.WeatherBlueprints.Num(); i++)
            {
                FNeonWeatherTable WeatherEntry = AtmosphereDA.AtmosphereMasterTable.WeatherBlueprints[i];
                if (WeatherEntry.bIsEnabled && WeatherEntry.BlueprintPtr.IsValid())
                {
                    ValidIndices.Add(i); 
                }
            }

            if (ValidIndices.IsEmpty())
            {
                FString Msg = "No enabled Weather Blueprints found in data asset";
                //FMessageDialog::Open(EAppMsgType::Ok, FText::FromString(Msg));
                PrintLog(Msg);
                return;
            }

            int RandomIndex = Math::RandRange(0,ValidIndices.Num() - 1);
            int SelectedEntryIndex = ValidIndices[RandomIndex];
            FNeonWeatherTable SelectedEntry = AtmosphereDA.AtmosphereMasterTable.WeatherBlueprints[SelectedEntryIndex];

 #if EDITOR     
            // 加载蓝图并生成实例（保持原有逻辑）
            UObject LoadedObj = SelectedEntry.BlueprintPtr.Get();
            UBlueprint SelectedBP = Cast<UBlueprint>(LoadedObj);
            if (IsValid(SelectedBP.GetClass()))
            {
                FVector	Location = FVector(0.0f, 0.0f,0.0f);
			    FRotator Rotator = FRotator(0.0f, 0.0f,0.0f);
               
			    //AActor SpawnedActor = SpawnActor(SelectedBP.GetGeneratedClass(), Location);

                AActor SpawnedActor = SpawnActor(SelectedBP.GetGeneratedClass(), Location);
                

                if (!IsValid(SpawnedActor))
                {
                    FString Msg = "Successfully spawned: " + SpawnedActor.GetName();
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

        //---------------------------------------------------------------------------------------------------------------------
        // 从PCG配置中根据权重随机获取一个weather tag
    
        bool GetRandomWeatherTagFromPCGConfig(UPCGLevelGlobalConfig& PCGLevelGlobalConfig, FGameplayTag& OutWeatherTag,int Seed)
        {
            if (!IsValid(PCGLevelGlobalConfig))
            {
                return false;
            }
            
            // 假设UPCGLevelGlobalConfig有一个FAtmosphereTagArray类型的成员变量
            FAtmosphereTagArray TagArray = PCGLevelGlobalConfig.AtmosphereTagArray;
            
            if (TagArray.SkyTags.Num() == 0)
            {
                return false;
            }
            
            // 计算总权重
            float TotalWeight = 0.0f;
            for (const FAtmosphereWeatherTag& WeatherTagConfig : TagArray.WeatherTags)
            {
                if (WeatherTagConfig.Weight > 0)
                {
                    TotalWeight += WeatherTagConfig.Weight;
                }
            }
            
            if (TotalWeight <= 0)
            {
                return false;
            }
            
            // 根据权重随机选择一个tag
            float RandomWeight = PCGUtility::GetDeterministicFloatInRange(Seed,0.0f, TotalWeight);//Math::RandRange(0.0f, TotalWeight);
            float CurrentWeight = 0.0f;
            
            for (const FAtmosphereWeatherTag& WeatherTagConfig : TagArray.WeatherTags)
            {
                if (WeatherTagConfig.Weight <= 0)
                {
                    continue;
                }
                
                CurrentWeight += WeatherTagConfig.Weight;
                if (RandomWeight <= CurrentWeight)
                {
                    OutWeatherTag = WeatherTagConfig.WeatherTag;
                    return true;
                }
            }
            return false;
        }

        // 通过单个tag筛选合适的天气蓝图
        TArray<int> FilterWeatherBlueprintsByTag(UNeonAtmosphereDataAsset AtmosphereDA, const FGameplayTag& RequiredTag)
        {
            TArray<int> ValidIndices;
            
            if (!IsValid(AtmosphereDA) || !RequiredTag.IsValid())
            {
                return ValidIndices;
            }
            
            for (int i = 0; i < AtmosphereDA.AtmosphereMasterTable.WeatherBlueprints.Num(); i++)
            {
                FNeonWeatherTable WeatherEntry = AtmosphereDA.AtmosphereMasterTable.WeatherBlueprints[i];
                
                System::LoadAsset_Blocking(WeatherEntry.BlueprintPtr);
                // 检查是否启用且路径有效
                if (!WeatherEntry.bIsEnabled || !WeatherEntry.BlueprintPtr.IsValid())
                {
                    continue;
                }
                
                // 检查是否有匹配的tag
                bool HasMatchingTag = false;
                for (const FGameplayTag& WeatherTag : WeatherEntry.WeatherTags)
                {
                    if (WeatherTag == RequiredTag || WeatherTag.MatchesTag(RequiredTag))
                    {
                        HasMatchingTag = true;
                        break;
                    }
                }
                
                // 如果没有配置SkyTags，也算匹配（向后兼容）
                if (WeatherEntry.WeatherTags.Num() == 0 || HasMatchingTag)
                {
                    ValidIndices.Add(i);
                }
            }
            
            return ValidIndices;
        }

        TArray<int> GetAllValidSkyBlueprints(UNeonAtmosphereDataAsset AtmosphereDA)
        {
            TArray<int> ValidIndices;
            for (int i = 0; i < AtmosphereDA.AtmosphereMasterTable.WeatherBlueprints.Num(); i++)
            {
                FNeonWeatherTable WeatherEntry = AtmosphereDA.AtmosphereMasterTable.WeatherBlueprints[i];
                if (WeatherEntry.bIsEnabled && WeatherEntry.BlueprintPtr.IsValid())
                {
                    ValidIndices.Add(i); 
                }
            }
            return ValidIndices;
        }

        // 新的SpawnInternal2函数
        void SpawnInternal(UWorld InWorld, UPCGLevelGlobalConfig& PCGLevelGlobalConfig,int Seed)
        {
            if (!IsValid(InWorld)) return;

            UClass TargetClass = GetUltraDynamicWeatherClass();
            
            if (!IsValid(TargetClass))
            {
                FString Msg = "Fatal Error: Ultra_Dynamic_Weather class not found at configured path" + UltraDynamicWeatherClassPath;
                //FMessageDialog::Open(EAppMsgType::Ok, FText::FromString(Msg)); 
                PrintLog(Msg);
                return;
            }

            // Load and validate data asset
            //UNeonAtmosphereDataAsset AtmosphereDA = Cast<UNeonAtmosphereDataAsset>(LoadObject(nullptr, DataAssetPath));
            UNeonAtmosphereDataAsset AtmosphereDA = PCGLevelGlobalConfig.AtmosphereDataAsset;
            if (!IsValid(AtmosphereDA))
            {
                FString Msg = "Failed to load atmosphere data asset: " + DataAssetPath;
                //FMessageDialog::Open(EAppMsgType::Ok, FText::FromString(Msg)); 
                PrintLog(Msg);
                return;
            }

            // Validate blueprint configurations
            if (!ValidateWeatherBlueprints(AtmosphereDA, TargetClass))
                return;

            // Clear existing Weather actors first
            ClearExistingWeatherActors(InWorld, TargetClass);

            TArray<int> ValidIndices;
            
            // 尝试从PCG配置获取一个随机Weather tag（根据权重）
            FGameplayTag SelectedWeatherTag;
            bool bHasTagFromConfig = GetRandomWeatherTagFromPCGConfig(PCGLevelGlobalConfig, SelectedWeatherTag,Seed);
            
            if (bHasTagFromConfig)
            {
                // 如果有配置tag，根据这个tag筛选蓝图
                ValidIndices = FilterWeatherBlueprintsByTag(AtmosphereDA, SelectedWeatherTag);
                
                if (ValidIndices.Num() == 0)
                {
                    // 如果没有找到匹配tag的蓝图，回退到所有可用蓝图
                    ValidIndices = GetAllValidSkyBlueprints(AtmosphereDA);
                    
                    FString Msg = "No matching Sky Blueprints found for tag . Falling back to random selection."+SelectedWeatherTag.ToString();
                    //FMessageDialog::Open(EAppMsgType::Ok, FText::FromString(Msg));
                    PrintLog(Msg);
                }
                else
                {
                    FString Msg = "Found num:"+ValidIndices.Num()+" matching Weather Blueprints for tag " + SelectedWeatherTag.ToString();
                    //FMessageDialog::Open(EAppMsgType::Ok, FText::FromString(Msg));
                    PrintLog(Msg,true);
                }
            }
            else
            {
                // 没有配置tag，使用随机选择
                ValidIndices = GetAllValidSkyBlueprints(AtmosphereDA);
                
                FString Msg = "No Weather tags configured in PCG config. Using random selection.";
                //FMessageDialog::Open(EAppMsgType::Ok, FText::FromString(Msg));
                PrintLog(Msg);
            }

            if (ValidIndices.IsEmpty())
            {
                FString Msg = "No enabled Sky Blueprints found in data asset";
                //FMessageDialog::Open(EAppMsgType::Ok, FText::FromString(Msg));
                PrintLog(Msg);
                return;
            }

            // 随机选择一个蓝图
            int RandomIndex = PCGUtility::GetDeterministicIntInRange(Seed,0, ValidIndices.Num() - 1);//Math::RandRange(0, ValidIndices.Num() - 1);
            int SelectedEntryIndex = ValidIndices[RandomIndex];
            FNeonWeatherTable SelectedEntry = AtmosphereDA.AtmosphereMasterTable.WeatherBlueprints[SelectedEntryIndex];

 #if EDITOR     
            // 加载蓝图并生成实例（保持原有逻辑）
            UObject LoadedObj = SelectedEntry.BlueprintPtr.Get();
            UBlueprint SelectedBP = Cast<UBlueprint>(LoadedObj);
            if (IsValid(SelectedBP.GetClass()))
            {
                FVector	Location = FVector(0.0f, 0.0f,0.0f);
			    FRotator Rotator = FRotator(0.0f, 0.0f,0.0f);
               
			    //AActor SpawnedActor = SpawnActor(SelectedBP.GetGeneratedClass(), Location);

                AActor SpawnedActor = SpawnActor(SelectedBP.GetGeneratedClass(), Location);
                

                if (!IsValid(SpawnedActor))
                {
                    FString Msg = "Successfully spawned: " + SpawnedActor.GetName();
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

    }

    void Spawn(UWorld InWorld)
    {
        //Impl::SpawnInternal(InWorld);

        //just for test
        //Load and validate data asset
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
        Impl::SpawnInternal(InWorld,PCGLevelGlobalConfig,Seed);
    }
}