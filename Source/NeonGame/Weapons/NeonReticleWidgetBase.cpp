// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonReticleWidgetBase.h"

#include "AbilitySystemComponent.h"
#include "DrawDebugHelpers.h"
#include "LyraWeaponInstance.h"
#include "NeonGlobalWeaponDataAsset.h"
#include "NeonGlobalWeaponSubsystem.h"
#include "NeonShootWeaponDataAsset.h"
#include "NeonWeaponStateComponent.h"
#include "Animation/WidgetAnimation.h"
#include "Base/Components/NeonCharacterMovementComponentBase.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Character/LyraCharacter.h"
#include "Engine/GameViewportClient.h"

UNeonReticleWidgetBase::UNeonReticleWidgetBase(const FObjectInitializer& ObjectInitializer)
{
}

void UNeonReticleWidgetBase::InitializeFromWeapon(ULyraWeaponInstance* InWeapon)
{
	Super::InitializeFromWeapon(InWeapon);
	//BindEvents
	if (WeaponStateComponent.IsValid())
	{
		if (!WeaponStateComponent->OnWeaponShoot.IsAlreadyBound(this, &UNeonReticleWidgetBase::OnWeaponShoot))
		{
			WeaponStateComponent->OnWeaponShoot.AddDynamic(this, &UNeonReticleWidgetBase::OnWeaponShoot);
		}

		if (!WeaponStateComponent->OnAimTargetChange.IsAlreadyBound(this, &UNeonReticleWidgetBase::OnAimTargetChange))
		{
			WeaponStateComponent->OnAimTargetChange.AddDynamic(this, &UNeonReticleWidgetBase::OnAimTargetChange);
		}

		// if (!WeaponStateComponent->OnWeaponHitTarget.IsAlreadyBound(this, &UNeonReticleWidgetBase::OnHitTarget))
		// {
		// 	WeaponStateComponent->OnWeaponHitTarget.AddDynamic(this, &UNeonReticleWidgetBase::OnHitTarget);
		// }
		//
		// if (!WeaponStateComponent->OnWeaponKillTarget.IsAlreadyBound(this, &UNeonReticleWidgetBase::OnKillTarget))
		// {
		// 	WeaponStateComponent->OnWeaponKillTarget.AddDynamic(this, &UNeonReticleWidgetBase::OnKillTarget);
		// }

		if (!WeaponStateComponent->OnWeaponPredictHit.IsAlreadyBound(this, &UNeonReticleWidgetBase::OnWeaponPredictHit))
		{
			WeaponStateComponent->OnWeaponPredictHit.AddDynamic(this, &UNeonReticleWidgetBase::OnWeaponPredictHit);
		}

		if (!WeaponStateComponent->OnWeaponStopFire.IsAlreadyBound(this, &UNeonReticleWidgetBase::OnWeaponStopFire))
		{
			WeaponStateComponent->OnWeaponStopFire.AddDynamic(this, &UNeonReticleWidgetBase::OnWeaponStopFire);
		}

		WeaponStateComponent -> SetReitcleWidget(this);
	}
	OnWeaponInitialized();
	RefreshAimTarget();

	OriPosition =  GetRenderTransform().Translation;
	if (TargetDotPredictCircle)
	{
		TargetDotOriPosition = TargetDotPredictCircle->GetRenderTransform().Translation;
	}
}

void UNeonReticleWidgetBase::NativeConstruct()
{
	Super::NativeConstruct();
	if (Hit_Elimaination && Kill_Elimaination)
	{
		Hit_Elimaination->SetVisibility(ESlateVisibility::Collapsed);
		Kill_Elimaination->SetVisibility(ESlateVisibility::Collapsed);
	}
	RefreshAimTarget();
}


