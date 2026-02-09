// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonHeroHitComponent.h"

#include "AbilitySystemComponent.h"
#include "AbilitySystem/Abilities/LyraGameplayAbility.h"
#include "AkAudioEvent.h"
#include "AkGameplayStatics.h"
#include "IObjectChooser.h"
#include "PhysicsControlComponent.h"
#include "TimerManager.h"
#include "Animation/AnimInstance.h"
#include "Base/Hit/HitReactionComponent.h"
#include "Character/LyraCharacter.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkinnedAsset.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "UniversalObjectLocators/AnimInstanceLocatorFragment.h"
#include "Net/UnrealNetwork.h"
#include "Runtime/Engine/Classes/Engine/World.h"
#include "RootMotion/VMM_AnimInstance.h"
#include "Chooser.h"
#include "Base/Hit/NeonHitCommon.h"
#include "Tools/NeonBlueprintFunctionLibrary.h"
#include "AbilitySystem/Abilities/HitReact/NeonGameplayAbility_HitReact_Light.h"
#include "AbilitySystem/Abilities/HitReact/NeonGameplayAbility_Ragdoll.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"

FGameplayAbilityTargetDataHandle FNeonGameplayAbilityTargetData_HitReaction::MakeTargetDataHandle(EHeroHitDirection InHitDirection, float InDamage, FGameplayTagContainer InDamageTags,
                                                                                                  FVector InHitWorldDirection)
{
	FGameplayAbilityTargetDataHandle ReturnDataHandle;

	FNeonGameplayAbilityTargetData_HitReaction* Data = new FNeonGameplayAbilityTargetData_HitReaction();
	Data->HitDirection = InHitDirection;
	Data->Damage = InDamage;
	Data->DamageTags = InDamageTags;
	Data->HitWorldDirection = InHitWorldDirection;

	ReturnDataHandle.Add(Data);

	return ReturnDataHandle;
}

bool FNeonGameplayAbilityTargetData_HitReaction::NetSerialize(FArchive& Ar, UPackageMap* Map, bool& bOutSuccess)
{
	Ar << HitDirection;
	Ar << Damage;
	Ar << HitWorldDirection;
	DamageTags.NetSerialize(Ar, Map, bOutSuccess);
	bOutSuccess = true;
	return true;
}

FGameplayAbilityTargetDataHandle FNeonGameplayAbilityTargetData_Ragdoll::MakeTargetDataHandle(FVector InHitDirection, float InHitImpulseStrength)
{
	FGameplayAbilityTargetDataHandle ReturnDataHandle;

	FNeonGameplayAbilityTargetData_Ragdoll* Data = new FNeonGameplayAbilityTargetData_Ragdoll();
	Data->HitDirection = InHitDirection;
	Data->HitImpulseStrength = InHitImpulseStrength;
	ReturnDataHandle.Add(Data);

	return ReturnDataHandle;
}

bool FNeonGameplayAbilityTargetData_Ragdoll::NetSerialize(FArchive& Ar, UPackageMap* Map, bool& bOutSuccess)
{
	Ar << HitDirection;
	Ar << HitImpulseStrength;

	bOutSuccess = true;
	return true;
}

UNeonHeroHitComponent::UNeonHeroHitComponent(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer), OwnerCharacter(nullptr)
{
	PrimaryComponentTick.bCanEverTick = true;
	CurrentCooldownEndTime = 0.0f;
	CurrentRagdollCooldownEndTime = 0.0f;
	bIsRagdoll = false;
	SetIsReplicatedByDefault(true);
	
	LightHitReactTriggerTag = FGameplayTag::RequestGameplayTag(FName("TriggerTag.Hero.Alive.Passive.HitReactionLight"));
	RagdollTriggerTag = FGameplayTag::RequestGameplayTag(FName("TriggerTag.Hero.StatusChange.Ragdoll"));
}

void UNeonHeroHitComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);

    DOREPLIFETIME(UNeonHeroHitComponent, bIsRagdoll);
    DOREPLIFETIME(UNeonHeroHitComponent, bFaceUp);
}

void UNeonHeroHitComponent::BeginPlay()
{
	Super::BeginPlay();
	OwnerCharacter = Cast<ALyraCharacter>(GetOwner());
	BindDamageEventReceived();
}

void UNeonHeroHitComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	OwnerCharacter = Cast<ALyraCharacter>(GetOwner());
	UnbindDamageEventReceived();
	Super::EndPlay(EndPlayReason);
}

void UNeonHeroHitComponent::OnCharacterDeathStart()
{
	OwnerCharacter = Cast<ALyraCharacter>(GetOwner());
	UnbindDamageEventReceived();
	EndHitRelatedAbilities();

	bIsPlayingImpactSound = false;
	CurrentHitReactionSoundCooldownEndTime = 0.f;
	CurrentCooldownEndTime = 0.f;
}

