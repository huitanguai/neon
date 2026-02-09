UCLASS(Meta = (DisplayName = "委托转发器", Category = "任务系统|通用任务|委托|工具"))
class USTT_Repeater : USTT_TaskBase
{
    UPROPERTY(DisplayName = "触发器-接收")
    FStateTreeDelegateDispatcher DispatcherListener;

    UPROPERTY(DisplayName = "触发器-广播")
    FStateTreeDelegateDispatcher DispatcherBroadcast;

    FStateTreeDelegateListener ListenerInternal1;

    UFUNCTION(BlueprintOverride)
    void LatentEnterState(FStateTreeTransitionResult Transition)
    {
        Super::LatentEnterState(Transition);

        SetListenerDispatcher(ListenerInternal1, DispatcherListener);
    
        FStateTreeDynamicDelegate DynDelegate1;
        DynDelegate1.BindUFunction(this, FName("DynDelegate1"));
        BindDelegate(ListenerInternal1, DynDelegate1);
    }

    UFUNCTION()
    void DynDelegate1()
    {
        BroadcastDelegate(DispatcherBroadcast);
    }
}