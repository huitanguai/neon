// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonShootWeaponBallisticLogic.h"

#include "AbilitySystemComponent.h"
#include "NeonGlobalWeaponSubsystem.h"
#include "NeonWeaponGlobalGameSetting.h"
#include "NeonWeaponStateComponent.h"
#include "Character/LyraCharacter.h"
#include "Curves/CurveFloat.h"
#include "TimerManager.h"
#include "Engine/World.h"
#include "Tools/NeonBlueprintFunctionLibrary.h"
#include "Tools/NeonLogSetting.h"


UNeonShootWeaponBallisticLogic::UNeonShootWeaponBallisticLogic()
	: bBeginDecay(false)
	  , bRecoilSoft(false)
	  , bSpringSoft(false)
	  , bSpringX(true)
	  , bSpringY(true)
{
}

void UNeonShootWeaponBallisticLogic::Init(ULyraWeaponInstance* WeaponInstance)
{
	Super::Init(WeaponInstance);

	NeonWeaponStateComponent = UNeonWeaponStateComponent::FindWeaponStateComponent(OwnerCharacter.Get());
}

void UNeonShootWeaponBallisticLogic::UnInit(ULyraWeaponInstance* WeaponInstance)
{
	if (const UWorld* World = GetWorld())
	{
		FTimerManager& TimerManager = World->GetTimerManager();
		if (CombosDecayHandler.IsValid())
		{
			TimerManager.ClearTimer(CombosDecayHandler);
		}

		if (CombosEmptyHandler.IsValid())
		{
			TimerManager.ClearTimer(CombosEmptyHandler);
		}

		if (HitPlayerHandler.IsValid())
		{
			TimerManager.ClearTimer(HitPlayerHandler);
		}

		if (SpringCoolHandler.IsValid())
		{
			TimerManager.ClearTimer(SpringCoolHandler);
		}
	}

	CombosDecayHandler.Invalidate();
	CombosEmptyHandler.Invalidate();
	HitPlayerHandler.Invalidate();
	SpringCoolHandler.Invalidate();
	ShootBulletIndex = 0;
	bBeginDecay = false;
	CheckDecayTotal = 0.f;
	bRecoilSoft = false;
	CurFireRecoilTarget = FVector2D::ZeroVector;
	CurFireRecoilRandom = FVector2D::ZeroVector;
	PoseRecoilFactor = FRecoilFactor4D();
	AttachRecoilFactor = FRecoilFactor4D();
	CurHitRecoilFactor = FRecoilFactor4D(FVector2D::UnitVector, FVector2D::UnitVector);
	CurFireSpringTarget = FVector2D::ZeroVector;
	CurSpringHeat = FVector2D::ZeroVector;
	bSpringSoft = false;
	CurPressGunTarget = FVector::ZeroVector;
	bSpringX = true;
	bSpringY = true;

	Super::UnInit(WeaponInstance);
}

void UNeonShootWeaponBallisticLogic::OnWeaponShoot(UNeonShootWeaponInstance* WeaponInstance)
{
	Super::OnWeaponShoot(WeaponInstance);
	OnWeaponShootInner(WeaponInstance);
}

void UNeonShootWeaponBallisticLogic::OnWeaponStartFire(UNeonShootWeaponInstance* WeaponInstance)
{
	Super::OnWeaponStartFire(WeaponInstance);
	OnWeaponStartFireInner(WeaponInstance);
}

void UNeonShootWeaponBallisticLogic::OnWeaponStopFire(UNeonShootWeaponInstance* WeaponInstance)
{
	Super::OnWeaponStopFire(WeaponInstance);
	OnWeaponStopFireInner(WeaponInstance);
}

void UNeonShootWeaponBallisticLogic::OnWeaponShootInner_Implementation(UNeonShootWeaponInstance* WeaponInstance)
{
	const UNeonShootWeaponDataAsset* ShootWeaponData = GetWeaponData();
	if (!OwnerCharacter.IsValid() || !ShootWeaponData) { return; }
	if (UNeonBlueprintFunctionLibrary::GetPlayerIsStandaloneOrAutonomousProxy(OwnerCharacter.Get()))
	{
		UpdateRecoilFactor(GFrameCounter);
		CalculateFireRecoil();
		CalculateFireSpring();
		if (ShootWeaponData->RecoilType == ERecoilType::Soft)
		{
			SetFireRecoilSoft(true);
		}
		else if (ShootWeaponData->RecoilType == ERecoilType::Hard)
		{
			OperateFireRecoilHard();
		}
	}
}

void UNeonShootWeaponBallisticLogic::OnWeaponStartFireInner_Implementation(UNeonShootWeaponInstance* WeaponInstance)
{
	if (!OwnerCharacter.IsValid()) { return; }
	bBeginDecay = false;
	SetFireRecoverySoft(false, false);
	bWaitRecovery = false;

	if (const UWorld* World = OwnerCharacter->GetWorld())
	{
		if (CombosDecayHandler.IsValid()) { World->GetTimerManager().ClearTimer(CombosDecayHandler); }
		if (CombosEmptyHandler.IsValid()) { World->GetTimerManager().ClearTimer(CombosEmptyHandler); }
		if (SpringCoolHandler.IsValid()) { World->GetTimerManager().ClearTimer(SpringCoolHandler); }
	}
}

void UNeonShootWeaponBallisticLogic::OnWeaponStopFireInner_Implementation(UNeonShootWeaponInstance* WeaponInstance)
{
	if (!OwnerCharacter.IsValid()) { return; }
	if (const UWorld* World = OwnerCharacter->GetWorld())
	{
		if (const UNeonShootWeaponDataAsset* ShootWeaponData = GetWeaponData())
		{
			World->GetTimerManager().SetTimer(CombosDecayHandler, this,
			                                  &UNeonShootWeaponBallisticLogic::TriggerRecoilDecay,
			                                  ShootWeaponData->RecoilDecayDelay, false);
			World->GetTimerManager().SetTimer(CombosEmptyHandler, this,
			                                  &UNeonShootWeaponBallisticLogic::StopRecoilImmediately,
			                                  ShootWeaponData->RecoilResetDelay, false);

			if (ShootWeaponData -> bCameraRecoilRecoveryByStopFire)
			{
				OperateFireRecovery();
			}
			else
			{
				bWaitRecovery = true;
			}
			
		}
	}
}

