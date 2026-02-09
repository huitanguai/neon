UCLASS(meta = (DisplayName = "道具能否放进背包")) 
class UInteractCondition_ItemCanPutInBag_as : UInteractConditionBase
{
    UFUNCTION(BlueprintOverride)
    bool VerifyConditionAs(ANeonItemInteractBase ItemInteract, ALyraCharacter Character)
    {
        ANeonItemInteract ItemInteractPtr = Cast<ANeonItemInteract>(ItemInteract);
        if (nullptr == ItemInteractPtr) return false;
        auto _World = FAngelscriptGameThreadScopeWorldContext(ItemInteractPtr.GetWorld());
        UBackpackComponent BackpackComponent = BagUtil::GetBackpackComponent(Character.GetLyraPlayerState());
        int32 curItemID = ItemInteractPtr.GetID();
        EItemSourceType SourceType = BackpackComponent.GetCorrectionItemSourceType(curItemID, EItemSourceType::Type_Bag );
        if(!BackpackComponent.IsCanPutInBackpack(curItemID, SourceType))
        {
            ClientGameUitls::ShowCommonTips(NeonL10N::GetCodeText("Mesg_CantPutInBag"));
            return false;
        }
        return true;
    }
};