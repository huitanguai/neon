// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonSkillGABase_UltThrowBeacon.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "IObjectChooser.h"
#include "Character/LyraCharacter.h"
#include "Player/LyraPlayerController.h"
#include "Player/LyraPlayerState.h"
#include "Chooser.h"
#include "Abilities/Tasks/AbilityTask_WaitGameplayEvent.h"
#include "AbilitySystem/Abilities/Tasks/NeonAbilityTask_PlayMontageWaitForEvent.h"
#include "Equipment/Projectile/NeonProjectileComponent.h"
#include "Tools/NeonBlueprintFunctionLibrary.h"
#include "Tools/NeonGameplayGlobalGameSetting.h"
#include "Tools/NeonLogSetting.h"

UNeonSkillGABase_UltThrowBeacon::UNeonSkillGABase_UltThrowBeacon(const FObjectInitializer& ObjectInitializer)
{
	SkillType = ENeonHeroSkillType::HST_Ultimate;
	SkillCD = 1.f;
	CooldownPolicy = StartCooldownOnEndAbility;
	CostPolicy = CustomCost;
}

bool UNeonSkillGABase_UltThrowBeacon::CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayTagContainer* SourceTags, const FGameplayTagContainer* TargetTags, FGameplayTagContainer* OptionalRelevantTags) const
{
	if (!Super::CanActivateAbility(Handle, ActorInfo, SourceTags, TargetTags, OptionalRelevantTags))
	{
		return false;
	}

	const UNeonProjectileComponent* ProjectileComponent = GetNeonProjectileComponent(ActorInfo);
	if (!ProjectileComponent)
	{
		return false;
	}
	
	return true;
}

void UNeonSkillGABase_UltThrowBeacon::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);

	ALyraCharacter* LyraCharacter = GetLyraCharacterFromActorInfo();
	UNeonProjectileComponent* ProjectileComponent = GetNeonProjectileComponent(ActorInfo);

	if (!LyraCharacter || !ProjectileComponent || !ThrowBeaconDataAsset)
	{
		K2_EndAbility();
		return;
	}
	
	// Wait Cancel Event
	if (const UNeonGameplayGlobalGameSetting* GameplaySetting = GetDefault<UNeonGameplayGlobalGameSetting>())
	{
		FGameplayTag CancelTag = GameplaySetting->GetTriggerTagCancelThrowBeacon();
		WaitCancelEventTask = UAbilityTask_WaitGameplayEvent::WaitGameplayEvent(this, CancelTag);
		WaitCancelEventTask->EventReceived.AddDynamic(this, &ThisClass::OnThrowBeaconCancelled);
		WaitCancelEventTask->ReadyForActivation();
	}
	
	// CharacterState设置成ThrowingGrenade
	LyraCharacter->GetNeonCharacterState().AddState(ENeonCharacterState::ThrowingGrenade);
	
	// 播放拔引线动画（PreThrow）
	if (UAnimMontage* PreThrowMontage = GetMontageByMontageStateFromCHT(ENeonWeaponMontageState::ThrowGrenadePreThrow))
	{
		PreThrowTask = UNeonAbilityTask_PlayMontageWaitForEvent::PlayMontageAndWaitForEvent(this, NAME_None, PreThrowMontage, FGameplayTagContainer(), 1.0f);
		PreThrowTask->OnBlendOut.AddDynamic(this, &ThisClass::OnPreThrowCompleted);
		PreThrowTask->OnInterrupted.AddDynamic(this, &ThisClass::OnPreThrowInterrupted);
		PreThrowTask->OnCancelled.AddDynamic(this, &ThisClass::OnPreThrowInterrupted);
		PreThrowTask->ReadyForActivation();
	}
	else
	{
		NEON_UE_LOG(this, LogNeonAbilitySystem, Warning, TEXT("ThrowGrenade: Failed to get PreThrow montage"));
	}
	
	if (ThrowBeaconDataAsset->bEnablePath)
	{
		ProjectileComponent->EnablePathPrediction(true, LyraCharacter->GetMesh(), ThrowBeaconDataAsset->AttachSocketName, GrenadeDataID, ThrowBeaconDataAsset->SpawnOffset, ThrowBeaconDataAsset->ShowDebug);
	}
	
	if (ThrowBeaconDataAsset->bHideReticleWidget)
	{
		UNeonBlueprintFunctionLibrary::SetReticleWidgetState(LyraCharacter, false, EHiddenCrossHairSource::ThrowGrenade);
	}
}

