#include "NeonGameplayAbility_ThrowGrenade.h"

#include "TimerManager.h"
#include "Abilities/Tasks/AbilityTask_WaitInputRelease.h"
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
#include "Player/LyraPlayerState.h"
#include "Tools/NeonBlueprintFunctionLibrary.h"
#include "Weapons/NeonWeaponDefine.h"
#include "Character/NeonCharacterDefines.h"
#include "Weapons/NeonProjectileWeaponDataAsset.h"
#include "Tools/NeonLogSetting.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(NeonGameplayAbility_ThrowGrenade)

UNeonGameplayAbility_ThrowGrenade::UNeonGameplayAbility_ThrowGrenade(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::LocalPredicted;
}

UNeonProjectileComponent* UNeonGameplayAbility_ThrowGrenade::GetNeonProjectileComponent(const FGameplayAbilityActorInfo* ActorInfo) const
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

UNeonBackpackComponent* UNeonGameplayAbility_ThrowGrenade::GetNeonBackpackComponent(const FGameplayAbilityActorInfo* ActorInfo) const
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

float UNeonGameplayAbility_ThrowGrenade::CalculateDiveSpeed() const
{
	ALyraCharacter* LyraCharacter = GetLyraCharacterFromActorInfo();
	if (!LyraCharacter) return 0.f;

	//飞扑
	if (!LyraCharacter->GetNeonCharacterState().HasState(ENeonCharacterState::Dive)) return 0.f;

	APlayerController* PC = Cast<APlayerController>(LyraCharacter->GetController());
	if (!PC) return 0.f;
	
	FRotator CameraRotation;
	FVector CameraLocation;
	PC->GetPlayerViewPoint(CameraLocation, CameraRotation);
	FVector ThrowDir = CameraRotation.Vector();
	ThrowDir.Z = 0;
	ThrowDir.Normalize();

	FVector DiveDir = LyraCharacter->GetVelocity();
	DiveDir.Z = 0;
	if (!DiveDir.Normalize()) 
		DiveDir = LyraCharacter->GetActorForwardVector();

	float DotProduct = FVector::DotProduct(ThrowDir, DiveDir);
	float AngleRad = FMath::Acos(FMath::Clamp(DotProduct, -1.f, 1.f));
	float AngleDeg = FMath::RadiansToDegrees(AngleRad);
	
	FVector CrossProduct = FVector::CrossProduct(DiveDir, ThrowDir);
	float SignedAngleDeg = AngleDeg;
	if (CrossProduct.Z < 0) 
	{
		SignedAngleDeg = -SignedAngleDeg; // 右侧为正，左侧为负
	}

	//SignedAngleDeg 的范围是 -180° 到 180° 只需要 -ThrowMaxAngel 到 ThrowMaxAngel 的范围
	float ThrowMaxAngel = ThrowGrenadeDataAsset->DiveThrowAngleGateDeg;
	SignedAngleDeg = FMath::Clamp(SignedAngleDeg, -ThrowMaxAngel, ThrowMaxAngel);
	if (ThrowGrenadeDataAsset->AngleToSpeedCurve)
	{
		float ExtraSpeed = ThrowGrenadeDataAsset->AngleToSpeedCurve->GetFloatValue(SignedAngleDeg);
		return ExtraSpeed;
	}
	
	return 0.f;
}

bool UNeonGameplayAbility_ThrowGrenade::CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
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

