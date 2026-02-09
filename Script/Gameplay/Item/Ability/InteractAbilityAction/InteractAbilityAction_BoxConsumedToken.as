UCLASS(meta = (DisplayName = "箱子消耗Token更新数据"))
class UInteractAbilityAction_BoxConsumedToken : UInteractAbilityActionBase
{
    UFUNCTION(BlueprintOverride)
    void EndActionAs(ULyraGameplayAbility Ability, bool bReplicateEndAbility, bool bWasCancelled)
    {
        if(bWasCancelled) return;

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

        ALyraCharacter LyraCharacter = Ability.GetLyraCharacterFromActorInfo();
        if(nullptr == LyraCharacter) return;

        ENetMode NetMode = Ability.GetWorld().GetNetMode();
        if(NetMode == ENetMode::NM_DedicatedServer)
        {
            EndAction_Server(LyraCharacter, InteractItem);
        }
        else if(NetMode == ENetMode::NM_Client)
        {
            EndAction_Client(LyraCharacter);
        }
    }

    void EndAction_Client(ALyraCharacter InCharacter)
    {
        //授权结束，刷新UI
        FLyraVerbMessage Message;
		Message.Instigator = InCharacter;
        UGameplayMessageSubsystem::Get().BroadcastMessage(GameplayTags::Event_Interact_Box_TokenEnd, Message);
    }

    void EndAction_Server(ALyraCharacter LyraCharacter, ANeonItemInteractBase InteractItem)
    {
        UTokenConsumptionComponent_AS TokenConsumComponent = InteractItem.GetComponentByClass(UTokenConsumptionComponent_AS);
        if(TokenConsumComponent !=nullptr)
        {
            TokenConsumComponent.AttemptUnlockToConsume(LyraCharacter);
        }
    }
}