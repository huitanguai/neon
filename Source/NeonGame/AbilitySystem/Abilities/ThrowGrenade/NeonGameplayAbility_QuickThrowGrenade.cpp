#include "NeonGameplayAbility_QuickThrowGrenade.h"

#include "AbilitySystem/Abilities/Tasks/NeonAbilityTask_PlayMontageWaitForEvent.h"
#include "Character/LyraCharacter.h"
#include "Equipment/Projectile/NeonProjectileComponent.h"
#include "Equipment/NeonProjectileBarComponent.h"
#include "GameFramework/Character.h"
#include "Components/SkeletalMeshComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Item/NeonBackpackComponent.h"
#include "Tools/NeonGameplayGlobalGameSetting.h"
#include "Character/LyraCharacterMovementComponent.h"
#include "AbilitySystem/LyraAbilitySystemComponent.h"
#include "Tools/NeonBlueprintFunctionLibrary.h"
#include "Tools/NeonLogSetting.h"


#include UE_INLINE_GENERATED_CPP_BY_NAME(NeonGameplayAbility_QuickThrowGrenade)

UNeonGameplayAbility_QuickThrowGrenade::UNeonGameplayAbility_QuickThrowGrenade(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::LocalPredicted;
}

UNeonProjectileComponent* UNeonGameplayAbility_QuickThrowGrenade::GetNeonProjectileComponent(const FGameplayAbilityActorInfo* ActorInfo) const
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

UNeonBackpackComponent* UNeonGameplayAbility_QuickThrowGrenade::GetNeonBackpackComponent(const FGameplayAbilityActorInfo* ActorInfo) const
{
	if (!ActorInfo || !ActorInfo->AvatarActor.IsValid())
	{
		return nullptr;
	}

	if (ALyraCharacter* Character = Cast<ALyraCharacter>(ActorInfo->AvatarActor))
	{
		return Character->GetBackpackComponent();
	}

	return nullptr;
}

bool UNeonGameplayAbility_QuickThrowGrenade::CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
                                                                const FGameplayTagContainer* SourceTags, const FGameplayTagContainer* TargetTags,
                                                                FGameplayTagContainer* OptionalRelevantTags) const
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

	if (!CheckCooldown(Handle, ActorInfo) || !CheckCost(Handle, ActorInfo))
	{
		return false;
	}

	return true;
}

void UNeonGameplayAbility_QuickThrowGrenade::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
                                                             const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);
	ALyraCharacter* LyraCharacter = GetLyraCharacterFromActorInfo();
	UNeonProjectileComponent* ProjectileComponent = GetNeonProjectileComponent(ActorInfo);
	if (!LyraCharacter || !ProjectileComponent || !QuickThrowGrenadeDataAsset)
	{
		K2_EndAbility();
		return;
	}

	if (QuickThrowGrenadeDataAsset->GrenadeDisplayActorClass &&
		QuickThrowGrenadeDataAsset->AttachSocketName != NAME_None)
	{
		ProjectileComponent->ShowAttachedProjectileDisplay(QuickThrowGrenadeDataAsset->GrenadeDisplayActorClass, QuickThrowGrenadeDataAsset->AttachSocketName);
	}

	if (!QuickThrowGrenadeDataAsset->ThrowMontage)
	{
		K2_EndAbility();
		return;
	}
	LyraCharacter->SetGait4GameplayTag(UNeonGameplayGlobalGameSetting::GetLocomotionGaitModeWalk());
	LyraCharacter->SetRotationMode4GameplayTag(UNeonGameplayGlobalGameSetting::GetLocomotionRotationModeTargeted());
	// LyraCharacter->SetCharacterRotationMode(ECharacterRotationMode::Targeted);
	LyraCharacter->GetNeonCharacterState().AddState(ENeonCharacterState::ThrowingGrenade);

	if (QuickThrowGrenadeDataAsset->HideReticleWidget)
	{
		NEON_UE_LOG(this, LogNeonCharacterAbility, Log, TEXT("UNeonGameplayAbility_QuickThrowGrenade::ActivateAbility SetReticleWidgetState false"));
		UNeonBlueprintFunctionLibrary::SetReticleWidgetState(LyraCharacter,false,EHiddenCrossHairSource::ThrowGrenade);
	}
	
	UNeonAbilityTask_PlayMontageWaitForEvent* MontageTask = UNeonAbilityTask_PlayMontageWaitForEvent::PlayMontageAndWaitForEvent(
		this, NAME_None, QuickThrowGrenadeDataAsset->ThrowMontage, FGameplayTagContainer(QuickThrowGrenadeDataAsset->ReleaseEventTag), 1.0f, NAME_None, false, 1.0f);
	if (MontageTask)
	{
		MontageTask->OnBlendOut.AddDynamic(this, &UNeonGameplayAbility_QuickThrowGrenade::OnMontageEnded);
		MontageTask->OnCompleted.AddDynamic(this, &UNeonGameplayAbility_QuickThrowGrenade::OnMontageEnded);
		MontageTask->OnInterrupted.AddDynamic(this, &UNeonGameplayAbility_QuickThrowGrenade::OnMontageEnded);
		MontageTask->OnCancelled.AddDynamic(this, &UNeonGameplayAbility_QuickThrowGrenade::OnMontageEnded);
		MontageTask->EventReceived.AddDynamic(this, &UNeonGameplayAbility_QuickThrowGrenade::OnMontageEventReceived);
		MontageTask->ReadyForActivation();
	}
	else
	{
		K2_EndAbility();
	}
}