void UNeonGameplayAbility_ThrowGrenade::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
                                                             const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);

	ALyraCharacter* LyraCharacter = GetLyraCharacterFromActorInfo();
	UNeonProjectileComponent* ProjectileComponent = GetNeonProjectileComponent(ActorInfo);

	if (!LyraCharacter || !ProjectileComponent || !ThrowGrenadeDataAsset)
	{
		K2_EndAbility();
		return;
	}
	
	// if (!ThrowGrenadeDataAsset->ThrowMontage || !ThrowGrenadeDataAsset->ThrowIdleMontage)
	// {
	// 	K2_EndAbility();
	// 	return;
	// }

	WaitInputReleaseTask = UAbilityTask_WaitInputRelease::WaitInputRelease(this);
	if (WaitInputReleaseTask)
	{
		WaitInputReleaseTask->OnRelease.AddDynamic(this, &UNeonGameplayAbility_ThrowGrenade::OnInputReleasedCallback);
		WaitInputReleaseTask->ReadyForActivation();
	}
	else
	{
		K2_EndAbility();
		return;
	}

	//3C状态切换成Aim Walk  CharacterState设置成ThrowingGrenade
	LyraCharacter->SetGait4GameplayTag(UNeonGameplayGlobalGameSetting::GetLocomotionGaitModeWalk());
	LyraCharacter->SetRotationMode4GameplayTag(UNeonGameplayGlobalGameSetting::GetLocomotionRotationModeTargeted());
	LyraCharacter->GetNeonCharacterState().AddState(ENeonCharacterState::ThrowingGrenade);

	GetWorld()->GetTimerManager().SetTimer(MaxHoldTimerHandle, this, &UNeonGameplayAbility_ThrowGrenade::OnMaxHoldTimeReached, MaxHoldTime, false);
	bIsAiming = true;
	// 播放拔引线动画（PreThrow）
	if (UAnimMontage* PreThrowMontage = GetMontageByMontageStateFromCHT(ENeonWeaponMontageState::ThrowGrenadePreThrow))
	{
		PreThrowTask = UNeonAbilityTask_PlayMontageWaitForEvent::PlayMontageAndWaitForEvent(
			this, NAME_None, PreThrowMontage, FGameplayTagContainer(), 1.0f, NAME_None, false, 1.0f);
		if (PreThrowTask)
		{
			PreThrowTask->OnBlendOut.AddDynamic(this, &UNeonGameplayAbility_ThrowGrenade::OnPreThrowCompleted);
			PreThrowTask->OnInterrupted.AddDynamic(this, &UNeonGameplayAbility_ThrowGrenade::OnPreThrowInterrupted);
			PreThrowTask->OnCancelled.AddDynamic(this, &UNeonGameplayAbility_ThrowGrenade::OnPreThrowInterrupted);
			PreThrowTask->ReadyForActivation();
		}
	}
	else
	{
		NEON_UE_LOG(this, LogNeonCharacterAbility, Warning, TEXT("ThrowGrenade: Failed to get PreThrow montage"));
	}

	if (ThrowGrenadeDataAsset->bEnablePath)
	{
		FDataRegistryId GrenadeDataID = FDataRegistryId(FName("GrenadeType"), FName(*FString::FromInt(GetCurEquipmentGrenadeID())));
		ProjectileComponent->EnablePathPrediction(true,LyraCharacter->GetMesh(),ThrowGrenadeDataAsset->AttachSocketName,GrenadeDataID,ThrowGrenadeDataAsset->GrenadeOffSet,ThrowGrenadeDataAsset->ShowDebug);
	}
	
	if (ThrowGrenadeDataAsset->HideReticleWidget)
	{
		UNeonBlueprintFunctionLibrary::SetReticleWidgetState(LyraCharacter,false,EHiddenCrossHairSource::ThrowGrenade);
	}
}

void UNeonGameplayAbility_ThrowGrenade::OnPreThrowCompleted(FGameplayTag EventTag, FGameplayEventData EventData)
{
	// 清理 PreThrow Task 引用
	PreThrowTask = nullptr;

	// 播放持雷循环动画（Hold）- 蒙太奇必须设置为循环播放
	if (UAnimMontage* HoldMontage = GetMontageByMontageStateFromCHT(ENeonWeaponMontageState::ThrowGrenadeHold))
	{
		HoldTask = UNeonAbilityTask_PlayMontageWaitForEvent::PlayMontageAndWaitForEvent(
			this, NAME_None, HoldMontage, FGameplayTagContainer(), 1.0f, NAME_None, false, 1.0f);
		if (HoldTask)
		{
			// Hold 蒙太奇是循环的，不需要绑定任何回调，它会一直播放直到被手动停止或被新蒙太奇覆盖
			HoldTask->ReadyForActivation();
		}
	}
	else
	{
		NEON_UE_LOG(this, LogNeonCharacterAbility, Warning, TEXT("ThrowGrenade: Failed to get Hold montage"));
	}
}

void UNeonGameplayAbility_ThrowGrenade::OnPreThrowInterrupted(FGameplayTag EventTag, FGameplayEventData EventData)
{
	// PreThrow 被打断，清理并结束 Ability
	PreThrowTask = nullptr;
	K2_EndAbility();
}

