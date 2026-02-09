#include "DrawDebugHelpers.h"
#include "NeonTaskContainerActor.h"

ANeonTaskContainerActor::ANeonTaskContainerActor()
{
	PrimaryActorTick.bCanEverTick = true;
}

#if WITH_EDITOR
void ANeonTaskContainerActor::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	DrawReferenceActorsDebugLine();
}

void ANeonTaskContainerActor::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);

	if (!PropertyChangedEvent.Property)
	{
		return;
	}

	const FName ChangedPropName = PropertyChangedEvent.Property->GetFName();

	// 1. SpawnerBox 相关属性变化
	if (ChangedPropName == GET_MEMBER_NAME_CHECKED(ANeonTaskContainerActor, SpawnerBox))
	{
		DrawReferenceActorsDebugLine();
		return;
	}

	// 2. SpawnerBox 内部属性变化（例如 Extent、Location 等）
	if (PropertyChangedEvent.MemberProperty &&
		PropertyChangedEvent.MemberProperty->GetFName() == FName("SpawnerBox"))
	{
		DrawReferenceActorsDebugLine();
		return;
	}
}

void ANeonTaskContainerActor::PushSelectionToProxies()
{
	Super::PushSelectionToProxies();
	DrawReferenceActorsDebugLine();
}

void ANeonTaskContainerActor::DrawReferenceActorsDebugLine()
{
	FlushPersistentDebugLines(GetWorld());
	if (!IsSelectedInEditor())
	{
		return;
	}

	DrawReferenceSpawnableLines(this, this->SpawnerBox);
}

void ANeonTaskContainerActor::DrawReferenceSpawnableLines(const ANeonTaskItemActorBase* ByReferencedActor,
                                                          const TArray<TSoftObjectPtr<ANeonTaskItemActorBase>>&
                                                          ReferencedActors, FColor LineColor)
{
	if (ByReferencedActor && !ReferencedActors.IsEmpty())
	{
		UWorld* World = ByReferencedActor->GetWorld();
		const FVector& StartLocation = ByReferencedActor->GetActorLocation();
		for (auto ReferencedActor : ReferencedActors)
		{
			if (ReferencedActor.IsValid())
			{
				auto GetReferencedActor = ReferencedActor.Get();
				const FVector& EndLocation = GetReferencedActor->GetActorLocation();

				DrawDebugLine(
					World,
					StartLocation,
					EndLocation,
					LineColor,
					true,
					-1,
					0,
					5.0f
				);
			}
		}
	}
}
#endif
