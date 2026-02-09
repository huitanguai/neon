// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonShootWeaponRealGunBallisticLogic.h"

#include "DrawDebugHelpers.h"
#include "TimerManager.h"
#include "Character/LyraCharacter.h"
#include "Components/SkeletalMeshComponent.h"
#include "Tools/NeonBlueprintFunctionLibrary.h"
#include "Tools/NeonLogSetting.h"

UNeonShootWeaponRealGunBallisticLogic::UNeonShootWeaponRealGunBallisticLogic()
	: bRecoilSoft(false)
	, bSpringSoft(false)
{
}

void UNeonShootWeaponRealGunBallisticLogic::Init(ULyraWeaponInstance* WeaponInstance)
{
	Super::Init(WeaponInstance);

	if (ALyraCharacter* OwningChar = OwnerCharacter.Get())
	{
		if (USkeletalMeshComponent* CharacterMesh = OwningChar->GetMesh())
		{
			CharacterAnimInstance = Cast<UNeonAnimInstance>(CharacterMesh->GetAnimInstance());
		}

		if (!CharacterAnimInstance.Get())
		{
			NEON_UE_LOG(OwnerCharacter.Get(),LogNeonWeapon, Error, TEXT("UNeonShootWeaponRealGunBallisticLogic: CharacterAnimInstance is null!"));
		}
	}

	// 缓存曲线长度
	const UNeonShootWeaponDataAsset* WeaponData = GetWeaponData();
	if (WeaponData && WeaponData->RealGunRecoilConfig.RecoilAnimCurve)
	{
		CurveLength = UNeonBlueprintFunctionLibrary::GetCurveVectorLength(WeaponData->RealGunRecoilConfig.RecoilAnimCurve,1);
		// 读取单发配置
		bSingleShotMode = WeaponData->RealGunRecoilConfig.bSingleShotMode;
	}
}

void UNeonShootWeaponRealGunBallisticLogic::UnInit(ULyraWeaponInstance* WeaponInstance)
{
	if (const UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(RecoveryCooldownHandler);
		World->GetTimerManager().ClearTimer(ResetTimePositionHandler);
	}

	bRecoilSoft = false;
	bSpringSoft = false;

	CurFireRecoilTarget = FVector2D::ZeroVector;
	CurCurrentRecoil = FVector2D::ZeroVector;

	// 重置枪械骨骼旋转
	if (CharacterAnimInstance.IsValid())
	{
		ApplyRecoil(FVector2D::ZeroVector);

		//CharacterAnimInstance->SetGunBallisticRotation(FRotator::ZeroRotator);
	}

	Super::UnInit(WeaponInstance);
}

void UNeonShootWeaponRealGunBallisticLogic::OnWeaponShoot(UNeonShootWeaponInstance* WeaponInstance)
{
	if (!CheckShouldRun())
	{
		return;
	}
	Super::OnWeaponShoot(WeaponInstance);
	OnWeaponShootInner(WeaponInstance);
}

void UNeonShootWeaponRealGunBallisticLogic::OnWeaponStartFire(UNeonShootWeaponInstance* WeaponInstance)
{
	if (!CheckShouldRun())
	{
		return;
	}
	Super::OnWeaponStartFire(WeaponInstance);
	OnWeaponStartFireInner(WeaponInstance);
}

void UNeonShootWeaponRealGunBallisticLogic::OnWeaponStopFire(UNeonShootWeaponInstance* WeaponInstance)
{
	if (!CheckShouldRun())
	{
		return;
	}
	Super::OnWeaponStopFire(WeaponInstance);
	OnWeaponStopFireInner(WeaponInstance);
}

void UNeonShootWeaponRealGunBallisticLogic::Tick(float DeltaTime)
{
	QUICK_SCOPE_CYCLE_COUNTER(STAT_RealGunBallisticTick);

	if (!CheckShouldRun())
	{
		return;
	}

	if (bRecoilSoft)
	{
		OperateFireRecoilSoft(DeltaTime);
	}

	if (bSpringSoft)
	{
		OperateFireRecoverySoft(DeltaTime);
	}

	TickRecoilAnimCurve(DeltaTime);
}

