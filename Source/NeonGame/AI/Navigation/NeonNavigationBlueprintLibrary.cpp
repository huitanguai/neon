#include "NeonNavigationBlueprintLibrary.h"

#include "NeonNavModifierComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "NavFilters/NavigationQueryFilter.h"
#include "NavigationSystem.h"
#include "Navigation/NavLinkProxy.h"
#include "Navigation/PathFollowingComponent.h"
#include "AI/Navigation/NeonRecastNavMesh.h"

namespace NeonNavigationBlueprintLibrary
{
	static ANavigationData* ResolveNavData(UNavigationSystemV1* NavSys, ANavigationData* NavData)
	{
		if (!NavSys)
		{
			return nullptr;
		}

		return NavData ? NavData : NavSys->GetDefaultNavDataInstance();
	}
}

void UNeonNavigationBlueprintLibrary::NavLinkSetLinkData(UNavLinkCustomComponent* NavLink, FVector StartLocal,
                                                         FVector EndLocal, ENavLinkDirection::Type Direction)
{
	if (IsValid(NavLink))
	{
		NavLink->SetLinkData(StartLocal, EndLocal, Direction);
	}
}

void UNeonNavigationBlueprintLibrary::NavModifierSetFailsafeExtent(UNavModifierComponent* NavModifier, FVector Extent)
{
	if (IsValid(NavModifier))
	{
		NavModifier->FailsafeExtent = Extent;
	}
}

void UNeonNavigationBlueprintLibrary::NavRelevantCompUpdateNavigationBounds(UNavRelevantComponent* NavRelevant)
{
	if (IsValid(NavRelevant))
	{
		NavRelevant->UpdateNavigationBounds();
	}
}

bool UNeonNavigationBlueprintLibrary::IsOnNavLink(const UPathFollowingComponent* PathFollowingComponent)
{
	if (PathFollowingComponent)
	{
		if (UObject* CustomLink = PathFollowingComponent->GetCurrentCustomLinkOb())
		{
			return true;
		}
	}
	return false;
}

bool UNeonNavigationBlueprintLibrary::K2_ProjectPointToNavigationWithRegionFilter(UObject* WorldContextObject,
	const FVector& Point,
	FVector& ProjectedLocation,
	ANavigationData* NavData,
	TSubclassOf<UNavigationQueryFilter> FilterClass,
	const FVector QueryExtent,
	bool bFilterByMainRegion,
	bool bAllowTempRegion)
{
	UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::LogAndReturnNull) : nullptr;
	if (!World)
	{
		return false;
	}

	UNavigationSystemV1* NavSys = FNavigationSystem::GetCurrent<UNavigationSystemV1>(World);
	if (!NavSys)
	{
		return false;
	}

	ANavigationData* ResolvedNavData = NeonNavigationBlueprintLibrary::ResolveNavData(NavSys, NavData);
	const bool bQueryExtentValid = QueryExtent != INVALID_NAVEXTENT;
	FVector	DefaultQueryExtent = ResolvedNavData ? ResolvedNavData->GetDefaultQueryExtent() : INVALID_NAVEXTENT;
	const ANeonRecastNavMesh* NeonNavMesh = Cast<ANeonRecastNavMesh>(ResolvedNavData);
	if (!NeonNavMesh)
	{
		return UNavigationSystemV1::K2_ProjectPointToNavigation(WorldContextObject, Point, ProjectedLocation, ResolvedNavData, FilterClass, bQueryExtentValid ? QueryExtent : DefaultQueryExtent);
	}

	// NOTE: Region 过滤由 ANeonRecastNavMesh 内部以 poly 级逻辑处理。
	const FSharedConstNavQueryFilter QueryFilter = UNavigationQueryFilter::GetQueryFilter(*NeonNavMesh, WorldContextObject, FilterClass);
	FNavLocation ProjectedNavLocation;
	if (!NeonNavMesh->ProjectPointToNavMeshWithRegionFilter(Point, ProjectedNavLocation, bQueryExtentValid ? QueryExtent : DefaultQueryExtent, QueryFilter, WorldContextObject, bFilterByMainRegion, bAllowTempRegion))
	{
		return false;
	}

	ProjectedLocation = ProjectedNavLocation.Location;
	return true;
}