void UNeonReticleWidgetBase::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	if (!WeaponInstance.IsValid()) return;
	UNeonShootWeaponDataAsset* ShootWeaponDataAsset = Cast<UNeonShootWeaponDataAsset>(WeaponInstance->GetWeaponData());
	if (!CrossHairs)return;
	if (!ShootWeaponDataAsset) return;
	if (!WeaponStateComponent.IsValid()) return;

	CurrentPoseStateRate = FMath::FInterpTo(CurrentPoseStateRate, GetCrossHairRateByCharacterState(), InDeltaTime,ShootWeaponDataAsset -> CrossHairStateRateLerpSpeed);

	float Radius = CrossHairs->Radius;
	Radius -= GetCrossHairDecreaseSpeed(ShootWeaponDataAsset) * InDeltaTime;
	float minRadius = GetCrossHairMinRadius(ShootWeaponDataAsset);
	if (Radius <= minRadius)
	{
		Radius = minRadius;
	}
	CrossHairs->SetRadius(Radius);
	
	//偏移检查
	CheckOffsetMaxHoldTime(InDeltaTime);

	//过度
	LerpPredictHitPosition(InDeltaTime);

	//输入回弹
	InputRateRecovery(InDeltaTime);

	//状态带来的额外增量插值
	StateExraAddRadiusUpdate(InDeltaTime);

	//准心cover圆圈
	EnsureRadiusCoversTargetDot(InDeltaTime);
}

void UNeonReticleWidgetBase::NativeDestruct()
{
	//UnBindEvents
	if (WeaponStateComponent.IsValid())
	{
		if (WeaponStateComponent->OnWeaponShoot.IsAlreadyBound(this, &UNeonReticleWidgetBase::OnWeaponShoot))
		{
			WeaponStateComponent->OnWeaponShoot.RemoveDynamic(this, &UNeonReticleWidgetBase::OnWeaponShoot);
		}

		if (WeaponStateComponent->OnAimTargetChange.IsAlreadyBound(this, &UNeonReticleWidgetBase::OnAimTargetChange))
		{
			WeaponStateComponent->OnAimTargetChange.RemoveDynamic(this, &UNeonReticleWidgetBase::OnAimTargetChange);
		}

		// if (WeaponStateComponent->OnWeaponHitTarget.IsAlreadyBound(this, &UNeonReticleWidgetBase::OnHitTarget))
		// {
		// 	WeaponStateComponent->OnWeaponHitTarget.RemoveDynamic(this, &UNeonReticleWidgetBase::OnHitTarget);
		// }
		//
		// if (WeaponStateComponent->OnWeaponKillTarget.IsAlreadyBound(this, &UNeonReticleWidgetBase::OnKillTarget))
		// {
		// 	WeaponStateComponent->OnWeaponKillTarget.RemoveDynamic(this, &UNeonReticleWidgetBase::OnKillTarget);
		// }

		if (WeaponStateComponent->OnWeaponPredictHit.IsAlreadyBound(this, &UNeonReticleWidgetBase::OnWeaponPredictHit))
		{
			WeaponStateComponent->OnWeaponPredictHit.RemoveDynamic(this, &UNeonReticleWidgetBase::OnWeaponPredictHit);
		}

		if (WeaponStateComponent->OnWeaponStopFire.IsAlreadyBound(this, &UNeonReticleWidgetBase::OnWeaponStopFire))
		{
			WeaponStateComponent->OnWeaponStopFire.RemoveDynamic(this, &UNeonReticleWidgetBase::OnWeaponStopFire);
		}
	}

	Super::NativeDestruct();
}

float UNeonReticleWidgetBase::GetCurrentReticleRaidus()
{
	if (!CrossHairs) return 0.f;
	return CrossHairs -> Radius;
}

void UNeonReticleWidgetBase::UpdateTargetCirclePredictLocation(UNeonShootWeaponInstance* Weapon, FVector& Location)
{
	UpdatePredictInner(Weapon,Location);
}