void UNeonSkillGABase_UltThrowBeacon::WaitInputReleaseCallBack(float TimeHeld)
{
	Super::WaitInputReleaseCallBack(TimeHeld);
	
	if (ThrowBeaconDataAsset && ThrowBeaconDataAsset->bEnablePath)
	{
		if (ALyraCharacter* LyraCharacter = GetLyraCharacterFromActorInfo())
		{
			if(UNeonProjectileComponent* ProjectileComponent = LyraCharacter->GetComponentByClass<UNeonProjectileComponent>())
			{
				ProjectileComponent->EnablePathPrediction(false, nullptr, NAME_None, FDataRegistryId());
			}
		}
	}
	
	// End Hold Montage
	if (ThrowHoldTask != nullptr)
	{
		ThrowHoldTask->ExternalCancel();
	}

	if (PreThrowTask != nullptr)
	{
		// Clear PreThrow Montage Callbacks, don't trigger interrupted logic
		PreThrowTask->OnBlendOut.Clear();
		PreThrowTask->OnCancelled.Clear();
		PreThrowTask->OnInterrupted.Clear();
		// End PreThrowTask, RemoveGameplayEventTagContainerDelegate will be called in EndTask
		PreThrowTask->EndTask();
	}

	// 播放投掷动画
	FGameplayTagContainer EventTags = FGameplayTagContainer(ThrowBeaconDataAsset->ReleaseEventTag);
	if (UAnimMontage* ThrowMontage = GetMontageByMontageStateFromCHT(ENeonWeaponMontageState::ThrowGrenade))
	{
		ThrowTask = UNeonAbilityTask_PlayMontageWaitForEvent::PlayMontageAndWaitForEvent(
			this, 
			NAME_None,
			ThrowMontage,
			EventTags,
			1.0f,
			NAME_None,
			false
		);
		ThrowTask->OnCompleted.AddDynamic(this, &ThisClass::OnThrowMontageEnded);
		ThrowTask->OnCancelled.AddDynamic(this, &ThisClass::OnThrowMontageEnded);
		ThrowTask->OnInterrupted.AddDynamic(this, &ThisClass::OnThrowMontageEnded);
		ThrowTask->EventReceived.AddDynamic(this, &ThisClass::OnMontageEventReceived);
		ThrowTask->ReadyForActivation();
	}
}

void UNeonSkillGABase_UltThrowBeacon::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	// 被Cancel时不走父类逻辑ApplyCost
	if (bWasCancelled)
	{
		ULyraGameplayAbility::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
	}
	else
	{
		Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
	}
	
	// 收起武器
	PopEquipmentAfterEmit();
	// 取消预瞄
	if (ThrowBeaconDataAsset && ThrowBeaconDataAsset->bEnablePath)
	{
		if (ALyraCharacter* LyraCharacter = GetLyraCharacterFromActorInfo())
		{
			if(UNeonProjectileComponent* ProjectileComponent = LyraCharacter->GetComponentByClass<UNeonProjectileComponent>())
			{
				ProjectileComponent->EnablePathPrediction(false, nullptr, NAME_None, FDataRegistryId());
			}
		}
	}
	// 设置准心
	if (ThrowBeaconDataAsset && ThrowBeaconDataAsset->bHideReticleWidget)
	{
		ALyraCharacter *LyraCharacter = GetLyraCharacterFromActorInfo();
		UNeonBlueprintFunctionLibrary::SetReticleWidgetState(LyraCharacter,true,EHiddenCrossHairSource::ThrowGrenade);
	}
}

void UNeonSkillGABase_UltThrowBeacon::OnThrowBeaconCancelled(FGameplayEventData Payload)
{
	K2_CancelAbility();
}

void UNeonSkillGABase_UltThrowBeacon::OnPreThrowCompleted(FGameplayTag EventTag, FGameplayEventData EventData)
{
	if (UAnimMontage* ThrowHoldMontage = GetMontageByMontageStateFromCHT(ENeonWeaponMontageState::ThrowGrenadeHold))
	{
		ThrowHoldTask = UNeonAbilityTask_PlayMontageWaitForEvent::PlayMontageAndWaitForEvent(this, NAME_None, ThrowHoldMontage, FGameplayTagContainer(), 1.0f);
		ThrowHoldTask->ReadyForActivation();
	}
	else
	{
		NEON_UE_LOG(this, LogNeonAbilitySystem, Warning, TEXT("ThrowGrenade: Failed to get Hold montage"));
	}
}

void UNeonSkillGABase_UltThrowBeacon::OnPreThrowInterrupted(FGameplayTag EventTag, FGameplayEventData EventData)
{
	K2_EndAbility();
}

void UNeonSkillGABase_UltThrowBeacon::OnThrowMontageEnded(FGameplayTag EventTag, FGameplayEventData EventDatla)
{
	K2_EndAbility();
}

