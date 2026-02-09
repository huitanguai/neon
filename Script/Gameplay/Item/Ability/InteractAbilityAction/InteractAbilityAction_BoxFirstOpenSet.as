UCLASS(meta = (DisplayName = "第一次开宝箱设置宝箱属性"))
class UInteractAbilityAction_BoxFirstOpenSet : UInteractAbilityActionBase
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

    void DoPrivateBoxContainSet(ULyraGameplayAbility Ability, UBoxLootPersonalComponent_as PersonalComponent)
    {
        ALyraCharacter Character = Ability.GetLyraCharacterFromActorInfo();
        if(nullptr == Character)
        {
            return;
        }
        ALyraPlayerState LPlayerState = Character.GetLyraPlayerState();
        if(nullptr == LPlayerState)
        {
            return;
        }
        PersonalComponent.SetRandomSpawnItemIDList(LPlayerState.GetPlayerUID());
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
       ANeonBoxContain_as BoxContain = Cast<ANeonBoxContain_as>(InteractItem);
        if(nullptr != BoxContain)
        {

        }
        
    }
    

    void StartSetNotClientProperty(ULyraGameplayAbility Ability, ANeonItemInteractBase InteractItem)
    {
        ANeonBoxContain_as BoxContain = Cast<ANeonBoxContain_as>(InteractItem);
        if(nullptr == BoxContain)
        {
            return;
        }
        UBoxLootCommonComponent_as BoxCommonComponent = Cast<UBoxLootCommonComponent_as>(BoxContain.GetBoxLootComponent());
        if(nullptr != BoxCommonComponent)
        {
            BoxCommonComponent.SetbOpening(true);
            ALyraCharacter LyraCharacter = Ability.GetLyraCharacterFromActorInfo();
            if(nullptr != LyraCharacter  && nullptr != LyraCharacter.GetLyraPlayerState())
            {
                BoxCommonComponent.SetOpeningPlayerUID(LyraCharacter.GetLyraPlayerState().GetPlayerUID());
            }
        }
        UBoxLootPersonalComponent_as PersonalComponent = Cast<UBoxLootPersonalComponent_as>(BoxContain.GetBoxLootComponent());
        if(nullptr != PersonalComponent)
        {
            DoPrivateBoxContainSet(Ability, PersonalComponent);            
        }
    }

    void EndSetNotServerProperty(ULyraGameplayAbility Ability, ANeonItemInteractBase InteractItem)
    {
        // ANeonBoxContainShared_as BoxContainShared = Cast<ANeonBoxContainShared_as>(InteractItem);
        // if(nullptr != BoxContainShared)
        // {
        //     BoxContainShared.SetOpeningPlayerUID(-1);
        // }
    }
    

    void EndSetNotClientProperty(ULyraGameplayAbility Ability, ANeonItemInteractBase InteractItem)
    {
        ANeonBoxContain_as BoxContain = Cast<ANeonBoxContain_as>(InteractItem);
        if(nullptr == BoxContain)
        {
            return;
        }
        UBoxLootCommonComponent_as BoxCommonComponent = Cast<UBoxLootCommonComponent_as>(BoxContain.GetBoxLootComponent());
        if(nullptr != BoxCommonComponent)
        {
            BoxCommonComponent.SetbOpening(false);
        }
    }
}