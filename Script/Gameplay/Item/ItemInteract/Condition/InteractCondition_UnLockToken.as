
UCLASS(meta = (DisplayName = "是否拥有钥匙卡")) 
class UInteractCondition_UnLockToken_AS : UInteractConditionBase //解锁条件，是否拥有钥匙卡
{
    UPROPERTY()
    int32 ItemId;//钥匙卡物品Id

    UFUNCTION(BlueprintOverride)
    bool VerifyConditionAs(ANeonItemInteractBase ItemInteract, ALyraCharacter Character)
    {
        if(Character == nullptr) return false;
        if(ItemId == 0)
        {
            Error(f"UInteractCondition_UnLockToken Has not Config ItemId=0");
            return false;
        }

        UNeonBackpackComponent BackpackComponent = Character.GetBackpackComponent();
        if(BackpackComponent !=nullptr)
        {
            int32 ItemNum = BackpackComponent.GetTotalQuantityByItemID(ItemId, EItemSourceType::None);
            return ItemNum > 0;
        }

        return false;
    }
}