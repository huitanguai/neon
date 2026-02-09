#include "NeonAttackCollisionComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "Net/UnrealNetwork.h"
#include "DrawDebugHelpers.h"
#include "Net/Core/PushModel/PushModel.h"
#include "Physics/LyraCollisionChannels.h"
#include "CollisionQueryParams.h"


// Sets default values for this component's properties
UNeonAttackCollisionComponent::UNeonAttackCollisionComponent()
	//: TraceRadius( 0.1f ), TraceCheckInterval( 0.025f )
{
	// Set this component to be initialized when the game starts, and to be ticked every frame.  You can turn these features
	// off to improve performance if you don't need them.
	PrimaryComponentTick.bStartWithTickEnabled = false;
	PrimaryComponentTick.bCanEverTick = false;

	// Add EObjectTypeQuery::ObjectTypeQuery3(Pawn) value to objects to collide with
	ObjectTypesToCollideWith.Add(EObjectTypeQuery::ObjectTypeQuery3);
}

// Called when the game starts
void UNeonAttackCollisionComponent::BeginPlay()
{
	Super::BeginPlay();
}

bool UNeonAttackCollisionComponent::IsIgnoredClass(const TSubclassOf<AActor>& ActorClass)
{
	for (const auto& IgnoredClass : IgnoredClasses)
	{
		if (ActorClass->IsChildOf(IgnoredClass))
			return true;
	}
	return false;
}

bool UNeonAttackCollisionComponent::IsWatchedClass(const TSubclassOf<AActor>& ActorClass)
{
	for (const auto& WatchedClass : WatchedClasses)
	{
		if (ActorClass->IsChildOf(WatchedClass))
			return true;
	}
	return false;
}

bool UNeonAttackCollisionComponent::IsIgnoredProfileName(const FName& ProfileName)
{
	// is profile name in array of ignored profile names
	return IgnoredCollisionProfileNames.Contains(ProfileName);
}

void UNeonAttackCollisionComponent::UpdateCollidingComponent(UPrimitiveComponent* Component, const FNeonAttackCollisionData& AttackCollisionData)
{// 如果是已经存在的mesh组件，则更新数据，否则添加数据
	if (Component && AttackCollisionData.SocketCollisions.Num() > 0 && GetOwnerRole() == ENetRole::ROLE_Authority)
	{
		AttackCollisionsMap.Add(Component, AttackCollisionData);
		for (FNeonSocketCollisionData& SocketCollisionData : AttackCollisionsMap[Component].SocketCollisions)
		{
			SocketCollisionData.IsSocketValid = Component->DoesSocketExist(SocketCollisionData.SocketName);
			SocketCollisionData.OwnerMeshComponent = Component;
		}
	}
}

void UNeonAttackCollisionComponent::NotifyOnHit(const FHitResult& HitResult, UPrimitiveComponent* CollidingComponent, const FGameplayTag& GameplayTag)
{
	// Notify native before blueprint
	OnHitNative.Broadcast(HitResult, CollidingComponent, GameplayTag);
	OnHit.Broadcast(HitResult, CollidingComponent, GameplayTag);
}

