// /Tools/SpawnSkyTool.as
namespace SpawnSkyTool
{
    // Configuration paths (centralized for easy maintenance)
    const FString DataAssetPath = "/NeonBaseGame/PCG/Atmosphere/DA_Atmosphere";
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
        void ClearExistingSkyActors(UWorld InWorld,UClass TargetClass)
        {
            if (!IsValid(InWorld))
            {
                return;
            }
                
//#if EDITOR
            TArray<AActor> FoundActors;
            Gameplay::GetAllActorsOfClass(TargetClass, FoundActors);
            
            for (AActor Actor : FoundActors)
            {
                if(IsValid(Actor))
                    Actor.DestroyActor();
            }
//#endif
                
        }
/*
        bool ValidateSkyBlueprints(UNeonAtmosphereDataAsset AtmosphereDA,UClass TargetClass)
        {

#if EDITOR
            for (int i = 0; i < AtmosphereDA.AtmosphereMasterTable.SkyBlueprints.Num(); i++)
            {
                FNeonSkyTable SkyEntry = AtmosphereDA.AtmosphereMasterTable.SkyBlueprints[i];
                if (!SkyEntry.bIsEnabled) continue;

                if (!SkyEntry.BlueprintPtr.IsValid())
                {
                    //UKismetSystemLibrary::PrintString(nullptr, "Invalid Sky Blueprint at index " + (i+1) + ": Empty or invalid path", true, true, FLinearColor::Red, 10.0f);
                    FString Msg = "Invalid Sky Blueprint at index " + (i+1) + ": Empty or invalid path";
                    FMessageDialog::Open(EAppMsgType::Ok, FText::FromString(Msg)); 
                    return false;
                }

                UBlueprint SkyBP = SkyEntry.BlueprintPtr.EditorOnlyLoadSynchronous();
                if (!IsValid(SkyBP) || !IsValid(SkyBP.GetGeneratedClass()))
                {
                    //UKismetSystemLibrary::PrintString(nullptr, "Failed to load Sky Blueprint at index " + (i+1) + ": " + SkyEntry.VariantName.ToString(), true, true, FLinearColor::Red, 10.0f);
                    FString Msg = "Failed to load Sky Blueprint at index " + (i+1) + ": " + SkyEntry.VariantName.ToString();
                    FMessageDialog::Open(EAppMsgType::Ok, FText::FromString(Msg)); 
                    return false;
                }

                if (!SkyBP.GetGeneratedClass().IsChildOf(TargetClass))
                {
                    //UKismetSystemLibrary::PrintString(nullptr, "Invalid Blueprint Type at index " + (i+1) + " (" + SkyEntry.VariantName.ToString() + "): Not an Ultra_Dynamic_Sky subclass", true, true, FLinearColor::Red, 10.0f);
                    FString Msg = "Invalid Blueprint Type at index " + (i+1) + " (" + SkyEntry.VariantName.ToString() + "): Not an Ultra_Dynamic_Sky subclass";
                    FMessageDialog::Open(EAppMsgType::Ok, FText::FromString(Msg)); 
                    return false;
                }
            }
#endif
            return false;
        }
*/