void UNeonHeroHitComponent::OnCharacterDeathFinished()
{
	OwnerCharacter = Cast<ALyraCharacter>(GetOwner());
	UnbindDamageEventReceived();
	EndHitRelatedAbilities();

	bIsPlayingImpactSound = false;
	CurrentHitReactionSoundCooldownEndTime = 0.f;
	CurrentCooldownEndTime = 0.f;
	CurrentRagdollCooldownEndTime = 0.f;
	RagdollTargetLocation = FVector::ZeroVector;
	RagdollVelocity = FVector::ZeroVector;
	bGrounded = false;
	bFaceUp = false;
	RagdollStartTime = 0.f;

	if (bIsRagdoll && GetOwnerRole() >= ROLE_Authority)
	{
		MulticastStopRagdoll();
	}

	SetComponentTickEnabled(false);
}

void UNeonHeroHitComponent::OnCharacterRespawn()
{
	OwnerCharacter = Cast<ALyraCharacter>(GetOwner());

	SetComponentTickEnabled(true);
	EndHitRelatedAbilities();

	bIsPlayingImpactSound = false;
	CurrentHitReactionSoundCooldownEndTime = 0.f;
	CurrentCooldownEndTime = 0.f;
	CurrentRagdollCooldownEndTime = 0.f;
	RagdollTargetLocation = FVector::ZeroVector;
	RagdollVelocity = FVector::ZeroVector;
	bGrounded = false;
	bFaceUp = false;
	RagdollStartTime = 0.f;

	if (bIsRagdoll && GetOwnerRole() >= ROLE_Authority)
	{
		MulticastStopRagdoll();
	}

	BindDamageEventReceived();
}

void UNeonHeroHitComponent::BindDamageEventReceived()
{
	OwnerCharacter = Cast<ALyraCharacter>(GetOwner());
	if (!OwnerCharacter)
	{
		return;
	}

	if (auto* HitReactionComponent = OwnerCharacter->FindComponentByClass<UHitReactionComponent>())
	{
		HitReactionComponent->OnDamageEventReceived.AddUniqueDynamic(this, &UNeonHeroHitComponent::OnDamageReceived);
	}
}

void UNeonHeroHitComponent::UnbindDamageEventReceived()
{
	OwnerCharacter = Cast<ALyraCharacter>(GetOwner());
	if (!OwnerCharacter)
	{
		return;
	}

	if (auto* HitReactionComponent = OwnerCharacter->FindComponentByClass<UHitReactionComponent>())
	{
		HitReactionComponent->OnDamageEventReceived.RemoveDynamic(this, &UNeonHeroHitComponent::OnDamageReceived);
	}
}

void UNeonHeroHitComponent::EndHitRelatedAbilities()
{
	if (!OwnerCharacter)
	{
		return;
	}

	UAbilitySystemComponent* ASC = OwnerCharacter->GetAbilitySystemComponent();
	if (!ASC)
	{
		return;
	}

	TArray<FGameplayAbilitySpec>& GameplayAbilitySpecs = ASC->GetActivatableAbilities();
	for (FGameplayAbilitySpec& Spec : GameplayAbilitySpecs)
	{
		if (!Spec.IsActive() || Spec.GetPrimaryInstance() == nullptr)
		{
			continue;
		}

		UGameplayAbility* AbilityInstance = Spec.GetPrimaryInstance();
		const bool bIsHitReactSpec = AbilityInstance->GetClass()->IsChildOf(UNeonGameplayAbility_HitReact_Light::StaticClass());
		const bool bIsRagdollSpec = AbilityInstance->GetClass()->IsChildOf(UNeonGameplayAbility_Ragdoll::StaticClass());
		if (!bIsHitReactSpec && !bIsRagdollSpec)
		{
			continue;
		}

		if (auto* LyraGameplayAbility = Cast<ULyraGameplayAbility>(AbilityInstance))
		{
			LyraGameplayAbility->K2_EndAbility();
		}
	}
}

bool UNeonHeroHitComponent::IsRagdollAbilityActive() const
{
	if (!OwnerCharacter)
	{
		return false;
	}

	UAbilitySystemComponent* ASC = OwnerCharacter->GetAbilitySystemComponent();
	if (!ASC)
	{
		return false;
	}

	const TArray<FGameplayAbilitySpec>& GameplayAbilitySpecs = ASC->GetActivatableAbilities();
	for (const FGameplayAbilitySpec& Spec : GameplayAbilitySpecs)
	{
		if (!Spec.IsActive())
		{
			continue;
		}

		const UGameplayAbility* AbilityCDO = Spec.Ability;
		if (AbilityCDO && AbilityCDO->GetClass()->IsChildOf(UNeonGameplayAbility_Ragdoll::StaticClass()))
		{
			return true;
		}
	}

	return false;
}

void UNeonHeroHitComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (bIsRagdoll)
	{
		RefreshRagdoll(DeltaTime);
	}

	if (bIsRagdoll && GetOwnerRole() >= ROLE_Authority && GetWorld() && HitConfig)
	{
		const float CurrentTime = GetWorld()->GetTimeSeconds();
		if (RagdollStartTime <= 0.f)
		{
			RagdollStartTime = CurrentTime;
		}

		const float GraceTime = FMath::Max(0.5f, HitConfig->InitialDelay);
		if ((CurrentTime - RagdollStartTime) >= GraceTime && !IsRagdollAbilityActive())
		{
			StopRagdoll();
		}
	}
}

bool UNeonHeroHitComponent::IsRagdollingAllowedToStart() const
{
	if (!OwnerCharacter || !OwnerCharacter->GetMesh())
		return false;

	if (bIsRagdoll)
		return false;

	return (OwnerCharacter->GetMesh()->GetBodyInstance(FName("Pelvis")) != nullptr);
}

bool UNeonHeroHitComponent::IsRagdollingAllowedToStop() const
{
	return bIsRagdoll;
}

void UNeonHeroHitComponent::OnImpactSoundCallback(EAkCallbackType CallbackType, UAkCallbackInfo* CallbackInfo)
{
	if (CallbackType == EAkCallbackType::EndOfEvent)
	{
		bIsPlayingImpactSound = false;
	}
}

void UNeonHeroHitComponent::PostImpactSound(const FRepDamageInfo& DamageInfo)
{
	if (!HitConfig || !OwnerCharacter)
	{
		return;
	}

	if (bIsPlayingImpactSound)
	{
		return;
	}

	FNeonImpactSoundFilter InFilter;
	InFilter.DamageTag = FGameplayTagContainer(DamageInfo.GetDamageTypeTag());
	FNeonImpactSoundOutputFilter OutFilter;

	UAkAudioEvent* OutputEvent = UNeonBlueprintFunctionLibrary::EvaluateFromHitFilterGeneric<FNeonImpactSoundFilter, FNeonImpactSoundOutputFilter, UAkAudioEvent>(
		HitConfig->ImpactSoundChooser.LoadSynchronous(), InFilter, OutFilter);

	UAkGameplayStatics::SetSwitch(OutFilter.OutputSwitch, OwnerCharacter);

	bIsPlayingImpactSound = true;

	int32 CallbackMask = 1 << static_cast<int32>(EAkCallbackType::EndOfEvent);

	FOnAkPostEventCallback PostEventCallback;
	PostEventCallback.BindUFunction(this, "OnImpactSoundCallback");

	UAkGameplayStatics::PostEvent(
		OutputEvent,
		OwnerCharacter,
		CallbackMask,
		PostEventCallback,
		true
	);
}

void UNeonHeroHitComponent::PostHitReactionSound(const FRepDamageInfo& DamageInfo)
{
	if (!HitConfig || !OwnerCharacter)
	{
		return;
	}

	float CurrentTime = GetWorld()->GetTimeSeconds();
	if (CurrentHitReactionSoundCooldownEndTime > CurrentTime)
	{
		return;
	}
	
	float AbsDamage = FMath::Abs(DamageInfo.GetDamage());
	if (AbsDamage <= 0)
	{
		return;
	}
	
	CurrentHitReactionSoundCooldownEndTime = CurrentTime + HitConfig->HitReactionSoundCooldown;
	if (AbsDamage > HitConfig->HitThreshold)
	{
		UAkGameplayStatics::PostEvent(
			HitConfig->HeavyHitSound.LoadSynchronous(),
			OwnerCharacter,
			0,
			FOnAkPostEventCallback(),
			true
		);
	}
	else
	{
		UAkGameplayStatics::PostEvent(
			HitConfig->LightHitSound.LoadSynchronous(),
			OwnerCharacter,
			0,
			FOnAkPostEventCallback(),
			true
		);
	}
}

