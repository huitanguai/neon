class UNeonCombatHUDLayout_as : UNeonCombatHUDLayout
{

    UPROPERTY(BindWidget)
	UStatusRoleStatusHUD_as Status_RoleStatus;


    UPROPERTY()
    float HideCombatHUDTime = 3.f;
    FTimerHandle HideCombatHUDTimerHandle;

    UPROPERTY()
    float HideEquipmentHUDTime = 3.f;
    FTimerHandle HideEquipmentHUDTimerHandle;
    

    FGameplayMessageListenerHandle InventoryStackEventHandle;


    
    bool IsShowCombat  = false;

    bool IsShowEquipmen  = true;

    bool IsEmptyHand  = false;


    UFUNCTION(BlueprintOverride)
    void OnCharacterStateChangeEvent(ENeonCharacterState State, bool bValue)
    {
        if (ENeonCharacterState::EmptyHand != State) return;
        Log(f"UNeonCombatHUDLayout_as.OnCharacterStateChangeEvent IsShowCombat = {IsShowCombat} IsShowEquipmen = {IsShowEquipmen} IsEmptyHand = {IsEmptyHand}");
        IsEmptyHand = bValue;
        if (IsShowEquipmen && bValue)
        {
            SetIsShowEquipmen(false);
        }
        else if((!IsShowEquipmen) && (!bValue))
        {
            SetIsShowEquipmen(true);
        }
    }



    UFUNCTION(BlueprintOverride)
    void SetIsShowCombat(bool bValue)
    {
        if(IsShowCombat != bValue)
        {
            Log(f"UNeonCombatHUDLayout_as.SetIsShowCombat IsShowCombat = {IsShowCombat} IsShowEquipmen = {IsShowEquipmen} IsEmptyHand = {IsEmptyHand}  bValue = {bValue}");
            IsShowCombat = bValue;
            if(IsShowCombat)
            {
                Status_RoleStatus.DoShowRoleHPInfoHUD();
            }
            else
            {
                Status_RoleStatus.DoHideRoleHPInfoHUD();
            }
        }
        if(bValue)
        {
            System::ClearAndInvalidateTimerHandle(HideCombatHUDTimerHandle);
            HideCombatHUDTimerHandle = System::SetTimerByName(this, n"HideCombatHUD", HideCombatHUDTime, bLooping = false);
        }
        
    }


    UFUNCTION()
    void HideCombatHUD()
    {
        SetIsShowCombat(false);

    }    

    UFUNCTION()
    void SetIsShowEquipmen(bool bValue)
    {   
        if(IsShowEquipmen != bValue)
        {
            Log(f"UNeonCombatHUDLayout_as.SetIsShowCombat IsShowCombat = {IsShowCombat} IsShowEquipmen = {IsShowEquipmen} IsEmptyHand = {IsEmptyHand}  bValue = {bValue}");
            IsShowEquipmen = bValue;
            if(IsShowEquipmen)
            {
                 Status_RoleStatus.DoShowEquipmentInfoHUD();
            }
            else
            {
                 Status_RoleStatus.DoHideEquipmentInfoHUD();
            }
        }
        if(bValue && IsEmptyHand)
        {
            System::ClearAndInvalidateTimerHandle(HideEquipmentHUDTimerHandle);
            HideEquipmentHUDTimerHandle = System::SetTimerByName(this, n"HideEquipmentHUD", HideEquipmentHUDTime, bLooping = false);
        }
        
    }

    UFUNCTION()
    void HideEquipmentHUD()
    {
        SetIsShowEquipmen(false);
    }  


};