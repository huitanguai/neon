#pragma once

#include "NavLinkCustomComponent.h"
#include "NavModifierComponent.h"
#include "GameFramework/Actor.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "NeonNavigationBlueprintLibrary.generated.h"

class UNeonNavModifierComponent;
class ANavLinkProxy;
class UPathFollowingComponent;
class ANavigationData;
class UObject;
class UNavigationQueryFilter;
template <typename T> class TSubclassOf;

UCLASS()
class NEONGAME_API UNeonNavigationBlueprintLibrary : public UBlueprintFunctionLibrary
{
    GENERATED_BODY()

public:
    UFUNCTION(BlueprintCallable, Category = "Navigation")
    static void NavLinkSetLinkData(UNavLinkCustomComponent* NavLink, FVector StartLocal, FVector EndLocal, ENavLinkDirection::Type Direction);

    UFUNCTION(BlueprintCallable, Category = "Navigation")
    static void NavModifierSetFailsafeExtent(UNavModifierComponent* NavModifier, FVector Extent);

    UFUNCTION(BlueprintCallable, Category = "Navigation")
    static void NavRelevantCompUpdateNavigationBounds(UNavRelevantComponent* NavRelevant);

	UFUNCTION(BlueprintCallable, Category = "Navigation")
	static bool IsOnNavLink(const UPathFollowingComponent* PathFollowingComponent);

	// NOTE: Custom nav helpers for filtering by ANeonRecastNavMesh region data (Main/Temp).
	UFUNCTION(BlueprintPure, Category = "Navigation", meta = (WorldContext = "WorldContextObject", DisplayName = "Project Point to Navigation (Neon)", ScriptName = "NeonProjectPointToNavigation"))
	static bool K2_ProjectPointToNavigationWithRegionFilter(UObject* WorldContextObject,
		const FVector& Point,
		FVector& ProjectedLocation,
		ANavigationData* NavData,
		TSubclassOf<UNavigationQueryFilter> FilterClass,
		const FVector QueryExtent = FVector::ZeroVector,
		bool bFilterByMainRegion = true,
		bool bAllowTempRegion = false);

	UFUNCTION(BlueprintPure, Category = "Navigation", meta = (WorldContext = "WorldContextObject", DisplayName = "Get Random Reachable Point in Radius (Neon)", ScriptName = "NeonGetRandomReachablePointInRadius"))
	static bool K2_GetRandomReachablePointInRadiusWithRegionFilter(UObject* WorldContextObject,
		const FVector& Origin,
		FVector& RandomLocation,
		float Radius,
		ANavigationData* NavData = nullptr,
		TSubclassOf<UNavigationQueryFilter> FilterClass = {},
		bool bFilterByMainRegion = true,
		bool bAllowTempRegion = false);

	UFUNCTION(BlueprintCallable, Category = "Navigation", meta = (WorldContext = "WorldContextObject", DisplayName = "Get Random Location in Navigable Radius (Neon)", ScriptName = "NeonGetRandomLocationInNavigableRadius"))
	static bool K2_GetRandomLocationInNavigableRadiusWithRegionFilter(UObject* WorldContextObject,
		const FVector& Origin,
		FVector& RandomLocation,
		float Radius,
		ANavigationData* NavData = nullptr,
		TSubclassOf<UNavigationQueryFilter> FilterClass = {},
		bool bFilterByMainRegion = true,
		bool bAllowTempRegion = false);

	UFUNCTION(BlueprintPure, Category = "Navigation", meta = (WorldContext = "WorldContextObject", DisplayName = "Is Location In Main Region"))
	static bool IsLocationInMainRegion(UObject* WorldContextObject,
		const FVector& WorldLocation,
		ANavigationData* NavData = nullptr);

	UFUNCTION(BlueprintPure, Category = "Navigation", meta = (WorldContext = "WorldContextObject", DisplayName = "Is Location In Temp Region"))
	static bool IsLocationInTempRegion(UObject* WorldContextObject,
		const FVector& WorldLocation,
		ANavigationData* NavData = nullptr);

#if WITH_EDITOR
    UFUNCTION(BlueprintCallable, Category = "Navigation")
    static void NavLinkCopyEndPointsFromSimpleLink(ANavLinkProxy* NavLink);

#endif 
};

UCLASS()
class ANeonNavTestActor : public AActor
{
    GENERATED_BODY()

    ANeonNavTestActor();

public:
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
    TObjectPtr<UStaticMeshComponent> StaticMeshComponent;
    
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
    TObjectPtr<UNeonNavModifierComponent> NavModifierComponent;

    
};
