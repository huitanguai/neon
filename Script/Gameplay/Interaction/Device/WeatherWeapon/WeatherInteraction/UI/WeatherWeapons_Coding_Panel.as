struct FWW_CodingPanelData
{
    bool bShowProgressBar = false;
    bool bShowFrameBg = true;
    bool bShowFrameProgress = false;
    EWW_AnimType AnimType = EWW_AnimType::None;
}

enum EWW_ProgressBarState
{
    Normal,
    Correct,
    InCorrect
}

class UWeatherWeapons_Coding_Panel : UWeatherWeapons_WidgetBase
{
    UPROPERTY(BindWidget)
    private UCanvasPanel FrameProgressAnimation;
    UPROPERTY(BindWidget)
    private UCanvasPanel FrameBg;
    UPROPERTY(BindWidget)
    private UBorder BorderBarColor;
    UPROPERTY(BindWidget)
    private UImage ImgProgressBar_Decorate;
    UPROPERTY(BindWidget)
    private UImage ImgProgressBar;
    UPROPERTY(BindWidget)
    private UCanvasPanel FrameDeco;
    UPROPERTY(BindWidget)
    UWeatherWeapons_ProgressPrompt WBP_WeatherWeapons_ProgressPrompt;
    UPROPERTY(BindWidget)
    UWeatherWeapons_ClearFault WBP_WeatherWeapons_ClearFault;
    UPROPERTY(BindWidget)
    UWeatherWeapons_DetectionMark WBP_WeatherWeapons_DetectionMark;
    UPROPERTY(BindWidget)
    UWeatherWeapons_Coding_Second WBP_WeatherWeapons_Coding_Second;
    UPROPERTY(BindWidget)
    UMissionCom_ConfirmBtn WBP_MissionCom_ConfirmBtn;
    UPROPERTY(BindWidget)
    UWeatherWeapons_Coordinate_Panel WBP_WeatherWeapons_Coordinate_Panel;

    UPROPERTY(BindWidgetAnim, Transient)
	private UWidgetAnimation AnimStart;
    UPROPERTY(BindWidgetAnim, Transient)
	private UWidgetAnimation AnimOut;
    UPROPERTY(BindWidgetAnim, Transient)
	private UWidgetAnimation AnimLoop;
    UPROPERTY(BindWidgetAnim, Transient)
	private UWidgetAnimation AnimDim;
    UPROPERTY(BindWidgetAnim, Transient)
	private UWidgetAnimation AnimUndim;
    UPROPERTY(BindWidgetAnim, Transient)
	private UWidgetAnimation AnimCodeCorrect;
    UPROPERTY(BindWidgetAnim, Transient)
	private UWidgetAnimation AnimCodeIncorrect;
    UPROPERTY(BindWidgetAnim, Transient)
	private UWidgetAnimation AnimCodeRestart;
    UPROPERTY(BindWidgetAnim, Transient)
	private UWidgetAnimation AnimWeaponOut;
    UPROPERTY(BindWidgetAnim, Transient)
	private UWidgetAnimation AnimProgressBar;
    UPROPERTY(BindWidgetAnim, Transient)
	private UWidgetAnimation AnimProgressBarDim;
    UPROPERTY(BindWidgetAnim, Transient)
	private UWidgetAnimation AnimProgressBarDimOut;
    UPROPERTY(BindWidgetAnim, Transient)
	private UWidgetAnimation AnimTest;

    private FWW_CodingPanelData Data;

    UPROPERTY(EditAnywhere, Category = "Config|BorderBarColor", meta=(DisplayName="BorderBarColor常态颜色"))
    private FLinearColor NormalBorderBarColor = FLinearColor::White;
    UPROPERTY(EditAnywhere, Category = "Config|BorderBarColor", meta=(DisplayName="BorderBarColor正确颜色"))
    private FLinearColor CorrectBorderBarColor = FLinearColor(0.053f, 0.93f, 0.591f);
    UPROPERTY(EditAnywhere, Category = "Config|BorderBarColor", meta=(DisplayName="BorderBarColor错误颜色"))
    private FLinearColor IncorrectBorderBarColor = FLinearColor(0.604f, 0.021f, 0.045f);

