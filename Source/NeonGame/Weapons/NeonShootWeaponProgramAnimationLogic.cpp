// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonShootWeaponProgramAnimationLogic.h"

#include "DrawDebugHelpers.h"
#include "Animation/NeonAnimInstance.h"
#include "Components/SkeletalMeshComponent.h"
#include "Base/Components/NeonCharacterMovementComponentBase.h"
#include "Camera/CameraManager/NeonPlayerCameraManager.h"
#include "Character/LyraCharacter.h"
#include "Kismet/KismetMathLibrary.h"
#include "Player/LyraPlayerController.h"
#include "Tools/NeonBlueprintFunctionLibrary.h"
#include "Tools/NeonLogSetting.h"

void UNeonShootWeaponProgramAnimationLogic::Init(ULyraWeaponInstance* WeaponInstance)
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
			NEON_UE_LOG(OwnerCharacter.Get(),LogNeonWeapon, Error,
			       TEXT("UNeonShootWeaponProgramAnimationLogic: CharacterAnimInstance is null!"));
		}
	}
}

bool UNeonShootWeaponProgramAnimationLogic::GetCharacterIsDiving_Implementation()
{
	if (!OwnerCharacter.Get()) return false;
	return OwnerCharacter->GetNeonCharacterState().HasState(ENeonCharacterState::Dive);
}

void UNeonShootWeaponProgramAnimationLogic::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	CalculateWeaponRoll(DeltaTime);

	ApplyWeaponRoll();

	if (!OwnerCharacter.IsValid())
	{
		return;
	}

	ALyraPlayerController* OwnerPlayerController = OwnerCharacter->GetLyraPlayerController();
	if (!OwnerPlayerController)
	{
		return;
	}

	const UNeonShootWeaponDataAsset* WeaponData = GetWeaponData();


	if (!WeaponData || !WeaponData->BreathCurveConfig.BreathMoveCurve)
	{
		return;
	}

	TotalWeaponBreathOffset = FRotator::ZeroRotator;
	TotalCameraBreathOffset = FVector::ZeroVector;
	
	bool bIsAiming = GetCharacterIsAiming();
	bool bIsIdle = GetCharacterIsIdle();
	bool bIsDiving = GetCharacterIsDiving();

	ProcessBreathCurve(
		WeaponData->BreathCurveConfig,
		BreathTimePosition,
		CurrentWeaponBreathOffset,
		TargetWeaponBreathOffset,
		DeltaTime,
		bIsAiming && !bIsDiving,
		IdleGunBreathSpringState,
		IdleCameraBreathSpringState,
		IdleCameraCurrentAbs,
		IdleCameraLastAppliedAbs
	);

	ProcessBreathCurve(
		WeaponData->MoveAdditiveBreathCurveConfig,
		MoveBreathTimePosition,
		CurrentMoveBreathOffset,
		TargetMoveBreathOffset,
		DeltaTime,
		bIsAiming && !bIsIdle  && !bIsDiving,
		MoveGunBreathSpringState,
		MoveCameraBreathSpringState,
		MoveCameraCurrentAbs,
		MoveCameraLastAppliedAbs
	);

	if (!TotalWeaponBreathOffset.IsNearlyZero())
	{
		ApplyWeaponBreathOffset(TotalWeaponBreathOffset);
	}


	if (!TotalCameraBreathOffset.IsNearlyZero())
	{
		ApplyCameraBreathOffset(TotalCameraBreathOffset);
	}

	if (CvarShootWeaponAnimationDebugLog.GetValueOnGameThread() > 0)
	{
		NEON_UE_LOG(OwnerCharacter.Get(),LogNeonWeapon, Log,
		       TEXT(
			       "ProcessBreathCurve: IdleBreathTimePosition: %f, MoveBreathTimePosition: %f,TotalWeaponBreathOffset: %s, TotalCameraBreathOffset: %s"
		       )
		       , BreathTimePosition, MoveBreathTimePosition, *TotalWeaponBreathOffset.ToString(),
		       *TotalCameraBreathOffset.ToString());
	}
}