void UNeonGameplayAbility_ThrowGrenade::OnMontageEventReceived(FGameplayTag EventTag, FGameplayEventData EventData)
{
	if (!IsBarActive())
	{
		K2_EndAbility();
		return;
	}
	
	if (!ThrowGrenadeDataAsset)
	{
		return;
	}

	// NEON_UE_LOG(this, LogNeonCharacterAbility, Log, TEXT("UNeonGameplayAbility_ThrowGrenade::OnMontageEventReceived EventTag  %s NetMode %d"),*EventTag.ToString(), GetLyraCharacterFromActorInfo()->GetNetMode());
	if (EventTag == ThrowGrenadeDataAsset->ReleaseEventTag)
	{
		if (ALyraCharacter* LyraCharacter = GetLyraCharacterFromActorInfo())
		{
			//hide hand weapon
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
				int32 GrenadeID = GetCurEquipmentGrenadeID();
				if (LyraCharacter->IsLocallyControlled() && GrenadeID > 0)
				{
					FRotator SpawnRotation = LyraCharacter->GetControlRotation();
					FRotator CharacterRotation = LyraCharacter->GetActorRotation();
					FVector SpawnLocation = LyraCharacter->GetActorLocation() + CharacterRotation.RotateVector(ThrowGrenadeDataAsset->GrenadeOffSet);
					FTransform SpawnTransform(SpawnRotation, SpawnLocation);
					
					FDataRegistryId GrenadeDataID = FDataRegistryId(FName("GrenadeType"), FName(*FString::FromInt(GrenadeID)));
					float ExtraSpeed = CalculateDiveSpeed();
					FProjectileLaunchParams Params = FProjectileLaunchParams(SpawnTransform, GrenadeDataID, ExtraSpeed);
					ProjectileComponent->PredictLaunchGrenade(Params);
				}
			}
			LyraCharacter->GetNeonCharacterState().RemoveState(ENeonCharacterState::ThrowingGrenade);
			CommitAbility(CurrentSpecHandle, GetCurrentActorInfo(), GetCurrentActivationInfo());
		}
	}
	else if (EventTag == ThrowGrenadeDataAsset->HoldBackEventTag)
	{
		if (ULyraEquipmentInstance* EquipmentInstance = GetAssociatedEquipment())
		{
			if (ANeonEquipmentShowActor* ShowActor = Cast<ANeonEquipmentShowActor>(EquipmentInstance->GetShowActor()))
			{
				if (USkeletalMeshComponent* SMC = ShowActor->GetShowSkeletalMesh())
				{
					SMC->SetVisibility(true);
				}
			}
		}
	}
}

void UNeonGameplayAbility_ThrowGrenade::OnInputReleasedCallback(float TimeHeld)
{
	if (!IsBarActive())
	{
		K2_EndAbility();
		return;
	}
	if (bIsAiming)
	{
		NEON_UE_LOG(this, LogNeonCharacterAbility, Warning, TEXT("[ThrowGrenade] OnInputReleasedCallback -> ReleaseAbility (TimeHeld: %f)"), TimeHeld);
		ReleaseAbility();
	}
}

int32 UNeonGameplayAbility_ThrowGrenade::GetCurEquipmentGrenadeID()
{
	UNeonBackpackComponent* BackpackComponent = GetNeonBackpackComponent(GetCurrentActorInfo());
	if (!IsValid(BackpackComponent)) return 0;
	return BackpackComponent->GetWheelSelectGrenadeID();
}

void UNeonGameplayAbility_ThrowGrenade::ReleaseAbility()
{
	if (!IsBarActive())
	{
		NEON_UE_LOG(this, LogNeonCharacterAbility, Warning, TEXT("[ThrowGrenade] ReleaseAbility -> K2_EndAbility (Path 1: IsBarActive failed)"));
		K2_EndAbility();
		return;
	}

	// 原有的bIsAiming保护 - 防止重复调用
	if (!bIsAiming)
	{
		NEON_UE_LOG(this, LogNeonCharacterAbility, Warning, TEXT("[ThrowGrenade] ReleaseAbility -> Not aiming, aborting"));
		return;
	}

	bIsAiming = false;
	GetWorld()->GetTimerManager().ClearTimer(MaxHoldTimerHandle);
	if (ThrowGrenadeDataAsset && ThrowGrenadeDataAsset->bEnablePath)
	{
		ALyraCharacter* LyraCharacter = GetLyraCharacterFromActorInfo();
		if (LyraCharacter)
		{
			if(UNeonProjectileComponent* ProjectileComponent = LyraCharacter->GetComponentByClass<UNeonProjectileComponent>())
			{
				ProjectileComponent->EnablePathPrediction(false,nullptr,NAME_None,FDataRegistryId());
			}
		}
	}

	// 显式停止 Hold Task
	if (HoldTask)
	{
		HoldTask->ExternalCancel();
	}

	// 播放投掷动画
	FGameplayTagContainer GameplayTagContainer = FGameplayTagContainer(ThrowGrenadeDataAsset->ReleaseEventTag);
	GameplayTagContainer.AddTag(ThrowGrenadeDataAsset->HoldBackEventTag);
	if (UAnimMontage* Montage = GetMontageByMontageStateFromCHT(ENeonWeaponMontageState::ThrowGrenade))
	{
		ThrowTask = UNeonAbilityTask_PlayMontageWaitForEvent::PlayMontageAndWaitForEvent(
			this, NAME_None, Montage, GameplayTagContainer, 1.0f, NAME_None, false, 1.0f);
		if (ThrowTask)
		{
			ThrowTask->OnBlendOut.AddDynamic(this, &UNeonGameplayAbility_ThrowGrenade::OnThrowMontageEnded);
			ThrowTask->OnCompleted.AddDynamic(this, &UNeonGameplayAbility_ThrowGrenade::OnThrowMontageEnded);
			ThrowTask->OnInterrupted.AddDynamic(this, &UNeonGameplayAbility_ThrowGrenade::OnThrowMontageEnded);
			ThrowTask->OnCancelled.AddDynamic(this, &UNeonGameplayAbility_ThrowGrenade::OnThrowMontageEnded);
			ThrowTask->EventReceived.AddDynamic(this, &UNeonGameplayAbility_ThrowGrenade::OnMontageEventReceived);
			ThrowTask->ReadyForActivation();
		}
		else
		{
			NEON_UE_LOG(this, LogNeonCharacterAbility, Warning, TEXT("[ThrowGrenade] ReleaseAbility -> K2_EndAbility (Path 2: ThrowTask creation failed)"));
			K2_EndAbility();
		}
	}
	else
	{
		NEON_UE_LOG(this, LogNeonCharacterAbility, Warning, TEXT("[ThrowGrenade] ReleaseAbility -> K2_EndAbility (Path 3: Failed to get Throw montage)"));
		K2_EndAbility();
	}
}

