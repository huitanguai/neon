UCLASS()
class UNeonCombatHUDBuffList_as : UNeonCombatHUDBuffList
{
    UPROPERTY(BindWidget)
    UDynamicEntryBox ListBuff;

    UFUNCTION(BlueprintOverride)
    void Construct()
    {
        UNeonBuffManagerSubsystem BuffManagerSubsystem = UNeonBuffManagerSubsystem::Get();
        BuffManagerSubsystem.OnAutonomousCharacterBuffStatusChange.AddUFunction(this, n"OnBuffStateChange");

        APlayerController PC = Cast<APlayerController>(GetOwningPlayer());
	    if (IsValid(PC))
	    {
	    	PC.OnPossessedPawnChanged.AddUFunction(this, n"OnPossessedPawnChanged");
            OnPossessedPawnChanged(nullptr, PC.GetControlledPawn());
	    }
    }
    
    UFUNCTION(BlueprintOverride)
    void Destruct()
    {
        
    }

    UFUNCTION()
    void OnBuffStateChange(ANeonCharacterBase BuffReciver, FBuffStatusNotify Notify)
    {
        if(GetOwningPlayerPawn() == Cast<APawn>(BuffReciver))
        {//为本地玩家
            if(Notify.bIsAdded && Notify.BuffIconPath.IsValid())
            {//获得BUFF
                bool bIsExit = false;
                TArray<UUserWidget> BuffsList = ListBuff.GetAllEntries();
                OnBufflistChanged();
                for(auto buff : BuffsList)
                {//检查是否已经存在
                    UNeonCombatHUDBuff_as BuffIcon = Cast<UNeonCombatHUDBuff_as>(buff);
                    if(BuffIcon.BuffType == Notify.BuffType)
                    {
                        BuffIcon.ResetBuffIcon(Notify.RemainingTime);
                        return;
                    }
                }
                AddTargetBuffHUD(Notify);
                Log(n"PlayerBuffList_Add", " " + Notify.BuffType);
                
            }
            else
            {
                StartRemoveTargetBuffHud(Notify);
            }
        }
    }

    //创建对应类（在蓝图中配置具体类）
    private void AddTargetBuffHUD(FBuffStatusNotify Notify)
    {
        UNeonCombatHUDBuff_as BuffIcon = Cast<UNeonCombatHUDBuff_as>(ListBuff.CreateEntry());
        if(BuffIcon.IsValid_())
        {
            BuffIcon.InitBuffIcon(this, Notify);
        }
    }

    private void StartRemoveTargetBuffHud(FBuffStatusNotify Notify)
    {
        TArray<UUserWidget> BuffsList = ListBuff.GetAllEntries();
        for(auto buff : BuffsList)
        {
            UNeonCombatHUDBuff_as BuffIcon = Cast<UNeonCombatHUDBuff_as>(buff);
            if(BuffIcon.IsValid_())
            {
                if(BuffIcon.BuffType == Notify.BuffType)
                {
                    BuffIcon.PlayRemoveBuffAnim();
                }
            }
        }
    }

    void RemoveTargetBuffHud(UUserWidget BuffWidget)
    {
        ListBuff.RemoveEntry(BuffWidget);
        Log(n"PlayerBuffList_Remove", " " );
    }

    //控制角色变化[复活]，清空现有Buff展示
    UFUNCTION()
    void OnPossessedPawnChanged(APawn OldPawn, APawn NewPawn)
    {
        TArray<UUserWidget> BuffsList = ListBuff.GetAllEntries();
        for(auto buff : BuffsList)
        {
            ListBuff.RemoveEntry(buff);
        }
    }

    void OnBufflistChanged()
    {
        UWidget FindParentWidget = CommonUI::FindParentWidgetOfType(this, UNeonCombatHUDLayout_as);
        UNeonCombatHUDLayout_as FindParentCombatHUD = Cast<UNeonCombatHUDLayout_as>(FindParentWidget);
        if(nullptr == FindParentCombatHUD) return;
        FindParentCombatHUD.SetIsShowCombat(true);
    }

    void SetBuffPercent(float Percent)
    {
        TArray<UUserWidget> BuffsList = ListBuff.GetAllEntries();
        for(auto buff : BuffsList)
        {
            UNeonCombatHUDBuff_as BuffIcon = Cast<UNeonCombatHUDBuff_as>(buff);
            BuffIcon.ProgressBar.SetPercent(Percent);
        }
    }
}