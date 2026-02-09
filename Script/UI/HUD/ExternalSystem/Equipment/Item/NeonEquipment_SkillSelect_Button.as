event void FOnSkillSelectBtnClicked(UNeonEquipment_SkillSelect_Button Item);

class UNeonEquipment_SkillSelect_Button : UUserWidget
{

//region REGION 绑定控件
    UPROPERTY(BindWidget)
    private UCommonTextBlock TxtSkillType;

    UPROPERTY(BindWidget)
    private UCommonTextBlock TxtBtnTips;

    UPROPERTY(BindWidget)
    private UImage ImgIconSkill;

    UPROPERTY(BindWidget)
    private UImage ImgTitleLine;

    UPROPERTY(BindWidget)
    private UCanvasPanel FrameButtonTips;

    UPROPERTY(BindWidget)
    private UButton BtnSkill;

    UPROPERTY(BindWidgetAnim)
    private UWidgetAnimation AnimSelect;
//endregion REGION 绑定控件

    FOnSkillSelectBtnClicked OnSkillClicked;


    UFUNCTION(BlueprintOverride)
    void Construct()
    {
        BtnSkill.OnClicked.AddUFunction(this, n"OnBtnSkillClick");
    }

    UFUNCTION(BlueprintOverride)
    void Destruct()
    {
        BtnSkill.OnClicked.Unbind(this, n"OnBtnSkillClick");
    }

    UFUNCTION()
    void OnBtnSkillClick()
    {
        Log("UNeonEquipment_SkillSelect_Button OnBtnSkillClick");
        OnSkillClicked.Broadcast(this);
    }

    void SetData(UTexture2D SkillIcon, FText SkillType, FText SkillButtonText = FText())
    {
        ImgIconSkill.SetBrushFromTexture(SkillIcon);
        TxtSkillType.SetText(SkillType);
    }

    void ResetItemSelectState()
    {
        PlayAnimation(AnimSelect, 0.01f, 1.f, EUMGSequencePlayMode::Reverse, 5.f);
    }

    void PlaySelectAnimation()
    {
        PlayAnimation(AnimSelect);
    }

}