void UNeonShootWeaponRealGunBallisticLogic::ResetStateAndStartSpringRecovery_Implementation(
	UNeonShootWeaponInstance* WeaponInstance)
{
	bIsFiring = false;
	
	const UNeonShootWeaponDataAsset* ShootWeaponData = GetWeaponData();
	if (!ShootWeaponData)
	{
		return;
	}
	

	if (ShootWeaponData->RealGunRecoilConfig.RecoilAnimCurve && CurveLength > 0.f)
	{
		//叠加到当前后坐力
		CurCurrentRecoil.X += CurRecoilAnimCurveValue.X;
		CurCurrentRecoil.Y += CurRecoilAnimCurveValue.Y;

		//停止播放
		CurveRecoilPlayRate = 0.f;
	}

	// 重置弹簧状态，确保弹簧起点和速度正确
	RecoilSpringState = FVectorSpringState();
	
	if (const UWorld* World = GetWorld())
	{
		if (FMath::IsNearlyZero(ShootWeaponData->RealGunRecoilConfig.RecoveryCooldown))
		{
			SetFireRecoverySoft(true);
		}
		else
		{
			World->GetTimerManager().SetTimer(RecoveryCooldownHandler, this, &UNeonShootWeaponRealGunBallisticLogic::ExecuteSpringCooldown,
												 ShootWeaponData->RealGunRecoilConfig.RecoveryCooldown, false);
		}
	}
}

void UNeonShootWeaponRealGunBallisticLogic::SyncTimePositionWithCurrentRecoil_Implementation()
{
	const UNeonShootWeaponDataAsset* WeaponData = GetWeaponData();
	if (!WeaponData || !WeaponData->RealGunRecoilConfig.RecoilAnimCurve || CurveLength <= 0.f)
	{
		CurveRecoilTimePosition = 0.f;
		return;
	}

	const UCurveVector* Curve = WeaponData->RealGunRecoilConfig.RecoilAnimCurve;
	const FRealGunRecoilConfig& RecoilConfig = WeaponData->RealGunRecoilConfig;

	const float TargetRoll = CurCurrentRecoil.Y;
	const int32 SampleCount   = FMath::Max(1, RecoilConfig.InterruptSpringToTimeSampleCount);

	// ---------- 第一步：粗略扫描，找到 Y 轴最高点时间 PeakTime ----------
	const int32 RoughSampleCount = FMath::Clamp(SampleCount, 8, 64); // 粗略采样点数，可按需调整
	float PeakTime  = 0.f;
	float PeakValue = -FLT_MAX;

	for (int32 i = 0; i <= RoughSampleCount; ++i)
	{
		const float Alpha      = (float)i / (float)RoughSampleCount;
		const float SampleTime = CurveLength * Alpha;
		const float Y          = Curve->GetVectorValue(SampleTime).Y;

		if (Y > PeakValue)
		{
			PeakValue = Y;
			PeakTime  = SampleTime;
		}
	}

	// 若曲线 Y 整体 <= 0，则 PeakTime 其实无所谓，直接退回原逻辑全程采样也可
	// 这里简单限制：只在 [0, PeakTime] 采样，但 PeakTime 至少要 > 0
	if (PeakTime <= 0.f)
	{
		PeakTime = CurveLength; // 曲线不升高，退回全程
	}

	// ---------- 第二步：只在 [0, PeakTime] 里精细采样 ----------
	float BestTime = 0.f;
	float MinDiff  = FLT_MAX;

	for (int32 i = 0; i <= SampleCount; ++i)
	{
		const float Alpha      = (float)i / (float)SampleCount;
		const float SampleTime = PeakTime * Alpha;
		const float Y          = Curve->GetVectorValue(SampleTime).Y;

		const float Diff = FMath::Abs(Y - TargetRoll);
		if (Diff < MinDiff)
		{
			MinDiff  = Diff;
			BestTime = SampleTime;
		}
	}

	// 同步时间轴位置
	CurveRecoilTimePosition = BestTime;

	// 清空当前弹簧状态，让曲线接管
	CurCurrentRecoil   = FVector2D::ZeroVector;
	RecoilSpringState  = FVectorSpringState();
}

bool UNeonShootWeaponRealGunBallisticLogic::CheckShouldRun()
{
	if (const UNeonShootWeaponDataAsset* ShootWeaponData = GetWeaponData())
	{
		if (!ShootWeaponData -> bUseRealGunRecoil)
		{
			return false;
		}
	}
	return true;
}

