//  ues int list to describe scatter point attributes/grades
enum EScatterGrade
{
    Fixed = 99,
    Auxiliary = 100,
    Invalid = 101,
    Special = 102,
    Gameplay = 0,
    Function = 1,
    Landscape = 2,
};

// describe unified scatter point
struct FSimPoint
{
    FVector2D Pos;
    float32 Radius;
    float32 YawRotation;
    int32 POI_ID;
    FName PointName;
    TArray<int32> Grades;
    TArray<FGameplayTag> POITags;

    float32 ExtraGap = 0.f; // 预计算的额外间隙

    bool bValid = false; 
    int32 InvalidFrameCount = 0;
    bool bStuck = false;
};

struct FPOIPlacement
{
    FVector Position;
    float32 Yaw;
}

struct FIntArray
{
    TArray<int32> Values;
}


UCLASS()
class UPointScatterMgr:UPointScatterLibrary
{
    // ============================================================================
    // generate id list from poi info data table, each poi id appears once
    // ============================================================================
    UFUNCTION(BlueprintCallable, Category = "ScatterDev")
    void CreateIDListFromDT(
        UDataTable POITable,
        TArray<int32>& IDListFromDT
    )
    {
        IDListFromDT.Empty();

        if (POITable == nullptr)
        {
            return;
        }

        TArray<FPOIInfo> AllRows;
        POITable.GetAllRows(AllRows);

        for (const FPOIInfo& Row : AllRows)
        {
            IDListFromDT.Add(Row.ID);
        }   
    }

    // ============================================================================
    // AddGradeToPoints
    // ============================================================================
    UFUNCTION(BlueprintCallable, Category = "Scatter")
    void AddGradeToPoints(
        TArray<FScatterPoint>& Points,
        EScatterGrade GradeToAdd
    )
    {
        const int32 GradeValue = int32(GradeToAdd);

        for (int32 i = 0; i < Points.Num(); i++)
        {
            FScatterPoint& P = Points[i];

            if (!P.Grades.Contains(GradeValue))
            {
                P.Grades.Add(GradeValue);
            }
        }
    }

    // ============================================================================
    // CreateScatterPointsFromIDListAs (use IDList, lookup in DataTable)
    // ============================================================================
    UFUNCTION(BlueprintCallable, Category = "Scatter")
    void CreateScatterPointsFromIDListAs(
        const TArray<int32>& IDList,
        UDataTable POITable,
        TArray<FScatterPoint>& OutPoints
    )
    {
        OutPoints.Empty();

        if (POITable == nullptr)
        {
            Log(f"[CreateScatterPointsFromIDListAs]: POITable is null");
            return;
        }

        int32 Index = 0;
        for (int32 TargetID : IDList)
        {
            FPOIInfo Info;
            if (!POITable.FindRow(FName(String::Conv_IntToString(TargetID)), Info))
            {
                continue;
            }

            FString PointNameStr = f"{Info.POIName.ToString()}";

            FScatterPoint P;
            P.POI_ID = Info.ID;
            P.Position = FVector::ZeroVector;
            P.YawRotation = 0.0f;
            P.ClusterID = -1;
            P.Radius = Info.NetRadius;
            P.PointName = FName(PointNameStr);

            P.POITags.Empty();
            P.POITags.Add(Info.POITag);
            P.POITags.Add(Info.POISizeTag);
            P.POITags.Add(Info.POIThemeTag);

            P.Grades.Empty(); // 如需保留 Info.Grades 再加回去

            OutPoints.Add(P);
            Index++;
        }
    }

    // ============================================================================
    // SplitPOIPointsByPOITags
    // ============================================================================
    UFUNCTION(BlueprintCallable, Category = "Scatter")
    void SplitPOIPointsByPOITags(
        const TArray<FScatterPoint>& AllPoints,
        TArray<FScatterPoint>& OutGameplay,
        TArray<FScatterPoint>& OutLandscape,
        TArray<FScatterPoint>& OutFunction,
        TArray<FScatterPoint>& OutUnknown
    )
    {
        OutGameplay.Empty();
        OutLandscape.Empty();
        OutFunction.Empty();
        OutUnknown.Empty();

        Log(f"[SplitPOIPoints] AllPoints={AllPoints.Num()}");
        if (AllPoints.Num() > 0)
        {
            const FScatterPoint& P0 = AllPoints[0];
            Log(f"[SplitPOIPoints] First PointName={P0.PointName.ToString()} POITags={P0.POITags.Num()}");
            for (const FGameplayTag& Tag : P0.POITags)
            {
                Log(f"  Tag: {Tag.ToString()}");
            }
        }


        const FGameplayTag GameplayTag  = FGameplayTag::RequestGameplayTag(n"POI.Gameplay");
        const FGameplayTag LandscapeTag = FGameplayTag::RequestGameplayTag(n"POI.Landscape");
        const FGameplayTag FunctionTag  = FGameplayTag::RequestGameplayTag(n"POI.Function");

        for (const FScatterPoint& P : AllPoints)
        {
            bool bMatched = false;

            for (const FGameplayTag& Tag : P.POITags)
            {
                if (Tag.MatchesTag(GameplayTag))      { OutGameplay.Add(P); bMatched = true; break; }
                else if (Tag.MatchesTag(LandscapeTag)){ OutLandscape.Add(P); bMatched = true; break; }
                else if (Tag.MatchesTag(FunctionTag)) { OutFunction.Add(P); bMatched = true; break; }
            }

            if (!bMatched)
            {
                OutUnknown.Add(P);
            }
        }

        Log(f"[Scatter][SplitPOIPoints] Total={AllPoints.Num()} Gameplay={OutGameplay.Num()} Landscape={OutLandscape.Num()} Function={OutFunction.Num()} Unknown={OutUnknown.Num()}");
    }