void UNeonHeroHitComponent::PostHitVfx(const FRepDamageInfo& DamageInfo)
{
	if (!HitConfig || !OwnerCharacter)
	{
		return;
	}

	UWorld* World = GetWorld();
	if (!World || World->GetNetMode() == NM_DedicatedServer)
	{
		return;
	}

	const UChooserTable* ChooserTable = HitConfig->HitVfxChooser.LoadSynchronous();

	FNeonHitVfxFilter InFilter;
	InFilter.DamageTag = FGameplayTagContainer(DamageInfo.GetDamageTypeTag());
	FNeonHitVfxOutputFilter OutFilter;

	UNiagaraSystem* SystemTemplate = UNeonBlueprintFunctionLibrary::EvaluateFromHitFilterGeneric<FNeonHitVfxFilter, FNeonHitVfxOutputFilter, UNiagaraSystem>(
		ChooserTable, InFilter, OutFilter);
	if (!SystemTemplate)
	{
		return;
	}

	FVector SpawnLocation = DamageInfo.GetHitLocation();
	if (SpawnLocation.IsNearlyZero(0.01f))
	{
		if (USkeletalMeshComponent* Mesh = OwnerCharacter->GetMesh())
		{
			const FName& SocketName = DamageInfo.GetHitSocketName();
			if (!SocketName.IsNone() && Mesh->DoesSocketExist(SocketName))
			{
				SpawnLocation = Mesh->GetSocketLocation(SocketName);
			}
		}
	}
	if (SpawnLocation.IsNearlyZero(0.01f))
	{
		SpawnLocation = OwnerCharacter->GetActorLocation();
	}

	FRotator SpawnRotation = OwnerCharacter->GetActorRotation();
	const FVector& ImpactNormal = DamageInfo.GetImpactNormal();
	if (!ImpactNormal.IsNearlyZero(0.01f))
	{
		SpawnRotation = (ImpactNormal * -1.0f).Rotation();
	}

	UNiagaraFunctionLibrary::SpawnSystemAtLocation(OwnerCharacter, SystemTemplate, SpawnLocation, SpawnRotation);
}

void UNeonHeroHitComponent::OnDamageReceived(const FRepDamageInfo& DamageInfo)
{
	if (!HitConfig || !OwnerCharacter)
	{
		return;
	}

	float AbsDamage = FMath::Abs(DamageInfo.GetDamage());

	if (AbsDamage > 0.f)
	{
		if (OwnerCharacter->IsLocallyControlled() || OwnerCharacter->GetNetMode() == NM_Standalone)
		{
			PostImpactSound(DamageInfo);
		}
		PostHitReactionSound(DamageInfo);
		PostHitVfx(DamageInfo);
	}

	if (!(OwnerCharacter->IsLocallyControlled() || OwnerCharacter->GetNetMode() == NM_Standalone))
	{
		return;
	}
	auto AbilitySystem = OwnerCharacter->GetAbilitySystemComponent();
	if (!AbilitySystem)
	{
		return;
	}

	if (DamageInfo.IsFatalDamage())
	{
		return;
	}

	float CurrentTime = GetWorld()->GetTimeSeconds();
	if (DamageInfo.GetHitVal() > HitConfig->RagdollThreshold && CurrentRagdollCooldownEndTime <= CurrentTime)
	{
		FVector CharacterLocation = OwnerCharacter->GetActorLocation();
		FVector DirectionVector = (CharacterLocation - DamageInfo.GetHitLocation());
		DirectionVector.Z = 0.f;
		DirectionVector = DirectionVector.GetSafeNormal();

		float YawAngleDeg = DirectionVector.Rotation().Yaw;
		float PitchAngleDeg = HitConfig->RagdollVerticalAngleDegrees;
		FRotator RotatorWithPitchAndYaw = FRotator(PitchAngleDeg, YawAngleDeg, 0.f);
		FVector RotatedDirection = RotatorWithPitchAndYaw.Vector();
		float RawStrength = (DamageInfo.GetHitVal() - HitConfig->RagdollThreshold) * HitConfig->RagdollScale;

		FGameplayAbilityTargetDataHandle TargetData = FNeonGameplayAbilityTargetData_Ragdoll::MakeTargetDataHandle(
			RotatedDirection, RawStrength);

		FGameplayEventData NewEventData;
		NewEventData.TargetData = TargetData;
		AbilitySystem->HandleGameplayEvent(RagdollTriggerTag, &NewEventData);

#if UE_ENABLE_DEBUG_DRAWING
		if (HitConfig->bDrawRagdollDirection)
		{
			FVector DebugLineEnd = CharacterLocation + RotatedDirection * 400.f;
			DrawDebugDirectionalArrow(
				GetWorld(),
				CharacterLocation,
				DebugLineEnd,
				60.f,
				FColor::Green,
				false,
				2.f,
				0,
				2.f
			);
		}
#endif
		return;
	}

	if (CurrentTime < CurrentCooldownEndTime)
	{
		return;
	}

	FGameplayTagContainer DamageContainer = FGameplayTagContainer(DamageInfo.GetDamageTypeTag());

	FVector CharacterLocation = OwnerCharacter->GetActorLocation();
	FVector DirectionVector = (CharacterLocation - DamageInfo.GetHitLocation()).GetSafeNormal();
	EHeroHitDirection HitDirection = CalculateHitDirection(DamageInfo.GetHitLocation());

	FGameplayEventData NewEventData;
	FGameplayAbilityTargetDataHandle TargetData = FNeonGameplayAbilityTargetData_HitReaction::MakeTargetDataHandle(HitDirection, AbsDamage, DamageContainer, DirectionVector);
	NewEventData.TargetData = TargetData;
	AbilitySystem->HandleGameplayEvent(LightHitReactTriggerTag, &NewEventData);
}