void UNeonSkillGABase_UltThrowBeacon::OnMontageEventReceived(FGameplayTag EventTag, FGameplayEventData EventData)
{
	if (!ThrowBeaconDataAsset)
	{
		return;
	}

	if (EventTag == ThrowBeaconDataAsset->ReleaseEventTag)
	{
		if (ALyraCharacter* LyraCharacter = GetLyraCharacterFromActorInfo())
		{
			if (USkeletalMeshComponent* CharacterMesh = LyraCharacter->GetMesh())
			{
				// hide hand weapon
				if (ULyraEquipmentInstance* EquipmentInstance = GetAssociatedEquipment())
				{
					if (ANeonEquipmentShowActor* ShowActor = Cast<ANeonEquipmentShowActor>(EquipmentInstance->GetShowActor()))
					{
						if (USkeletalMeshComponent* SMC = ShowActor->GetShowSkeletalMesh())
						{
							SMC->SetVisibility(false);
						}
					}
				}
		
				if (UNeonProjectileComponent* ProjectileComponent = GetNeonProjectileComponent(GetCurrentActorInfo()))
				{
					// 在服务器上生成信标
					if (LyraCharacter->IsLocallyControlled())
					{
						FRotator SpawnRotation = LyraCharacter->GetControlRotation();
						FVector SpawnLocation = CharacterMesh->GetSocketLocation(ThrowBeaconDataAsset->AttachSocketName);
						FTransform SpawnTransform(SpawnRotation, SpawnLocation);
					
						FProjectileLaunchParams Params = FProjectileLaunchParams(SpawnTransform, GrenadeDataID, 0.f);
						TArray<FProjectileLaunchDiffParams> DiffParams;
						ProjectileComponent->PredictLaunchProjectilesBatch(Params, DiffParams);
					}
				}
				LyraCharacter->GetNeonCharacterState().RemoveState(ENeonCharacterState::ThrowingGrenade);
			}
		}
	}
}

FNeonWeaponMontageInFilter UNeonSkillGABase_UltThrowBeacon::ConstructFilter(ENeonWeaponMontageState MontageState)
{
	FNeonWeaponMontageInFilter InFilter;
	ALyraCharacter* Owner = GetLyraCharacterFromActorInfo();
	if (!Owner) return InFilter;
	
	ALyraPlayerController* LyraPlayerController = GetLyraPlayerControllerFromActorInfo();
	if (!LyraPlayerController) return InFilter;
	
	ALyraPlayerState* OwnerPS = LyraPlayerController->GetLyraPlayerState();
	if (!OwnerPS) return InFilter;
	
	bool bIsMale = OwnerPS->GetSexIsMale();
	bool bAiming = Owner->GetNeonCharacterState().HasState(ENeonCharacterState::GunADS) || Owner->GetNeonCharacterState().HasState(ENeonCharacterState::ThrowingGrenade);
	bool bIsProne = Owner->GetNeonCharacterState().HasState(ENeonCharacterState::Prone);
	bool bIsCrouch = Owner->GetNeonCharacterState().HasState(ENeonCharacterState::Crouch);
	int32 HeroID = OwnerPS->GetRealHeroID();
	
	//InFilter.bIsMale = bIsMale;
	//临时先都设为男
	InFilter.bIsMale = true;
	InFilter.bIsAiming = bAiming;
	InFilter.bIsCrouch = bIsCrouch;
	InFilter.bIsProne = bIsProne;
	InFilter.MontageState = MontageState;
	InFilter.HeroID = HeroID;
	InFilter.Owner = Owner;
	
	return InFilter;
}

UAnimMontage* UNeonSkillGABase_UltThrowBeacon::GetMontageByMontageStateFromCHT(ENeonWeaponMontageState InMontageState)
{
	FNeonWeaponMontageInFilter InFilter = ConstructFilter(InMontageState);
	FNeonWeaponMontageOutFilter OutFilter;
	
	FChooserEvaluationContext EvaluationContext;
	EvaluationContext.AddStructParam(InFilter);
	EvaluationContext.AddStructParam(OutFilter);
	EvaluationContext.AddObjectParam(GetAvatarActorFromActorInfo());

	UObject* Result = nullptr;
	UChooserTable::EvaluateChooser(
		EvaluationContext,
		Cht_StateMontage,
		FObjectChooserBase::FObjectChooserIteratorCallback::CreateLambda(
			[&Result](UObject* InResult)
			{
				if (InResult && (InResult->IsA(UAnimationAsset::StaticClass())))
				{
					Result = InResult;
					return FObjectChooserBase::EIteratorStatus::Stop;
				}
				return FObjectChooserBase::EIteratorStatus::Continue;
			}
		)
	);
	
	return Cast<UAnimMontage>(Result);
}

UNeonProjectileComponent* UNeonSkillGABase_UltThrowBeacon::GetNeonProjectileComponent(const FGameplayAbilityActorInfo* ActorInfo) const
{
	if (!ActorInfo || !ActorInfo->AvatarActor.IsValid())
	{
		return nullptr;
	}
	
	if (APawn* Pawn = Cast<APawn>(ActorInfo->AvatarActor))
	{
		return Pawn->FindComponentByClass<UNeonProjectileComponent>();
	}
	
	return nullptr;
}
