namespace ScatterUtil
{
// ------------------------------------------------------------
// Global relocation for stuck points (random sampling)
// ------------------------------------------------------------
float32 Rand01Seed(int32& InOutSeed)
{
    InOutSeed = int32((InOutSeed * 196314165) + 907633515);
    int32 v = InOutSeed & 0x7fffffff;
    return float32(v) / 2147483647.0f;
}

float32 RandRangeSeed(int32& InOutSeed, float32 Min, float32 Max)
{
    return Min + (Max - Min) * Rand01Seed(InOutSeed);
}

// 计算某点位置的重叠代价
float32 CalcOverlapCostAt(
    const FVector2D& Pos,
    const FSimPoint& Self,
    const TArray<FSimPoint>& SP,
    float32 EdgeGapSim,
    int32 SelfIndex
)
{
    float32 Cost = 0.f;

    for (int32 j = 0; j < SP.Num(); j++)
    {
        if (j == SelfIndex) continue;

        const FSimPoint& B = SP[j];
        float32 MinDist = Self.Radius + B.Radius + EdgeGapSim;
        float32 Dist = float32((Pos - B.Pos).Size());
        float32 Overlap = MinDist - Dist;

        if (Overlap > 0.f)
            Cost += Overlap;
    }

    return Cost;
}

// 构建归一化的模拟点列表
void BuildSimPoints(
    const TArray<FScatterPoint>& InPoints,
    UPCGMapScatterConfig Config,
    float32 BoundaryRadius,
    const FVector& Center,
    TArray<FSimPoint>& OutSP
)
{
    const int32 N = InPoints.Num();
    OutSP.SetNum(N);

    for (int32 i = 0; i < N; i++)
    {
        const FScatterPoint& P = InPoints[i];
        OutSP[i].Pos = FVector2D(
            (P.Position.X - Center.X) / BoundaryRadius,
            (P.Position.Y - Center.Y) / BoundaryRadius
        );
        OutSP[i].Radius = P.Radius / BoundaryRadius;
        OutSP[i].YawRotation = P.YawRotation;
        OutSP[i].POI_ID = P.POI_ID;
        OutSP[i].PointName = P.PointName;
        OutSP[i].Grades = P.Grades;
        OutSP[i].POITags = P.POITags;
        OutSP[i].ExtraGap = ComputeExtraGapFromTags(OutSP[i], Config, BoundaryRadius);
    }
}

float32 ComputeExtraGapFromTags(
    const FSimPoint& P,
    UPCGMapScatterConfig Config,
    float32 BoundaryRadius
)
{
    if (BoundaryRadius <= 0.f)
    {
        return 0.f;
    }

    if (!IsValid(Config))
    {
        return 0.f;
    }

    // Landscape 固定小间距
    if (P.Grades.Contains(int32(EScatterGrade::Landscape)))
    {
        return Config.MinGapLandscape / BoundaryRadius;
    }

    const FGameplayTag TagXXL = FGameplayTag::RequestGameplayTag(n"POI.Size.XXL");
    const FGameplayTag TagXL  = FGameplayTag::RequestGameplayTag(n"POI.Size.XL");
    const FGameplayTag TagL   = FGameplayTag::RequestGameplayTag(n"POI.Size.L");
    const FGameplayTag TagM   = FGameplayTag::RequestGameplayTag(n"POI.Size.M");
    const FGameplayTag TagS   = FGameplayTag::RequestGameplayTag(n"POI.Size.S");
    const FGameplayTag TagXS  = FGameplayTag::RequestGameplayTag(n"POI.Size.XS");

    for (const FGameplayTag& Tag : P.POITags)
    {
        if (Tag.MatchesTag(TagXXL)) { return Config.MinDistXXL / BoundaryRadius; }
        if (Tag.MatchesTag(TagXL))  { return Config.MinDistXL / BoundaryRadius; }
        if (Tag.MatchesTag(TagL))   { return Config.MinDistL / BoundaryRadius; }
        if (Tag.MatchesTag(TagM))   { return Config.MinDistM / BoundaryRadius; }
        if (Tag.MatchesTag(TagS))   { return Config.MinDistS / BoundaryRadius; }
        if (Tag.MatchesTag(TagXS))  { return Config.MinDistXS / BoundaryRadius; }
    }

    return 0.f;
}

// 根据点的类型返回额外的间隙需求（改为使用 DA 参数）
float32 GetSelfLimit(const FSimPoint& P, float32 BoundaryRadius, UPCGMapScatterConfig Config)
{
    if (BoundaryRadius <= 0.f)
    {
        return 0.f;
    }

    if (!IsValid(Config))
    {
        return 0.f;
    }

    // Landscape 固定小间距
    if (P.Grades.Contains(int32(EScatterGrade::Landscape)))
    {
        return Config.MinGapLandscape / BoundaryRadius;
    }

    const FGameplayTag TagXXL = FGameplayTag::RequestGameplayTag(n"POI.Size.XXL");
    const FGameplayTag TagXL  = FGameplayTag::RequestGameplayTag(n"POI.Size.XL");
    const FGameplayTag TagL   = FGameplayTag::RequestGameplayTag(n"POI.Size.L");
    const FGameplayTag TagM   = FGameplayTag::RequestGameplayTag(n"POI.Size.M");
    const FGameplayTag TagS   = FGameplayTag::RequestGameplayTag(n"POI.Size.S");
    const FGameplayTag TagXS  = FGameplayTag::RequestGameplayTag(n"POI.Size.XS");

    for (const FGameplayTag& Tag : P.POITags)
    {
        if (Tag.MatchesTag(TagXXL)) { return Config.MinDistXXL / BoundaryRadius; }
        if (Tag.MatchesTag(TagXL))  { return Config.MinDistXL / BoundaryRadius; }
        if (Tag.MatchesTag(TagL))   { return Config.MinDistL / BoundaryRadius; }
        if (Tag.MatchesTag(TagM))   { return Config.MinDistM / BoundaryRadius; }
        if (Tag.MatchesTag(TagS))   { return Config.MinDistS / BoundaryRadius; }
        if (Tag.MatchesTag(TagXS))  { return Config.MinDistXS / BoundaryRadius; }
    }

    return 0.f;
}


// 生成随机遍历顺序（Fisher-Yates）
void BuildRandomOrder(int32 Count, int32& Seed, TArray<int32>& OutOrder)
{
    OutOrder.SetNum(Count);
    for (int32 i = 0; i < Count; i++) { OutOrder[i] = i; }

    for (int32 i = Count - 1; i > 0; i--)
    {
        int32 r = int32(RandRangeSeed(Seed, 0.f, float32(i + 1)));
        int32 tmp = OutOrder[i];
        OutOrder[i] = OutOrder[r];
        OutOrder[r] = tmp;
    }
}


// 轻微扰动：打破局部平衡（归一化空间）
void ApplyJitter(
    TArray<FSimPoint>& SP,
    int32& Seed,
    float32 Jitter,
    bool bSkipFixed = true
)
{
    for (int32 i = 0; i < SP.Num(); i++)
    {
        FSimPoint& P = SP[i];
        if (bSkipFixed && P.Grades.Contains(int32(EScatterGrade::Fixed)))
            continue;

        FVector2D J(
            RandRangeSeed(Seed, -Jitter, Jitter),
            RandRangeSeed(Seed, -Jitter, Jitter)
        );
        P.Pos += J;
    }
}

// 回写归一化的点坐标到实际坐标
void WriteBackSimPoints(
    const TArray<FSimPoint>& SP,
    float32 BoundaryRadius,
    const FVector& Center,
    TArray<FScatterPoint>& OutPoints
)
{
    const int32 N = SP.Num();
    OutPoints.SetNum(N);

    for (int32 i = 0; i < N; i++)
    {
        const FSimPoint& S = SP[i];
        FScatterPoint& P = OutPoints[i];

        P.Position = FVector(
            Center.X + S.Pos.X * BoundaryRadius,
            Center.Y + S.Pos.Y * BoundaryRadius,
            Center.Z
        );
        P.Radius = S.Radius * BoundaryRadius;
        P.POI_ID = S.POI_ID;
        P.PointName = S.PointName;
        P.YawRotation = S.YawRotation;
        P.Grades = S.Grades;
    }
}

// 轮末基于最终位置做合规判定（O(N^2)）
// OutViolates: true = 违规
void EvaluateViolations_FinalPositions(
    const TArray<FSimPoint>& SP,
    float32 BoundaryRadius,
    TArray<bool>& OutViolates
)
{
    const int32 N = SP.Num();
    OutViolates.SetNum(N);

    for (int32 i = 0; i < N; i++) { OutViolates[i] = false; }

    const float32 EPS = KINDA_SMALL_NUMBER;

    for (int32 i = 0; i < N; i++)
    {
        const FSimPoint& A = SP[i];
        if (A.Grades.Contains(int32(EScatterGrade::Auxiliary)))
        {
            continue;
        }

        for (int32 j = i + 1; j < N; j++)
        {
            const FSimPoint& B = SP[j];
            if (B.Grades.Contains(int32(EScatterGrade::Auxiliary)))
            {
                continue;
            }

            FVector2D Dir = A.Pos - B.Pos;
            float32 Dist = float32(Dir.Size());

            if (Dist < EPS)
            {
                continue;
            }

            const float32 MinDist = A.Radius + B.Radius;
            const float32 ExtraGapA = A.ExtraGap;
            const float32 ExtraGapB = B.ExtraGap;
            float32 ExtraGap = Math::Min(ExtraGapA, ExtraGapB);

            if (Dist >= MinDist + 0.7f * ExtraGap)
                continue;

            OutViolates[i] = true;
            OutViolates[j] = true;
        }
    }
}


// 在单位圆内随机选点
FVector2D RandomPointInUnitCircle(float32 MaxRadius, int32& Seed)
{
    float32 Angle = RandRangeSeed(Seed, 0.f, TWO_PI);
    float32 R = Math::Sqrt(RandRangeSeed(Seed, 0.f, 1.f)) * MaxRadius;

    return FVector2D(Math::Cos(Angle), Math::Sin(Angle)) * R;
}

void RehomeOutOfBoundsPoints(
    TArray<FSimPoint>& SP,
    float32 Margin,
    float32 LandscapeGap,
    int32& Seed
)
{
    const float32 MaxInRadius = 1.f - Margin;
    const float32 OutRadius = 1.f + Margin;

    for (int32 i = 0; i < SP.Num(); i++)
    {
        FSimPoint& P = SP[i];

        if (P.Grades.Contains(int32(EScatterGrade::Fixed)))
            continue;

        if (P.Pos.Size() > OutRadius)
        {
            P.Pos = RandomPointInUnitCircle(MaxInRadius, Seed);

            P.InvalidFrameCount = 0;
            P.bStuck = false;
        }
    }
}

float32 CountCoverage(
    const TArray<FScatterPoint>& AllPoints,
    const TArray<int32>& RadarPosIndices,
    float32 BoundaryRadius
)
{
    float32 RadarRadius = 0.5f * BoundaryRadius;
    float32 RadarRadiusSq = RadarRadius * RadarRadius;

    float32 Step = BoundaryRadius * 0.1f;
    if (Step <= 1.f) { Step = 1000.f; }

    int32 TotalSamples = 0;
    int32 CoveredSamples = 0;

    for (float32 x = -BoundaryRadius; x <= BoundaryRadius; x += Step)
    {
        for (float32 y = -BoundaryRadius; y <= BoundaryRadius; y += Step)
        {
            float32 DistSq = x * x + y * y;
            if (DistSq > BoundaryRadius * BoundaryRadius)
                continue;

            TotalSamples++;

            bool bCovered = false;
            for (int32 idx : RadarPosIndices)
            {
                const FVector RPos = AllPoints[idx].Position;
                float32 dx = float32(RPos.X - x);
                float32 dy = float32(RPos.Y - y);
                float32 RadarDistSq = dx * dx + dy * dy;

                if (RadarDistSq <= RadarRadiusSq)
                {
                    bCovered = true;
                    break;
                }
            }

            if (bCovered)
                CoveredSamples++;
        }
    }

    if (TotalSamples == 0)
        return 0.f;

    return float32(CoveredSamples) / float32(TotalSamples);
}

TArray<FScatterPoint> BuildLegendPoints()
{
    TArray<FScatterPoint> LegendPoints;
    FVector Center(0, 80000, 0);

    // 元素 1
    FScatterPoint P1;
    P1.POI_ID = 1;
    P1.Position = Center+FVector(0, 0, 0);
    P1.YawRotation = 0.0f;
    P1.ClusterID = -1;
    P1.Radius = 1800.f;
    P1.PointName = FName("Legend_Gameplay");
    P1.POITags.Empty();
    P1.POITags.Add(FGameplayTag::RequestGameplayTag(n"POI.Gameplay"));
    P1.Grades.Empty();
    P1.Grades.Add(int32(EScatterGrade::Gameplay));
    LegendPoints.Add(P1);

    // 元素 2
    FScatterPoint P2;
    P2.POI_ID = 2;
    P2.Position = Center+FVector(4000, 0, 0);
    P2.YawRotation = 45.0f;
    P2.ClusterID = -1;
    P2.Radius = 1800.f;
    P2.PointName = FName("Legend_Landscape");
    P2.POITags.Empty();
    P2.POITags.Add(FGameplayTag::RequestGameplayTag(n"POI.Landscape"));
    P2.Grades.Empty();
    P2.Grades.Add(int32(EScatterGrade::Landscape));
    LegendPoints.Add(P2);

    // 元素 1
    FScatterPoint P3;
    P3.POI_ID = 3;
    P3.Position = Center+FVector(8000, 0, 0);
    P3.YawRotation = 0.0f;
    P3.ClusterID = -1;
    P3.Radius = 1800.f;
    P3.PointName = FName("Legend_Function");
    P3.POITags.Empty();
    P3.POITags.Add(FGameplayTag::RequestGameplayTag(n"POI.Function"));
    P3.Grades.Empty();
    P3.Grades.Add(int32(EScatterGrade::Function));
    LegendPoints.Add(P3);

    // 元素 4
    FScatterPoint P4;
    P4.POI_ID = 4;
    P4.Position = Center+FVector(12000, 0, 0);
    P4.YawRotation = 0.0f;
    P4.ClusterID = -1;
    P4.Radius = 1800.f;
    P4.PointName = FName("Legend_SpecialLogic");
    P4.POITags.Empty();
    P4.Grades.Empty();
    P4.Grades.Add(int32(EScatterGrade::Special));
    LegendPoints.Add(P4);
    
    // 元素 5
    FScatterPoint P5;
    P5.POI_ID = 5;
    P5.Position = Center+FVector(16000, 0, 0);
    P5.YawRotation = 0.0f;
    P5.ClusterID = -1;
    P5.Radius = 1800.f;
    P5.PointName = FName("Auxiliary Points (not POI)");
    P5.POITags.Empty();
    P5.Grades.Empty();
    P5.Grades.Add(int32(EScatterGrade::Auxiliary));
    LegendPoints.Add(P5);

    // 元素 6
    FScatterPoint P6;
    P6.POI_ID = 6;
    P6.Position = Center+FVector(20000, 0, 0);
    P6.YawRotation = 0.0f;
    P6.ClusterID = -1;
    P6.Radius = 1800.f;
    P6.PointName = FName("Fixed Mark");
    P6.POITags.Empty();
    P6.Grades.Empty();
    P6.Grades.Add(int32(EScatterGrade::Fixed));
    LegendPoints.Add(P6);

    // 元素 7
    FScatterPoint P7;
    P7.POI_ID = 7;
    P7.Position = Center+FVector(24000, 0, 0);
    P7.YawRotation = 0.0f;
    P7.ClusterID = -1;
    P7.Radius = 1800.f;
    P7.PointName = FName("Violating point");
    P7.POITags.Empty();
    P7.Grades.Empty();
    P7.Grades.Add(int32(EScatterGrade::Invalid));
    LegendPoints.Add(P7);

    return LegendPoints;
}


}
