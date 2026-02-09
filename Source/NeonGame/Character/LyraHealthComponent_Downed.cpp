// Copyright Epic Games, Inc. All Rights Reserved.

#include "Character/LyraHealthComponent.h"

#include "AbilitySystem/LyraAbilitySystemComponent.h"
#include "AbilitySystem/Attributes/LyraHealthSet.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "GameplayEffectExtension.h"
#include "LyraGameplayTags.h"
#include "Player/LyraPlayerController.h"
#include "System/NeonDownedGlobalSettings.h"
#include "System/NeonDownedSettings.h"
#include "Math/NumericLimits.h"

void ULyraHealthComponent::HandleDownedHealthChanged(AActor* DamageInstigator, AActor* DamageCauser, const FGameplayEffectSpec* DamageEffectSpec, float DamageMagnitude, float OldValue, float NewValue)
{
	// 可扩展 UI 更新或日志
}

void ULyraHealthComponent::HandleOutOfDownedHealth(AActor* DamageInstigator, AActor* DamageCauser, const FGameplayEffectSpec* DamageEffectSpec, float DamageMagnitude, float OldValue, float NewValue)
{
#if WITH_SERVER_CODE
	if (AbilitySystemComponent)
	{
		ExitDownedState();

		// 触发原有死亡流程
		FGameplayEventData Payload;
		Payload.EventTag = LyraGameplayTags::GameplayEvent_Death;
		Payload.Instigator = DamageInstigator;
		Payload.Target = AbilitySystemComponent->GetAvatarActor();
		Payload.OptionalObject = DamageEffectSpec ? DamageEffectSpec->Def : nullptr;
		Payload.ContextHandle = DamageEffectSpec ? DamageEffectSpec->GetEffectContext() : FGameplayEffectContextHandle();
		Payload.InstigatorTags = DamageEffectSpec ? *DamageEffectSpec->CapturedSourceTags.GetAggregatedTags() : FGameplayTagContainer();
		Payload.TargetTags = DamageEffectSpec ? *DamageEffectSpec->CapturedTargetTags.GetAggregatedTags() : FGameplayTagContainer();
		Payload.TargetTags.AddTag(LyraGameplayTags::Status_Downed);
		Payload.EventMagnitude = DamageMagnitude;

		FScopedPredictionWindow NewScopedWindow(AbilitySystemComponent, true);
		AbilitySystemComponent->HandleGameplayEvent(Payload.EventTag, &Payload);
	}
#endif
}