void UNeonAttackCollisionComponent::PerformTraceCheck()
{
	UWorld* World = GetWorld();
	if(nullptr == World)
		return;

	TArray<AActor*> IgnoredActors{ HitActors };
	IgnoredActors.Add(GetOwner());

	const ECollisionChannel TraceChannel = Lyra_TraceChannel_Weapon;
	FCollisionQueryParams TraceParams(SCENE_QUERY_STAT(PerformTraceCheck), bTraceComplex, GetOwner());
	TraceParams.bReturnPhysicalMaterial = true;
	TraceParams.AddIgnoredActors(IgnoredActors);

	for (FNeonSocketCollisionData& SocketCollisionData : ActiveSocketCollisions)
	{
		FVector* pSocketLocation = LastFrameSocketLocations.Find(SocketCollisionData.SocketName);
		if (SocketCollisionData.OwnerMeshComponent && pSocketLocation)
		{
			FVector StartTrace = *pSocketLocation;
			const FVector& EndTrace = SocketCollisionData.OwnerMeshComponent->GetSocketLocation(SocketCollisionData.SocketName);
			bool WasHit = false;
			TArray<FHitResult> HitResults;

			switch (SocketCollisionData.SocketCollisionType)
			{
			case ESocketCollisionType::CT_Line:
				WasHit = World->LineTraceMultiByChannel(HitResults, StartTrace, EndTrace, TraceChannel, TraceParams);
				break;
			case ESocketCollisionType::CT_Sphere:
				WasHit = World->SweepMultiByChannel(HitResults, StartTrace, EndTrace, FQuat::Identity, TraceChannel, FCollisionShape::MakeSphere(SocketCollisionData.SphereRadius), TraceParams);
				break;
			case ESocketCollisionType::CT_Box:
				WasHit = World->SweepMultiByChannel(HitResults, StartTrace, EndTrace, FQuat(SocketCollisionData.BoxOrientation), TraceChannel, FCollisionShape::MakeBox(SocketCollisionData.BoxHalfSize), TraceParams);
				break;
			case ESocketCollisionType::CT_Capsule:
				WasHit = World->SweepMultiByChannel(HitResults, StartTrace, EndTrace, FQuat(SocketCollisionData.CapsuleRotator), TraceChannel, FCollisionShape::MakeCapsule(SocketCollisionData.CapsuleRadius, SocketCollisionData.CapsuleHalfHeight), TraceParams);
				break;
			default:
				break;
			}

			if (WasHit)
			{
				for (const FHitResult& HitResult : HitResults)
				{
					if (HitResult.GetActor()
						&& !HitActors.Contains(HitResult.GetActor())
						&& IsWatchedClass(HitResult.GetActor()->GetClass())
						&& !IsIgnoredClass(HitResult.GetActor()->GetClass())
						&& !IsIgnoredProfileName(HitResult.Component->GetCollisionProfileName()))
					{
						HitActors.Add(HitResult.GetActor());
						NotifyOnHit(HitResult, SocketCollisionData.OwnerMeshComponent, SocketCollisionData.AttackGameplayTag);
#if WITH_EDITOR
						if (bDebug)
						{
							switch (SocketCollisionData.SocketCollisionType)
							{
							case ESocketCollisionType::CT_Line:
								DrawDebugLine(World, StartTrace, HitResult.Location, FColor::Red, false, 3.0f, 0, 2.0f);
								break;
							case ESocketCollisionType::CT_Sphere:
								DrawDebugSphere(World, HitResult.Location, SocketCollisionData.SphereRadius, 2, FColor::Red, false, 3.0f, 0, 1.f);
								break;
							case ESocketCollisionType::CT_Box:
								DrawDebugBox(World, HitResult.Location, SocketCollisionData.BoxHalfSize, FColor::Red, false, 3.0f, 0, 1.0f);
								break;
							case ESocketCollisionType::CT_Capsule:
								DrawDebugCapsule(World, HitResult.Location, SocketCollisionData.CapsuleHalfHeight, SocketCollisionData.CapsuleRadius, FQuat(SocketCollisionData.CapsuleRotator), FColor::Red, false, 3.0f, 0, 1.0f);
								break;
							default:
								break;
							}
						}
#endif
					}
				}
			}
#if WITH_EDITOR
			if (bDebug)
			{
				DrawDebugLine(World, StartTrace, EndTrace, FColor::Green, false, 5.0f);
			}
#endif
			*pSocketLocation = EndTrace;
		}
	}
}

void UNeonAttackCollisionComponent::TraceCheckLoop()
{
	// on first tick just update socket locations so on next tick it will be able to compare socket locations
	if(bIsCollisionActivated)
	{
		PerformTraceCheck();
	}
}

void UNeonAttackCollisionComponent::ActivateCollision(const TArray<FName>& InSocketNames, const FGameplayTag& AttackGameplayTag)
{
	if (GetOwnerRole() == ENetRole::ROLE_Authority)
	{
		Clear();

		for (auto& Elem : AttackCollisionsMap)
		{
			for (FNeonSocketCollisionData& SocketCollisionData : Elem.Value.SocketCollisions)
			{
				if (InSocketNames.Contains(SocketCollisionData.SocketName) && SocketCollisionData.OwnerMeshComponent && SocketCollisionData.IsSocketValid)
				{
					const FVector& SocketLocation = SocketCollisionData.OwnerMeshComponent->GetSocketLocation(SocketCollisionData.SocketName);
					LastFrameSocketLocations.Add(SocketCollisionData.SocketName, SocketLocation);
					SocketCollisionData.AttackGameplayTag = AttackGameplayTag;
					ActiveSocketCollisions.Push(SocketCollisionData);
				}
			}
		}

		bIsCollisionActivated = ActiveSocketCollisions.Num() > 0;
	}

	if (bIsCollisionActivated && GetWorld())
	{
		GetWorld()->GetTimerManager().SetTimer(TimerHandle_TraceCheck, this, &UNeonAttackCollisionComponent::TraceCheckLoop, TraceCheckInterval, true);
	}
}


void UNeonAttackCollisionComponent::DeactivateCollision()
{
	if(bIsCollisionActivated && GetOwnerRole() == ENetRole::ROLE_Authority)
	{
		bIsCollisionActivated = false;
		if (TimerHandle_TraceCheck.IsValid() && GetWorld())
		{
			GetWorld()->GetTimerManager().ClearTimer(TimerHandle_TraceCheck);
			TimerHandle_TraceCheck.Invalidate();
		}
	}
}

void UNeonAttackCollisionComponent::Clear()
{
	ActiveSocketCollisions.Empty();
	LastFrameSocketLocations.Empty();
	HitActors.Empty();

	if (TimerHandle_TraceCheck.IsValid() && GetWorld())
	{
		GetWorld()->GetTimerManager().ClearTimer(TimerHandle_TraceCheck);
		TimerHandle_TraceCheck.Invalidate();
	}
}