class UBulletAndWeaponInfoHud : UUserWidget
{
    bool HasEvent = false; //是否注册事件
    bool IsLowZero = false; //当前弹药是否为0
    FGameplayMessageListenerHandle InventoryStackEventHandle;
    ULyraWeaponInstance HudWeaponInstance = nullptr;

    int32 PreAnimMagazineAmmo = 0;
    int32 PreAnimSpareAmmo = 0;

	UPROPERTY(BlueprintReadWrite,EditAnywhere)
	FSlateColor LowSpareAmmoColoras;

    UPROPERTY()
	FSlateColor NormalSpareAmmoColoras;

    UPROPERTY(BlueprintReadWrite,EditAnywhere)
    TMap<int32, FSlateColor> MagazineItemIDToColor;

    UPROPERTY(BindWidget)
	UCommonNumericTextBlock Amount;

    UPROPERTY(BindWidget)
	UCommonNumericTextBlock MaxAmount;


    UPROPERTY(BindWidget)
	UImage ImgWeaponIcon;

    UPROPERTY(BindWidget)
	UCommonTextBlock CommonTextBlock_Bullet;


    UPROPERTY(BindWidgetAnim)
    UWidgetAnimation Bullet_VX;

    UFUNCTION(BlueprintOverride)
    void Construct()
    {
        HasEvent = false;
        initValue();
    }

    UFUNCTION(BlueprintOverride)
    void Destruct()
    {
        HasEvent = false;
        IsLowZero = false;
        UnRegisterBulletEvent();
    }

    UFUNCTION(BlueprintOverride)
    void Tick(FGeometry MyGeometry, float DeltaTime)
    {
        if(HasEvent) return;
        RegisterBulletEvent();
    }

    void initValue()
    {
        SetAmmoValue(0, 0);
    }

    void RegisterBulletEvent()
    {
        APlayerController PC =  GetOwningPlayer();
        if(!IsValid(PC))  return;
        APawn Pawn = PC.GetControlledPawn();
        if(!IsValid(Pawn))  return;
        UNeonWeaponStateComponent  WeaponStateComponent = UNeonWeaponStateComponent::FindWeaponStateComponent(Pawn);
         if (!IsValid(WeaponStateComponent)) return;
        RegisterWeaponEvent(WeaponStateComponent);

        UNeonGlobalWeaponSubsystem WeaponSubsystem = UNeonGlobalWeaponSubsystem::Get();
        if (IsValid(WeaponSubsystem))
        {
            WeaponSubsystem.OnCharacterWeaponStateComponentInit.AddUFunction(this,  n"OnCharacterWeaponStateComponentInitEvent");
            WeaponSubsystem.OnEquipWeaponSpareBulletNumChange.AddUFunction(this,  n"OnEquipWeaponSpareBulletNumChangeEvent");
            WeaponSubsystem.OnServerNotifyClientClearMagazine.AddUFunction(this,  n"OnServerNotifyClientClearMagazineEvent");

            Log("UBulletAndWeaponInfoHud UNeonGlobalWeaponSubsystem BulletEvent Registered");
        }
        ULyraWeaponInstance WeaponInstance = WeaponStateComponent.GetActiveEquipItemInstance();
        if(IsValid(WeaponInstance))     
        {
            RefreshAmmoValue(WeaponInstance);
            ChangeAmmoIcon(WeaponInstance);
        }
        PC.OnPossessedPawnChanged.AddUFunction(this,   n"OnPossessedPawnChangedEvent");

        HasEvent = true;
    }


    void RegisterWeaponEvent(UNeonWeaponStateComponent WeaponStateComponent)
    {
        if(!IsValid(WeaponStateComponent)) return;
        WeaponStateComponent.OnWeaponChanged.AddUFunction(this,  n"OnWeaponChangedEvent");
        WeaponStateComponent.OnWeaponReloadDone.AddUFunction(this,  n"OnWeaponReloadDoneEvent");
        WeaponStateComponent.OnWeaponShoot.AddUFunction(this,  n"OnWeaponShootEvent");
        WeaponStateComponent.OnWeaponInstigatorSet.AddUFunction(this,  n"OnWeaponInstigatorSetEvent");
    }

