// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonMapBlueprintFunctionLibrary.h"
#include "Engine/Engine.h"
#include "Kismet/GameplayStatics.h"
#include "UnrealClient.h"
#include "DrawDebugHelpers.h"
#include "LyraLogChannels.h"
#include "Tools/NeonLogSetting.h"

FVector2D UNeonMapBlueprintFunctionLibrary::ProjectWorldToCaptureUI(USceneCaptureComponent2D* SceneCapture,const FVector& WorldLocation,const double MapScale,double MapSize,double& OutWorldToPixelScale)
{
	OutWorldToPixelScale = 0.0f;
    double Scale = MapScale / MapSize;
    if (!SceneCapture)
    {
        return FVector2D(-1, -1); // 无效
    }

    FVector2D ViewportSize = FVector2D();
    if (GEngine && GEngine->GameViewport) 
    {
        FViewport* Viewport = GEngine->GameViewport->Viewport;
        if (Viewport)
        {
            ViewportSize.X = Viewport->GetSizeXY().X;
            ViewportSize.Y = Viewport->GetSizeXY().Y;
        }
    }
    // 生成FMinimalViewInfo
    FMinimalViewInfo ViewInfo;
    ViewInfo.Location     = SceneCapture->GetRelativeLocation(); 
    ViewInfo.Rotation     = SceneCapture->GetRelativeRotation();
    ViewInfo.FOV          = SceneCapture->FOVAngle;
    ViewInfo.ProjectionMode = SceneCapture->ProjectionType;
    ViewInfo.OrthoWidth   = SceneCapture->OrthoWidth;
    ViewInfo.AspectRatio  = 1.f;
    ViewInfo.bConstrainAspectRatio = true;
    ViewInfo.FirstPersonFOV              = SceneCapture->FirstPersonFieldOfView;
    ViewInfo.FirstPersonScale            = SceneCapture->FirstPersonScale;
    ViewInfo.bAutoCalculateOrthoPlanes   = SceneCapture->bAutoCalculateOrthoPlanes;
    ViewInfo.AutoPlaneShift              = SceneCapture->AutoPlaneShift;

    //获取ViewProjection矩阵
    FMatrix ViewMatrix;
    FMatrix ProjectionMatrix;
    FMatrix ViewProjectionMatrix;
    UGameplayStatics::GetViewProjectionMatrix(ViewInfo, ViewMatrix, ProjectionMatrix, ViewProjectionMatrix);

    // 世界坐标 → 裁剪空间(Clip Space)
    FVector4 ClipPos = ViewProjectionMatrix.TransformFVector4(FVector4(WorldLocation * Scale, 1.0f));
    if (ClipPos.W == 0.0f)
    {
        return FVector2D(-1, -1); // 在相机投影平面上无效
    }

    //裁剪空间 → NDC (-1~1) → UV (0~1)
    const float InvW  = 1.0f / ClipPos.W;
    const float X_NDC = ClipPos.X * InvW;
    const float Y_NDC = ClipPos.Y * InvW;

    //UV → 像素位置
    const float ratio = 16.0f / 9.0f;
    float currentRatio = ViewportSize.X / ViewportSize.Y;
    float scaler = 1920.0f;
    scaler *= currentRatio > ratio ? currentRatio / ratio : 1;
    const float PixelX = X_NDC * scaler;
    const float PixelY = Y_NDC * scaler;

    // 7️⃣ 计算1UU对应多少像素（X方向）
    {
        FVector CameraRight = SceneCapture->GetRightVector(); // 摄像机右方向
        FVector TestWorldPoint = WorldLocation + CameraRight * 1.0f; // 偏移1UU
        FVector4 TestClip = ViewProjectionMatrix.TransformFVector4(FVector4(TestWorldPoint, 1.0f));

        if (TestClip.W != 0.0f)
        {
            const float TestU = (TestClip.X / TestClip.W) * 0.5f + 0.5f;
            const float TestPixelX = TestU * ViewportSize.X;
            OutWorldToPixelScale = FMath::Abs(TestPixelX - PixelX);
        }
    }

    return FVector2D(PixelX, -PixelY);
}

FVector UNeonMapBlueprintFunctionLibrary::ProjectWorldToMapLocal(const FVector& ActorLocation, const double& MapScale,
    const double& MapSize)
{
    double Scale = MapScale / MapSize;
    return ActorLocation * Scale;
}

