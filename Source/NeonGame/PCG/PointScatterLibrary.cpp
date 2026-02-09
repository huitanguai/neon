

#include "PointScatterLibrary.h"
#include "CoreMinimal.h"

#include "Engine/DataTable.h"
#include "Task/TaskStateTreeType.h" // 需要使用一个结构体

// Texture2D + mipmap
#include "Engine/Texture2D.h"
#include "Rendering/Texture2DResource.h"
#include "PixelFormat.h"
#include "DrawDebugHelpers.h"
#include "Components/SplineComponent.h"

#include "Misc/Paths.h"
#include "Misc/FileHelper.h"
#include "HAL/FileManager.h"

#if WITH_EDITOR
#include "Editor/UnrealEd/Public/ComponentVisualizer.h"
#include "Components/TextRenderComponent.h"

#endif

DEFINE_LOG_CATEGORY_STATIC(LogScatterSpline, Log, All);

namespace ScatterGrade
{
    static constexpr int32 Fixed = 99; // grade containing 99 means it is a fixed point
    static constexpr int32 TrainstationLogic = 3;
    static constexpr int32 LandscapePOI = 2;
    static constexpr int32 TailLogic = 8;
}

// ============================================================================
// Scatter Simulation (Relax internal)
// ============================================================================
namespace ScatterSim
{
    struct FSimPoint
    {
        FVector2D Pos;
        float Radius;
        float YawRotation;
        int32 POI_ID;
        FName PointName;
        TArray<int32> Grades;

        // ---- Stuck State ----
        //int32 ViolationCountThisIter = 0;
        //int32 ConsecutiveViolationFrames = 0;
        //bool bIsStuck = false;
    };
}


// ============================================================================
// 内部 Fibonacci Disk
// ============================================================================
namespace ScatterInternal
{
    void FibonacciDisk_WithSeed(
        int32 Count,
        float BoundaryRadius,
        const FVector& Center,
        FRandomStream& Stream,
        float JitterStrength,
        TArray<FVector>& OutPositions
    )
    {
        OutPositions.Empty();
        OutPositions.Reserve(Count);

        if (Count <= 0 || BoundaryRadius <= 0.f)
            return;

        const float GoldenAngle = PI * (3.0f - FMath::Sqrt(5.0f));
        const float GlobalAngleOffset = Stream.FRandRange(0.f, 2.f * PI);
        const float AvgSpacing = BoundaryRadius / FMath::Sqrt((float)Count + 1);

        for (int32 i = 0; i < Count; ++i)
        {
            float t = (i + 0.5f) / (float)Count;
            float rNorm = FMath::Sqrt(t);
            float r = BoundaryRadius * rNorm;
            float theta = GlobalAngleOffset + i * GoldenAngle;

            FVector2D Pos2(
                r * FMath::Cos(theta),
                r * FMath::Sin(theta)
            );

            // Jitter
            if (JitterStrength > KINDA_SMALL_NUMBER)
            {
                FVector2D Radial = Pos2.GetSafeNormal();
                FVector2D Tangent(-Radial.Y, Radial.X);

                float Jitter = AvgSpacing * JitterStrength * Stream.FRandRange(-1.f, 1.f);
                Pos2 += Tangent * Jitter;

                float D = Pos2.Size();
                if (D > BoundaryRadius)
                    Pos2 *= (BoundaryRadius / D);
            }

            OutPositions.Add(Center + FVector(Pos2.X, Pos2.Y, 0.f));
        }
    }
}


// ============================================================================
// Shuffle Point Stream
// ============================================================================
void UPointScatterLibrary::ShufflePointStream(
    TArray<FScatterPoint>& Points,
    int32 Seed
)
{
    const int32 N = Points.Num();
    if (N <= 1)
    {
        return;
    }

    FRandomStream Stream(Seed);

    // Fisher–Yates Shuffle
    for (int32 i = N - 1; i > 0; --i)
    {
        const int32 j = Stream.RandRange(0, i);
        Points.Swap(i, j);
    }
}