FVector2D UNeonShootWeaponRealGunBallisticLogic::CalculateSingleRecoilIncrement()
{
	const UNeonShootWeaponDataAsset* ShootWeaponData = GetWeaponData();
	if (!ShootWeaponData)
	{
		return FVector2D::ZeroVector;
	}

	const FRealGunRecoilConfig& RecoilConfig = ShootWeaponData->RealGunRecoilConfig;

	// 直接生成随机后坐力增量，移除姿势/瞄准缩放
	float RandomRoll = FMath::FRandRange(RecoilConfig.MinRecoilRoll, RecoilConfig.MaxRecoilRoll);
	float RandomYaw = FMath::FRandRange(RecoilConfig.MinRecoilYaw, RecoilConfig.MaxRecoilYaw);

	return FVector2D(RandomYaw, RandomRoll);
}

void UNeonShootWeaponRealGunBallisticLogic::OperateFireRecoilSoft(float DeltaTime)
{
	const UNeonShootWeaponDataAsset* ShootWeaponData = GetWeaponData();
	if (!ShootWeaponData)
	{
		return;
	}

	//非叠加状态 停火就不能走下面的逻辑了 因为停火会有合并回弹值的操作 导致这里设置一次不期望的值 
	if (!ShootWeaponData -> RealGunRecoilConfig.bIsAdditive)
	{
		if (!bIsFiring)
		{
			SetFireRecoilSoft(false);
			return;
		}
	}
	
	FVector2D RecoilGap = GetRecoilGap(DeltaTime);

	if (ShootWeaponData -> RealGunRecoilConfig.bIsAdditive)
	{
		CurFireRecoilTarget -= RecoilGap;
	
		float MaxRecoilSumY = ShootWeaponData -> RealGunRecoilConfig.MaxTotalRoll;
		float MaxRecoilSumX = ShootWeaponData -> RealGunRecoilConfig.MaxTotalYaw;
		if (FMath::Abs(CurCurrentRecoil.Y) > MaxRecoilSumY)
		{
			RecoilGap.Y = 0.f;
		}
		if (FMath::Abs(CurCurrentRecoil.X) > MaxRecoilSumX)
		{
			RecoilGap.X = -RecoilGap.X;
		}
	
		CurCurrentRecoil += RecoilGap;
	}
	else
	{
		CurCurrentRecoil = RecoilGap;
	}
	
	
	// 直接驱动枪械骨骼旋转：Yaw控制左右偏移，Roll控制上下后坐力
	if (CharacterAnimInstance.IsValid())
	{
		ApplyRecoil(CurCurrentRecoil);

		//CharacterAnimInstance->SetGunBallisticRotation(FRotator(0.0f, CurCurrentRecoil.X, -CurCurrentRecoil.Y));
	}

	// 后坐力插值完成后关闭软后坐力
	if (ShootWeaponData -> RealGunRecoilConfig.bIsAdditive)
	{
		if (FMath::IsNearlyZero(CurFireRecoilTarget.X) && FMath::IsNearlyZero(CurFireRecoilTarget.Y))
		{
			SetFireRecoilSoft(false);
		}
	}
}

void UNeonShootWeaponRealGunBallisticLogic::OperateFireRecoverySoft(float DeltaTime)
{
	const UNeonShootWeaponDataAsset* ShootWeaponData = GetWeaponData();
	if (!ShootWeaponData)
	{
		return;
	}

	GetRecoveryGap(DeltaTime);
	
	// 更新骨骼旋转
	if (CharacterAnimInstance.IsValid())
	{
		ApplyRecoil(CurCurrentRecoil);
		//CharacterAnimInstance->SetGunBallisticRotation(FRotator(0.0f, CurCurrentRecoil.X, -CurCurrentRecoil.Y));
	}

	// 回弹完成后关闭软回弹
	if (FMath::IsNearlyZero(CurCurrentRecoil.X) && FMath::IsNearlyZero(CurCurrentRecoil.Y))
	{
		SetFireRecoverySoft(false);
	}
}

void UNeonShootWeaponRealGunBallisticLogic::SetFireRecoilSoft(bool bEnable)
{
	bRecoilSoft = bEnable;
	if (!bRecoilSoft)
	{
		CurFireRecoilTarget = FVector2D::ZeroVector;
	}
}

