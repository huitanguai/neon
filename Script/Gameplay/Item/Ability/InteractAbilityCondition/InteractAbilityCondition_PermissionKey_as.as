UCLASS(meta = (DisplayName = "是否满足授权条件"))
class UInteractAbilityCondition_PermissionKey_as : UInteractAbilityConditionBase //
{
    UFUNCTION(BlueprintOverride)
    bool VerifyConditionAs(ULyraGameplayAbility Ability)
    {
        if(Ability == nullptr) return false;

        ALyraCharacter Character = Ability.GetLyraCharacterFromActorInfo();
        if(Character ==nullptr)
        {
            return false;
        }
        UNeonGameplayAbility_Interact InteractAbility = Cast<UNeonGameplayAbility_Interact>(Ability);
        if (nullptr == InteractAbility)
        {
            return false;
        }

        int64 UID = InteractAbility.GetCurInteractItemUID();
        auto _World = FAngelscriptGameThreadScopeWorldContext(Ability.GetWorld());
        UItemManagerSubsystem ItemManagerSubsystem = UItemManagerSubsystem::Get();
        if(nullptr == ItemManagerSubsystem)
        {
           return false;
        }
        ANeonItemInteractBase InteractItem = ItemManagerSubsystem.GetInteractItemInstance(UID);
        ANeonBoxContain_as BoxContain = Cast<ANeonBoxContain_as>(InteractItem);
        if(BoxContain == nullptr)
        {
            return false;
        }

        //1.先判断Token组件是否已经解锁
        UTokenConsumptionComponent_AS TokenConsumComponent = InteractItem.GetComponentByClass(UTokenConsumptionComponent_AS);
        if(TokenConsumComponent !=nullptr && !TokenConsumComponent.GetIsLocked()) 
        {
            return true;
        }

        //2.如未解锁，判断包里是否有钥匙卡
        int32 BoxId = BoxContain.GetID();
        FBoxContainData ItemData = FBoxContainData();
        Log(f"UInteractAbilityCondition_PermissionKey_as VerifyConditionAs====BoxId:{BoxId}");
        bool HasGet = Neon::GetFBoxContainDataByID(BoxId, ItemData);
        if(!HasGet)
        {
            return false;
        }
        if(ItemData.PermissionCardId < 0)
        {
            Error(f"UInteractAbilityCondition_PermissionKey_as Has not Config PermissionCardId");
            return false;
        }

        UNeonBackpackComponent BackpackComponent = Character.GetBackpackComponent();
        if(BackpackComponent !=nullptr)
        {
            int32 ItemNum = BackpackComponent.GetTotalQuantityByItemID(ItemData.PermissionCardId, EItemSourceType::None);
            Log(f"UInteractAbilityCondition_PermissionKey_as VerifyConditionAs PermissionCardId:{ItemData.PermissionCardId} Num:{ItemNum}");
            bool bCanGetAuthorization = ItemNum > 0;
            if(bCanGetAuthorization)
            {
                ALyraCharacter LyraCharacter = Ability.GetLyraCharacterFromActorInfo();
                if(LyraCharacter !=nullptr)
                {
                    FLyraVerbMessage Message;
                    Message.Instigator = LyraCharacter;
                    Message.Target = BoxContain;
                    UGameplayMessageSubsystem::Get().BroadcastMessage(GameplayTags::Event_Interact_Box_TokenStart, Message);
                }
            }

            return ItemNum > 0;
        }

        return false;
    }


}