// ============================================================================
// Fibonacci Uniform
// ============================================================================
void UPointScatterLibrary::UniformScatterPoints(
    TArray<FScatterPoint>& Points,
    float BoundaryRadius,
    const FVector& Center,
    int32 Seed,
    float JitterStrength
)
{
    if (BoundaryRadius <= 0.f || Points.Num() == 0)
        return;

    FRandomStream Stream(Seed);

    TArray<FVector> Pos;
    ScatterInternal::FibonacciDisk_WithSeed(
        Points.Num(), BoundaryRadius, Center,
        Stream, JitterStrength, Pos
    );

    for (int32 i = 0; i < Points.Num(); i++)
    {
        Points[i].Position = Pos[i];
        Points[i].YawRotation = Stream.FRandRange(0.f, 360.f);
    }
}

// ============================================================================
// Cluster
// ============================================================================
void UPointScatterLibrary::ClusterPointsByCenters(
    const TArray<FScatterPoint>& InPoints,
    const TArray<FVector>& Centers,
    float GatherStrength,
    TArray<FScatterPoint>& OutPoints
)
{
    OutPoints = InPoints;
    int32 N = InPoints.Num();
    int32 C = Centers.Num();

    if (N == 0 || C == 0)
        return;

    float Alpha = FMath::Clamp(GatherStrength, 0.f, 10.f);

    for (int32 i = 0; i < N; i++)
    {
        FScatterPoint& P = OutPoints[i];

        float BestD = FLT_MAX;
        int32 BestID = 0;

        for (int32 k = 0; k < C; k++)
        {
            float D2 = FVector::DistSquared(P.Position, Centers[k]);
            if (D2 < BestD)
            {
                BestD = D2;
                BestID = k;
            }
        }

        P.ClusterID = BestID;

        FVector Dir = Centers[BestID] - P.Position;
        float Dist = Dir.Size();
        if (Dist > KINDA_SMALL_NUMBER)
        {
            Dir /= Dist;
            P.Position += Dir * (Dist * Alpha * 0.1f);
        }
    }
}

// ============================================================================
// Draw Scatter Texture
// ============================================================================
UTexture2D* UPointScatterLibrary::BuildScatterPointTexture(
    const TArray<FScatterPoint>& Points,
    float BoundaryRadius,
    const FVector& Center
)
{
    int32 N = Points.Num();
    if (N == 0 || BoundaryRadius <= 0)
        return nullptr;

    UTexture2D* Tex = UTexture2D::CreateTransient(N, 1, PF_A32B32G32R32F);
    if (!Tex)
        return nullptr;

    Tex->SRGB = false;
    Tex->CompressionSettings = TC_VectorDisplacementmap;
    Tex->Filter = TF_Nearest;
    Tex->UpdateResource();

    FTexture2DMipMap& Mip = Tex->GetPlatformData()->Mips[0];
    void* Data = Mip.BulkData.Lock(LOCK_READ_WRITE);
    FLinearColor* Colors = reinterpret_cast<FLinearColor*>(Data);

    for (int32 i = 0; i < N; i++)
    {
        const FScatterPoint& P = Points[i];

        float nx = (P.Position.X - Center.X) / BoundaryRadius * 0.5f + 0.5f;
        float ny = (P.Position.Y - Center.Y) / BoundaryRadius * 0.5f + 0.5f;
        float r = P.Radius / BoundaryRadius;
        float cid = (float)P.ClusterID;

        Colors[i] = FLinearColor(nx, ny, r, cid);
    }

    Mip.BulkData.Unlock();
    Tex->UpdateResource();

    return Tex;
}

// ============================================================
// 临时。如果cluster id == 3 则在黑色区域。 所有为landscape的景观poi，id 1 结尾的不变，id 0 结尾的 +1；
//      如果cluster id ！= 3 则在白色区域。 所有为landscape的景观poi，id 0 结尾的不变，id 1 结尾的 -1；

