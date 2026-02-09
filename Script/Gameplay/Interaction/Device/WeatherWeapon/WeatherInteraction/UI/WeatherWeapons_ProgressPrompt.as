

struct FWW_ProgressPromptData
{
    UPROPERTY(EditAnywhere)
    FString TetHintContentKey;

    EWW_AnimType AnimType = EWW_AnimType::None;
}

class UWeatherWeapons_ProgressPrompt : UWeatherWeapons_WidgetBase
{
    UPROPERTY(BindWidget)
    UCommonTextBlock TetHint;

    UPROPERTY(BindWidgetAnim, Transient)
	private UWidgetAnimation AnimStart;
    UPROPERTY(BindWidgetAnim, Transient)
	private UWidgetAnimation AnimOut;

    private FWW_ProgressPromptData Data;

    UFUNCTION(BlueprintOverride)
    void Construct()
    {
        RegisterAnim(EWW_AnimType::Start, AnimStart);
        RegisterAnim(EWW_AnimType::Out, AnimOut);
    }

    void SetData(const FWW_ProgressPromptData& InData)
    {
        Data = InData;

        TetHint.SetText(NeonL10N::GetCodeText(InData.TetHintContentKey));
        
        PlayAnimBy(InData.AnimType);
    }
}