void UNeonGameplayAbility_QuickThrowGrenade::OnMontageEventReceived(FGameplayTag EventTag, FGameplayEventData EventData)
{
	if (!QuickThrowGrenadeDataAsset)
	{
		return;
	}

	if (EventTag == QuickThrowGrenadeDataAsset->ReleaseEventTag)
	{
		ALyraCharacter* LyraCharacter = GetLyraCharacterFromActorInfo();
		UNeonProjectileComponent* ProjectileComponent = GetNeonProjectileComponent(GetCurrentActorInfo());

		if (LyraCharacter && ProjectileComponent)
		{
			ProjectileComponent->HideAttachedProjectileDisplay();
			int32 GrenadeID = GetCurEquipmentGrenadeID();
			if (LyraCharacter->IsLocallyControlled() && GrenadeID > 0)
			{
				FVector SpawnLocation = LyraCharacter->GetMesh()->GetSocketLocation(QuickThrowGrenadeDataAsset->AttachSocketName);
				FRotator SpawnRotation = LyraCharacter->GetControlRotation();
				FTransform SpawnTransform(SpawnRotation, SpawnLocation);
				FDataRegistryId GrenadeDataID = QuickThrowGrenadeDataAsset->GrenadeDataID;
				UNeonBackpackComponent * BackpackComponent = LyraCharacter->GetBackpackComponent();
				if (IsValid(BackpackComponent))
				{
					GrenadeDataID = FDataRegistryId(FName("GrenadeType"), FName(*FString::FromInt(GrenadeID)));
				}
				
#if WITH_EDITOR
				if (QuickThrowGrenadeDataAsset->OverrideInEditor)
				{
					GrenadeDataID = QuickThrowGrenadeDataAsset->GrenadeDataID;
				}
#endif
				
				FProjectileLaunchParams Params = FProjectileLaunchParams(SpawnTransform, GrenadeDataID, 0.f);
				ProjectileComponent->PredictLaunchGrenade(Params);
			}
			LyraCharacter->GetNeonCharacterState().RemoveState(ENeonCharacterState::ThrowingGrenade);
			CommitAbility(CurrentSpecHandle, GetCurrentActorInfo(), GetCurrentActivationInfo());
		}
	}
}

int32 UNeonGameplayAbility_QuickThrowGrenade::GetCurEquipmentGrenadeID()
{
	UNeonBackpackComponent* BackpackComponent = GetNeonBackpackComponent(GetCurrentActorInfo());
	if (!IsValid(BackpackComponent)) return 0;
	return BackpackComponent->GetWheelSelectGrenadeID();
}

void UNeonGameplayAbility_QuickThrowGrenade::OnMontageEnded(FGameplayTag EventTag, FGameplayEventData EventData)
{
	UNeonProjectileComponent* ProjectileComponent = GetNeonProjectileComponent(GetCurrentActorInfo());
	if (ProjectileComponent)
	{
		ProjectileComponent->HideAttachedProjectileDisplay();
	}
	K2_EndAbility();
}

void UNeonGameplayAbility_QuickThrowGrenade::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
                                                        const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);

	UNeonProjectileComponent* ProjectileComponent = GetNeonProjectileComponent(ActorInfo);
	if (ProjectileComponent)
	{
		ProjectileComponent->HideAttachedProjectileDisplay();
	}
	
	ALyraCharacter* LyraCharacter = GetLyraCharacterFromActorInfo();
	if (LyraCharacter)
	{
		LyraCharacter->GetNeonCharacterState().RemoveState(ENeonCharacterState::ThrowingGrenade);

		ULyraAbilitySystemComponent* LyraAbilitySystemComponent = LyraCharacter->GetLyraAbilitySystemComponent();
		if (nullptr != LyraAbilitySystemComponent)
		{
			if (!(LyraCharacter->GetNeonCharacterState().bHoldGun || LyraCharacter->GetNeonCharacterState().bDive))
			{
				FGameplayAbilitySpec* GameplayAbilitySpec = LyraAbilitySystemComponent->GetAbilitySpecByInputTag(FGameplayTag::RequestGameplayTag(FName(TEXT("InputTag.Ability.Neon.Sprint"))));
				if (nullptr != GameplayAbilitySpec && (GameplayAbilitySpec->InputHold || (!LyraCharacter->bHoldSprint && LyraCharacter->bInputPressSprint)))
				{
					FGameplayEventData EventData;
					LyraAbilitySystemComponent->HandleGameplayEvent(UNeonGameplayGlobalGameSetting::GetTriggerTagSprint(), &EventData);
				}
				else
				{
					LyraCharacter->SetGait4GameplayTag(UNeonGameplayGlobalGameSetting::GetLocomotionGaitModeRun(), false);
				}
				LyraCharacter->SetRotationMode4GameplayTag(UNeonGameplayGlobalGameSetting::GetLocomotionRotationModePivotal());
			}
		}

		if (QuickThrowGrenadeDataAsset->HideReticleWidget)
		{
			NEON_UE_LOG(this, LogNeonCharacterAbility, Log, TEXT("UNeonGameplayAbility_QuickThrowGrenade::ActivateAbility SetReticleWidgetState true GetCurEquipmentGrenadeID %d"),GetCurEquipmentGrenadeID());
			UNeonBlueprintFunctionLibrary::SetReticleWidgetState(LyraCharacter,true,EHiddenCrossHairSource::ThrowGrenade);
		}
	}
}
