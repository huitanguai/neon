// Fill out your copyright notice in the Description page of Project Settings.


#include "GameplayAbilityTargetActor_UltSingleLineTrace.h"
#include "DataRegistrySubsystem.h"
#include "AbilitySystem/NeonAbilitySystemBlueprintLibrary.h"
#include "AbilitySystem/Abilities/Ultimate/NeonBeaconData.h"
#include "Character/LyraCharacter.h"
#include "Engine/World.h"

AGameplayAbilityTargetActor_UltSingleLineTrace::AGameplayAbilityTargetActor_UltSingleLineTrace(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickGroup = TG_PostUpdateWork;
	bDestroyOnConfirmation = false;
}

void AGameplayAbilityTargetActor_UltSingleLineTrace::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (ReticleActor.IsValid())
	{
		FHitResult HitResult = PerformTrace(SourceActor);
		FVector TraceLocation = HitResult.IsValidBlockingHit() ? HitResult.ImpactPoint : HitResult.TraceEnd;
		ReticleActor->SetActorLocation(TraceLocation);
		ReticleActor->SetIsTargetValid( HitResult.IsValidBlockingHit());
	}
}

FHitResult AGameplayAbilityTargetActor_UltSingleLineTrace::PerformTrace(AActor* InSourceActor)
{
	const FBeaconConfig* BeaconConfig = UDataRegistrySubsystem::Get()->GetCachedItem<FBeaconConfig>(RegistryId);
	if (!BeaconConfig) return FHitResult();

	ALyraCharacter* SourceCharacter = Cast<ALyraCharacter>(InSourceActor);
	if (!SourceCharacter) return FHitResult();
	
	// 获取相机位置与朝向
	FVector CameraPos = FVector::ZeroVector;
	FVector	CameraDir = FVector::ZeroVector;
	if (!UNeonAbilitySystemBlueprintLibrary::GetCameraPositionAndDirection(SourceCharacter, CameraPos, CameraDir)) return FHitResult();
	
	FVector TraceStart = CameraPos;
	FVector TraceEnd = TraceStart + (CameraDir * BeaconConfig->MaxRange * 1.5f);
	
	FHitResult HitResult;
	FCollisionQueryParams CollisionQueryParams(SCENE_QUERY_STAT(SkillTargetTrace), true, SourceCharacter);
	CollisionQueryParams.bReturnPhysicalMaterial = false;
	CollisionQueryParams.AddIgnoredActor(SourceCharacter);
	
	// 射线检测: 仅命中地板使用ECC_Camera摄像机通道, 命中场景中可视物使用ECC_Visibility 
	ECollisionChannel ECCType = BeaconConfig->bOnlyHitGround ? ECC_Camera : ECC_Visibility;
	if (GetWorld()->LineTraceSingleByChannel(HitResult, TraceStart, TraceEnd, ECCType, CollisionQueryParams))
	{
		// 1. 命中点Pawn类型检测
		if (BeaconConfig->bFilterPawn && HitResult.GetActor() && HitResult.GetActor()->IsA(APawn::StaticClass())) return FHitResult();

		// 2. 命中点地形检测
		if (BeaconConfig->bGroundCheck)
		{
			FVector HitNormal = HitResult.ImpactNormal;
			float Angle = FMath::RadiansToDegrees(FMath::Acos(FVector::DotProduct(HitNormal, FVector::UpVector)));
			// 倾角检查
			if (Angle >= BeaconConfig->GroundInclination) return FHitResult();

			// 从地面向高空打射线, 避免在室内释放时电柱落到房子上方
			FHitResult BuildingCheck;
			FVector GroundStartPoint = HitResult.ImpactPoint + FVector(0.0f, 0.0f, 100.0f);
			FVector SkyEndPoint = HitResult.ImpactPoint + FVector(0.0f, 0.0f, 10000.0f);
			if (GetWorld()->LineTraceSingleByChannel(BuildingCheck, GroundStartPoint, SkyEndPoint, ECCType, CollisionQueryParams)) return FHitResult();
		}

		float DistFromCam = FVector::Dist(TraceStart, HitResult.ImpactPoint);
		// 超出最大范围
		if (DistFromCam > BeaconConfig->MaxRange) return FHitResult();
	}
	
	return HitResult;
}

bool AGameplayAbilityTargetActor_UltSingleLineTrace::IsConfirmTargetingAllowed()
{
	FHitResult HitResult = PerformTrace(SourceActor);
	return HitResult.bBlockingHit;
}