    void UnRegisterBulletEvent()
    {
        UNeonGlobalWeaponSubsystem WeaponSubsystem = UNeonGlobalWeaponSubsystem::Get();
        if (IsValid(WeaponSubsystem))
        {
            WeaponSubsystem.OnCharacterWeaponStateComponentInit.Unbind(this,n"OnCharacterWeaponStateComponentInitEvent");
            WeaponSubsystem.OnEquipWeaponSpareBulletNumChange.Unbind(this,n"OnEquipWeaponSpareBulletNumChangeEvent");
            WeaponSubsystem.OnServerNotifyClientClearMagazine.Unbind(this,n"OnServerNotifyClientClearMagazineEvent");
        }
        APlayerController PC =  GetOwningPlayer();
        if(!IsValid(PC))  return;
        APawn Pawn = PC.GetControlledPawn();
        if(!IsValid(Pawn))  return;
        PC.OnPossessedPawnChanged.Unbind(this,n"OnPossessedPawnChangedEvent");
        UNeonWeaponStateComponent  WeaponStateComponent = UNeonWeaponStateComponent::FindWeaponStateComponent(Pawn);
        UnRegisterWeaponEvent(WeaponStateComponent);
    }

    void UnRegisterWeaponEvent(UNeonWeaponStateComponent WeaponStateComponent)
    {
        if(!IsValid(WeaponStateComponent)) return;
        WeaponStateComponent.OnWeaponChanged.Unbind(this,n"OnWeaponChangedEvent");
        WeaponStateComponent.OnWeaponReloadDone.Unbind(this,n"OnWeaponReloadDoneEvent");
        WeaponStateComponent.OnWeaponShoot.Unbind(this,n"OnWeaponShootEvent"); 
        WeaponStateComponent.OnWeaponInstigatorSet.Unbind(this,n"OnWeaponInstigatorSetEvent");
    }

    UFUNCTION()
    void OnPossessedPawnChangedEvent(APawn OldPawn,  APawn NewPawn)
    {
        if(!IsValid(NewPawn))
        {
            SetAmmoValue(0, 0);
        }

    }

   UFUNCTION()
    void OnWeaponChangedEvent(ULyraWeaponInstance OldWeaponInstance, ULyraWeaponInstance NewWeaponInstance)
    {
        UNeonShootWeaponInstance WeaponInstance = Cast<UNeonShootWeaponInstance>(NewWeaponInstance);
        if(!IsValid(WeaponInstance))
        {
            Log("UBulletAndWeaponInfoHud OnWeaponChangedEvent NewWeaponInstance Is Not Valid");
            return;
        }
        if(WeaponInstance.IsSkillWeaponInst())
        {
            OnUseSkillWeapon(true);
            //SetVisibility(ESlateVisibility::Collapsed);
        }
        else
        {
            HudWeaponInstance = WeaponInstance;
            OnUseSkillWeapon(false);
            //SetVisibility(ESlateVisibility::SelfHitTestInvisible);
            RefreshAmmoValue(NewWeaponInstance);
		    ChangeAmmoIcon(NewWeaponInstance);
        }
    }

  void OnUseSkillWeapon(bool IsUse)
  {
        UWidget FindParentWidget = CommonUI::FindParentWidgetOfType(this, UNeonCombatHUDLayout_as);
        UNeonCombatHUDLayout_as FindParentCombatHUD = Cast<UNeonCombatHUDLayout_as>(FindParentWidget);
        if(nullptr == FindParentCombatHUD) return;
        FindParentCombatHUD.SetIsShowEquipmen(!IsUse);
  }

   UFUNCTION()
    void OnWeaponReloadDoneEvent(UNeonShootWeaponInstance WeaponInstance, int32 LeftBulletNum, int32 SpareBulletNum )
    {
        if(IsValid(HudWeaponInstance) && HudWeaponInstance != WeaponInstance)
        {
            Log("UBulletAndWeaponInfoHud OnWeaponReloadDoneEvent HudWeaponInstance Not Equal WeaponInstance");
            return;
        }
        SetAmmoValue(LeftBulletNum, SpareBulletNum);

        RefreshAmmoValue(WeaponInstance);
    }

   UFUNCTION()
    void OnWeaponShootEvent(UNeonShootWeaponInstance WeaponInstance)
    {
         RefreshAmmoValue(WeaponInstance);
    }

