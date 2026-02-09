UCLASS(Meta = (DisplayName = "检测与任务Actor最近玩家距离", Category = "任务系统|条件|玩家"))
class USTC_CheckPlayerDistance : USTC_TaskConditionBase
{
    UPROPERTY(EditAnywhere, Category = "Parameter", DisplayName = "比较操作符")
	EGenericAICheck Operator = EGenericAICheck::Equal;

    UPROPERTY(DisplayName = "检测距离")
    int32 Distance;

    UFUNCTION(BlueprintOverride)
    bool TestCondition() const
    {
        float MinDistance = BIG_NUMBER;
        TArray<ALyraPlayerController> PcList = Neon::FindAllPCList(GetTaskContextActor());
        for(auto KeyValue : PcList)
        {
            AActor Character = KeyValue.GetControlledPawn();
            if(Character != nullptr)
            {
                FVector PcLoction = Character.GetActorLocation();
                if(GetTaskContextActor() != nullptr)
                {
                    FVector ActorLocation = GetTaskContextActor().GetActorLocation();
                    float Dis = ActorLocation.Distance(PcLoction)/100;
                    if(Dis <= MinDistance)
                    {
                        MinDistance = Dis;
                    }
                }
            }
        }

        switch (Operator)
        {
            case EGenericAICheck::Equal:
                return Math::Abs(MinDistance - Distance) <= 0.01;
            case EGenericAICheck::Less:
                return MinDistance < Distance;
            case EGenericAICheck::LessOrEqual:
                return MinDistance <= Distance;
            case EGenericAICheck::Greater:
                return MinDistance > Distance;
            case EGenericAICheck::GreaterOrEqual:
                return MinDistance >= Distance;
            case EGenericAICheck::IsTrue:
                return true;
            default:
                break;
        }

        return false;
    }

    UFUNCTION(BlueprintOverride)
    FText GetDescription(EStateTreeNodeFormatting Formatting) const
    {
        return FText::FromString((bInvert ? "Invert " : "") + "检测与任务Actor最近玩家距离");
    }
}