void ULyraHealthComponent::EnterDownedState(AActor* DamageInstigator, const FGameplayEffectSpec* DamageEffectSpec, float DamageMagnitude)
{
	if (!AbilitySystemComponent || !HealthSet)
		return;

	bIsDowned = true;
	RemainingDownCount = FMath::Max(0, RemainingDownCount - 1);

	UE_LOG(LogNeonDowned, Log, TEXT("%s EnterDownedState RemainingDownCount:%d"), *GetNameSafe(GetOwner()), RemainingDownCount);

	// 重置倒地生命值到最大（使用全局设置覆盖）
	const UNeonDownedSettings* DownedSettings = UNeonDownedGlobalSettings::Get()->DownedSettingsAsset.LoadSynchronous();
	const float MaxDownedHP = DownedSettings ? DownedSettings->MaxDownedHealth : HealthSet->GetMaxDownedHealth();
	ULyraAbilitySystemComponent* ASC = AbilitySystemComponent;
	ASC->ApplyModToAttribute(ULyraHealthSet::GetMaxDownedHealthAttribute(), EGameplayModOp::Override, MaxDownedHP);
	ASC->ApplyModToAttribute(ULyraHealthSet::GetDownedHealthAttribute(), EGameplayModOp::Override, MaxDownedHP);

	InitializeGiveUpDownedEnergyFromSettings();
	bGiveUpDownedConsuming = false;
	OnDownedStarted.Broadcast(this);
	UE_LOG(LogNeonDowned, Log, TEXT("%s DownedStarted"), *GetNameSafe(GetOwner()));

	// 广播倒地事件，触发倒地GA
	{
		FGameplayEventData Payload;
		Payload.EventTag = FGameplayTag::RequestGameplayTag(FName("TriggerTag.Hero.Alive.Active.Downed"));
		Payload.Instigator = DamageInstigator;
		Payload.Target = AbilitySystemComponent->GetAvatarActor();
		Payload.OptionalObject = DamageEffectSpec ? DamageEffectSpec->Def : nullptr;
		Payload.ContextHandle = DamageEffectSpec ? DamageEffectSpec->GetEffectContext() : FGameplayEffectContextHandle();
		Payload.InstigatorTags = DamageEffectSpec ? *DamageEffectSpec->CapturedSourceTags.GetAggregatedTags() : FGameplayTagContainer();
		Payload.TargetTags = DamageEffectSpec ? *DamageEffectSpec->CapturedTargetTags.GetAggregatedTags() : FGameplayTagContainer();
		Payload.EventMagnitude = DamageMagnitude;

		FScopedPredictionWindow NewScopedWindow(AbilitySystemComponent, true);
		AbilitySystemComponent->HandleGameplayEvent(Payload.EventTag, &Payload);
	}

	bRescueInProgress = false;

	if (GetOwner() && GetOwner()->HasAuthority())
	{
		if (ACharacter* SelfChar = Cast<ACharacter>(GetOwner()))
		{
			if (ALyraPlayerController* PC = Cast<ALyraPlayerController>(SelfChar->GetController()))
			{
				PC->ServerOnNetCleanupDelegate.AddDynamic(this, &ULyraHealthComponent::OnServerNetCleanup);
			}
		}
	}
	if (IsNetMode(NM_Standalone))
	{
		OnRep_IsDowned(!bIsDowned);
	}
}

void ULyraHealthComponent::ExitDownedState()
{
	if (!AbilitySystemComponent)
		return;

	if (GetOwner() && GetOwner()->HasAuthority())
	{
		if (ACharacter* SelfChar = Cast<ACharacter>(GetOwner()))
		{
			if (USkeletalMeshComponent* Mesh = SelfChar->GetMesh())
			{
				if (UCapsuleComponent* Capsule = SelfChar->GetCapsuleComponent())
				{
					if (Mesh->GetAttachParent() != Capsule)
					{
						MulticastEndRescueDrag();
					}
				}
			}
		}
	}

	bIsDowned = false;

	bRescueInProgress = false;
	RescuePercent = 0.0f;

	UE_LOG(LogNeonDowned, Log, TEXT("%s ExitDownedState"), *GetNameSafe(GetOwner()));

	// 广播倒地结束（服务器）
	OnDownedEnded.Broadcast(this);
	UE_LOG(LogNeonDowned, Log, TEXT("%s DownedEnded"), *GetNameSafe(GetOwner()));

	if (GetOwner() && GetOwner()->HasAuthority())
	{
		if (ACharacter* SelfChar = Cast<ACharacter>(GetOwner()))
		{
			if (ALyraPlayerController* PC = Cast<ALyraPlayerController>(SelfChar->GetController()))
			{
				PC->ServerOnNetCleanupDelegate.RemoveAll(this);
			}
		}
	}
}

void ULyraHealthComponent::TickDownedDecay(float DeltaTime)
{
	if (!AbilitySystemComponent || !HealthSet)
		return;

	const UNeonDownedSettings* DownedSettingsTick = UNeonDownedGlobalSettings::Get()->DownedSettingsAsset.LoadSynchronous();
	const float DecayRate = DownedSettingsTick ? DownedSettingsTick->DownedHealthDecayRate : 1.f;
	AbilitySystemComponent->ApplyModToAttribute(ULyraHealthSet::GetDownedHealthAttribute(), EGameplayModOp::Additive, -(DecayRate * DeltaTime));
}

