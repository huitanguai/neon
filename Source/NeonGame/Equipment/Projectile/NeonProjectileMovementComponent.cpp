// Fill out your copyright notice in the Description page of Project Settings.


#include "Equipment/Projectile/NeonProjectileMovementComponent.h"

#include "DrawDebugHelpers.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Tools/NeonLogSetting.h"


static bool GDrawDebugSphere = false;

FAutoConsoleCommand ToggleDebugSphereCmd(
	TEXT("neon.Debug.ProjectileMovement"),
	TEXT("Toggle debug sphere aim location drawing"),
	FConsoleCommandDelegate::CreateLambda([]()
	{
		GDrawDebugSphere = !GDrawDebugSphere;
		NEON_UE_LOG(nullptr, LogNeonProjectile, Warning, TEXT("neon.Debug.ProjectileMovement = %s"), GDrawDebugSphere ? TEXT("ON") : TEXT("OFF"));
	})
);

UNeonProjectileMovementComponent::UNeonProjectileMovementComponent(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
}

FVector UNeonProjectileMovementComponent::ComputeHomingAcceleration(const FVector& InVelocity, float DeltaTime) const
{
	if (HomingRuntime.bIsHomingProjectile && !HomingRuntime.CurrentAimLocation.IsNearlyZero())
	{
		return ComputeAccelerationTowards(HomingRuntime.CurrentAimLocation);
	}

	if (HomingTargetComponent.IsValid())
	{
		// Fallback: UE 默认行为
		return Super::ComputeHomingAcceleration(InVelocity, DeltaTime);
	}

	return FVector::Zero();
}

FVector UNeonProjectileMovementComponent::ComputeAcceleration(const FVector& InVelocity, float DeltaTime) const
{
	// Default 模式直接用父类逻辑
	if (HomingRuntime.HomingMode == EHomingMode::Default)
	{
		return Super::ComputeAcceleration(InVelocity, DeltaTime);
	}

	FVector Accel = FVector::ZeroVector;

	// 1. 重力
	Accel.Z += GetGravityZ();

	// 2. 外部本帧施加的力
	Accel += PendingForceThisUpdate;

	// 3. 计算的数据
	if (HomingRuntime.bIsHomingProjectile)
	{
		Accel += ComputeHomingAcceleration(InVelocity, DeltaTime);
	}

	return Accel;
}

void UNeonProjectileMovementComponent::TickComponent(float DeltaTime, enum ELevelTick TickType,
	FActorComponentTickFunction* ThisTickFunction)
{
	HomingRuntime.CurrentAimLocation = ComputeCurrentAimLocation();
	TRACE_CPUPROFILER_EVENT_SCOPE(UNeonProjectileMovementComponentTick);
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
}

void UNeonProjectileMovementComponent::ApplyHomingRuntime(const FProjectileHomingRuntime& Runtime)
{
	HomingRuntime = Runtime;
	HomingTargetComponent = Runtime.TargetComponent;
	HomingAccelerationMagnitude = Runtime.HomingAccelerationMag;
	bIsHomingProjectile = Runtime.bIsHomingProjectile;
}

void UNeonProjectileMovementComponent::ClearAllHomingData()
{
	HomingRuntime = FProjectileHomingRuntime();
	bIsHomingProjectile = false;
	HomingAccelerationMagnitude = 0.f;
	HomingTargetComponent.Reset();
}

FVector UNeonProjectileMovementComponent::ComputeCurrentAimLocation() const
{
	FVector AimLocation = FVector::ZeroVector;
	
	TWeakObjectPtr<USceneComponent> RuntimeTarget = HomingRuntime.TargetComponent.IsValid() ? HomingRuntime.TargetComponent : HomingTargetComponent;

	if (RuntimeTarget.IsValid())
	{
		if (HomingRuntime.HomingSocketName != NAME_None)
		{
			AimLocation = RuntimeTarget.Get()->GetSocketTransform(HomingRuntime.HomingSocketName).GetLocation();
		}
		else
		{
			AimLocation = RuntimeTarget.Get()->GetComponentLocation();
		}
	}

	else if (HomingRuntime.HomingMode == EHomingMode::HomeToFixed && !HomingRuntime.HomingLocation.IsNearlyZero())
	{
		AimLocation = HomingRuntime.HomingLocation;
	}
	
	else if (HomingRuntime.HomingMode == EHomingMode::HomeToLastKnown && !HomingRuntime.TargetLastFrameLocation.IsNearlyZero())
	{
		AimLocation = HomingRuntime.TargetLastFrameLocation;
	}

	// 应用局部偏移
	AddLocalAimOffset(AimLocation);

	// 应用世界空间偏移
	AimLocation += HomingRuntime.WorldOffset;

	// 只在目标存在时更新
	if (RuntimeTarget.IsValid())
	{
		HomingRuntime.TargetLastFrameLocation = AimLocation;
	}

#if WITH_EDITOR
	if (GDrawDebugSphere)
	{
		FColor Color = FColor::Yellow;
		if (GetWorld()->GetNetMode() == NM_DedicatedServer)
		{
			Color = FColor::Red;
		}
		DrawDebugSphere(
			GetWorld(),
			AimLocation,
			30.f,
			10,
			Color,
			false,
			5.f,
			0,
			1.f
		);
	}

#endif

	return AimLocation;
}

void UNeonProjectileMovementComponent::AddLocalAimOffset(FVector& OutResult) const
{
	if (HomingRuntime.LocalAimOffset.IsNearlyZero())
	{
		return;
	}

	// 参考 Transform：Socket 优先，其次是 Component
	USceneComponent* TargetComp = HomingRuntime.TargetComponent.IsValid() ? HomingRuntime.TargetComponent.Get() : HomingTargetComponent.Get();

	if (TargetComp && TargetComp->IsRegistered())
	{
		FTransform RefTransform = TargetComp->GetComponentTransform();
		// 如果有 Socket，局部偏移就相对于 Socket
		if (!HomingRuntime.HomingSocketName.IsNone())
		{
			if (USkeletalMeshComponent* SkelMesh = Cast<USkeletalMeshComponent>(TargetComp))
			{
				if (SkelMesh->DoesSocketExist(HomingRuntime.HomingSocketName))
				{
					RefTransform = SkelMesh->GetSocketTransform(HomingRuntime.HomingSocketName, RTS_World);
				}
			}
		}
		const FVector WorldOffsetFromLocal = RefTransform.TransformVector(HomingRuntime.LocalAimOffset);

		// 在当前基础 AimLocation 上，再沿着 Mesh/Socket 朝向偏移
		OutResult += WorldOffsetFromLocal;
	}
	// 没有TargetComp那就不做偏移
}

FVector UNeonProjectileMovementComponent::ComputeAccelerationTowards(const FVector& TargetLocation) const
{
	/*FString Msg = FString::Printf(TEXT("HomingAccelerationMagnitude = %f"), HomingAccelerationMagnitude);
	GEngine->AddOnScreenDebugMessage(-1, 2.f, FColor::Yellow, Msg);*/
	return (TargetLocation - UpdatedComponent->GetComponentLocation()).GetSafeNormal() * HomingAccelerationMagnitude;
}
