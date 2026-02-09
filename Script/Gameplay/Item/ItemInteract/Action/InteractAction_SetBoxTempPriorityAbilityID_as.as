
UCLASS(meta = (DisplayName = "设置箱子临时的优先的能力ID"))
class UInteractAction_SetBoxTempPriorityAbilityID_as : UInteractActionBase
{   
    UPROPERTY()
    int32 PriorityAbilityID = -1;

    UFUNCTION(BlueprintOverride)
    void InitAs(ANeonItemInteractBase ItemInteract)
    {
        if(nullptr == ItemInteract) return;
        ANeonBoxContain_as BoxContain = Cast<ANeonBoxContain_as>(ItemInteract);
        if(nullptr == BoxContain) return;
        UBoxLootComponent_as BoxLootComp =  BoxContain.GetBoxLootComponent();
        if(nullptr == BoxLootComp) return;
        BoxLootComp.SetTempPriorityInteractAbilityID(PriorityAbilityID);
    }
};