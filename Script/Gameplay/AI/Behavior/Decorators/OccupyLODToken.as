// 占用LOD的Token
UCLASS(meta = (DisplayName = "OccupyLODToken", Category = "NeonAI"))
class UNeonAIBTDecorator_OccupyLODToken : UNeonBTDecorator_BlueprintBase
{
    UPROPERTY(Category = "Config")
    TArray<FGameplayTag> TokenTags;
    
    UFUNCTION(BlueprintOverride)
    bool PerformConditionCheckAI(AAIController OwnerController, APawn ControlledPawn)
    {
        UNeonAILODTokenSubsystem TokenSubsystem = UNeonAILODTokenSubsystem::Get();
    
        if (!IsValid(TokenSubsystem))
        {
            return false;
        }

        ANeonAICharacter OwnerCharacter = Cast<ANeonAICharacter>(ControlledPawn);

        if (!IsValid(OwnerCharacter))
        {
            return false;
        }

        // 检查是否都可以占用Token
        for (FGameplayTag TokenTag : TokenTags)
        {   
            if (!TokenSubsystem.CanOccupyToken(TokenTag, OwnerCharacter, OwnerCharacter.GetMassLOD()))
            {
                return false;
            }
        }

        // 占用Token
        for (FGameplayTag TokenTag : TokenTags)
        {
            if (!TokenSubsystem.OccupyToken(TokenTag, OwnerCharacter, OwnerCharacter.GetMassLOD()))
            {
                check(false, f"UNeonAIBTDecorator_ChekLODToken::PerformConditionCheckAI This situation should not be sent for translation.");
                break;
            }
        }

        return true;
    }


    UFUNCTION(BlueprintOverride)
    void ExecutionFinishAI(AAIController OwnerController, APawn ControlledPawn,  EBTNodeResult NodeResult)
    {
        UNeonAILODTokenSubsystem TokenSubsystem = UNeonAILODTokenSubsystem::Get();

        if (!IsValid(TokenSubsystem))
        {
            return;
        }

        // 释放占用Token
        for (FGameplayTag TokenTag : TokenTags)
        {
            TokenSubsystem.ReleaseTokenByActor(ControlledPawn, TokenTag);
        }
    }
}