void UNeonShootWeaponRealGunBallisticLogic::SetFireRecoverySoft(bool bEnable)
{
	bSpringSoft = bEnable;

	const UNeonShootWeaponDataAsset* ShootWeaponData = GetWeaponData();
	if (!ShootWeaponData)
	{
		return;
	}
	
	if (bEnable)
	{
		if (const UWorld* World = GetWorld())
		{
			World->GetTimerManager().SetTimer(ResetTimePositionHandler, this, &UNeonShootWeaponRealGunBallisticLogic::ExecuteResetTimePosition,
													 ShootWeaponData->RealGunRecoilConfig.ResetTimePositionTime, false);
		}
	}
}

FVector2D UNeonShootWeaponRealGunBallisticLogic::GetRecoilGap(float DeltaTime)
{
	const UNeonShootWeaponDataAsset* ShootWeaponData = GetWeaponData();
	if (!ShootWeaponData)
	{
		return FVector2D::ZeroVector;
	}

	const FRealGunRecoilConfig& RecoilConfig = ShootWeaponData->RealGunRecoilConfig;
	FVector2D Gap;

	if (RecoilConfig.bIsAdditive)
	{
		Gap.X = FMath::IsNearlyZero(CurFireRecoilTarget.X) ? CurFireRecoilTarget.X : FMath::FInterpTo(0.0f, CurFireRecoilTarget.X, DeltaTime, RecoilConfig.RecoilResponseSpeed);
		Gap.Y = FMath::IsNearlyZero(CurFireRecoilTarget.Y) ? CurFireRecoilTarget.Y : FMath::FInterpTo(0.0f, CurFireRecoilTarget.Y, DeltaTime, RecoilConfig.RecoilResponseSpeed);
	}
	else
	{
		Gap.X = FMath::IsNearlyZero(CurFireRecoilTarget.X - CurCurrentRecoil.X) ? CurFireRecoilTarget.X : FMath::FInterpTo(CurCurrentRecoil.X, CurFireRecoilTarget.X, DeltaTime, RecoilConfig.RecoilResponseSpeed);
		Gap.Y = FMath::IsNearlyZero(CurFireRecoilTarget.Y - CurCurrentRecoil.Y) ? CurFireRecoilTarget.Y : FMath::FInterpTo(CurCurrentRecoil.Y, CurFireRecoilTarget.Y, DeltaTime, RecoilConfig.RecoilResponseSpeed);
	}
	
	return Gap;
}

FVector2D UNeonShootWeaponRealGunBallisticLogic::GetRecoveryGap(float DeltaTime)
{
	const UNeonShootWeaponDataAsset* ShootWeaponData = GetWeaponData();
	if (!ShootWeaponData)
	{
		return FVector2D::ZeroVector;
	}

	const FRealGunRecoilConfig& RecoilConfig = ShootWeaponData->RealGunRecoilConfig;


	FVector CurrentVec(CurCurrentRecoil.X, CurCurrentRecoil.Y, 0.f);
	FVector TargetVec(0.f, 0.f, 0.f);

	// 使用弹簧插值
	CurrentVec = UKismetMathLibrary::VectorSpringInterp(CurrentVec, TargetVec, RecoilSpringState,
		RecoilConfig.SpringStiffness, RecoilConfig.SpringCriticalDamping, DeltaTime,
		RecoilConfig.SpringMass, RecoilConfig.TargetVelocityAmount, RecoilConfig.bEnableSpringClamp,
		FVector(RecoilConfig.SpringMinClamp.X, RecoilConfig.SpringMinClamp.Y, 0.f),
		FVector(RecoilConfig.SpringMaxClamp.X, RecoilConfig.SpringMaxClamp.Y, 0.f),
		false);

	// 目前gap其实没啥用 暂时保留下 后续不用就删改了
	FVector Delta = FVector(CurCurrentRecoil.X, CurCurrentRecoil.Y, 0.f) - CurrentVec;

	// 更新当前后坐力到插值后的位置
	CurCurrentRecoil.X = CurrentVec.X;
	CurCurrentRecoil.Y = CurrentVec.Y;
	CurRecoilAnimCurveValue = CurrentVec;

	// 目前gap其实没啥用 暂时保留下 后续不用就删改了
	return FVector2D(Delta.X, Delta.Y);
}