        bool ValidateSkyBlueprints(UNeonAtmosphereDataAsset AtmosphereDA, UClass TargetClass)
        {
            if (!IsValid(AtmosphereDA) || !IsValid(TargetClass)) return false;
#if EDITOR
            FString TargetParentName = TargetClass.GetFullName();

            for (int i = 0; i < AtmosphereDA.AtmosphereMasterTable.SkyBlueprints.Num(); i++)
            {
                FNeonSkyTable SkyEntry = AtmosphereDA.AtmosphereMasterTable.SkyBlueprints[i];
                //if (!SkyEntry.bIsEnabled) continue;
                UBlueprint loadedBP = SkyEntry.BlueprintPtr.EditorOnlyLoadSynchronous();
                Print("Loaded:"+loadedBP.GetFullName());
                // 1. Load only the blueprint's class metadata (without loading resource content)
                UObject SoftObj = SkyEntry.BlueprintPtr.Get();
                if (!IsValid(SoftObj))
                {
                    FString Msg = "Invalid Sky Blueprint at index " + (i+1) + ": Empty or invalid path";
                    //FMessageDialog::Open(EAppMsgType::Ok, FText::FromString(Msg)); 
                    PrintLog(Msg);
                    return false;
                }

                //  2. Get the blueprint's generated class (key: load only UClass metadata)
                UBlueprint SkyBP = Cast<UBlueprint>(SoftObj);
                UClass GeneratedClass = SkyBP.GetGeneratedClass();
                if (!IsValid(GeneratedClass))
                {
                    FString Msg = "Invalid Sky Blueprint at index " + (i+1) + ": get sky resource error";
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
                    FString Msg = "Invalid Sky Blueprint at index " + (i+1) + ": not uds sky resource";
                    //FMessageDialog::Open(EAppMsgType::Ok, FText::FromString(Msg)); 
                    PrintLog(Msg);
                    return false;
                }
            }
            
#endif
            return true;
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

        void SpawnInternal(UWorld InWorld)
        {
            if (!IsValid(InWorld)) return;

            UClass TargetClass = GetUltraDynamicSkyClass();
            
            if (!IsValid(TargetClass))
            {
                // Show error if base class not found (critical configuration issue)
                FString Msg = "Fatal Error: Ultra_Dynamic_Sky class not found at configured path"+UltraDynamicSkyClassPath;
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
            if (!ValidateSkyBlueprints(AtmosphereDA,TargetClass))
                return;

            // Clear existing sky actors first
            ClearExistingSkyActors(InWorld,TargetClass);

            TArray<int> ValidIndices;
            for (int i = 0; i < AtmosphereDA.AtmosphereMasterTable.SkyBlueprints.Num(); i++)
            {
                FNeonSkyTable SkyEntry = AtmosphereDA.AtmosphereMasterTable.SkyBlueprints[i];
                if (SkyEntry.bIsEnabled && SkyEntry.BlueprintPtr.IsValid())
                {
                    ValidIndices.Add(i); 
                }
            }

            if (ValidIndices.IsEmpty())
            {
                FString Msg = "No enabled Sky Blueprints found in data asset";
                //FMessageDialog::Open(EAppMsgType::Ok, FText::FromString(Msg));
                PrintLog(Msg);
                return;
            }

            int RandomIndex = Math::RandRange(0,ValidIndices.Num() - 1);
            int SelectedEntryIndex = ValidIndices[RandomIndex];
            FNeonSkyTable SelectedEntry = AtmosphereDA.AtmosphereMasterTable.SkyBlueprints[SelectedEntryIndex];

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
        // 从PCG配置中根据权重随机获取一个sky tag
    
        bool GetRandomSkyTagFromPCGConfig(UPCGLevelGlobalConfig& PCGLevelGlobalConfig, FGameplayTag& OutSkyTag,int Seed)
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
            for (const FAtmosphereSkyTag& SkyTagConfig : TagArray.SkyTags)
            {
                if (SkyTagConfig.Weight > 0)
                {
                    TotalWeight += SkyTagConfig.Weight;
                }
            }
            
            if (TotalWeight <= 0)
            {
                return false;
            }
            
            // 根据权重随机选择一个tag

            float RandomWeight = PCGUtility::GetDeterministicFloatInRange(Seed,0.0f, TotalWeight);//Math::RandRange(0.0f, TotalWeight);
            float CurrentWeight = 0.0f;
            
            for (const FAtmosphereSkyTag& SkyTagConfig : TagArray.SkyTags)
            {
                if (SkyTagConfig.Weight <= 0)
                {
                    continue;
                }
                
                CurrentWeight += SkyTagConfig.Weight;
                if (RandomWeight <= CurrentWeight)
                {
                    OutSkyTag = SkyTagConfig.SkyTag;
                    return true;
                }
            }
            return false;
        }

        // 通过单个tag筛选合适的天空蓝图
        TArray<int> FilterSkyBlueprintsByTag(UNeonAtmosphereDataAsset AtmosphereDA, const FGameplayTag& RequiredTag)
        {
            TArray<int> ValidIndices;
            
            if (!IsValid(AtmosphereDA) || !RequiredTag.IsValid())
            {
                return ValidIndices;
            }
            
            for (int i = 0; i < AtmosphereDA.AtmosphereMasterTable.SkyBlueprints.Num(); i++)
            {
                FNeonSkyTable SkyEntry = AtmosphereDA.AtmosphereMasterTable.SkyBlueprints[i];
                
                System::LoadAsset_Blocking(SkyEntry.BlueprintPtr);
                // 检查是否启用且路径有效
                if (!SkyEntry.bIsEnabled || !SkyEntry.BlueprintPtr.IsValid())
                {
                    continue;
                }
                
                // 检查是否有匹配的tag
                bool HasMatchingTag = false;
                for (const FGameplayTag& SkyTag : SkyEntry.SkyTags)
                {
                    if (SkyTag == RequiredTag || SkyTag.MatchesTag(RequiredTag))
                    {
                        HasMatchingTag = true;
                        break;
                    }
                }
                
                // 如果没有配置SkyTags，也算匹配（向后兼容）
                if (SkyEntry.SkyTags.Num() == 0 || HasMatchingTag)
                {
                    ValidIndices.Add(i);
                }
            }
            
            return ValidIndices;
        }

        TArray<int> GetAllValidSkyBlueprints(UNeonAtmosphereDataAsset AtmosphereDA)
        {
            TArray<int> ValidIndices;
            for (int i = 0; i < AtmosphereDA.AtmosphereMasterTable.SkyBlueprints.Num(); i++)
            {
                FNeonSkyTable SkyEntry = AtmosphereDA.AtmosphereMasterTable.SkyBlueprints[i];
                if (SkyEntry.bIsEnabled && SkyEntry.BlueprintPtr.IsValid())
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

            UClass TargetClass = GetUltraDynamicSkyClass();
            
            if (!IsValid(TargetClass))
            {
                FString Msg = "Fatal Error: Ultra_Dynamic_Sky class not found at configured path" + UltraDynamicSkyClassPath;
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
            if (!ValidateSkyBlueprints(AtmosphereDA, TargetClass))
                return;

            // Clear existing sky actors first
            ClearExistingSkyActors(InWorld, TargetClass);

            TArray<int> ValidIndices;
            
            // 尝试从PCG配置获取一个随机sky tag（根据权重）
            FGameplayTag SelectedSkyTag;
            bool bHasTagFromConfig = GetRandomSkyTagFromPCGConfig(PCGLevelGlobalConfig, SelectedSkyTag,Seed);
            
            if (bHasTagFromConfig)
            {
                // 如果有配置tag，根据这个tag筛选蓝图
                ValidIndices = FilterSkyBlueprintsByTag(AtmosphereDA, SelectedSkyTag);
                
                if (ValidIndices.Num() == 0)
                {
                    // 如果没有找到匹配tag的蓝图，回退到所有可用蓝图
                    ValidIndices = GetAllValidSkyBlueprints(AtmosphereDA);
                    
                    FString Msg = "No matching Sky Blueprints found for tag . Falling back to random selection."+SelectedSkyTag.ToString();
                    //FMessageDialog::Open(EAppMsgType::Ok, FText::FromString(Msg));
                    PrintLog(Msg);
                }
                else
                {
                    FString Msg = "Found num:"+ValidIndices.Num()+" matching Sky Blueprints for tag " + SelectedSkyTag.ToString();
                    //FMessageDialog::Open(EAppMsgType::Ok, FText::FromString(Msg));
                    PrintLog(Msg,true);
                }
            }
            else
            {
                // 没有配置tag，使用随机选择
                ValidIndices = GetAllValidSkyBlueprints(AtmosphereDA);
                
                FString Msg = "No sky tags configured in PCG config. Using random selection.";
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
            FNeonSkyTable SelectedEntry = AtmosphereDA.AtmosphereMasterTable.SkyBlueprints[SelectedEntryIndex];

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
        Impl::SpawnInternal(InWorld,PCGLevelGlobalConfig, Seed);
    }

    

}