    // ============================================================================
    // SplitPOIPointsBySizeTags
    // ============================================================================
    UFUNCTION(BlueprintCallable, Category = "Scatter")
    void SplitPOIPointsBySizeTags(
        const TArray<FScatterPoint>& AllPoints,
        TArray<FScatterPoint>& OutXXL,
        TArray<FScatterPoint>& OutXL,
        TArray<FScatterPoint>& OutL,
        TArray<FScatterPoint>& OutM,
        TArray<FScatterPoint>& OutS,
        TArray<FScatterPoint>& OutXS,
        TArray<FScatterPoint>& OutUnknown
    )
    {
        OutXXL.Empty();
        OutXL.Empty();
        OutL.Empty();
        OutM.Empty();
        OutS.Empty();
        OutXS.Empty();
        OutUnknown.Empty();

        const FGameplayTag TagXXL = FGameplayTag::RequestGameplayTag(n"POI.Size.XXL");
        const FGameplayTag TagXL  = FGameplayTag::RequestGameplayTag(n"POI.Size.XL");
        const FGameplayTag TagL   = FGameplayTag::RequestGameplayTag(n"POI.Size.L");
        const FGameplayTag TagM   = FGameplayTag::RequestGameplayTag(n"POI.Size.M");
        const FGameplayTag TagS   = FGameplayTag::RequestGameplayTag(n"POI.Size.S");
        const FGameplayTag TagXS  = FGameplayTag::RequestGameplayTag(n"POI.Size.XS");

        for (const FScatterPoint& P : AllPoints)
        {
            bool bMatched = false;

            for (const FGameplayTag& Tag : P.POITags)
            {
                if (Tag.MatchesTag(TagXXL))      { OutXXL.Add(P); bMatched = true; break; }
                else if (Tag.MatchesTag(TagXL))  { OutXL.Add(P); bMatched = true; break; }
                else if (Tag.MatchesTag(TagL))   { OutL.Add(P); bMatched = true; break; }
                else if (Tag.MatchesTag(TagM))   { OutM.Add(P); bMatched = true; break; }
                else if (Tag.MatchesTag(TagS))   { OutS.Add(P); bMatched = true; break; }
                else if (Tag.MatchesTag(TagXS))  { OutXS.Add(P); bMatched = true; break; }
            }

            if (!bMatched)
            {
                OutUnknown.Add(P);
            }
        }

        Log(f"[Scatter][SplitSizePoints] Total={AllPoints.Num()} XXL={OutXXL.Num()} XL={OutXL.Num()} L={OutL.Num()} M={OutM.Num()} S={OutS.Num()} XS={OutXS.Num()} Unknown={OutUnknown.Num()}");
    }



    // 把边界定义成一个圆形区域，在圆形上放很多id = -1的点，作为边界限制
    UFUNCTION(BlueprintCallable, Category = "Scatter")
    void AddWallPoints_WorldSpace(
        TArray<FScatterPoint>& Points,
        const FVector& Center,
        float32 BoundaryRadius,
        int32 WallCount,
        int32& Seed
    )
    {
        const float32 WallRadius = BoundaryRadius * 1.05f;
        const float32 WallPointRadius = BoundaryRadius * 0.05f;

        for (int32 i = 0; i < WallCount; i++)
        {
            float32 Angle = (TWO_PI * float32(i)) / float32(WallCount);
            //float32 Jitter = ScatterUtil::RandRangeSeed(Seed, -0.01f, 0.01f); // 轻微抖动
            float32 A = Angle;

            FVector Pos(
                Center.X + Math::Cos(A) * WallRadius,
                Center.Y + Math::Sin(A) * WallRadius,
                Center.Z
            );

            FScatterPoint P;
            P.POI_ID = -1;
            P.Position = Pos;
            P.YawRotation = 0.f;
            P.ClusterID = -1;
            P.Radius = WallPointRadius;
            P.PointName = FName("WallPoint");
            P.Grades.Empty();
            P.Grades.Add(int32(EScatterGrade::Landscape));
            P.Grades.Add(int32(EScatterGrade::Fixed));
            P.Grades.Add(int32(EScatterGrade::Auxiliary));

            Points.Add(P);
        }
    }

