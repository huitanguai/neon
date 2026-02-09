// Fill out your copyright notice in the Description page of Project Settings.


#include "Equipment/Projectile/Fragments/ProjectileFragment_Homing.h"

#include "LyraLogChannels.h"
#include "TimerManager.h"
#include "Base/Character/NeonCharacterBase.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "Equipment/Projectile/NeonProjectileBase.h"
#include "Equipment/Projectile/NeonProjectileComponent.h"
#include "Equipment/Projectile/NeonProjectileMovementComponent.h"
#include "Tools/NeonLogSetting.h"

// A map that stores the Projectile launch time, for calculate time elapsed after launch
TMap<TWeakObjectPtr<ANeonProjectileBase>, FProjectileHomingData> ProjectileDataMap;

void UProjectileFragment_Homing::OnProjectileLaunched(ANeonProjectileBase* Projectile, const FProjectileLaunchParams& LaunchParams) const
{
	if (!IsValid(Projectile) || !Projectile->GetWorld() || !Projectile->ProjectileMovement)
	{
		return;
	}

	const FHomingSpec HomingSpec = LaunchParams.GetNormalizedHomingSpec();

	FProjectileHomingData& Data = ProjectileDataMap.FindOrAdd(Projectile);
	if (bUseNoise)
	{
		Data.NoiseSeed = GenerateNoiseFromSeed(LaunchParams.ProjectileGuid);
	}
	Data.Character = Cast<ANeonCharacterBase>(HomingSpec.TargetActor);
	Data.LaunchTime = Projectile->GetWorld()->GetTimeSeconds();
	Data.CurrentStageIndex = INDEX_NONE;
	Data.StageStartTime = Data.LaunchTime;
	Data.OriginalGravityScale = Projectile->ProjectileMovement->ProjectileGravityScale;
	Data.Runtime = Projectile->ProjectileMovement->HomingRuntime;
	Data.Runtime.HomingLocation = HomingSpec.HomingLocation; // 如果有的话保存
	Data.Runtime.HomingSocketName = HomingSpec.TargetSocket;
	Data.Runtime.LocalAimOffset = HomingSpec.LocalAimOffset;

	if (Stages.IsValidIndex(0))
	{
		// Index 自增1
		EnterNextStage(Projectile, Data);
	}
}

void UProjectileFragment_Homing::OnProjectileTick(ANeonProjectileBase* Projectile, float DeltaTime) const
{
	if (!IsValid(Projectile) || !Projectile->GetWorld() || !Projectile->ProjectileMovement) return;

	FProjectileHomingData* Data = ProjectileDataMap.Find(Projectile);
	if (!Data)
		return;

	// 先Tick再Launch，TODO：Launch之后再tick
	if (Data->CurrentStageIndex == INDEX_NONE || !Stages.IsValidIndex(Data->CurrentStageIndex))
		return;

	const FGuidanceStageConfig& Stage = Stages[Data->CurrentStageIndex];
	
	// 噪声叠加
	if (Stage.NoiseScale > 0.f)
	{
		ApplyNoise(Projectile, *Data, Stage.DownNoiseScale, DeltaTime, Stage.NoiseScale, Stage.NoiseAbsFlags);
	}
	
	// 阶段切换
	if (CheckStageExit(Projectile, Stage, *Data))
	{
		EnterNextStage(Projectile, *Data);
	}
}

void UProjectileFragment_Homing::OnProjectileExploded(ANeonProjectileBase* Projectile, const FVector& Location,
                                                      const FRotator& Rotation, EGrenadeDetonationType DetonationType, const FHitResult& HitResult) const
{
	Super::OnProjectileExploded(Projectile, Location, Rotation, DetonationType, HitResult);
	
	ClearHomingData(Projectile);
}

void UProjectileFragment_Homing::ClearHomingData(TWeakObjectPtr<ANeonProjectileBase> Projectile) const
{
	
	if (Projectile.IsValid() && Projectile.Get()->ProjectileMovement)
	{
		if (FProjectileHomingData* HomingData = ProjectileDataMap.Find(Projectile))
		{
			auto& MoveComp = Projectile.Get()->ProjectileMovement;
			Projectile.Get()->GetWorld()->GetTimerManager().ClearTimer(HomingData->HomingTimerHandle);
			MoveComp->ClearAllHomingData();
			ProjectileDataMap.Remove(Projectile);
		}
	}
}


const FVector UProjectileFragment_Homing::GenerateNoiseFromSeed(int32 Seed) const
{
	FRandomStream Stream(Seed);
	return NoiseRandomness * FVector(Stream.FRandRange(-1.f, 1.f), Stream.FRandRange(-1.f, 1.f), Stream.FRandRange(-1.f, 1.f));
}