void UNeonShootWeaponBallisticLogic::OperatePressGun(const float DeltaYaw, const float DeltaPitch)
{
	const UNeonShootWeaponDataAsset* ShootWeaponData = GetWeaponData();
	if (!ShootWeaponData) return;


	// 向下压枪会抵消回弹效果
	if (CurFireSpringTarget.Y < 0.f)
	{
		const bool isImmediateSpringType = GetSpringType() == ESpringType::Immediately;
		if (DeltaYaw != 0.f)
		{
			if (!isImmediateSpringType)
			{
				CurPressGunTarget.X += DeltaYaw;
				float HorizontalRecoilThreshold = GetIsAiming() ? ShootWeaponData->HorizontalRecoilThreshold
				: ShootWeaponData->HorizontalRecoilThreshold_Rlx;
				if (FMath::Abs(CurPressGunTarget.X) >= ShootWeaponData->HorizontalRecoilThreshold)
				{
					bSpringX = false;
				}
			}
		}

		if (DeltaPitch != 0.f)
		{
			if (isImmediateSpringType && DeltaPitch > 0.0f)
			{
				CurFireSpringTarget.Y += DeltaPitch;
				CurFireSpringTarget.Y = FMath::Min(CurFireSpringTarget.Y, 0.0f);
			}
			else
			{
				CurPressGunTarget.Y += DeltaPitch;
			}
		}

		if (CvarShootWeaponBallisticLogicLog.GetValueOnGameThread() > 0)
		{
			NEON_UE_LOG(OwnerCharacter.Get(),LogNeonWeapon, Log,
			       TEXT("bSpringSoft: %s, bRecoilSoft: %s, DeltaYaw: %f, DeltaPitch: %f, CurPressGunTarget: (%f, %f)"),
			       bSpringSoft ? TEXT("true") : TEXT("false"),
			       bRecoilSoft ? TEXT("true") : TEXT("false"),
			       DeltaYaw,
			       DeltaPitch,
			       CurPressGunTarget.X,
			       CurPressGunTarget.Y);
		}
	}
}

FVector2D UNeonShootWeaponBallisticLogic::GetFireRecoilRandom()
{
	CurFireRecoilRandom = FVector2D::ZeroVector;
	UpdateRecoilFactor(GFrameCounter);
	CalculateFireRecoilRandom();
	return CurFireRecoilRandom;
}

FVector2D UNeonShootWeaponBallisticLogic::GetFireRecoilTarget()
{
	return CurFireRecoilTarget;
}

void UNeonShootWeaponBallisticLogic::Tick(float DeltaTime)
{
	QUICK_SCOPE_CYCLE_COUNTER(STAT_ShootWeaponBallisticTick);
	const UNeonShootWeaponDataAsset* ShootWeaponData = GetWeaponData();
	if (!ShootWeaponData) { return; }
	bool bAutoIncrementBulletCount = GetIsAiming() ? ShootWeaponData->bAutoIncrementBulletCount
	: ShootWeaponData->bAutoIncrementBulletCount_Rlx;
	if (bAutoIncrementBulletCount && bBeginDecay)
	{
		OperateCombosDecay(DeltaTime);
	}
	if (bRecoilSoft)
	{
		OperateFireRecoilSoft(DeltaTime);
	}
	if (bSpringSoft)
	{
		OperateFireRecoverySoft(DeltaTime);
	}
	if (bWaitRecovery)
	{
		OperateWaitFireRecoverySoft(DeltaTime);
	}
	if (GetSpringType() == ESpringType::Immediately)
	{
		OperateFireRecoveryImmediately(DeltaTime);
	}
}

ESpringType UNeonShootWeaponBallisticLogic::GetSpringType()
{
	const UNeonShootWeaponDataAsset* ShootWeaponData = GetWeaponData();
	if (!ShootWeaponData) return ESpringType::None;

	if (GetIsAiming())
	{
		return ShootWeaponData->SpringType;
	}
	return ShootWeaponData->SpringType_Rlx;
}

void UNeonShootWeaponBallisticLogic::SetAttachRecoilFactor(FRecoilFactor4D factor)
{
	AttachRecoilFactor = factor;
}

FRecoilFactor4D UNeonShootWeaponBallisticLogic::GetRecoilPoseFactorNow(const uint64 FrameCounter)
{
	return GetRecoilPoseFactor(GetRecoilPose(FrameCounter), FrameCounter);
}

bool UNeonShootWeaponBallisticLogic::GetIsAiming()
{
	if (OwnerWeaponInstance.IsValid())
	{
		return OwnerWeaponInstance->GetIsAiming();
	}
	return false;
}

//开始衰减
void UNeonShootWeaponBallisticLogic::TriggerRecoilDecay()
{
	bBeginDecay = true;
	CheckDecayTotal = 0.0f;
}

//直接中断
void UNeonShootWeaponBallisticLogic::StopRecoilImmediately()
{
	bBeginDecay = false;
	ShootBulletIndex = 0;
}

void UNeonShootWeaponBallisticLogic::HandleHitFeedbackCooldown()
{
	CurHitRecoilFactor.RecoilFactor = FVector2D::UnitVector;
	CurHitRecoilFactor.RandomFactor = FVector2D::UnitVector;
}