void UNeonShootWeaponRealGunBallisticLogic::ExecuteSpringCooldown()
{
	SetFireRecoverySoft(true);
}

void UNeonShootWeaponRealGunBallisticLogic::ExecuteResetTimePosition()
{
	CurveRecoilTimePosition = 0;
}

void UNeonShootWeaponRealGunBallisticLogic::TickRecoilAnimCurve(float DeltaTime)
{
	const UNeonShootWeaponDataAsset* WeaponData = GetWeaponData();
	if (!WeaponData || !WeaponData->RealGunRecoilConfig.RecoilAnimCurve || CurveLength <= 0.f)
	{
		return;
	}

	if (!bIsFiring)
	{
		return;
	}
	
	// 更新时间轴位置
	CurveRecoilTimePosition += DeltaTime * CurveRecoilPlayRate;
	 
	if (!bSingleShotMode)
	{
		if (CurveRecoilTimePosition >= CurveLength)
		{
			CurveRecoilTimePosition = CurveLength;
			if (bIsFiring)
			{
				CurveRecoilPlayRate = 0.f;
			}
		}
	}
	else
	{
		if (CurveRecoilTimePosition > CurveLength)
		{
			CurveRecoilTimePosition = CurveLength;
		}
	}

	const FRealGunRecoilConfig& RecoilConfig = WeaponData->RealGunRecoilConfig;
	
	// 曲线采样
	FVector TargetValue = WeaponData->RealGunRecoilConfig.RecoilAnimCurve->GetVectorValue(CurveRecoilTimePosition);
	
	//弹簧插值
	CurRecoilAnimCurveValue = UKismetMathLibrary::VectorSpringInterp(CurRecoilAnimCurveValue, TargetValue, RecoilSpringState,
		RecoilConfig.SpringStiffness, RecoilConfig.SpringCriticalDamping, DeltaTime,
		RecoilConfig.SpringMass, RecoilConfig.TargetVelocityAmount, RecoilConfig.bEnableSpringClamp,
		FVector(RecoilConfig.SpringMinClamp.X, RecoilConfig.SpringMinClamp.Y, 0.f),
		FVector(RecoilConfig.SpringMaxClamp.X, RecoilConfig.SpringMaxClamp.Y, 0.f),
		false);

	if (bSingleShotMode)
	{
		const bool bVelDone = RecoilSpringState.Velocity.SizeSquared()
		< WeaponData -> RealGunRecoilConfig.SingleShotModeStopVelocityTolerance
		* WeaponData -> RealGunRecoilConfig.SingleShotModeStopVelocityTolerance;
		
		if (bVelDone && CurveRecoilTimePosition >= CurveLength)
		{
			ResetStateAndStartSpringRecovery(OwnerWeaponInstance.Get());
			return;
		}
	}

	FVector2D CombinedRecoil(CurRecoilAnimCurveValue.X + CurCurrentRecoil.X, 
						CurRecoilAnimCurveValue.Y + CurCurrentRecoil.Y);

	// 应用合成后旋转
	if (CharacterAnimInstance.IsValid())
	{
		ApplyRecoil(CombinedRecoil);
		if (CvarShootWeaponBallisticLogicLog.GetValueOnGameThread() > 0)
		{
			NEON_UE_LOG(OwnerCharacter.Get(),LogNeonWeapon, Log, TEXT("TickRecoilAnimCurve CurveRecoilTimePosition: %f CurRecoilAnimCurveValue: %s TargetValue: %s CurCurrentRecoil: %s ApplyRecoil: %s"),
				CurveRecoilTimePosition, *CurRecoilAnimCurveValue.ToString(),*TargetValue.ToString(), *CurCurrentRecoil.ToString(), *CombinedRecoil.ToString());
		}
	}
}

