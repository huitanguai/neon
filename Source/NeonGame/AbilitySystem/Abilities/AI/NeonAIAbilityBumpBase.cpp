// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonAIAbilityBumpBase.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystemLog.h"
#include "AIController.h"
#include "NeonAIAbilitySettings.h"
#include "NiagaraFunctionLibrary.h"
#include "AbilitySystem/LyraAbilitySystemComponent.h"
#include "AbilitySystem/Abilities/Tasks/NeonAbilityTask_PlayMontageWaitForEvent.h"
#include "AbilitySystem/Abilities/Tasks/NeonAbilityTask_TickFunction.h"
#include "AI/NeonAILog.h"
#include "AI/Character/NeonAIController.h"
#include "AI/Component/NeonAICharacterMovementComponent.h"
#include "AI/Component/NeonAIHatredComponent.h"
#include "Base/Hit/HitReactionComponent.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "Blueprint/AIBlueprintHelperLibrary.h"
#include "Camera/CameraShakeBase.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Tools/NeonBlueprintFunctionLibrary.h"
#include "Tools/NeonLogSetting.h"

void UNeonAIAbilityBumpBase::ActivateAbility(const FGameplayAbilitySpecHandle Handle,
                                             const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,
                                             const FGameplayEventData* TriggerEventData)
{
	InitializeBumpAbility();

	if (GetNeonAIController() && GetNeonAIController()->GetAIHatredComponent())
	{
		GetNeonAIController()->GetAIHatredComponent()->GetOnHatredTargetChangeDelegate().AddDynamic(this, &ThisClass::OnTargetActorChangedCallback);
	}
	GetNeonAICharacterMovementComponent()->SetIgnoreRotationInput(true);

	
	GetWorld()->GetTimerManager().SetTimer(EndAbilityTimerHandle, this, &UNeonAIAbilityBumpBase::OnDurationTimerEnd, AbilityDuration, false);
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);
}

