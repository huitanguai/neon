// Copyright Epic Games, Inc. All Rights Reserved.

#include "LyraCharacterMovementComponent.h"

#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "AbilitySystem/LyraAbilitySystemComponent.h"
#include "AbilitySystem/NeonAbilitySystemBlueprintLibrary.h"
#include "AbilitySystem/Abilities/Hero/Hero1005/NeonGameplayAbility_Slash.h"
#include "Components/CapsuleComponent.h"
#include "Character/LyraCharacter.h"
#include "Character/NeonCharacterDefines.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementReplication.h"
#include "Components/SkeletalMeshComponent.h"
#include "Kismet/KismetMathLibrary.h"
#include "Tools/NeonGameplayGlobalGameSetting.h"
#include "Weapons/NeonShootWeaponDataAsset.h"
#include "Weapons/NeonWeaponStateComponent.h"
#include "Weapons/NeonShootWeaponInstance.h"
#include "RootMotion/VMM_AnimInstance.h"
#include "Tools/NeonLogSetting.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(LyraCharacterMovementComponent)

UE_DEFINE_GAMEPLAY_TAG(TAG_Gameplay_MovementStopped, "Gameplay.MovementStopped");

namespace LyraCharacter
{
	static float GroundTraceDistance = 100000.0f;
	FAutoConsoleVariableRef CVar_GroundTraceDistance(TEXT("LyraCharacter.GroundTraceDistance"), GroundTraceDistance, TEXT("Distance to trace down when generating ground information."), ECVF_Cheat);
};


ULyraCharacterMovementComponent::ULyraCharacterMovementComponent(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
}

void ULyraCharacterMovementComponent::SimulateMovement(float DeltaTime)
{
	if (bHasReplicatedAcceleration)
	{
		// Preserve our replicated acceleration
		const FVector OriginalAcceleration = Acceleration;
		Super::SimulateMovement(DeltaTime);
		Acceleration = OriginalAcceleration;
	}
	else
	{
		Super::SimulateMovement(DeltaTime);
	}
}

bool ULyraCharacterMovementComponent::CanAttemptJump() const
{
	// Same as UCharacterMovementComponent's implementation but without the crouch check
	return IsJumpAllowed() &&
		(IsMovingOnGround() || IsFalling()); // Falling included for double-jump and non-zero jump hold time, but validated by character.
}

void ULyraCharacterMovementComponent::InitializeComponent()
{
	Super::InitializeComponent();
}

void ULyraCharacterMovementComponent::InitializeWithAbilitySystem(ULyraAbilitySystemComponent* InASC)
{
	// listen gameplay tag for the events that should update movement config
	// Neon不使用这个定义
	/*
	static TArray RelatedGameplayTags = 
	{ 
		FGameplayTag::RequestGameplayTag(TEXT("Ability.Type.Action.Walk")),
		FGameplayTag::RequestGameplayTag(TEXT("Ability.Type.Action.Sprint")),
	};

	if (IsValid(InASC))
	{
		for (const auto& GameplayTag : RelatedGameplayTags)
		{
			InASC->RegisterGameplayTagEvent(GameplayTag, EGameplayTagEventType::NewOrRemoved).AddUObject(this, &ULyraCharacterMovementComponent::UpdateMovementParameter);
		}
	}
	*/

	if (IsValid(MovementConfig))
	{
		CurrMovementPatternConfig = *(MovementConfig->PatternConfig.Find(MovementPattern));
	}

	// Init first
	UpdateMovementParameter(FGameplayTag(), 0);
}

void ULyraCharacterMovementComponent::UninitializeFromAbilitySystem()
{
}

void ULyraCharacterMovementComponent::UpdateMovementParameter(const FGameplayTag InTag, int32 NewCount)
{
	if (GetOwner()->HasAuthority())
	{
		if (FNeonMovementParameterSet* MovementParameterSet = CurrMovementPatternConfig.SpeedConfig.Find(SelectMovementMode()))
		{
			MaxWalkSpeed = MovementParameterSet->MaxWalkSpeed;
		}
	}
}