void UNeonShootWeaponRealGunBallisticLogic::ApplyRecoil(const FVector2D& Recoil)
{
	const UNeonShootWeaponDataAsset* ShootWeaponData = GetWeaponData();
	if (!ShootWeaponData || !UNeonBlueprintFunctionLibrary::GetPlayerIsStandaloneOrAutonomousProxy(OwnerCharacter.Get()))
	{
		return;
	}

	const FRealGunRecoilConfig& RecoilConfig = ShootWeaponData->RealGunRecoilConfig;

	FVector TargetVector = FVector::ZeroVector;
	FRotator TargetRotator = FRotator::ZeroRotator;
	//先不进行debug绘制，ik_hand_gun的位置在很多位置被修改过，绘制信息不准确
// #if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
//
// 	if (CvarShootWeaponDrawVirtualIKPointDebug.GetValueOnGameThread() > 0)
// 	{
// 		if (USkeletalMeshComponent* SMC = OwnerCharacter->GetMesh())
// 		{
// 			FVector IKBoneLocation = SMC->GetBoneLocation("ik_hand_gun", EBoneSpaces::ComponentSpace);
// 			//IKBoneLocation -=  RecoilConfig.RotationOffset;
// 			IKBoneLocation =  SMC->GetComponentTransform().TransformPosition(IKBoneLocation + RecoilConfig.RotationOffset);
// 			DrawDebugSphere(GetWorld(), IKBoneLocation, 10.f, 8, FColor::Red, false,
// 							1.0, 2.0f);
// 		}
// 		
// 	}
// #endif
	UNeonBlueprintFunctionLibrary::CalculateTransformAtTargetRotation(RecoilConfig.RotationOffset, FVector::ZeroVector,
	                                                                  FRotator::ZeroRotator,
	                                                                  FRotator(0.0f, Recoil.X,
	                                                                           -Recoil.Y),TargetVector,TargetRotator);
	if (CharacterAnimInstance.IsValid())
	{
		CharacterAnimInstance->SetGunBallisticRotation(TargetRotator);
		CharacterAnimInstance->SetGunBallisticTranslation(TargetVector);
	}
}

void UNeonShootWeaponRealGunBallisticLogic::OnWeaponShootInner_Implementation(UNeonShootWeaponInstance* WeaponInstance)
{
	const UNeonShootWeaponDataAsset* ShootWeaponData = GetWeaponData();
	if (!ShootWeaponData || !UNeonBlueprintFunctionLibrary::GetPlayerIsStandaloneOrAutonomousProxy(OwnerCharacter.Get()))
	{
		return;
	}

	const FRealGunRecoilConfig& RecoilConfig = ShootWeaponData->RealGunRecoilConfig;

	// 计算单次后坐力增量并叠加到目标值
	FVector2D NewRecoil = CalculateSingleRecoilIncrement();
	if (RecoilConfig.bIsAdditive)
	{
		CurFireRecoilTarget.X += NewRecoil.X;
		CurFireRecoilTarget.Y += NewRecoil.Y;
	}
	else
	{
		CurFireRecoilTarget = NewRecoil;
	}
	
	// 启动软后坐力
	SetFireRecoilSoft(true);
	
	// 如果正在回弹则中断回弹
	if (bSpringSoft)
	{
		SetFireRecoverySoft(false);
		if (const UWorld* World = GetWorld())
		{
			World->GetTimerManager().ClearTimer(RecoveryCooldownHandler);
			World->GetTimerManager().ClearTimer(ResetTimePositionHandler);
		}
	}
}

void UNeonShootWeaponRealGunBallisticLogic::OnWeaponStartFireInner_Implementation(UNeonShootWeaponInstance* WeaponInstance)
{
	const UNeonShootWeaponDataAsset* ShootWeaponData = GetWeaponData();
	if (!ShootWeaponData)
	{
		return;
	}
	
	bIsFiring = true;
	// 单发模式重置时间轴
	if (bSingleShotMode)
	{
		CurveRecoilTimePosition = 0.f;
	}
	CurveRecoilPlayRate = FMath::Abs(ShootWeaponData -> RealGunRecoilConfig.RecoilAnimCurvePlayRate);

	if (!ShootWeaponData -> RealGunRecoilConfig.bIsAdditive)
	{
		CurCurrentRecoil = FVector2D::ZeroVector;
		RecoilSpringState  = FVectorSpringState();
	}
	
	SetFireRecoverySoft(false);
	if (const UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(RecoveryCooldownHandler);
		World->GetTimerManager().ClearTimer(ResetTimePositionHandler);
	}
}

void UNeonShootWeaponRealGunBallisticLogic::OnWeaponStopFireInner_Implementation(UNeonShootWeaponInstance* WeaponInstance)
{
	if (!bSingleShotMode)
	{
		ResetStateAndStartSpringRecovery(WeaponInstance);
	}
}