// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonGameplayAbility_FallDamage.h"
#include "AbilitySystemComponent.h"
#include "LyraGameplayTags.h"
#include "Character/LyraCharacter.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "Base/Hit/NeonHitCommon.h"
#include "Character/CharacterComponent/NeonHeroHitComponent.h"

constexpr int32 FatalDamage = 9999;

UNeonGameplayAbility_FallDamage::UNeonGameplayAbility_FallDamage(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::LocalPredicted;
	IsTickOnBegin = true;
	IsTickEveryFrame = true;
}

void UNeonGameplayAbility_FallDamage::ActivateAbility(const FGameplayAbilitySpecHandle Handle,
                                                      const FGameplayAbilityActorInfo* ActorInfo,
                                                      const FGameplayAbilityActivationInfo ActivationInfo,
                                                      const FGameplayEventData* TriggerEventData)
{
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);
	TrackingState.Reset();
}

bool UNeonGameplayAbility_FallDamage::OnTick(float DeltaTime)
{
	ALyraCharacter* Character = GetLyraCharacterFromActorInfo();
	if (!Character || !GetWorld() || !FallDamageConfig)
	{
		return false;
	}

	if (USkeletalMeshComponent* Mesh = Character->GetMesh())
	{
		const float CurrentZ = Character->GetActorLocation().Z;
		const float VerticalVelocity = Mesh->GetPhysicsLinearVelocity(FName("pelvis")).Z;

		// 这里主要是因为很多模式，移动组件不会主动FindFloor
		// 后续可以优化成某些移动模式下复用FindFloorResult

		FHitResult HitResult;
		FVector Start = Character->GetActorLocation() - FVector(0, 0, 30.f);
		FVector End = Start - FVector(0, 0, 30 + Character->GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
		FCollisionQueryParams QueryParams;
		QueryParams.AddIgnoredActor(Character);

		bool bIsGrounded = GetWorld()->LineTraceSingleByChannel(HitResult, Start, End, ECC_Visibility, QueryParams);

		if (!TrackingState.bIsFalling)
		{
			if (VerticalVelocity < 0.f && !bIsGrounded)
			{
				// 开始下落
				TrackingState.bIsFalling = true;
				TrackingState.StartHeight = CurrentZ;
				TrackingState.MaxHeight = CurrentZ;
				TrackingState.LastZ = CurrentZ;
				TrackingState.FallingTime = 0.0f;
			}
		}
		else
		{
			TrackingState.FallingTime += DeltaTime;

			// 更新最大高度
			TrackingState.MaxHeight = FMath::Max(TrackingState.MaxHeight, CurrentZ);

			const float CurrentFallHeight = (TrackingState.MaxHeight - CurrentZ) / 100.0f;

			// ZLF10003-begin: 在飞扑自己的逻辑触发布娃娃
			// 高度伤害逻辑是否考虑抽成单独的调用?
			if (!Character->GetNeonCharacterState().bDive)
			{
				if (!TrackingState.bRagdollTriggered && CurrentFallHeight >= FallDamageConfig->RagdollTriggerHeight)
				{
					TriggerRagdoll();
					TrackingState.bRagdollTriggered = true;
				}
			}
			// ZLF10003-end:

			// 检查空中死亡条件
			if (CurrentFallHeight >= FallDamageConfig->AerialDeathHeight && !bIsGrounded)
			{
				ApplyFallDamage(FatalDamage);
				TrackingState.Reset();
				return Super::OnTick(DeltaTime);
			}

			// 检测是否停止下落
			if (bIsGrounded)
			{
				if (TrackingState.FallingTime >= .3f)
				{
					// 计算下落高度并处理伤害
					const float FallHeight = (TrackingState.StartHeight - CurrentZ) / 100.0f;
					HandleFallDamage(FallHeight);
				}

				TrackingState.Reset();
			}
		}

		TrackingState.LastZ = CurrentZ;
	}

	return Super::OnTick(DeltaTime);
}

void UNeonGameplayAbility_FallDamage::HandleFallDamage(float FallHeight) const
{
	if (!FallDamageConfig)
		return;

	ALyraCharacter* Character = GetLyraCharacterFromActorInfo();
	if (!Character)
		return;

	if (FallHeight <= FallDamageConfig->SafeHeight)
		return;

	if (FallHeight >= FallDamageConfig->DeathHeight)
	{
		ApplyFallDamage(FatalDamage);
		return;
	}

	for (const FFallDamageZone& Zone : FallDamageConfig->DamageZones)
	{
		if (FallHeight > Zone.MinHeight && FallHeight <= Zone.MaxHeight)
		{
			// 应用伤害
			float Damage = Zone.DamageSlope * FallHeight + Zone.DamageBase;
			ApplyFallDamage(Damage);
			break;
		}
	}
}

void UNeonGameplayAbility_FallDamage::ApplyFallDamage(float Damages) const
{
	// 1005 不受FallDamage
	ALyraCharacter* Character = GetLyraCharacterFromActorInfo();
	if (Character)
	{
		if (const auto ASC = Character->GetAbilitySystemComponent())
		{
			if (ASC->HasMatchingGameplayTag(LyraGameplayTags::Protect_FallDamage))
			{
				return;
			}
		}
		if (!Character->HasAuthority())
		{
			return;
		}
		FNeonDamageContext DamageContext;
		DamageContext.DamageTypeTag = FGameplayTag::RequestGameplayTag(FName("Damage.Falling"));
		DamageContext.Damage = Damages;
		//目前通过把这两个都设为玩家，来判断是掉落伤害，后面等规划了对应的伤害类型，换成更清晰的方法
		DamageContext.Instigator = Character;
		DamageContext.DamageCauser = Character;
	
		UNeonHitCommon::ApplyDamage(Character, DamageContext);
	}
}

void UNeonGameplayAbility_FallDamage::TriggerRagdoll()
{
	ALyraCharacter* Character = GetLyraCharacterFromActorInfo();
	if (!Character)
		return;

	if (const auto ASC = Character->GetAbilitySystemComponent())
	{
		if (ASC->HasMatchingGameplayTag(LyraGameplayTags::Protect_FallDamage))
		{
			return;
		}
	}

	if (!Character->IsLocallyControlled())
		return;
	FGameplayEventData EventData;

	FGameplayAbilityTargetDataHandle TargetData = FNeonGameplayAbilityTargetData_Ragdoll::MakeTargetDataHandle(
		FVector::UpVector,
		100.f
	);
	EventData.TargetData = TargetData;

	FGameplayTag RagdollTriggerTag = FGameplayTag::RequestGameplayTag(FName("TriggerTag.Ability.Neon.Ragdoll"));
	SendGameplayEvent(RagdollTriggerTag, EventData);
}
