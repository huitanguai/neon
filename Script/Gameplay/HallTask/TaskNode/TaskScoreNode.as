//完成某评级撤离几次
// 1 次数   2（1SSS,2SS,3S,4A,5B,6C,7D）
class UTaskScoreNode:UTaskNodeBase
{

    UFUNCTION(BlueprintOverride)
    void StartDoNode()
    {
        
    }

    UFUNCTION(BlueprintOverride)
    void EndNode()
    {
        Super::EndNode();
        
    }

    UFUNCTION(BlueprintOverride)
    FTaskNodeParam UpdateTarget(FTaskNodeParam Param)
    {
        FTaskNodeParam BackData;
        if(TaskData.bIsInClient)
        {
            BackData.IntParam1 = 0;
        }else
        {
            int32 IntParam2 = TaskData.TaskConfig.TaskDetail.TParameter2;
            if(Param.IntParam2 > 0 && Param.IntParam2 <= IntParam2)
            {
                int32 CurNum = GetCurRate();
                int32 TotalNum = GetTotal();
                if(CurNum < TotalNum)
                {
                    int32 NewNum = CurNum + Param.IntParam1;
                    NewNum = Math::Min(NewNum,TotalNum);
                    BackData.IntParam1 = NewNum - CurNum;
                    BackData.IntParam2 = Param.IntParam2;
                }
            }
        }
        
        return BackData;
    }




};