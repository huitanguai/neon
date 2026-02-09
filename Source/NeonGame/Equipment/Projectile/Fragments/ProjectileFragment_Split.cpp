#include "ProjectileFragment_Split.h"
#include "Equipment/Projectile/NeonProjectileBase.h"
#include "Equipment/Projectile/NeonProjectileComponent.h"
#include "Character/LyraCharacter.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerState.h"
#include "Kismet/GameplayStatics.h"
#include "Tools/NeonBlueprintFunctionLibrary.h"
#include "DataRegistrySource.h"
#include "LyraLogChannels.h"
#include "Weapons/NeonBulletManager.h"
#include "Tools/NeonLogSetting.h"


void UProjectileFragment_Split::OnProjectileExploded(ANeonProjectileBase* Projectile, const FVector& ExplodedLocation,
                                                     const FRotator& ExplodedRotation, EGrenadeDetonationType DetonationType,
                                                     const FHitResult& HitResult) const
{
	if (!IsValid(Projectile) || !Projectile->GetWorld())
	{
		return;
	}

	// Ensure split logic only runs on the server
	if (Projectile->GetWorld()->IsNetMode(NM_Client))
	{
		return;
	}

	UNeonProjectileComponent* GrenadeComp = nullptr;

	// Get the instigator pawn to find the GrenadeComponent
	APawn* GrenadeInstigatorPawn = Projectile->GetInstigator();
	if (GrenadeInstigatorPawn)
	{
		GrenadeComp = GrenadeInstigatorPawn->GetComponentByClass<UNeonProjectileComponent>();
	}

	// Fallback: try to get it from the grenade's owner
	if (!GrenadeComp) 
	{
		if (AActor* GrenadeOwner = Projectile->GetOwner())
		{
			GrenadeComp = GrenadeOwner->GetComponentByClass<UNeonProjectileComponent>();
		}
	}

	if (!GrenadeComp)
	{
		NEON_UE_LOG(this, LogNeonGrenade, Error, TEXT("UProjectileFragment_Split: GrenadeComp is null on server. Cannot perform split."));
		return;
	}

	// 根据DetonationType选择参数
	FDataRegistryId CurrentSubGrenadeID;
	int32 CurrentSplitCount = 0;
	float CurrentSpawnRadius = 0.0f;
	float CurrentRocketSpeed = 0.0f;
	float CurrentPitchDeviation = 0.0f;
	float CurrentYawDeviation = 0.0f;
	float CurrentConeAngle = 0.0f;
	float CurrentRocketInitialDelay = 0.0f;
	float CurrentRocketDelayStep = 0.0f;

	if (DetonationType == EGrenadeDetonationType::Impact)
	{
		CurrentSubGrenadeID = Impact_SubGrenadeID;
		CurrentSplitCount = Impact_SplitCount;
		CurrentSpawnRadius = Impact_SpawnRadius;
		CurrentRocketSpeed = Impact_RocketSpeed;
		CurrentPitchDeviation = Impact_PitchDeviation;
		CurrentYawDeviation = Impact_YawDeviation;
		CurrentConeAngle = Impact_ConeAngle;
		CurrentRocketInitialDelay = Impact_RocketInitialDelay;
		CurrentRocketDelayStep = Impact_RocketDelayStep;
	}
	else
	{
		CurrentSubGrenadeID = AirBurst_SubGrenadeID;
		CurrentSplitCount = AirBurst_SplitCount;
		CurrentSpawnRadius = AirBurst_SpawnRadius;
		CurrentRocketSpeed = AirBurst_RocketSpeed;
		CurrentPitchDeviation = AirBurst_PitchDeviation;
		CurrentYawDeviation = AirBurst_YawDeviation;
		CurrentConeAngle = AirBurst_ConeAngle;
		CurrentRocketInitialDelay = AirBurst_RocketInitialDelay;
		CurrentRocketDelayStep = AirBurst_RocketDelayStep;
	}

	if (CurrentSplitCount <= 0)
	{
		return;
	}

	if (!CurrentSubGrenadeID.IsValid())
	{
		NEON_UE_LOG(this, LogNeonGrenade, Error,
		       TEXT("UProjectileFragment_Split: Selected SubGrenadeID is not valid for DetonationType: %s."),
		       *UEnum::GetValueAsString(DetonationType));
		return;
	}

	auto GenerateNormalDistribution = [](float mean, float stdDev) -> float
	{
		float u1 = FMath::FRand();
		float u2 = FMath::FRand();
		if (u1 < 0.0001f) u1 = 0.0001f;
		float z = FMath::Sqrt(-2.0f * FMath::Loge(u1)) * FMath::Cos(2.0f * PI * u2);
		return mean + stdDev * z;
	};

	float AngleStep = 360.0f / CurrentSplitCount;

	FVector BaseDirection;
	if (DetonationType == EGrenadeDetonationType::Impact && HitResult.ImpactNormal.SizeSquared() > KINDA_SMALL_NUMBER)
	{
		BaseDirection = HitResult.ImpactNormal;
	}
	else
	{
		BaseDirection = ExplodedRotation.RotateVector(FVector::ForwardVector);
	}
	BaseDirection.Normalize();

	FVector RightVector = FVector::CrossProduct(BaseDirection, FVector(0, 0, 1));
	if (RightVector.IsNearlyZero())
	{
		RightVector = FVector(1, 0, 0);
	}
	RightVector.Normalize();

	const int32 RegionsCount = 4;
	TArray<TArray<int32>> RegionIndices;
	RegionIndices.SetNum(RegionsCount);
	for (int32 RegionIdx = 0; RegionIdx < RegionsCount; ++RegionIdx)
	{
		RegionIndices[RegionIdx].Reserve(FMath::CeilToInt(CurrentSplitCount / float(RegionsCount)) + 1);
	}
	for (int32 i = 0; i < CurrentSplitCount; ++i)
	{
		int32 RegionIndex = (i * RegionsCount) / CurrentSplitCount;
		RegionIndex = FMath::Clamp(RegionIndex, 0, RegionsCount - 1);
		RegionIndices[RegionIndex].Add(i);
	}

	TArray<float> DelayTimeArray;
	DelayTimeArray.SetNum(CurrentSplitCount);
	int32 TimeIndex = 0;
	if (CurrentSplitCount > 0)
	{
		while (TimeIndex < CurrentSplitCount)
		{
			TArray<int32> RegionOrder = {0, 1, 2, 3};
			for (int32 i = RegionOrder.Num() - 1; i > 0; --i)
			{
				int32 SwapIndex = FMath::RandRange(0, i);
				RegionOrder.Swap(i, SwapIndex);
			}
			for (int32 i = 0; i < RegionsCount && TimeIndex < CurrentSplitCount; ++i)
			{
				int32 RegionIndex = RegionOrder[i];
				if (RegionIndices[RegionIndex].Num() > 0)
				{
					int32 RandomPosIndex = FMath::RandRange(0, RegionIndices[RegionIndex].Num() - 1);
					int32 TargetIndex = RegionIndices[RegionIndex][RandomPosIndex];
					DelayTimeArray[TargetIndex] = CurrentRocketInitialDelay + (CurrentRocketDelayStep * TimeIndex);
					RegionIndices[RegionIndex].RemoveAt(RandomPosIndex);
					TimeIndex++;
				}
			}
		}
	}

	NEON_UE_LOG(this, LogNeonGrenade, Warning, TEXT("UProjectileFragment_Split: OnGrenadeExploded CurrentSplitCount: %d."), CurrentSplitCount);
	//AddServerCacheBulletNum
	if (UNeonBulletManager* BulletMgr = UNeonBulletManager::Get(Projectile))
	{
		if (ALyraCharacter* Character = Cast<ALyraCharacter>(Projectile->GetOwner()))
		{
			BulletMgr->AddServerCacheBulletNum(Character, Projectile -> WeaponInstance.Get(), CurrentSplitCount);
		}
	}
	for (int32 i = 0; i < CurrentSplitCount; ++i)
	{
		float CircleAngle = AngleStep * i;
		float YawDev = GenerateNormalDistribution(0.0f, CurrentYawDeviation);
		float PitchDev = GenerateNormalDistribution(0.0f, CurrentPitchDeviation);

		FVector CurrentDirection = BaseDirection;
		CurrentDirection = CurrentDirection.RotateAngleAxis(CurrentConeAngle + PitchDev, RightVector);
		CurrentDirection = CurrentDirection.RotateAngleAxis(CircleAngle + YawDev, BaseDirection);
		CurrentDirection.Normalize();

		FVector CircleOffset = CurrentDirection * CurrentSpawnRadius;
		FVector OffsetLocation = ExplodedLocation + CircleOffset;
		FRotator SpawnRotation = CurrentDirection.Rotation();
		FTransform SpawnTransform(SpawnRotation, OffsetLocation);


		FTransform OriginalTransform = SpawnTransform;

		FCollisionShape CollisionShape = FCollisionShape::MakeSphere(20.f);
		bool bFoundSafe = UNeonBlueprintFunctionLibrary::FindSafeSpawnLocation(
			Projectile->GetWorld(),
			SpawnTransform,
			CollisionShape,
			300.f
		);

		FColor AdjustedColor = bFoundSafe ? FColor::Green : FColor::Red; // 成功找到安全位置用绿色，失败用红色


		if (bDrawDebug)
		{
			UKismetSystemLibrary::DrawDebugSphere(
				Projectile->GetWorld(),
				OffsetLocation,
				10.0f,
				12,
				FColor::Yellow, // 原始位置用黄色

				5.0f,

				2.0f
			);

			UKismetSystemLibrary::DrawDebugSphere(
				Projectile->GetWorld(),
				SpawnTransform.GetLocation(),
				10.0f,
				12,
				AdjustedColor,

				5.0f,

				2.0f
			);
			
			UKismetSystemLibrary::DrawDebugLine(
				Projectile->GetWorld(),
				OriginalTransform.GetLocation(),
				SpawnTransform.GetLocation(),
				FColor::White,

				5.0f,

				1.0f
			);

			// 绘制调整后的发射方向
			UKismetSystemLibrary::DrawDebugLine(
				Projectile,
				SpawnTransform.GetLocation(),
				SpawnTransform.GetLocation() + (SpawnTransform.GetRotation().GetForwardVector() * 100.0f),
				AdjustedColor,

				5.0f,

				2.0f
			);

			// 绘制碰撞检测范围
			UKismetSystemLibrary::DrawDebugSphere(
				Projectile,
				SpawnTransform.GetLocation(),
				20.0f, // CollisionShape 半径
				12,
				FColor::Blue,

				5.0f,

				0.5f
			);
		}
		FProjectileLaunchParams Params = FProjectileLaunchParams(SpawnTransform, CurrentSubGrenadeID, CurrentRocketSpeed, Projectile -> WeaponInstance.Get(), DelayTimeArray[i]);
		GrenadeComp->PredictLaunchGrenade(Params);
	}
}