void UNeonShootWeaponBallisticLogic::ExecuteSpringCooldown()
{
	if (const UNeonShootWeaponDataAsset* ShootWeaponData = GetWeaponData())
	{
		if (GetSpringType() == ESpringType::Soft)
		{
			SetFireRecoilSoft(false);
			SetFireRecoverySoft(true);
		}
		else if (GetSpringType() == ESpringType::Hard)
		{
			OperateFireRecoveryHard();
		}
	}
}

bool UNeonShootWeaponBallisticLogic::IsNearBallisticPrecision(float value)
{
	if (const UNeonShootWeaponDataAsset* ShootWeaponData = GetWeaponData())
	{
		if (GetIsAiming())
		{
			return FMath::Abs(value) <= ShootWeaponData->ShootingAccuracy;
		}
		return FMath::Abs(value) <= ShootWeaponData->ShootingAccuracy_Rlx;
	}
	return FMath::Abs(value) <= 0.02f;
}

void UNeonShootWeaponBallisticLogic::OperateCombosDecay(float DeltaTime)
{
	if (const UNeonShootWeaponDataAsset* ShootWeaponData = GetWeaponData())
	{
		const float CurveSpeed = ShootWeaponData->RecoilDecayRateCurve
			                         ? ShootWeaponData->RecoilDecayRateCurve->GetFloatValue(ShootBulletIndex)
			                         : 1.f;
		CheckDecayTotal += CurveSpeed * DeltaTime;
		const int32 DecayInt = FMath::FloorToInt(CheckDecayTotal);
		CheckDecayTotal -= DecayInt;
		ShootBulletIndex -= DecayInt;
		ShootBulletIndex = FMath::Max(0, ShootBulletIndex);
	}
}

ENeonCharacterState UNeonShootWeaponBallisticLogic::GetRecoilPose(const uint64 FrameCounter)
{
	if (CurPosFrameCounter > 0 && CurPosFrameCounter == FrameCounter)
	{
		return CurPos;
	}

	const UNeonShootWeaponDataAsset* ShootWeaponData = GetWeaponData();
	if (!ShootWeaponData) return CurPos;

	if (!OwnerCharacter.IsValid()) return CurPos;
	FNeonCharacterState CharacterState = OwnerCharacter->GetNeonCharacterState();
	CurPos = ENeonCharacterState::ENeonCharacterState_Max;

	for (const auto& Impact : ShootWeaponData->RecoilPostureImpactMap)
	{
		if (CharacterState.HasState(Impact.Key))
		{
			CurPos = Impact.Key;
			break;
		}
	}
	
	CurPosFrameCounter = FrameCounter;
	return CurPos;
}

FRecoilFactor4D UNeonShootWeaponBallisticLogic::GetRecoilPoseFactor(ENeonCharacterState pose, const uint64 FrameCounter)
{
	if (CurFactorFrameCounter > 0 && CurFactorFrameCounter == FrameCounter)
	{
		return CurFactor;
	}

	const UNeonShootWeaponDataAsset* ShootWeaponData = GetWeaponData();
	if (OwnerCharacter.IsValid() && ShootWeaponData && NeonWeaponStateComponent.IsValid())
	{
		UAbilitySystemComponent* AbilitySystemComponent = OwnerCharacter->GetAbilitySystemComponent();
		if (AbilitySystemComponent && ShootWeaponData->RecoilPostureImpactMap.Contains(pose))
		{
			if (GetIsAiming())
			{
				CurFactor = ShootWeaponData->RecoilPostureImpactMap[pose].FactorAim;
			}
			else
			{
				CurFactor = ShootWeaponData->RecoilPostureImpactMap[pose].FactorNoAim;
				if (ShootWeaponData->HipFireRecoilSpreadCurve)
				{
					float LerpPercent = NeonWeaponStateComponent->GetAnimTimePercent();
					if (LerpPercent == 1.f)
					{
						LerpPercent = 0.f;
					}
					const float CurveScale = ShootWeaponData->HipFireRecoilSpreadCurve->GetFloatValue(LerpPercent);
					CurFactor.RandomFactor *= CurveScale;
				}
			}
		}
		else
		{
			CurFactor = FRecoilFactor4D();
		}
	}
	CurFactorFrameCounter = FrameCounter;
	return CurFactor;
}

void UNeonShootWeaponBallisticLogic::UpdateRecoilFactor(const uint64 FrameCounter)
{
	const ENeonCharacterState pose = GetRecoilPose(FrameCounter);
	PoseRecoilFactor = GetRecoilPoseFactor(pose, FrameCounter);
}