EHeroHitDirection UNeonHeroHitComponent::CalculateHitDirection(const FVector& HitLocation)
{
	if (!OwnerCharacter || HitLocation.IsNearlyZero())
	{
		return EHeroHitDirection::Front;
	}

	FVector CharacterLocation = OwnerCharacter->GetActorLocation();
	FRotator CharacterRotation = OwnerCharacter->GetActorRotation();

	FVector DirectionVector = (HitLocation - CharacterLocation).GetSafeNormal();
	FVector LocalHitDirection = CharacterRotation.UnrotateVector(DirectionVector);

	// 计算与前方向的夹角（弧度）
	float Angle = FMath::Atan2(LocalHitDirection.Y, LocalHitDirection.X);
	// 将弧度转换为度数
	float Degrees = FMath::RadiansToDegrees(Angle);
	// 确保角度在 0-360 范围内
	if (Degrees < 0)
	{
		Degrees += 360.0f;
	}

	// 将360度分成8个45度的扇区
	// 前方以0度为中心，±22.5度为范围
	if (Degrees >= 337.5f || Degrees < 22.5f)
	{
		return EHeroHitDirection::Front;
	}
	else if (Degrees >= 22.5f && Degrees < 67.5f)
	{
		return EHeroHitDirection::FrontRight;
	}
	else if (Degrees >= 67.5f && Degrees < 112.5f)
	{
		return EHeroHitDirection::Right;
	}
	else if (Degrees >= 112.5f && Degrees < 157.5f)
	{
		return EHeroHitDirection::BackRight;
	}
	else if (Degrees >= 157.5f && Degrees < 202.5f)
	{
		return EHeroHitDirection::Back;
	}
	else if (Degrees >= 202.5f && Degrees < 247.5f)
	{
		return EHeroHitDirection::BackLeft;
	}
	else if (Degrees >= 247.5f && Degrees < 292.5f)
	{
		return EHeroHitDirection::Left;
	}
	else // Degrees >= 292.5f && Degrees < 337.5f
	{
		return EHeroHitDirection::FrontLeft;
	}
}

void UNeonHeroHitComponent::StartRagdoll(FVector HitDirection, float HitImpulseStrength)
{
	if (GetOwnerRole() <= ROLE_SimulatedProxy || !IsRagdollingAllowedToStart())
	{
		return;
	}

	// 主控客户端和服务器都立即执行
	MulticastStartRagdoll_Implementation(HitDirection, HitImpulseStrength);

	if (GetOwnerRole() >= ROLE_Authority)
	{
		// 服务器广播给其他客户端
		MulticastStartRagdoll(HitDirection, HitImpulseStrength);
	}
	else
	{
		// 主控客户端发送到服务器
		ServerStartRagdoll(HitDirection, HitImpulseStrength);
	}
}

void UNeonHeroHitComponent::ServerStartRagdoll_Implementation(FVector HitDirection, float HitImpulseStrength)
{
	if (IsRagdollingAllowedToStart())
	{
		MulticastStartRagdoll(HitDirection, HitImpulseStrength);
	}
}