    // Relax (double-buffer + random order + inline compliance)
    UFUNCTION(BlueprintCallable, Category = "Scatter")
    void RelaxScatterPoints_DoubleBuffer(
        const TArray<FScatterPoint>& InPoints,
        UPCGMapScatterConfig Config,
        int32 Iterations,
        float32 BoundaryRadius,
        float32 Strength,
        float32 MassInfluence,
        const FVector& Center,
        int32& Seed,
        TArray<FScatterPoint>& OutPoints
    )
    {
        const int32 N = InPoints.Num();
        OutPoints = InPoints;

        if (N < 2 || Iterations <= 0)
            return;

        TArray<FSimPoint> SP;
        ScatterUtil::BuildSimPoints(InPoints, Config, BoundaryRadius, Center, SP);

        TArray<FSimPoint> Cur = SP;
        TArray<FSimPoint> Next = SP;

        const float32 EPS = KINDA_SMALL_NUMBER;
        TArray<int32> Order;
        TArray<bool> bViolates;
        bViolates.SetNum(N);
        int32 LastViolatesCount = -1;

        for (int32 Iter = 0; Iter < Iterations; Iter++)
        {
            // 每轮开始：Next 复制 Cur（写缓冲初始化）
            Next = Cur;

            // 随机顺序
            ScatterUtil::BuildRandomOrder(N, Seed, Order);

            for (int32 ii = 0; ii < N; ii++)
            {
                int32 i = Order[ii];
                const FSimPoint& A = Cur[i];
                const bool bAFixed = A.Grades.Contains(int32(EScatterGrade::Fixed));

                for (int32 jj = ii + 1; jj < N; jj++)
                {
                    int32 j = Order[jj];
                    const FSimPoint& B = Cur[j];
                    const bool bBFixed = B.Grades.Contains(int32(EScatterGrade::Fixed));

                    FVector2D Dir = A.Pos - B.Pos;
                    float32 Dist = float32(Dir.Size());

                    if (Dist < EPS)
                    {
                        Dir = FVector2D(
                            ScatterUtil::RandRangeSeed(Seed, -1.f, 1.f),
                            ScatterUtil::RandRangeSeed(Seed, -1.f, 1.f)
                        );
                        Dist = float32(Dir.Size());
                    }

                    const float32 MinDist = A.Radius + B.Radius;
                    const float32 ExtraGapA = A.ExtraGap;
                    const float32 ExtraGapB = B.ExtraGap;
                    float32 ExtraGap = Math::Min(ExtraGapA, ExtraGapB);
                    float32 TargetDist = 1.f * (A.Radius + B.Radius + ExtraGap);

                    // 软斥力范围（归一化尺度）
                    const float32 SoftRange = 0.1f * (A.Radius + B.Radius + ExtraGap); // 可调 0.1~0.3

                    float32 Required = 0.f;

                    // 强力区间
                    if (Dist < TargetDist)
                    {
                        Required = TargetDist - Dist;
                    }
                    // 软斥力区间（注意用正值）
                    else if (Dist < TargetDist + SoftRange)
                    {
                        float32 t = (TargetDist + SoftRange - Dist) / SoftRange; // 0..1
                        Required = (TargetDist + SoftRange - Dist) * (0.15f + 0.25f * t); // 弱推力
                    }
                    else
                    {
                        continue;
                    }
                    float32 SoftOverlap = Required * Strength * 1.0f;


                    const FVector2D NDir = Dir / Dist;
                    if (!bAFixed && !bBFixed)
                    {
                        float32 WeightA = 1.f / Math::Max(A.Radius, EPS);
                        float32 WeightB = 1.f / Math::Max(B.Radius, EPS);
                        float32 SumW = WeightA + WeightB;

                        float32 Equal = SoftOverlap * 0.5f;
                        float32 MassA = SoftOverlap * (WeightA / SumW);
                        float32 MassB = SoftOverlap * (WeightB / SumW);

                        Next[i].Pos += NDir * Math::Lerp(Equal, MassA, MassInfluence);
                        Next[j].Pos -= NDir * Math::Lerp(Equal, MassB, MassInfluence);
                    }
                    else if (bAFixed && !bBFixed)
                    {
                        Next[j].Pos -= NDir * SoftOverlap;
                    }
                    else if (!bAFixed && bBFixed)
                    {
                        Next[i].Pos += NDir * SoftOverlap;
                    }

                    // 用 Next 的位置做二次硬约束
                    FVector2D NewDir = Next[i].Pos - Next[j].Pos;
                    float32 NewDist = float32(NewDir.Size());

                    if (NewDist < MinDist && NewDist > EPS)
                    {
                        float32 Missing = MinDist - NewDist;
                        FVector2D FixDir = NewDir / NewDist;

                        if (!bAFixed && !bBFixed)
                        {
                            float32 WeightA2 = 1.f / Math::Max(A.Radius, EPS);
                            float32 WeightB2 = 1.f / Math::Max(B.Radius, EPS);
                            float32 SumW2 = WeightA2 + WeightB2;

                            float32 Equal2 = Missing * 0.5f;
                            float32 MassA2 = Missing * (WeightA2 / SumW2);
                            float32 MassB2 = Missing * (WeightB2 / SumW2);

                            Next[i].Pos += FixDir * Math::Lerp(Equal2, MassA2, MassInfluence);
                            Next[j].Pos -= FixDir * Math::Lerp(Equal2, MassB2, MassInfluence);
                        }
                        else if (bAFixed && !bBFixed)
                        {
                            Next[j].Pos -= FixDir * Missing;
                        }
                        else if (!bAFixed && bBFixed)
                        {
                            Next[i].Pos += FixDir * Missing;
                        }
                    }
                }
            }

            ScatterUtil::RehomeOutOfBoundsPoints(Next, 0.03f, 0.1f, Seed);

            // 每 5 轮抖一下
            if ((Iter % 5) == 0)
            {
                ScatterUtil::ApplyJitter(Next, Seed, 0.01f);
            }

            ScatterUtil::EvaluateViolations_FinalPositions(Next, BoundaryRadius, bViolates);

            TArray<FString> ViolatesList;

            // O(N) 更新合规状态 + 只处理 Violates 改名
            bool bAllValid = true;
            for (int32 i = 0; i < N; i++)
            {
                FSimPoint& P = Next[i];
                P.bValid = !bViolates[i];

                if (bViolates[i])
                {
                    FString NameStr = P.PointName.ToString();
                    if (!NameStr.Contains("_Violates"))
                    {
                        P.PointName = FName(f"{NameStr}_Violates");
                    }

                    // 收集日志（名称 + ID）
                    ViolatesList.Add(f"{P.PointName.ToString()}(ID={P.POI_ID})");

                    bAllValid = false;
                }
                else
                {
                    FString NameStr = P.PointName.ToString();
                    NameStr = NameStr.Replace("_Violates", "");
                    P.PointName = FName(NameStr);
                }
            }

            if (!bAllValid)
            {
                if (ViolatesList.Num() != LastViolatesCount)
                {
                    FString Joined = "";
                    for (int32 k = 0; k < ViolatesList.Num(); k++)
                    {
                        if (k > 0) { Joined += ", "; }
                        Joined += ViolatesList[k];
                    }
                    //Log(f"[RelaxScatterPoints_DoubleBuffer] Iter {Iter} Violates: {Joined}");
                    LastViolatesCount = ViolatesList.Num();
                }
            }

            if (bAllValid)
            {
                Cur = Next;
                Log(f"[RelaxScatterPoints_DoubleBuffer] All points valid at iteration {Iter}, early exit.");
                break; // early exit
            }
            Cur = Next;
        }

        ScatterUtil::WriteBackSimPoints(Cur, BoundaryRadius, Center, OutPoints);
    }