void ULyraHealthComponent::ServerFinishRescue()
{
	RescuePercent = 0.0f;
	bPauseDownedDecay = false;

	UE_LOG(LogNeonDowned, Log, TEXT("%s ServerFinishRescue"), *GetNameSafe(GetOwner()));

	MulticastEndRescueDrag();

	// Exit downed state and clear tag
	ExitDownedState();
	const UNeonDownedSettings* Settings = UNeonDownedGlobalSettings::Get()->DownedSettingsAsset.LoadSynchronous();
	const float HealAmount = Settings ? FMath::Max(10.0f, Settings->RescueHealAmount) : 10.0f;
	if (AbilitySystemComponent && HealAmount > 0.0f)
	{
		AbilitySystemComponent->ApplyModToAttribute(ULyraHealthSet::GetHealthAttribute(), EGameplayModOp::Additive, HealAmount);
	}
}

void ULyraHealthComponent::ServerStartRescue_Implementation()
{
#if WITH_SERVER_CODE
	bPauseDownedDecay = true;
	RescuePercent = 0.0f;
	bRescueInProgress = true;
#endif
	UE_LOG(LogNeonDowned, Log, TEXT("%s ServerStartRescue"), *GetNameSafe(GetOwner()));
}

void ULyraHealthComponent::ServerStopRescue_Implementation()
{
#if WITH_SERVER_CODE
	bPauseDownedDecay = false;
	RescuePercent = 0.0f;
	bRescueInProgress = false;
#endif
	UE_LOG(LogNeonDowned, Log, TEXT("%s ServerStopRescue"), *GetNameSafe(GetOwner()));
}

void ULyraHealthComponent::TickRescueProgress(float DeltaTime)
{
#if WITH_SERVER_CODE
	const UNeonDownedSettings* Settings = UNeonDownedGlobalSettings::Get()->DownedSettingsAsset.LoadSynchronous();
	const float ConfigHoldSeconds = Settings ? FMath::Max(0.0f, Settings->RescueHoldSeconds) : 3.0f;

	if (ConfigHoldSeconds <= 0.0f)
	{
		ServerFinishRescue();
		bRescueInProgress = false;
		UE_LOG(LogNeonDowned, Warning, TEXT("%s RescueHoldSeconds<=0"), *GetNameSafe(GetOwner()));
		return;
	}

	RescuePercent = FMath::Clamp(RescuePercent + (DeltaTime / ConfigHoldSeconds), 0.0f, 1.0f);
	if (RescuePercent >= 1.0f)
	{
		ServerFinishRescue();
		bRescueInProgress = false;
		UE_LOG(LogNeonDowned, Log, TEXT("%s RescuePercent>=1 finished"), *GetNameSafe(GetOwner()));
	}
#endif
}

void ULyraHealthComponent::ServerRequestStartRescue_Implementation(AActor* TargetActor)
{
#if WITH_SERVER_CODE
	UWorld* World = GetWorld();
	if (!World) return;

	ACharacter* SelfChar = Cast<ACharacter>(GetOwner());
	ACharacter* TargetChar = Cast<ACharacter>(TargetActor);
	if (!SelfChar || !TargetChar) return;
	UE_LOG(LogNeonDowned, Log, TEXT("%s RequestStartRescue -> %s"), *GetNameSafe(SelfChar), *GetNameSafe(TargetChar));

	ULyraHealthComponent* TargetHC = ULyraHealthComponent::FindHealthComponent(TargetChar);
	if (!TargetHC || !TargetHC->IsDowned()) return;

	// 通过服务器调用目标上的开始救援（本地函数执行于服务器）
	TargetHC->ServerStartRescue();
	TargetHC->MulticastBeginRescueDrag(SelfChar);
#endif
}

