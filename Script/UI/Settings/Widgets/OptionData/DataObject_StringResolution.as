class UDataObject_StringResolution : UDataObject_String
{
    private FString MaximumAllowedResolution;

    private FString ResToValueString(const FIntPoint& InResolution) const
    {
        //Resolution Value from Dynamic Getter: (X=1920,Y=1080)
	    return f"(X={InResolution.X},Y={InResolution.Y})";
    }

    private FText ResToDisplayText(const FIntPoint& InResolution) const
    {
        const FString DisplayString = f"{InResolution.X} x {InResolution.Y}";
	    return FText::FromString(DisplayString);
    }

    UFUNCTION(BlueprintOverride)
    void OnDataObjectInitialized()
    {        
        Super::OnDataObjectInitialized();

        if (!TrySetDisplayTextFromStringValue(CurrentStringValue))
        {
            CurrentDisplayText = ResToDisplayText(Neon::GetGameUserSettings().GetScreenResolution());
        }
    }

    void InitResolutionValues()
    {
        TArray<FIntPoint> AvaialbleResolutions;

        System::GetSupportedFullscreenResolutions(AvaialbleResolutions);

        // 手动排序（冒泡排序）
        for (int i = 0; i < AvaialbleResolutions.Num() - 1; i++)
        {
            for (int j = 0; j < AvaialbleResolutions.Num() - 1 - i; j++)
            {
                const FIntPoint& A = AvaialbleResolutions[j];
                const FIntPoint& B = AvaialbleResolutions[j + 1];
                if (A.X * A.X + A.Y * A.Y > B.X * B.X + B.Y * B.Y)
                {
                    FIntPoint Temp = AvaialbleResolutions[j];
                    AvaialbleResolutions[j] = AvaialbleResolutions[j + 1];
                    AvaialbleResolutions[j + 1] = Temp;
                }
            }
        }

        for (const FIntPoint& Resolution : AvaialbleResolutions)
        {	
            AddDynamicOption(ResToValueString(Resolution),ResToDisplayText(Resolution));
        }

        // Ensure current resolution is present even if it is not in the supported fullscreen list.
        const FIntPoint CurrentResolution = UNeonGameUserSettings.GetDefaultObject().GetScreenResolution();
        const FString CurrentValueString = ResToValueString(CurrentResolution);
        if (!AvailableOptionsStringArray.Contains(CurrentValueString))
        {
            AddDynamicOption(CurrentValueString, ResToDisplayText(CurrentResolution));
        }

        MaximumAllowedResolution = ResToValueString(AvaialbleResolutions.Last());

        SetDefaultValueFromString(MaximumAllowedResolution);
    }

    FString GetMaximumAllowedResolution() const { return MaximumAllowedResolution;}
}