void UNeonHeroHitComponent::MulticastStartRagdoll_Implementation(FVector HitDirection, float HitImpulseStrength)
{
	if (!IsRagdollingAllowedToStart() || !OwnerCharacter)
	{
		return;
	}

	USkeletalMeshComponent* Mesh = OwnerCharacter->GetMesh();
	if (!Mesh) return;


	if (UCharacterMovementComponent* MovementComponent = OwnerCharacter->GetCharacterMovement())
	{
		MovementComponent->SetMovementMode(MOVE_None);
		MovementComponent->NetworkSmoothingMode = ENetworkSmoothingMode::Disabled;
		MovementComponent->bIgnoreClientMovementErrorChecksAndCorrection = true;
	}

	if (UCapsuleComponent* CapsuleComp = OwnerCharacter->GetCapsuleComponent())
	{
		CapsuleComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}

	if (Mesh)
	{
		Mesh->bUpdateJointsFromAnimation = true;

		if (!Mesh->IsRunningParallelEvaluation() && Mesh->GetBoneSpaceTransforms().Num() > 0)
		{
			Mesh->UpdateRBJointMotors();
		}

		for (struct FBodyInstance* Body : Mesh->Bodies)
		{
			if (Body)
			{
				Body->SetUseCCD(true);
			}
		}
		GetWorld()->GetTimerManager().SetTimerForNextTick(FTimerDelegate::CreateWeakLambda(this, [Mesh, HitDirection, HitImpulseStrength](){
				Mesh->DetachFromComponent(FDetachmentTransformRules::KeepWorldTransform);
				Mesh->SetCollisionObjectType(ECC_PhysicsBody);
				Mesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
				Mesh->SetSimulatePhysics(true);
				Mesh->AddImpulse(HitDirection * HitImpulseStrength, FName("Pelvis"), true);
			}));
	}

	bIsRagdoll = true;
	RagdollStartTime = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;

	FBodyInstance* PelvisBody = Mesh->GetBodyInstance(FName("Pelvis"));
	if (PelvisBody && PelvisBody->IsValidBodyInstance())
	{
		FVector PelvisLocation;
		FPhysicsCommand::ExecuteRead(PelvisBody->ActorHandle, [this, &PelvisLocation](const FPhysicsActorHandle& ActorHandle)
		{
			PelvisLocation = FPhysicsInterface::GetTransform_AssumesLocked(ActorHandle, true).GetLocation();
		});

		if (GetOwnerRole() >= ROLE_Authority)
		{
			SetRagdollTargetLocation(FVector::ZeroVector);
		}

		if (OwnerCharacter->IsLocallyControlled() || (GetOwnerRole() >= ROLE_Authority && !OwnerCharacter->GetController()))
		{
			SetRagdollTargetLocation(PelvisLocation);
		}
	}
	UAbilitySystemComponent* ASC = OwnerCharacter->GetAbilitySystemComponent();
	if (!ASC)
	{
		return;
	}

	// if (!ASC->HasMatchingGameplayTag(RagdollCameraTag))
	// {
	// 	ASC->AddLooseGameplayTag(RagdollCameraTag);
	// }
	
	OwnerCharacter->StopAllMontage(0.1f);
}

void UNeonHeroHitComponent::StopRagdoll()
{
	if (GetOwnerRole() <= ROLE_SimulatedProxy || !IsRagdollingAllowedToStop() || !GetWorld())
	{
		return;
	}

	if (GetOwnerRole() >= ROLE_Authority)
	{
		float CurrentTime = GetWorld()->GetTimeSeconds();
		CurrentRagdollCooldownEndTime = CurrentTime + HitConfig->RagdollCooldownTime;
		MulticastStopRagdoll();
	}
	else
	{
		ServerStopRagdoll();
	}
}

void UNeonHeroHitComponent::ServerStopRagdoll_Implementation()
{
	if (IsRagdollingAllowedToStop())
	{
		MulticastStopRagdoll();
	}
}

