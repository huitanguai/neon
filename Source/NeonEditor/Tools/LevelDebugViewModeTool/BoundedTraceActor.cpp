#include "BoundedTraceActor.h"
#include "Engine/World.h"
#include "Components/SceneComponent.h"
#include "Kismet/GameplayStatics.h"
#include "CollisionQueryParams.h"
#include "PrimitiveSceneProxy.h"
#include "Components/PrimitiveComponent.h"
#include "SceneInterface.h"
#include "PrimitiveSceneInfo.h"
#include "Runtime/Engine/Classes/Components/StaticMeshComponent.h"

static FAutoConsoleCommandWithWorld TraceDownCommand(
    TEXT("r.LevelTools.TraceDown"),
    TEXT("Spawns a ABoundedTraceActor actor in the world and auto trace down"),
    FConsoleCommandWithWorldDelegate::CreateStatic(&ABoundedTraceActor::TraceDown)
);

static float GNeonDebugToolsTrace = 0;
static FAutoConsoleVariableRef CVarNeonDebugToolsTrace(
    TEXT("Neon.Tools.DebugTrace"),
    GNeonDebugToolsTrace,
    TEXT("if 0, will not show trace debug."),
    ECVF_Scalability);

void ABoundedTraceActor::TraceDown(UWorld* World)
{

    if (!World) return;

    FVector SpawnLocation = FVector(0, 0, 0);
    FRotator SpawnRotation = FRotator::ZeroRotator;

    World->SpawnActor<ABoundedTraceActor>(ABoundedTraceActor::StaticClass(), SpawnLocation, SpawnRotation);
}

ABoundedTraceActor::ABoundedTraceActor()
{
    PrimaryActorTick.bCanEverTick = false;
    RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("RootComponent"));
    TraceAllObjectsFromBoundsTop();
}

void ABoundedTraceActor::BeginPlay()
{
    Super::BeginPlay();
}

TArray<FVector> ABoundedTraceActor::GetBoundsTopSurfaceCorners(AActor* Actor)
{
    TArray<FVector> Corners;
    if (!Actor) return Corners;
    FVector Scale = Actor->GetActorScale3D();

    FBox Box(ForceInit);

    Actor->ForEachComponent<UStaticMeshComponent>(true, [&](const UStaticMeshComponent* InPrimComp)
        {
            // Only use collidable components to find collision bounding box.
            if (InPrimComp->IsRegistered() && (false || InPrimComp->IsCollisionEnabled()))
            {
                Box += InPrimComp->Bounds.GetBox();
            }
        });

    FBox ActorBounds = Box;// Actor->GetComponentsBoundingBox(true);
    // Actor->GetActorBounds
    FVector Center = ActorBounds.GetCenter();
    FVector Extent = ActorBounds.GetExtent();

    float TopZ = Center.Z + Extent.Z ;

    Corners.Add(FVector(Center.X - Extent.X , Center.Y - Extent.Y, TopZ));
    Corners.Add(FVector(Center.X + Extent.X , Center.Y - Extent.Y, TopZ));
    Corners.Add(FVector(Center.X + Extent.X , Center.Y + Extent.Y, TopZ));
    Corners.Add(FVector(Center.X - Extent.X , Center.Y + Extent.Y, TopZ));

    return Corners;
}

float ABoundedTraceActor::GetActorBoundsZSize(AActor* Actor)
{
    if (!Actor) return 0.0f;
    FBox ActorBounds = Actor->GetComponentsBoundingBox(true);
    return ActorBounds.GetSize().Z;
}

