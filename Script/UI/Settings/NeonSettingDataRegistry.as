class UNeonSettingDataRegistry : UObject
{
    UPROPERTY(Transient)
    private TArray<UDataObject_Collection> RegisteredSettingTabCollections;

    private void FindChildListDataRecursively(UDataObject_Base ParentCollection, TArray<UDataObject_Base>& OutDataList) const
    {
        if(ParentCollection == nullptr)
        {
            return;
        }

        TArray<UDataObject_Base> ChildDataList = ParentCollection.GetAllChildListData();

        for(UDataObject_Base ChildData : ChildDataList)
        {
            if(ChildData == nullptr)
            {
                continue;
            }

            OutDataList.Add(ChildData);

            if(ChildData.IsA(UDataObject_Collection.Get()))
            {
                UDataObject_Collection ChildCollection = Cast<UDataObject_Collection>(ChildData);
                FindChildListDataRecursively(ChildCollection, OutDataList);
            }
        }
    }

    TArray<UDataObject_Base> GetListSourceItemsBySelectedTabID(const FName& InSelectedTabID) const
    {
        UDataObject_Base FoundTabCollection = nullptr;
        for (UDataObject_Collection TabCollection : RegisteredSettingTabCollections)
        {
            if(TabCollection == nullptr)
            {
                continue;
            }

            if (TabCollection.GetDataID() == InSelectedTabID)
            {
                FoundTabCollection = TabCollection;
                break;
            }
        }

        TArray<UDataObject_Base> AllChildListItems;
        for(UDataObject_Base ChildListData : FoundTabCollection.GetAllChildListData())
        {
            if(ChildListData == nullptr)
            {
                continue;
            }

            AllChildListItems.Add(ChildListData);

            if(ChildListData.HasAnyChildListData())
            {
                FindChildListDataRecursively(ChildListData, AllChildListItems);
            }
        }
        return AllChildListItems;
    }

    const TArray<UDataObject_Collection>& GetRegisteredSettingMainTabCollections() const { return RegisteredSettingTabCollections;}

    void InitSettingDataRegistry(ULocalPlayer InOwningLocalPlayer)
    {
        InitControlsCollectionTab();
        InitVideoCollectionTab();
        InitAudioCollectionTab();
        InitKeybindsShowcaseCollectionTab();
    }

    private void InitControlsCollectionTab()
    {
        UDataObject_Collection ControlsTabCollection = NewObject(this, UDataObject_Collection);
        ControlsTabCollection.SetDataID(n"ControlsTabCollection");
        ControlsTabCollection.SetDisplayName(NeonL10N::GetCodeText("Setting_ControlsTab_Name"));

        // 鼠标
        {
            UDataObject_Collection MouseCategoryCollection = NewObject(this, UDataObject_Collection);
            MouseCategoryCollection.SetDataID(n"MouseCategoryCollection");
            MouseCategoryCollection.SetDisplayName(NeonL10N::GetCodeText("Setting_MouseCategory_Name"));

            // 鼠标灵敏度
            {
                UDataObject_Scalar MouseSensitivity = NewObject(this, UDataObject_Scalar);
                MouseSensitivity.SetDataID(n"MouseSensitivity");
                MouseSensitivity.SetDisplayName(NeonL10N::GetCodeText("Setting_MouseSensitivity_Name"));
                MouseSensitivity.SetDescription(NeonL10N::GetCodeText("Setting_MouseSensitivity_Description"));
                MouseSensitivity.SetDisplayValueRange(FVector2D(0.1f, 10.f));
                MouseSensitivity.SetOutputValueRange(FVector2D(0.1f, 10.f));
                MouseSensitivity.SetSliderStepSize(0.1f);
                MouseSensitivity.SetDefaultValueFromString(String::Conv_DoubleToString(1.0f));
                MouseSensitivity.SetDataDynamicGetter("GetMouseSensitivity");
                MouseSensitivity.SetDataDynamicSetter("SetMouseSensitivity");

                MouseCategoryCollection.AddChildListData(MouseSensitivity);
            }

            // 鼠标垂直灵敏度
            {
                UDataObject_Scalar MouseVerticalSensitivity = NewObject(this, UDataObject_Scalar);
                MouseVerticalSensitivity.SetDataID(n"MouseVerticalSensitivity");
                MouseVerticalSensitivity.SetDisplayName(NeonL10N::GetCodeText("Setting_MouseVerticalSensitivity_Name"));
                MouseVerticalSensitivity.SetDescription(NeonL10N::GetCodeText("Setting_MouseVerticalSensitivity_Description"));
                MouseVerticalSensitivity.SetDisplayValueRange(FVector2D(0.1f, 10.f));
                MouseVerticalSensitivity.SetOutputValueRange(FVector2D(0.1f, 10.f));
                MouseVerticalSensitivity.SetSliderStepSize(0.1f);
                MouseVerticalSensitivity.SetDefaultValueFromString(String::Conv_DoubleToString(1.0f));
                MouseVerticalSensitivity.SetDataDynamicGetter("GetMouseSensitivityY");
                MouseVerticalSensitivity.SetDataDynamicSetter("SetMouseSensitivityY");

                MouseCategoryCollection.AddChildListData(MouseVerticalSensitivity);
            }

            // 鼠标水平灵敏度
            {
                UDataObject_Scalar MouseHorizontalSensitivity = NewObject(this, UDataObject_Scalar);
                MouseHorizontalSensitivity.SetDataID(n"MouseHorizontalSensitivity");
                MouseHorizontalSensitivity.SetDisplayName(NeonL10N::GetCodeText("Setting_MouseHorizontalSensitivity_Name"));
                MouseHorizontalSensitivity.SetDescription(NeonL10N::GetCodeText("Setting_MouseHorizontalSensitivity_Description"));
                MouseHorizontalSensitivity.SetDisplayValueRange(FVector2D(0.1f, 10.f));
                MouseHorizontalSensitivity.SetOutputValueRange(FVector2D(0.1f, 10.f));
                MouseHorizontalSensitivity.SetSliderStepSize(0.1f);
                MouseHorizontalSensitivity.SetDefaultValueFromString(String::Conv_DoubleToString(1.0f));
                MouseHorizontalSensitivity.SetDataDynamicGetter("GetMouseSensitivityX");
                MouseHorizontalSensitivity.SetDataDynamicSetter("SetMouseSensitivityX");

                MouseCategoryCollection.AddChildListData(MouseHorizontalSensitivity);
            }

            // 垂直反转
            {
                UDataObject_StringBool InvertVerticalAxis = NewObject(this, UDataObject_StringBool);
                InvertVerticalAxis.SetDataID(n"InvertVerticalAxis");
                InvertVerticalAxis.SetDisplayName(NeonL10N::GetCodeText("Setting_InvertVerticalAxisName"));
                InvertVerticalAxis.SetDescription(NeonL10N::GetCodeText("Setting_InvertVerticalAxis_Description"));
                InvertVerticalAxis.SetDataDynamicGetter("GetInvertVerticalAxis");
                InvertVerticalAxis.SetDataDynamicSetter("SetInvertVerticalAxis");
                InvertVerticalAxis.SetDefaultValueFromString(UNeonGameUserSettings.GetDefaultObject().GetInvertVerticalAxis() ? "True" : "False");

                MouseCategoryCollection.AddChildListData(InvertVerticalAxis);
            }

            // 水平反转
            {
                UDataObject_StringBool InvertHorizontalAxis = NewObject(this, UDataObject_StringBool);
                InvertHorizontalAxis.SetDataID(n"InvertHorizontalAxis");
                InvertHorizontalAxis.SetDisplayName(NeonL10N::GetCodeText("Setting_InvertHorizontalAxisName"));
                InvertHorizontalAxis.SetDescription(NeonL10N::GetCodeText("Setting_InvertHorizontalAxis_Description"));
                InvertHorizontalAxis.SetDataDynamicGetter("GetInvertHorizontalAxis");
                InvertHorizontalAxis.SetDataDynamicSetter("SetInvertHorizontalAxis");
                InvertHorizontalAxis.SetDefaultValueFromString(UNeonGameUserSettings.GetDefaultObject().GetInvertHorizontalAxis() ? "True" : "False");

                MouseCategoryCollection.AddChildListData(InvertHorizontalAxis);
            }

            ControlsTabCollection.AddChildListData(MouseCategoryCollection);
        }

        RegisteredSettingTabCollections.Add(ControlsTabCollection);
    }

    private void InitVideoCollectionTab()
    {
        UDataObject_Collection VideoTabCollection = NewObject(this, UDataObject_Collection);
        VideoTabCollection.SetDataID(n"VideoTabCollection");
        VideoTabCollection.SetDisplayName(NeonL10N::GetCodeText("Setting_VideoTab_Name"));

        UDataObject_String CreatedWindowMode = nullptr;

        // Display Category
        {
            UDataObject_Collection DisplayCategoryCollection = NewObject(this, UDataObject_Collection);
            DisplayCategoryCollection.SetDataID(n"DisplayCategoryCollection");
            DisplayCategoryCollection.SetDisplayName(NeonL10N::GetCodeText("Setting_DisplayCategory_Name"));

            VideoTabCollection.AddChildListData(DisplayCategoryCollection);

            FNeonSettingEditConditionHelperStruct PackagedBuildOnlyCondition;
            PackagedBuildOnlyCondition.SetConditionFuncPath("IsPackagedBuild");
            PackagedBuildOnlyCondition.SetDisabledReason(NeonL10N::GetCodeText("Setting_PackagedBuildOnlyCondition"));

            // Window Mode
            {
                UDataObject_String WindowMode = NewObject(this, UDataObject_String);
                WindowMode.SetDataID(n"WindowMode");
                WindowMode.SetDisplayName(NeonL10N::GetCodeText("Setting_WindowMode_Name"));
                WindowMode.SetDescription(NeonL10N::GetCodeText("Setting_WindowMode_Description"));
                WindowMode.AddDynamicOption("Fullscreen", NeonL10N::GetCodeText("Setting_WindowMode_Option_Fullscreen"));
                WindowMode.AddDynamicOption("WindowedFullscreen", NeonL10N::GetCodeText("Setting_WindowMode_Option_WindowedFullscreen"));
                WindowMode.AddDynamicOption("Windowed", NeonL10N::GetCodeText("Setting_WindowMode_Option_Windowed"));
                WindowMode.SetDataDynamicGetter("GetWindowMode");
                WindowMode.SetDataDynamicSetter("SetWindowMode");
                WindowMode.SetShouldApplySettingsImmediately(true);

                // WindowMode.AddEditCondition(PackagedBuildOnlyCondition);

                CreatedWindowMode = WindowMode;

                DisplayCategoryCollection.AddChildListData(WindowMode);
            }

            // Screen Resolution
            {
                UDataObject_StringResolution ScreenResolution = NewObject(this, UDataObject_StringResolution);
                ScreenResolution.SetDataID(n"ScreenResolution");
                ScreenResolution.SetDisplayName(NeonL10N::GetCodeText("Setting_ScreenResolution_Name"));
                ScreenResolution.SetDescription(NeonL10N::GetCodeText("Setting_ScreenResolution_Description"));
                ScreenResolution.InitResolutionValues();
                ScreenResolution.SetDataDynamicGetter("GetScreenResolution");
                ScreenResolution.SetDataDynamicSetter("SetScreenResolution");
                ScreenResolution.SetShouldApplySettingsImmediately(true);
                ScreenResolution.SetNeedsConfirmation(true, 10.0f);


                // DisplayCategoryCollection.AddEditCondition(PackagedBuildOnlyCondition);

                FNeonSettingEditConditionHelperStruct WindowModeEditCondition;
                WindowModeEditCondition.SetConditionFuncPath("DisabledInbIsWindowedFullscreen");
                WindowModeEditCondition.SetDisabledReason(NeonL10N::GetCodeText("Setting_WindowModeEditCondition"));
                WindowModeEditCondition.SetDisabledForcedValue(ScreenResolution.GetMaximumAllowedResolution());

                ScreenResolution.AddEditCondition(WindowModeEditCondition);
                ScreenResolution.AddEditDependencyData(CreatedWindowMode);
                DisplayCategoryCollection.AddChildListData(ScreenResolution);
            }
        }

        // Graphics Category
        {
            UDataObject_Collection GraphicsCategoryCollection = NewObject(this, UDataObject_Collection);
            GraphicsCategoryCollection.SetDataID(n"GraphicsCategoryCollection");
            GraphicsCategoryCollection.SetDisplayName(NeonL10N::GetCodeText("Setting_GraphicsCategory_Name"));

            VideoTabCollection.AddChildListData(GraphicsCategoryCollection);

            // Display Gamma
            {
                UDataObject_Scalar DisplayGamma = NewObject(this, UDataObject_Scalar);
                DisplayGamma.SetDataID(n"DisplayGamma");
                DisplayGamma.SetDisplayName(NeonL10N::GetCodeText("Setting_DisplayGamma_Name"));
                DisplayGamma.SetDescription(NeonL10N::GetCodeText("Setting_DisplayGamma_Description"));
                DisplayGamma.SetDisplayValueRange(FVector2D(0.f, 1.f));
                DisplayGamma.SetOutputValueRange(FVector2D(1.7f, 2.7f));    // UE 默认伽马为 2.2f
                DisplayGamma.SetSliderStepSize(0.01f);
                // DisplayGamma.SetNumberFormattingOptions(ECommonNumericType::);
                // DisplayGamma.SetDisplayNumericType(ECommonNumericType::Percentage);
                DisplayGamma.SetDataDynamicGetter("GetCurrentDisplayGamma");
                DisplayGamma.SetDataDynamicSetter("SetCurrentDisplayGamma");
                DisplayGamma.SetDefaultValueFromString(String::Conv_DoubleToString(2.2f));

                GraphicsCategoryCollection.AddChildListData(DisplayGamma);
            }

            UDataObject_StringInteger CreatedOverallQuality = nullptr;

            // Overall Quality
            {
                UDataObject_StringInteger OverallQuality = NewObject(this, UDataObject_StringInteger);
                OverallQuality.SetDataID(n"OverallQuality");
                OverallQuality.SetDisplayName(NeonL10N::GetCodeText("Setting_OverallQuality_Name"));
                OverallQuality.SetDescription(NeonL10N::GetCodeText("Setting_OverallQuality_Description"));
                OverallQuality.AddIntegerOption(0, NeonL10N::GetCodeText("Setting_Option_Low"));
                OverallQuality.AddIntegerOption(1, NeonL10N::GetCodeText("Setting_Option_Medium"));
                OverallQuality.AddIntegerOption(2, NeonL10N::GetCodeText("Setting_Option_High"));
                OverallQuality.AddIntegerOption(3, NeonL10N::GetCodeText("Setting_Option_Ultra"));
                OverallQuality.AddIntegerOption(4, NeonL10N::GetCodeText("Setting_Option_Cinematic"));
                OverallQuality.SetDataDynamicGetter("GetOverallScalabilityLevel");
                OverallQuality.SetDataDynamicSetter("SetOverallScalabilityLevel");
                OverallQuality.SetShouldApplySettingsImmediately(true);

                GraphicsCategoryCollection.AddChildListData(OverallQuality);

                CreatedOverallQuality = OverallQuality;
            }

            // Resolution Scale
            {
                UDataObject_Scalar ResolutionScale = NewObject(this, UDataObject_Scalar);
                ResolutionScale.SetDataID(n"ResolutionScale");
                ResolutionScale.SetDisplayName(NeonL10N::GetCodeText("Setting_ResolutionScale_Name"));
                ResolutionScale.SetDescription(NeonL10N::GetCodeText("Setting_ResolutionScale_Description"));
                ResolutionScale.SetDisplayValueRange(FVector2D(0.0f, 1.0f));
                ResolutionScale.SetOutputValueRange(FVector2D(0.0f, 1.0f));
                ResolutionScale.SetSliderStepSize(0.1f);
                ResolutionScale.SetDataDynamicGetter("GetResolutionScaleNormalized");
                ResolutionScale.SetDataDynamicSetter("SetResolutionScaleNormalized");

                ResolutionScale.AddEditDependencyData(CreatedOverallQuality);

                GraphicsCategoryCollection.AddChildListData(ResolutionScale);
            }

            // Global Illumination Quality
            {
                UDataObject_StringInteger GlobalIlluminationQuality = NewObject(this, UDataObject_StringInteger);
                GlobalIlluminationQuality.SetDataID(n"GlobalIlluminationQuality");
                GlobalIlluminationQuality.SetDisplayName(NeonL10N::GetCodeText("Setting_GlobalIlluminationQuality_Name"));
                GlobalIlluminationQuality.SetDescription(NeonL10N::GetCodeText("Setting_GlobalIlluminationQuality_Description"));
                GlobalIlluminationQuality.AddIntegerOption(0, NeonL10N::GetCodeText("Setting_Option_Low"));
                GlobalIlluminationQuality.AddIntegerOption(1, NeonL10N::GetCodeText("Setting_Option_Medium"));
                GlobalIlluminationQuality.AddIntegerOption(2, NeonL10N::GetCodeText("Setting_Option_High"));
                GlobalIlluminationQuality.AddIntegerOption(3, NeonL10N::GetCodeText("Setting_Option_Ultra"));
                GlobalIlluminationQuality.AddIntegerOption(4, NeonL10N::GetCodeText("Setting_Option_Cinematic"));
                GlobalIlluminationQuality.SetDataDynamicGetter("GetGlobalIlluminationQuality");
                GlobalIlluminationQuality.SetDataDynamicSetter("SetGlobalIlluminationQuality");
                GlobalIlluminationQuality.SetShouldApplySettingsImmediately(true);

                GlobalIlluminationQuality.AddEditDependencyData(CreatedOverallQuality);

                CreatedOverallQuality.AddEditDependencyData(GlobalIlluminationQuality);

                GraphicsCategoryCollection.AddChildListData(GlobalIlluminationQuality);
            }

            // Shadow Quality
            {
                UDataObject_StringInteger ShadowQuality = NewObject(this, UDataObject_StringInteger);
                ShadowQuality.SetDataID(n"ShadowQuality");
                ShadowQuality.SetDisplayName(NeonL10N::GetCodeText("Setting_ShadowQuality_Name"));
                ShadowQuality.SetDescription(NeonL10N::GetCodeText("Setting_ShadowQuality_Description"));
                ShadowQuality.AddIntegerOption(0, NeonL10N::GetCodeText("Setting_Option_Low"));
                ShadowQuality.AddIntegerOption(1, NeonL10N::GetCodeText("Setting_Option_Medium"));
                ShadowQuality.AddIntegerOption(2, NeonL10N::GetCodeText("Setting_Option_High"));
                ShadowQuality.AddIntegerOption(3, NeonL10N::GetCodeText("Setting_Option_Ultra"));
                ShadowQuality.AddIntegerOption(4, NeonL10N::GetCodeText("Setting_Option_Cinematic"));
                ShadowQuality.SetDataDynamicGetter("GetShadowQuality");
                ShadowQuality.SetDataDynamicSetter("SetShadowQuality");
                ShadowQuality.SetShouldApplySettingsImmediately(true);

                ShadowQuality.AddEditDependencyData(CreatedOverallQuality);

                CreatedOverallQuality.AddEditDependencyData(ShadowQuality);

                GraphicsCategoryCollection.AddChildListData(ShadowQuality);
            }

            // AntiAliasing Quality
            {
                UDataObject_StringInteger AntiAliasingQuality = NewObject(this, UDataObject_StringInteger);
                AntiAliasingQuality.SetDataID(n"AntiAliasingQuality");
                AntiAliasingQuality.SetDisplayName(NeonL10N::GetCodeText("Setting_AntiAliasingQuality_Name"));
                AntiAliasingQuality.SetDescription(NeonL10N::GetCodeText("Setting_AntiAliasingQuality_Description"));
                AntiAliasingQuality.AddIntegerOption(0, NeonL10N::GetCodeText("Setting_Option_Low"));
                AntiAliasingQuality.AddIntegerOption(1, NeonL10N::GetCodeText("Setting_Option_Medium"));
                AntiAliasingQuality.AddIntegerOption(2, NeonL10N::GetCodeText("Setting_Option_High"));
                AntiAliasingQuality.AddIntegerOption(3, NeonL10N::GetCodeText("Setting_Option_Ultra"));
                AntiAliasingQuality.AddIntegerOption(4, NeonL10N::GetCodeText("Setting_Option_Cinematic"));
                AntiAliasingQuality.SetDataDynamicGetter("GetAntiAliasingQuality");
                AntiAliasingQuality.SetDataDynamicSetter("SetAntiAliasingQuality");
                AntiAliasingQuality.SetShouldApplySettingsImmediately(true);

                AntiAliasingQuality.AddEditDependencyData(CreatedOverallQuality);

                CreatedOverallQuality.AddEditDependencyData(AntiAliasingQuality);

                GraphicsCategoryCollection.AddChildListData(AntiAliasingQuality);
            }

            // View Distance Quality
            {
                UDataObject_StringInteger ViewDistanceQuality = NewObject(this, UDataObject_StringInteger);
                ViewDistanceQuality.SetDataID(n"ViewDistanceQuality");
                ViewDistanceQuality.SetDisplayName(NeonL10N::GetCodeText("Setting_ViewDistanceQuality_Name"));
                ViewDistanceQuality.SetDescription(NeonL10N::GetCodeText("Setting_ViewDistanceQuality_Description"));
                ViewDistanceQuality.AddIntegerOption(0, NeonL10N::GetCodeText("Setting_Option_Low"));
                ViewDistanceQuality.AddIntegerOption(1, NeonL10N::GetCodeText("Setting_Option_Medium"));
                ViewDistanceQuality.AddIntegerOption(2, NeonL10N::GetCodeText("Setting_Option_High"));
                ViewDistanceQuality.AddIntegerOption(3, NeonL10N::GetCodeText("Setting_Option_Ultra"));
                ViewDistanceQuality.AddIntegerOption(4, NeonL10N::GetCodeText("Setting_Option_Cinematic"));
                ViewDistanceQuality.SetDataDynamicGetter("GetViewDistanceQuality");
                ViewDistanceQuality.SetDataDynamicSetter("SetViewDistanceQuality");
                ViewDistanceQuality.SetShouldApplySettingsImmediately(true);

                ViewDistanceQuality.AddEditDependencyData(CreatedOverallQuality);

                CreatedOverallQuality.AddEditDependencyData(ViewDistanceQuality);

                GraphicsCategoryCollection.AddChildListData(ViewDistanceQuality);
            }

            // Texture Quality
            {
                UDataObject_StringInteger TextureQuality = NewObject(this, UDataObject_StringInteger);
                TextureQuality.SetDataID(n"TextureQuality");
                TextureQuality.SetDisplayName(NeonL10N::GetCodeText("Setting_TextureQuality_Name"));
                TextureQuality.SetDescription(NeonL10N::GetCodeText("Setting_TextureQuality_Description"));
                TextureQuality.AddIntegerOption(0, NeonL10N::GetCodeText("Setting_Option_Low"));
                TextureQuality.AddIntegerOption(1, NeonL10N::GetCodeText("Setting_Option_Medium"));
                TextureQuality.AddIntegerOption(2, NeonL10N::GetCodeText("Setting_Option_High"));
                TextureQuality.AddIntegerOption(3, NeonL10N::GetCodeText("Setting_Option_Ultra"));
                TextureQuality.AddIntegerOption(4, NeonL10N::GetCodeText("Setting_Option_Cinematic"));
                TextureQuality.SetDataDynamicGetter("GetTextureQuality");
                TextureQuality.SetDataDynamicSetter("SetTextureQuality");
                TextureQuality.SetShouldApplySettingsImmediately(true);

                TextureQuality.AddEditDependencyData(CreatedOverallQuality);

                CreatedOverallQuality.AddEditDependencyData(TextureQuality);

                GraphicsCategoryCollection.AddChildListData(TextureQuality);
            }

            // Visual Effects Quality
            {
                UDataObject_StringInteger VisualEffectsQuality = NewObject(this, UDataObject_StringInteger);
                VisualEffectsQuality.SetDataID(n"VisualEffectsQuality");
                VisualEffectsQuality.SetDisplayName(NeonL10N::GetCodeText("Setting_VisualEffectsQuality_Name"));
                VisualEffectsQuality.SetDescription(NeonL10N::GetCodeText("Setting_VisualEffectsQuality_Description"));
                VisualEffectsQuality.AddIntegerOption(0, NeonL10N::GetCodeText("Setting_Option_Low"));
                VisualEffectsQuality.AddIntegerOption(1, NeonL10N::GetCodeText("Setting_Option_Medium"));
                VisualEffectsQuality.AddIntegerOption(2, NeonL10N::GetCodeText("Setting_Option_High"));
                VisualEffectsQuality.AddIntegerOption(3, NeonL10N::GetCodeText("Setting_Option_Ultra"));
                VisualEffectsQuality.AddIntegerOption(4, NeonL10N::GetCodeText("Setting_Option_Cinematic"));
                VisualEffectsQuality.SetDataDynamicGetter("GetVisualEffectQuality");
                VisualEffectsQuality.SetDataDynamicSetter("SetVisualEffectQuality");
                VisualEffectsQuality.SetShouldApplySettingsImmediately(true);

                VisualEffectsQuality.AddEditDependencyData(CreatedOverallQuality);

                CreatedOverallQuality.AddEditDependencyData(VisualEffectsQuality);

                GraphicsCategoryCollection.AddChildListData(VisualEffectsQuality);
            }

            // Reflection Quality
            {
                UDataObject_StringInteger ReflectionQuality = NewObject(this, UDataObject_StringInteger);
                ReflectionQuality.SetDataID(n"ReflectionQuality");
                ReflectionQuality.SetDisplayName(NeonL10N::GetCodeText("Setting_ReflectionQuality_Name"));
                ReflectionQuality.SetDescription(NeonL10N::GetCodeText("Setting_ReflectionQuality_Description"));
                ReflectionQuality.AddIntegerOption(0, NeonL10N::GetCodeText("Setting_Option_Low"));
                ReflectionQuality.AddIntegerOption(1, NeonL10N::GetCodeText("Setting_Option_Medium"));
                ReflectionQuality.AddIntegerOption(2, NeonL10N::GetCodeText("Setting_Option_High"));
                ReflectionQuality.AddIntegerOption(3, NeonL10N::GetCodeText("Setting_Option_Ultra"));
                ReflectionQuality.AddIntegerOption(4, NeonL10N::GetCodeText("Setting_Option_Cinematic"));
                ReflectionQuality.SetDataDynamicGetter("GetReflectionQuality");
                ReflectionQuality.SetDataDynamicSetter("SetReflectionQuality");
                ReflectionQuality.SetShouldApplySettingsImmediately(true);

                ReflectionQuality.AddEditDependencyData(CreatedOverallQuality);

                CreatedOverallQuality.AddEditDependencyData(ReflectionQuality);

                GraphicsCategoryCollection.AddChildListData(ReflectionQuality);
            }

            // Post Processing Quality
            {
                UDataObject_StringInteger PostProcessingQuality = NewObject(this, UDataObject_StringInteger);
                PostProcessingQuality.SetDataID(n"PostProcessingQuality");
                PostProcessingQuality.SetDisplayName(NeonL10N::GetCodeText("Setting_PostProcessingQuality_Name"));
                PostProcessingQuality.SetDescription(NeonL10N::GetCodeText("Setting_PostProcessingQuality_Description"));
                PostProcessingQuality.AddIntegerOption(0, NeonL10N::GetCodeText("Setting_Option_Low"));
                PostProcessingQuality.AddIntegerOption(1, NeonL10N::GetCodeText("Setting_Option_Medium"));
                PostProcessingQuality.AddIntegerOption(2, NeonL10N::GetCodeText("Setting_Option_High"));
                PostProcessingQuality.AddIntegerOption(3, NeonL10N::GetCodeText("Setting_Option_Ultra"));
                PostProcessingQuality.AddIntegerOption(4, NeonL10N::GetCodeText("Setting_Option_Cinematic"));
                PostProcessingQuality.SetDataDynamicGetter("GetPostProcessingQuality");
                PostProcessingQuality.SetDataDynamicSetter("SetPostProcessingQuality");
                PostProcessingQuality.SetShouldApplySettingsImmediately(true);

                PostProcessingQuality.AddEditDependencyData(CreatedOverallQuality);

                CreatedOverallQuality.AddEditDependencyData(PostProcessingQuality);

                GraphicsCategoryCollection.AddChildListData(PostProcessingQuality);
            }
        }

        // Advanced Graphics Category
        {
            UDataObject_Collection AdvancedGraphicsCategoryCollection = NewObject(this, UDataObject_Collection);
            AdvancedGraphicsCategoryCollection.SetDataID(n"AdvancedGraphicsCategoryCollection");
            AdvancedGraphicsCategoryCollection.SetDisplayName(NeonL10N::GetCodeText("Setting_AdvancedGraphicsCategory_Name"));

            VideoTabCollection.AddChildListData(AdvancedGraphicsCategoryCollection);

            // Vertical Sync
            {
                UDataObject_StringBool VerticalSync = NewObject(this, UDataObject_StringBool);
                VerticalSync.SetDataID(n"VerticalSync");
                VerticalSync.SetDisplayName(NeonL10N::GetCodeText("Setting_VerticalSync_Name"));
                VerticalSync.SetDescription(NeonL10N::GetCodeText("Setting_VerticalSync_Description"));
                VerticalSync.SetDataDynamicGetter("IsVSyncEnabled");
                VerticalSync.SetDataDynamicSetter("SetVSyncEnabled");
                VerticalSync.SetFalseAsDefaultValue();
                VerticalSync.SetShouldApplySettingsImmediately(true);

                FNeonSettingEditConditionHelperStruct FullscreenOnlyCondition;
                FullscreenOnlyCondition.SetConditionFuncPath("IsFullScreenMode");
                FullscreenOnlyCondition.SetDisabledReason(NeonL10N::GetCodeText("Setting_FullscreenOnlyCondition"));

                VerticalSync.AddEditCondition(FullscreenOnlyCondition);

                AdvancedGraphicsCategoryCollection.AddChildListData(VerticalSync);
            }

            // Frame Rate Limit
            {
                UDataObject_String FrameRateLimit = NewObject(this, UDataObject_String);
                FrameRateLimit.SetDataID(n"FrameRateLimit");
                FrameRateLimit.SetDisplayName(NeonL10N::GetCodeText("Setting_FrameRateLimit_Name"));
                FrameRateLimit.SetDescription(NeonL10N::GetCodeText("Setting_FrameRateLimit_Description"));
                FrameRateLimit.AddDynamicOption(String::Conv_DoubleToString(30.f), FText::FromString("30 FPS"));
                FrameRateLimit.AddDynamicOption(String::Conv_DoubleToString(60.f), FText::FromString("60 FPS"));
                FrameRateLimit.AddDynamicOption(String::Conv_DoubleToString(120.f), FText::FromString("120 FPS"));
                FrameRateLimit.AddDynamicOption(String::Conv_DoubleToString(144.f), FText::FromString("144 FPS"));
                FrameRateLimit.AddDynamicOption("0.000000", NeonL10N::GetCodeText("Setting_Option_Unlimited"));   // 这里转换会丢失精度，导致无法匹配，直接用字符串
                FrameRateLimit.SetDefaultValueFromString("0.000000");
                FrameRateLimit.SetDataDynamicGetter("GetFrameRateLimit");
                FrameRateLimit.SetDataDynamicSetter("SetFrameRateLimit");
                FrameRateLimit.SetShouldApplySettingsImmediately(true);

                AdvancedGraphicsCategoryCollection.AddChildListData(FrameRateLimit);
            }
        }

        RegisteredSettingTabCollections.Add(VideoTabCollection);
    }

    private void InitAudioCollectionTab()
    {
        UDataObject_Collection AudioTabCollection = NewObject(this, UDataObject_Collection);
        AudioTabCollection.SetDataID(n"AudioTabCollection");
        AudioTabCollection.SetDisplayName(NeonL10N::GetCodeText("Setting_AudioTab_Name"));

        // Audio Volume Category
        {
            UDataObject_Collection AudioVolumeCategoryCollection = NewObject(this, UDataObject_Collection);
            AudioVolumeCategoryCollection.SetDataID(n"AudioVolumeCategoryCollection");
            AudioVolumeCategoryCollection.SetDisplayName(NeonL10N::GetCodeText("Setting_AudioVolumeCategory_Name"));

            AudioTabCollection.AddChildListData(AudioVolumeCategoryCollection);

            // Audio Output Device
            {
                UDataObject_StringAudioOutput AudioOutputDevice = NewObject(this, UDataObject_StringAudioOutput);
                AudioOutputDevice.SetDataID(n"AudioOutputDevice");
                AudioOutputDevice.SetDisplayName(NeonL10N::GetCodeText("Setting_AudioOutputDevice_Name"));
                AudioOutputDevice.SetDescription(NeonL10N::GetCodeText("Setting_AudioOutputDevice_Description"));
                AudioOutputDevice.SetDataDynamicGetter("GetAudioOutputDeviceId");
                AudioOutputDevice.SetDataDynamicSetter("SetAudioOutputDeviceId");
                AudioOutputDevice.SetShouldApplySettingsImmediately(true);

                AudioVolumeCategoryCollection.AddChildListData(AudioOutputDevice);
            }

            // OverallVolume
            {
                UDataObject_Scalar OverallVolume = NewObject(this, UDataObject_Scalar);
                OverallVolume.SetDataID(n"OverallVolume");
                OverallVolume.SetDisplayName(NeonL10N::GetCodeText("Setting_OverallVolume_Name"));
                OverallVolume.SetDescription(NeonL10N::GetCodeText("Setting_OverallVolume_Description"));

                OverallVolume.SetDisplayValueRange(FVector2D(0.f, 100.f));
                OverallVolume.SetOutputValueRange(FVector2D(0.f, 100.f));
                OverallVolume.SetSliderStepSize(0.01f);
                OverallVolume.SetDefaultValueFromString(String::Conv_DoubleToString(50.0f));
                OverallVolume.SetDataDynamicGetter("GetOverallVolume"); // 接口未实现
                OverallVolume.SetDataDynamicSetter("SetOverallVolume"); // 接口未实现
                OverallVolume.SetShouldApplySettingsImmediately(true);

                AudioVolumeCategoryCollection.AddChildListData(OverallVolume);
            }

            // MusicVolume
            {
                UDataObject_Scalar MusicVolume = NewObject(this, UDataObject_Scalar);
                MusicVolume.SetDataID(n"MusicVolume");
                MusicVolume.SetDisplayName(NeonL10N::GetCodeText("Setting_MusicVolume_Name"));
                MusicVolume.SetDescription(NeonL10N::GetCodeText("Setting_MusicVolume_Description"));

                MusicVolume.SetDisplayValueRange(FVector2D(0.f, 100.f));
                MusicVolume.SetOutputValueRange(FVector2D(0.f, 100.f));
                MusicVolume.SetSliderStepSize(0.01f);
                MusicVolume.SetDefaultValueFromString(String::Conv_DoubleToString(50.0f));
                MusicVolume.SetDataDynamicGetter("GetMusicVolume"); // 接口未实现
                MusicVolume.SetDataDynamicSetter("SetMusicVolume"); // 接口未实现
                MusicVolume.SetShouldApplySettingsImmediately(true);

                AudioVolumeCategoryCollection.AddChildListData(MusicVolume);
            }

            // UIVolume
            {
                UDataObject_Scalar UIVolume = NewObject(this, UDataObject_Scalar);
                UIVolume.SetDataID(n"UIVolume");
                UIVolume.SetDisplayName(NeonL10N::GetCodeText("Setting_UIVolume_Name"));
                UIVolume.SetDescription(NeonL10N::GetCodeText("Setting_UIVolume_Description"));

                UIVolume.SetDisplayValueRange(FVector2D(0.f, 100.f));
                UIVolume.SetOutputValueRange(FVector2D(0.f, 100.f));
                UIVolume.SetSliderStepSize(0.01f);
                UIVolume.SetDefaultValueFromString(String::Conv_DoubleToString(50.0f));
                UIVolume.SetDataDynamicGetter("GetUIVolume"); // 接口未实现
                UIVolume.SetDataDynamicSetter("SetUIVolume"); // 接口未实现
                UIVolume.SetShouldApplySettingsImmediately(true);

                AudioVolumeCategoryCollection.AddChildListData(UIVolume);
            }

            // DialogueVolume
            {
                UDataObject_Scalar DialogueVolume = NewObject(this, UDataObject_Scalar);
                DialogueVolume.SetDataID(n"DialogueVolume");
                DialogueVolume.SetDisplayName(NeonL10N::GetCodeText("Setting_DialogueVolume_Name"));
                DialogueVolume.SetDescription(NeonL10N::GetCodeText("Setting_DialogueVolume_Description"));

                DialogueVolume.SetDisplayValueRange(FVector2D(0.f, 100.f));
                DialogueVolume.SetOutputValueRange(FVector2D(0.f, 100.f));
                DialogueVolume.SetSliderStepSize(0.01f);
                DialogueVolume.SetDefaultValueFromString(String::Conv_DoubleToString(50.0f));
                DialogueVolume.SetDataDynamicGetter("GetDialogueVolume"); // 接口未实现
                DialogueVolume.SetDataDynamicSetter("SetDialogueVolume"); // 接口未实现
                DialogueVolume.SetShouldApplySettingsImmediately(true);

                AudioVolumeCategoryCollection.AddChildListData(DialogueVolume);
            }
        }

        // Voice Category
        {
            UDataObject_Collection VoiceCategoryCollection = NewObject(this, UDataObject_Collection);
            VoiceCategoryCollection.SetDataID(n"VoiceCategoryCollection");
            VoiceCategoryCollection.SetDisplayName(NeonL10N::GetCodeText("Setting_VoiceCategory_Name"));

            AudioTabCollection.AddChildListData(VoiceCategoryCollection);

            // VoiceChannel001
            {
                UDataObject_Scalar VoiceChannel001 = NewObject(this, UDataObject_Scalar);
                VoiceChannel001.SetDataID(n"VoiceChannel001");
                VoiceChannel001.SetDisplayName(NeonL10N::GetCodeText("Setting_VoiceChannel001_Name"));
                VoiceChannel001.SetDescription(NeonL10N::GetCodeText("Setting_VoiceChannel001_Description"));
                VoiceChannel001.SetChannel(FLinearColor(0.352f,0.456f,0.117f,1.0f)); // #a0b460ff
                VoiceChannel001.SetDisplayValueRange(FVector2D(0.f, 100.f));
                VoiceChannel001.SetOutputValueRange(FVector2D(0.f, 100.f));
                VoiceChannel001.SetSliderStepSize(0.01f);
                VoiceChannel001.SetDefaultValueFromString(String::Conv_DoubleToString(50.0f));
                VoiceChannel001.SetDataDynamicGetter("GetVoiceChannel001Volume"); // 接口未实现
                VoiceChannel001.SetDataDynamicSetter("SetVoiceChannel001Volume"); // 接口未实现
                VoiceChannel001.SetShouldApplySettingsImmediately(true);

                VoiceCategoryCollection.AddChildListData(VoiceChannel001);
            }

            // VoiceChannel002
            {
                UDataObject_Scalar VoiceChannel002 = NewObject(this, UDataObject_Scalar);
                VoiceChannel002.SetDataID(n"VoiceChannel002");
                VoiceChannel002.SetDisplayName(NeonL10N::GetCodeText("Setting_VoiceChannel002_Name"));
                VoiceChannel002.SetDescription(NeonL10N::GetCodeText("Setting_VoiceChannel002_Description"));
                VoiceChannel002.SetChannel(FLinearColor(0.138f, 0.565f, 1.0f, 1.0f)); // #68c6ffff
                VoiceChannel002.SetDisplayValueRange(FVector2D(0.f, 100.f));
                VoiceChannel002.SetOutputValueRange(FVector2D(0.f, 100.f));
                VoiceChannel002.SetSliderStepSize(0.01f);
                VoiceChannel002.SetDefaultValueFromString(String::Conv_DoubleToString(50.0f));
                VoiceChannel002.SetDataDynamicGetter("GetVoiceChannel002Volume"); // 接口未实现
                VoiceChannel002.SetDataDynamicSetter("SetVoiceChannel002Volume"); // 接口未实现
                VoiceChannel002.SetShouldApplySettingsImmediately(true);

                VoiceCategoryCollection.AddChildListData(VoiceChannel002);
            }

            // VoiceChannel003
            {
                UDataObject_Scalar VoiceChannel003 = NewObject(this, UDataObject_Scalar);
                VoiceChannel003.SetDataID(n"VoiceChannel003");
                VoiceChannel003.SetDisplayName(NeonL10N::GetCodeText("Setting_VoiceChannel003_Name"));
                VoiceChannel003.SetDescription(NeonL10N::GetCodeText("Setting_VoiceChannel003_Description"));
                VoiceChannel003.SetChannel(FLinearColor(0.371f, 0.216f, 0.708f, 1.0f)); // #a480dbff
                VoiceChannel003.SetDisplayValueRange(FVector2D(0.f, 100.f));
                VoiceChannel003.SetOutputValueRange(FVector2D(0.f, 100.f));
                VoiceChannel003.SetSliderStepSize(0.01f);
                VoiceChannel003.SetDefaultValueFromString(String::Conv_DoubleToString(50.0f));
                VoiceChannel003.SetDataDynamicGetter("GetVoiceChannel003Volume"); // 接口未实现
                VoiceChannel003.SetDataDynamicSetter("SetVoiceChannel003Volume"); // 接口未实现
                VoiceChannel003.SetShouldApplySettingsImmediately(true);

                VoiceCategoryCollection.AddChildListData(VoiceChannel003);
            }
        }

        RegisteredSettingTabCollections.Add(AudioTabCollection);
    }

    private void InitKeybindsShowcaseCollectionTab()
    {
        UDataObject_Collection KeybindsShowcaseTabCollection = NewObject(this, UDataObject_Collection);
        KeybindsShowcaseTabCollection.SetDataID(n"KeybindsShowcaseTabCollection");
        KeybindsShowcaseTabCollection.SetDisplayName(NeonL10N::GetCodeText("Setting_KeybindsShowcaseTab_Name"));

        RegisteredSettingTabCollections.Add(KeybindsShowcaseTabCollection);
    }
}