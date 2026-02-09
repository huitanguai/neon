
UCLASS(meta = (DisplayName = "停止移动"))
class UInteractAbilityAction_StopMovement : UInteractAbilityActionBase
{
    UFUNCTION(BlueprintOverride)
    void StartActionAs(ULyraGameplayAbility Ability)
    {

        // if(!Ability.HasAuthority())
        // {
        //     return;
        // }

        ENetMode NetMode = Ability.GetWorld().GetNetMode();
        if(NetMode == ENetMode::NM_DedicatedServer)
        {
            return;
        }
        
        ALyraCharacter LyraCharacter = Cast<ALyraCharacter>(Ability.GetAvatarActorFromActorInfo());
        if(nullptr == LyraCharacter)
        {
            return;
        }
        
        UNeonCharacterMovementComponentBase NMoveComp = Cast<UNeonCharacterMovementComponentBase>(LyraCharacter.GetMovementComponent());

        if(nullptr == NMoveComp)
        {
            return;
        }
        NMoveComp.ForceStopMovement();
    }

};