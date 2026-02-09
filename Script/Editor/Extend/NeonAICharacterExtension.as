#if EDITOR
#if EDITORONLY_DATA

struct FNeonAIEditorCreateAIConfigAssetParams
{
    FName AIName;

    TArray<TSubclassOf<UNeonAIPrimaryDataAsset>> CharacterDataAssets = UNeonAISettings.GetDefaultObject().EditorCharacterSupportConfigClasses;
}

class UNeonAICharacterExtension : UScriptAssetMenuExtension
{
    default SupportedClasses.Add(UBlueprint);

    UFUNCTION(BlueprintOverride)
    bool SupportsAsset(FAssetData AssetData) const
    {
        UBlueprint BlueprintAsset = Cast<UBlueprint>(AssetData.GetSoftObjectPath().TryLoad());
        if (!IsValid(BlueprintAsset))
        {
            return false;
        }
        UClass GeneratedClass = NeonEditor::GetGeneratedClassFromBlueprint(BlueprintAsset);
        if (!IsValid(GeneratedClass))
        {
            return false;
        }

        return GeneratedClass.IsChildOf(ANeonAICharacter);
    }

    UFUNCTION(CallInEditor, Category = "Monster Extension")
    void CreateAIConfigAsset(FAssetData SelectedAsset, FNeonAIEditorCreateAIConfigAssetParams Params)
    {
        UBlueprint BlueprintAsset = Cast<UBlueprint>(SelectedAsset.GetSoftObjectPath().TryLoad());
        if (!IsValid(BlueprintAsset))
        {
            NeonEditor::DisplayCommonMessageDialog("Selected Asset is not a BlueprintAsset.");
            return;
        }
        UClass GeneratedClass = NeonEditor::GetGeneratedClassFromBlueprint(BlueprintAsset);
        if (!IsValid(GeneratedClass))
        {
            NeonEditor::DisplayCommonMessageDialog("Selected Asset GeneratedClass is null.");
            return;
        }

        ANeonAICharacter AICharacter = Cast<ANeonAICharacter>(GeneratedClass.GetDefaultObject());
        if (!IsValid(AICharacter))
        {
            NeonEditor::DisplayCommonMessageDialog("Selected Asset GeneratedClass is not a ANeonAICharacter.");
            return;
        }

        FString AICharacterName = Params.AIName.IsNone() ? SelectedAsset.AssetName.ToString().Replace("BP_", "") : Params.AIName.ToString();

        // 1. 确定路径
        FString AssetPath = SelectedAsset.GetObjectPathString();
        FString PackagePath = SelectedAsset.PackagePath.ToString();
        FString ConfigsPath = PackagePath + "/Configs";

        // 2. 创建配置总表
        FString MainConfigName = "DA_" + AICharacterName + "_Config";
        FString MainConfigPath = PackagePath;

        UNeonAIConfigAsset MainConfig = Cast<UNeonAIConfigAsset>(LoadOrCreateAsset(UNeonAIConfigAsset, MainConfigName, MainConfigPath));
        if (!IsValid(MainConfig))
        {
            NeonEditor::DisplayCommonMessageDialog("Failed to create MainConfig.");
            Error(f"Failed to create MainConfig: {MainConfigPath}");
            return;
        }

        // 3. 配置总表Character相关基础属性
        MainConfig.CharacterClass = GeneratedClass;
        MainConfig.Config.ConfigOwner = MainConfig;

        // 4. 创建并关联Character子表资产
        bool bMadeChanges = false;
        for (int32 i = 0; i < Params.CharacterDataAssets.Num(); ++i)
        {
            TSubclassOf<UNeonAIPrimaryDataAsset> DataAssetClass = Params.CharacterDataAssets[i];
            if (!IsValid(DataAssetClass))
            {
                continue;
            }
            
            FString AssetBaseName = GetConfigBaseName(DataAssetClass.Get().GetName().ToString());
            if (AssetBaseName.IsEmpty())
            {
                NeonEditor::DisplayCommonMessageDialog(f"Failed to get CharacterDataAssetName for {DataAssetClass.Get().GetName().ToString()}.");
                Error(f"Failed to get CharacterDataAssetName: {DataAssetClass.Get().GetName().ToString()}");
                continue;
            }

            FString SubDataAssetName = "DA_" + AICharacterName + "_" + AssetBaseName;
            FString SubDataAssetPath = ConfigsPath;

            UNeonAIPrimaryDataAsset SubDataAsset = Cast<UNeonAIPrimaryDataAsset>(LoadOrCreateAsset(DataAssetClass, SubDataAssetName, SubDataAssetPath));
            if (!IsValid(SubDataAsset))
            {
                NeonEditor::DisplayCommonMessageDialog(f"Failed to load SubDataAsset: {SubDataAssetPath}");
                Error(f"Failed to load SubDataAsset: {SubDataAssetPath}");
                continue;
            }

            FNeonAIPrimaryDataAssetWrapper SubDataAssetWrapper;
            SubDataAssetWrapper.ConfigDataAsset = SubDataAsset;
            SubDataAssetWrapper.bEnable = true;
            SubDataAssetWrapper.Description = FName(AssetBaseName);
            
            if (MainConfig.Config.ConfigDataAssets.Contains(SubDataAssetWrapper))
            {
                continue;
            }
            MainConfig.Config.ConfigDataAssets.Add(SubDataAssetWrapper);
        }

        // 5. 配置总表Controller相关基础属性
        const FString DefaultControllerClassPath = "/Game/Gameplay/AI/Controllers/BP_BehaviorStateController.BP_BehaviorStateController";
        UBlueprint DefaultControllerClassAsset = Cast<UBlueprint>(EditorAsset::LoadAsset(DefaultControllerClassPath));
        if (IsValid(DefaultControllerClassAsset))
        {
            MainConfig.ControllerClass = NeonEditor::GetGeneratedClassFromBlueprint(DefaultControllerClassAsset);
        }
        else
        {
            NeonEditor::DisplayCommonMessageDialog(f"Failed to load DefaultControllerClass: {DefaultControllerClassPath}");
        }

        MainConfig.ControllerConfig.ConfigOwner = MainConfig;

        // 6. 创建并关联Controller子表资产
        TArray<FString> DefaultControllerConfigPaths;
        DefaultControllerConfigPaths.Add("/Game/Gameplay/AI/Behaviors/Hatred/DA_HatredConfigBase.DA_HatredConfigBase");
        DefaultControllerConfigPaths.Add("/Game/Gameplay/AI/Behaviors/Hatred/DA_PerceptionConfigBase.DA_HatredConfigBase");

        for (int32 i = 0; i < DefaultControllerConfigPaths.Num(); ++i)
        {
            FString ControllerConfigPath = DefaultControllerConfigPaths[i];
            if (ControllerConfigPath.IsEmpty())
            {
                continue;
            }
            UNeonAIPrimaryDataAsset ControllerConfigAsset = Cast<UNeonAIPrimaryDataAsset>(EditorAsset::LoadAsset(ControllerConfigPath));
            if (!IsValid(ControllerConfigAsset))
            {
                NeonEditor::DisplayCommonMessageDialog(f"Failed to load ControllerConfigAsset: {ControllerConfigPath}");
                Error(f"Failed to load ControllerConfigAsset: {ControllerConfigPath}");
                continue;
            }

            FNeonAIPrimaryDataAssetWrapper ControllerConfigAssetWrapper;
            ControllerConfigAssetWrapper.ConfigDataAsset = ControllerConfigAsset;
            ControllerConfigAssetWrapper.bEnable = true;
            ControllerConfigAssetWrapper.Description = FName(GetConfigBaseName(ControllerConfigAsset.GetName().ToString()));

            if (MainConfig.ControllerConfig.ConfigDataAssets.Contains(ControllerConfigAssetWrapper))
            {
                continue;
            }
            MainConfig.ControllerConfig.ConfigDataAssets.Add(ControllerConfigAssetWrapper);
        }

        // 7. 总表与蓝图关联
        AICharacter.LinkAIConfigAsset(MainConfig);

        NeonEditor::DisplayCommonMessageDialog(f"Successfully create AIConfigAsset for {AICharacter.GetName().ToString()}");
    }