void UNeonShootWeaponBallisticLogic::CalculateFireRecoil()
{
	const UNeonShootWeaponDataAsset* ShootWeaponData = GetWeaponData();
	if (!ShootWeaponData && ShootWeaponData->RecoilType == ERecoilType::None)
	{
		return;
	}

	if (!OwnerCharacter.IsValid() && !UNeonBlueprintFunctionLibrary::GetPlayerIsStandaloneOrAutonomousProxy(OwnerCharacter.Get()))
	{
		return;
	}


	UNeonGlobalWeaponSubsystem* WeaponGlobalData = UNeonGlobalWeaponSubsystem::Get(OwnerCharacter.Get());
	if (!WeaponGlobalData)
	{
		return;
	}

	// 获取弹道
	FName BallisticName = GetIsAiming() ? ShootWeaponData->WeaponBallisticID : ShootWeaponData->WeaponBallisticID_Rlx;
	const FWeaponTrajectoryConfig* WBI = WeaponGlobalData->GetWeaponBallisticInfo(BallisticName);
	if (!WBI) return;
	const int32 pointNum = WBI->ProjectilePatterns.Num();
	const bool bLoopOffset = WBI->LoopOffsetIndex > 0 && WBI->LoopOffsetIndex < pointNum && ShootBulletIndex > WBI->LoopOffsetIndex;
	ShootBulletIndex %= pointNum;
	if (bLoopOffset) { ShootBulletIndex = FMath::Max(WBI->LoopOffsetIndex, ShootBulletIndex); }

	if (CVarWeaponFireLog.GetValueOnGameThread() > 0)
	{
		NEON_UE_LOG(OwnerCharacter.Get(),LogNeonWeapon, Verbose, TEXT("=====CalculateFireRecoil ShootBulletIndex:[%d]"), ShootBulletIndex);
	}

	const FQuat Quat = WBI->ProjectilePatterns.IsValidIndex(ShootBulletIndex)
		                   ? WBI->ProjectilePatterns[ShootBulletIndex]
		                   : FQuat::Identity;
	ShootBulletIndex++;

	const float BSRRFactorX = 1.0f; // ShootWeaponData->StabilizerRecoilFactorX; // 枪管稳定器相关，先屏蔽
	const float BSRRFactorY = 1.0f; // ShootWeaponData->StabilizerRecoilFactorY; // 枪管稳定器相关，先屏蔽

	if (ShootWeaponData -> bUseVectorSpringForCameraRecoil)
	{
		CurFireRecoilTarget.X += -(Quat.X) * PoseRecoilFactor.RecoilFactor.X * AttachRecoilFactor.RecoilFactor.X *
				BSRRFactorX * CurHitRecoilFactor.RecoilFactor.X;
		CurFireRecoilTarget.Y += Quat.Y * PoseRecoilFactor.RecoilFactor.Y * AttachRecoilFactor.RecoilFactor.Y * BSRRFactorY *
				CurHitRecoilFactor.RecoilFactor.Y;
	}
	else
	{
		CurFireRecoilTarget.X = -(Quat.X) * PoseRecoilFactor.RecoilFactor.X * AttachRecoilFactor.RecoilFactor.X *
        		BSRRFactorX * CurHitRecoilFactor.RecoilFactor.X;
		CurFireRecoilTarget.Y = Quat.Y * PoseRecoilFactor.RecoilFactor.Y * AttachRecoilFactor.RecoilFactor.Y * BSRRFactorY *
        		CurHitRecoilFactor.RecoilFactor.Y;
	}
	

	bool bAutoIncrementBulletCount = GetIsAiming() ? ShootWeaponData->bAutoIncrementBulletCount
	: ShootWeaponData->bAutoIncrementBulletCount_Rlx;
	if (bAutoIncrementBulletCount == false)
	{
		StopRecoilImmediately(); // 有的枪械不需要开火子弹下标递增
	}
}

void UNeonShootWeaponBallisticLogic::CalculateFireRecoilRandom()
{
	const UNeonShootWeaponDataAsset* ShootWeaponData = GetWeaponData();
	if (!ShootWeaponData || ShootWeaponData->RecoilType == ERecoilType::None)
	{
		return;
	}
	if (!OwnerCharacter.IsValid() || !UNeonBlueprintFunctionLibrary::GetPlayerIsStandaloneOrAutonomousProxy(OwnerCharacter.Get()))
	{
		return;
	}

	UNeonGlobalWeaponSubsystem* WeaponGlobalData = UNeonGlobalWeaponSubsystem::Get(OwnerCharacter.Get());
	if (!WeaponGlobalData) return;

	FName BallisticName = GetIsAiming() ? ShootWeaponData->WeaponBallisticID : ShootWeaponData->WeaponBallisticID_Rlx;
	const FWeaponTrajectoryConfig* WBI = WeaponGlobalData->GetWeaponBallisticInfo(BallisticName);
	if (!WBI) return;

	const FQuat Quat = WBI->ProjectilePatterns.IsValidIndex(ShootBulletIndex)
		                   ? WBI->ProjectilePatterns[ShootBulletIndex]
		                   : FQuat::Identity;
	//InAir随机先屏蔽
	// if (CurPos == ERecoilPose::InAir)
	// {
	// 	CurFireRecoilRandom.X = Quat.Z * PoseRecoilFactor.RandomFactor.X;
	// 	CurFireRecoilRandom.Y = Quat.W * PoseRecoilFactor.RandomFactor.Y;
	// }
	// else
	// {
		const float BSRRFactor = 1.0f; // At300_At300_at_rRandomRecoilFactor; // 配件散发影响系数，先屏蔽
		CurFireRecoilRandom.X = Quat.Z * PoseRecoilFactor.RandomFactor.X * AttachRecoilFactor.RandomFactor.X *
			BSRRFactor * CurHitRecoilFactor.RandomFactor.X;
		CurFireRecoilRandom.Y = Quat.W * PoseRecoilFactor.RandomFactor.Y * AttachRecoilFactor.RandomFactor.Y *
			BSRRFactor * CurHitRecoilFactor.RandomFactor.Y;
	// }
	{
		const bool bHasADS = GetIsAiming();
		const float maxValue = bHasADS ? ShootWeaponData->AimedMaxSpread : ShootWeaponData->HipFireMaxSpread;
		if (maxValue > 0.0f)
		{
			CurFireRecoilRandom.X = FMath::Min(CurFireRecoilRandom.X, maxValue);
			CurFireRecoilRandom.Y = FMath::Min(CurFireRecoilRandom.Y, maxValue);
		}

		if (bHasADS)
		{
			CurFireRecoilRandom.X *= ShootWeaponData->AimSpreadScale;
			CurFireRecoilRandom.Y *= ShootWeaponData->AimSpreadScale;
		}
	}
}

void UNeonShootWeaponBallisticLogic::OperateFireRecoilHard()
{
	const UNeonShootWeaponDataAsset* ShootWeaponData = GetWeaponData();
	if (!ShootWeaponData || ShootWeaponData->RecoilType != ERecoilType::Hard)
	{
		return;
	}
	if (!OwnerCharacter.IsValid() || !UNeonBlueprintFunctionLibrary::GetPlayerIsStandaloneOrAutonomousProxy(OwnerCharacter.Get()))
	{
		return;
	}

	OwnerCharacter->AddControllerInput(FRotator(CurFireRecoilTarget.Y, CurFireRecoilTarget.X, 0.f),
	                                   EViewControlReason::ShootWeaponFireRecoil);
	AddFireSpringValue(CurFireRecoilTarget.X, CurFireRecoilTarget.Y);
	CurFireRecoilTarget = FVector2D::ZeroVector;

	OperateFireRecovery();
}

