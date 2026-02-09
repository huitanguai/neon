UCLASS(Meta = (DisplayName = "委托合并器", Category = "任务系统|通用任务|委托|工具"))
class USTT_MultiDispatcher : USTT_TaskBase
{
    UPROPERTY(DisplayName = "合并器1")
    FStateTreeDelegateDispatcher MultiDispatcher1;

    UPROPERTY(DisplayName = "合并器2")
    FStateTreeDelegateDispatcher MultiDispatcher2;

    UPROPERTY(DisplayName = "触发器")
    FStateTreeDelegateDispatcher DispatcherBroadcast;

    FStateTreeDelegateListener ListenerInternal1;
    FStateTreeDelegateListener ListenerInternal2;

    UFUNCTION(BlueprintOverride)
    void LatentEnterState(FStateTreeTransitionResult Transition)
    {
        Super::LatentEnterState(Transition);

        SetListenerDispatcher(ListenerInternal1, MultiDispatcher1);
        SetListenerDispatcher(ListenerInternal2, MultiDispatcher2);
    
        FStateTreeDynamicDelegate DynDelegate1;
        DynDelegate1.BindUFunction(this, FName("DynDelegate1"));
        BindDelegate(ListenerInternal1, DynDelegate1);

        FStateTreeDynamicDelegate DynDelegate2;
        DynDelegate2.BindUFunction(this, FName("DynDelegate2"));
        BindDelegate(ListenerInternal2, DynDelegate2);
    }

    UFUNCTION()
    void DynDelegate1()
    {
        BroadcastDelegate(DispatcherBroadcast);
    }

    UFUNCTION()
    void DynDelegate2()
    {
        BroadcastDelegate(DispatcherBroadcast);
    }

    UFUNCTION(BlueprintOverride)
    void ExitStateInternal()
    {
        Super::ExitStateInternal();
        UnbindDelegate(ListenerInternal1);
        UnbindDelegate(ListenerInternal2);
    }
}