const FLyraCharacterGroundInfo& ULyraCharacterMovementComponent::GetGroundInfo()
{
	if (!CharacterOwner || (GFrameCounter == CachedGroundInfo.LastUpdateFrame))
	{
		return CachedGroundInfo;
	}

	if (MovementMode == MOVE_Walking)
	{
		CachedGroundInfo.GroundHitResult = CurrentFloor.HitResult;
		CachedGroundInfo.GroundDistance = 0.0f;
	}
	else
	{
		const UCapsuleComponent* CapsuleComp = CharacterOwner->GetCapsuleComponent();
		check(CapsuleComp);

		const float CapsuleHalfHeight = CapsuleComp->GetUnscaledCapsuleHalfHeight();
		const ECollisionChannel CollisionChannel = (UpdatedComponent ? UpdatedComponent->GetCollisionObjectType() : ECC_Pawn);
		const FVector TraceStart(GetActorLocation());
		const FVector TraceEnd(TraceStart.X, TraceStart.Y, (TraceStart.Z - LyraCharacter::GroundTraceDistance - CapsuleHalfHeight));

		FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(LyraCharacterMovementComponent_GetGroundInfo), false, CharacterOwner);
		FCollisionResponseParams ResponseParam;
		InitCollisionParams(QueryParams, ResponseParam);

		FHitResult HitResult;
		GetWorld()->LineTraceSingleByChannel(HitResult, TraceStart, TraceEnd, CollisionChannel, QueryParams, ResponseParam);

		CachedGroundInfo.GroundHitResult = HitResult;
		CachedGroundInfo.GroundDistance = LyraCharacter::GroundTraceDistance;

		if (MovementMode == MOVE_NavWalking)
		{
			CachedGroundInfo.GroundDistance = 0.0f;
		}
		else if (HitResult.bBlockingHit)
		{
			CachedGroundInfo.GroundDistance = FMath::Max((HitResult.Distance - CapsuleHalfHeight), 0.0f);
		}
	}

	CachedGroundInfo.LastUpdateFrame = GFrameCounter;

	return CachedGroundInfo;
}

void ULyraCharacterMovementComponent::SetReplicatedAcceleration(const FVector& InAcceleration)
{
	bHasReplicatedAcceleration = true;
	Acceleration = InAcceleration;
}

FRotator ULyraCharacterMovementComponent::GetDeltaRotation(float DeltaTime) const
{
	if (UAbilitySystemComponent* ASC = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(GetOwner()))
	{
		if (ASC->HasMatchingGameplayTag(TAG_Gameplay_MovementStopped))
		{
			return FRotator(0,0,0);
		}
	}

	return Super::GetDeltaRotation(DeltaTime);
}

float ULyraCharacterMovementComponent::GetMaxSpeed() const
{
	if (GMMaxSpeed <= 0.0001f)
	{
		if (UAbilitySystemComponent* ASC = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(GetOwner()))
		{
			if (ASC->HasMatchingGameplayTag(TAG_Gameplay_MovementStopped))
			{
				return 0;
			}

			
			if (ASC->HasMatchingGameplayTag(UNeonGameplayGlobalGameSetting::GetEventTagMovementDash()))
			{
				return DashMaxSpeed;
			}

			if (ASC->HasMatchingGameplayTag(UNeonGameplayGlobalGameSetting::GetEventTagMovementDive()))
			{
				return DiveMaxSpeed;
			}
		}

		return Super::GetMaxSpeed();
	}
	return GMMaxSpeed;
}

void ULyraCharacterMovementComponent::CalcVelocity(float DeltaTime, float Friction, bool bFluid, float BrakingDeceleration)
{
	Super::CalcVelocity(DeltaTime, Friction, bFluid, BrakingDeceleration);
}

void ULyraCharacterMovementComponent::ServerMove_PerformMovement(const FCharacterNetworkMoveData& MoveData)
{
	Super::ServerMove_PerformMovement(MoveData);
}

