UCLASS()
class UNeonAIHatredFactor_Angle_Turret : UNeonAIHatredFactorUnSenseBase{

    UFUNCTION(BlueprintOverride)
    float32 InternalCalculateScore(FNeonAIHatredScoreContext ScoreContext) const
    {
        float32 NewScore = ScoreContext.LastFactorScore;
        if(IsValid(ScoreContext.TargetActor.Get())){
            if(IsValid(AngleToHatredCurve)){
                float Angle = CalculateAngleDegree(ScoreContext);
                NewScore = Math::Max(0.0f,AngleToHatredCurve.GetFloatValue(Angle)) * 100;
                Warning("Current Angle Score:" + Angle);
            }else{
                Warning("UNeonAIHatredFactor_Angle::InternalCalculateScore_Implementation: AngleCurve is invalid!");
            }
        }
       
        return NewScore;
    }


    UFUNCTION()
    float CalculateAngleDegree(FNeonAIHatredScoreContext ScoreContext) const{
        float NewDegree = 180.0f;
        
        if(!IsValid(ScoreContext.TargetActor.Get()) || !ScoreContext.HatredComponent.IsValid() || !IsValid(ScoreContext.HatredComponent.Get().GetOwner())){
           Warning("UNeonAIHatredFactor_Angle::CalculateAngleDegree: ScoreContext is invalid!");
            return NewDegree;
        }

        AAIController Turret_Controller = Cast<AAIController>(ScoreContext.HatredComponent.Get().GetOwner()); 
        if(!IsValid(Turret_Controller)){
            return NewDegree;
        }
        ATaskCannon Turret_Instance = Cast<ATaskCannon>(Turret_Controller.GetControlledPawn());
        if(!IsValid(Turret_Instance)){
           Warning("UNeonAIHatredFactor_Angle::CalculateAngleDegree: Cast failed!");
            return NewDegree;
        }

        FVector Vector1 = ScoreContext.TargetActor.Get().GetActorLocation() - Turret_Instance.GetActorLocation();
        Vector1 = Vector1.GetSafeNormal();
        FVector Vector2 = Turret_Instance.GetCurRotator().GetForwardVector();
        Vector2 = Vector2.GetSafeNormal();
        if(Vector1.IsNearlyZero() || Vector2.IsNearlyZero()){
            return 0.0f;
        }
        
        float TwoVectorCos = Math::Clamp(Vector1.DotProduct(Vector2),-1.0f,1.0f);
        NewDegree = Math::RadiansToDegrees(Math::Acos(TwoVectorCos));


        return  NewDegree;
    }   
    
    UPROPERTY(DisplayName = "角度-仇恨分数曲线", Category = "HatredFactor_Angle")
    UCurveFloat AngleToHatredCurve = nullptr;



    
}