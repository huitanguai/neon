
UCLASS(meta = (DisplayName = "清除箱子临时的优先的能力ID"))
class UInteractAbilityAction_ClearBoxTempPriorityAbilityID : UInteractAbilityActionBase
{   
    UFUNCTION(BlueprintOverride)
    void EndActionAs(ULyraGameplayAbility Ability, bool bReplicateEndAbility, bool bWasCancelled)
    {
        Log(f"UInteractAbilityAction_ClearBoxTempPriorityAbilityID {bWasCancelled}");
        if(bWasCancelled)
        {
            return;
        }

        ENetMode NetMode = Ability.GetWorld().GetNetMode();
        if(NetMode == ENetMode::NM_Client)
        {
            return;
        }

        UNeonGameplayAbility_Interact InteractAbility = Cast<UNeonGameplayAbility_Interact>(Ability);
        if (nullptr == InteractAbility)
        {
            return;
        }

        int64 UID = InteractAbility.GetCurInteractItemUID();
        auto _World = FAngelscriptGameThreadScopeWorldContext(Ability.GetWorld());
        
        UItemManagerSubsystem ItemManagerSubsystem = UItemManagerSubsystem::Get();
        if(nullptr == ItemManagerSubsystem)
        {
           return;
        }
        ANeonItemInteractBase InteractItem = ItemManagerSubsystem.GetInteractItemInstance(UID);
        if(nullptr == InteractItem) return;

        ANeonBoxContain_as BoxContain = Cast<ANeonBoxContain_as>(InteractItem);
        if(nullptr == BoxContain) return;
        UBoxLootComponent_as BoxLootComp =  BoxContain.GetBoxLootComponent();
        if(nullptr == BoxLootComp) return;

        //箱子的Token组件是否解锁
        UTokenConsumptionComponent_AS TokenConsumComponent = BoxContain.GetComponentByClass(UTokenConsumptionComponent_AS);
        if(nullptr == TokenConsumComponent) return;
        
        bool bIsLocked = TokenConsumComponent.GetIsLocked();
        if(bIsLocked) return;

        BoxLootComp.SetTempPriorityInteractAbilityID(-1);
    }
};