bool UNeonNavigationBlueprintLibrary::K2_GetRandomReachablePointInRadiusWithRegionFilter(UObject* WorldContextObject,
	const FVector& Origin,
	FVector& RandomLocation,
	float Radius,
	ANavigationData* NavData,
	TSubclassOf<UNavigationQueryFilter> FilterClass,
	bool bFilterByMainRegion,
	bool bAllowTempRegion)
{
	UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::LogAndReturnNull) : nullptr;
	if (!World)
	{
		return false;
	}

	UNavigationSystemV1* NavSys = FNavigationSystem::GetCurrent<UNavigationSystemV1>(World);
	if (!NavSys)
	{
		return false;
	}

	ANavigationData* ResolvedNavData = NeonNavigationBlueprintLibrary::ResolveNavData(NavSys, NavData);
	ANeonRecastNavMesh* NeonNavMesh = Cast<ANeonRecastNavMesh>(ResolvedNavData);
	if (!NeonNavMesh)
	{
		return UNavigationSystemV1::K2_GetRandomReachablePointInRadius(WorldContextObject, Origin, RandomLocation, Radius, ResolvedNavData, FilterClass);
	}

	// NOTE: Region 过滤由 ANeonRecastNavMesh 内部以 poly 级逻辑处理。
	const FSharedConstNavQueryFilter QueryFilter = UNavigationQueryFilter::GetQueryFilter(*NeonNavMesh, WorldContextObject, FilterClass);
	FNavLocation NavLocation;
	if (!NeonNavMesh->GetRandomReachablePointInRadiusWithRegionFilter(Origin, Radius, NavLocation, QueryFilter, WorldContextObject, bFilterByMainRegion, bAllowTempRegion))
	{
		return false;
	}

	RandomLocation = NavLocation.Location;
	return true;
}

bool UNeonNavigationBlueprintLibrary::K2_GetRandomLocationInNavigableRadiusWithRegionFilter(UObject* WorldContextObject,
	const FVector& Origin,
	FVector& RandomLocation,
	float Radius,
	ANavigationData* NavData,
	TSubclassOf<UNavigationQueryFilter> FilterClass,
	bool bFilterByMainRegion,
	bool bAllowTempRegion)
{
	UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::LogAndReturnNull) : nullptr;
	if (!World)
	{
		return false;
	}

	UNavigationSystemV1* NavSys = FNavigationSystem::GetCurrent<UNavigationSystemV1>(World);
	if (!NavSys)
	{
		return false;
	}

	ANavigationData* ResolvedNavData = NeonNavigationBlueprintLibrary::ResolveNavData(NavSys, NavData);
	ANeonRecastNavMesh* NeonNavMesh = Cast<ANeonRecastNavMesh>(ResolvedNavData);
	if (!NeonNavMesh)
	{
		return UNavigationSystemV1::K2_GetRandomLocationInNavigableRadius(WorldContextObject, Origin, RandomLocation, Radius, ResolvedNavData, FilterClass);
	}

	// NOTE: Region 过滤由 ANeonRecastNavMesh 内部以 poly 级逻辑处理。
	const FSharedConstNavQueryFilter QueryFilter = UNavigationQueryFilter::GetQueryFilter(*NeonNavMesh, WorldContextObject, FilterClass);
	FNavLocation NavLocation;
	if (!NeonNavMesh->GetRandomPointInNavigableRadiusWithRegionFilter(Origin, Radius, NavLocation, QueryFilter, WorldContextObject, bFilterByMainRegion, bAllowTempRegion))
	{
		return false;
	}

	RandomLocation = NavLocation.Location;
	return true;
}

bool UNeonNavigationBlueprintLibrary::IsLocationInMainRegion(UObject* WorldContextObject, const FVector& WorldLocation, ANavigationData* NavData)
{
	UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::LogAndReturnNull) : nullptr;
	if (!World)
	{
		return false;
	}

	UNavigationSystemV1* NavSys = FNavigationSystem::GetCurrent<UNavigationSystemV1>(World);
	const ANeonRecastNavMesh* NeonNavMesh = Cast<ANeonRecastNavMesh>(NeonNavigationBlueprintLibrary::ResolveNavData(NavSys, NavData));
	if (!NeonNavMesh)
	{
		return false;
	}

	return NeonNavMesh->IsLocationInMainRegion(WorldLocation);
}

bool UNeonNavigationBlueprintLibrary::IsLocationInTempRegion(UObject* WorldContextObject, const FVector& WorldLocation, ANavigationData* NavData)
{
	UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::LogAndReturnNull) : nullptr;
	if (!World)
	{
		return false;
	}

	UNavigationSystemV1* NavSys = FNavigationSystem::GetCurrent<UNavigationSystemV1>(World);
	const ANeonRecastNavMesh* NeonNavMesh = Cast<ANeonRecastNavMesh>(NeonNavigationBlueprintLibrary::ResolveNavData(NavSys, NavData));
	if (!NeonNavMesh)
	{
		return false;
	}

	return NeonNavMesh->IsLocationInTempRegion(WorldLocation);
}

#if WITH_EDITOR
void UNeonNavigationBlueprintLibrary::NavLinkCopyEndPointsFromSimpleLink(ANavLinkProxy* NavLink)
{
	if (IsValid(NavLink))
	{
		NavLink->CopyEndPointsFromSimpleLinkToSmartLink();
	}
}
#endif

ANeonNavTestActor::ANeonNavTestActor()
{
	StaticMeshComponent = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("StaticMeshComponent"));
	RootComponent = StaticMeshComponent;
	NavModifierComponent = CreateDefaultSubobject<UNeonNavModifierComponent>(TEXT("NavModifierComponent"));
}
