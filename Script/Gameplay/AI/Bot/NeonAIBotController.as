class AScriptNeonAIBotController : ANeonAIBotControllerBase
{
    access Internal = private;
    access Bot = private, AScriptNeonAIBotCharacter;

    UPROPERTY(DefaultComponent)
    UScriptNeonAIBotRespawnComponent BotRespawnComponent;

    // 该组件已移至LyraPlayerState上
    // UPROPERTY(DefaultComponent)
    // UScriptNeonAIBotInventoryManagerComponent InventoryManagerComponent;

    UPROPERTY(DefaultComponent)
    ULyraWeaponStateComponent WeaponStateComponent;

    UPROPERTY(DefaultComponent)
    UNeonSkillBarComponent SkillBarComponent;

    UPROPERTY(DefaultComponent)
    UNeonBackpackComponent BackpackComponent;
    
    UFUNCTION(BlueprintOverride)
    void BeginPlay()
    {
        QuickBarComponent = GetComponentByClass(ULyraQuickBarComponent);
        Log(f"{GetName()} AScriptNeonAIBotController BeginPlay");
    }

    access:Bot
    bool SwitchActiveQuickBarSlot(int32 SlotIndex)
    {
        if (SlotIndex >= 0 && IsValid(QuickBarComponent.Get()))
        {
            int32 ActiveSlotIndex = QuickBarComponent.Get().GetActiveSlotIndex();
            if (ActiveSlotIndex != SlotIndex)
            {
                auto Slots = QuickBarComponent.Get().GetSlots();
                if (Slots.Num() > SlotIndex)
                {
                    ULyraEquipmentManagerComponent EquipmentManagerComponent = GetEquipmentManagerComponent();
                    if (IsValid(EquipmentManagerComponent))
                    {
                        auto Instance = EquipmentManagerComponent.GetBarEquipmentIntance(QuickBarComponent.Get(), SlotIndex);
                        if (IsValid(Instance))
                        {
                            Log(f"{GetName()} SwitchActiveQuickBarSlot SlotIndex={SlotIndex} OldSlotIndex={ActiveSlotIndex}");
                            ENeonEquipmentStackID StackID = ENeonEquipmentStackID::MainHand;
                            ENeonEquipmentStackSource Source = ENeonEquipmentStackSource::QuickBar;
                            auto ResultInstance = EquipmentManagerComponent.BotPushEquipment(StackID, Source, QuickBarComponent.Get(), SlotIndex, Slots[SlotIndex], Instance);
                            return IsValid(ResultInstance);
                        }
                    }
                }
            }
        }
        return false;
    }

    access:Bot
    void InitInventoryOnSpawn()
    {
        BotRespawnComponent.InitInventoryOnPossessed();
        Log(f"{GetName()} InitInventoryOnSpawn");
    }

    access:Internal
    ULyraEquipmentManagerComponent GetEquipmentManagerComponent()
    {
        AScriptNeonAIBotCharacter BotCharacter = Cast<AScriptNeonAIBotCharacter>(GetControlledPawn());
        if (IsValid(BotCharacter))
        {
            return BotCharacter.EquipmentManagerComponent;
        }

        if (IsValid(GetControlledPawn()))
        {
            return GetControlledPawn().GetComponentByClass(ULyraEquipmentManagerComponent);
        }

        return nullptr;

    }

    UPROPERTY(Transient)
    TObjectPtr<ULyraQuickBarComponent> QuickBarComponent;

    // access:Internal
    // bool bInitInventoryOnSpawn = false;
};