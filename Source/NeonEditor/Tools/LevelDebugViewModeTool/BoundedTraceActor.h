#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "UObject/ObjectPtr.h" 
#include "BoundedTraceActor.generated.h"


USTRUCT(BlueprintType)
struct FTraceResultData
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly, Category = "Trace Data")
    TObjectPtr<AActor> TargetActor = nullptr;

    UPROPERTY(BlueprintReadOnly, Category = "Trace Data")
    FString TargetActorUniqueId;

    UPROPERTY(BlueprintReadOnly, Category = "Trace Data")
    float MaxTraceDistance = 0.0f;

    UPROPERTY(BlueprintReadOnly, Category = "Trace Data")
    FVector MaxTraceHitLocation;
};


UCLASS()
class NEONEDITOR_API ABoundedTraceActor : public AActor
{
    GENERATED_BODY()

public:
    ABoundedTraceActor();

    static void TraceDown(UWorld* World);

    UFUNCTION(BlueprintCallable, Category = "Trace")
    TArray<FTraceResultData> TraceAllObjectsFromBoundsTop();

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Trace Settings")
    float MaxTraceDistance = 10000.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Trace Settings")
    TEnumAsByte<ECollisionChannel> TraceChannel = ECC_Visibility;

protected:
    virtual void BeginPlay() override;

private:
    TArray<FVector> GetBoundsTopSurfaceCorners(AActor* Actor);
    
    float TraceDownFromPoint(const FVector& StartPoint, FHitResult& OutHitResult, AActor* CurrentActor);

    float GetActorBoundsZSize(AActor* Actor);
};