void UNeonShootWeaponProgramAnimationLogic::ProcessBreathCurve_Implementation(const FBreathCurveConfig& Config,
                                                                              float& TimePosition,
                                                                              FRotator& CurrentOffset,
                                                                              FRotator& TargetOffset,
                                                                              float DeltaTime,
                                                                              bool bShouldPlay,
                                                                              FVectorSpringState& GunSpringState,
                                                                              FVectorSpringState& CameraSpringState,
                                                                              FVector& CameraCurrentAbs,
                                                                              FVector& CameraLastAppliedAbs)
{
	// =================== 不播放：归零 ===================
	if (!bShouldPlay)
	{
		if (!Config.bResetWhenStop)
		{
			return;
		}

		// 枪归零：CurrentOffset 向 Zero Rotator 过度
		if (Config.bIsGunBreath)
		{
			const FRotator ZeroRot = FRotator::ZeroRotator;
			FRotator NewCurrent = CurrentOffset;

			if (Config.TransitionMode == EBreathTransitionMode::Spring)
			{
				// 枪用 Spring 插值：把 Rotator 当作 XYZ 向量处理
				FVector CurGunVec(CurrentOffset.Pitch, CurrentOffset.Yaw, CurrentOffset.Roll);
				const FVector ZeroTarget = FVector::ZeroVector;

				FVector NewGunVec = UKismetMathLibrary::VectorSpringInterp(
					CurGunVec,
					ZeroTarget,
					GunSpringState,
					Config.SpringStiffness,
					Config.SpringCriticalDamping,
					DeltaTime,
					Config.SpringMass,
					Config.SpringTargetVelocityAmount,
					Config.bEnableSpringClamp,
					Config.SpringMinClamp,
					Config.SpringMaxClamp,
					false
				);

				NewCurrent = FRotator(NewGunVec.X, NewGunVec.Y, NewGunVec.Z);
			}
			else
			{
				NewCurrent = ZeroRot;
			}

			CurrentOffset = NewCurrent;
			TargetOffset = NewCurrent;
			TotalWeaponBreathOffset += NewCurrent;
		}

		// 相机归零：绝对值→Zero，用 diff 输出
		if (Config.bIsCameraBreath)
		{
			const FVector ZeroTarget = FVector::ZeroVector;
			FVector NewAbs = CameraCurrentAbs;

			if (Config.TransitionMode == EBreathTransitionMode::Spring)
			{
				NewAbs = UKismetMathLibrary::VectorSpringInterp(
					CameraCurrentAbs,
					ZeroTarget,
					CameraSpringState,
					Config.SpringStiffness,
					Config.SpringCriticalDamping,
					DeltaTime,
					Config.SpringMass,
					Config.SpringTargetVelocityAmount,
					Config.bEnableSpringClamp,
					Config.SpringMinClamp,
					Config.SpringMaxClamp,
					false
				);
			}
			else
			{
				NewAbs = ZeroTarget;
			}

			const FVector Delta = NewAbs - CameraLastAppliedAbs;
			if (!Delta.IsNearlyZero())
			{
				TotalCameraBreathOffset += Delta;
			}

			CameraCurrentAbs = NewAbs;
			CameraLastAppliedAbs = NewAbs;
		}

		return;
	}

	// =================== 正常播放 ===================
	if (!Config.BreathMoveCurve)
	{
		return;
	}
	
	// 推进时间轴
	TimePosition += DeltaTime * Config.BreathMovePlayRate;

	// 循环
	const float CurveLength = UNeonBlueprintFunctionLibrary::GetCurveVectorLength(Config.BreathMoveCurve);
	if (CurveLength > 0.f && TimePosition > CurveLength)
	{
		TimePosition -= CurveLength;
	}

	const FVector CurValue = Config.BreathMoveCurve->GetVectorValue(TimePosition);
	const FVector TargetValue = CurValue * Config.BreathMoveAmplitude;

	// =================== 枪 ===================
	if (Config.bIsGunBreath)
	{
		TargetOffset = FRotator(
			TargetValue.Z,
			TargetValue.X,
			-TargetValue.Y
		);
		
		FRotator NewCurrent = TargetOffset;

		if (Config.TransitionMode == EBreathTransitionMode::Spring)
		{
			FVector CurGunVec(CurrentOffset.Pitch, CurrentOffset.Yaw, CurrentOffset.Roll);
			FVector TargetGunVec(TargetOffset.Pitch, TargetOffset.Yaw, TargetOffset.Roll);

			FVector NewGunVec = UKismetMathLibrary::VectorSpringInterp(
				CurGunVec,
				TargetGunVec,
				GunSpringState,
				Config.SpringStiffness,
				Config.SpringCriticalDamping,
				DeltaTime,
				Config.SpringMass,
				Config.SpringTargetVelocityAmount,
				Config.bEnableSpringClamp,
				Config.SpringMinClamp,
				Config.SpringMaxClamp,
				false
			);

			NewCurrent = FRotator(NewGunVec.X, NewGunVec.Y, NewGunVec.Z);
		}
		else
		{
			NewCurrent = TargetOffset;
		}

		CurrentOffset = NewCurrent;
		TotalWeaponBreathOffset += NewCurrent;
	}

	// =================== 相机：曲线绝对值 + 过渡 + 输出 diff ===================
	if (Config.bIsCameraBreath)
	{
		const FVector TargetAbs = CurValue * Config.BreathCameraAmplitude;
		FVector NewAbs = TargetAbs;

		if (Config.TransitionMode == EBreathTransitionMode::Spring)
		{
			NewAbs = UKismetMathLibrary::VectorSpringInterp(
				CameraCurrentAbs,
				TargetAbs,
				CameraSpringState,
				Config.SpringStiffness,
				Config.SpringCriticalDamping,
				DeltaTime,
				Config.SpringMass,
				Config.SpringTargetVelocityAmount,
				Config.bEnableSpringClamp,
				Config.SpringMinClamp,
				Config.SpringMaxClamp,
				false
			);
		}
		else
		{
			NewAbs = TargetAbs;
		}

		const FVector Delta = NewAbs - CameraLastAppliedAbs;
		if (!Delta.IsNearlyZero())
		{
			TotalCameraBreathOffset += Delta;
		}

		CameraCurrentAbs = NewAbs;
		CameraLastAppliedAbs = NewAbs;
	}
}

