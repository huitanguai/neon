class AScriptNeonAIBotCharacter : ANeonAIBotCharacterBase
{
    access Bot = private, AScriptNeonAIBotController;
    access Internal = private;

    UPROPERTY(DefaultComponent)
    ULyraEquipmentManagerComponent EquipmentManagerComponent;

    UPROPERTY(DefaultComponent)
    UScriptNeonAIBotWeaponStateComponent WeaponStateComponent;

    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    bool bAutoStartLogicAfterPossessed = true;

    // 是否自动初始化物品
    UPROPERTY(EditAnywhere, BlueprintReadOnly, DisplayName = "是否自动初始化物品")
    bool bAutoInitInventoryOnPossessed = true;

    UFUNCTION(BlueprintOverride)
    void Possessed(AController NewController)
    {
        BotController = Cast<AScriptNeonAIBotController>(NewController);
        Log(f"AScriptNeonAIBotCharacter::Possessed BotController={NewController.GetName()}");
        if(IsValid(BotController.Get()))
        {
            System::SetTimerForNextTick(this, "PostPossessed"); // 确保Controller与Pawn关联成功
        }
    }

    UFUNCTION(BlueprintOverride)
    void Unpossessed(AController OldController)
    {
        if (!ensure(OldController == BotController.Get()))
        {
            Error(f"{GetName()} OldController is not equal to BotController");
        }
        Log(f"AScriptNeonAIBotCharacter::Unpossessed OldController={OldController.GetName()}");
        BotController = nullptr;
    }

    access:Internal
    UFUNCTION()
    void PostPossessed()
    {
        if(IsValid(BotController.Get()))
        {
            if (IsValid(BotController.Get().BotRespawnComponent))
            {
                if (bAutoInitInventoryOnPossessed)
                {
                    BotController.Get().InitInventoryOnSpawn();
                    BotController.Get().SwitchActiveQuickBarSlot(0);
                }
                if (bAutoStartLogicAfterPossessed && IsValid(BotController.Get().BrainComponent))
                {
                    BotController.Get().BrainComponent.StartLogic();
                }
            }
        }
        else
        {
            Error(f"{GetName()} BotController is not found");
        }
    }

    UPROPERTY()
    TObjectPtr<AScriptNeonAIBotController> BotController;

};