#include "AnimNotifyState_DropActorFromAnim.h"

#include "NeonWeaponDefine.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "System/LyraActorUtilities.h"
#include "Tools/NeonBlueprintFunctionLibrary.h"

UAnimNotifyState_DropActorFromAnim::UAnimNotifyState_DropActorFromAnim()
{
}

void UAnimNotifyState_DropActorFromAnim::NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
                                                     float TotalDuration, const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyBegin(MeshComp, Animation, TotalDuration, EventReference);
}

void UAnimNotifyState_DropActorFromAnim::NotifyTick(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
	float FrameDeltaTime)
{
	if (!IsValid(MeshComp)) return;
	if (!IsValid(MeshComp->GetOwner())) return;

	if(!UNeonBlueprintFunctionLibrary::IsClientOrStandalone(MeshComp->GetOwner()))
	{
		return;
	}
	
	PrevSocketLocation = LastSocketLocation;
	PrevSocketRotator = LastSocketRotator;
	PrevDeltaTime = FrameDeltaTime;
	LastSocketLocation = MeshComp->GetSocketLocation(AttachSocketName);
	LastSocketRotator = MeshComp->GetSocketRotation(AttachSocketName);

 	//FVector Velocity = (LastSocketLocation - PrevSocketLocation) / FMath::Max(PrevDeltaTime, KINDA_SMALL_NUMBER);
	//UWorld* World = MeshComp ? MeshComp->GetWorld() : nullptr;
	//FString NetModeStr = World ? GetNetModeString(World) : TEXT("Unknown");
	// UE_LOG(LogTemp, Warning, TEXT("End,%f, %f, %f, %f, %s"), FrameDeltaTime, LastSocketLocation.X -PrevSocketLocation.X,
	//        LastSocketLocation.Y-PrevSocketLocation.Y, LastSocketLocation.Z-PrevSocketLocation.Z, *NetModeStr);
	// UE_LOG(LogTemp, Warning, TEXT("End,%f, %f, %f, %f, %s"), FrameDeltaTime, LastSocketLocation.X,
	//        LastSocketLocation.Y, LastSocketLocation.Z, *NetModeStr);
}

void UAnimNotifyState_DropActorFromAnim::NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
                                              const FAnimNotifyEventReference& EventReference)
{
	if (!MeshComp) return;


	if (!MeshComp->GetOwner())return;

	if(!UNeonBlueprintFunctionLibrary::IsClientOrStandalone(MeshComp->GetOwner()))
	{
		return;
	}
	
	UWorld* World = MeshComp->GetWorld();
	if (!World) return;

	// 2. 生成Actor
	if (!IsValid(SpawnedActorClass))
	{
		return;
	}
	FTransform SpawnRelativeTransform = MeshComp->GetSocketTransform(AttachSocketName, RTS_Component);

	SpawnRelativeTransform = SpawnRelativeTransform * FixedOffSetTransform; // 正确叠加

	FTransform MeshCompWorldTransform = MeshComp->GetComponentTransform();

	FTransform NewWorldTransform = SpawnRelativeTransform * MeshCompWorldTransform; // 转换到世界空间

	AActor* SpawnedActor = World->SpawnActor<AActor>(SpawnedActorClass, NewWorldTransform);
	if (UStaticMeshComponent* StaticMeshComponent = SpawnedActor->GetComponentByClass<UStaticMeshComponent>())
	{
		if (SpawnedStaticMesh)
		{
			StaticMeshComponent->SetStaticMesh(SpawnedStaticMesh);
		}
	}
	SpawnedActor->SetLifeSpan(SpawnedActorLifeTime);
	if (!SpawnedActor) return;

	FVector Velocity = (LastSocketLocation - PrevSocketLocation) / FMath::Max(PrevDeltaTime, KINDA_SMALL_NUMBER);
	FQuat PrevQuat = PrevSocketRotator.Quaternion();
	FQuat LastQuat = LastSocketRotator.Quaternion();
	FQuat DeltaQuat = LastQuat * PrevQuat.Inverse();

	FVector Axis;
	float Angle;
	DeltaQuat.ToAxisAndAngle(Axis, Angle);

	FVector AngularVelocity = Axis * (Angle / FMath::Max(PrevDeltaTime, KINDA_SMALL_NUMBER));

	FVector WorldAngularVelocity = MeshComp->GetOwner()->GetActorQuat().RotateVector(AngularVelocity);
	
	//UE_LOG(LogTemp, Warning, TEXT("End, %f, %f, %f, %s"), LastSocketLocation.X, LastSocketLocation.Y, LastSocketLocation.Z, *NetModeStr);
	
	// 5. 启用物理模拟
	UStaticMeshComponent* PrimComp =SpawnedActor->GetComponentByClass<UStaticMeshComponent>();
	if (PrimComp)
	{
		PrimComp->SetSimulatePhysics(true);
	
		// 6. 赋速度给物理系统
		PrimComp->SetPhysicsLinearVelocity(Velocity*VelocityRate);
		//FVector WorldAngularVelocity = MeshComp->GetOwner()->GetActorQuat().RotateVector(AngularVelocity);
		PrimComp->SetPhysicsAngularVelocityInRadians(WorldAngularVelocity);
	}
}