void UNeonGameplayAbility_ThrowGrenade::OnMaxHoldTimeReached()
{
	NEON_UE_LOG(this, LogNeonCharacterAbility, Warning, TEXT("[ThrowGrenade] OnMaxHoldTimeReached -> ReleaseAbility (Timer triggered)"));
	ReleaseAbility();
}

FNeonWeaponMontageInFilter UNeonGameplayAbility_ThrowGrenade::ConstructFilter(ENeonWeaponMontageState MontageState)
{
	FNeonWeaponMontageInFilter InFilter;
	
	ALyraCharacter* Owner = GetLyraCharacterFromActorInfo();
	if (!Owner) return InFilter;
	
	ALyraPlayerState* OwnerPS = Cast<ALyraPlayerState>(Owner->GetPlayerState());
	if (!OwnerPS) return InFilter;
	
	bool bIsMale = OwnerPS->GetSexIsMale();
	bool bAiming = Owner->GetNeonCharacterState().HasState(ENeonCharacterState::GunADS) || Owner->GetNeonCharacterState().HasState(ENeonCharacterState::ThrowingGrenade);
	bool bIsProne = Owner->GetNeonCharacterState().HasState(ENeonCharacterState::Prone);
	bool bIsCrouch = Owner->GetNeonCharacterState().HasState(ENeonCharacterState::Crouch);
	int32 HeroID = OwnerPS->GetRealHeroID();
	
	//InFilter.bIsMale = bIsMale;
	InFilter.bIsMale = true;
	InFilter.bIsAiming = bAiming;
	InFilter.bIsCrouch = bIsCrouch;
	InFilter.bIsProne = bIsProne;
	InFilter.MontageState = MontageState;
	InFilter.HeroID = HeroID;
	InFilter.Owner = Owner;

	return InFilter;
}

UAnimMontage* UNeonGameplayAbility_ThrowGrenade::GetMontageByMontageStateFromCHT(ENeonWeaponMontageState MontageState)
{
	const UNeonProjectileWeaponDataAsset* ProjectileWeaponDataAsset = GetProjectileWeaponDataAsset();
	if (!IsValid(ProjectileWeaponDataAsset)) return nullptr;
	
	if (ProjectileWeaponDataAsset -> ThrowMontageChooser)
	{
		FNeonWeaponMontageInFilter InFilter = ConstructFilter(MontageState);
		FNeonWeaponMontageOutFilter OutFilter;
		return UNeonBlueprintFunctionLibrary::EvaluateAnimationFromWeaponMontageFilter(ProjectileWeaponDataAsset -> ThrowMontageChooser, InFilter, OutFilter);
	}
	return nullptr;
}