void UNeonShootWeaponProgramAnimationLogic::ApplyWeaponBreathOffset_Implementation(
	const FRotator& WeaponRotationOffset)
{
	UNeonShootWeaponDataAsset* ShootWeaponDataAsset = GetWeaponData();
	if (!ShootWeaponDataAsset) return;

	if (!CharacterAnimInstance.IsValid())
	{
		return;
	}
	const UNeonShootWeaponDataAsset* ShootWeaponData = GetWeaponData();
	if (!ShootWeaponData || !
		UNeonBlueprintFunctionLibrary::GetPlayerIsStandaloneOrAutonomousProxy(OwnerCharacter.Get()))
	{
		return;
	}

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
	// 		
	// 			IKBoneLocation = SMC->GetComponentTransform().TransformPosition(
	// 				IKBoneLocation + BreathCurveConfig.RotationOffset);
	// 			DrawDebugSphere(GetWorld(), IKBoneLocation, 10.f, 8, FColor::Green, false,
	// 			                1.0, 2.0f);
	// 		}
	// 	}
	// #endif

	UNeonBlueprintFunctionLibrary::CalculateTransformAtTargetRotation(ShootWeaponData->RotationOffset,
	                                                                  FVector::ZeroVector,
	                                                                  FRotator::ZeroRotator,
	                                                                  WeaponRotationOffset
	                                                                  , TargetVector, TargetRotator);

	CharacterAnimInstance->SetGunBreathTranslation(TargetVector);
	CharacterAnimInstance->SetGunBreathRotation(WeaponRotationOffset);
}