void UNeonReticleWidgetBase::InputRateRecovery_Implementation(float DeltaTime)
{
	if (!WeaponInstance.IsValid()) return;
	UNeonShootWeaponDataAsset* ShootWeaponDataAsset = Cast<UNeonShootWeaponDataAsset>(WeaponInstance->GetWeaponData());
	if (!ShootWeaponDataAsset) return;
	CurrentInputRateRadiusAdd = FMath::FInterpTo(CurrentInputRateRadiusAdd, 0.f, DeltaTime, ShootWeaponDataAsset -> BiggerRecoverySpeed);
}

void UNeonReticleWidgetBase::StateExraAddRadiusUpdate_Implementation(float DeltaTime)
{
	if (!WeaponInstance.IsValid()) return;
	UNeonShootWeaponDataAsset* ShootWeaponDataAsset = Cast<UNeonShootWeaponDataAsset>(WeaponInstance->GetWeaponData());
	if (!ShootWeaponDataAsset) return;

	if (bFireExtraStateHold)
	{
		FireExtraStateHoldTimer -= DeltaTime;
		if (FireExtraStateHoldTimer <= 0)
		{
			bFireExtraStateHold = false;
		}
	}
	
	const bool bIsIdle   = GetCharacterIsIdle();
	const bool bIsFiring = GetCharacterIsFiring();

	const float TargetMoveExtraAdd  = bIsIdle ? 0.0f : ShootWeaponDataAsset->MoveExtraAddRadius;
	const float TargetFireExtraAdd  = bIsFiring ? ShootWeaponDataAsset->FireExtraAddRadius : 0.0f;

	const float MoveLerpSpeed = ShootWeaponDataAsset->MoveExtraAddRadiusLerpSpeed;
	const float FireLerpSpeed = ShootWeaponDataAsset->FireExtraAddRadiusLerpSpeed;   

	CurrentMoveExtraAdd = FMath::FInterpTo(CurrentMoveExtraAdd, TargetMoveExtraAdd, DeltaTime, MoveLerpSpeed);
	CurrentFireExtraAdd = FMath::FInterpTo(CurrentFireExtraAdd, TargetFireExtraAdd, DeltaTime, FireLerpSpeed);
}

void UNeonReticleWidgetBase::OnPlayerControllerInput_Implementation(const float& DeltaYaw, const float& DeltaPitch)
{
	if (!WeaponInstance.IsValid()) return;
	UNeonShootWeaponDataAsset* ShootWeaponDataAsset = Cast<UNeonShootWeaponDataAsset>(WeaponInstance->GetWeaponData());
	if (!ShootWeaponDataAsset) return;

	float ABSDeltaYaw = FMath::Abs(DeltaYaw);
	float ABSDeltaPitch = FMath::Abs(DeltaPitch);
	if (ABSDeltaYaw > ShootWeaponDataAsset -> InputBiggerYawThreshold)
	{
		CurrentInputRateRadiusAdd += (ABSDeltaYaw - ShootWeaponDataAsset -> InputBiggerYawThreshold) * ShootWeaponDataAsset -> InputBiggerYawRate;
	}

	if (ABSDeltaPitch > ShootWeaponDataAsset -> InputBiggerPitchThreshold)
	{
		CurrentInputRateRadiusAdd += (ABSDeltaPitch - ShootWeaponDataAsset -> InputBiggerPitchThreshold) * ShootWeaponDataAsset -> InputBiggerPitchRate;
	}
	CurrentInputRateRadiusAdd = FMath::Clamp(CurrentInputRateRadiusAdd, 0.f, ShootWeaponDataAsset -> InputBiggersMaxAddRaidus);
}