void ULyraHealthComponent::ServerRequestStopRescue_Implementation(AActor* TargetActor)
{
#if WITH_SERVER_CODE
	ACharacter* TargetChar = Cast<ACharacter>(TargetActor);
	if (!TargetChar) return;
	ULyraHealthComponent* TargetHC = ULyraHealthComponent::FindHealthComponent(TargetChar);
	if (!TargetHC) return;
	UE_LOG(LogNeonDowned, Log, TEXT("%s RequestStopRescue -> %s"), *GetNameSafe(GetOwner()), *GetNameSafe(TargetChar));
	TargetHC->MulticastEndRescueDrag();
	TargetHC->ServerStopRescue();
#endif
}

void ULyraHealthComponent::ServerRequestSetRescueDragMoving_Implementation(AActor* TargetActor, bool bMoving)
{
#if WITH_SERVER_CODE
	ACharacter* SelfChar = Cast<ACharacter>(GetOwner());
	ACharacter* TargetChar = Cast<ACharacter>(TargetActor);
	if (!SelfChar || !TargetChar)
	{
		return;
	}

	ULyraHealthComponent* TargetHC = ULyraHealthComponent::FindHealthComponent(TargetChar);
	if (!TargetHC || !TargetHC->IsDowned())
	{
		return;
	}

	TargetHC->MulticastRescueDragMoving(SelfChar, bMoving);
#endif
}

void ULyraHealthComponent::MulticastBeginRescueDrag_Implementation(AActor* RescuerActor)
{
	// self指被救的
	ACharacter* SelfChar = Cast<ACharacter>(GetOwner());
	if (!SelfChar || !RescuerActor)
	{
		return;
	}

	OnRescueDragStarted.Broadcast(RescuerActor);
	RescueDragRescuerActor = RescuerActor;

	USkeletalMeshComponent* Mesh = SelfChar->GetMesh();
	UCapsuleComponent* Capsule = SelfChar->GetCapsuleComponent();
	if (!Mesh || !Capsule)
	{
		return;
	}

	if (UCapsuleComponent* RescuerCapsule = RescuerActor->FindComponentByClass<UCapsuleComponent>())
	{
		RescuerCapsule->IgnoreActorWhenMoving(SelfChar, true);
		Capsule->IgnoreActorWhenMoving(RescuerActor, true);
	}

	if (UCharacterMovementComponent* MovementComponent = SelfChar->GetCharacterMovement())
	{
		MovementComponent->SetMovementMode(MOVE_None);
		MovementComponent->NetworkSmoothingMode = ENetworkSmoothingMode::Disabled;
		MovementComponent->bIgnoreClientMovementErrorChecksAndCorrection = true;
	}

	Capsule->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	Mesh->DetachFromComponent(FDetachmentTransformRules::KeepWorldTransform);

	const FQuat RescuerRotation = RescuerActor->GetActorRotation().Quaternion();

	// 获取角色的旋转偏移
	const FQuat BaseRotationOffset = SelfChar->GetBaseRotationOffset();

	// 先用Rescuer的旋转，再加上角色的旋转偏移
	FQuat DesiredRotation = RescuerRotation * BaseRotationOffset;

	Mesh->SetWorldRotation(DesiredRotation);

	if (USceneComponent* RescuerRoot = RescuerActor->GetRootComponent())
	{
		Mesh->AttachToComponent(RescuerRoot, FAttachmentTransformRules::KeepWorldTransform);
	}
}