void ULyraCharacterMovementComponent::SmoothClientPosition_UpdateVisuals()
{
	// SCOPE_CYCLE_COUNTER(STAT_CharacterMovementSmoothClientPosition_Visual);
	ALyraCharacter* LyraCharacter = Cast<ALyraCharacter>(CharacterOwner);
	if (nullptr == LyraCharacter)
	{
		return;
	}

	FNetworkPredictionData_Client_Character* ClientData = GetPredictionData_Client_Character();
	USkeletalMeshComponent* Mesh = CharacterOwner->GetMesh();
	if (ClientData && Mesh && !Mesh->IsSimulatingPhysics())
	{
		if (NetworkSmoothingMode == ENetworkSmoothingMode::Linear)
		{
			// Adjust capsule rotation and mesh location. Optimized to trigger only one transform chain update.
			// If we know the rotation is changing that will update children, so it's sufficient to set RelativeLocation directly on the mesh.
			const USceneComponent* MeshParent = Mesh->GetAttachParent();
		
			FVector MeshParentScale = MeshParent != nullptr ? MeshParent->GetComponentScale() : FVector(1.0f, 1.0f, 1.0f);

			MeshParentScale.X = FMath::IsNearlyZero(MeshParentScale.X) ? 1.0f : MeshParentScale.X;
			MeshParentScale.Y = FMath::IsNearlyZero(MeshParentScale.Y) ? 1.0f : MeshParentScale.Y;
			MeshParentScale.Z = FMath::IsNearlyZero(MeshParentScale.Z) ? 1.0f : MeshParentScale.Z;

			FVector NewRelLocation = (ClientData->MeshRotationOffset.UnrotateVector(ClientData->MeshTranslationOffset) / MeshParentScale) + CharacterOwner->GetBaseTranslationOffset();
			if (!UpdatedComponent->GetComponentQuat().Equals(ClientData->MeshRotationOffset, 1e-6f))
			{
				const FVector OldLocation = Mesh->GetRelativeLocation();
				const FRotator OldRotation = UpdatedComponent->GetRelativeRotation();
				Mesh->SetRelativeLocation_Direct(NewRelLocation);
				UpdatedComponent->SetWorldRotation(ClientData->MeshRotationOffset);

				// If we did not move from SetWorldRotation, we need to at least call SetRelativeLocation since we were relying on the UpdatedComponent to update the transform of the mesh
				if (UpdatedComponent->GetRelativeRotation() == OldRotation)
				{
					Mesh->SetRelativeLocation_Direct(OldLocation);

					if (!LyraCharacter->DymamicAdjustMeshOffset.IsNearlyZero(0.0001f))
					{
						NewRelLocation.Z = LyraCharacter->DymamicAdjustMeshOffset.Z;
					}
					Mesh->SetRelativeLocation(NewRelLocation, false, nullptr, GetTeleportType());
				}
			}
			else
			{
				Mesh->SetRelativeLocation(NewRelLocation, false, nullptr, GetTeleportType());
			}
		}
		else if (NetworkSmoothingMode == ENetworkSmoothingMode::Exponential)
		{
			const USceneComponent* MeshParent = Mesh->GetAttachParent();

			FVector MeshParentScale = MeshParent != nullptr ? MeshParent->GetComponentScale() : FVector(1.0f, 1.0f, 1.0f);

			MeshParentScale.X = FMath::IsNearlyZero(MeshParentScale.X) ? 1.0f : MeshParentScale.X;
			MeshParentScale.Y = FMath::IsNearlyZero(MeshParentScale.Y) ? 1.0f : MeshParentScale.Y;
			MeshParentScale.Z = FMath::IsNearlyZero(MeshParentScale.Z) ? 1.0f : MeshParentScale.Z;

			// Adjust mesh location and rotation
			FVector NewRelTranslation = (UpdatedComponent->GetComponentToWorld().InverseTransformVectorNoScale(ClientData->MeshTranslationOffset) / MeshParentScale) + CharacterOwner->GetBaseTranslationOffset();
			const FQuat NewRelRotation = ClientData->MeshRotationOffset * CharacterOwner->GetBaseRotationOffset();

			if (!LyraCharacter->DymamicAdjustMeshOffset.IsNearlyZero(0.0001f))
			{
				NewRelTranslation.Z = LyraCharacter->DymamicAdjustMeshOffset.Z;
			}

			// NEON_UE_LOG(this, LogNeonCMC, Log, TEXT("ZLF->%p, NewRelTranslation:%s"), CharacterOwner.Get(), *NewRelTranslation.ToString());

			Mesh->SetRelativeLocationAndRotation(NewRelTranslation, NewRelRotation, false, nullptr, GetTeleportType());
		}
		else
		{
			// Unhandled mode
		}
	}
}