void UNeonShootWeaponProgramAnimationLogic::ApplyCameraBreathOffset_Implementation(const FVector& CameraOffset)
{
	UNeonShootWeaponDataAsset* ShootWeaponDataAsset = GetWeaponData();
	if (!ShootWeaponDataAsset) return;

	if (!OwnerCharacter.IsValid()) return;

	OwnerCharacter->AddControllerInput(FRotator(CameraOffset.Y, CameraOffset.X, 0.f),
	                                   EViewControlReason::ShootWeaponProgramBreath);
}

void UNeonShootWeaponProgramAnimationLogic::ApplyWeaponRoll_Implementation()
{
	UNeonShootWeaponDataAsset* ShootWeaponDataAsset = GetWeaponData();
	if (!ShootWeaponDataAsset) return;

	if (!CharacterAnimInstance.IsValid())
	{
		return;
	}

	FGunSwayConfig GunSwayConfig = ShootWeaponDataAsset->GunSwayConfig;
	if (!GunSwayConfig.bIsGunSway)
	{
		return;
	}

	//RollValue = FMath::Clamp(RollValue,-GunSwayConfig.GunSwayRollMaxAbsValue,GunSwayConfig.GunSwayRollMaxAbsValue);
	CharacterAnimInstance->SetGunSwayRollRotation(GunSwayRotator);
	GunSwayRotator = FRotator::ZeroRotator;
}

void UNeonShootWeaponProgramAnimationLogic::CalculateWeaponRoll(float DeltaTime)
{
	if (!IsValid(OwnerCharacter.Get()))
	{
		return;
	}
	APlayerController* PC = OwnerCharacter->GetController<APlayerController>();
	if (!IsValid(PC))
	{
		return;
	}
	UNeonShootWeaponDataAsset* ShootWeaponDataAsset = GetWeaponData();
	if (!ShootWeaponDataAsset) return;
	FGunSwayConfig GunSwayConfig = ShootWeaponDataAsset->GunSwayConfig;
	if (!GunSwayConfig.bIsGunSway)
	{
		return;
	}

	auto CameraManager = UNeonBlueprintFunctionLibrary::GetNeonPlayerCameraManagerFromController(PC);
	if (!IsValid(CameraManager)) return;
	float AbsCameraRotationYaw = CameraManager->GetCameraRotation().Yaw;

	if (AbsLastCameraRotationYaw == 0)
	{
		AbsLastCameraRotationYaw = AbsCameraRotationYaw;
	}

	float TargetYawSpeed = AbsLastCameraRotationYaw - AbsCameraRotationYaw;
	if (!GetCharacterIsAimingIdle())
	{
		TargetYawSpeed = 0.f;
	}
	//控制-180和180的边界问题
	while (TargetYawSpeed > 180.0f)
	{
		TargetYawSpeed -= 360.0f;
	}
	while (TargetYawSpeed < -180.0f)
	{
		TargetYawSpeed += 360.0f;
	}

	TargetYawSpeed = FMath::Clamp(TargetYawSpeed, -GunSwayConfig.GunSwayRollMaxAbsValue,
	                              GunSwayConfig.GunSwayRollMaxAbsValue);
	
	CurYawSpeed = UKismetMathLibrary::FloatSpringInterp(CurYawSpeed,
	                                                    TargetYawSpeed,
	                                                    RotateSpringState,
	                                                    GunSwayConfig.GunSwayRollStiffness,
	                                                    GunSwayConfig.GunSwayRollCriticalDampingFactor,
	                                                    DeltaTime, 1,
	                                                    GunSwayConfig.GunSwayRollTargetVelocityAmount
	);
	AbsLastCameraRotationYaw = AbsCameraRotationYaw;
	GunSwayRotator.Yaw += CurYawSpeed * GunSwayConfig.GunSwayRollValueRate;

	
	//横向移动枪摆
	if(UNeonCharacterMovementComponentBase* MovementComponentBase = Cast<UNeonCharacterMovementComponentBase>(
	OwnerCharacter->GetMovementComponent()))
	{
		FVector Velocity = MovementComponentBase->Velocity;
		FRotator Rotation = OwnerCharacter->GetActorRotation();
		FVector RightVector = FRotationMatrix(Rotation).GetUnitAxis(EAxis::Y);

		float StrafeSpeed = FVector::DotProduct(Velocity, RightVector);
		float TargetStrafeSpeed = FMath::Clamp(StrafeSpeed,
		                                       -GunSwayConfig.StrafeGunSwayRollMaxAbsValue,
		                                       GunSwayConfig.StrafeGunSwayRollMaxAbsValue);
		
		CurStrafeRollSpeed = UKismetMathLibrary::FloatSpringInterp(CurStrafeRollSpeed,
		                                                       TargetStrafeSpeed,
		                                                       StrafeRollSpringState,
		                                                       GunSwayConfig.StrafeGunSwayRollStiffness,
		                                                       GunSwayConfig.StrafeGunSwayRollCriticalDampingFactor,
		                                                       DeltaTime, 1,
		                                                       GunSwayConfig.StrafeGunSwayRollTargetVelocityAmount
		);

		CurStrafeYawSpeed = UKismetMathLibrary::FloatSpringInterp(CurStrafeYawSpeed,
		                                                       TargetStrafeSpeed,
		                                                       StrafeYawSpringState,
		                                                       GunSwayConfig.StrafeGunSwayYawStiffness,
		                                                       GunSwayConfig.StrafeGunSwayYawCriticalDampingFactor,
		                                                       DeltaTime, 1,
		                                                       GunSwayConfig.StrafeGunSwayYawTargetVelocityAmount
		);
		GunSwayRotator.Yaw += CurStrafeRollSpeed*GunSwayConfig.StrafeGunSwayRollValueRate;
		GunSwayRotator.Pitch += CurStrafeYawSpeed * GunSwayConfig.StrafeGunSwayYawValueRate;
	}
}