    UFUNCTION(BlueprintCallable, Category = "Scatter")
    void CleanFixedTagBeforeRelax(
        TArray<FScatterPoint>& Points
    )
    {
        for (int32 i = 0; i < Points.Num(); i++)
        {
            FScatterPoint& P = Points[i];
            if (!P.Grades.Contains(int32(EScatterGrade::Auxiliary)))
            {
                if(!P.Grades.Contains(int32(EScatterGrade::Special)))
                {
                    P.Grades.Remove(int32(EScatterGrade::Fixed));
                }
            }
        }
    }

    // ============================================================================
    // RelaxScatterPointsDirectly (mutual repulsion only, no extra distance)
    // ============================================================================
    UFUNCTION(BlueprintCallable, Category = "Scatter")
    void RelaxScatterPointsDirectly(
        const TArray<FScatterPoint>& InPoints,
        UPCGMapScatterConfig Config,
        int32 Iterations,
        float32 BoundaryRadius,
        float32 HardDist,
        float32 Strength,
        float32 MassInfluence,
        const FVector& Center,
        int32& Seed,
        TArray<FScatterPoint>& OutPoints,
        bool bRefreshInvalids = false
    )
    {
        const int32 N = InPoints.Num();
        OutPoints = InPoints;

        if (N < 2 || Iterations <= 0)
            return;

        // ================= Sim Points =================
        TArray<FSimPoint> SP;
        ScatterUtil::BuildSimPoints(InPoints, Config, BoundaryRadius, Center, SP);

        const float32 EPS = KINDA_SMALL_NUMBER;

        // ================= Relax Iterations =================
        for (int32 Iter = 0; Iter < Iterations; Iter++)
        {
            for (int32 i = 0; i < N; i++)
            {
                FSimPoint& A = SP[i];

                if (A.Grades.Contains(int32(EScatterGrade::Auxiliary)))
                {
                    continue;
                }

                const bool bAFixed = A.Grades.Contains(int32(EScatterGrade::Fixed));

                for (int32 j = i + 1; j < N; j++)
                {
                    FSimPoint& B = SP[j];

                    if (B.Grades.Contains(int32(EScatterGrade::Auxiliary)))
                        continue;

                    const bool bBFixed = B.Grades.Contains(int32(EScatterGrade::Fixed));

                    // 两个都 Fixed：不处理
                    if (bAFixed && bBFixed)
                        continue;

                    FVector2D Dir = A.Pos - B.Pos;
                    float32 Dist = float32(Dir.Size());

                    if (Dist < EPS)
                    {
                        Dir = FVector2D(
                            ScatterUtil::RandRangeSeed(Seed, -1.f, 1.f),
                            ScatterUtil::RandRangeSeed(Seed, -1.f, 1.f)
                        );
                        Dist = float32(Dir.Size());
                    }

                    const float32 MinDist = A.Radius + B.Radius + HardDist/BoundaryRadius;
                    if (Dist >= MinDist)
                        continue;

                    const FVector2D NDir = Dir / Dist;

                    float32 Required = MinDist - Dist;
                    float32 SoftOverlap = Required * Strength;

                    float32 WeightA = 1.f / Math::Max(A.Radius, EPS);
                    float32 WeightB = 1.f / Math::Max(B.Radius, EPS);
                    float32 SumW = WeightA + WeightB;

                    float32 Equal = SoftOverlap * 0.5f;
                    float32 MassA = SoftOverlap * (WeightA / SumW);
                    float32 MassB = SoftOverlap * (WeightB / SumW);

                    if (!bAFixed && !bBFixed)
                    {
                        A.Pos += NDir * Math::Lerp(Equal, MassA, MassInfluence);
                        B.Pos -= NDir * Math::Lerp(Equal, MassB, MassInfluence);
                    }
                    else if (bAFixed && !bBFixed)
                    {
                        B.Pos -= NDir * SoftOverlap;
                    }
                    else if (!bAFixed && bBFixed)
                    {
                        A.Pos += NDir * SoftOverlap;
                    }

                    // ---------- Hard Clamp ----------
                    FVector2D NewDir = A.Pos - B.Pos;
                    float32 NewDist = float32(NewDir.Size());

                    if (NewDist < MinDist && NewDist > EPS)
                    {
                        float32 Missing = MinDist - NewDist;
                        FVector2D FixDir = NewDir / NewDist;

                        if (!bAFixed && !bBFixed)
                        {
                            float32 WeightA2 = 1.f / Math::Max(A.Radius, EPS);
                            float32 WeightB2 = 1.f / Math::Max(B.Radius, EPS);
                            float32 SumW2 = WeightA2 + WeightB2;

                            float32 Equal2 = Missing * 0.5f;
                            float32 MassA2 = Missing * (WeightA2 / SumW2);
                            float32 MassB2 = Missing * (WeightB2 / SumW2);

                            A.Pos += FixDir * Math::Lerp(Equal2, MassA2, MassInfluence);
                            B.Pos -= FixDir * Math::Lerp(Equal2, MassB2, MassInfluence);
                        }
                        else if (bAFixed && !bBFixed)
                        {
                            B.Pos -= FixDir * Missing;
                        }
                        else if (!bAFixed && bBFixed)
                        {
                            A.Pos += FixDir * Missing;
                        }
                    }
                }

                // ---------- Boundary ----------
                if (bAFixed)
                    continue;

                float32 D = float32(A.Pos.Size());
                float32 MaxD = 1.f - A.Radius;
                if (D > MaxD && D > EPS)
                {
                    A.Pos = (A.Pos / D) * MaxD;
                }
            }
        }


        if (bRefreshInvalids)
        {
            TArray<bool> bViolates;
            ScatterUtil::EvaluateViolations_FinalPositions(SP, BoundaryRadius, bViolates);

            for (int32 i = 0; i < SP.Num(); i++)
            {
                FSimPoint& P = SP[i];
                P.bValid = !bViolates[i];
                if (bViolates[i])
                {
                    P.Grades.Add(int32(EScatterGrade::Invalid));
                    FString NameStr = P.PointName.ToString();
                    if (!NameStr.Contains("_Violates"))
                    {
                        P.PointName = FName(f"{NameStr}_Violates");
                    }
                }
                else
                {
                    FString NameStr = P.PointName.ToString();
                    NameStr = NameStr.Replace("_Violates", "");
                    P.PointName = FName(NameStr);
                }
            }
        }

        // ================= Write Back =================
        ScatterUtil::WriteBackSimPoints(SP, BoundaryRadius, Center, OutPoints);
    }


