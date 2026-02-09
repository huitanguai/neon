UCLASS(Meta = (DisplayName = "随机数组-Int32", Category = "任务系统|通用任务|工具"))
class USTT_RandomArray_Int : USTT_TaskBase
{
    UPROPERTY(DisplayName = "输入数组")
    TArray<int32> InArray;

    UPROPERTY(DisplayName = "随机数量")
    int32 NumToRange;

    UPROPERTY(Category = "Output", DisplayName = "随机结果")
    TArray<int32> Result;

    UPROPERTY(Category = "Output", DisplayName = "剩余元素")
    TArray<int32> Other;

    UFUNCTION(BlueprintOverride)
    void LatentEnterState(FStateTreeTransitionResult Transition)
    {
        Super::LatentEnterState(Transition);

        // 清空输出数组
        Result.Empty();
        Other.Empty();

        // 防止 NumToRange 超过数组长度
        int32 N = InArray.Num();
        int32 RangeNum = Math::Clamp(NumToRange, 0, N);

        // 拷贝一份用于打乱
        TArray<int32> ShuffledArray = InArray;

        // 打乱：FMath::RandHelper需要有随机种子，或者直接用Shuffle
        for (int32 i = N - 1; i > 0; --i)
        {
            int32 j = Math::RandRange(0, i);
            if (i != j)
            {
                ShuffledArray.Swap(i, j);
            }
        }

        // 将前RangeNum个分到Result，其余分到Other
        for (int32 i = 0; i < N; ++i)
        {
            if (i < RangeNum)
            {
                Result.Add(ShuffledArray[i]);
            }
            else
            {
                Other.Add(ShuffledArray[i]);
            }
        }
    }
}