UCLASS(meta = (DisplayName = "宝箱打开时设置属性"))
class UInteractAbilityAction_BoxOpeningSet : UInteractAbilityActionBase
{

    UFUNCTION(BlueprintOverride)
    void StartActionAs(ULyraGameplayAbility Ability)
    {

        // if(!Ability.HasAuthority())
        // {
        //     return;
        // }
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
        ENetMode NetMode = Ability.GetWorld().GetNetMode();
        if(NetMode != ENetMode::NM_Client)
        {
            StartSetNotClientProperty(Ability, InteractItem);
        }
        if(NetMode != ENetMode::NM_DedicatedServer)
        {
            StartSetNotServerProperty(Ability, InteractItem);
        }
    }

    UFUNCTION(BlueprintOverride)
    void EndActionAs(ULyraGameplayAbility Ability, bool bReplicateEndAbility, bool bWasCancelled)
    {
        // if(!Ability.HasAuthority())
        // {
        //     return;
        // }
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

        ENetMode NetMode = Ability.GetWorld().GetNetMode();
        if(NetMode != ENetMode::NM_Client)
        {
            EndSetNotClientProperty(Ability, InteractItem);
        }
        if(NetMode != ENetMode::NM_DedicatedServer)
        {
            EndSetNotServerProperty(Ability, InteractItem);
        }

    }


    void StartSetNotServerProperty(ULyraGameplayAbility Ability, ANeonItemInteractBase InteractItem)
    {

    }
    

    void StartSetNotClientProperty(ULyraGameplayAbility Ability, ANeonItemInteractBase InteractItem)
    {
        ANeonBoxContain_as BoxContain = Cast<ANeonBoxContain_as>(InteractItem);
        if(nullptr == BoxContain)
        {
            return;
        }
        UBoxLootCommonComponent_as BoxCommonComponent = Cast<UBoxLootCommonComponent_as>(BoxContain.GetBoxLootComponent());
        ALyraCharacter LyraCharacter = Ability.GetLyraCharacterFromActorInfo();
        if(nullptr != BoxCommonComponent && nullptr != LyraCharacter  && nullptr != LyraCharacter.GetLyraPlayerState())
        {
            BoxCommonComponent.SetOpeningPlayerUID(LyraCharacter.GetLyraPlayerState().GetPlayerUID());
        }
    }

    void EndSetNotServerProperty(ULyraGameplayAbility Ability, ANeonItemInteractBase InteractItem)
    {

    }
    

    void EndSetNotClientProperty(ULyraGameplayAbility Ability, ANeonItemInteractBase InteractItem)
    {
        ANeonBoxContain_as BoxContain = Cast<ANeonBoxContain_as>(InteractItem);
        if(nullptr != BoxContain)
        {
            UBoxLootCommonComponent_as BoxCommonComponent = Cast<UBoxLootCommonComponent_as>(BoxContain.GetBoxLootComponent());
            if(nullptr != BoxCommonComponent)
            {
                BoxCommonComponent.SetOpeningPlayerUID(-1);
            }
            
        }
    }
}