    UFUNCTION(BlueprintCallable)
    bool GetPCGLevelGlobalConfig(int32 ModeMapDifficultID, UPCGLevelGlobalConfig& PCGLevelGlobalConfig)
    {
        UDataTable TDataTable;
        UObject TempTableObject = LoadObject(this, "/NeonBaseGame/PCG/Configs/DT_PCGGameModeMapConfig");

        if(!IsValid(TempTableObject))
        {
            return false;
        }

        TDataTable = Cast<UDataTable>(TempTableObject);

        if(!IsValid(TDataTable))
        {
            return false;
        }

        FPCGLevelGlobalConfigRow Temp;
        if (!TDataTable.FindRow(FName(String::Conv_IntToString(ModeMapDifficultID)), Temp))
        {
            return false;
        }

        if (Temp.PCGLevelGlobalConfig.IsNull())
        {
            return false;
        }

        UObject TempObject = LoadObject(this, Temp.PCGLevelGlobalConfig.ToString());

        PCGLevelGlobalConfig = Cast<UPCGLevelGlobalConfig>(TempObject);

        if (!IsValid(PCGLevelGlobalConfig))
        {
            return false;
        }

        return true;
    }

    UFUNCTION(BlueprintCallable, BlueprintPure)
    bool FindPOIInfo(FName POIIDString, FPOIInfo& OutInfo)
    {
        UDataTable TDataTable;
        UObject TempTableObject = LoadObject(this, "/NeonBaseGame/PCG/ToolsHoudini/DT_AllPOIInfo");
        
        if(!IsValid(TempTableObject))
        {
            return false;
        }

        TDataTable = Cast<UDataTable>(TempTableObject);

        if(!IsValid(TDataTable))
        {
            return false;
        }
        return TDataTable.FindRow(POIIDString, OutInfo);
    } 

    UFUNCTION(BlueprintCallable, BlueprintPure)
    TArray<FPOIInfo> GetPOIInfoFromDataTable(UDataTable POITable)
    {
        TArray<FPOIInfo> Result;
        POITable.GetAllRows(Result);
        return Result;
    } 

