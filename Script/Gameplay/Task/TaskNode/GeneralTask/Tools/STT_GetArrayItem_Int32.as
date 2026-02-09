UCLASS(Meta = (DisplayName = "获取数组元素-Int32", Category = "任务系统|通用任务|工具"))
class USTT_GetArrayItem_Int32 : USTT_TaskBase
{
    UPROPERTY(Category = "Input", DisplayName = "输入数组")
    TArray<int32> InArray;

    UPROPERTY(DisplayName = "数组索引")
    int32 Index = 0;

    UPROPERTY(Category = "Output", DisplayName = "结果")
    int32 Result = -1;

    UPROPERTY(DisplayName = "监听器-完成进度")
    FStateTreeDelegateListener CompleteProgressListener;

    UPROPERTY(Category = "Output", DisplayName = "触发器-进度变更")
    FStateTreeDelegateDispatcher ProgressChangedDispatcher;

    UFUNCTION(BlueprintOverride)
    void LatentEnterState(FStateTreeTransitionResult Transition)
    {
        Super::LatentEnterState(Transition);

        FStateTreeDynamicDelegate DynDelegate4;
        DynDelegate4.BindUFunction(this, FName("OnCompleteProgress"));
        BindDelegate(CompleteProgressListener, DynDelegate4);
    }

    UFUNCTION()
    void OnCompleteProgress()
    {
        Result = InArray.IsValidIndex(Index) ? InArray[Index] : Result;
        BroadcastDelegate(ProgressChangedDispatcher);
    }
}