bool UNeonMapBlueprintFunctionLibrary::ProjectCaptureUIToWorld(
        USceneCaptureComponent2D* SceneCapture,
        const FVector2D& WidgetLocalPos,  // 左上角为原点
        const FVector2D& WidgetSize,      // Widget 尺寸
        double MapScale,
        double MapSize,
        FVector& OutRealWorldLocation)
{
    OutRealWorldLocation = FVector::ZeroVector;

    if (!SceneCapture || FMath::IsNearlyZero(MapScale) || FMath::IsNearlyZero(MapSize))
    {
        NEON_UE_LOG(nullptr, LogNeonMap,Log,TEXT("ProjectCaptureUIToWorld MapScale %f  MapSize %f"),MapScale, MapSize);
        return false;
    }

    //左上角 → 中心坐标
    FVector2D CenterBasedPos;
    CenterBasedPos.X = WidgetLocalPos.X - WidgetSize.X * 0.5f;
    CenterBasedPos.Y = (WidgetSize.Y * 0.5f) - WidgetLocalPos.Y;

    const double Scale = MapScale / MapSize;

    FVector2D ViewportSize(0, 0);
    if (GEngine && GEngine->GameViewport && GEngine->GameViewport->Viewport)
    {
        const FIntPoint Size = GEngine->GameViewport->Viewport->GetSizeXY();
        ViewportSize = FVector2D(Size.X, Size.Y);
    }
    if (ViewportSize.X <= 0 || ViewportSize.Y <= 0)
    {
        NEON_UE_LOG(nullptr, LogNeonMap,Log,TEXT("ProjectCaptureUIToWorld ViewportSize < 0"));
        return false;
    }

    const float Ratio = 16.f / 9.f;
    const float CurrentRatio = ViewportSize.X / ViewportSize.Y;

    float Scaler = 1920.f;
    Scaler *= CurrentRatio > Ratio ? CurrentRatio / Ratio : 1.f;

    //Center Pixel → NDC
    const float X_NDC = CenterBasedPos.X / Scaler;
    const float Y_NDC = CenterBasedPos.Y / Scaler;
    
    FMinimalViewInfo ViewInfo;
    ViewInfo.Location   = SceneCapture->GetComponentLocation();
    ViewInfo.Rotation   = SceneCapture->GetComponentRotation();
    ViewInfo.FOV        = SceneCapture->FOVAngle;
    ViewInfo.ProjectionMode = SceneCapture->ProjectionType;
    ViewInfo.OrthoWidth = SceneCapture->OrthoWidth;
    ViewInfo.AspectRatio = 1.f;
    ViewInfo.bConstrainAspectRatio = true;
    ViewInfo.FirstPersonFOV            = SceneCapture->FirstPersonFieldOfView;
    ViewInfo.FirstPersonScale          = SceneCapture->FirstPersonScale;
    ViewInfo.bAutoCalculateOrthoPlanes = SceneCapture->bAutoCalculateOrthoPlanes;
    ViewInfo.AutoPlaneShift            = SceneCapture->AutoPlaneShift;

    FMatrix ViewMatrix;
    FMatrix ProjectionMatrix;
    FMatrix ViewProjectionMatrix;
    UGameplayStatics::GetViewProjectionMatrix(
        ViewInfo,
        ViewMatrix,
        ProjectionMatrix,
        ViewProjectionMatrix
    );

    const FMatrix InvViewProj = ViewProjectionMatrix.InverseFast();
    
    //反投影得到射线方向
    const FVector4 FarClip(X_NDC, Y_NDC, 1.f, 1.f);
    const FVector4 FarWorld4 = InvViewProj.TransformFVector4(FarClip);
    if (FMath::IsNearlyZero(FarWorld4.W))
    {
        NEON_UE_LOG(nullptr, LogNeonMap,Log,TEXT("ProjectCaptureUIToWorld FarWorld4.W is NearlyZero"));
        return false;
    }

    UWorld* World = SceneCapture->GetWorld();
    if (!World) return false;
    
    AActor* OwnerActor = SceneCapture->GetOwner();
    if (!OwnerActor)
    {
        NEON_UE_LOG(nullptr, LogNeonMap,Log,TEXT("ProjectCaptureUIToWorld OwnerActor is nullptr"));
        return false;
    }

    FHitResult Hit;
    FCollisionQueryParams Params(SCENE_QUERY_STAT(ProjectCaptureUIToWorld), true);

    const FVector RayOrigin = ViewInfo.Location;
    const FVector RayDir = (FVector(FarWorld4) / FarWorld4.W - RayOrigin).GetSafeNormal();
    // FBox Bounds = OwnerActor->GetComponentsBoundingBox(true);
    // const float TraceLength = Bounds.GetExtent().Size() * 2.0f + 1000.f;
    const float TraceLength = 10000.0f; 
    const FVector TraceEnd = RayOrigin + RayDir * TraceLength;

    bool bHit = World->LineTraceSingleByChannel(Hit, RayOrigin, TraceEnd, ECC_Visibility, Params);
    
#if WITH_EDITOR || UE_BUILD_DEVELOPMENT 
    const bool bEnableDebugDraw = true; 
    const float DrawDuration = 10.0f;
    const float LineThickness = 1.0f;

    if (bEnableDebugDraw)
    {
        if (bHit)
        {
            NEON_UE_LOG(nullptr, LogNeonMap,Log,TEXT("ProjectCaptureUIToWorld LineTraceSingleByChannel HitLocation is %s"), *Hit.Location.ToString());
            // 命中：绘制绿色线段从起点到击中点
            DrawDebugLine(World, RayOrigin, Hit.Location, FColor::Green, false, DrawDuration, 0, LineThickness);
            
            //绘制击中点的红色标记
            DrawDebugPoint(World, Hit.Location, 10.0f, FColor::Red, false, DrawDuration);
            
            //绘制击中点的法线（黄色短线）
            DrawDebugLine(World, Hit.Location, Hit.Location + Hit.Normal * 50.0f, FColor::Yellow, false, DrawDuration, 0, LineThickness);
        }
        else
        {
            // 未命中：绘制红色线段从起点到最大射程
            DrawDebugLine(World, RayOrigin, TraceEnd, FColor::Red, false, DrawDuration, 0, LineThickness);
        }
    }
#endif
    
    if (bHit)
    {
        const FVector RelativeWorldOffset = Hit.Location - OwnerActor->GetActorLocation();
        OutRealWorldLocation = RelativeWorldOffset / Scale;
        return true;
    }
    NEON_UE_LOG(nullptr, LogNeonMap,Log,TEXT("ProjectCaptureUIToWorld LineTraceSingleByChannel no hit"));
    return false;
}