void UNeonShootWeaponBallisticLogic::OperateFireRecoilSoft(float DeltaTime)
{
	const UNeonShootWeaponDataAsset* ShootWeaponData = GetWeaponData();
	if (!ShootWeaponData || ShootWeaponData->RecoilType != ERecoilType::Soft)
	{
		return;
	}
	if (!OwnerCharacter.IsValid() || !UNeonBlueprintFunctionLibrary::GetPlayerIsStandaloneOrAutonomousProxy(OwnerCharacter.Get()))
	{
		return;
	}

	// 如果配置了使用 VectorSpringInterp，则走弹簧插值分支
	if (ShootWeaponData->bUseVectorSpringForCameraRecoil)
	{
		const FVector TargetVec(CurFireRecoilTarget.X, CurFireRecoilTarget.Y, 0.0f);
		FVector CurrentVec(CameraRecoilSpringCurrent.X, CameraRecoilSpringCurrent.Y, 0.0f);

		const auto& SCfg = ShootWeaponData->CameraRecoilSpringConfig;

		
		FVector NewVec = UKismetMathLibrary::VectorSpringInterp(CurrentVec, TargetVec, CameraRecoilSpringState,
			SCfg.SpringStiffness, SCfg.SpringCriticalDamping, DeltaTime,
			SCfg.SpringMass, SCfg.TargetVelocityAmount, SCfg.bEnableSpringClamp,
			FVector(SCfg.SpringMinClamp.X, SCfg.SpringMinClamp.Y, 0.0f),
			FVector(SCfg.SpringMaxClamp.X, SCfg.SpringMaxClamp.Y, 0.0f),
			false);

		const FVector2D NewCurrent2D(NewVec.X, NewVec.Y);
		FVector2D DeltaApplied = NewCurrent2D - CameraRecoilSpringCurrent;

		// 最大累计检查
		float MaxRecoilSumY = GetIsAiming() ? ShootWeaponData->MaxRecoilSumY : ShootWeaponData->MaxRecoilSumY_Rlx;
		if (FMath::Abs(CurFireSpringTarget.Y) > MaxRecoilSumY)
		{
			if (CvarShootWeaponBallisticLogicLog.GetValueOnGameThread() > 0)
			{
				NEON_UE_LOG(OwnerCharacter.Get(),LogNeonWeapon, Log, TEXT("CurFireSpringTarget.Y:[%f],MaxRecoilSumY[%f]"),
				       CurFireSpringTarget.Y, MaxRecoilSumY);
			}
			DeltaApplied.Y = 0.f;
		}

		// 将 delta 应用到相机
		OwnerCharacter->AddControllerInput(FRotator(DeltaApplied.Y, DeltaApplied.X, 0.f), EViewControlReason::ShootWeaponFireRecoil);

		// 更新弹簧当前输出（不改 CurFireRecoilTarget 因为弹簧插值是累加总量 而不是当帧量）
		CameraRecoilSpringCurrent = NewCurrent2D;
		
		CurFireSpringTarget.X += DeltaApplied.X;
		CurFireSpringTarget.Y += DeltaApplied.Y;

		//弹簧结束判断
		const float VelSqr = CameraRecoilSpringState.Velocity.SizeSquared();
		const float VelEpsSqr = SCfg.RecoilStopVelocityTolerance * SCfg.RecoilStopVelocityTolerance;
		if (VelSqr <= VelEpsSqr && FMath::Abs(CameraRecoilSpringCurrent.Y - CurFireRecoilTarget.Y) <= SCfg.RecoilStopDistanceTolerance)
		{
			SetFireRecoilSoft(false);
		}

		if (CvarShootWeaponBallisticLogicLog.GetValueOnGameThread() > 0)
		{
			NEON_UE_LOG(OwnerCharacter.Get(),LogNeonWeapon, Log, TEXT("BallisticTickOperation CameraRecoilSpringCurrent.Y:[%f],,CurFireRecoilTarget.Y[%f],diff[%f] VelSqr[%f]"),
				   CameraRecoilSpringCurrent.Y, CurFireRecoilTarget.Y,FMath::Abs(CameraRecoilSpringCurrent.Y - CurFireRecoilTarget.Y),VelSqr);
		}

		// 保留原来与压枪比较的逻辑
		if (bRecoilSoft && bSpringSoft && !bSpringY)
		{
			const float diff = CurFireSpringTarget.Y + CurPressGunTarget.Y;
			const bool bPressGunBig = diff > 0.f; // 压枪厉害 (比较压枪和上弹)
			bSpringX = bPressGunBig ? false : true;
			bSpringY = bPressGunBig ? false : true;
			if (!bPressGunBig)
			{
				CurFireSpringTarget.Y = FMath::Max(CurFireSpringTarget.Y, diff);
			}
		}

		return;
	}

	// 原有 FInterpTo
	FVector2D gap = GetFireRecoilGap(DeltaTime);
	CurFireRecoilTarget -= gap;
	float MaxRecoilSumY = GetIsAiming() ? ShootWeaponData->MaxRecoilSumY : ShootWeaponData->MaxRecoilSumY_Rlx;
	if (FMath::Abs(CurFireSpringTarget.Y) > MaxRecoilSumY)
	{
		gap.Y = 0.f;
	}

	if (CvarShootWeaponBallisticLogicLog.GetValueOnGameThread() > 0)
	{
		NEON_UE_LOG(OwnerCharacter.Get(),LogNeonWeapon, Log, TEXT("CurFireSpringTarget.Y:[%f],MaxRecoilSumY[%f]"),
		       CurFireSpringTarget.Y, MaxRecoilSumY);
	}

	OwnerCharacter->AddControllerInput(FRotator(gap.Y, gap.X, 0.f), EViewControlReason::ShootWeaponFireRecoil);
	AddFireSpringValue(gap.X, gap.Y);

	if (bRecoilSoft && bSpringSoft && !bSpringY)
	{
		// 回弹开始后 可能上弹还未结束 （如果这时bSpringY为false 则要比较压枪和上弹了）
		const float diff = CurFireSpringTarget.Y + CurPressGunTarget.Y;
		const bool bPressGunBig = diff > 0.f; // 压枪厉害 (比较压枪和上弹)
		bSpringX = bPressGunBig ? false : true;
		bSpringY = bPressGunBig ? false : true;
		if (!bPressGunBig)
		{
			CurFireSpringTarget.Y = FMath::Max(CurFireSpringTarget.Y, diff);
		}
	}

	if (FMath::IsNearlyZero(CurFireRecoilTarget.X) && FMath::IsNearlyZero(CurFireRecoilTarget.Y))
	{
		SetFireRecoilSoft(false);
	}
}

