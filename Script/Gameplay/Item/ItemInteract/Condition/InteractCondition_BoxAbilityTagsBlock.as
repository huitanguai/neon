UCLASS(meta = (DisplayName = "Tag阻挡条件"))
class UInteractCondition_BoxAbilityTagsBlock : UInteractConditionBase
{
	UPROPERTY()
	FGameplayTag CustomAssetTag;

    UFUNCTION(BlueprintOverride)
    bool VerifyConditionAs(ANeonItemInteractBase ItemInteract, ALyraCharacter Character)
    {
        /*
        FGameplayTag CustomTag;
        GetCAbilityCustomAssetTag(ItemInteract, Character, CustomTag);
        if(!CustomTag.IsValid())
        {
            return true;
        }
        */
        if(!CustomAssetTag.IsValid())
        {
            return true;
        }
        return !Neon::CustomCheckAbilityTagsBlocked(Character, CustomAssetTag);
    }

    /*
    void GetCAbilityCustomAssetTag(ANeonItemInteractBase ItemInteract, ALyraCharacter Character, FGameplayTag & OutTag)
    {   
        ANeonBoxContain_as BoxContain =Cast<ANeonBoxContain_as>(ItemInteract);
        if(nullptr == BoxContain) return;
        const UNeonItemGlobalGameSetting ItemGlobalGameSetting = UNeonItemGlobalGameSetting.GetDefaultObject();
        if(nullptr == ItemGlobalGameSetting)
        {
            Log(f"UInteractCondition_BoxAbilityTagsBlock::GetCAbilityCustomAssetTag ItemGlobalGameSetting Is Null!!!!");
            return;
        }
        const UGameplayAbility Ability =  Neon::FindInteractAbilityCDOByAssetTag(Character, ItemGlobalGameSetting.Ability_Interact_Base);
        if(nullptr == Ability) return;
        const UNeonGameplayAbility_Interact InteractAbility = Cast<UNeonGameplayAbility_Interact>(Ability);
        if(nullptr == InteractAbility) return;
        if(nullptr == InteractAbility.InteractAbilityActionDefinition) return;
        UInteractAbilityActionDefinition InteractAbilityDefinition = InteractAbility.InteractAbilityActionDefinition.GetDefaultObject();
        if(nullptr == InteractAbilityDefinition) return;
        UBoxLootComponent_as BoxLootComponent = BoxContain.GetBoxLootComponent();
        int32 CurInteractAbilityID = 0;
        if(nullptr != BoxLootComponent)
        {
            CurInteractAbilityID = BoxLootComponent.GetCurInteractAbilityID(Character);
        }
      
        if(!InteractAbilityDefinition.Actions.Contains(CurInteractAbilityID))
        {
            Log(f"UInteractCondition_BoxAbilityTagsBlock::GetCAbilityCustomAssetTag InteractAbilityDefinition not Have CurInteractAbilityID : {CurInteractAbilityID}");
            return;
        }
        for(auto i : InteractAbilityDefinition.Actions[CurInteractAbilityID].Get().ConditionList)
        {
            if(nullptr == i.Get()) continue;
            UInteractAbilityCondition_LabelConditionTag InteractAbilityCondition = Cast<UInteractAbilityCondition_LabelConditionTag>(i.Get());
            if(nullptr == InteractAbilityCondition) continue;
            OutTag = InteractAbilityCondition.AbilityCustomAssetTag;
            return;
        }
    }
    */
};