void UPointScatterLibrary::AdjustLandscapePOIIDByCluster(
    const TArray<FScatterPoint>& InPoints,
    TArray<FScatterPoint>& OutPoints
)
{
    OutPoints = InPoints;

    for (FScatterPoint& P : OutPoints)
    {
        const int32 ID = P.POI_ID;
        const bool bIsLandscape = P.Grades.Contains(ScatterGrade::LandscapePOI);

        // 仅处理 landscape 的 POI
        if (!bIsLandscape)
        {
            continue;
        }

        const int32 LastDigit = ID % 10;
        const bool bEndsWith0 = (LastDigit == 0);
        const bool bEndsWith1 = (LastDigit == 1);
        const bool bInBlackRegion = (P.ClusterID == 3);

        if (bInBlackRegion)
        {
            // 黑色区域：0 → +1，1 → 不变
            if (bEndsWith0)
            {
                P.POI_ID = ID + 1;
            }
        }
        else
        {
            // 白色区域：1 → -1，0 → 不变
            if (bEndsWith1)
            {
                P.POI_ID = ID - 1;
            }
        }
    }
}

void UPointScatterLibrary::ClearScatterDebugCircles(UObject* WorldContextObject)
{
#if WITH_EDITOR
    if (!WorldContextObject)
        return;

    UWorld* World = WorldContextObject->GetWorld();
    if (!World)
        return;

    // ================= 清空上一轮 Debug Circle =================
    FlushPersistentDebugLines(World);
#endif
}

void UPointScatterLibrary::DebugDrawScatterPoints(
    UObject* WorldContextObject,
    FVector Pos,
    float HeightOffset,
    float Radius,
    float Thickness,
    FColor Color
)
{
#if WITH_EDITOR
    if (!WorldContextObject)
        return;

    UWorld* World = WorldContextObject->GetWorld();
    if (!World)
        return;

    FVector WorldPos = Pos + FVector(0, 0, HeightOffset);

    // ---------- Debug Circle（世界坐标平面） ----------
    DrawDebugCircle(
        World,
        WorldPos,
        Radius,
        32,
        Color,
        false,
        3000.0f,
        0,
        Thickness,
        FVector::ForwardVector,   // 世界 X
        FVector::RightVector,     // 世界 Y
        false
    );
#endif
}

void UPointScatterLibrary::DebugDrawScatterPointsName(
    UObject* WorldContextObject,
    const TArray<FScatterPoint>& Points,
    float HeightOffset,
    float HorizontalOffset,
    float VerticalOffset,
    float FontSize,
    FColor Textcolor
)
{
#if WITH_EDITOR
    if (!WorldContextObject)
        return;

    UWorld* World = WorldContextObject->GetWorld();
    if (!World)
        return;

    // ================= 清理上一轮 =================
    static TArray<TWeakObjectPtr<UTextRenderComponent>> GScatterDebugTexts;

    for (TWeakObjectPtr<UTextRenderComponent>& WeakText : GScatterDebugTexts)
    {
        if (WeakText.IsValid())
        {
            WeakText->DestroyComponent();
        }
    }
    GScatterDebugTexts.Reset();

    // ================= 创建新的 =================
    for (const FScatterPoint& P : Points)
    {
        UTextRenderComponent* Text = NewObject<UTextRenderComponent>(
            World,              // Outer = World（关键）
            NAME_None,
            RF_Transient
        );

        if (!Text)
            continue;

        Text->RegisterComponentWithWorld(World);

        Text->SetWorldLocation(
            P.Position + FVector(VerticalOffset, HorizontalOffset, HeightOffset)
        );

        Text->SetText(FText::FromName(P.PointName));
        Text->SetWorldSize(FontSize);
        Text->SetWorldRotation(FRotator(90.0f, 0.0f, 0.0f));
        Text->SetHorizontalAlignment(EHTA_Center);
        Text->SetVerticalAlignment(EVRTA_TextCenter);
        Text->SetTextRenderColor(Textcolor);
        Text->SetHiddenInGame(true);
        Text->SetCollisionEnabled(ECollisionEnabled::NoCollision);

        GScatterDebugTexts.Add(Text);
    }
#else

    return;
#endif
}

void UPointScatterLibrary::SortTagAndCountArray(TArray<FTagAndCount>& TagAndCounts, bool bDescendingOrder)
{
    TagAndCounts.Sort(
        [bDescendingOrder](const FTagAndCount& A, const FTagAndCount& B)
        {
            if (bDescendingOrder)
            {
                return A < B;
            }
            return B < A;
        }
    );
}