void UProjectileFragment_Homing::UpdateCurrentStage(ANeonProjectileBase* Projectile, const FProjectileHomingData& Data, const FGuidanceStageConfig& Stage) const
{
	auto& MoveComp = Projectile->ProjectileMovement;

	if (!MoveComp)
	{
		return;
	}

	FProjectileHomingRuntime Runtime = MoveComp->HomingRuntime;

	EHomingMode Mode;
	USceneComponent* TargetComponent = nullptr;
	if (Data.Character && Data.Character->IsAlive())
	{
		if (Data.Character->GetMesh())
		{
			TargetComponent = Data.Character->GetMesh();
		}
		else
		{
			TargetComponent = Data.Character->GetRootComponent();
		}
		Mode = bAllowHomingInvalidTarget ? EHomingMode::HomeToLastKnown : EHomingMode::HomeToTarget;
	}
	else
	{
		if (Data.CurrentStageIndex == 0)
		{
			// 这部分只能在第一阶段完成，否则没有理由设置HomingLocation
			Mode = EHomingMode::HomeToFixed;
			Runtime.HomingLocation = Data.Runtime.HomingLocation;
		}
		else
		{
			if (bAllowHomingInvalidTarget)
			{
				Mode = EHomingMode::HomeToLastKnown;
			}
			else
			{
				// TODO Create another Homing Mode? That follows the previous homing mode?
				Mode = EHomingMode::HomeToFixed;
			}
		}
	}

	MoveComp->ProjectileGravityScale = Stage.GravityScaleOverride;
	if (Stage.TargetMode != ETargetMode::None)
	{
		Runtime.WorldOffset = Stage.Offset;
		Runtime.bIsHomingProjectile = true;
		Runtime.HomingAccelerationMag = Stage.AccelPolicy.InitialHomingMagnitude;
		// 3.a 设置局部偏移 LocalAimOffset
		// TODO 如果 Stage 有覆盖配置，则用 Stage 配置；否则使用发射时的 LocalAimOffset
		Runtime.LocalAimOffset = Data.Runtime.LocalAimOffset;
	}

	// Stage Socket 可以覆盖当前Launch Params的Socket
	FName SocketName = Stage.SocketName;
	if (SocketName == NAME_None)
	{
		SocketName = Data.Runtime.HomingSocketName;
	}

	Runtime.HomingMode = Mode;
	Runtime.TargetComponent = TargetComponent;
	Runtime.HomingSocketName = SocketName;

	MoveComp->ApplyHomingRuntime(Runtime);
}

void UProjectileFragment_Homing::ApplyNoise(ANeonProjectileBase* Projectile, const FProjectileHomingData& Data,
                                            const FVector& DownNoiseScale, float DeltaTime, float Scale, int32 NoiseAbsFlags) const
{
	double Time = Projectile->GetWorld()->GetTimeSeconds() - Data.LaunchTime;
	FVector NoiseOffset;

	NoiseOffset.X = FMath::PerlinNoise1D(Time * NoiseFrequency + Data.NoiseSeed.X);
	NoiseOffset.Y = FMath::PerlinNoise1D(Time * NoiseFrequency + Data.NoiseSeed.Y);
	NoiseOffset.Z = FMath::PerlinNoise1D(Time * NoiseFrequency + Data.NoiseSeed.Z);

	NoiseOffset *= DownNoiseScale;

	ENoiseAbsFlags Flags = static_cast<ENoiseAbsFlags>(NoiseAbsFlags);
	if (EnumHasAllFlags(Flags, ENoiseAbsFlags::X)) // 检查第一位
	{
		NoiseOffset.X = FMath::Abs(NoiseOffset.X);
	}
	
	if (EnumHasAllFlags(Flags, ENoiseAbsFlags::Y)) // 检查第二位
	{
		NoiseOffset.Y = FMath::Abs(NoiseOffset.Y);
	}
	
	if (EnumHasAllFlags(Flags, ENoiseAbsFlags::Z)) // 检查第三位
	{
		NoiseOffset.Z = FMath::Abs(NoiseOffset.Z);
	}
	
	NoiseOffset *= DeltaTime;
	NoiseOffset *= NoiseAmplitude * Scale;
	Projectile->ProjectileMovement->AddForce(NoiseOffset);
}

