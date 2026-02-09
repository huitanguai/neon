UCLASS()
class UNeonAIHatredFactor_Distance_Turret : UNeonAIHatredFactorUnSenseBase{
    
    //计算当前仇恨因子计算的到的分数。
    UFUNCTION(BlueprintOverride)
    float32 InternalCalculateScore(FNeonAIHatredScoreContext ScoreContext) const
    {
        float32 NewScore = ScoreContext.LastFactorScore;
        if(IsValid(ScoreContext.TargetActor.Get())){
            if(IsValid(DistanceToHatredCurve)){
                float DistanceScale = CalculateDistanceScale(ScoreContext);
                if(DistanceScale < 0.0f){
                    return NewScore;
                }
                NewScore = Math::Max(0.0f,DistanceToHatredCurve.GetFloatValue(DistanceScale)) * 100;
                Warning("Current Distance Score:" + NewScore);
            }else{
                Warning("UNeonAIHatredFactor_Distance::InternalCalculateScore_Implementation: DistanceCurve is invaild!");
            }
        }
        return NewScore;
    }

    //计算当前炮塔和敌人距离和炮塔攻击范围的比值
    UFUNCTION()
    float CalculateDistanceScale(FNeonAIHatredScoreContext ScoreContext) const
    {
        float NewDistanceScale = -1.0f;
        if(!IsValid(ScoreContext.TargetActor.Get()) || !ScoreContext.HatredComponent.IsValid() || !IsValid(ScoreContext.HatredComponent.Get().GetOwner())){
            Warning("UNeonAIHatredFactor_Distance::CalculateDistanceScale: ScoreContext is invaild!");
            return NewDistanceScale;
        }

        AAIController Turret_Controller = Cast<AAIController>(ScoreContext.HatredComponent.Get().GetOwner());
        if(!IsValid(Turret_Controller)){
            Warning("UNeonAIHatredFactor_Distance::CalculateDistanceScale: Cast Failed!");
            return NewDistanceScale;
        }
        ANeonAITurretBase Turret_Instance = Cast<ANeonAITurretBase>(Turret_Controller.GetControlledPawn());
        if(!IsValid(Turret_Instance)){
            Warning("UNeonAIHatredFactor_Distance::CalculateDistanceScale: Cast Failed!");
            return NewDistanceScale;
        }

        float NewDistance = 0.0f;
        if(bDistanceConsiderZ){
            NewDistance = ScoreContext.TargetActor.Get().GetActorLocation().DistXY(Turret_Instance.GetActorLocation());
        }else{
            NewDistance = ScoreContext.TargetActor.Get().GetActorLocation().Distance(Turret_Instance.GetActorLocation());
        }

        float MaxShootDistance = Turret_Instance.GetMaxShootDistance();
        if(MaxShootDistance < 0.0f){
            Warning("UNeonAIHatredFactor_Distance::CalculateDistanceScale: MaxShootDistance < 0.0f");
            return NewDistanceScale;
        }

        NewDistanceScale = NewDistance/MaxShootDistance;

        return NewDistanceScale;
    }


    UPROPERTY(DisplayName = "距离-仇恨分数曲线",Category="HatredFactor_Distance_Turret")
    UCurveFloat DistanceToHatredCurve = nullptr;
}