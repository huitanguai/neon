UCLASS(Meta = (DisplayName = "On Neon AI Point"))
class UNeonAIDeliveryTransformGenerator_OnPoint : UNeonAIDeliveryTransformGenerator
{
    UFUNCTION(BlueprintOverride)
    bool GenerateTransforms(UWorld World, FNeonAITransformGeneratorParam Param, TArray<FNeonAIDeliverySpawnParam>&out OutDatas) const
    {
        auto _World = FAngelscriptGameThreadScopeWorldContext(World);
        float SearchRange = Param.MaxRadius;
        auto PointSubsystem = UNeonAIPointSubsystem::Get();
        auto Points = PointSubsystem.FindPoints(Param.Center, SearchRange, PointClass);

        int PointNum = Points.Num();
        if (PointNum == 0)
        {
            return false;
        }

        // 随机打乱点的顺序 (如果需要
        if (bShufflePoint)
        {
            Points.Shuffle();
        }
        int PointIndex = 0;  // 当前使用的点的索引

        for (const auto& AgentParam : Param.AgentParams)
        {
            int AgentRequireNum = AgentParam.RequestNum;
            for (int i = 0; i < AgentRequireNum; ++i)
            {
                if (PointIndex >= PointNum)
                {
                    if (!bUseRepeatPoint)
                    {
                        return false;  // 不允许重复使用点，跳过当前Agent的剩余需求
                    }
                    PointIndex = 0;  // 重置索引以重复使用点
                }

                bool bValidPoint = true;
                FTransform PointTransform = Points[PointIndex].GetActorTransform();
                if (Param.MinRadius > 0.f)
                {
                    // 检查点是否在最小半径范围内
                    float Distance = (PointTransform.GetLocation() - Param.Center).Size2D();
                    if (Distance < Param.MinRadius)
                    {
                        bValidPoint = false;
                    }
                }

                // 检查回调是否有效
                if (bValidPoint)
                {
                    FInstancedStruct PayloadStruct;
                    PayloadStruct.InitializeAs(FNeonAIDeliveryTransformPayloadBase);
                    FNeonAIDeliveryTransformPayloadBase Payload = PayloadStruct.GetMutable(FNeonAIDeliveryTransformPayloadBase);

                    if (Param.PreTransformProcessDelegate.IsBound())
                    {
                        bValidPoint = Param.PreTransformProcessDelegate.Execute(PayloadStruct);
                    }

                    if (bValidPoint)
                    {
                        Payload.Location = PointTransform.GetLocation();
                        Payload.Rotation = PointTransform.GetRotation().Rotator();
                        Payload.Type = AgentParam.Type;

                        if (Param.PostTransformProcessDelegate.IsBound())
                        {
                            bValidPoint = Param.PostTransformProcessDelegate.Execute(PayloadStruct);
                        }
                    }
                }

                if (bValidPoint)
                {
                    FNeonAIDeliverySpawnParam Data;
                    Data.Transform = PointTransform;
                    Data.Type = AgentParam.Type;
                    OutDatas.Add(Data);
                }
                PointIndex++;
            }
        }
        return true;
    }

    // 要使用的点的类型
    UPROPERTY(EditAnywhere)
    TSubclassOf<ANeonAIPointBase> PointClass = ANeonAIPointBase;

    // 是否随机打乱点的顺序
    UPROPERTY(EditAnywhere)
    bool bShufflePoint = false;

    // 是否允许重复使用点
    UPROPERTY(EditAnywhere)
    bool bUseRepeatPoint = true;
}