void ULyraHealthComponent::MulticastEndRescueDrag_Implementation()
{
	ACharacter* SelfChar = Cast<ACharacter>(GetOwner());
	if (!SelfChar)
	{
		return;
	}

	AActor* RescuerActor = RescueDragRescuerActor.Get();
	OnRescueDragEnded.Broadcast(RescuerActor);

	USkeletalMeshComponent* Mesh = SelfChar->GetMesh();
	UCapsuleComponent* Capsule = SelfChar->GetCapsuleComponent();
	if (!Mesh || !Capsule)
	{
		return;
	}

	const FTransform DesiredMeshWorldTransform = Mesh->GetComponentTransform();
	const FTransform MeshOffsetTransform(SelfChar->GetBaseRotationOffset(), SelfChar->GetBaseTranslationOffset(), FVector::OneVector);
	const FTransform NewActorTransform = MeshOffsetTransform.Inverse() * DesiredMeshWorldTransform;

	Mesh->DetachFromComponent(FDetachmentTransformRules::KeepWorldTransform);
	SelfChar->SetActorLocationAndRotation(NewActorTransform.GetLocation(), NewActorTransform.GetRotation().Rotator(), false, nullptr, ETeleportType::TeleportPhysics);

	Capsule->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);

	if (RescueDragRescuerActor.IsValid())
	{
		if (UCapsuleComponent* RescuerCapsule = RescueDragRescuerActor->FindComponentByClass<UCapsuleComponent>())
		{
			RescuerCapsule->IgnoreActorWhenMoving(SelfChar, false);
			Capsule->IgnoreActorWhenMoving(RescueDragRescuerActor.Get(), false);
		}
		RescueDragRescuerActor = nullptr;
	}

	if (UCharacterMovementComponent* MovementComponent = SelfChar->GetCharacterMovement())
	{
		MovementComponent->SetMovementMode(MOVE_Walking);
		MovementComponent->NetworkSmoothingMode = ENetworkSmoothingMode::Exponential;
		MovementComponent->bIgnoreClientMovementErrorChecksAndCorrection = false;
	}

	Mesh->AttachToComponent(Capsule, FAttachmentTransformRules::KeepWorldTransform);
}

void ULyraHealthComponent::MulticastRescueDragMoving_Implementation(AActor* RescuerActor, bool bMoving)
{
	OnRescueDragMovingChanged.Broadcast(RescuerActor, bMoving);
}

void ULyraHealthComponent::InitializeGiveUpDownedEnergyFromSettings()
{
	const UNeonDownedSettings* Settings = UNeonDownedGlobalSettings::Get()->DownedSettingsAsset.LoadSynchronous();
	GiveUpDownedEnergyMax = Settings ? Settings->GiveUpDownedEnergyMax : 100.0f;
	GiveUpDownedConsumeRate = Settings ? Settings->GiveUpDownedConsumeRate : 30.0f;
	GiveUpDownedRecoveryRate = Settings ? Settings->GiveUpDownedRecoveryRate : 40.0f;
	GiveUpDownedEnergy = GiveUpDownedEnergyMax;
}

void ULyraHealthComponent::StartGiveUpDownedConsume()
{
	bGiveUpDownedConsuming = true;
	UE_LOG(LogNeonDowned, Log, TEXT("%s StartGiveUpDownedConsume"), *GetNameSafe(GetOwner()));
}

void ULyraHealthComponent::StopGiveUpDownedConsume()
{
	bGiveUpDownedConsuming = false;
	UE_LOG(LogNeonDowned, Log, TEXT("%s StopGiveUpDownedConsume"), *GetNameSafe(GetOwner()));
}

void ULyraHealthComponent::NotifyGiveUpDownedSucceededLocal()
{
	OnGiveUpDownedSucceeded.Broadcast(this);
	UE_LOG(LogNeonDowned, Log, TEXT("%s GiveUpDownedSucceededLocal"), *GetNameSafe(GetOwner()));
}

