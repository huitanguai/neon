UCLASS(meta = (DisplayName = "Check Exit Combat", Category = "NeonAI|StateManage"))
class UNeonAIStateManageTask_CheckExitCombat : UNeonAIStateTreeTaskBlueprintBase
{
    UPROPERTY(EditAnywhere, Category = "Context")
    ANeonAICharacter AICharacter;

    UPROPERTY(NotVisible)
    TObjectPtr<UAngelscriptAbilitySystemComponent> ASC;

    // 检测退出战斗定时器
    FTimerHandle TimerHandle_OnCheckExitCombat;
    
    // 是归属领地怪物
    bool bTerritoryMonster;

    // 是归属追踪怪物
    bool bTrackMonster;

    UFUNCTION(BlueprintOverride)
    void LatentEnterState(FStateTreeTransitionResult Transition)
    {
        if (!IsValid(AICharacter))
        {
            return;
        }

        ASC = AICharacter.GetComponentByClass(UAngelscriptAbilitySystemComponent);

        if (!IsValid(ASC.Get()))
        {
            return;
        }

        bTerritoryMonster = ASC.Get().HasGameplayTag(GameplayTags::StatusTag_AI_Affiliation_TerritoryMonster);
        bTrackMonster = ASC.Get().HasGameplayTag(GameplayTags::StatusTag_AI_Affiliation_TrackMonster);

        // 目前只处理领地怪和追踪怪
        if (!(bTerritoryMonster || bTrackMonster))
        {
            return;
        }

        TimerHandle_OnCheckExitCombat = System::SetTimerByName(this, n"OnCheckExitCombat", 0.25f, true);
    }

    UFUNCTION(BlueprintOverride)
    void ExitState(FStateTreeTransitionResult Transition)
    {
        System::ClearAndInvalidateTimerHandle(TimerHandle_OnCheckExitCombat);
    }

    UFUNCTION()
    void OnCheckExitCombat()
    {
        if (bTerritoryMonster)
        {   
            // 不在领地迁移范围内退出战斗
            if (!UNeonAITerritorySubsystem::Get().InLeashTerritory(AICharacter.GetTerritoryID(), AICharacter))
            {
                FinishTask(true);
                return;
            }
        }
    }
}