void UProjectileFragment_Homing::OnAccelPolicyUpdate(TWeakObjectPtr<ANeonProjectileBase> Projectile, const FGuidanceStageConfig Stage) const
{
	if (!Projectile.IsValid() || !Projectile->ProjectileMovement) return;

	FProjectileHomingData* Data = ProjectileDataMap.Find(Projectile);
	if (!Data) return;
	
	auto& MoveComp = Projectile->ProjectileMovement;

	const float Elapsed = Projectile->GetWorld()->GetTimeSeconds() - Data->LaunchTime;
	if (!Stages.IsValidIndex(Data->CurrentStageIndex)) return;
	// ===== 保底逻辑 =====
	if (Elapsed < Stages[Data->CurrentStageIndex].AccelPolicy.InitialStrengthDuration)
	{
		return; // 不进入加速策略
	}
	
	// 进入具体策略
	switch (Stage.AccelPolicy.AccelType)
	{
		case EAccelPolicyType::Increment:
			{
				MoveComp->HomingAccelerationMagnitude += Stage.AccelPolicy.AccelIncrement;
				MoveComp->HomingRuntime.HomingAccelerationMag = MoveComp->HomingAccelerationMagnitude;
				break;
			}

		case EAccelPolicyType::CurveByDistance:
			{
				if (Stage.AccelPolicy.AccelCurve)
				{
					FVector Aim = Projectile->ProjectileMovement->GetAimLocation();
					float Distance = FVector::Dist(Projectile->GetActorLocation(), Aim);
					MoveComp->HomingAccelerationMagnitude = Stage.AccelPolicy.AccelCurve->GetFloatValue(Distance);
					MoveComp->HomingRuntime.HomingAccelerationMag = MoveComp->HomingAccelerationMagnitude;
				}
				break;
			}

		case EAccelPolicyType::CurveByTime:
			{
				if (Stage.AccelPolicy.AccelCurve)
				{
					MoveComp->HomingAccelerationMagnitude = Stage.AccelPolicy.AccelCurve->GetFloatValue(Elapsed);
					MoveComp->HomingRuntime.HomingAccelerationMag = MoveComp->HomingAccelerationMagnitude;
				}
				break;
			}

		case EAccelPolicyType::None:
		default:
			{
				MoveComp->HomingAccelerationMagnitude = Stages[Data->CurrentStageIndex].AccelPolicy.InitialStrengthDuration;
				MoveComp->HomingRuntime.HomingAccelerationMag = MoveComp->HomingAccelerationMagnitude;
				break;
			}
	}
}

void UProjectileFragment_Homing::SetupAccelPolicy(ANeonProjectileBase* Projectile, const FGuidanceStageConfig& Stage,
                                                  FProjectileHomingData& Data) const
{
	auto& MoveComp = Projectile->ProjectileMovement;
	if (!MoveComp) return;
	
	// 先清掉上个阶段可能残留的定时器
	Projectile->GetWorld()->GetTimerManager().ClearTimer(Data.HomingTimerHandle);
	
	const float UpdateInterval = Stage.AccelPolicy.AccelUpdateInterval > 0.f 
		? Stage.AccelPolicy.AccelUpdateInterval : 0.1f;

	// 先执行一次
	OnAccelPolicyUpdate(Projectile, Stage);

	FTimerDelegate Delegate;
	Delegate.BindUObject(this, &UProjectileFragment_Homing::OnAccelPolicyUpdate, TWeakObjectPtr(Projectile), Stage);

	Projectile->GetWorld()->GetTimerManager().SetTimer(
		Data.HomingTimerHandle, Delegate, UpdateInterval, true
	);
}

bool UProjectileFragment_Homing::CheckStageExit(ANeonProjectileBase* Projectile, const FGuidanceStageConfig& Stage,
                                                const FProjectileHomingData& Data) const
{
	// EvaluateStageAimPoint
	const FVector CurrentAim = Projectile->ProjectileMovement->GetAimLocation();
	
	for (const FStageExitCondition& Cond : Stage.ExitConditions)
	{
		switch (Cond.Type)
		{
		case EStageExitConditionType::ByTime:
			{
				float Elapsed = Projectile->GetWorld()->GetTimeSeconds() - Data.StageStartTime;
				if (Elapsed >= Cond.Threshold) return true;
				break;
			}

		case EStageExitConditionType::ByXYDistance:
			{
				if (FVector::Dist2D(Projectile->GetActorLocation(), CurrentAim) <= Cond.Threshold) return true;
				break;
			}

		case EStageExitConditionType::ByZDiff:
			{
				if (FMath::Abs(Projectile->GetActorLocation().Z - CurrentAim.Z) <= Cond.Threshold) return true;
				break;
			}

		case EStageExitConditionType::ByDistance:
			{
				FVector Distance = Projectile->GetActorLocation();
				if (FVector::Distance(Distance, CurrentAim) <= Cond.Threshold) return true;
			}

		default:
			break;
		}
	}

	return false;
}

void UProjectileFragment_Homing::EnterNextStage(ANeonProjectileBase* Projectile, FProjectileHomingData& Data) const
{
	// 如果是INDEX_NONE会自增1
	int32 NextIndex = Data.CurrentStageIndex + 1;
	if (Stages.IsValidIndex(NextIndex))
	{
		Data.CurrentStageIndex = NextIndex;
		Data.StageStartTime = Projectile->GetWorld()->GetTimeSeconds();

		const FGuidanceStageConfig& Stage = Stages[NextIndex];

		// 静态绑定的 Movement 配置
		UpdateCurrentStage(Projectile, Data, Stage);

		// 初始化加速策略
		SetupAccelPolicy(Projectile, Stage, Data);
	}
	else
	{
		// 已完成最后阶段，可直接终止或维持最后状态
		if (bExplodeAfterFinalStage)
		{
			Projectile->InternalDetonate(EGrenadeDetonationType::Impact, FHitResult());
		}
	}
	// NEON_UE_LOG(this, LogNeonProjectile, Warning, TEXT("StageIndex=%d, Stages.Num=%d"), Data.CurrentStageIndex, Stages.Num());
}
