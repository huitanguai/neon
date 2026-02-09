#pragma once

#include "CoreMinimal.h"
#include "CollisionQueryParams.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "NeonScanLibrary.generated.h"

class UUserWidget;
struct FTargetDistance;
class ULyraIndicatorManagerComponent;
class ANeonCharacterBase;
enum ECollisionChannel : int;
class UNeonScanComponent;

UCLASS()
class UNeonScanLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:

	UFUNCTION(BlueprintPure, Category="Scan")
	static UNeonScanComponent* GetScanComponent(AActor* Actor);

	/**
	 * Computes set differences between current and new target sets.
	 * @param CurrentActors  The previously tracked actors.
	 * @param NewActors      The freshly gathered actors.
	 * @param TargetsToAdd   Output: actors present in NewActors but not in CurrentActors.
	 * @param TargetsToRemove Output: actors present in CurrentActors but not in NewActors.
	 */
	UFUNCTION(BlueprintCallable, Category="NeonScan")
	static void FindDifferenceActors(const TSet<AActor*>& CurrentActors, const TSet<AActor*>& NewActors, TSet<AActor*>& TargetsToAdd, TSet<AActor*>& TargetsToRemove);

	UFUNCTION(BlueprintCallable, Category="NeonScan")
	static void FindDifferenceActorsArray(const TArray<AActor*>& OldArray, const TArray<AActor*>& NewArray,
		TSet<AActor*>& OutToAdd, TSet<AActor*>& OutToRemove);

	/**
	  * Returns the K elements with the smallest distance in Targets. Assumes distance is already computed.
	  * @param Targets    Input distances (Actor + distance metric).
	  * @param OutTargets Output array of up to K closest entries, sorted ascending by distance.
	  * @param K          Number of entries to return.
	  */
	UFUNCTION(BlueprintCallable, Category="NeonScan")
	static void GetTopKTarget(const TArray<FTargetDistance>& Targets, TArray<FTargetDistance>& OutTargets, int32 K);

	UFUNCTION(BlueprintCallable, Category="NeonScan")
	static void SortByDistance(AActor* Center, TArray<AActor*>& ArrayToSort);

	UFUNCTION(BlueprintCallable, Category="NeonScan")
	static bool CheckInsideScreenArea(const FVector& WorldLocation, float& OutDistanceToCenter, ETargetScreenShape ShapeType,
								  APlayerController* PC, const FVector2D& ScreenCenter, int32 ViewportX, int32 ViewportY, float Ratio);

	UFUNCTION(BlueprintCallable, Category="NeonScan")
	static void FilterOccludedTargets(TArray<FTargetDistance>& Targets, const FVector& TraceStart,
		ECollisionChannel TraceChannel, AActor* Owner);

	UFUNCTION(BlueprintCallable, Category="NeonScan")
	static bool IsTargetBlocked(AActor* Target, const FVector& TraceStart, AActor* Owner);
	
	UFUNCTION(BlueprintCallable, Category="NeonScan")
	static TArray<AActor*> GetActorsInRadiusSorted(const TSet<AActor*>& SourceActors, AActor* Center, float Radius, bool bMustBeAlive = true);

	// Sphere scan, removed duplication
	UFUNCTION(BlueprintCallable, Category="Neon|Scan")
	static void ScanWorldActors(UObject* WorldContextObject, const FVector& Origin,	float ScanRange,
		const TArray<TEnumAsByte<ECollisionChannel>>& ObjectTypes, const TArray<AActor*>& ActorsToIgnore, TArray<AActor*>& OutActors);

	// Material
	UFUNCTION(BlueprintCallable, Category="Indicator")
	static void AddIndicatorsToTarget(ULyraIndicatorManagerComponent* Manager, ANeonCharacterBase* Target,
		const TArray<FName>& FixedBoneNames, int32 RandomIndicatorNumber, const TArray<FName>& BoneNamesToExclude,
		TSoftClassPtr<UUserWidget> IndicatorWidgetClass, float IndicatorRadius,	int32 IndicatorNumberPerBone);
    
	UFUNCTION(BlueprintCallable, Category="Indicator")
	static void CreateIndicatorOnComponent(ULyraIndicatorManagerComponent* Manager, AActor* TargetActor, USceneComponent* TargetComp,
		FName BoneName,	TSoftClassPtr<UUserWidget> IndicatorWidgetClass, float IndicatorRadius,	int32 IndicatorCount);
};