void UNeonShootWeaponBallisticLogic::SetFireRecoilSoft(bool inOrOut)
{
	if (!OwnerCharacter.IsValid()) return;
	const UWorld* World = OwnerCharacter->GetWorld();
	if (!World) return;

	bRecoilSoft = inOrOut;
	if (!bRecoilSoft)
	{
		CurFireRecoilTarget = FVector2D::ZeroVector;
		CameraRecoilSpringCurrent = FVector2D::ZeroVector;
		CameraRecoilSpringState = FVectorSpringState();
	}

	if (bRecoilSoft)
	{
		if (SpringCoolHandler.IsValid()) { World->GetTimerManager().ClearTimer(SpringCoolHandler); }
	}
}

FVector2D UNeonShootWeaponBallisticLogic::GetFireRecoilGap(float DeltaTime)
{
	FVector2D gap;
	const UNeonShootWeaponDataAsset* ShootWeaponData = GetWeaponData();
	if (!ShootWeaponData)
	{
		return gap;
	}

	float RecoilSpeed = GetIsAiming() ? ShootWeaponData->RecoilResponseSpeed : ShootWeaponData -> RecoilResponseSpeed_Rlx;

	if (IsNearBallisticPrecision(CurFireRecoilTarget.X))
	{
		gap.X = CurFireRecoilTarget.X;
	}
	else
	{
		gap.X = FMath::FInterpTo(0.0f, CurFireRecoilTarget.X, DeltaTime, RecoilSpeed);
	}

	if (IsNearBallisticPrecision(CurFireRecoilTarget.Y))
	{
		gap.Y = CurFireRecoilTarget.Y;
	}
	else
	{
		gap.Y = FMath::FInterpTo(0.0f, CurFireRecoilTarget.Y, DeltaTime, RecoilSpeed);
	}
	return gap;
}

void UNeonShootWeaponBallisticLogic::CalculateFireSpring()
{
}

void UNeonShootWeaponBallisticLogic::AddFireSpringValue(float x, float y)
{
	const UNeonShootWeaponDataAsset* ShootWeaponData = GetWeaponData();
	if (ShootWeaponData && GetSpringType() != ESpringType::None)
	{
		CurFireSpringTarget.X += x;
		CurFireSpringTarget.Y += y;
	}
}

void UNeonShootWeaponBallisticLogic::OperateFireRecovery()
{
	const UNeonShootWeaponDataAsset* ShootWeaponData = GetWeaponData();
	UWorld* CurWorld = GetWorld();
	CHECK_RAW_POINTER_IS_VALID_OR_RETURN(ShootWeaponData);
	CHECK_RAW_POINTER_IS_VALID_OR_RETURN(CurWorld);
	float RecoilSystemCooldown = GetIsAiming() ? ShootWeaponData->RecoilSystemCooldown :
	ShootWeaponData->RecoilSystemCooldown_Rlx;
	if (FMath::IsNearlyZero(RecoilSystemCooldown))
	{
		ExecuteSpringCooldown();
	}
	else
	{
		CurWorld->GetTimerManager().SetTimer(SpringCoolHandler, this, &UNeonShootWeaponBallisticLogic::ExecuteSpringCooldown,
		                                     RecoilSystemCooldown, false);
	}
}

void UNeonShootWeaponBallisticLogic::OperateFireRecoveryHard()
{
	const UNeonShootWeaponDataAsset* ShootWeaponData = GetWeaponData();
	if (!ShootWeaponData || ShootWeaponData->RecoilType != ERecoilType::Hard)
	{
		return;
	}
	if (!OwnerCharacter.IsValid() || !UNeonBlueprintFunctionLibrary::GetPlayerIsStandaloneOrAutonomousProxy(OwnerCharacter.Get()))
	{
		return;
	}

	if (bSpringX || bSpringY)
	{
		FRotator newViewInput = FRotator::ZeroRotator;
		if (bSpringX)
		{
			newViewInput.Yaw = -CurFireSpringTarget.X;
		}
		if (bSpringY)
		{
			newViewInput.Pitch = -CurFireSpringTarget.Y;
		}

		OwnerCharacter->AddControllerInput(newViewInput, EViewControlReason::ShootWeaponFireSpring);
	}

	CurFireSpringTarget = FVector2D::ZeroVector;
}

void UNeonShootWeaponBallisticLogic::OperateWaitFireRecoverySoft(float DeltaTime)
{
	const UNeonShootWeaponDataAsset* ShootWeaponData = GetWeaponData();
	if (!ShootWeaponData || ShootWeaponData->bCameraRecoilRecoveryByStopFire)
	{
		return;
	}

	if (!bRecoilSoft)
	{
		bWaitRecovery = false;
		OperateFireRecovery();
	}
}

