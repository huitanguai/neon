UCLASS(meta = (DisplayName = "LOD Change Detection", Category = "NeonAI|StateManage"))
class UNeonAIStateManageTask_LODChangeDetection : UNeonAIStateTreeTaskBlueprintBase
{
    UPROPERTY(EditAnywhere, Category = "Context")
    ANeonAICharacter AICharacter;

    // 记录本次的MassLOD
    UPROPERTY(Category = "Output")
    int32 RecordMassLOD = -1;

    UFUNCTION(BlueprintOverride)
    void LatentEnterState(FStateTreeTransitionResult Transition)
    {
        if (IsValid(AICharacter))
        {
            RecordMassLOD = AICharacter.GetMassLOD();
        }
    }
}