void UNeonHeroHitComponent::MulticastStopRagdoll_Implementation()
{
	if (!IsRagdollingAllowedToStop())
	{
		return;
	}

	if (!OwnerCharacter) return;

	USkeletalMeshComponent* Mesh = OwnerCharacter->GetMesh();
	if (!Mesh) return;
	auto AnimInstance = Cast<UVMM_AnimInstance>(Mesh->GetAnimInstance());
	if (!AnimInstance) return;


	if (UCapsuleComponent* CapsuleComp = OwnerCharacter->GetCapsuleComponent())
	{
		CapsuleComp->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	}

	FBodyInstance* PelvisBody = Mesh->GetBodyInstance(FName("Pelvis"));
	FRotator PelvisRotation = FRotator::ZeroRotator;
	if (PelvisBody && PelvisBody->IsValidBodyInstance())
	{
		FPhysicsCommand::ExecuteRead(PelvisBody->ActorHandle, [&PelvisRotation](const FPhysicsActorHandle& ActorHandle)
		{
			PelvisRotation = FPhysicsInterface::GetTransform_AssumesLocked(ActorHandle, true).GetRotation().Rotator();
		});
	}

	bFaceUp = FMath::UnwindDegrees(PelvisRotation.Roll) > 0.0f;

	FRotator NewActorRotation = OwnerCharacter->GetActorRotation();
	NewActorRotation.Yaw = bFaceUp ? PelvisRotation.Yaw - 180.0f : PelvisRotation.Yaw;

	FVector NewActorLocation = RagdollTraceGround(bGrounded);
	OwnerCharacter->SetActorLocationAndRotation(NewActorLocation, NewActorRotation, false, nullptr, ETeleportType::TeleportPhysics);

	if (UCharacterMovementComponent* MovementComponent = OwnerCharacter->GetCharacterMovement())
	{
		if (bGrounded)
		{
			MovementComponent->SetMovementMode(MOVE_Walking);
		}
		else
		{
			MovementComponent->SetMovementMode(MOVE_Falling);
			MovementComponent->Velocity = RagdollVelocity;
		}
		MovementComponent->NetworkSmoothingMode = ENetworkSmoothingMode::Exponential;
		MovementComponent->bIgnoreClientMovementErrorChecksAndCorrection = false;
	}

	auto& PoseSnapshot = AnimInstance->SnapshotFinalRagdollPose();

	const auto PelvisTransform{Mesh->GetSocketTransform(FName("Pelvis"))};

	for (struct FBodyInstance* Body : Mesh->Bodies)
	{
		if (Body)
		{
			Body->SetUseCCD(false);
		}
	}

	Mesh->bUpdateJointsFromAnimation = false;
	Mesh->SetSimulatePhysics(false);
	Mesh->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Mesh->SetCollisionObjectType(ECC_Pawn);

	const auto& ActorTransform{OwnerCharacter->GetActorTransform()};

	Mesh->SetWorldLocationAndRotationNoPhysics(ActorTransform.TransformPositionNoScale(OwnerCharacter->GetBaseTranslationOffset()),
	                                           ActorTransform.TransformRotation(OwnerCharacter->GetBaseRotationOffset()).Rotator());

	Mesh->AttachToComponent(OwnerCharacter->GetCapsuleComponent(), FAttachmentTransformRules::KeepWorldTransform);

	if (Mesh->ShouldUseUpdateRateOptimizations())
	{
		Mesh->bEnableUpdateRateOptimizations = false;

		OwnerCharacter->GetWorldTimerManager().SetTimerForNextTick(FTimerDelegate::CreateWeakLambda(this, [this, &Mesh]
		{
			Mesh->bEnableUpdateRateOptimizations = true;
		}));
	}

	const auto& ReferenceSkeleton{Mesh->GetSkinnedAsset()->GetRefSkeleton()};

	const auto PelvisBoneIndex{ReferenceSkeleton.FindBoneIndex(FName("Pelvis"))};
	if (PelvisBoneIndex >= 0)
	{
		PoseSnapshot.LocalTransforms[PelvisBoneIndex] = PelvisTransform.GetRelativeTransform(Mesh->GetComponentTransform());
	}

	bIsRagdoll = false;
	RagdollStartTime = 0.f;
	UAbilitySystemComponent* ASC = OwnerCharacter->GetAbilitySystemComponent();
	if (!ASC)
	{
		return;
	}

	// if (ASC->HasMatchingGameplayTag(RagdollCameraTag))
	// {
	// 	ASC->RemoveLooseGameplayTag(RagdollCameraTag);
	// }
}

UAnimMontage* UNeonHeroHitComponent::SelectGetUpMontage() const
{
	if (!HitConfig)
	{
		return nullptr;
	}

	if (!bGrounded)
	{
		return nullptr;
	}

	FNeonHitFilter HitFilter;
	HitFilter.HitType = EHeroHitType::Ragdoll;
	HitFilter.bFaceDown = !bFaceUp;
	FNeonHitOutputFilter OutFilter;
	return UNeonBlueprintFunctionLibrary::EvaluateFromHitFilterGeneric<FNeonHitFilter, FNeonHitOutputFilter, UAnimMontage>(HitConfig->AnimationChooser.LoadSynchronous(), HitFilter, OutFilter);
}

UNeonHitDataAsset* UNeonHeroHitComponent::GetHitConfig()
{
	return HitConfig;
}

void UNeonHeroHitComponent::SetRagdollTargetLocation(const FVector& NewTargetLocation)
{
    if (RagdollTargetLocation != NewTargetLocation)
    {
        RagdollTargetLocation = NewTargetLocation;

        if (GetOwnerRole() == ROLE_AutonomousProxy)
        {
            ServerSetRagdollTargetLocation(FVector_NetQuantize(RagdollTargetLocation));
        }
        else if (GetOwnerRole() >= ROLE_Authority)
        {
            MulticastSetRagdollTargetLocation(FVector_NetQuantize(RagdollTargetLocation));
        }
    }
}

void UNeonHeroHitComponent::ServerSetRagdollTargetLocation_Implementation(const FVector_NetQuantize& NewTargetLocation)
{
    SetRagdollTargetLocation(NewTargetLocation);
}

void UNeonHeroHitComponent::MulticastSetRagdollTargetLocation_Implementation(const FVector_NetQuantize& NewTargetLocation)
{
	const bool bLocallyControlled = OwnerCharacter->IsLocallyControlled() ||
	(GetOwnerRole() >= ROLE_Authority && !OwnerCharacter->GetController());
	if (!bLocallyControlled)
	{
		RagdollTargetLocation = NewTargetLocation;
	}
}