    // ============================================================================
    //处理主线任务list，包括撤离任务点的特殊处理
    // ============================================================================
    UFUNCTION(BlueprintCallable, Category = "Scatter")
    void HandleMainTaskPOI(
        const TArray<FScatterPoint>& AllPoints,
        UPCGMapScatterConfig Config,
        TArray<int32> MainTaskPOIIDs,
        float32 BoundaryRadius,
        TArray<FScatterPoint>& OutPoints,
        int32& Seed
    )
    {
        OutPoints.Empty();

        // 目标标签：撤离任务
        const FGameplayTag TrainStationTag = FGameplayTag::RequestGameplayTag(n"POI.Gameplay.Level3.TrainStation");
        const FGameplayTag TailRaftTag = FGameplayTag::RequestGameplayTag(n"POI.Gameplay.Level3.TailRaft");

        TSet<int32> MainTaskIDSet;
        for (int32 ID : MainTaskPOIIDs)
        {
            MainTaskIDSet.Add(ID);
        }

        // --- 新增：检测主线是否含 Fixed，有则 Warning 并清除 Fixed ---
        TArray<FScatterPoint> WorkingPoints = AllPoints;
        bool bFoundFixed = false;
        for (int32 i = 0; i < WorkingPoints.Num(); i++)
        {
            FScatterPoint& P = WorkingPoints[i];
            if (!MainTaskIDSet.Contains(P.POI_ID))
            {
                continue;
            }
            if (P.Grades.Contains(int32(EScatterGrade::Fixed)))
            {
                bFoundFixed = true;
                P.Grades.Remove(int32(EScatterGrade::Fixed));
            }
        }
        if (bFoundFixed)
        {
            Warning(f"[HandleMainTaskPOI]: MainTask POI contains Fixed grade, cleared before processing.");
        }
        // --- 新增结束 ---

        TArray<FScatterPoint> EvacPoints;
        TArray<FScatterPoint> NormalPoints;

        // 先按 ID 过滤并分类
        for (const FScatterPoint& P : WorkingPoints)
        {
            if (!MainTaskIDSet.Contains(P.POI_ID))
            {
                continue;
            }

            bool bIsEvac = false;
            for (const FGameplayTag& Tag : P.POITags)
            {
                if (Tag.MatchesTag(TrainStationTag) || Tag.MatchesTag(TailRaftTag))
                {
                    bIsEvac = true;
                    break;
                }
            }

            if (bIsEvac)
            {
                EvacPoints.Add(P);
            }
            else
            {
                NormalPoints.Add(P);
            }
        }
        Log(f"[HandleMainTaskPOI]: Found {EvacPoints.Num()} evac points and {NormalPoints.Num()} normal main task points.");

        const int32 TotalMain = EvacPoints.Num() + NormalPoints.Num();
        if (TotalMain <= 0)
        {
            Log(f"[HandleMainTaskPOI]: No main task POI points found.");
            return;
        }

        // 交错排列：撤离、普通、撤离、普通……
        TArray<FScatterPoint> OrderedMain;
        int32 EvacIndex = 0;
        int32 NormalIndex = 0;
        bool bTakeEvac = true;

        while (EvacIndex < EvacPoints.Num() || NormalIndex < NormalPoints.Num())
        {
            if (bTakeEvac && EvacIndex < EvacPoints.Num())
            {
                int32 Index = EvacIndex;
                EvacIndex += 1;
                OrderedMain.Add(EvacPoints[Index]);
            }
            else if (NormalIndex < NormalPoints.Num())
            {
                int32 Index = NormalIndex;
                NormalIndex += 1;
                OrderedMain.Add(NormalPoints[Index]);
            }
            else if (EvacIndex < EvacPoints.Num())
            {
                int32 Index = EvacIndex;
                EvacIndex += 1;
                OrderedMain.Add(EvacPoints[Index]);
            }
            bTakeEvac = !bTakeEvac;
        }

        TArray<FString> OrderedMainNames;
        for (const FScatterPoint& P : OrderedMain)
        {
            OrderedMainNames.Add(P.PointName.ToString());
        }
        FString StrMainNames = String::JoinStringArray(OrderedMainNames, ",");
        Log(f"[HandleMainTaskPOI]: Ordered main task POI names: {StrMainNames}");
        //Log(f"[HandleMainTaskPOI]: Ordered main task POI count: {OrderedMain.Num()}");

        const float32 AngleStep = TWO_PI / float32(OrderedMain.Num());

        // 计算新位置（围绕原点均匀分布 + 半径随机） + 随机朝向
        TMap<int32, FPOIPlacement> NewPlacements;
        for (int32 i = 0; i < OrderedMain.Num(); i++)
        {
            FScatterPoint& P = OrderedMain[i];

            bool bIsTrainStation = false;
            bool bIsEvac = false;
            for (const FGameplayTag& Tag : P.POITags)
            {
                if (Tag.MatchesTag(TrainStationTag))
                {
                    bIsTrainStation = true;
                    bIsEvac = true;
                    break;
                }
                if (Tag.MatchesTag(TailRaftTag))
                {
                    bIsEvac = true;
                }
            }

            float32 MinR = 0.f;
            float32 MaxR = Config.MainTaskBoundary;

            if (bIsEvac)
            {
                MinR = Config.MainTaskBoundary;
                MaxR = BoundaryRadius;
            }

            if (MaxR < MinR)
            {
                MaxR = MinR;
            }

            float32 Angle = AngleStep * float32(i);
            float32 AngleJitter = ScatterUtil::RandRangeSeed(Seed, -0.25f, 0.25f) * AngleStep;
            float32 FinalAngle = Angle + AngleJitter;

            float32 R = ScatterUtil::RandRangeSeed(Seed, MinR, MaxR);


            // TrainStation: 直接贴边(内切) + 面朝圆心 + Fixed
            if (bIsTrainStation)
            {
                R = BoundaryRadius - P.Radius;
                if (R < 0.f)
                {
                    R = 0.f;
                }
            }

            FVector NewPos(
                Math::Cos(FinalAngle) * R,
                Math::Sin(FinalAngle) * R,
                P.Position.Z
            );

            FPOIPlacement Placement;
            Placement.Position = NewPos;

            if (bIsTrainStation)
            {
                // 朝向圆心
                FVector DirToCenter = FVector(-NewPos.X, -NewPos.Y, 0.f);
                float32 YawRad = Math::Atan2(DirToCenter.Y, DirToCenter.X);
                Placement.Yaw = Math::RadiansToDegrees(YawRad);
            }
            else
            {
                Placement.Yaw = ScatterUtil::RandRangeSeed(Seed, 0.f, 360.f);
            }
            NewPlacements.Add(P.POI_ID, Placement);
        }


        // --- 只固定 TrainStation，先松弛主线 ---
        TArray<FScatterPoint> MainTaskPoints;
        MainTaskPoints.Empty();

        // 把主线点打包（TrainStation 固定，其余不固定）
        for (const FScatterPoint& P : WorkingPoints)
        {
            if (!NewPlacements.Contains(P.POI_ID))
            {
                continue;
            }

            FScatterPoint Copy = P;
            FPOIPlacement Placement = NewPlacements[P.POI_ID];
            Copy.Position = Placement.Position;
            Copy.YawRotation = Placement.Yaw;

            // 只固定 TrainStation
            bool bIsTrainStation = false;
            for (const FGameplayTag& Tag : Copy.POITags)
            {
                if (Tag.MatchesTag(TrainStationTag))
                {
                    bIsTrainStation = true;
                    break;
                }
            }
            if (bIsTrainStation)
            {
                Copy.Grades.Add(int32(EScatterGrade::Fixed));
            }

            MainTaskPoints.Add(Copy);
        }

        TArray<FScatterPoint> RelaxedMainTaskPoints;
        RelaxScatterPointsDirectly(
            MainTaskPoints,
            Config,
            10,                 // Iterations: 你可以调
            BoundaryRadius,
            1000.f,             // HardDist
            0.6f,               // Strength
            1.0f,               // MassInfluence
            FVector(0, 0, 0),   // Center
            Seed,
            RelaxedMainTaskPoints
        );

        // --- 松弛后把主线全部钉住 ---
        for (int32 i = 0; i < RelaxedMainTaskPoints.Num(); i++)
        {
            RelaxedMainTaskPoints[i].Grades.Add(int32(EScatterGrade::Fixed));
            RelaxedMainTaskPoints[i].Grades.Add(int32(EScatterGrade::Special));
        }

        // 用松弛后的主线点覆盖输出
        TMap<int32, FScatterPoint> RelaxedMainMap;
        for (const FScatterPoint& P : RelaxedMainTaskPoints)
        {
            RelaxedMainMap.Add(P.POI_ID, P);
        }

        for (const FScatterPoint& P : WorkingPoints)
        {
            if (RelaxedMainMap.Contains(P.POI_ID))
            {
                OutPoints.Add(RelaxedMainMap[P.POI_ID]);
            }
            else
            {
                OutPoints.Add(P);
            }
        }
        Log(f"[HandleMainTaskPOI]: All poi count: {OutPoints.Num()}, done.");
    }