void UNeonReticleWidgetBase::ResetOffset_Implementation()
{
	if (!WeaponInstance.IsValid()) return;
	UNeonShootWeaponDataAsset* ShootWeaponDataAsset = Cast<UNeonShootWeaponDataAsset>(WeaponInstance->GetWeaponData());
	if (!ShootWeaponDataAsset) return;

	if (TargetDotPredictCircle && ShootWeaponDataAsset -> bCrossHairAdjustBulletPredictLocationOnlyChangeTargetDot)
	{
		FWidgetTransform Transform = TargetDotPredictCircle -> GetRenderTransform();
		Transform.Translation = TargetDotOriPosition;
		TargetDotPredictCircle -> SetRenderTransform(Transform);
	}
	else
	{
		FWidgetTransform Transform = GetRenderTransform();
		Transform.Translation = OriPosition;
		SetRenderTransform(Transform);
	}
	
	bIsOffset = false;
	CheckOffsetHoldTimer = 0.f;
}

void UNeonReticleWidgetBase::CheckOffsetMaxHoldTime_Implementation(float DeltaTime)
{
	if (!WeaponInstance.IsValid()) return;
	UNeonShootWeaponDataAsset* ShootWeaponDataAsset = Cast<UNeonShootWeaponDataAsset>(WeaponInstance->GetWeaponData());
	if (!ShootWeaponDataAsset) return;
	
	if (bIsOffset)
	{
		if (ShootWeaponDataAsset -> CrossHairAdjustBulletPredictLocationNoAimSpecialLogic)
		{
			if (!GetIsAiming())
			{
				ResetOffset();
			}
		}
		
		CheckOffsetHoldTimer += DeltaTime;
		if (CheckOffsetHoldTimer >= ShootWeaponDataAsset -> CrossHairAdjustBulletPredictLocationMaxHoldTime)
		{
			ResetOffset();
		}
	}

	if (ShootWeaponDataAsset -> CrossHairAdjustBulletPredictLocationNoAimSpecialLogic)
	{
		if (TargetDotPredictCircle->GetVisibility() != ESlateVisibility::SelfHitTestInvisible)
		{
			CheckTargetDotVisibilityTimer += DeltaTime;
			if (CheckTargetDotVisibilityTimer >= ShootWeaponDataAsset -> CrossHairAdjustBulletPredictLocationMaxHoldTime)
			{
				CheckTargetDotVisibilityTimer = 0.f;
				TargetDotPredictCircle->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
			}
		}
	}
}

void UNeonReticleWidgetBase::OnWeaponStopFire_Implementation(UNeonShootWeaponInstance* Weapon)
{
	ResetOffset();
	
	if (TargetDotPredictCircle && TargetDotPredictCircle->GetVisibility() != ESlateVisibility::SelfHitTestInvisible)
	{
		TargetDotPredictCircle->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	}
}

void UNeonReticleWidgetBase::LerpPredictHitPosition_Implementation(float DeltaTime)
{
	UWorld*	World = GetWorld();
	if (!World) return;
	if (!WeaponInstance.IsValid()) return;
	UNeonShootWeaponDataAsset* ShootWeaponDataAsset = Cast<UNeonShootWeaponDataAsset>(WeaponInstance->GetWeaponData());
	if (!ShootWeaponDataAsset) return;
	if (!ShootWeaponDataAsset -> CrossHairAdjustBulletPredictLocation)
	{
		return;
	}
	
	if (bIsOffset && bIsLerping && ShootWeaponDataAsset && ShootWeaponDataAsset->CrossHairPositionLerpTime > 0.0f)
	{
		float CurrentTime = World->GetTimeSeconds() - LerpStartTime;
		float Alpha = FMath::Clamp(CurrentTime / LerpTotalTime, 0.0f, 1.0f);
            
		// 使用平滑的插值曲线
		Alpha = FMath::SmoothStep(0.0f, 1.0f, Alpha);
            
		// 计算当前位置
		FVector2D NewPosition = FMath::Lerp(LerpStartPosition, CurrentTargetPosition, Alpha);

		// 应用插值后的位置
		if (ShootWeaponDataAsset->bCrossHairAdjustBulletPredictLocationOnlyChangeTargetDot && TargetDotPredictCircle)
		{
			FWidgetTransform Transform = TargetDotPredictCircle->GetRenderTransform();
			Transform.Translation = NewPosition;
			TargetDotPredictCircle->SetRenderTransform(Transform);
		}
		else
		{
			FWidgetTransform Transform = GetRenderTransform();
			Transform.Translation = NewPosition;
			SetRenderTransform(Transform);
		}

		// 检查是否完成
		if (Alpha >= 1.0f)
		{
			bIsLerping = false;
		}
	}
}