float ABoundedTraceActor::TraceDownFromPoint(const FVector& StartPoint, FHitResult& OutHitResult, AActor* CurrentActor)
{
    if (!GetWorld() || !CurrentActor) return 0.0f;

    FVector EndPoint = StartPoint - FVector(0, 0, MaxTraceDistance);

    FCollisionQueryParams TraceParams(FName(TEXT("BoundsTrace")), false, this);
    TraceParams.bTraceComplex = false;
    TraceParams.bReturnPhysicalMaterial = false;
    TraceParams.bDebugQuery = false;

    TraceParams.AddIgnoredActor(this);
    TraceParams.AddIgnoredActor(CurrentActor);
    // Ground
    TraceChannel = ECC_GameTraceChannel12;
    /*bool bHit = GetWorld()->LineTraceSingleByChannel(
        OutHitResult,
        StartPoint,
        EndPoint,
        TraceChannel,
        TraceParams
    );*/
    bool bHit = GetWorld()->LineTraceSingleByObjectType(OutHitResult, StartPoint, EndPoint, FCollisionObjectQueryParams(ECC_GameTraceChannel12), FCollisionQueryParams(NAME_None, FCollisionQueryParams::GetUnknownStatId(), true));
    // ------------------------Debug lines------------------------
    if (GNeonDebugToolsTrace)
    {
        FLinearColor TraceColor = bHit ? FLinearColor::Green : FLinearColor::Red;
        float TraceDuration = 5.0f;

        UKismetSystemLibrary::DrawDebugLine(
            this,
            StartPoint,
            bHit ? OutHitResult.Location : EndPoint,
            TraceColor,
            TraceDuration,
            2.0f
        );

        if (bHit)
        {
            UKismetSystemLibrary::DrawDebugSphere(
                this,
                OutHitResult.Location,
                10.0f,
                16,
                TraceColor,
                TraceDuration,
                2.0f
            );
        }
    }
   

    return bHit ? FVector::Distance(StartPoint, OutHitResult.Location) : MaxTraceDistance;
}

TArray<FTraceResultData> ABoundedTraceActor::TraceAllObjectsFromBoundsTop()
{
    TArray<FTraceResultData> Results;
    
    TArray<AActor*> AllActors;
    UGameplayStatics::GetAllActorsOfClass(GetWorld(), AActor::StaticClass(), AllActors);
    
    if (AllActors.Num() == 0)
    {
        UE_LOG(LogTemp, Warning, TEXT("No actors found in the scene"));
        return Results;
    }

    for (AActor* Actor : AllActors)
    {
        if (!Actor || Actor == this) continue;
        UStaticMeshComponent* StaticMeshComp = Actor->FindComponentByClass<UStaticMeshComponent>();
        if (!StaticMeshComp) continue;

        FTraceResultData ResultData;
        ResultData.TargetActor = Actor;
        ResultData.TargetActorUniqueId = Actor->GetPathName();
        ResultData.MaxTraceDistance = 0.0f;

        float BoundsZSize = GetActorBoundsZSize(Actor);
        TArray<FVector> TopCorners = GetBoundsTopSurfaceCorners(Actor);
        
        for (const FVector& Corner : TopCorners)
        {
            FHitResult HitResult;
            float Distance = TraceDownFromPoint(Corner, HitResult, Actor);
            if (Distance > ResultData.MaxTraceDistance)
            {
                ResultData.MaxTraceDistance = Distance;
                ResultData.MaxTraceHitLocation = HitResult.Location;
            }
        }

        //if (BoundsZSize > 0 && ResultData.MaxTraceDistance > BoundsZSize)
        //{
        //    ResultData.MaxTraceDistance = BoundsZSize;
        //    FBox ActorBounds = Actor->GetComponentsBoundingBox(true);
        //    ResultData.MaxTraceHitLocation.Z = ActorBounds.Min.Z;
        //}

        Results.Add(ResultData);

        TArray< UPrimitiveComponent *> PrimitiveComps;
        Actor->GetComponents(PrimitiveComps);
        /*UPrimitiveComponent* PrimComp = Actor->FindComponentByClass<UPrimitiveComponent>();
        if (!PrimComp) continue; */
        for (auto PrimComp : PrimitiveComps)
        {
            if (PrimComp->SceneProxy)
            {
                FPrimitiveSceneProxy* Proxy = PrimComp->SceneProxy;

                FPrimitiveSceneProxy::FTraceData RenderThreadTraceData;
                RenderThreadTraceData.MaxTraceDistance = ResultData.MaxTraceDistance;
                RenderThreadTraceData.MaxHitLocation = ResultData.MaxTraceHitLocation;
                RenderThreadTraceData.ActorUniqueId = ResultData.TargetActorUniqueId;


                ENQUEUE_RENDER_COMMAND(UpdateTraceDataInRenderProxy)(
                    [Actor, Proxy, RenderThreadTraceData](FRHICommandListImmediate& RHICmdList)
                    {
                        Proxy->UpdateTraceData(RenderThreadTraceData);
                        UE_LOG(LogTemp, Log, 
                            TEXT("Render Thread : Update Proxy Data（ActorLabel: %s）（Actor: %s）(MaxTraceDistance: %f) (MaxHitLocation: %s)"), 
                            *Actor->GetActorLabel(), 
                            *RenderThreadTraceData.ActorUniqueId,
                            RenderThreadTraceData.MaxTraceDistance, 
                            *RenderThreadTraceData.MaxHitLocation.ToString());
                    }
                    );
            }
        }
    }
    return Results;
}