void UNeonShootWeaponBallisticLogic::OperateFireRecoverySoft(float DeltaTime)
{
	const UNeonShootWeaponDataAsset* ShootWeaponData = GetWeaponData();
	if (!ShootWeaponData || ShootWeaponData->RecoilType != ERecoilType::Soft)
	{
		return;
	}
	if (!OwnerCharacter.IsValid() || !UNeonBlueprintFunctionLibrary::GetPlayerIsStandaloneOrAutonomousProxy(OwnerCharacter.Get()))
	{
		return;
	}

	// 使用弹簧插值回弹分支
	if (ShootWeaponData->bUseVectorSpringForCameraRecoil)
	{
		const FVector TargetVec(0.0f, 0.0f, 0.0f);
		FVector CurrentVec(CurFireSpringTarget.X, CurFireSpringTarget.Y, 0.0f);

		const auto& SCfg = ShootWeaponData->CameraRecoverySpringConfig;

		FVector NewVec = UKismetMathLibrary::VectorSpringInterp(CurrentVec, TargetVec, CameraRecoverySpringState,
			SCfg.SpringStiffness, SCfg.SpringCriticalDamping, DeltaTime,
			SCfg.SpringMass, SCfg.TargetVelocityAmount, SCfg.bEnableSpringClamp,
			FVector(SCfg.SpringMinClamp.X, SCfg.SpringMinClamp.Y, 0.0f),
			FVector(SCfg.SpringMaxClamp.X, SCfg.SpringMaxClamp.Y, 0.0f),
			false);

		const FVector2D NewCurrent2D(NewVec.X, NewVec.Y);
		FVector2D DeltaApplied = NewCurrent2D - CurFireSpringTarget;

		if (!bSpringX) DeltaApplied.X = 0.0f;
		if (!bSpringY) DeltaApplied.Y = 0.0f;
		
		OwnerCharacter->AddControllerInput(FRotator(DeltaApplied.Y, DeltaApplied.X, 0.f), EViewControlReason::ShootWeaponFireSpring);
		
		CurFireSpringTarget = NewCurrent2D;
		
		const float VelSqr = CameraRecoilSpringState.Velocity.SizeSquared();
		const float VelTolSqr = SCfg.RecoilStopVelocityTolerance * SCfg.RecoilStopVelocityTolerance;
		
		if (VelSqr <= VelTolSqr && FMath::Abs(CurFireSpringTarget.Y) <= SCfg. RecoilStopDistanceTolerance)
		{
			SetFireRecoverySoft(false, true);
		}

		if (CvarShootWeaponBallisticLogicLog.GetValueOnGameThread() > 0)
		{
			NEON_UE_LOG(OwnerCharacter.Get(),LogNeonWeapon, Log, TEXT("BallisticTickOperation CurFireSpringTarget.Y:[%f] VelSqr:[%f]"),
				   CurFireSpringTarget.Y,VelSqr);
		}

		return;
	}

	// 原有基于插值的逻辑（保持不变）
	FVector2D gap = GetFireSpringGap(DeltaTime);

	if (bSpringX || bSpringY)
	{
		FRotator newViewInput = FRotator::ZeroRotator;
		if (bSpringX)
		{
			newViewInput.Yaw = -gap.X;
		}
		if (bSpringY)
		{
			newViewInput.Pitch = -gap.Y;
		}

		OwnerCharacter->AddControllerInput(newViewInput, EViewControlReason::ShootWeaponFireSpring);
	}

	AddFireSpringValue(-gap.X, -gap.Y);

	if (FMath::IsNearlyZero(CurFireSpringTarget.X) && FMath::IsNearlyZero(CurFireSpringTarget.Y))
	{
		SetFireRecoverySoft(false, true);
		CurFireSpringTarget = FVector2D::ZeroVector;
	}
}