void UNeonReticleWidgetBase::EnsureRadiusCoversTargetDot_Implementation(float DeltaTime)
{
	if (!CrossHairs) return;
	if (!WeaponInstance.IsValid()) return;

	UNeonShootWeaponDataAsset* ShootWeaponDataAsset = Cast<UNeonShootWeaponDataAsset>(WeaponInstance->GetWeaponData());
	if (!ShootWeaponDataAsset) return;

	if(!ShootWeaponDataAsset -> bEnsureRadiusCoversTargetDot)
	{
		return;
	}
	
	float CurrentRadius = CrossHairs->Radius;
	
	FVector2D DotOffset = FVector2D::ZeroVector;

	if (ShootWeaponDataAsset->bCrossHairAdjustBulletPredictLocationOnlyChangeTargetDot && TargetDotPredictCircle)
	{
		DotOffset = TargetDotPredictCircle->GetRenderTransform().Translation;
	}
	else
	{
		DotOffset = GetRenderTransform().Translation;
	}
	
	// 到中心的距离
	const float DistanceToCenter = DotOffset.Size();

	// 给一点余量，让 Dot 不会顶在圆圈边缘
	const float Margin = ShootWeaponDataAsset -> EnsureRadiusCoversMargin;
	const float MaxRadius= ShootWeaponDataAsset -> EnsureRadiusCoversMaxRadius;
	const float DesiredMinRadius = FMath::Min(DistanceToCenter + Margin,MaxRadius);

	// 如果当前半径比需要的小，就拉大
	if (CurrentRadius < DesiredMinRadius)
	{
		CurrentRadius = DesiredMinRadius;
		CrossHairs->SetRadius(CurrentRadius);
	}
}

