UCLASS(Meta = (DisplayName = "播放多个音效", Category = "任务系统|通用任务|音频"))
class USTT_TaskListAudio :USTT_TaskBase
{

    //音效队列
    UPROPERTY()
    TArray<FTaskAudioEventStep> AudioEventList;

    UPROPERTY(Category = "Input", DisplayName = "绑定进度")
    int32 CurProgressNum = 0;

    UPROPERTY(DisplayName = "监听器-进度变更")
    FStateTreeDelegateListener ProgressChangeListener;

    FGameplayMessageListenerHandle AudioHandle;
    

    UFUNCTION(BlueprintOverride)
    void LatentEnterState(FStateTreeTransitionResult Transition)
    {
        Log(n"LogStateTree", "STT_TaskListAudio::LatentEnterState");
        Super::LatentEnterState(Transition);
        FStateTreeDynamicDelegate DynDelegate1;
        DynDelegate1.BindUFunction(this, FName("TaskInfoUpdate_ST"));
        BindDelegate(ProgressChangeListener, DynDelegate1);
        TaskInfoUpdate_ST();
    }


    UFUNCTION()
    void TaskInfoUpdate_ST()
    {
        if(!AudioEventList.IsEmpty())
        {
            int32 Param1 = CurProgressNum;
            for(int32 i = 0 ; i < AudioEventList.Num();i++)
            {
                FTaskAudioEventStep& TaskAudioEventStep = AudioEventList[i];
                
                if(!TaskAudioEventStep.bHasDone && Param1 >= TaskAudioEventStep.IntParam1)
                {
                    UTaskGameStateComponent_ST TaskGameStateComponent = TaskUtil_ST::GetTaskGameStateComponent();

                    if(TaskGameStateComponent != nullptr)
                    {
                        TaskGameStateComponent.PlaySoundEvent_NetMulticast(TaskAudioEventStep.AudioEvent.ToSoftObjectPath().ToString());
                    }
                    TaskAudioEventStep.bHasDone = true;
                    break;
                }
            }
        }
    }


    UFUNCTION(BlueprintOverride)
    void ExitState(FStateTreeTransitionResult Transition)
    {
        Log(n"LogStateTree", "STT_TaskListAudio::ExitState");
        Super::ExitState(Transition);
        UGameplayMessageSubsystem::Get().UnregisterListener(AudioHandle);
    }

}

struct FTaskAudioEventStep
{
    //音效
    UPROPERTY()
    TSoftObjectPtr<UAkAudioEvent> AudioEvent;

    //进度
    UPROPERTY()
    int32 IntParam1;

    // 不需填写 false
    bool bHasDone = false;
}