    UObject LoadOrCreateAsset(UClass AssetClass, FString AssetName, FString AssetPath)
    {
        if (!IsValid(AssetClass) || AssetPath.IsEmpty())
        {
            return nullptr;
        }

        FString AssetFullPath = AssetPath + "/" + AssetName;
        UObject AssetObject = nullptr;
        if (EditorAsset::DoesAssetExist(AssetFullPath))
        {
            // 如果已存在，加载它以便后续关联
            Log(f"AssetPath already exists: {AssetFullPath}");
            AssetObject = EditorAsset::LoadAsset(AssetFullPath);
        }
        else
        {
            // 如果不存在，创建一个新的资产
            Log(f"AssetPath does not exist, creating new: {AssetPath}");
            AssetObject = AssetTools::CreateAsset(AssetName, AssetPath, AssetClass);
        }

        if (IsValid(AssetObject) && AssetObject.IsA(UBlueprint))
        {
            AssetObject = NeonEditor::GetGeneratedCDOObjectFromBlueprint(Cast<UBlueprint>(AssetObject));
        }

        return AssetObject;
    }

    FString GetConfigBaseName(FString ConfigName)
    {
        return ConfigName.Replace("NeonAI", "").Replace("Config", "").Replace("Asset", "");
    }
}

#endif
#endif