void UNeonReticleWidgetBase::UpdatePredictInner_Implementation(UNeonShootWeaponInstance* Weapon,
	FVector& Location)
{
	UWorld*	World = GetWorld();
	if (!World) return;
	if (!WeaponInstance.IsValid()) return;
	UNeonShootWeaponDataAsset* ShootWeaponDataAsset = Cast<UNeonShootWeaponDataAsset>(WeaponInstance->GetWeaponData());
	if (!ShootWeaponDataAsset) return;

	if (!ShootWeaponDataAsset -> CrossHairAdjustBulletPredictLocation && !ShootWeaponDataAsset-> CrossHairAdjustBulletStartShootDirHitLocation)
	{
		return;
	}

	if (ShootWeaponDataAsset -> CrossHairAdjustBulletPredictLocationNoAimSpecialLogic)
	{
		if (!GetIsAiming())
		{
			CheckTargetDotVisibilityTimer = 0.f;
			if (TargetDotPredictCircle && TargetDotPredictCircle->GetVisibility() != ESlateVisibility::Collapsed)
			{
				TargetDotPredictCircle->SetVisibility(ESlateVisibility::Collapsed);
			}
			return;
		}

		if (TargetDotPredictCircle && TargetDotPredictCircle->GetVisibility() != ESlateVisibility::SelfHitTestInvisible)
		{
			TargetDotPredictCircle->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
		}
	}
	
	APlayerController* PC = GetOwningPlayer();
	if (!PC) return;

#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
	if (CvarShootWeaponDrawBulletPredictHit.GetValueOnGameThread() > 0)
	{
		DrawDebugSphere(World, Location, 5.0f, 12, FColor::Yellow, false, 1, 0, 2.0f);
	}
#endif

	// 获取屏幕坐标
	FVector2D ScreenPosition;
	if (PC->ProjectWorldLocationToScreen(Location, ScreenPosition))
	{
		// 获取视口大小
		int32 ViewportSizeX, ViewportSizeY;
		PC->GetViewportSize(ViewportSizeX, ViewportSizeY);

		// 计算相对于视口中心的偏移
		FVector2D ViewportCenter(ViewportSizeX * 0.5f, ViewportSizeY * 0.5f);
		FVector2D Offset = ScreenPosition - ViewportCenter;
		
		float ViewportScale = UWidgetLayoutLibrary::GetViewportScale(this);
		if (ViewportScale == 0.0f)
		{
			ViewportScale = 1.0f;
		}

		// 3. 修正缩放
		Offset = Offset / ViewportScale;

		// 设置目标位置（后续逻辑使用修正后的Offset）
		CurrentTargetPosition = Offset;
        
		// 如果不需要Lerp,直接设置位置
		if (ShootWeaponDataAsset->CrossHairPositionLerpTime <= 0.0f)
		{
			if (ShootWeaponDataAsset->bCrossHairAdjustBulletPredictLocationOnlyChangeTargetDot && TargetDotPredictCircle)
			{
				FWidgetTransform Transform = TargetDotPredictCircle->GetRenderTransform();
				Transform.Translation = Offset;
				TargetDotPredictCircle->SetRenderTransform(Transform);
			}
			else
			{
				FWidgetTransform Transform = GetRenderTransform();
				Transform.Translation = Offset;
				SetRenderTransform(Transform);
			}
		}
		else
		{
			// 开始Lerp
			bIsLerping = true;
			LerpStartTime = World->GetTimeSeconds();
			LerpTotalTime = ShootWeaponDataAsset->CrossHairPositionLerpTime;
            
			// 记录起始位置
			if (ShootWeaponDataAsset->bCrossHairAdjustBulletPredictLocationOnlyChangeTargetDot && TargetDotPredictCircle)
			{
				LerpStartPosition = TargetDotPredictCircle->GetRenderTransform().Translation;
			}
			else
			{
				LerpStartPosition = GetRenderTransform().Translation;
			}
		}

		bIsOffset = true;
		CheckOffsetHoldTimer = 0.f;
	}
}

void UNeonReticleWidgetBase::OnWeaponPredictHit_Implementation(UNeonShootWeaponInstance* Weapon, FHitResult& HitResult)
{
	UpdatePredictInner(Weapon,HitResult.Location);
}

float UNeonReticleWidgetBase::GetCrossHairRateByCharacterState_Implementation()
{
	float ResultRate = 1.f;
	if (!WeaponInstance.IsValid()) return ResultRate;
	UNeonShootWeaponDataAsset* ShootWeaponDataAsset = Cast<UNeonShootWeaponDataAsset>(WeaponInstance->GetWeaponData());
	if (ShootWeaponDataAsset->CrossHairStateRateMap.Num() == 0) return ResultRate;
	if (!ShootWeaponDataAsset) return ResultRate;
	if (!WeaponStateComponent.IsValid()) return ResultRate;
	ALyraCharacter* OwnerCharacter = WeaponStateComponent->GetPawn<ALyraCharacter>();
	if (!OwnerCharacter) return ResultRate;
	FNeonCharacterState CurrentCharacterState = OwnerCharacter->GetNeonCharacterState();
	for (auto& RatePair : ShootWeaponDataAsset->CrossHairStateRateMap)
	{
		if (CurrentCharacterState.HasState(RatePair.Key))
		{
			return RatePair.Value;
		}
	}
	return ResultRate;
}