void ULyraHealthComponent::UpdateLocalRescueTarget()
{
	// 仅客户端、本地控制的角色进行搜索
	UWorld* World = GetWorld();
	if (!World || World->GetNetMode() == NM_DedicatedServer)
	{
		return;
	}

	ACharacter* SelfChar = Cast<ACharacter>(GetOwner());
	if (!SelfChar)
	{
		return;
	}

	APlayerController* PC = Cast<APlayerController>(SelfChar->GetController());
	if (!PC || !PC->IsLocalController())
	{
		return;
	}

	const UNeonDownedSettings* DownedSettings = UNeonDownedGlobalSettings::Get()->DownedSettingsAsset.LoadSynchronous();
	if (!DownedSettings)
	{
		return;
	}

	float MaxDist = FMath::Max(0.0f, DownedSettings->RescueMaxDistance);
	float MaxYawDiff = FMath::Max(0.0f, DownedSettings->RescueMaxYawDiffDegrees);

	AGameStateBase* GS = World->GetGameState();
	if (!GS)
	{
		LocalRescueTarget = nullptr;
		return;
	}

	float BestDistSq = TNumericLimits<float>::Max();
	ULyraHealthComponent* BestHC = nullptr;

	const FVector SelfLoc = SelfChar->GetActorLocation();
	const float SelfYaw = SelfChar->GetActorRotation().Yaw;

	for (APlayerState* PS : GS->PlayerArray)
	{
		if (!PS || PS == SelfChar->GetPlayerState())
		{
			continue;
		}

		ACharacter* OtherChar = Cast<ACharacter>(PS->GetPawn());
		if (!OtherChar)
		{
			continue;
		}

		ULyraHealthComponent* OtherHC = ULyraHealthComponent::FindHealthComponent(OtherChar);
		if (!OtherHC || !OtherHC->IsDowned())
		{
			continue;
		}

		const FVector OtherLoc = OtherChar->GetActorLocation();
		const float DistSq = FVector::DistSquared2D(SelfLoc, OtherLoc);
		if (DistSq > FMath::Square(MaxDist))
		{
			continue;
			
		}

		const FVector ToTarget = (OtherLoc - SelfLoc).GetSafeNormal2D();
		const float YawToTarget = FMath::RadiansToDegrees(FMath::Atan2(ToTarget.Y, ToTarget.X));
		const float DeltaYaw = FMath::FindDeltaAngleDegrees(SelfYaw, YawToTarget);
		if (FMath::Abs(DeltaYaw) > MaxYawDiff)
		{
			continue;
		}

		if (DistSq < BestDistSq)
		{
			BestDistSq = DistSq;
			BestHC = OtherHC;
		}
	}

	LocalRescueTarget = BestHC;
}

void ULyraHealthComponent::ServerRequestGiveUpDownedDeath_Implementation()
{
	if (HasAuthority())
	{
		ExitDownedState();
		if (AbilitySystemComponent)
		{
			FGameplayEventData Payload;
			Payload.EventTag = LyraGameplayTags::GameplayEvent_Death;
			Payload.Target = AbilitySystemComponent->GetAvatarActor();
			Payload.TargetTags.AddTag(LyraGameplayTags::Status_Downed);
			Payload.EventMagnitude = 0.0f;
			FScopedPredictionWindow Scoped(AbilitySystemComponent, true);
			AbilitySystemComponent->HandleGameplayEvent(Payload.EventTag, &Payload);
		}
	}
	UE_LOG(LogNeonDowned, Log, TEXT("%s ServerRequestGiveUpDownedDeath"), *GetNameSafe(GetOwner()));
}

void ULyraHealthComponent::ServerBroadcastRescueRequest_Implementation()
{
	if (HasAuthority())
	{
		const UNeonDownedSettings* Settings = UNeonDownedGlobalSettings::Get()->DownedSettingsAsset.LoadSynchronous();
		const float Cooldown = Settings ? FMath::Max(0.0f, Settings->RescueRequestCooldownSeconds) : 0.0f;
		UWorld* World = GetWorld();
		const float Now = World ? World->GetTimeSeconds() : 0.0f;

		if (Cooldown > 0.0f && (Now - LastRescueRequestTime) < Cooldown)
		{
			UE_LOG(LogNeonDowned, Verbose, TEXT("%s RescueRequest throttled"), *GetNameSafe(GetOwner()));
			return;
		}

		LastRescueRequestTime = Now;
		MulticastRescueRequested();
	}
	UE_LOG(LogNeonDowned, Log, TEXT("%s ServerBroadcastRescueRequest"), *GetNameSafe(GetOwner()));
}

