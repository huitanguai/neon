class ANeonItemInteract_UltCharges_as : ANeonItemInteract_UltCharges
{

    UFUNCTION(BlueprintOverride)
    void ShowItemIcon()
    {
        if(!Indicator.IsValid())
        {
            CreateIndicatorWidget();
        }
        else
        {
            if(!IndicatorWidget.IsValid()) return;
            UItemInteractHudNew_as ItemInteractUI = Cast<UItemInteractHudNew_as>(IndicatorWidget.Get());
            if(!IsValid(ItemInteractUI)) return;
            ItemInteractUI.SetUISourcePos(GetActorLocation());
            ItemInteractUI.ShowIcon();
            ItemInteractUI.ChangeIcon( GetID(), IsFull(Gameplay::GetPlayerCharacter(0)), this);
        }
    }

    UFUNCTION(BlueprintOverride)
    void HideItemIcon()
    {

        if(!IndicatorWidget.IsValid()) return;
        UItemInteractHudNew_as ItemInteractUI = Cast<UItemInteractHudNew_as>(IndicatorWidget.Get());
        if(!IsValid(ItemInteractUI)) return;
        ItemInteractUI.HideIcon();
        ItemInteractUI.EndIcon();
        //ItemInteractUI.SetVisibility(ESlateVisibility::Collapsed);
        
    }

    UFUNCTION(BlueprintOverride)
    void ShowInteractUI()
    {
        if(!Indicator.IsValid())
        {
            CreateIndicatorWidget();
        }
        else
        {
            if(!IndicatorWidget.IsValid()) return;
            UItemInteractHudNew_as ItemInteractUI = Cast<UItemInteractHudNew_as>(IndicatorWidget.Get());
            if(!IsValid(ItemInteractUI)) return;
            ItemInteractUI.SetUISourcePos(GetActorLocation());
            ItemInteractUI.HideIcon();
            ItemInteractUI.ShowInteract();
            ItemInteractUI.ChangeIcon(GetID(), IsFull(Gameplay::GetPlayerCharacter(0)), this);
        }
    }

    UFUNCTION(BlueprintOverride)
    void HideInteractUI()
    {
        
        if(!IndicatorWidget.IsValid()) return;
        UItemInteractHudNew_as ItemInteractUI = Cast<UItemInteractHudNew_as>(IndicatorWidget.Get());
        if(!IsValid(ItemInteractUI)) return;
        ItemInteractUI.ShowIcon();
        ItemInteractUI.HideInteract();
    }

    UFUNCTION(BlueprintOverride)
    void StartSimulationFall()
    {
        PlayAuioOnDropItem();
    }

    void PlayAuioOnDropItem()
    {
        FTableCfg_Item ItemConfig = FTableCfg_Item();
        bool HasGet = Neon::GetFItemConfigByItemID( GetID(), ItemConfig);
        if(!HasGet) return;
        
        UItemTableMgr TableMgr = UItemTableMgr::Get();
        if(nullptr == TableMgr) return;
        FItemQualityLoadingConfig ItemQualityLoadingData;
        bool bHas = TableMgr.GetItemQualityLoadingCfg(ItemQualityLoadingData);  
        if(!bHas)
        {
            return;
        }
        if(!ItemQualityLoadingData.ItemQualityLoadingConfig.Contains(ItemConfig.Quality))
        {
            return;
        }


        if(ItemQualityLoadingData.ItemQualityLoadingConfig[ItemConfig.Quality].StartDropAudio.IsNull())
        {
             return;
        }
        
        UAkAudioEvent Sound = Cast<UAkAudioEvent>(ItemQualityLoadingData.ItemQualityLoadingConfig[ItemConfig.Quality].StartDropAudio.ToSoftObjectPath().TryLoad());
        if(nullptr == Sound) return;
        
        AkGameplay::PostEvent(Sound, nullptr, 0, FOnAkPostEventCallback());
    
    }
};