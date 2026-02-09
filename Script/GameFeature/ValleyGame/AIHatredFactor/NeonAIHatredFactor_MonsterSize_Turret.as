UENUM()
enum ETargetSizePriority{
    //优先攻击体型为大型及以上的怪物
    PreferLarge,
    //优先攻击体型为中型及以下的怪物
    PreferMediumSmall,
    //不区分体型
    PreferAny
}


UCLASS()
class UNeonAIHatredFactor_MonsterSize_Turret : UNeonAIHatredFactorUnSenseBase{
    UFUNCTION(BlueprintOverride)
    float32 InternalCalculateScore(FNeonAIHatredScoreContext ScoreContext) const
    {
        float32 NewScore = ScoreContext.LastFactorScore;
        

        return NewScore;
    }


    UPROPERTY(DisplayName = "优先攻击目标体型",Category = "HatredFactor_MonsterSize_Turret")
    ETargetSizePriority PreferType = ETargetSizePriority::PreferAny;

}