void ULyraHealthComponent::MulticastRescueRequested_Implementation()
{
	OnRescueRequested.Broadcast();
	UE_LOG(LogNeonDowned, Log, TEXT("%s MulticastRescueRequested"), *GetNameSafe(GetOwner()));
}

void ULyraHealthComponent::LocalRescueRequested()
{
	ServerBroadcastRescueRequest();
}

float ULyraHealthComponent::GetDownedHealth() const
{
	return HealthSet ? HealthSet->GetDownedHealth() : 0.0f;
}

float ULyraHealthComponent::GetMaxDownedHealth() const
{
	return HealthSet ? HealthSet->GetMaxDownedHealth() : 0.0f;
}

float ULyraHealthComponent::GetDownedDecayRate() const
{
	const UNeonDownedSettings* DownedSettingsTick = UNeonDownedGlobalSettings::Get()->DownedSettingsAsset.LoadSynchronous();
	return DownedSettingsTick ? DownedSettingsTick->DownedHealthDecayRate : 1.0f;
}

float ULyraHealthComponent::GetRescuePercent() const
{
	return RescuePercent;
}

void ULyraHealthComponent::ResetDownedStateOnRespawn()
{
	const UNeonDownedSettings* DownedSettingsTick = UNeonDownedGlobalSettings::Get()->DownedSettingsAsset.LoadSynchronous();
	RemainingDownCount = DownedSettingsTick ? DownedSettingsTick->DefaultDownCount : 1;
	bIsDowned = false;
	bRescueInProgress = false;
	RescuePercent = 0.0f;
	UE_LOG(LogNeonDowned, Log, TEXT("%s ResetDownedStateOnRespawn"), *GetNameSafe(GetOwner()));

	if (AbilitySystemComponent && HealthSet)
	{
		const float MaxDownedHP = DownedSettingsTick ? DownedSettingsTick->MaxDownedHealth : HealthSet->GetMaxDownedHealth();
		AbilitySystemComponent->ApplyModToAttribute(ULyraHealthSet::GetMaxDownedHealthAttribute(), EGameplayModOp::Override, MaxDownedHP);
		AbilitySystemComponent->ApplyModToAttribute(ULyraHealthSet::GetDownedHealthAttribute(), EGameplayModOp::Override, MaxDownedHP);
	}
	if (IsNetMode(NM_Standalone))
	{
		OnRep_IsDowned(!bIsDowned);
	}
}

void ULyraHealthComponent::OnRep_IsDowned(bool bOldIsDowned)
{
	if (!bIsDowned)
	{
		OnDownedEnded.Broadcast(this);
		UE_LOG(LogNeonDowned, Log, TEXT("%s OnRep_IsDowned false"), *GetNameSafe(GetOwner()));
	}
	else if (bIsDowned)
	{
		OnDownedStarted.Broadcast(this);
		UE_LOG(LogNeonDowned, Log, TEXT("%s OnRep_IsDowned true"), *GetNameSafe(GetOwner()));
	}
}

int32 ULyraHealthComponent::GetRemainingDownCount()
{
	return RemainingDownCount;
}

void ULyraHealthComponent::OnServerNetCleanup(AActor* PlayerControllerActor)
{
#if WITH_SERVER_CODE
	if (!GetOwner() || !GetOwner()->HasAuthority())
	{
		return;
	}
	if (!bIsDowned)
	{
		return;
	}
	ACharacter* SelfChar = Cast<ACharacter>(GetOwner());
	ALyraPlayerController* PC = SelfChar ? Cast<ALyraPlayerController>(SelfChar->GetController()) : nullptr;
	if (PC && PC == PlayerControllerActor)
	{
		UE_LOG(LogNeonDowned, Warning, TEXT("%s OnServerNetCleanup give-up"), *GetNameSafe(GetOwner()));
		ServerRequestGiveUpDownedDeath();
	}
#endif
}