void UNeonShootWeaponBallisticLogic::SetFireRecoverySoft(bool inOrOut, bool bSpringEnd)
{
	const UNeonShootWeaponDataAsset* ShootWeaponData = GetWeaponData();
	CHECK_RAW_POINTER_IS_VALID_OR_RETURN(ShootWeaponData);

	bSpringSoft = inOrOut;
	if (bSpringSoft == false)
	{
		CurSpringHeat = FVector2D::ZeroVector;
		bSpringX = true;
		bSpringY = true;
		CameraRecoverySpringState = FVectorSpringState();

		if (bSpringEnd)
		{
			// 回弹结束 当然都清空
			CurFireSpringTarget = FVector2D::ZeroVector;
			CurPressGunTarget = FVector::ZeroVector;
		}
		else
		{
			const float diff = CurFireSpringTarget.Y + CurPressGunTarget.Y;
			if (diff > 0.0f)
			{
				// 开火时 压枪比回弹大 清零即可
				CurFireSpringTarget = FVector2D::ZeroVector;
				CurPressGunTarget = FVector::ZeroVector;
			}
			else
			{
				//CurFireSpringTarget.Y = FMath::Max(CurFireSpringTarget.Y, gap); // 开始回弹时处理了
			}
		}
	}
	else
	{
		//CalculateFireSpringHeat();	// 软弹簧要开始回弹了 计算回弹速度等...
		const float FireRecoveryFactor = 1.0f; // CurWeapon->GetFireRecoveryFactor(); // 开火回弹系数，暂无配件使用
		const float heatValueX = FMath::Max(FMath::Abs(CurFireSpringTarget.X), FMath::Abs(CurFireRecoilTarget.X));
		const float heatValueY = FMath::Max(FMath::Abs(CurFireSpringTarget.Y), FMath::Abs(CurFireRecoilTarget.Y));
		FVector2D RecoilPressureFactor = GetIsAiming() ? ShootWeaponData->RecoilPressureFactor : ShootWeaponData->RecoilPressureFactor_Rlx;
		FVector2D RecoilPressureLimitX = GetIsAiming() ? ShootWeaponData->RecoilPressureLimitX : ShootWeaponData->RecoilPressureLimitX_Rlx;
		FVector2D RecoilPressureLimitY = GetIsAiming() ? ShootWeaponData->RecoilPressureLimitY : ShootWeaponData->RecoilPressureLimitY_Rlx;
		CurSpringHeat.X = FMath::Abs(heatValueX) * RecoilPressureFactor.X * FireRecoveryFactor;
		CurSpringHeat.X = FMath::ClampAngle(CurSpringHeat.X, RecoilPressureLimitX.X,
		                                    RecoilPressureLimitX.Y);
		CurSpringHeat.Y = FMath::Abs(heatValueY) * RecoilPressureFactor.Y * FireRecoveryFactor;
		CurSpringHeat.Y = FMath::ClampAngle(CurSpringHeat.Y, RecoilPressureLimitY.X,
		                                    RecoilPressureLimitY.Y);

		const float diff = CurFireSpringTarget.Y + CurPressGunTarget.Y;
		const bool bPressGunBig = diff > 0.f; // 压枪厉害 (比较压枪和上弹)
		bSpringX = bPressGunBig ? false : true;
		bSpringY = bPressGunBig ? false : true;
		if (!bPressGunBig)
		{
			CurFireSpringTarget.Y = FMath::Max(CurFireSpringTarget.Y, diff); // 开始回弹时 压枪比回弹小 回弹保留差值
		}

		if (CvarShootWeaponBallisticLogicLog.GetValueOnGameThread() > 0)
		{
			NEON_UE_LOG(OwnerCharacter.Get(),LogNeonWeapon, Log, TEXT("CurFireSpringTarget[%f] CurPressGunTarget[%f] Diff[%f] bPressGunBig[%s]")
				,CurFireSpringTarget.Y,CurPressGunTarget.Y,diff,bPressGunBig ? TEXT("true") : TEXT("false"));
		}
	}
}

void UNeonShootWeaponBallisticLogic::OperateFireRecoveryImmediately(float DeltaTime)
{
	const UNeonShootWeaponDataAsset* ShootWeaponData = GetWeaponData();
	if (!ShootWeaponData || GetSpringType() != ESpringType::Immediately)
	{
		return;
	}

	if (!OwnerCharacter.IsValid())
	{
		return;
	}

	if (!FMath::IsNearlyZero(CurFireSpringTarget.X) || !FMath::IsNearlyZero(CurFireSpringTarget.Y))
	{
		CalculateFireSpringHeat();
		FVector2D gap = GetFireSpringGap(DeltaTime);


		if (bSpringX || bSpringY)
		{
			FRotator newViewInput = FRotator::ZeroRotator;
			if (bSpringX)
			{
				newViewInput.Yaw = -gap.X;
			}
			if (bSpringY)
			{
				newViewInput.Pitch = -gap.Y;
			}

			OwnerCharacter->AddControllerInput(newViewInput, EViewControlReason::ShootWeaponFireSpring);
		}

		AddFireSpringValue(-gap.X, -gap.Y);
	}
}

void UNeonShootWeaponBallisticLogic::CalculateFireSpringHeat()
{
	const UNeonShootWeaponDataAsset* ShootWeaponData = GetWeaponData();
	CHECK_RAW_POINTER_IS_VALID_OR_RETURN(ShootWeaponData);

	FVector2D RecoilPressureLimitY = GetIsAiming() ? ShootWeaponData->RecoilPressureLimitY : ShootWeaponData->RecoilPressureLimitY_Rlx;
	FVector2D RecoilPressureLimitX = GetIsAiming() ? ShootWeaponData->RecoilPressureLimitX : ShootWeaponData->RecoilPressureLimitX_Rlx;
	FVector2D RecoilPressureFactor = GetIsAiming() ? ShootWeaponData->RecoilPressureFactor : ShootWeaponData->RecoilPressureFactor_Rlx;
	const float FireRecoveryFactor = 1.0f; // CurWeapon->GetFireRecoveryFactor(); // 开火回弹系数，暂无配件使用
	const float heatValueX = FMath::Max(FMath::Abs(CurFireSpringTarget.X), FMath::Abs(CurFireRecoilTarget.X));
	const float heatValueY = FMath::Max(FMath::Abs(CurFireSpringTarget.Y), FMath::Abs(CurFireRecoilTarget.Y));
	CurSpringHeat.X = FMath::Abs(heatValueX) * RecoilPressureFactor.X * FireRecoveryFactor;
	CurSpringHeat.X = FMath::ClampAngle(CurSpringHeat.X, RecoilPressureLimitX.X,
	                                    RecoilPressureLimitX.Y);
	CurSpringHeat.Y = FMath::Abs(heatValueY) * RecoilPressureFactor.Y * FireRecoveryFactor;
	CurSpringHeat.Y = FMath::ClampAngle(CurSpringHeat.Y, RecoilPressureLimitY.X,
	                                    RecoilPressureLimitY.Y);
}

FVector2D UNeonShootWeaponBallisticLogic::GetFireSpringGap(float DeltaTime)
{
	FVector2D gap;
	if (IsNearBallisticPrecision(CurFireSpringTarget.X))
	{
		gap.X = CurFireSpringTarget.X;
	}
	else
	{
		gap.X = FMath::FInterpTo(0.0f, CurFireSpringTarget.X, DeltaTime, CurSpringHeat.X);
	}

	if (IsNearBallisticPrecision(CurFireSpringTarget.Y))
	{
		gap.Y = CurFireSpringTarget.Y;
	}
	else
	{
		gap.Y = FMath::FInterpTo(0.0f, CurFireSpringTarget.Y, DeltaTime, CurSpringHeat.Y);
	}
	return gap;
}