    //============================================================================
    // 处理雷达站点位优化
    //============================================================================
    // 组合生成：从 Src 里选 Need 个
    void BuildCombos_Int32(
        const TArray<int32>& Src,
        int32 Start,
        int32 Need,
        TArray<int32>& Cur,
        TArray<FIntArray>& Out
    )
    {
        if (Need == 0)
        {
            FIntArray Item;
            Item.Values = Cur;
            Out.Add(Item);
            return;
        }

        for (int32 i = Start; i <= Src.Num() - Need; i++)
        {
            Cur.Add(Src[i]);
            BuildCombos_Int32(Src, i + 1, Need - 1, Cur, Out);
            Cur.RemoveAt(Cur.Num() - 1);
        }
    }

    // 找雷达站主函数
    UFUNCTION(BlueprintCallable, Category = "Scatter")
    void HandleRadarStation(
        const TArray<FScatterPoint>& AllPoints,
        float32 BoundaryRadius,
        TArray<FScatterPoint>& OutPoints,
    )
    {
        OutPoints = AllPoints;

        if (AllPoints.Num() == 0 || BoundaryRadius <= 0.f)
        {
            return;
        }

        const FGameplayTag TrainStationTag = FGameplayTag::RequestGameplayTag(n"POI.Gameplay.Level3.RadarStation");
        
        const FGameplayTag TagL = FGameplayTag::RequestGameplayTag(n"POI.Size.L");

        // 收集雷达站索引 & L 点索引
        TArray<int32> RadarIndices;
        TArray<int32> LIndices;

        for (int32 i = 0; i < AllPoints.Num(); i++)
        {
            const FScatterPoint& P = AllPoints[i];

            bool bIsRadar = false;
            bool bIsL = false;

            for (const FGameplayTag& Tag : P.POITags)
            {
                if (Tag.MatchesTag(TrainStationTag)) { bIsRadar = true; }
                if (Tag.MatchesTag(TagL)) { bIsL = true; }
            }

            if (bIsRadar)
            {
                RadarIndices.Add(i);
            }

            if (bIsL && !P.Grades.Contains(int32(EScatterGrade::Fixed)))
            {
                LIndices.Add(i);
            }
        }

        Log(f"[HandleRadarStation] Found {RadarIndices.Num()} Radar points and {LIndices.Num()} flexible L points.");


        if (RadarIndices.Num() == 0 || LIndices.Num() == 0)
        {
            return;
        }

        float32 RadarRadius = 0.5f * BoundaryRadius;
        float32 RadarRadiusSq = RadarRadius * RadarRadius;

        int32 RadarCount = RadarIndices.Num();
        if (RadarCount > 3) { RadarCount = 3; }

        if (LIndices.Num() < RadarCount)
        {
            return;
        }

        // 统一组合搜索
        TArray<FIntArray> Combos;
        TArray<int32> Cur;
        BuildCombos_Int32(LIndices, 0, RadarCount, Cur, Combos);

        float32 BestScore = -1;
        TArray<int32> BestLChoice;

        for (const FIntArray& Choice : Combos)
        {
            float32 Score = ScatterUtil::CountCoverage(AllPoints, Choice.Values, BoundaryRadius);
            if (Score > BestScore)
            {
                BestScore = Score;
                BestLChoice = Choice.Values;
            }
        }

        TArray<FString> BestChoiceStrs;
        for (int32 ID : BestLChoice)
        {
            BestChoiceStrs.Add(String::Conv_IntToString(ID));
        }
        FString BestChoiceStr = String::JoinStringArray(BestChoiceStrs, ",");

        Log(f"[HandleRadarStation] Best radar coverage score: {BestScore} Choice: [{BestChoiceStr}]");

        if (BestLChoice.Num() < RadarCount)
        {
            return;
        }

        // 位置交换：雷达站 <-> 最优 L 点
        for (int32 i = 0; i < RadarCount; i++)
        {
            int32 RadarIdx = RadarIndices[i];
            int32 LIdx = BestLChoice[i];

            FVector TmpPos = OutPoints[RadarIdx].Position;
            float32 TmpYaw = OutPoints[RadarIdx].YawRotation;

            OutPoints[RadarIdx].Position = OutPoints[LIdx].Position;
            OutPoints[RadarIdx].YawRotation = OutPoints[LIdx].YawRotation;
            OutPoints[RadarIdx].Grades.Add(int32(EScatterGrade::Special));

            OutPoints[LIdx].Position = TmpPos;
            OutPoints[LIdx].YawRotation = TmpYaw;

            Log(f"[HandleRadarStation] Swapped Radar POI ID={OutPoints[RadarIdx].POI_ID} with L POI ID={OutPoints[LIdx].POI_ID}");
        }
    }

