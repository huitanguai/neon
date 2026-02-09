#include "NeonScanLibrary.h"

#include "NeonScanData.h"
#include "LyraLogChannels.h"
#include "NeonScanComponent.h"
#include "Engine/OverlapResult.h"
#include "Engine/SkeletalMesh.h"
#include "Tools/NeonBlueprintFunctionLibrary.h"

UNeonScanComponent* UNeonScanLibrary::GetScanComponent(AActor* Actor)
{
	return Actor ? Actor->FindComponentByClass<UNeonScanComponent>() : nullptr;
}

void UNeonScanLibrary::FindDifferenceActors(const TSet<AActor*>& CurrentActors, const TSet<AActor*>& NewActors,
	TSet<AActor*>& TargetsToAdd, TSet<AActor*>& TargetsToRemove)
{
	TargetsToRemove = CurrentActors.Difference(NewActors);
	TargetsToAdd = NewActors.Difference(CurrentActors);
}

void UNeonScanLibrary::FindDifferenceActorsArray(const TArray<AActor*>& OldArray, const TArray<AActor*>& NewArray,
	TSet<AActor*>& OutToAdd, TSet<AActor*>& OutToRemove)
{
	TSet<AActor*> OldSet(OldArray);
	TSet<AActor*> NewSet(NewArray);
	
	FindDifferenceActors(OldSet, NewSet, OutToAdd, OutToRemove);
}

void UNeonScanLibrary::GetTopKTarget(const TArray<FTargetDistance>& Targets, TArray<FTargetDistance>& OutTargets,
	int32 K)
{
	UNeonBlueprintFunctionLibrary::GetTopN(Targets, K, OutTargets);
}

void UNeonScanLibrary::SortByDistance(AActor* Center, TArray<AActor*>& ArrayToSort)
{
	ArrayToSort.Sort([Center](const AActor& A, const AActor& B) {
	return FVector::DistSquared(A.GetActorLocation(), Center->GetActorLocation()) <
		   FVector::DistSquared(B.GetActorLocation(), Center->GetActorLocation());
	});
}

bool UNeonScanLibrary::CheckInsideScreenArea(const FVector& WorldLocation, float& OutDistanceToCenter,
	ETargetScreenShape ShapeType, APlayerController* PC, const FVector2D& ScreenCenter, int32 ViewportX,
	int32 ViewportY, float Ratio)
{
	if (!PC) return false;
    
	OutDistanceToCenter = -1.f;

	FVector2D ScreenPos;
	if (!PC->ProjectWorldLocationToScreen(WorldLocation, ScreenPos))
		return false;

	if (ShapeType == ETargetScreenShape::Circle)
	{
		int32 MaxViewport = FMath::Max(ViewportX, ViewportY);
		float DistanceToCenter = FVector2D::Distance(ScreenPos, ScreenCenter);
		if (DistanceToCenter / MaxViewport <= Ratio)
		{
			OutDistanceToCenter = DistanceToCenter;
			return true;
		}
	}
	else if (ShapeType == ETargetScreenShape::Box)
	{
		float BoxWidth = ViewportX * Ratio;
		float BoxHeight = ViewportY * Ratio;
		FVector2D BoxMin = ScreenCenter - FVector2D(BoxWidth, BoxHeight) * 0.5f;
		FVector2D BoxMax = ScreenCenter + FVector2D(BoxWidth, BoxHeight) * 0.5f;

		bool bInBox = ScreenPos.X >= BoxMin.X && ScreenPos.X <= BoxMax.X &&
					  ScreenPos.Y >= BoxMin.Y && ScreenPos.Y <= BoxMax.Y;
		if (bInBox)
		{
			OutDistanceToCenter = FVector2D::Distance(ScreenPos, ScreenCenter);
			return true;
		}
	}
	return false;
}

void UNeonScanLibrary::FilterOccludedTargets(TArray<FTargetDistance>& Targets, const FVector& TraceStart,
	ECollisionChannel TraceChannel, AActor* Owner)
{
	if (!Owner || !Owner->GetWorld()) return;

	// 倒序遍历以便安全 RemoveAt
	for (int32 i = Targets.Num() - 1; i >= 0; --i)
	{
		AActor* TargetActor = Targets[i].Target;
		if (!IsValid(TargetActor))
		{
			Targets.RemoveAt(i);
			continue;
		}

		if (IsTargetBlocked(TargetActor, TraceStart, Owner))
		{
			Targets.RemoveAt(i);
		}
	}
}

bool UNeonScanLibrary::IsTargetBlocked(AActor* Target, const FVector& TraceStart, AActor* Owner)
{
	if (!IsValid(Target) || !Owner || !Owner->GetWorld())
		return true;

	FCollisionQueryParams Params;
	Params.bTraceComplex = false;
	Params.AddIgnoredActor(Owner);
	Params.AddIgnoredActor(Target);

	FHitResult Hit;
	return Owner->GetWorld()->LineTraceSingleByChannel(
		Hit,
		TraceStart,
		Target->GetActorLocation(),
		ECC_Visibility,
		Params
	);
}

TArray<AActor*> UNeonScanLibrary::GetActorsInRadiusSorted(const TSet<AActor*>& SourceActors, AActor* Center,
                                                          float Radius, bool bMustBeAlive)
{
	TArray<AActor*> Result;
	if (!Center) return Result;
	float RadiusSq = Radius * Radius;
	const FVector CenterLoc = Center->GetActorLocation();

	for (AActor* Enemy : SourceActors)
	{
		if (!IsValid(Enemy) || Enemy == Center) continue;
		if (bMustBeAlive)
		{
			if (auto Character = Cast<ANeonCharacterBase>(Enemy))
			{
				if (!Character->IsAlive()) continue;
			}
		}
		if (FVector::DistSquared(Enemy->GetActorLocation(), CenterLoc) <= RadiusSq)
		{
			Result.Add(Enemy);
		}
	}
	SortByDistance(Center, Result);

	return Result;
}

