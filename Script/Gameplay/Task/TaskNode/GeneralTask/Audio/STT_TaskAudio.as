UCLASS(Meta = (DisplayName = "播放单个音效", Category = "任务系统|通用任务|音频"))
class USTT_TaskAudio :USTT_TaskBase
{
    //音效
    UPROPERTY()
    TSoftObjectPtr<UAkAudioEvent> AudioEvent;

    // 触发GameplayTag
    UPROPERTY()
    FGameplayTag TrigerTag;

    UPROPERTY(DisplayName = "是否启用委托触发播放")
    bool bUseDelegateTrigger = false;

    FGameplayMessageListenerHandle AudioHandle;

    UPROPERTY(DisplayName = "监听器-触发招怪", Meta = (EditCondition = "bUseDelegateTrigger", EditConditionHides))
    FStateTreeDelegateListener ListenerTaskAudio;
    

    UFUNCTION(BlueprintOverride)
    void LatentEnterState(FStateTreeTransitionResult Transition)
    {
        Log(n"LogStateTree", "USTT_TaskAudio::LatentEnterState");
        Super::LatentEnterState(Transition);
        if(!AudioEvent.IsNull())
        {
            if(TrigerTag.IsValid())
            {
                AudioHandle = UGameplayMessageSubsystem::Get().RegisterOuterLevelInstanceListener(this.ContextActor, TrigerTag, this, n"UpdatePlayAudio", FTaskMessageStruct());
               
            }else
            {
                if (bUseDelegateTrigger)
                {
                    FStateTreeDynamicDelegate DynDelegate1;
                    DynDelegate1.BindUFunction(this, FName("PlaySoundInternal"));
                    BindDelegate(ListenerTaskAudio, DynDelegate1);
                }
                else 
                {
                    PlaySoundInternal();
                }
            }
        }
    }

    UFUNCTION()
    void UpdatePlayAudio(FGameplayTag GameTag,FTaskMessageStruct TaskAudioData)
    {
        PlaySoundInternal();
    }

    UFUNCTION()
    void PlaySoundInternal()
    {
         UTaskGameStateComponent_ST TaskGameStateComponent = TaskUtil_ST::GetTaskGameStateComponent();
        if(TaskGameStateComponent != nullptr)
        {
            TaskGameStateComponent.PlaySoundEvent_NetMulticast(AudioEvent.ToSoftObjectPath().ToString());
        }
        if (bAutoFinish)
        {
            FinishTask(true);
        }
    }

    UFUNCTION(BlueprintOverride)
    void ExitState(FStateTreeTransitionResult Transition)
    {
        Log(n"LogStateTree", "USTT_TaskAudio::ExitState");
        Super::ExitState(Transition);
        UGameplayMessageSubsystem::Get().UnregisterListener(AudioHandle);
        if(!AudioEvent.IsNull())
        {
            UTaskGameStateComponent_ST TaskGameStateComponent = TaskUtil_ST::GetTaskGameStateComponent();
            if(TaskGameStateComponent != nullptr)
            {
                TaskGameStateComponent.PlaySoundEvent_NetMulticast("/Game/WwiseAudio/Events/Default_Work_Unit/Music/Battle/bgm_state_peace.bgm_state_peace");
            }
        }
    }

}


struct FTaskAudioData
{
    UPROPERTY()
    int32 IntPram;

    UPROPERTY()
    FString StrPram;
}

