struct FMO_TextKeyDesc
{
    UPROPERTY(EditAnywhere)
    FString TextKey;
    UPROPERTY(EditAnywhere)
    bool bIsCastCode = true;
}

struct FMO_TaskStartData
{
    UPROPERTY(EditAnywhere)
    FMO_TextKeyDesc TitleTextKeyDesc;
    UPROPERTY(EditAnywhere)
    FMO_TextKeyDesc DetailsTextKeyDesc;
    UPROPERTY(EditAnywhere)
    FMO_TextKeyDesc TaskStepDesc;

    int32 CurrentNum = 0;
    int32 TotalNum = 4;
}

class UMissionCom_WeatherWeapons_TaskStart : UWeatherWeapons_WidgetBase
{
    UPROPERTY(BindWidget)
	private UCommonTextBlock TxtTaskTitle;
    UPROPERTY(BindWidget)
	private UCommonTextBlock TxtDetails;
    UPROPERTY(BindWidget)
	private UCommonTextBlock TxtTaskNumber;
    UPROPERTY(BindWidget)
	private UCommonTextBlock TxtTaskSteps;

    UPROPERTY(BindWidgetAnim, Transient)
	private UWidgetAnimation AnimStart;
    UPROPERTY(BindWidgetAnim, Transient)
	private UWidgetAnimation AnimOut;

    UFUNCTION(BlueprintOverride)
    void Construct()
    {
        RegisterAnim(EWW_AnimType::Start, AnimStart);
        RegisterAnim(EWW_AnimType::Out, AnimOut);
    }

    void SetData(FMO_TaskStartData InData)
    {
        SetCommonTextBlockText(TxtTaskTitle, InData.TitleTextKeyDesc.TextKey, InData.TitleTextKeyDesc.bIsCastCode);
        SetCommonTextBlockText(TxtDetails, InData.DetailsTextKeyDesc.TextKey, InData.DetailsTextKeyDesc.bIsCastCode);
        SetCommonTextBlockText(TxtTaskSteps, InData.TaskStepDesc.TextKey, InData.TaskStepDesc.bIsCastCode);
        
        if(InData.TotalNum == 0)
            TxtTaskNumber.SetVisibility(ESlateVisibility::Collapsed);
        else
        {
            TxtTaskNumber.SetText(FText::FromString(f"[{InData.CurrentNum}/{InData.TotalNum}]"));
            TxtTaskNumber.SetVisibility(ESlateVisibility::SelfHitTestInvisible);
        }        
    }

    private void SetCommonTextBlockText(UCommonTextBlock InTextWidget, FString InTextKey, bool InIsCastCode = true)
    {
        if(InTextKey.IsEmpty())
            InTextWidget.SetVisibility(ESlateVisibility::Collapsed);
        else
        {
            InTextWidget.SetVisibility(ESlateVisibility::SelfHitTestInvisible);
            if(InIsCastCode)
                InTextWidget.SetText(NeonL10N::GetCodeText(InTextKey));
            else
                InTextWidget.SetText(Text::Conv_StringToText(InTextKey));
        }
    }
};