void ULyraCharacterMovementComponent::UpdateCharacterStateBeforeMovement(float DeltaSeconds)
{
	Super::UpdateCharacterStateBeforeMovement(DeltaSeconds);
}

float ULyraCharacterMovementComponent::GetRotationSmoothSpeed(float InRemainingAngle, float InDeltaSeconds)
{
	//CMC中设置的曲线先通过调用父类函数拿到 
	float BaseSmoothSpeed = Super::GetRotationSmoothSpeed(InRemainingAngle, InDeltaSeconds);
	
	if (ANeonCharacterBase* NeonCharacter = Cast<ANeonCharacterBase>(CharacterOwner))
	{
		const FNeonCharacterState& CharState = NeonCharacter->GetNeonCharacterState();

		if (CharState.bGunADS || CharState.bGunFire)
		{
			if (!CachedAnimInstance)
			{
				if (USkeletalMeshComponent* SkeletalMesh = NeonCharacter->GetMesh())
				{
					CachedAnimInstance = Cast<UVMM_AnimInstance>(SkeletalMesh->GetAnimInstance());
				}
			}
			// 监听旋转模式改变 使用父类的快速插值速度
			if (CachedAnimInstance && CachedAnimInstance->bRotationModeJustChanged)
			{
				return BaseSmoothSpeed; 
			}
			if (UNeonWeaponStateComponent* WeaponComp = NeonCharacter->GetComponentByClass<UNeonWeaponStateComponent>())
			{
				if (UNeonShootWeaponInstance* ShootWeaponInstance = Cast<UNeonShootWeaponInstance>(WeaponComp->GetActiveEquipItemInstance()))
				{
					if (UNeonShootWeaponDataAsset* WeaponData = Cast<UNeonShootWeaponDataAsset>(ShootWeaponInstance->GetWeaponData()))
					{
						// 武器DA中配置曲线，动态设置角色旋转速度
						if (WeaponData->ADSActorRotationSpeedCurve)
						{
							// 根据剩余角度差从曲线获取速度缩放系数
							float AbsAngle = FMath::Abs(InRemainingAngle);
							float YawRateCurveValue = WeaponData->ADSActorRotationSpeedCurve->GetFloatValue(AbsAngle);
							// 如果曲线返回有效值（大于0），使用曲线缩放；否则使用默认速度
							if (YawRateCurveValue > 0.0f)
							{
								return BaseSmoothSpeed * YawRateCurveValue;
							}
						}
						// 曲线未配置或返回无效值时，使用默认速度
						return BaseSmoothSpeed;
					}
				}
			}
		}
	}
	return BaseSmoothSpeed;
}

bool ULyraCharacterMovementComponent::IsSprinting() const
{
	if (const ALyraCharacter* OwnerCharacter = Cast<ALyraCharacter>(GetOwner()))
	{
		/*
		return OwnerCharacter->HasMatchingGameplayTag(FGameplayTag::RequestGameplayTag(TEXT("Ability.Type.Action.Sprint"))) && 
			!OwnerCharacter->HasMatchingGameplayTag(FGameplayTag::RequestGameplayTag(TEXT("Ability.Type.Action.Walk")));
			*/
		return OwnerCharacter->HasMatchingGameplayTag(FGameplayTag::RequestGameplayTag(TEXT("AbilityTag.Hero.Action.locostate.Grounded.Sprint")));
	}
	return false;
}

bool ULyraCharacterMovementComponent::IsMoving(float SpeedThreshold) const
{
	return Velocity.Size2D() >= SpeedThreshold;
}

ENeonMovementMode ULyraCharacterMovementComponent::SelectMovementMode() const
{
	if (IsSprinting())
	{
		return ENeonMovementMode::Sprint;
	}
	else
	{
		return ENeonMovementMode::Walk;
	}
}