const UNeonProjectileWeaponDataAsset* UNeonGameplayAbility_ThrowGrenade::GetProjectileWeaponDataAsset() const
{
	if (ULyraWeaponInstance* ShootWeaponInstance = Cast<ULyraWeaponInstance>(GetAssociatedEquipment()))
	{
		if (UNeonProjectileWeaponDataAsset* ProjectileWeaponDataAsset = Cast<UNeonProjectileWeaponDataAsset>(ShootWeaponInstance->GetWeaponData()))
		{
			return ProjectileWeaponDataAsset;
		}
	}
	return nullptr;
}

void UNeonGameplayAbility_ThrowGrenade::OnThrowMontageEnded(FGameplayTag EventTag, FGameplayEventData EventData)
{
	ThrowTask = nullptr;
	K2_EndAbility();
}

void UNeonGameplayAbility_ThrowGrenade::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
                                                        const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(MaxHoldTimerHandle);
	}

	// Clean up all Task references
	if (WaitInputReleaseTask)
	{
		WaitInputReleaseTask->OnRelease.Clear();
		WaitInputReleaseTask = nullptr;
	}

	if (PreThrowTask)
	{
		PreThrowTask->OnBlendOut.Clear();
		PreThrowTask->OnInterrupted.Clear();
		PreThrowTask->OnCancelled.Clear();
		PreThrowTask = nullptr;
	}

	if (HoldTask)
	{
		HoldTask->ExternalCancel();
		HoldTask = nullptr;
	}

	if (ThrowTask)
	{
		ThrowTask->OnBlendOut.Clear();
		ThrowTask->OnCompleted.Clear();
		ThrowTask->OnInterrupted.Clear();
		ThrowTask->OnCancelled.Clear();
		ThrowTask->EventReceived.Clear();
		ThrowTask = nullptr;
	}

	//设置准心
	if (ThrowGrenadeDataAsset && ThrowGrenadeDataAsset->HideReticleWidget)
	{
		ALyraCharacter *LyraCharacter = GetLyraCharacterFromActorInfo();
		UNeonBlueprintFunctionLibrary::SetReticleWidgetState(LyraCharacter,true,EHiddenCrossHairSource::ThrowGrenade);
	}

	//保底逻辑 防止手雷显示不出来的问题
	if (ULyraEquipmentInstance* EquipmentInstance = GetAssociatedEquipment())
	{
		if (ANeonEquipmentShowActor* ShowActor = Cast<ANeonEquipmentShowActor>(EquipmentInstance->GetShowActor()))
		{
			if (USkeletalMeshComponent* SMC = ShowActor->GetShowSkeletalMesh())
			{
				SMC->SetVisibility(true);  // 确保武器可见
			}
		}
	}
	
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
	// 状态恢复（兜底保证）目前在ThrowGrenade 蒙太奇上贴通知提前触发 
	// ALyraCharacter* LyraCharacter = GetLyraCharacterFromActorInfo();
	// if (LyraCharacter)
	// {
	// 	LyraCharacter->GetNeonCharacterState().RemoveState(ENeonCharacterState::ThrowingGrenade);
	//
	// 	ULyraAbilitySystemComponent* LyraAbilitySystemComponent = LyraCharacter->GetLyraAbilitySystemComponent();
	// 	if (nullptr != LyraAbilitySystemComponent)
	// 	{
	// 		if (!(LyraCharacter->GetNeonCharacterState().bHoldGun || LyraCharacter->GetNeonCharacterState().bDive))
	// 		{
	// 			FGameplayAbilitySpec* GameplayAbilitySpec = LyraAbilitySystemComponent->GetAbilitySpecByInputTag(FGameplayTag::RequestGameplayTag(FName(TEXT("InputTag.Ability.Neon.Sprint"))));
	// 			if (nullptr != GameplayAbilitySpec && (GameplayAbilitySpec->InputHold || (!LyraCharacter->bHoldSprint && LyraCharacter->bInputPressSprint)))
	// 			{
	// 				FGameplayEventData EventData;
	// 				LyraAbilitySystemComponent->HandleGameplayEvent(UNeonGameplayGlobalGameSetting::GetTriggerTagSprint(), &EventData);
	// 			}
	// 			else
	// 			{
	// 				LyraCharacter->SetGait4GameplayTag(UNeonGameplayGlobalGameSetting::GetLocomotionGaitModeRun(), false);
	// 			}
	// 			LyraCharacter->SetRotationMode4GameplayTag(UNeonGameplayGlobalGameSetting::GetLocomotionRotationModePivotal());
	// 		}
	// 	}
	//
	// 	if (ThrowGrenadeDataAsset && ThrowGrenadeDataAsset->HideReticleWidget)
	// 	{
	// 		UNeonBlueprintFunctionLibrary::SetReticleWidgetState(LyraCharacter, true);
	// 	}
	// }
}