   UFUNCTION()
    void OnWeaponInstigatorSetEvent(UNeonShootWeaponInstance WeaponInstance)
    {
        APlayerController PC =  GetOwningPlayer();
        if(!IsValid(PC))
        {
            Log("UBulletAndWeaponInfoHud OnWeaponInstigatorSetEvent PC Is Not Valid");
            return;
        }
        APawn Pawn = PC.GetControlledPawn();
        if(!IsValid(Pawn))
        {
            Log("UBulletAndWeaponInfoHud OnWeaponInstigatorSetEvent Pawn Is Not Valid");
            return;
        }
        UNeonWeaponStateComponent  WeaponStateComponent = UNeonWeaponStateComponent::FindWeaponStateComponent(Pawn);
        if(!IsValid(WeaponStateComponent))
        {
            Log("UBulletAndWeaponInfoHud OnWeaponInstigatorSetEvent WeaponStateComponent Is Not Valid");
            return;
        }
        ULyraWeaponInstance ActiveWeaponInstance = WeaponStateComponent.GetActiveEquipItemInstance();
        if(ActiveWeaponInstance ==  WeaponInstance)
        {
            RefreshAmmoValue(WeaponInstance);
            ChangeAmmoIcon(WeaponInstance);
        }
        
    }

    void RefreshAmmoValue(ULyraWeaponInstance WeaponInstance)
    {   
        UNeonShootWeaponInstance ShootWeaponInstance = Cast<UNeonShootWeaponInstance>(WeaponInstance);
        int32 MagazineAmmo = 0; //当前弹夹中的数量
        int32 SpareAmmo = 0; //剩余备弹数量
        int32 CurrentMagazineItemID = 0; //当前弹夹中的物品ID
        if(IsValid(ShootWeaponInstance))
        {
            MagazineAmmo = ShootWeaponInstance.GetLeftBulletNum();
            SpareAmmo = ShootWeaponInstance.GetSpareBulletNum();
            CurrentMagazineItemID = ShootWeaponInstance.GetCurrentMagazineItemID();
        }
        SetAmmoValue(MagazineAmmo, SpareAmmo);
        
        if(IsValid(Amount)){
            FSlateColor Color;
            if(MagazineItemIDToColor.Find(CurrentMagazineItemID,Color)){
                Amount.SetColorAndOpacity(Color);
            }else{
                Amount.SetColorAndOpacity(NormalSpareAmmoColoras);
            }
        }
        
    }

    void SetAmmoValue(int32 MagazineAmmoNum, int32 SpareAmmoNum)
    {
        int32 MagazineAmmo = MagazineAmmoNum;
        int32 SpareAmmo = SpareAmmoNum;
        APlayerController PC =  GetOwningPlayer();
        if(!IsValid(PC)) return;
        ALyraCharacter LC = Cast<ALyraCharacter>(PC.GetControlledPawn());
        if(IsValid(LC))
        {   
            ULyraHealthComponent HealthComponent = LC.GetHealthComponent();
            if(IsValid(HealthComponent) && HealthComponent.IsDeadOrDying())
            {
                MagazineAmmo = 0;
                SpareAmmo = 0;              
            }
        }
        
        Amount.SetText(FText::AsNumber(MagazineAmmo,FNumberFormattingOptions()));
        MaxAmount.SetText(FText::AsNumber(SpareAmmo,FNumberFormattingOptions()));
        if(!IsLowZero && SpareAmmo <= 0)
        {
            MaxAmount.SetColorAndOpacity(LowSpareAmmoColoras);
            IsLowZero = true;
        }

        if(IsLowZero && SpareAmmo > 0)
        {
            MaxAmount.SetColorAndOpacity(NormalSpareAmmoColoras);
            IsLowZero = false;
        }
    }

    void ChangeAmmoIcon(ULyraWeaponInstance WeaponInstance)
    {
        UNeonShootWeaponInstance ShootWeaponInstance = Cast<UNeonShootWeaponInstance>(WeaponInstance);
        if(!IsValid(ShootWeaponInstance))
        {
            Log("UBulletAndWeaponInfoHud ChangeAmmoIcon UNeonShootWeaponInstance Is Not Valid");
            return;
        }
        ULyraInventoryItemInstance ItemInstance = Cast<ULyraInventoryItemInstance>(ShootWeaponInstance.GetInstigator());
        if(!IsValid(ItemInstance))
        {
            Log("UBulletAndWeaponInfoHud ChangeAmmoIcon ULyraInventoryItemInstance Is Not Valid");
            return;
        }
        // FItemData ItemData = FItemData();
        // Neon::GetFItemDataByItemID( ItemInstance.GetItemID(), ItemData);
        // auto Texture = Widget::GetBrushResourceAsTexture2D(ItemData.HUDBrush);
        // ImgWeaponIcon.SetBrushFromTexture(Texture);
        FTableCfg_Item ItemConfig = FTableCfg_Item();
        bool HasGet = Neon::GetFItemConfigByItemID( ItemInstance.GetItemID(), ItemConfig);
        if(!HasGet) return;
        WidgetFunc::SetImageBrushByUIResID(ImgWeaponIcon, ItemConfig.SilhouetteIcon, true);
    }