void UNeonReticleWidgetBase::RefreshAimTarget_Implementation()
{
	//refresh aim target
	if (WeaponStateComponent.IsValid())
	{
		if (ANeonCharacterBase* TargetCharacter = WeaponStateComponent->GetCurrentAimTarget())
		{
			OnAimTargetChange(TargetCharacter);
		}
	}
}

void UNeonReticleWidgetBase::OnHitTarget_Implementation(UNeonShootWeaponInstance* HitWeaponInstance,
                                                        AActor* HitCharacter)
{
	if (!IsValid(HitCharacter)) return;
	if (ANeonCharacterBase* CharacterBase = Cast<ANeonCharacterBase>(HitCharacter))
	{
		if (!CharacterBase->IsAlive()) return;
	}
	ReplayAnimation(AnimOnHit);
}

void UNeonReticleWidgetBase::OnKillTarget_Implementation(UNeonShootWeaponInstance* HitWeaponInstance,
                                                         AActor* HitCharacter)
{
	ReplayAnimation(AnimOnKill);
}

void UNeonReticleWidgetBase::ReplayAnimation_Implementation(UWidgetAnimation* Animation)
{
	if (!Animation) return;
	if (!Hit_Elimaination) return;
	if (!Kill_Elimaination) return;

	if (Animation == AnimOnKill)
	{
		if (IsAnimationPlaying(AnimOnHit))
		{
			StopAnimation(AnimOnHit);
			Hit_Elimaination->SetVisibility(ESlateVisibility::Collapsed);
		}
		Kill_Elimaination->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	}

	if (Animation == AnimOnHit)
	{
		if (IsAnimationPlaying(AnimOnKill))
		{
			return;
		}
		Hit_Elimaination->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	}

	if (IsAnimationPlaying(Animation))
	{
		StopAnimation(Animation);
	}

	SetAnimationCurrentTime(Animation, 0.f);
	PlayAnimationForward(Animation);
}

void UNeonReticleWidgetBase::OnAimTargetChange_Implementation(ANeonCharacterBase* AimTarget)
{
	if (!IsValid(CrossHairs)) return;
	UNeonGlobalWeaponDataAsset* GlobalWeaponDataAsset = UNeonGlobalWeaponSubsystem::GetNeonGlobalWeaponData(this);
	if (!IsValid(GlobalWeaponDataAsset)) return;

	if (IsValid(AimTarget))
	{
		CrossHairs->ChangeColor(GlobalWeaponDataAsset->CrossHairAimColor);
		CrossHairsColor = GlobalWeaponDataAsset->CrossHairAimColor;
	}
	else
	{
		CrossHairs->ChangeColor(GlobalWeaponDataAsset->CrossHairNormalColor);
		CrossHairsColor = GlobalWeaponDataAsset->CrossHairNormalColor;
	}
}

float UNeonReticleWidgetBase::GetCrossHairIncreaseSpeed(UNeonShootWeaponDataAsset* ShootWeaponDataAsset)
{
	if (!ShootWeaponDataAsset) return 0.0f;
	bool bIsADS = GetIsAiming();
	return bIsADS
		       ? ShootWeaponDataAsset->AimCrossHairIncreaseSpeed * GetAllRate()
		       : ShootWeaponDataAsset->CrossHairIncreaseSpeed * GetAllRate();
}

float UNeonReticleWidgetBase::GetCrossHairDecreaseSpeed(UNeonShootWeaponDataAsset* ShootWeaponDataAsset)
{
	if (!ShootWeaponDataAsset) return 0.0f;
	bool bIsADS = GetIsAiming();
	return bIsADS
		       ? ShootWeaponDataAsset->AimCrossHairDecreaseSpeed * GetAllRate()
		       : ShootWeaponDataAsset->CrossHairDecreaseSpeed * GetAllRate();
}

