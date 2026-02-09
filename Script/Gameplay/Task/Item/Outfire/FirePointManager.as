// 单个阶段起火点数量
USTRUCT()
struct FFirePointCount
{
    UPROPERTY(DisplayName = "游戏难度")
    EGameDifficultyLevel DiffLevel;

    UPROPERTY(DisplayName = "最大")
    int32 MaxFirePointCount;

    UPROPERTY(DisplayName = "最小")
    int32 MinFirePointCount;
}

// 起火阶段
USTRUCT()
struct FFirePhase
{
    UPROPERTY(DisplayName = "名称")
    FName PhaseName = n"第一次起火";
    
    UPROPERTY(DisplayName = "起火点数量")
    TArray<FFirePointCount> FirePointCounts;
}

// 起火管理器
UCLASS()
class AFirePointManager_AS : AFirePointBase             // ！！！用AFirePointBase测试，最终改为ANeonTaskItemActorBase！！！
{
    UPROPERTY(DefaultComponent, RootComponent)
    USceneComponent SceneRoot;

    FLyraLocationActorBaseParam FirePhaseActiveMessage;
    
    UPROPERTY(Category = "Config|Spawn", DisplayName = "潜在起火点")
    TArray<AFirePoint_AS> FirePoints;

    // 激活状态的起火点
    TArray<AFirePoint_AS> ActiveFirePoints;

    UPROPERTY(Category = "Config|Spawn", DisplayName = "阶段")
    TArray<FFirePhase> FirePhases; 

    int32 ActiveFirePhaseIndex = -1; 

    UPROPERTY(DefaultComponent)
    UBoxComponent FirePointSpawnRange;

#if EDITORONLY_DATA
	/** 编辑器编辑图标 */
    UPROPERTY(DefaultComponent, AttachSocket = SceneComponent)
    UBillboardComponent BillboardComponent;
#endif

    UFUNCTION(BlueprintOverride)
    void BeginPlay()
    {
        // （用状态树控制则不需要）监听任务通知事件，绑定回调函数 OnFirePhaseActive 和回调句柄 FLyraLocationActorBaseParam
        SetActorTickEnabled(false);
        for(AFirePoint_AS Point : FirePoints)
        {
            Point.FirePointManager = this;
        }
    }

    void OnFirePhaseStart(FLyraLocationActorBaseParam InMsg)
    {
        if(!HasAuthority()) return;
        // 任务停止，起火
        if(ActiveFirePhaseIndex != -1)
        {
            Print(f"{ this }Fire phase { ActiveFirePhaseIndex } is already active!");
            return;
        }
        Print(f"{ this }Fire phase { InMsg.IntPram } start!");

        ActiveFirePhaseIndex = InMsg.IntPram;
        OnFirePhaseActive(InMsg.IntPram);
    }

    void OnFirePhaseEnd()
    {
        if(!HasAuthority()) return;
        // 火灭，任务推进
        Print(f"{ this }Fire phase { ActiveFirePhaseIndex } end!");
        ActiveFirePhaseIndex = -1;
    }

    UFUNCTION(NetMulticast)
    void ActivateFirePoint(TArray<AFirePoint_AS>& InFirePoints)
    {
        for(AFirePoint_AS Point : InFirePoints)
        {
            Point.FireBurn();
            ActiveFirePoints.Add(Point);
        }
    }

    void OnFirePhaseActive(int32 InFirePhaseIndex)
    {
        if(InFirePhaseIndex < 0 || FirePhases.Num() - 1 < InFirePhaseIndex)
        {
            Print(f"{ this }FirePhaseIndex { InFirePhaseIndex } is out of range!");
            return;
        }
        // FirePhases[FirePhase].bIsActive = true;

        EGameDifficultyLevel DiffLevel = Neon::GetGameDifficultyLevel();
        int32 FirePointCount = 0;
        TArray<FFirePointCount> Counts= FirePhases[InFirePhaseIndex].FirePointCounts;
        for(FFirePointCount Count : Counts)
        {
            if(Count.DiffLevel == DiffLevel)
            {
                FirePointCount = Math::RandRange(Count.MinFirePointCount, Count.MaxFirePointCount);
            }
        }

        //从潜在起火点中任选指定数量FirePointCount个合适的起火点
        TArray<AFirePoint_AS> TargetFirePoints;
        SelectFirePoint(FirePointCount, TargetFirePoints);
        //激活起火点
        ActivateFirePoint(TargetFirePoints);
    }

    void SelectRandomPointsFromArray(int32 InCount, TArray<AFirePoint_AS>& InArray, TArray<AFirePoint_AS>& OutArray)
    {
        if(InCount == 0) return;
        TArray<AFirePoint_AS> Array = InArray;
        do{
            int32 Index = Math::RandRange(0, Array.Num() - 1);
            OutArray.Add(Array[Index]);
            Array.RemoveAt(Index);
        }while(OutArray.Num() < InCount);
    }

    void SelectFirePoint(int32 InPointCount, TArray<AFirePoint_AS>& OutFirePoints)
    {
        if(InPointCount < 1 || FirePoints.Num() < 1) return;

        OutFirePoints.Empty();

        // 筛选出没有激活过的起火点，以下称优先点
        TArray<AFirePoint_AS> UnusedPoints;
        TArray<AFirePoint_AS> UsedPoints;
        for(AFirePoint_AS& Point: FirePoints)
        {
            if(Point.State == EFirePointState::Inactive)
            {
                // 优先点
                UnusedPoints.Add(Point);
            }
            else
            {
                // 用过的点
                UsedPoints.Add(Point);
            }
        }

        // 优先点多于需求，从优先点中筛选
        if(UnusedPoints.Num() > InPointCount)
        {
            SelectRandomPointsFromArray( InPointCount, UnusedPoints, OutFirePoints);
            return;
        }
        // 优先点数量小于等于需求，使用所有优先点，按需用其他点位补齐
        for(AFirePoint_AS& Point : UnusedPoints)
        {
            OutFirePoints.Add(Point);
        }
        if(OutFirePoints.Num() < InPointCount)
        {
            SelectRandomPointsFromArray( InPointCount - OutFirePoints.Num(), UsedPoints, OutFirePoints);
        }
    }

    void OnFirePointOut(AFirePoint_AS InPoint)
    {
        if(ActiveFirePoints.Contains(InPoint))
        {
            ActiveFirePoints.Remove(InPoint);
        }
        if(ActiveFirePoints.Num() < 1)
        {
            OnFirePhaseEnd();
        }
    }

    // ！！！Test！！！
    UFUNCTION(BlueprintOverride)
    FNeonDamageResult OnReceiveDamage(const FNeonDamageContext& DamageContext)
    {
        FLyraLocationActorBaseParam Msg;
        Msg.IntPram = 0;
        OnFirePhaseStart(Msg);
        FNeonDamageResult Result;
        return Result;
    }
}