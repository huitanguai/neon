//防御圈表
struct FSurviveCircleDesc
{
    //ID
    UPROPERTY()
    int32 CircleID = 0;

    //蓝图样式
    UPROPERTY()
    TSubclassOf<ASurviveCircle> SurviveCircleClass;

    //防御圈半径
    UPROPERTY()
    int32 CircleLen;

    //出防御圈重置时间
    UPROPERTY()
    int32 ResetOutTime;

    // //招怪
    // UPROPERTY()
    // int32 CallMonster;

    // //防御招怪器步骤
    // UPROPERTY()
    // TArray<FTaskDefAIFlowStep> TaskDefAIFlowList;

    //控制台暂停时间
    UPROPERTY()
    TArray<FTaskDefInteractionStep> TaskDefInteractionList;

    //音效
    UPROPERTY()
    TArray<FTaskDefAudioStep> TaskDefAudioList;
};

struct FTaskDefAIFlowStep
{
    // 0-100
    UPROPERTY()
    int32 RateStep;
    // 不需填写 false
    bool bHasDone = false;
}

struct FTaskDefInteractionStep
{
    // 0-100
    UPROPERTY()
    int32 MinRateStep;

    // 0-100
    UPROPERTY()
    int32 MaxRateStep;

    //子目标信息 
    UPROPERTY()
    FTargetParam TargetParam;

    // 不需填写 false
    bool bHasDone = false;

    bool bSatrtSubNode = false;

    bool bTimeStop = false;

    // 不需填写 随机值
    int32 RealRateStep;
    
}

struct FTaskDefAudioStep
{
    // 0-100
    UPROPERTY()
    int32 RateStep;

    //音效
    UPROPERTY()
    TObjectPtr<UAkAudioEvent> AudioEvent;
    
    // 不需填写 false
    bool bHasDone = false;
}