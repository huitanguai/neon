UCLASS(meta = (DisplayName = "是否有救援")) 
class UInteractCondition_HasRescue : UInteractConditionBase
{
    UFUNCTION(BlueprintOverride)
    bool VerifyConditionAs(ANeonItemInteractBase ItemInteract, ALyraCharacter Character)
    {
        if(nullptr ==  Character) return false;
        ULyraHealthComponent HealthComponent = Character.GetHealthComponent();
        if(nullptr ==  HealthComponent) return false;
        ULyraHealthComponent RescueTargetealthComponent = HealthComponent.GetLocalRescueTarget();
        if(nullptr != RescueTargetealthComponent)
        {
            return false;
        }
        return true;
    }
};