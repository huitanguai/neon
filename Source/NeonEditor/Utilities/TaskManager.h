

#pragma once

#include "CoreMinimal.h"
#include "Engine/TimerHandle.h"
#include "TimerManager.h"

#include "TaskManager.generated.h"


class FTaskManager;

// 任务结果结构体
USTRUCT()
struct FTaskResult
{
    GENERATED_BODY()

public:
    static const FTaskResult Retry;      // -2: 任务未完成,需要重试
    static const FTaskResult Stop;       // -1: 任务失败,退出整个任务序列
    static const FTaskResult JustInTime; // 0: 立即执行
    //static const FTaskResult Wait;      // 0: 等待

private:

    //类型小于零就是特殊状态,
    int8 Type = 0;
    //大于零是延迟时间
    float Time = 0;

    FTaskResult(int8 NewType, float NewTime)
    {
		Type = NewType;
        Time = NewTime;
    }

	friend class FTaskManager;

public:
    FTaskResult() { }

    FTaskResult(float NewTime)
    {
        Type = 0;
        Time = NewTime;
    }

    // 检查是否是特殊状态
  //  bool IsSpecialResult() const
  //  {
  //      //return Time < 0.0f;
		//return Type < 0;
  //  }

    //operator float() const
    //{
    //    return TaskResult;
    //}

    //// 隐式转换为 int32
    //operator int32() const
    //int32 ToInteger() const
    //{
    //    return FMath::RoundToInt(Value);
    //}

    FTaskResult Wait(float NewTime) const
    {
        FTaskResult NewResult = *this;
		NewResult.Time = NewTime;
		return NewResult;
    }

    bool operator ==(const FTaskResult& Other) const
    {
        return Type == Other.Type;
        //if (IsSpecialResult())
        //{
        //    return Type == Other.Type;
        //}
        //return FMath::IsNearlyEqual(Time, Other.Time);
    }
};

// 修改任务结构体
struct FTask
{
    using FTaskFunction = TFunction<FTaskResult(int32)>;

    FTaskFunction Action;
    FString TaskName;
    int32 RetryCount;

    FTask(FTaskFunction InAction, const FString& InTaskName = FString())
        : Action(InAction)
        , TaskName(InTaskName)
        , RetryCount(0)
    {
    }
};

// 在FTaskManager类之前添加委托定义
DECLARE_MULTICAST_DELEGATE_FourParams(FOnTaskManagerProgressDelegate, const FString&/*, TaskName*/, int32/*, TaskIndex*/, int32/*, TaskCount*/, int32/*, RetryCount*/);
DECLARE_MULTICAST_DELEGATE_TwoParams(FOnTaskManagerExitDelegate, const FString&/*, TaskName*/, bool /*bFailed*/);

class FTaskManager
{
private:
    TArray<FTask> PendingTasks;
    int32 CurrentTaskIndex;
    FTimerHandle TimerHandle;
    bool bWaitingForDelay;
    double LastCompleteTime;
    double DelayAfterComplete;
    TSharedPtr<class FTimerManager> TaskTimeManager;

public:
    // 添加事件和相关方法
    FOnTaskManagerProgressDelegate OnTaskManagerProgress;
    // 添加事件和相关方法
    FOnTaskManagerExitDelegate OnTaskManagerExit;

public:
    FTaskManager(TSharedPtr<class FTimerManager> HostingTimerManager)
        : CurrentTaskIndex(-1)
        , bWaitingForDelay(false)
        , LastCompleteTime(0.0)
        , DelayAfterComplete(0.0)
    {
        check(HostingTimerManager.IsValid());
        TaskTimeManager = HostingTimerManager;
    }

    void StartTasks(const TArray<FTask>& InTasks)
    {
        StopTasks();

        PendingTasks = InTasks;
        CurrentTaskIndex = 0;
        bWaitingForDelay = false;
        LastCompleteTime = 0.0;
        DelayAfterComplete = 0.0;

        // 重置所有任务的重试计数
        for (FTask& Task : PendingTasks)
        {
            Task.RetryCount = 0;
        }

        TaskTimeManager->SetTimer(TimerHandle, [this]() { TickTasks(); }, 0.1f, true);
    }

    void StopTasks(bool Broadcast = false, bool bFailed = false)
    {
        TaskTimeManager->ClearTimer(TimerHandle);

        bWaitingForDelay = false;
        LastCompleteTime = 0.0;
        DelayAfterComplete = 0.0;

        if (Broadcast && OnTaskManagerExit.IsBound())
        {
            FString LocalTaskName = TEXT("Unknow Task Stop");
            if (PendingTasks.IsValidIndex(CurrentTaskIndex))
            {
                const FTask& CurrentTask = PendingTasks[CurrentTaskIndex];
                LocalTaskName = CurrentTask.TaskName;
            }
            // 添加触发退出事件的方法
            // 当任务停止时触发退出事件，传入false表示正常退出
            OnTaskManagerExit.Broadcast(LocalTaskName, bFailed);
        }

        PendingTasks.Empty();
        CurrentTaskIndex = -1;
    }

private:
    void TickTasks()
    {
        // 如果没有有效任务,直接停止并返回
        if (!PendingTasks.IsValidIndex(CurrentTaskIndex))
        {
            StopTasks(true, false);
            return;
        }

        const double CurrentTime = FPlatformTime::Seconds();

        // 如果正在等待延迟
        if (bWaitingForDelay)
        {
            // 检查是否达到延迟时间
            if (CurrentTime - LastCompleteTime >= DelayAfterComplete)
            {
                //CurrentTaskIndex++;
                DelayAfterComplete = 0.0;
                bWaitingForDelay = false;
            }
            else
            {
                return;
            }
        }
        FTask& CurrentTask = PendingTasks[CurrentTaskIndex];

        if (OnTaskManagerProgress.IsBound())
        {
            OnTaskManagerProgress.Broadcast(CurrentTask.TaskName, CurrentTaskIndex, PendingTasks.Num(), CurrentTask.RetryCount);
        }

        // 执行当前任务
        const FTaskResult& TaskResult = CurrentTask.Action(CurrentTask.RetryCount);

        // 处理任务结果
        if (TaskResult == FTaskResult::Stop)
        {
            // 任务显式退出时，触发退出事件并传入true表示失败退出
            StopTasks(true, true);
        }
        else 
        {
            LastCompleteTime = CurrentTime;
            DelayAfterComplete = TaskResult.Time;
            bWaitingForDelay = TaskResult.Time > 0.0f;
            if (TaskResult == FTaskResult::Retry)
            {
                // 如果无需延迟,直接重试
                CurrentTask.RetryCount++;
            }
            else
            {
                CurrentTask.RetryCount = 0;
                // 如果无需延迟,直接移到下一个任务
                CurrentTaskIndex++;
            }

            //if (!bWaitingForDelay)
            //{
            //}
        }
    }
};

