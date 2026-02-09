// 矿机前侧
class AExcavatorFront:ANeonTaskItemActorBase
{
    UPROPERTY(DefaultComponent, RootComponent)
    USceneComponent DefaultSceneRoot;

    UPROPERTY(Category = "任务", DisplayName = "矿机头")
    TSoftObjectPtr<AExcavatorBit> ExcavatorBit;

    UPROPERTY(Category = "任务", DisplayName = "矿机")
    TSoftObjectPtr<AExcavator> AExcavator;

    float MaxRoll = 0;
    FRotator CurRotator;

    UFUNCTION(BlueprintOverride)
    void BeginPlay()
    {
        
    }

    UFUNCTION(BlueprintOverride)
    void EndPlay(EEndPlayReason EndPlayReason)
    {
        
    }

    UFUNCTION(BlueprintOverride)
	void OnStateChanged()
	{
        ETaskItemState CurSate = GetTaskItemState();
        switch(CurSate)
        {
            case ETaskItemState::State1:
                break;
            case ETaskItemState::State2:// 运行
                CurRotator = this.GetActorRelativeRotation();
                break;
            case ETaskItemState::State3://停止
                ExcavatorBit.Get().SetTaskItemState(ETaskItemState::State4);
                break;
            default :
                Log("AExcavatorBit::OnStateChanged : unknown state!");
                break;
        }
	}

    UFUNCTION(BlueprintOverride)
    void Tick(float DeltaSeconds)
    {
        if(GetTaskItemState() == ETaskItemState::State2)
        {
            int64 OverlapBloodNoduleTime = ExcavatorBit.Get().OverlapBloodNoduleTime;
            if(OverlapBloodNoduleTime == 0)
            {
                float CurRoll = NormalizeAngle(CurRotator.Roll);

                if(CurRoll < MaxRoll)
                {
                    CurRoll = CurRoll + 0.1;
                }else
                {
                    SetTaskItemState(ETaskItemState::State3);
                }
                CurRotator = FRotator(CurRotator.Pitch ,CurRotator.Yaw,CurRoll);
                this.SetActorRelativeRotation(CurRotator);
                AExcavator.Get().RefreshLinePoint();
            }
        }
        
        
    }

    //归一化到[-180, 180]
    float NormalizeAngle(float Angle)
    {
        float BackData = Angle;
        if(Angle > 180)
        {
            BackData = Angle - 360;
        }
        return BackData;
    }
}