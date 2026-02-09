class UItemInteractHudNew_as : UNeonItemInteractUI
{
    bool IsInteract = false;
    bool IsIcon = false;
    bool IsFarIcon = true;
    TWeakObjectPtr<ANeonItemInteract> InteractItem = nullptr;

    float OutTime = 0;

   

    UPROPERTY(BindWidgetAnim)
    UWidgetAnimation AnimInStage3;

    UPROPERTY(BindWidgetAnim)
    UWidgetAnimation AnimOut;

    //AnimInStage3As得播放速度
    UPROPERTY(Category = "Config")
    float AnimInStage3AsSpeed = 1.0;

    UPROPERTY(BindWidget)
    UCommonActivatableWidgetSwitcher SwitcherStage;

    UPROPERTY(BindWidget)
	UOverlay FrameFull;

    UPROPERTY(BindWidget)
	UOverlay FrameInteract;

    UPROPERTY(BindWidget)
	UImage ImgIcon;

    UPROPERTY(BindWidget)
	UImage ImgItemIcon;

    UPROPERTY(BindWidget)
	UCommonRichTextBlock TxtName;

    UPROPERTY(BindWidget)
	UCommonRichTextBlock TxtFullName;

    UPROPERTY(BindWidget)
    UImage ImgDot;

    void SetUISourcePos(FVector pos)
    {
        UISourcePos = pos;
    }
    
    UFUNCTION(BlueprintOverride)
    void ShowInteract()
    {
        IsInteract = true;
        DoShowInteract();
    }

    void DoShowInteract()
    {
        SetVisibility(ESlateVisibility::SelfHitTestInvisible);
        SwitcherStage.SetActiveWidgetIndex(2);
        PlayAnimation(AnimInStage3, 0, 1, EUMGSequencePlayMode::Forward, AnimInStage3AsSpeed);
    }

    UFUNCTION(BlueprintOverride)
    void HideInteract()
    {
        DoHideInteract();
    }

    void DoHideInteract()
    {
        IsInteract = false;
    }

    UFUNCTION(BlueprintOverride)
    void ShowIcon()
    {
        IsIcon = true;
        DoShowIcon();
    }

    void DoShowIcon()
    {
        float dist = GetDist();
        if(dist < 0) return;
        if(dist < ShowIconDist)
        {
            ShowNearIcon();
        }
        else
        {
            ShowFarIcon();
        }
    }

    UFUNCTION(BlueprintOverride)
    void HideIcon()
    {
        DoHideIcon();
    }


    UFUNCTION(BlueprintOverride)
    void EndIcon()
    {
        SetIsCustomTick(false);
        SetIsChangeFarNear(false);
        
        PlayAnimation(AnimOut);
        System::SetTimer(this, "DelayHideIcon", OutTime, false);
    }

    UFUNCTION()
    void DelayHideIcon()
    {
        SetVisibility(ESlateVisibility::Collapsed);
        InteractItem.Get().FreeIndicator();
    }


    void DoHideIcon()
    {
        IsIcon = false;
        HideNearIcon();
        HideFarIcon();
    }

    float GetDist()
    {
        APlayerController PlayerController = GetOwningPlayer();
        if (!IsValid(PlayerController)) return -1;
        ALyraCharacter LC = Cast<ALyraCharacter>(PlayerController.GetControlledPawn());
        if (!IsValid(LC)) return -1;
        float dist = UISourcePos.Dist2D(LC.GetActorLocation());
        return dist;
    }


    UFUNCTION(BlueprintOverride)
    void ShowFarIcon()
    {
        DoShowFarIcon();
    }

    void DoShowFarIcon()
    {
        IsFarIcon = true;
        SwitcherStage.SetActiveWidgetIndex(0);
        StopAnimation(AnimOut);
    }


    UFUNCTION(BlueprintOverride)
    void HideFarIcon()
    {
        DoHideFarIcon();
    }

    void DoHideFarIcon()
    {
        
    }

    UFUNCTION(BlueprintOverride)
    void ShowNearIcon()
    {   
        DoShowNearIcon();
    }

    void DoShowNearIcon()
    {
        IsFarIcon = false;
        SwitcherStage.SetActiveWidgetIndex(1);
        StopAnimation(AnimOut);
    }

    UFUNCTION(BlueprintOverride)
    void HideNearIcon()
    {
        DoHideNearIcon();        
    }

    void DoHideNearIcon()
    {
        
    }

    UFUNCTION()
    void ShowFull()
    {
        TxtFullName.SetVisibility(ESlateVisibility::SelfHitTestInvisible);
        FrameFull.SetVisibility(ESlateVisibility::SelfHitTestInvisible);
        FrameInteract.SetVisibility(ESlateVisibility::Collapsed);
        NeonL10N::GetCodeText("ItemIsFull");
        TxtName.SetRenderOpacity(0.6);
        ImgItemIcon.SetRenderOpacity(0.6);
        ImgIcon.SetRenderOpacity(0.6);
        
    }

    UFUNCTION()
    void HideFull()
    {        
        TxtFullName.SetVisibility(ESlateVisibility::Collapsed);
        FrameFull.SetVisibility(ESlateVisibility::Collapsed);
        FrameInteract.SetVisibility(ESlateVisibility::SelfHitTestInvisible);
        TxtName.SetRenderOpacity(1.0);
        ImgItemIcon.SetRenderOpacity(1.0);
        ImgIcon.SetRenderOpacity(1.0);

    }

    UFUNCTION(BlueprintOverride)
    void ChangeIcon(int32 ItemID, bool IsFull, ANeonItemInteractBase NewItemInteract)
    {
        InteractItem = Cast<ANeonItemInteract>(NewItemInteract);
        // FItemData ItemData = FItemData();
        // bool HasGet = Neon::GetFItemDataByItemID( ItemID, ItemData);
        // if(!HasGet) return;

        /*
        UTexture2D Texture =  Widget::GetBrushResourceAsTexture2D(ItemData.SceneBrush);
        ImgItemIcon.SetBrushFromTexture(Texture);
        ImgIcon.SetBrushFromTexture(Texture);
        */
        // ImgItemIcon.SetBrush(ItemData.SceneBrush);
        // ImgIcon.SetBrush(ItemData.SceneBrush);
        //TxtName.SetText(FText::FromString(ItemData.Name));
;
        
        
        FTableCfg_Item ItemConfig = FTableCfg_Item();
        bool has = Neon::GetFItemConfigByItemID( ItemID, ItemConfig);
        
        if(has)
        {  
            WidgetFunc::SetImageBrushByUIResID(ImgItemIcon, ItemConfig.SilhouetteIcon, true);
            WidgetFunc::SetImageBrushByUIResID(ImgIcon, ItemConfig.SilhouetteIcon, true);
            FLinearColor FarIconColor = ItemQaulityUtils::GetColorByQuality(ItemConfig.Quality);
            ImgDot.SetColorAndOpacity(FarIconColor);
            TxtName.SetText(ItemConfig.Name);
        }
        
        if(IsFull)
        {
            ShowFull();
        }
        else
        {
            HideFull();
        }
    }

    UFUNCTION()
    void EventCheckFull()
    {
        if(!InteractItem.IsValid()) return;
        if(InteractItem.Get().IsFull(GetOwningPlayerPawn()))
        {
            ShowFull();
        }
        else
        {
            HideFull();
        }
    }
    
    UFUNCTION(BlueprintOverride)
    void BindIndicator(UIndicatorDescriptor Indicator)
    {
           
        ANeonItemInteract ItemInteract = Cast<ANeonItemInteract>(Indicator.GetDataObject());
        if(nullptr == ItemInteract) return;
        OnbindIndicator();
        ItemInteract.OnCreateIndicatorWidget(this);
    }

    UFUNCTION(BlueprintOverride)
    void UnbindIndicator(const UIndicatorDescriptor Indicator)
    {
        SetIsCustomTick(false);
        OnUnbindIndicator();
    }

    UFUNCTION()
    void OnbindIndicator()
    {
        SetIsChangeFarNear(true);
        SetIsCustomTick(true);
        SetVisibility(ESlateVisibility::SelfHitTestInvisible);
        OutTime = AnimOut.GetEndTime() - AnimOut.GetStartTime();
    }

    UFUNCTION()
    void OnUnbindIndicator()
    {
        SwitcherStage.SetActiveWidgetIndex(0);
        SwitcherStage.SetRenderOpacity(1.0);
        SetVisibility(ESlateVisibility::Collapsed);
        IsIcon = false;
        IsFarIcon = true;
        IsInteract = false;
    }
};