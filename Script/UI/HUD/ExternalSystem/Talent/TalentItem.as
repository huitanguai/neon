// event void FRoleSkillButtonClicked(URoleSkillButton InBtn);

class UTalentItem : UUserWidget
{
    // UPROPERTY(BindWidget)
    // private UButton BtnItem;

    // UPROPERTY(BindWidget)
    // UCommonActivatableWidgetSwitcher SwitcherBg;

    // UPROPERTY(BindWidget)
    // private UImage ImgIcon;

    // // UPROPERTY(BindWidget)
    // // private UCanvasPanel FrameButtonTips;

    // // UPROPERTY(BindWidget)
    // // private UCommonTextBlock TxtBtnTips;

    // // UPROPERTY(BindWidgetAnim)
    // // private UWidgetAnimation AnimSelect;

    // // UPROPERTY(BindWidgetAnim)
    // // private UWidgetAnimation AnimReset;

    // // private TSoftObjectPtr<UTexture2D> PendingSkillIcon;

    // // FRoleSkillButtonClicked OnSkillButtonClicked;
    
    // UFUNCTION(BlueprintOverride)
    // void Construct()
    // {
    //     // if (BtnItem.IsValid_())
    //     // {
    //     //     BtnItem.OnClicked.AddUFunction(this, n"OnBtnItemClicked");
    //     // }
    // }

    // UFUNCTION(BlueprintOverride)
    // void Destruct()
    // {
    //     // if (BtnItem.IsValid_())
    //     // {
    //     //     BtnItem.OnClicked.Unbind(this, n"OnBtnItemClicked");
    //     // }
    // }

    // UFUNCTION()
    // private void OnBtnItemClicked()
    // {
    //     SwitcherBg.SetActiveWidgetIndex(1);
    //     //OnSkillButtonClicked.Broadcast(this);
    // }

    // void SetIcon(TSoftObjectPtr<UTexture2D> InSkillIcon)
    // {
    //     PendingSkillIcon = InSkillIcon;

    //     if (!ImgIcon.IsValid_())
    //     {
    //         return;
    //     }

    //     if (InSkillIcon.IsNull())
    //     {
    //         ImgIcon.SetBrushFromTexture(nullptr);
    //         return;
    //     }

    //     if (InSkillIcon.IsValid())
    //     {
    //         ImgIcon.SetBrushFromSoftTexture(InSkillIcon);
    //     }
    //     else if (InSkillIcon.IsPending())
    //     {
    //         InSkillIcon.LoadAsync(FOnSoftObjectLoaded(this, n"OnSkillIconLoaded"));
    //     }
    // }

    // void SetInteractable(bool bEnabled)
    // {
    //     if (BtnItem.IsValid_())
    //     {
    //         BtnItem.SetIsEnabled(bEnabled);
    //     }
    // }

    // void SetTipText(FText InTipText, bool bVisible = true)
    // {
    //     if (TxtBtnTips.IsValid_())
    //     {
    //         TxtBtnTips.SetText(InTipText);
    //     }
    //     if (FrameButtonTips.IsValid_())
    //     {
    //         ViewUtil::SetActive(FrameButtonTips, bVisible);
    //     }
    // }

    // void SetSelected(bool bSelected)
    // {
    //     if (!IsValid(AnimSelect)) return;
    //     if (bSelected)
    //     {
    //         PlayAnimation(AnimSelect);
    //     }
    //     else
    //     {
    //         PlayAnimation(AnimReset);
    //     }
    // }

    // UFUNCTION()
    // private void OnSkillIconLoaded(UObject LoadedObject)
    // {
    //     if (!ImgIcon.IsValid_()) return;
    //     if (PendingSkillIcon.IsNull()) return;
    //     ImgIcon.SetBrushFromSoftTexture(PendingSkillIcon);
    // }
}