void UNeonScanLibrary::ScanWorldActors(UObject* WorldContextObject, const FVector& Origin, float ScanRange,
	const TArray<TEnumAsByte<ECollisionChannel>>& ObjectTypes, const TArray<AActor*>& ActorsToIgnore,
	TArray<AActor*>& OutActors)
{
	if (!WorldContextObject)
	{
		return;
	}

	UWorld* World = WorldContextObject->GetWorld();
	if (!World)
	{
		return;
	}

	FCollisionObjectQueryParams ObjectParams;
	for (auto ObjType : ObjectTypes)
	{
		ObjectParams.AddObjectTypesToQuery(ObjType);
	}

	// Build query params and ignore list
	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(NeonScan_Query), /*bTraceComplex=*/false);
	for (AActor* Actor : ActorsToIgnore)
	{
		if (IsValid(Actor))
		{
			QueryParams.AddIgnoredActor(Actor);
		}
	}

	TArray<FOverlapResult> OverlapResults;
	
	World->OverlapMultiByObjectType(
		OverlapResults,
		Origin,
		FQuat::Identity,
		ObjectParams,
		FCollisionShape::MakeSphere(ScanRange),
		QueryParams
		);
	
	TSet<AActor*> UniqueActors;
	UniqueActors.Reserve(OverlapResults.Num());

	for (const FOverlapResult& Result : OverlapResults)
	{
		if (AActor* Actor = Result.GetActor())
		{
			UniqueActors.Add(Actor);
		}
	}

	OutActors.Empty(UniqueActors.Num());
	for (AActor* Actor : UniqueActors)
	{
		OutActors.Add(Actor);
	}
}

void UNeonScanLibrary::AddIndicatorsToTarget(ULyraIndicatorManagerComponent* Manager, ANeonCharacterBase* Target,
                                             const TArray<FName>& FixedBoneNames, int32 RandomIndicatorNumber, const TArray<FName>& BoneNamesToExclude,
                                             TSoftClassPtr<UUserWidget> IndicatorWidgetClass, float IndicatorRadius, int32 IndicatorNumberPerBone)
{
	/*if (!Target || !Manager || !IndicatorWidgetClass)
    {
        return;
    }

    // ========================
    // 1. 随机骨骼池生成
    // ========================
    TArray<FName> BonePool;
	const auto MeshComp = Target->GetMesh();

    if (MeshComp && MeshComp->GetSkeletalMeshAsset())
    {
        const FReferenceSkeleton& RefSkeleton = MeshComp->GetSkeletalMeshAsset()->GetRefSkeleton();

        for (int32 BoneIndex = 0; BoneIndex < RefSkeleton.GetNum(); ++BoneIndex)
        {
            FName BoneName = RefSkeleton.GetBoneName(BoneIndex);

            // 过滤排除列表
            if (!BoneNamesToExclude.Contains(BoneName))
            {
                BonePool.Add(BoneName);
            }
        }

        // 打乱顺序，简单随机化
        BonePool.Sort([](const FName&, const FName&)
        {
            return FMath::RandBool();
        });

        int32 Count = FMath::Min(RandomIndicatorNumber, BonePool.Num());

        for (int32 i = 0; i < Count; ++i)
        {
            CreateIndicatorOnComponent(
                Manager,
                Target,
                MeshComp,
                BonePool[i],
                IndicatorWidgetClass,
                IndicatorRadius,
                IndicatorNumberPerBone
            );
        }
    }
	USceneComponent* TargetComp = MeshComp == nullptr ? Target->GetRootComponent() : MeshComp;
    // ========================
    // 2. 固定必挂骨骼生成
    // ========================
    for (const FName& BoneName : FixedBoneNames)
    {
        CreateIndicatorOnComponent(
            Manager,
            Target,
            TargetComp,
            BoneName,
            IndicatorWidgetClass,
            IndicatorRadius,
            IndicatorNumberPerBone
        );
    }*/
}

void UNeonScanLibrary::CreateIndicatorOnComponent(ULyraIndicatorManagerComponent* Manager, AActor* TargetActor, USceneComponent* TargetComp,
	FName BoneName, TSoftClassPtr<UUserWidget> IndicatorWidgetClass, float IndicatorRadius, int32 IndicatorCount)
{
	/*if (!Manager || !TargetActor || !TargetComp || !IndicatorWidgetClass) return;

	for (int32 i = 0; i < IndicatorCount; i++)
	{
		UIndicatorDescriptor* Indicator = NewObject<UIndicatorDescriptor>(Manager);
		Indicator->SetSceneComponent(TargetComp);
		Indicator->SetComponentSocketName(BoneName);
		Indicator->SetIndicatorClass(IndicatorWidgetClass);
        
		float u = FMath::FRand();
		float r = IndicatorRadius * FMath::Pow(u, 1.0f / 3.0f);
		FVector dir = FMath::VRand();
		Indicator->SetWorldPositionOffset(dir * r);

		Manager->AddIndicator(Indicator);
        
		// TODO 在这里把 Indicator 加到一个全局 Map
		// IndicatorMap.FindOrAdd(TargetActor).Add(Indicator);
	}*/
}