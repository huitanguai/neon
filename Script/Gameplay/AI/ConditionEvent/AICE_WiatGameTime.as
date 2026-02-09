UCLASS(Meta = (DisplayName = "Wait Game Time (等待游戏时间到达条件)"))
class UAICE_WaitGameTime_AS : UNeonAIConditionEventBase
{
    // 等待多少时间后触发
    UPROPERTY(EditAnywhere, Category = "Config")
    float WaitTime = 5.f;

    UFUNCTION(BlueprintOverride)
    void OnInitialize(AActor InOwner)
    {
        System::SetTimerByName(this, n"TryHandleEventSucceed", WaitTime, bLooping = false);
    }
}