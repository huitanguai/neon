event void FRoleSkillButtonClicked(URoleSkillButton InBtn);

class URoleSkillButton : UUserWidget
{
    UPROPERTY(BindWidget)
    private UButton BtnSkill;

    UPROPERTY(BindWidget)
    private UImage ImgIconSkill;

    UPROPERTY(BindWidget)
    private UCanvasPanel FrameButtonTips;

    UPROPERTY(BindWidget)
    private UCommonTextBlock TxtBtnTips;

    UPROPERTY(BindWidgetAnim)
    private UWidgetAnimation AnimSelect;

    UPROPERTY(BindWidgetAnim)
    private UWidgetAnimation AnimReset;

    private TSoftObjectPtr<UTexture2D> PendingSkillIcon;

    FRoleSkillButtonClicked OnSkillButtonClicked;

    UFUNCTION(BlueprintOverride)
    void Construct()
    {
        if (BtnSkill.IsValid_())
        {
            BtnSkill.OnClicked.AddUFunction(this, n"OnBtnSkillClicked");
        }
    }

    UFUNCTION(BlueprintOverride)
    void Destruct()
    {
        if (BtnSkill.IsValid_())
        {
            BtnSkill.OnClicked.Unbind(this, n"OnBtnSkillClicked");
        }
    }

    UFUNCTION()
    private void OnBtnSkillClicked()
    {
        OnSkillButtonClicked.Broadcast(this);
    }

    void SetIcon(TSoftObjectPtr<UTexture2D> InSkillIcon)
    {
        PendingSkillIcon = InSkillIcon;

        if (!ImgIconSkill.IsValid_())
        {
            return;
        }

        if (InSkillIcon.IsNull())
        {
            ImgIconSkill.SetBrushFromTexture(nullptr);
            return;
        }

        if (InSkillIcon.IsValid())
        {
            ImgIconSkill.SetBrushFromSoftTexture(InSkillIcon);
        }
        else if (InSkillIcon.IsPending())
        {
            InSkillIcon.LoadAsync(FOnSoftObjectLoaded(this, n"OnSkillIconLoaded"));
        }
    }

    void SetInteractable(bool bEnabled)
    {
        if (BtnSkill.IsValid_())
        {
            BtnSkill.SetIsEnabled(bEnabled);
        }
    }

    void SetTipText(FText InTipText, bool bVisible = true)
    {
        if (TxtBtnTips.IsValid_())
        {
            TxtBtnTips.SetText(InTipText);
        }
        if (FrameButtonTips.IsValid_())
        {
            ViewUtil::SetActive(FrameButtonTips, bVisible);
        }
    }

    void SetSelected(bool bSelected)
    {
        if (!IsValid(AnimSelect)) return;
        if (bSelected)
        {
            PlayAnimation(AnimSelect);
        }
        else
        {
            PlayAnimation(AnimReset);
        }
    }

    UFUNCTION()
    private void OnSkillIconLoaded(UObject LoadedObject)
    {
        if (!ImgIconSkill.IsValid_()) return;
        if (PendingSkillIcon.IsNull()) return;
        ImgIconSkill.SetBrushFromSoftTexture(PendingSkillIcon);
    }
}