    UFUNCTION(BlueprintOverride)
    void Construct()
    {
        RegisterAnim(EWW_AnimType::Start, AnimStart);
        RegisterAnim(EWW_AnimType::Out, AnimOut);
        RegisterAnim(EWW_AnimType::Loop, AnimLoop);
        RegisterAnim(EWW_AnimType::Dim, AnimDim);
        RegisterAnim(EWW_AnimType::Undim, AnimUndim);
        RegisterAnim(EWW_AnimType::CodeCorrect, AnimCodeCorrect);
        RegisterAnim(EWW_AnimType::CodeIncorrect, AnimCodeIncorrect);
        RegisterAnim(EWW_AnimType::CodeRestart, AnimCodeRestart);
        RegisterAnim(EWW_AnimType::WeaponOut, AnimWeaponOut);
        RegisterAnim(EWW_AnimType::ProgressBar, AnimProgressBar);
        RegisterAnim(EWW_AnimType::ProgressBarDim, AnimProgressBarDim);
        RegisterAnim(EWW_AnimType::ProgressBarDimOut, AnimProgressBarDimOut);  
        RegisterAnim(EWW_AnimType::Test, AnimTest);

        UMaterialInstanceConstant ProgressMIC = Cast<UMaterialInstanceConstant>(ImgProgressBar.Brush.ResourceObject);
        if(IsValid(ProgressMIC))
        {
            UMaterialInstanceDynamic MID = Material::CreateDynamicMaterialInstance(ProgressMIC);
            if(IsValid(MID))
                ImgProgressBar.SetBrushFromMaterial(MID);
        }
    }

    void SetData(const FWW_CodingPanelData& InData)
    {
        Data = InData;

        SetShowProgressBar(InData.bShowProgressBar);
        FrameProgressAnimation.SetVisibility(InData.bShowFrameProgress ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
        FrameBg.SetVisibility(InData.bShowFrameBg ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
        
        PlayAnimBy(InData.AnimType);
    }

    private void SetProgressBarOpacity(float InOpacity)
    {
        ImgProgressBar_Decorate.SetRenderOpacity(InOpacity);
        ImgProgressBar.SetRenderOpacity(InOpacity);
    }

    /** 设置进度条可见（还原动画设置的透明度/Visibility） */
    void SetShowProgressBar(bool InShow)
    {
        SetProgressBarOpacity(1.f);
        BorderBarColor.SetVisibility(InShow ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
    }

    void ChangeProgressBarState(EWW_ProgressBarState InState)
    {
        UMaterialInstanceDynamic ProgressMID = Cast<UMaterialInstanceDynamic>(ImgProgressBar.Brush.ResourceObject);
        if(!IsValid(ProgressMID))
            return;

        Print(f"ProgressBarState:{InState} NetMode:{GetWorld().GetNetMode()}");

        if(InState == EWW_ProgressBarState::Normal)
        {
            SetShowProgressBar(false);
            BorderBarColor.SetContentColorAndOpacity(NormalBorderBarColor);
        }
        else if(InState == EWW_ProgressBarState::Correct)
        {
            SetShowProgressBar(true);
            ProgressMID.SetScalarParameterValue(n"Progress", 1.f);
            BorderBarColor.SetContentColorAndOpacity(CorrectBorderBarColor);
        }
        else if(InState == EWW_ProgressBarState::InCorrect)
        {
            SetShowProgressBar(true);
            ProgressMID.SetScalarParameterValue(n"Progress", 1.f);
            BorderBarColor.SetContentColorAndOpacity(IncorrectBorderBarColor);
        }
    }

    void SetFrameDecoVisibility(ESlateVisibility InVisibility)
    {
        FrameDeco.SetVisibility(InVisibility);
    }
}