void UNeonAIAbilityBumpBase::EndAbility(const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,
	bool bReplicateEndAbility, bool bWasCancelled)
{
	// 版本过后打开
	// if (!IsEndAbilityValid(Handle, ActorInfo))
	// {
	// 	return;
	// }
	GetWorld()->GetTimerManager().ClearTimer(UpdateMovementParamsTimerHandle);
	GetWorld()->GetTimerManager().ClearTimer(EndAbilityTimerHandle);
	GetWorld()->GetTimerManager().ClearTimer(CameraShakeTimerHandle);

	if (IsValid(TickTask) && TickTask->IsActive())
	{
		TickTask->EndTask();
	}
	
	VisitedActors.Empty();
	GetNeonAICharacter()->SetLookAtTagEnable(true); // look at
	if (!CharacterMovement->bUseVirtualRootMotion)
	{
		CharacterMovement->bOrientRotationToMovement = false;
		GetNeonAICharacter()->bUseControllerRotationYaw = true;
	}

	// VMM不会自动终止移动，需要手动停止移动
	if (auto* NeonAICMC = GetNeonAICharacterMovementComponent())
	{
		if (NeonAICMC->bUseVirtualRootMotion)
		{
			NeonAICMC->StopMovement();
		}
	}
	
	if (GetNeonAIController() && GetNeonAIController()->GetAIHatredComponent())
	{
		GetNeonAIController()->GetAIHatredComponent()->GetOnHatredTargetChangeDelegate().RemoveAll(this);
	}

	if (auto HitReactionComponent = GetNeonAICharacter()->FindComponentByClass<UHitReactionComponent>())
	{
		if (HasAuthority(&CurrentActivationInfo))
		{
			HitReactionComponent->OnHitAnimPlayed.RemoveAll(this);
		}
	}
	GetNeonAICharacter()->GetCapsuleComponent()->OnComponentHit.RemoveAll(this);
	GetNeonAICharacterMovementComponent()->SetIgnoreRotationInput(false);
	bRotationInputIgnored = false;

	if (auto ASC = GetAbilitySystemComponentFromActorInfo())
	{
		ASC->RemoveLooseGameplayTags(AnimBlockTags);
	}
	
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

void UNeonAIAbilityBumpBase::OnGiveAbility(const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilitySpec& Spec)
{
	
	Super::OnGiveAbility(ActorInfo, Spec);
}

bool UNeonAIAbilityBumpBase::CanActivateAbility(const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo, const FGameplayTagContainer* SourceTags,
	const FGameplayTagContainer* TargetTags, FGameplayTagContainer* OptionalRelevantTags) const
{
	if (CheckAroundWall(ActorInfo->AvatarActor.Get()))
	{
		//怪物前方有墙时 技能释放失败
		return false;
	}
	return Super::CanActivateAbility(Handle, ActorInfo, SourceTags, TargetTags, OptionalRelevantTags);
}

bool UNeonAIAbilityBumpBase::CheckAroundWall(AActor* Self) const
{
	//模拟前行
	if (ANeonAICharacter* Character = Cast<ANeonAICharacter>(Self))
	{
		float HalfHeight = Character->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
		float Radius = Character->GetCapsuleComponent()->GetScaledCapsuleRadius();
		FHitResult HitResult;
		FVector EndLocation = Character->GetActorLocation() + Character->GetActorForwardVector() * (MaxSimulationIterations * IterationDist);
		if (!UKismetSystemLibrary::CapsuleTraceSingleForObjects(this, Character->GetActorLocation(), EndLocation, Radius, HalfHeight, WallCollisionType, false, {Self}, DebugType, HitResult, true))
		{
			//前方MaxSimulationIterations * IterationDist 距离内 是平地或者下坡
			return false;
		}

		//前方 MaxSimulationIterations * IterationDist 距离内 存在碰撞 计算步高和斜坡
		FVector Forward = Character->GetActorForwardVector();
		FVector LastLocation = Character->GetActorLocation();
		float MaxStepHeight = Character->GetCharacterMovement()->MaxStepHeight;
		
		//检测改为 整个检测距离分为 MaxSimulationIterations段去做检测
		for (int32 Index = 1; Index <= MaxSimulationIterations; ++Index)
		{
			EndLocation = LastLocation + Forward * IterationDist;
			if (UKismetSystemLibrary::CapsuleTraceSingleForObjects(this, LastLocation, EndLocation, Radius, HalfHeight, WallCollisionType, false, {Self}, DebugType, HitResult, true))
			{
				//当前分段检测中  前方有碰撞 或上坡
				float CurStep = HitResult.ImpactPoint.Z - (EndLocation.Z - HalfHeight);
				if (CurStep > MaxStepHeight)
				{
					//超越步高
					NEON_UE_LOG(this, LogNeonAI, Log, TEXT("%s, 冲刺技能释放失败 前方预测的最近的最大步高%f"), *GetNameSafe(GetNeonAICharacter()), CurStep);
					return true;
				}

				//未超越步高 调整预测起始点的Z轴
				LastLocation = EndLocation;
				LastLocation.Z = HitResult.ImpactPoint.Z + HalfHeight;

				
				if (UKismetSystemLibrary::CapsuleTraceSingleForObjects(this, {LastLocation.X, LastLocation.Y, LastLocation.Z + 100.0f}, {LastLocation.X, LastLocation.Y, LastLocation.Z - 100.0f}, Radius, HalfHeight, WallCollisionType, false, {Self}, DebugType, HitResult, true))
				{
					float CrossValue = FVector::DotProduct(Forward, HitResult.ImpactNormal);
					float Radians = FMath::Acos(CrossValue);
					float Angle = FMath::RadiansToDegrees(Radians);
				
					Angle = 90.0f - (180.0f - Angle);
					if (Angle > LimitAngle)
					{
						//超越坡度
						NEON_UE_LOG(this, LogNeonAI, Log, TEXT("%s, 冲刺技能释放失败, 前方预测的坡度为%f"), *GetNameSafe(GetNeonAICharacter()), Angle);
						return true;
					}
				}
			}
			else
			{
				//当前分段检测中  前方为平地或下坡 不触发步高检测 仅调整预测起始点的Z轴
				if (UKismetSystemLibrary::LineTraceSingleForObjects(this, EndLocation, {EndLocation.X, EndLocation.Y, EndLocation.Z - 2 * HalfHeight}, WallCollisionType, false, {Self}, DebugType, HitResult, true))
				{
					LastLocation = EndLocation;
					LastLocation.Z = HitResult.ImpactPoint.Z + HalfHeight;
				}
			}
		}
		return false;
	}
	return true;
}

void UNeonAIAbilityBumpBase::InitializeBumpAbility()
{
	if (!GetNeonAICharacter())
	{
		K2_EndAbility();
		return;
	}
	// Initialize Parameter
	bHasToChase = false;
	CurrentState = EBumpState::Chasing;
	CharacterMovement = Cast<UNeonCharacterMovementComponentBase>(GetNeonAICharacter()->GetCharacterMovement());	
	GetNeonAICharacter()->SetLookAtTagEnable(false); // look at
	if (IsValid(CharacterMovement))
	{
		CurrentRotationRate = BumpRotationRate;

		if (!CharacterMovement->bUseVirtualRootMotion)
		{
			// Set rotation with respect to direction with rotation rate applied
			CharacterMovement->bOrientRotationToMovement = true;
			GetNeonAICharacter()->bUseControllerRotationYaw = false;
		}
	}

	// Get Target Actor in case focus actor is not set
	auto BlackboardComp = GetNeonAIController()->GetBlackboardComponent();
	if (BlackboardComp->GetKeyID(TargetActorName) != FBlackboard::InvalidKey)
	{
		TargetActor = Cast<AActor>(BlackboardComp->GetValueAsObject(TargetActorName));
	}
	
	if (!TargetActor.IsValid())
	{
		K2_EndAbility();
		return;
	}
	
	if (!GetNeonAICharacter()->IsAlive())
	{
		K2_EndAbility();
		return;
	}
	
	auto MontageTask = PlayMontage(StartAnimMontages, "Start");
	if (!MontageTask)
	{
		// 增加逻辑：如果开始动画没有配置会继续执行技能
		OnStartMontageBlendOut(FGameplayTag(), FGameplayEventData());
		return;
	}
	MontageTask->OnCompleted.AddDynamic(this, &UNeonAIAbilityBumpBase::OnStartMontageBlendOut);
	MontageTask->OnBlendOut.AddDynamic(this, &UNeonAIAbilityBumpBase::OnStartMontageBlendOut);
	MontageTask->EventReceived.AddDynamic(this, &UNeonAIAbilityBumpBase::OnEventReceivedCallback);
	//用撞到东西的逻辑来判断：
	bHasHitWall = false;
	if (HitReactMontages.Num())
	{
		GetNeonAICharacter()->GetCapsuleComponent()->OnComponentHit.AddUniqueDynamic(this, &ThisClass::OnAICharacterHitSth);
	}

	// Hit animation
	if (auto HitReactionComponent = GetNeonAICharacter()->FindComponentByClass<UHitReactionComponent>())
	{
		if (HasAuthority(&CurrentActivationInfo))
		{
			HitReactionComponent->OnHitAnimPlayed.AddUniqueDynamic(this, &ThisClass::OnHitAnimPlayedCallback);
		}
	}
	
}

void UNeonAIAbilityBumpBase::OnStartMontageBlendOut(const FGameplayTag EventTag, const FGameplayEventData EventData)
{
	GetWorld()->GetTimerManager().SetTimer(UpdateMovementParamsTimerHandle, this, &UNeonAIAbilityBumpBase::UpdateBumpMovementParams, MovementParamsUpdateRate, true, 0);

	// Camera shake, should be placed in the montage
	if (IsValid(CameraShakeClass))
	{
		GetWorld()->GetTimerManager().SetTimer(
			CameraShakeTimerHandle,
			[this]() {
				UGameplayStatics::PlayWorldCameraShake(this, CameraShakeClass, GetAvatarActorFromActorInfo()->GetActorLocation(), InnerRadius, OuterRadius, Falloff);
			},
			CameraShakeTimeInterval,
			true,
			0.0f  
		);
	}	
	
	TickDelegate.BindDynamic(this, &UNeonAIAbilityBumpBase::TickMovement);
	TickTask = UNeonAbilityTask_TickFunction::CreateTickFunctionTask(
		this,
		FName("BumpMovement"),
		MoveTemp(TickDelegate)
		);
    
	TickTask->ReadyForActivation();

	PlayMontage(RunAnimMontages, "Run");
}

void UNeonAIAbilityBumpBase::EndAbilityCallback(const FGameplayTag EventTag, const FGameplayEventData EventData)
{
	K2_EndAbility();
}

void UNeonAIAbilityBumpBase::UpdateBumpMovementParams()
{
	// Check for collision
	
	PerformCollisionCheck();
	CheckObstacle();
	if (!TargetActor.IsValid())
	{
		return;
	}
	
	FVector TargetDirection = TargetActor->GetActorLocation() - GetAvatarActorFromActorInfo()->GetActorLocation();
	
	if (CurrentState == EBumpState::Chasing)
	{
		if (TargetDirection.Size() <= NearTargetDistance)
		{
			// 进入到玩家范围内，播放攻击动画，在EventReceived回调里控制旋转速度
			CurrentState = EBumpState::NearTarget;
			CurrentRotationRate = NearTargetRotationRate;
			// Attack Montage
			if (const auto MontageTask = PlayMontage(AttackAnimMontages, "Attack"))
			{
				MontageTask->EventReceived.AddUniqueDynamic(this, &ThisClass::OnEventReceivedCallback);
			}
		}
	}

	else if (CurrentState == EBumpState::NearTarget)
	{
		float DotForward = FVector::DotProduct(GetAvatarActorFromActorInfo()->GetActorForwardVector(), TargetDirection.GetSafeNormal());
		if (DotForward <= -0.1f) // 已越过
		{
			CurrentState = EBumpState::PassedTarget;
			CurrentRotationRate = PassTargetRotationRate;
			
			UE_LOG(LogAbilitySystem, Log, TEXT("AI 已越过目标，进入 PassedTarget 状态"));

			if (AttackAnimMontages.Num() == 0)
			{
				//如果没有攻击动画  直接走时间End流程
				GetWorld()->GetTimerManager().ClearTimer(EndAbilityTimerHandle);
				GetWorld()->GetTimerManager().SetTimer(PassTargetTimerHandle, this, &UNeonAIAbilityBumpBase::OnPassTargetTimerEnd, PassTargetAbilityDuration, false);
			}
		}
	}

	else if (CurrentState == EBumpState::PassedTarget)
	{
		// 朝向判定
		const float CosAngle = FVector::DotProduct(GetAvatarActorFromActorInfo()->GetActorForwardVector(), TargetDirection.GetSafeNormal());
		const float Radians = FMath::Acos(CosAngle);
		const float Angle = FMath::RadiansToDegrees(Radians);

		float DistToTarget = FVector::Dist2D(TargetActor->GetActorLocation(), GetAvatarActorFromActorInfo()->GetActorLocation());
		
		if (Angle <= FacingThresholdDeg && DistToTarget >= MinResetDistance && !bHasToChase)
		{
			UE_LOG(LogAbilitySystem, Log, TEXT("Re-engaging bump skill"));
			
			// Reset Timer
			GetWorld()->GetTimerManager().ClearTimer(PassTargetTimerHandle);
			GetWorld()->GetTimerManager().SetTimer(EndAbilityTimerHandle, this, &UNeonAIAbilityBumpBase::OnDurationTimerEnd, AbilityDuration, false);
			
			// 恢复追击状态，重置技能状态
			bHasToChase = true;
			CurrentState = EBumpState::Chasing;
			CurrentRotationRate = BumpRotationRate;
			VisitedActors.Empty();
		}
	}
}

void UNeonAIAbilityBumpBase::OnReceivedAttackHitEvent(FGameplayTag EventTag, const FGameplayEventData& EventData)
{
	FHitResult HitResult = UAbilitySystemBlueprintLibrary::GetHitResultFromTargetData(EventData.TargetData, 0);

	if (AActor* Target = const_cast<AActor*>(EventData.Target.Get()); CommonDamageConfig.DamageTypeTag.IsValid() && Target != nullptr)
	{
		FNeonUnifiedDamageConfig NewCommonDamageConfig = CommonDamageConfig;
		NewCommonDamageConfig.Damage = MeleeDamage;
		FNeonDamageResult DamageResult = ApplyPointDamageToTarget(Target, NewCommonDamageConfig, HitResult);
	}
}

void UNeonAIAbilityBumpBase::PerformCollisionCheck()
{
	if (CurrentState == EBumpState::Ending)
	{
		return;
	}
	AActor* OwnerActor = GetNeonAICharacter();
	const FVector ActorLocation = OwnerActor->GetActorLocation();
	const FRotator ActorRotation = OwnerActor->GetActorRotation();
	
	FVector WorldOffset = ActorRotation.RotateVector(CapsuleLocationOffset);

	FVector Start = ActorLocation + WorldOffset + OwnerActor->GetActorForwardVector();
	
	const FVector End = Start + OwnerActor->GetActorForwardVector() * CollisionForwardDistance;

	FRotator CollisionRotation = ActorRotation + CapsuleRotationOffset;
	
	FCollisionQueryParams QueryParams;
	QueryParams.AddIgnoredActor(GetNeonAICharacter());
	QueryParams.AddIgnoredActors(VisitedActors);
	QueryParams.bTraceComplex = false;
	QueryParams.bReturnPhysicalMaterial = false;
	
#if WITH_EDITOR
	if (bShowDebug)
	{
		DrawDebugCapsule(
			GetWorld(),
			Start,
			CapsuleHalfHeight,
			CapsuleRadius,
			FQuat(CollisionRotation),
			FColor::Blue,
			false,
			MovementParamsUpdateRate
		);

		// 终点胶囊
		DrawDebugCapsule(
			GetWorld(),
			End,
			CapsuleHalfHeight,
			CapsuleRadius,
			FQuat(CollisionRotation),
			FColor::Red,
			false,
			MovementParamsUpdateRate
		);
	}

#endif
	
	TArray<FHitResult> OutHitResults;

	
	bool bHit = GetWorld()->SweepMultiByChannel(
		OutHitResults,
		Start,
		End,
		FQuat(CollisionRotation),
		UNeonBlueprintFunctionLibrary::DetermineBulletCollisionChannel(QueryParams, false),
		FCollisionShape::MakeCapsule(CapsuleRadius, CapsuleHalfHeight),
		QueryParams
	);

	if (bHit)
	{
		// Else: Filter duplicate actors
		TSet<AActor*> UniqueActors;
		TArray<FHitResult> FilteredHits;
		for (const FHitResult& Hit : OutHitResults)
		{
			AActor* HitActor = Hit.GetActor();
			if (HitActor && Hit.Component.IsValid() && !UniqueActors.Contains(HitActor))
			{
				UniqueActors.Add(Hit.GetActor());
				FilteredHits.Add(Hit);
			}
		}

		
		for (FHitResult& Hit : FilteredHits)
		{
			if (AActor* HitActor = Hit.GetActor())
			{
				VisitedActors.Add(HitActor);
				// 伤害和击飞流程
				if (auto Character = Cast<ACharacter>(HitActor))
				{
					if (auto AIChar = Cast<ANeonAICharacter>(HitActor))
					{
						if (CanHitFlyMonsterSizeTypes.Contains(AIChar->GetMonsterSizeType()))
						{
							FVector HitImpulse = HitImpulseXY * (Character->GetActorLocation() - Start).GetSafeNormal();
							HitImpulse.Z = HitImpulseZ;
							// Apply impulse
							Character->LaunchCharacter(HitImpulse, true, false);
						}
					}
					// 只有角色调整
					else
					{
						if (UCapsuleComponent* Capsule = Character->GetCapsuleComponent())
						{
							FVector Location = Character->GetActorLocation();
							if (Hit.Location.Z > Location.Z)
							{
								//冲撞位置固定在玩家中心以下
								Hit.Location.Z = Location.Z;
							}
						}
						CommonDamageConfig.CommonDamageInfo.bUseCustomHitDirection = bUseCustomHitDirection;
						CommonDamageConfig.CommonDamageInfo.CustomHitDirection = CustomHitDirection;
					}
					
					ApplyPointDamageToTarget(Character, CommonDamageConfig, Hit);
					// TODO Debug
					/*FVector HitImpulse = HitImpulseZ * (Character->GetActorLocation() - Start).GetSafeNormal();
					HitImpulse.X = 0;
					HitImpulse.Y = 0;
					Character->LaunchCharacter(HitImpulse, true, false);*/
				}
			}
		}
	}
}

void UNeonAIAbilityBumpBase::CheckObstacle()
{
	// 穿越监测点
	if (CurrentState == EBumpState::Ending)
	{
		return;
	}

	//@FZJ:感觉降速播放打断动画的逻辑不是很对所以注释了。
	//有些地形未按照规范化 比如墙的碰撞用的Ground.. 会判定未撞墙 速度判定作为保底
	FVector Velocity = GetNeonAICharacter()->GetVelocity();
	if (Velocity.Size() <= Speed * CharacterMovement->TargetSpeedRatio || bHasHitWall)
	{
		HandleAbilityEndWithMontage(HitReactMontages);
		CharacterMovement->StopMovementImmediately();
	}
}

void UNeonAIAbilityBumpBase::OnAICharacterHitSth(UPrimitiveComponent* HitComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit)
{
	if (!OtherComp)
	{
		return;
	}
	if (HitWallCollisions.Contains(OtherComp->GetCollisionObjectType()))
	{
		const FVector ImpactPoint = Hit.ImpactPoint;
		const FVector ImpactNormal = Hit.ImpactNormal;
		const FVector Forward = GetNeonAICharacter()->GetActorForwardVector();
		const float ForwardDotNormal = FVector::DotProduct(Forward, ImpactNormal);
		bHasHitWall = FMath::Abs(ForwardDotNormal) > FMath::Cos(FMath::DegreesToRadians(HitWallMinAngle));
		if (bHasHitWall)
		{
			NEON_UE_LOG(this, LogNeonAI, Log, TEXT("%s, 冲刺技能撞到的Component为%s, 撞击的Actor为%s, 自身撞击的HitComponent为%s"), *GetNameSafe(GetNeonAICharacter()), *OtherComp->GetName(), *UKismetSystemLibrary::GetDisplayName(OtherActor), *HitComponent->GetName());
		}
	}
}

void UNeonAIAbilityBumpBase::OnPassTargetTimerEnd()
{
	HandleAbilityEndWithMontage(StopAnimMontages);
}

void UNeonAIAbilityBumpBase::OnDurationTimerEnd()
{
	HandleAbilityEndWithMontage(StopAnimMontages);
}

void UNeonAIAbilityBumpBase::OnTargetActorChangedCallback(const FNeonAIHatredTargetRuntimeData& OldTarget,
                                                          const FNeonAIHatredTargetRuntimeData& NewTarget)
{
	TargetActor = NewTarget.TargetActor;
}

void UNeonAIAbilityBumpBase::OnEventReceivedCallback(const FGameplayTag EventTag,
	const FGameplayEventData EventData)
{
	if (EventTag == AttackEventTag)
	{
		// 开始动画
		if (CurrentState == EBumpState::Chasing)
		{
			if (auto ASC = GetAbilitySystemComponentFromActorInfo())
			{
				ASC->AddLooseGameplayTags(AnimBlockTags);
			}
		}
		else if (CurrentState == EBumpState::PassedTarget)
		{
			GetWorld()->GetTimerManager().ClearTimer(EndAbilityTimerHandle);
			if (!GetWorld()->GetTimerManager().IsTimerActive(PassTargetTimerHandle))
			{
				GetWorld()->GetTimerManager().SetTimer(PassTargetTimerHandle, this, &UNeonAIAbilityBumpBase::OnPassTargetTimerEnd, PassTargetAbilityDuration, false);
			}
		}
	}

	// MeleeTraceComponent Event
	if (UNeonAIAbilitySettings::Get()->AttackHitEventTags.HasTag(EventTag))
	{
		OnReceivedAttackHitEvent(EventTag, EventData);
	}
}

UNeonAbilityTask_PlayMontageWaitForEvent* UNeonAIAbilityBumpBase::PlayMontage(TArray<TObjectPtr<UAnimMontage>>& MontageArray,
                                                  const FName& MontageName)
{
	if (MontageArray.Num() == 0)
	{
		return nullptr; // 没有动画
	}

	int32 RandomIndex = FMath::RandRange(0, MontageArray.Num() - 1);
	UAnimMontage* SelectedMontage = MontageArray[RandomIndex];

	if (!IsValid(SelectedMontage))
	{
		return nullptr;
	}

	auto MontageTask = UNeonAbilityTask_PlayMontageWaitForEvent::PlayMontageAndWaitForEvent(
		this,
		MontageName,
		SelectedMontage,
		FGameplayTagContainer()
	);

	if (MontageTask)
	{
		MontageTask->ReadyForActivation();
	}
	return MontageTask;
}

void UNeonAIAbilityBumpBase::TickMovement(float DeltaTime)
{
	
	if (TargetActor.IsValid())
	{
		// 目标方向（忽略Z）
		FVector TargetDirection = (TargetActor->GetActorLocation() - GetAvatarActorFromActorInfo()->GetActorLocation());
		TargetDirection.Normalize();

		FRotator CurrentRot = GetNeonAICharacter()->GetActorRotation();
		FRotator TargetRot = TargetDirection.Rotation();

		// 只改Yaw，不动Pitch和Roll
		// 先保存调用前的值
		float OldYaw = CurrentRot.Yaw;

		// 保存旋转速率的 Yaw
		float RotationRateYaw = CurrentRotationRate.Yaw;
		// 调用 FixedTurn 更新 CurrentRot.Yaw
		CurrentRot.Yaw = FMath::FixedTurn(OldYaw, TargetRot.Yaw, RotationRateYaw * DeltaTime);

		// 屏幕打印所有信息
		/*GEngine->AddOnScreenDebugMessage(
			0,
			0.f,
			FColor::Yellow,
			FString::Printf(
				TEXT("OldYaw=%.2f | NewYaw=%.2f | TargetYaw=%.2f | RateYaw=%.2f"),
				OldYaw,
				CurrentRot.Yaw,
				TargetRot.Yaw,
				RotationRateYaw
			)
		);

		UE_LOG(LogTemp, Log, TEXT("OldYaw=%.2f | NewYaw=%.2f | TargetYaw=%.2f | RateYaw=%.2f"),
			OldYaw,
			CurrentRot.Yaw,
			TargetRot.Yaw,
			RotationRateYaw
		);*/
		
		GetNeonAICharacter()->SetActorRotation(CurrentRot);
	}
}

void UNeonAIAbilityBumpBase::HandleAbilityEndWithMontage(TArray<TObjectPtr<UAnimMontage>>& MontageArray)
{
	// Trigger end anim once
	if (CurrentState != EBumpState::Ending)
	{
		CurrentState = EBumpState::Ending;

		auto MontageTask = PlayMontage(MontageArray, "EndMontage");

		// Animation Invalid
		if (!MontageTask)
		{
			K2_EndAbility();
			return;
		}

		MontageTask->OnCompleted.AddUniqueDynamic(this, &UNeonAIAbilityBumpBase::EndAbilityCallback);
		MontageTask->OnBlendOut.AddUniqueDynamic(this, &UNeonAIAbilityBumpBase::EndAbilityCallback);
		MontageTask->OnCancelled.AddUniqueDynamic(this, &UNeonAIAbilityBumpBase::EndAbilityCallback);
		MontageTask->OnInterrupted.AddUniqueDynamic(this, &UNeonAIAbilityBumpBase::EndAbilityCallback);
		GetNeonAICharacter()->GetCapsuleComponent()->OnComponentHit.RemoveAll(this);

		if (IsValid(TickTask))
		{
			TickTask->EndTask();
		}
	}
}

void UNeonAIAbilityBumpBase::OnHitAnimPlayedCallback(const FHitAnimPlayedInfo& HitAnimPlayedInfo)
{
	if (HitAnimPlayedInfo.HitLevel >= MinHitLevel)
	{
		EndAbilityCallback(FGameplayTag(),  FGameplayEventData());
	}
}