    UFUNCTION()
    void OnAnimPlayFinish()
    {
        SetAmmoValue(PreAnimMagazineAmmo, PreAnimSpareAmmo);
        PreAnimMagazineAmmo = 0;
        PreAnimSpareAmmo = 0;
    }

    UFUNCTION(BlueprintEvent)
	void OnWeaponBulletChangge()
	{
		
	}

    UFUNCTION()
    void OnCharacterWeaponStateComponentInitEvent(ALyraCharacter Character, UNeonWeaponStateComponent WeaponStateComponent)
    {
        APlayerController Controller =  GetOwningPlayer();
        AController CharacterController = Character.GetController();
        if(!IsValid(CharacterController))
        {
            System::SetTimerByName(this, n"DelayFuc", 2, false);
            return;
        }
        if (Controller != CharacterController)
        {
            Log("UBulletAndWeaponInfoHud OnCharacterWeaponStateComponentInitEvent Controller != CharacterController");
            return;
        }
        if (!IsValid(WeaponStateComponent))
        {
            Log("UBulletAndWeaponInfoHud OnCharacterWeaponStateComponentInitEvent UNeonWeaponStateComponent Is Not Valid");
            return;
        } 
        RegisterWeaponEvent(WeaponStateComponent);
    }


    UFUNCTION()
    void OnEquipWeaponSpareBulletNumChangeEvent(ALyraCharacter FireCharacter,UNeonShootWeaponInstance WeaponInstance)
    {
        if(!IsValid(WeaponInstance))  return;
        if(WeaponInstance != HudWeaponInstance) return;
        APlayerController PC =  GetOwningPlayer();
        if(!IsValid(PC))  return;
        APawn Pawn = PC.GetControlledPawn();
        if(!IsValid(Pawn))  return;

        ALyraCharacter Character = Cast<ALyraCharacter>(Pawn);
        if(!IsValid(Character))  return;
        if(Character != FireCharacter) return;

        RefreshAmmoValue(WeaponInstance);
        ChangeAmmoIcon(WeaponInstance);
    }


    UFUNCTION()
    void OnServerNotifyClientClearMagazineEvent(ALyraCharacter FireCharacter,UNeonShootWeaponInstance WeaponInstance)
    {
        if(!IsValid(WeaponInstance))  return;
        if(WeaponInstance != HudWeaponInstance) return;
        APlayerController PC =  GetOwningPlayer();
        if(!IsValid(PC))  return;
        APawn Pawn = PC.GetControlledPawn();
        if(!IsValid(Pawn))  return;

        ALyraCharacter Character = Cast<ALyraCharacter>(Pawn);
        if(!IsValid(Character))  return;
        if(Character != FireCharacter) return;

        RefreshAmmoValue(WeaponInstance);
        ChangeAmmoIcon(WeaponInstance);
    }


    UFUNCTION()
    void DelayFuc()
    {
        APlayerController PC =  GetOwningPlayer();
        if(!IsValid(PC))  return;
        APawn Pawn = PC.GetControlledPawn();
        if(!IsValid(Pawn))  return;
        UNeonWeaponStateComponent  WeaponStateComponent = UNeonWeaponStateComponent::FindWeaponStateComponent(Pawn); 
        if (!IsValid(WeaponStateComponent)) return;
        RegisterWeaponEvent(WeaponStateComponent);
        ULyraWeaponInstance WeaponInstance = WeaponStateComponent.GetActiveEquipItemInstance();
        if (!IsValid(WeaponInstance)) return;
        HudWeaponInstance = WeaponInstance;
        RefreshAmmoValue(WeaponInstance);
        ChangeAmmoIcon(WeaponInstance);
    }
    
};