bool UNeonShootWeaponProgramAnimationLogic::GetCharacterIsAimingIdle_Implementation()
{
	if (!OwnerCharacter.Get()) return false;
	UNeonCharacterMovementComponentBase* MovementComponentBase = Cast<UNeonCharacterMovementComponentBase>(
		OwnerCharacter->GetMovementComponent());
	if (!MovementComponentBase) return false;
	UNeonShootWeaponDataAsset* ShootWeaponDataAsset = GetWeaponData();
	if (!ShootWeaponDataAsset) return false;
	float CurrentSpeed = MovementComponentBase->Velocity.Size();
	return OwnerCharacter->GetNeonCharacterState().HasState(ENeonCharacterState::GunADS) && CurrentSpeed <
		ShootWeaponDataAsset->IdleSpeedThreshold
		&& !OwnerCharacter->GetNeonCharacterState().HasState(ENeonCharacterState::GunFire);
}

bool UNeonShootWeaponProgramAnimationLogic::GetCharacterIsIdle_Implementation()
{
	if (!OwnerCharacter.Get()) return false;
	UNeonCharacterMovementComponentBase* MovementComponentBase = Cast<UNeonCharacterMovementComponentBase>(
		OwnerCharacter->GetMovementComponent());
	if (!MovementComponentBase) return false;
	UNeonShootWeaponDataAsset* ShootWeaponDataAsset = GetWeaponData();
	if (!ShootWeaponDataAsset) return false;
	float CurrentSpeed = MovementComponentBase->Velocity.Size();
	return CurrentSpeed < ShootWeaponDataAsset->IdleSpeedThreshold;
}

bool UNeonShootWeaponProgramAnimationLogic::GetCharacterIsAiming_Implementation()
{
	if (!OwnerCharacter.Get()) return false;
	return OwnerCharacter->GetNeonCharacterState().HasState(ENeonCharacterState::GunADS);
}

bool UNeonShootWeaponProgramAnimationLogic::GetCharacterIsFiring_Implementation()
{
	if (!OwnerCharacter.Get()) return false;
	return OwnerCharacter->GetNeonCharacterState().HasState(ENeonCharacterState::GunFire);
}