    //============================================================================
    UFUNCTION(BlueprintCallable, Category = "Scatter")
    void UniformScatterPointsNonFixed(
        TArray<FScatterPoint>& Points,
        float32 BoundaryRadius,
        const FVector& Center,
        int32 Seed,
        float32 JitterStrength
    )
    {
        if (BoundaryRadius <= 0.f || Points.Num() == 0)
        {
            return;
        }

        // 收集非 Fixed 点 + 索引
        TArray<FScatterPoint> NonFixed;
        TArray<int32> NonFixedIndices;
        NonFixed.Empty();
        NonFixedIndices.Empty();

        for (int32 i = 0; i < Points.Num(); i++)
        {
            if (!Points[i].Grades.Contains(int32(EScatterGrade::Fixed)))
            {
                NonFixedIndices.Add(i);
                NonFixed.Add(Points[i]);
            }
        }

        if (NonFixed.Num() == 0)
        {
            return;
        }

        // 只对非 Fixed 均匀散布（调用 C++ 的函数）
        UniformScatterPoints(
            NonFixed, BoundaryRadius, Center, Seed, JitterStrength
        );

        // 写回原数组
        for (int32 i = 0; i < NonFixedIndices.Num(); i++)
        {
            int32 Index = NonFixedIndices[i];
            // 只更新位置/朝向，保留原 tag/grade
            Points[Index].Position = NonFixed[i].Position;
            Points[Index].YawRotation = NonFixed[i].YawRotation;
        }
    }

    UFUNCTION(BlueprintCallable, Category = "Scatter")
    void BuildLegendStreams(
    const TArray<FScatterPoint>& PointStream,
    TArray<FScatterPoint>& CleanStream,
    TArray<FScatterPoint>& AllPoints
    )
    {
        CleanStream.Empty();
        AllPoints.Empty();

        // 1) 清理辅助点 -> CleanStream
        for (const FScatterPoint& P : PointStream)
        {
            if (!P.Grades.Contains(int32(EScatterGrade::Auxiliary)))
            {
                CleanStream.Add(P);
            }
        }

        // 2) 不清理的原始点 -> AllPoints
        for (const FScatterPoint& P : PointStream)
        {
            AllPoints.Add(P);
        }

        // 3) 加图例点
        TArray<FScatterPoint> LegendPoints = ScatterUtil::BuildLegendPoints();
        for (const FScatterPoint& P : LegendPoints)
        {
            AllPoints.Add(P);
        }
    }
    
}