void UNeonHeroHitComponent::RefreshRagdoll(float DeltaTime)
{
    if (!bIsRagdoll || !OwnerCharacter)
    {
        return;
    }

    USkeletalMeshComponent* Mesh = OwnerCharacter->GetMesh();
    if (!Mesh) return;
    FBodyInstance* PelvisBody = Mesh->GetBodyInstance(FName("Pelvis"));
    FVector PelvisLocation;
    if (PelvisBody && PelvisBody->IsValidBodyInstance())
    {
        FPhysicsCommand::ExecuteRead(PelvisBody->ActorHandle, [this, &PelvisLocation](const FPhysicsActorHandle& ActorHandle)
        {
            PelvisLocation = FPhysicsInterface::GetTransform_AssumesLocked(ActorHandle, true).GetLocation();
            RagdollVelocity = FPhysicsInterface::GetLinearVelocity_AssumesLocked(ActorHandle);
        });
    }

	const bool bLocallyControlled = OwnerCharacter->IsLocallyControlled() ||
		(GetOwnerRole() >= ROLE_Authority && !OwnerCharacter->GetController());

	if (bLocallyControlled)
	{
		SetRagdollTargetLocation(PelvisLocation);
	}

	OwnerCharacter->SetActorLocation(RagdollTraceGround(bGrounded), false, nullptr, ETeleportType::TeleportPhysics);

	if (!bLocallyControlled && !RagdollTargetLocation.IsZero())
	{
		static constexpr auto PullForce = 750.0f;

		const FName PullForceBoneName = FName("Pelvis");
		auto* PullForceBody = Mesh->GetBodyInstance(PullForceBoneName);

		if (PullForceBody && PullForceBody->IsValidBodyInstance())
		{
			FPhysicsCommand::ExecuteWrite(PullForceBody->ActorHandle, [this](const FPhysicsActorHandle& ActorHandle)
			{
				if (!FPhysicsInterface::IsRigidBody(ActorHandle))
				{
					return;
				}

				const FVector PullForceVector =
					RagdollTargetLocation - FPhysicsInterface::GetTransform_AssumesLocked(ActorHandle, true).GetLocation();

				static constexpr auto MinPullForceDistance = 5.0f;
				static constexpr auto MaxPullForceDistance = 50.0f;

				if (PullForceVector.SizeSquared() > FMath::Square(MinPullForceDistance))
				{
					FPhysicsInterface::AddForce_AssumesLocked(
						ActorHandle, PullForceVector.GetClampedToMaxSize(MaxPullForceDistance) * PullForce, true, true);
				}
			});
		}
	}
}

FVector UNeonHeroHitComponent::RagdollTraceGround(bool& bInGrounded) const
{
	if (!OwnerCharacter) return FVector::ZeroVector;

	FVector RagdollLocation = !RagdollTargetLocation.IsZero() ? RagdollTargetLocation : OwnerCharacter->GetActorLocation();

	UCapsuleComponent* CapsuleComp = OwnerCharacter->GetCapsuleComponent();
	const float CapsuleRadius = CapsuleComp->GetScaledCapsuleRadius();
	const float CapsuleHalfHeight = CapsuleComp->GetScaledCapsuleHalfHeight();

	const FVector TraceStart{RagdollLocation.X, RagdollLocation.Y, RagdollLocation.Z + 2.0f * CapsuleRadius};
	const FVector TraceEnd{RagdollLocation.X, RagdollLocation.Y, RagdollLocation.Z - CapsuleHalfHeight + CapsuleRadius};

	const ECollisionChannel CollisionChannel = OwnerCharacter->GetCharacterMovement()->UpdatedComponent->GetCollisionObjectType();

	FCollisionQueryParams QueryParams(TEXT("RagdollTrace"), false, OwnerCharacter);
	FCollisionResponseParams ResponseParams;
	OwnerCharacter->GetCharacterMovement()->InitCollisionParams(QueryParams, ResponseParams);

	FHitResult Hit;
	bInGrounded = GetWorld()->SweepSingleByChannel(Hit, TraceStart, TraceEnd,
	                                               FQuat::Identity, CollisionChannel,
	                                               FCollisionShape::MakeSphere(CapsuleRadius),
	                                               QueryParams, ResponseParams);

	return FVector{
		RagdollLocation.X,
		RagdollLocation.Y,
		bInGrounded ? Hit.Location.Z + CapsuleHalfHeight - CapsuleRadius + UCharacterMovementComponent::MIN_FLOOR_DIST : RagdollLocation.Z
	};
}