float UNeonReticleWidgetBase::GetCrossHairMinRadius(UNeonShootWeaponDataAsset* ShootWeaponDataAsset)
{
	if (!ShootWeaponDataAsset) return 0.0f;
	bool bIsADS = GetIsAiming();
	return bIsADS
		       ? ShootWeaponDataAsset->AimCrossHairDefaultRadius * GetAllRate() + GetAllExtraAdd()
		       : ShootWeaponDataAsset->CrossHairDefaultRadius * GetAllRate() + GetAllExtraAdd();
}

float UNeonReticleWidgetBase::GetCrossHairMaxRadius(UNeonShootWeaponDataAsset* ShootWeaponDataAsset)
{
	if (!ShootWeaponDataAsset) return 0.0f;
	bool bIsADS = GetIsAiming();
	return bIsADS
		       ? ShootWeaponDataAsset->AimCrossHairMaxRadius * GetAllRate() + GetAllExtraAdd()
		       : ShootWeaponDataAsset->CrossHairMaxRadius * GetAllRate() + GetAllExtraAdd();
}

bool UNeonReticleWidgetBase::GetCharacterIsIdle_Implementation()
{
	if (!WeaponInstance.IsValid()) return false;
	UNeonShootWeaponDataAsset* ShootWeaponDataAsset = Cast<UNeonShootWeaponDataAsset>(WeaponInstance->GetWeaponData());
	if (!WeaponStateComponent.IsValid()) return false;
	ALyraCharacter* OwnerCharacter = WeaponStateComponent->GetPawn<ALyraCharacter>();
	if (!OwnerCharacter) return false;
	UNeonCharacterMovementComponentBase* MovementComponentBase = Cast<UNeonCharacterMovementComponentBase>(
	OwnerCharacter->GetMovementComponent());
	if (!MovementComponentBase) return false;
	float CurrentSpeed = MovementComponentBase->Velocity.Size();
	return CurrentSpeed < ShootWeaponDataAsset->IdleSpeedThreshold;
}

float UNeonReticleWidgetBase::GetAllRate()
{
	return CurrentPoseStateRate;
}

float UNeonReticleWidgetBase::GetAllExtraAdd()
{
	if (!WeaponInstance.IsValid()) return 0.0f;
	UNeonShootWeaponDataAsset* ShootWeaponDataAsset = Cast<UNeonShootWeaponDataAsset>(WeaponInstance->GetWeaponData());
	if (!ShootWeaponDataAsset) return 0.0f;
	
	return CurrentInputRateRadiusAdd + CurrentMoveExtraAdd + CurrentFireExtraAdd;
}

bool UNeonReticleWidgetBase::GetCharacterIsFiring_Implementation()
{
	if (!WeaponStateComponent.IsValid()) return false;
	return WeaponStateComponent->GetIsFiring() || bFireExtraStateHold;
}

void UNeonReticleWidgetBase::OnWeaponShoot_Implementation(UNeonShootWeaponInstance* Weapon)
{
	if (!WeaponStateComponent.IsValid()) return;
	if (!WeaponInstance.IsValid()) return;
	UNeonShootWeaponDataAsset* ShootWeaponDataAsset = Cast<UNeonShootWeaponDataAsset>(WeaponInstance->GetWeaponData());
	if (!ShootWeaponDataAsset) return;

	if (ShootWeaponDataAsset -> FireStateExtraAddTime > 0.f)
	{
		bFireExtraStateHold = true;
		FireExtraStateHoldTimer = ShootWeaponDataAsset -> FireStateExtraAddTime;
	}
	
	if (CrossHairs)
	{
		float radiusDiff = GetCrossHairIncreaseSpeed(ShootWeaponDataAsset) - GetCrossHairDecreaseSpeed(
			ShootWeaponDataAsset);
		float Radius = CrossHairs->Radius;

		Radius += radiusDiff;
		float MaxRadius = GetCrossHairMaxRadius(ShootWeaponDataAsset);
		if (Radius >= MaxRadius)
			
		{
			Radius = MaxRadius;
		}
		CrossHairs->SetRadius(Radius);
	}
}
