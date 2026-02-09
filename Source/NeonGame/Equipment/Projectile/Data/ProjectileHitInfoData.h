#pragma once

#include "CoreMinimal.h"

#include "PhysicalMaterials/PhysicalMaterial.h"   // EPhysicalSurface, SurfaceType_Default
#include "Engine/DataTable.h"  

#include "Runtime/PhysicsCore/Public/Chaos/ChaosEngineInterface.h"
#include "ProjectileHitInfoData.generated.h"

USTRUCT(Blueprintable, BlueprintType)
struct FProjectileHitInfoData
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite)
	bool bIsHit = false;

	UPROPERTY(BlueprintReadWrite)
	TWeakObjectPtr<class AActor> Actor = nullptr;

	UPROPERTY(BlueprintReadWrite)
	TWeakObjectPtr<class UPrimitiveComponent> Component = nullptr;

	UPROPERTY(BlueprintReadWrite)
	FName BoneName;

	UPROPERTY(BlueprintReadWrite)
	FVector Location = FVector::ZeroVector;

	UPROPERTY(BlueprintReadWrite)
	FVector Normal = FVector::ZeroVector;

	UPROPERTY(BlueprintReadWrite)
	int32 HitItem = -1;

	UPROPERTY(BlueprintReadWrite)
	TEnumAsByte<EPhysicalSurface> HitPhysicalSurface = SurfaceType_Default;

	UPROPERTY(BlueprintReadWrite)
	float Timestamp = 0;

	UPROPERTY(BlueprintReadWrite)
	FVector ProjectileLocation = FVector::ZeroVector;

	UPROPERTY()
	uint64 ProjectileID = 0;
	
	// bool NetSerialize(FArchive& Ar, class UPackageMap* Map, bool& bOutSuccess)
	// {
	// 	Ar << bIsHit;
	// 	Ar.Serialize(&Actor, sizeof(TWeakObjectPtr<AActor>));
	// 	Ar.Serialize(&Component, sizeof(TWeakObjectPtr<UPrimitiveComponent>));
	// 	Ar << BoneName;
	// 	Ar << Location;
	// 	Ar << Normal;
	// 	Ar << HitItem;
	// 	Ar << HitPhysicalSurface;
	// 	Ar << Timestamp;
	// 	Ar << ProjectileLocation;
	// 	Ar << ProjectileID;
 //        
	// 	bOutSuccess = true;
	// 	return true;
	// }
};


UENUM(BlueprintType)
enum class EProjectileExplosionType : uint8
{
	SceneDestroyable,
	LineOfSight,
	AdditionalHitPoints
};

USTRUCT(BlueprintType)
struct FProjectileExplosionTargetInfoData
{
	GENERATED_BODY()

	UPROPERTY()
	TWeakObjectPtr<AActor> TargetActor;

	UPROPERTY()
	FVector TargetLocation = FVector::ZeroVector;

	UPROPERTY()
	float DistanceFromCenter = 0.f;

	UPROPERTY(BlueprintReadWrite)
	TWeakObjectPtr<class UPrimitiveComponent> Component = nullptr;

	UPROPERTY(BlueprintReadWrite)
	FName BoneName;

	UPROPERTY(BlueprintReadWrite)
	int32 HitItem = -1;

	UPROPERTY(BlueprintReadWrite)
	TEnumAsByte<EPhysicalSurface> HitPhysicalSurface = SurfaceType_Default;

	UPROPERTY(BlueprintReadWrite)
	FVector Location = FVector::ZeroVector;

	UPROPERTY(BlueprintReadWrite)
	FVector Normal = FVector::ZeroVector;

	UPROPERTY()
	float ExplosionRatio = 0.f;

	UPROPERTY()
	EProjectileExplosionType ExplosionType = EProjectileExplosionType::LineOfSight;
};

USTRUCT(BlueprintType)
struct FProjectileExplosionInfoData
{
	GENERATED_BODY()
	
	UPROPERTY()
	uint64 ProjectileID;
	
	UPROPERTY()
	FVector ExplosionLocation = FVector::ZeroVector;

	UPROPERTY()
	FRotator ExplosionRotation = FRotator::ZeroRotator;

	UPROPERTY()
	TArray<FProjectileExplosionTargetInfoData> Targets;

	UPROPERTY()
	float Timestamp = 0.f;
};

// template<>
// struct TStructOpsTypeTraits<FProjectileHitInfoData> : public TStructOpsTypeTraitsBase2<FProjectileHitInfoData>
// {
// 	enum
// 	{
// 		WithNetSerializer = true,
// 	};
// };
