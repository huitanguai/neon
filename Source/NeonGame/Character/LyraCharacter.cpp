// Copyright Epic Games, Inc. All Rights Reserved.

#include "LyraCharacter.h"

#include "AbilitySystem/LyraAbilitySystemComponent.h"
#include "AbilitySystem/NeonAbilitySystemListener.h"
#include "AbilitySystem/Attributes/LyraHealthSet.h"
#include "AbilitySystem/LyraAbilitySet.h"
#include "Camera/LyraCameraComponent.h"
#include "Character/LyraHealthComponent.h"
#include "Character/LyraPawnExtensionComponent.h"
#include "Character/LyraPawnData.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "LyraCharacterMovementComponent.h"
#include "LyraGameplayTags.h"
#include "LyraLogChannels.h"
#include "Net/UnrealNetwork.h"
#include "Player/LyraPlayerController.h"
#include "Player/LyraPlayerState.h"
#include "System/LyraSignificanceManager.h"
#include "TimerManager.h"
#include "Tools/NeonCustomGameplayCueManager.h"
#include "Tools/NeonGameplayGlobalGameSetting.h"
#include "CharacterComponent/Camera/NeonCameraDataComponent.h"
#include "GameFramework/GameplayCameraComponent.h"
#include "RootMotion/VMM_Library.h"
#include "Weapons/NeonShootWeaponInstance.h"
#include "AI/Component/NeonAIInteractionTargetComponent.h"
#include "CharacterComponent/NeonLogicFootStepComponent.h"
#include "Weapons/NeonWeaponStateComponent.h"
#include "GameModes/LyraGameMode.h"
#include "Components/GameFrameworkComponentManager.h"
#include "Inventory/LyraInventoryManagerComponent.h"
#include "Item/NeonBackpackComponent.h"
#include "NeonGame/Tools/NeonBlueprintFunctionLibrary.h"
#include "GroomComponent.h"
#include "AbilitySystem/Abilities/3CSkill/NeonGameplayAbility_Dive.h"
#include "CharacterComponent/NeonHeroHitComponent.h"
#include "CharacterComponent/SkeletalMesh/NeonCharacterSkeletalMeshComponent.h"
#include "Weapons/NeonGlobalWeaponSubsystem.h"
#include "Equipment/LyraEquipmentManagerComponent.h"
#include "AkGameplayStatics.h"
#include "AkAudioEvent.h"
#include "DataRegistrySubsystem.h"
#include "RootMotion/VMM_AnimInstance.h"
#include "RootMotion/VMM_GameplayAbility_Locomotion.h"
#include "Components/SkeletalMeshComponent.h"
#include "Weapons/NeonShootWeaponDataAsset.h"
#include "VisualLogger/VisualLogger.h"
#include "Weapons/NeonWeaponGlobalGameSetting.h"
#include "AbilitySystem/TargetData/NeonGameplayAbilityTargetData_Input.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "NiagaraSystem.h"
#include "RootMotion/VMM_MontageLibrary.h"
#include "Animation/AnimSequence.h"
#include "Tools/NeonLogSetting.h"
#include "Character/CharacterCompHookInterface.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(LyraCharacter)

class AActor;
class FLifetimeProperty;
class IRepChangedPropertyTracker;
class UInputComponent;

static FName NAME_LyraCharacterCollisionProfile_Capsule(TEXT("LyraPawnCapsule"));
static FName NAME_LyraCharacterCollisionProfile_Mesh(TEXT("LyraPawnMesh"));

namespace NeonCharacter
{
	// 客户端
	static FString DrawDir("0");
	FAutoConsoleVariableRef CVar_DrawDir(TEXT("NeonCharacter.DrawDir"), DrawDir, TEXT("画角色的控制器, 朝向, 输入方向; 0: 关闭, 1: 1P Client, 其他: 玩家的PlayerUID;"), ECVF_Cheat);
	static FString DrawLocation("0");
	FAutoConsoleVariableRef CVar_DrawLocation(TEXT("NeonCharacter.DrawLocation"), DrawLocation, TEXT("画角色的位置; 0: 关闭, 1: 1P Client, 其他: 玩家的PlayerUID;"), ECVF_Cheat);
	static bool bDrawInfo = false;
	FAutoConsoleVariableRef CVar_DrawInfo(TEXT("NeonCharacter.DrawInfo"), bDrawInfo, TEXT("屏幕和日志打印1P角色的状态信息"), ECVF_Cheat);
	static bool bLog3CState = false;
	FAutoConsoleVariableRef CVar_Log3CState(TEXT("NeonCharacter.Log3CState"), bLog3CState, TEXT("3C状态输出到Log, VLog"), ECVF_Cheat);
		
	// Server
	static FString DrawServerPlayer("0");
	FAutoConsoleVariableRef CVar_DrawServerPlayer(TEXT("NeonCharacter.DrawServerPlayer"), DrawServerPlayer, TEXT("使用服务器PlayerUID的数据同步到客户端, 在画指定PlayerUID的位置"), ECVF_Cheat);

#if WITH_EDITOR
	static bool bUpdateAnimationState = true;
	FAutoConsoleVariableRef CVar_UpdateAnimationState(TEXT("NeonCharacter.UpdateAnimationState"), bUpdateAnimationState, TEXT("enable or disable tick animation state"), ECVF_Cheat);
#endif
};


ALyraCharacter::ALyraCharacter(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer
		.SetDefaultSubobjectClass<ULyraCharacterMovementComponent>(ACharacter::CharacterMovementComponentName)
		.SetDefaultSubobjectClass<UNeonCharacterSkeletalMeshComponent>(MeshComponentName)
	)
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = true;

	SetNetCullDistanceSquared(900000000.0f);

	UCapsuleComponent* CapsuleComp = GetCapsuleComponent();
	check(CapsuleComp);
	CapsuleComp->InitCapsuleSize(40.0f, 90.0f);
	CapsuleComp->SetCollisionProfileName(NAME_LyraCharacterCollisionProfile_Capsule);
	
	USkeletalMeshComponent* MeshComp = GetMesh();
	check(MeshComp);
	MeshComp->SetRelativeRotation(FRotator(0.0f, -90.0f, 0.0f));  // Rotate mesh to be X forward since it is exported as Y forward.
	MeshComp->SetCollisionProfileName(NAME_LyraCharacterCollisionProfile_Mesh);

	ULyraCharacterMovementComponent* LyraMoveComp = CastChecked<ULyraCharacterMovementComponent>(GetCharacterMovement());
	LyraMoveComp->GravityScale = 1.0f;
	LyraMoveComp->MaxAcceleration = 2400.0f;
	LyraMoveComp->BrakingFrictionFactor = 1.0f;
	LyraMoveComp->BrakingFriction = 6.0f;
	LyraMoveComp->GroundFriction = 8.0f;
	LyraMoveComp->BrakingDecelerationWalking = 1400.0f;
	LyraMoveComp->bUseControllerDesiredRotation = false;
	LyraMoveComp->bOrientRotationToMovement = false;
	LyraMoveComp->RotationRate = FRotator(0.0f, 720.0f, 0.0f);
	LyraMoveComp->bAllowPhysicsRotationDuringAnimRootMotion = false;
	LyraMoveComp->GetNavAgentPropertiesRef().bCanCrouch = true;
	LyraMoveComp->bCanWalkOffLedgesWhenCrouching = true;
	LyraMoveComp->SetCrouchedHalfHeight(65.0f);

	LyraMoveComp->SetProneCapsuleCollisionComponent(ProneCapsule);

	PawnExtComponent = CreateDefaultSubobject<ULyraPawnExtensionComponent>(TEXT("PawnExtensionComponent"));
	PawnExtComponent->OnAbilitySystemInitialized_RegisterAndCall(FSimpleMulticastDelegate::FDelegate::CreateUObject(this, &ThisClass::OnAbilitySystemInitialized));
	PawnExtComponent->OnAbilitySystemUninitialized_Register(FSimpleMulticastDelegate::FDelegate::CreateUObject(this, &ThisClass::OnAbilitySystemUninitialized));
	
	AIInteractionTargetComponent = CreateDefaultSubobject<UNeonAIInteractionTargetComponent>(TEXT("AIInteractionTarget"));

	GroomEyeBrows = CreateDefaultSubobject<UGroomComponent>(TEXT("GroomEyeBrows"));
	GroomHair = CreateDefaultSubobject<UGroomComponent>(TEXT("GroomHair"));
	GroomEyeBrows->SetupAttachment(MeshComp);
	GroomHair->SetupAttachment(MeshComp);
	
	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = true;
	bUseControllerRotationRoll = false;

	BaseEyeHeight = 80.0f;
	CrouchedEyeHeight = 50.0f;

	if (HealthComponent)
	{
		HealthComponent->OnDeathStarted.AddDynamic(this, &ThisClass::OnDeathStarted);
		HealthComponent->OnDeathFinished.AddDynamic(this, &ThisClass::OnDeathFinished);
	}

	NeonHeroHitComponent = CreateDefaultSubobject<UNeonHeroHitComponent>(TEXT("NeonHeroHitComponent"));

	DefaultGaitGameplayTag = UNeonGameplayGlobalGameSetting::GetLocomotionGaitModeRun();
	CurrentGaitGameplayTag = UNeonGameplayGlobalGameSetting::GetLocomotionGaitModeRun();
	LastGaitGameplayTag = UNeonGameplayGlobalGameSetting::GetLocomotionGaitModeRun();
	DefaultPivotalGameplayTag = UNeonGameplayGlobalGameSetting::GetLocomotionRotationModePivotal();
	DefaultStanceGameplayTag = UNeonGameplayGlobalGameSetting::GetLocomotionStanceStand();
}

void ALyraCharacter::PreInitializeComponents()
{
	Super::PreInitializeComponents();
}

void ALyraCharacter::PostInitializeComponents()
{
	Super::PostInitializeComponents();
}

void ALyraCharacter::OnExperienceLoaded(const ULyraExperienceDefinition* /*CurrentExperience*/)
{
	if (ALyraGameMode* LyraGameMode = GetWorld()->GetAuthGameMode<ALyraGameMode>())
	{
		const ULyraPawnData* NewPawnData = LyraGameMode->GetPawnDataForCharacter(this);
		if (NewPawnData)
		{
			if (GetLocalRole() != ROLE_Authority)
			{
				return;
			}

			PawnExtComponent->SetPawnData(NewPawnData);

			if (!IsValid(this) || IsPendingKillPending() || !IsActorInitialized())
			{
				UE_LOG(LogLyra, Warning, TEXT("Attempted to OnExperienceLoaded on invalid or destroying character %s"),*GetNameSafe(this));
				return;
			}

			TMap<TObjectPtr<const ULyraAbilitySet>, FLyraAbilitySet_GrantedHandles> NewGrantedAbilitySets;
			
			for (const ULyraAbilitySet* AbilitySet : NewPawnData->AbilitySets)
			{
				if (AbilitySet)
				{
					FLyraAbilitySet_GrantedHandles GrantedHandles;
					AbilitySet->GiveToAbilitySystem(AbilitySystemComponent, &GrantedHandles);
					
					NewGrantedAbilitySets.Add(AbilitySet, GrantedHandles);
				}
			}

			GrantedAbilitySets = MoveTemp(NewGrantedAbilitySets);
			
			// Caching HeroID 在游戏开始时缓存角色ID
			if (nullptr != GetLyraPlayerState())
			{
				// 若角色ID已设值, 则跳过. 避免重复设值导致GM命令无法持续 
				if (GetLyraPlayerState()->GetHeroID().IsNone())
				{
					GetLyraPlayerState()->SetHeroID(FName(FString::FromInt(NewPawnData->DefaultHeroID)));
				}
			}
			
			UGameFrameworkComponentManager::SendGameFrameworkComponentExtensionEvent(this, ALyraPlayerState::NAME_LyraAbilityReady);
		}
		else
		{
			UE_LOG(LogLyra, Error, TEXT("ALyraCharacter::OnExperienceLoaded(): Unable to find PawnData to initialize player state [%s]!"), *GetNameSafe(this));
		}
	}
}

void ALyraCharacter::BeginPlay()
{
	Super::BeginPlay();

	if (nullptr != GetCapsuleComponent())
	{
		InitCharacterCapsuleRadius = GetCapsuleComponent()->GetScaledCapsuleRadius();
		InitCharacterCapsuleHalfHeight = GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	}
	if (nullptr != GetMesh())
	{
		InitCharacterMeshRelativeLocation = GetMesh()->GetRelativeLocation();
	}


	UWorld* World = GetWorld();

	const bool bRegisterWithSignificanceManager = !IsNetMode(NM_DedicatedServer);
	if (bRegisterWithSignificanceManager)
	{
		if (ULyraSignificanceManager* SignificanceManager = USignificanceManager::Get<ULyraSignificanceManager>(World))
		{
			//@TODO: SignificanceManager->RegisterObject(this, (EFortSignificanceType)SignificanceType);
		}
	}
}

void ALyraCharacter::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Super::EndPlay(EndPlayReason);

	UWorld* World = GetWorld();

	const bool bRegisterWithSignificanceManager = !IsNetMode(NM_DedicatedServer);
	if (bRegisterWithSignificanceManager)
	{
		if (ULyraSignificanceManager* SignificanceManager = USignificanceManager::Get<ULyraSignificanceManager>(World))
		{
			SignificanceManager->UnregisterObject(this);
		}
	}
}

void ALyraCharacter::Reset()
{
	DisableMovementAndCollision();

	K2_OnReset();

	Uninit();
}

void ALyraCharacter::OnReSpawn()
{
	NEON_UE_LOG(this, LogNeonBase, Log, TEXT("%hs, player Resspawn"), __FUNCTION__);
	//DS由GameMode直接调用
	//客户端由ULyraHealthComponent::OnRep_DeathState属性同步调用
	SetActorHiddenInGame(false);
	EnableMovementAndCollision();
	SetActorTickEnabled(true);
	CharacterResurrect();
	ULyraAbilitySystemComponent* LyraASC = GetLyraAbilitySystemComponent();
	check(LyraASC);
	PawnExtComponent->InitializeAbilitySystem(LyraASC, this);
	TArray<UActorComponent*> Components;
	GetComponents(Components);
	for (UActorComponent* Comp : Components)
	{
		if (Comp && Comp->GetClass()->ImplementsInterface(UCharacterCompHookInterface::StaticClass()))
		{
			if (const auto CharacterComp = Cast<ICharacterCompHookInterface>(Comp))
			{
				CharacterComp->OnCharacterRespawn();
			}
		}
	}

	//K2_OnReset();

	//Uninit();
}

void ALyraCharacter::GetLifetimeReplicatedProps(TArray< FLifetimeProperty >& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME_CONDITION(ThisClass, ReplicatedAcceleration, COND_SimulatedOnly);
	DOREPLIFETIME(ThisClass, MyTeamID)


	DOREPLIFETIME_CONDITION(ThisClass, ServerCharacterLocation, COND_None);
	DOREPLIFETIME_CONDITION(ThisClass, ServerCharacterRotator, COND_None);
	DOREPLIFETIME_CONDITION(ThisClass, bHoldSprint, COND_OwnerOnly);
	DOREPLIFETIME_ACTIVE_OVERRIDE_FAST(ThisClass, ServerCharacterLocation, false);
	DOREPLIFETIME_ACTIVE_OVERRIDE_FAST(ThisClass, ServerCharacterRotator, false);
}

void ALyraCharacter::PreReplication(IRepChangedPropertyTracker& ChangedPropertyTracker)
{
	Super::PreReplication(ChangedPropertyTracker);

	if (UCharacterMovementComponent* MovementComponent = GetCharacterMovement())
	{
		// Compress Acceleration: XY components as direction + magnitude, Z component as direct value
		const double MaxAccel = MovementComponent->MaxAcceleration;
		const FVector CurrentAccel = MovementComponent->GetCurrentAcceleration();
		double AccelXYRadians, AccelXYMagnitude;
		FMath::CartesianToPolar(CurrentAccel.X, CurrentAccel.Y, AccelXYMagnitude, AccelXYRadians);

		ReplicatedAcceleration.AccelXYRadians   = FMath::FloorToInt((AccelXYRadians / TWO_PI) * 255.0);     // [0, 2PI] -> [0, 255]
		ReplicatedAcceleration.AccelXYMagnitude = FMath::FloorToInt((AccelXYMagnitude / MaxAccel) * 255.0);	// [0, MaxAccel] -> [0, 255]
		ReplicatedAcceleration.AccelZ           = FMath::FloorToInt((CurrentAccel.Z / MaxAccel) * 127.0);   // [-MaxAccel, MaxAccel] -> [-127, 127]
	}
}

void ALyraCharacter::Tick( float DeltaSeconds )
{
	Super::Tick(DeltaSeconds);
	// NEON_UE_LOG(this, LogNeonBase, Warning, TEXT("%d, %hs"), GFrameCounter, __FUNCTION__);

	TickAnimationState();
	NeonCharacterState.UpdateStateMask();
	
#if ENABLE_DRAW_DEBUG
#if WITH_EDITOR
	TickDebugDrawCharacter();
#endif
#endif
}

void ALyraCharacter::NotifyControllerChanged()
{
	const FGenericTeamId OldTeamId = GetGenericTeamId();

	Super::NotifyControllerChanged();

	// Update our team ID based on the controller
	if (HasAuthority() && (Controller != nullptr))
	{
		if (ILyraTeamAgentInterface* ControllerWithTeam = Cast<ILyraTeamAgentInterface>(Controller))
		{
			MyTeamID = ControllerWithTeam->GetGenericTeamId();
			ConditionalBroadcastTeamChanged(this, OldTeamId, MyTeamID);
		}
	}
}

ALyraPlayerController* ALyraCharacter::GetLyraPlayerController() const
{
	return CastChecked<ALyraPlayerController>(Controller, ECastCheckedType::NullAllowed);
}

ALyraPlayerState* ALyraCharacter::GetLyraPlayerState() const
{
	return CastChecked<ALyraPlayerState>(GetPlayerState(), ECastCheckedType::NullAllowed);
}

ULyraAbilitySystemComponent* ALyraCharacter::GetLyraAbilitySystemComponent() const
{
	return AbilitySystemComponent;
}

void ALyraCharacter::SetWeaponStateComponent(UNeonWeaponStateComponent* WeaponStateComponent)
{
	NeonWeaponStateComponent = WeaponStateComponent;
	if (NeonWeaponStateComponent.IsValid())
	{
		OnWeaponStateComponentBeginPlay.Broadcast(NeonWeaponStateComponent.Get());

		if (UNeonGlobalWeaponSubsystem* WeaponSubsystem = UNeonGlobalWeaponSubsystem::Get(GetWorld()))
		{
			WeaponSubsystem->OnCharacterWeaponStateComponentInit.Broadcast(this, NeonWeaponStateComponent.Get());
		}

		NeonWeaponStateComponent->OnWeaponStartFire.RemoveDynamic(this, &ThisClass::OnWeaponStartFire);
		NeonWeaponStateComponent->OnWeaponStopFire.RemoveDynamic(this, &ThisClass::OnWeaponStopFire);

		NeonWeaponStateComponent->OnWeaponStartFire.AddDynamic(this, &ThisClass::OnWeaponStartFire);
		NeonWeaponStateComponent->OnWeaponStopFire.AddDynamic(this, &ThisClass::OnWeaponStopFire);
	}
}

UNeonWeaponStateComponent* ALyraCharacter::GetWeaponStateComponent()
{
	if (!NeonWeaponStateComponent.IsValid())
	{
		NeonWeaponStateComponent = UNeonWeaponStateComponent::FindWeaponStateComponent(this);
	}
	return NeonWeaponStateComponent.Get();
}

ULyraEquipmentManagerComponent* ALyraCharacter::GetEquipmentManagerComponent()
{
	if (!EquipmentManagerComponent.IsValid())
	{
		EquipmentManagerComponent = ULyraEquipmentManagerComponent::FindEquipmentManagerComp(this);
	}
	return EquipmentManagerComponent.Get();
}

USkeletalMeshComponent* ALyraCharacter::GetActiveWeaponShowSkeletalMesh()
{
	UNeonWeaponStateComponent* NeonWeaponStateComp = GetWeaponStateComponent();
	if (nullptr != NeonWeaponStateComp)
	{
		return NeonWeaponStateComp->GetActiveShowSkeletalMesh();
	}
	return nullptr;
}

ULyraEquipmentInstance* ALyraCharacter::GetMainHandActiveEquipmentInstance()
{
	if (ULyraEquipmentManagerComponent* CharacterEquipmentManagerComponent = GetEquipmentManagerComponent())
	{
		return CharacterEquipmentManagerComponent -> GetMainHandActiveEquipmentInstance();
	}
	return nullptr;
}

void ALyraCharacter::GetMainHandShootWeaponFireSocketPosData(FVector& OutPos, FVector& OutDir)
{
	OutPos = FVector::ZeroVector;
	OutDir = FVector::ZeroVector;
	
	if (UNeonShootWeaponInstance* MainHandActiveEquipmentInstance = Cast<UNeonShootWeaponInstance>(GetMainHandActiveEquipmentInstance()))
	{
		if (UNeonShootWeaponDataAsset* ShootWeaponData = Cast<UNeonShootWeaponDataAsset>(MainHandActiveEquipmentInstance->GetWeaponData()))
		{
			ANeonEquipmentShowActor* ShootWeaponShowActor = Cast<ANeonEquipmentShowActor>(MainHandActiveEquipmentInstance -> GetShowActor());
			if (!ShootWeaponShowActor) return;
			USkeletalMeshComponent* WeaponMesh = ShootWeaponShowActor->GetShowSkeletalMesh();
			if (!WeaponMesh) return;
			
			FTransform FireSocketTransform = WeaponMesh->GetSocketTransform(ShootWeaponData->FireSocketName);
			OutDir = FireSocketTransform.GetRotation().GetAxisZ();
			OutPos = FireSocketTransform.GetLocation();
		}
	}
}

void ALyraCharacter::AddGunShootIgnoreActor_Implementation(AActor* IgnorActor)
{
	GunShootIgnoreActors.AddUnique(IgnorActor);
}

void ALyraCharacter::RemoveGunShootIgnoreActor_Implementation(AActor* IgnorActor)
{
	GunShootIgnoreActors.Remove(IgnorActor);
}

TArray<TWeakObjectPtr<AActor>>& ALyraCharacter::GetGunShootIgnoreActors()
{
	return GunShootIgnoreActors;
}

void ALyraCharacter::TryActivateGunHoldAbility_Implementation()
{
	const UNeonWeaponGlobalGameSetting* GlobalSettings = GetDefault<UNeonWeaponGlobalGameSetting>();
	if (!GlobalSettings) return;

	UAbilitySystemComponent* AbilitySystemComp = GetAbilitySystemComponent();
	if (AbilitySystemComp)
	{
		FGameplayEventData NewEventData;
		AbilitySystemComp->HandleGameplayEvent(GlobalSettings->GunHoldGATriggerTag, &NewEventData);
	}
}

void ALyraCharacter::ChangePreFireState_Implementation(bool bPreFire)
{
	NeonCharacterState.SetState(ENeonCharacterState::PreFire, bPreFire);
	ChangeGunHoldState(bPreFire);
}

void ALyraCharacter::ChangeGunFireState_Implementation(bool bFire)
{
	NeonCharacterState.SetState(ENeonCharacterState::GunFire, bFire);
	ChangeGunHoldState(bFire);
}

void ALyraCharacter::ChangeGunADSState_Implementation(bool bAds)
{
	NeonCharacterState.SetState(ENeonCharacterState::GunADS, bAds);
	ChangeGunHoldState(bAds);
}

void ALyraCharacter::ChangeGunHoldState_Implementation(bool bHold,bool bForceExit)
{
	// UWorld* World =	GetWorld();
	// if (!World) return;
	//
	// UNeonGlobalWeaponDataAsset* GlobalWeaponDataAsset = UNeonGlobalWeaponSubsystem::GetNeonGlobalWeaponData(this);
	// if (!GlobalWeaponDataAsset) return;
	//
	// float GunHoldExitDelayTime = GlobalWeaponDataAsset -> GunHoldExitDelayTime;
	// if (ULyraEquipmentManagerComponent* CharacterEquipmentManagerComponent = GetEquipmentManagerComponent())
	// {
	// 	if (ULyraWeaponInstance* MainHandActiveEquipmentInstance =Cast<ULyraWeaponInstance>(CharacterEquipmentManagerComponent -> GetMainHandActiveEquipmentInstance()))
	// 	{
	// 		if (UNeonShootWeaponDataAsset* ShootWeaponDataAsset = Cast<UNeonShootWeaponDataAsset>(MainHandActiveEquipmentInstance->GetWeaponData()))
	// 		{
	// 			GunHoldExitDelayTime = ShootWeaponDataAsset -> GunHoldExitDelayTime;
	// 		}
	// 	}
	// }

	// if (GunHoldExitTimer.IsValid())
	// {
	// 	World -> GetTimerManager().ClearTimer(GunHoldExitTimer);
	// }
	
	if (bHold)
	{
		OnCharacterGunHoldStateChanged.Broadcast(this,bHold,bForceExit);
		TryActivateGunHoldAbility();
	}
	else if (!NeonCharacterState.bGunFire && !NeonCharacterState.bGunADS && !NeonCharacterState.bPreFire)
	{
		OnCharacterGunHoldStateChanged.Broadcast(this,bHold,bForceExit);
	}
}

void ALyraCharacter::OnAbilitySystemInitialized()
{
	ULyraAbilitySystemComponent* LyraASC = GetLyraAbilitySystemComponent();
	check(LyraASC);

	if (!bAbilityPawnAvatarSet)
	{
		bAbilityPawnAvatarSet = true;
		// Notify all abilities that a new pawn avatar has been set
		const TArray<FGameplayAbilitySpec>& ActivatableAbilities = LyraASC->GetActivatableAbilities();
		for (const FGameplayAbilitySpec& AbilitySpec : ActivatableAbilities)
		{
			PRAGMA_DISABLE_DEPRECATION_WARNINGS
				ensureMsgf(AbilitySpec.Ability && AbilitySpec.Ability->GetInstancingPolicy() != EGameplayAbilityInstancingPolicy::NonInstanced, TEXT("InitAbilityActorInfo: All Abilities should be Instanced (NonInstanced is being deprecated due to usability issues)."));
			PRAGMA_ENABLE_DEPRECATION_WARNINGS

				TArray<UGameplayAbility*> Instances = AbilitySpec.GetAbilityInstances();
			for (UGameplayAbility* AbilityInstance : Instances)
			{
				ULyraGameplayAbility* LyraAbilityInstance = Cast<ULyraGameplayAbility>(AbilityInstance);
				if (LyraAbilityInstance)
				{
					// Ability instances may be missing for replays
					LyraAbilityInstance->OnPawnAvatarSet();
				}
			}
		}
	}

	// Init components that implements INeonAbilitySystemListener
	auto AbilitySystemListenerComps = GetComponentsByInterface(UNeonAbilitySystemListener::StaticClass());
	for (UActorComponent* Component : AbilitySystemListenerComps)
	{
		if (INeonAbilitySystemListener* AbilitySystemListener = Cast<INeonAbilitySystemListener>(Component))
		{
			AbilitySystemListener->InitializeWithAbilitySystem(LyraASC);
		}
		else
		{
			UE_LOG(LogLyra, Error, TEXT("AbilitySystemListener is nullptr"));
		}
	}

	InitializeGameplayTags();

	// RegisterAnimationTagCallback();
}

void ALyraCharacter::OnAbilitySystemUninitialized()
{
	auto AbilitySystemListenerComps = GetComponentsByInterface(UNeonAbilitySystemListener::StaticClass());
	for (UActorComponent* Component : AbilitySystemListenerComps)
	{
		if (INeonAbilitySystemListener* AbilitySystemListener = Cast<INeonAbilitySystemListener>(Component))
		{
			AbilitySystemListener->UninitializeFromAbilitySystem();
		}
	}

	// UnRegisterAnimationTagCallback();
}

void ALyraCharacter::PossessedBy(AController* NewController)
{
	if (!IsValid(this) || IsPendingKillPending() || !IsActorInitialized())
	{
		UE_LOG(LogLyra, Warning, TEXT("Attempted to PossessedBy on invalid or destroying character %s"),*GetNameSafe(this));
		return;
	}
	
	const FGenericTeamId OldTeamID = MyTeamID;

	Super::PossessedBy(NewController);

	if (!IsValid(this) || IsPendingKillPending() || !IsActorInitialized())
	{
		UE_LOG(LogLyra, Warning, TEXT("Attempted to PossessedBy on invalid or destroying character %s"),*GetNameSafe(this));
		return;
	}
	
	if (!bAbilitySystemInitialized)
	{
		bAbilitySystemInitialized = true;
		OnExperienceLoaded(nullptr);
	}

	if (nullptr != NewController && nullptr != AbilitySystemComponent)
	{
		ALyraPlayerState* LyraPlayerState = NewController->GetPlayerState<ALyraPlayerState>();
		if (nullptr != LyraPlayerState)
		{
			int32 HeroID = LyraPlayerState->GetRealHeroID();
			FDataRegistryId HeroRegistryId(FName("HeroConfig"), FName(*FString::FromInt(HeroID)));
			if (const FNeonHeroConfig* ConfigRow = UDataRegistrySubsystem::Get()->GetCachedItem<FNeonHeroConfig>(HeroRegistryId))
			{
				for (UAttributeSet* Set : AbilitySystemComponent->GetSpawnedAttributes())
				{
					if (!Set) continue;
					InitAttributeSetFromConfigRow<FNeonHeroConfig>(Set, ConfigRow, 1.f);
				}
			}
		}
	}
	
	// 只有第一次PossessedBy才会走上面的逻辑InitializePlayerInput, 后续的PossessedBy不会走InitializePlayerInput所以需要在这里再次添加自己的IMC
	OnInputInitialized.Broadcast();
	
	PawnExtComponent->HandleControllerChanged();

	// Grab the current team ID and listen for future changes
	if (ILyraTeamAgentInterface* ControllerAsTeamProvider = Cast<ILyraTeamAgentInterface>(NewController))
	{
		MyTeamID = ControllerAsTeamProvider->GetGenericTeamId();
		ControllerAsTeamProvider->GetTeamChangedDelegateChecked().AddDynamic(this, &ThisClass::OnControllerChangedTeam);
	}
	ConditionalBroadcastTeamChanged(this, OldTeamID, MyTeamID);

	//UnLua::CallTableFunc(UnLua::GetState(), "CppCallLua", "EventToLua", "EVENT_PLAYER_POSSESSEDBY", this);
	FLyraVerbMessage Message;
	UGameplayMessageSubsystem& MessageSubsystem = UGameplayMessageSubsystem::Get(this);
	Message.Verb = FGameplayTag::RequestGameplayTag(FName("Event.Player.Possessedby"));
	Message.Instigator = this;
	MessageSubsystem.BroadcastMessage(Message.Verb, Message);
}

void ALyraCharacter::UnPossessed()
{
	AController* const OldController = Controller;

	// Stop listening for changes from the old controller
	const FGenericTeamId OldTeamID = MyTeamID;
	if (ILyraTeamAgentInterface* ControllerAsTeamProvider = Cast<ILyraTeamAgentInterface>(OldController))
	{
		ControllerAsTeamProvider->GetTeamChangedDelegateChecked().RemoveAll(this);
	}

	Super::UnPossessed();

	PawnExtComponent->HandleControllerChanged();

	// Determine what the new team ID should be afterwards
	MyTeamID = DetermineNewTeamAfterPossessionEnds(OldTeamID);
	ConditionalBroadcastTeamChanged(this, OldTeamID, MyTeamID);
}

void ALyraCharacter::OnRep_Controller()
{
	Super::OnRep_Controller();

	PawnExtComponent->HandleControllerChanged();

	// 再次尝试初始化GA
	if (AbilitySystemComponent && Controller)
	{
		AbilitySystemComponent->TryActivateAbilitiesOnSpawn();
	}
}

void ALyraCharacter::OnRep_PlayerState()
{
	Super::OnRep_PlayerState();

	PawnExtComponent->HandlePlayerStateReplicated();
}

void ALyraCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	PawnExtComponent->SetupPlayerInputComponent();
}

void ALyraCharacter::InitializeGameplayTags()
{
	// Clear tags that may be lingering on the ability system from the previous pawn.
	if (ULyraAbilitySystemComponent* LyraASC = GetLyraAbilitySystemComponent())
	{
		for (const TPair<uint8, FGameplayTag>& TagMapping : LyraGameplayTags::MovementModeTagMap)
		{
			if (TagMapping.Value.IsValid())
			{
				LyraASC->SetLooseGameplayTagCount(TagMapping.Value, 0);
			}
		}

		for (const TPair<uint8, FGameplayTag>& TagMapping : LyraGameplayTags::CustomMovementModeTagMap)
		{
			if (TagMapping.Value.IsValid())
			{
				LyraASC->SetLooseGameplayTagCount(TagMapping.Value, 0);
			}
		}

		// ULyraCharacterMovementComponent* LyraMoveComp = CastChecked<ULyraCharacterMovementComponent>(GetCharacterMovement());
		// SetMovementModeTag(LyraMoveComp->MovementMode, LyraMoveComp->CustomMovementMode, true);
	}
}

void ALyraCharacter::GetOwnedGameplayTags(FGameplayTagContainer& TagContainer) const
{
	if (const ULyraAbilitySystemComponent* LyraASC = GetLyraAbilitySystemComponent())
	{
		LyraASC->GetOwnedGameplayTags(TagContainer);
	}
}

bool ALyraCharacter::HasMatchingGameplayTag(FGameplayTag TagToCheck) const
{
	if (const ULyraAbilitySystemComponent* LyraASC = GetLyraAbilitySystemComponent())
	{
		return LyraASC->HasMatchingGameplayTag(TagToCheck);
	}

	return false;
}

bool ALyraCharacter::HasAllMatchingGameplayTags(const FGameplayTagContainer& TagContainer) const
{
	if (const ULyraAbilitySystemComponent* LyraASC = GetLyraAbilitySystemComponent())
	{
		return LyraASC->HasAllMatchingGameplayTags(TagContainer);
	}

	return false;
}

bool ALyraCharacter::HasAnyMatchingGameplayTags(const FGameplayTagContainer& TagContainer) const
{
	if (const ULyraAbilitySystemComponent* LyraASC = GetLyraAbilitySystemComponent())
	{
		return LyraASC->HasAnyMatchingGameplayTags(TagContainer);
	}

	return false;
}

void ALyraCharacter::FellOutOfWorld(const class UDamageType& dmgType)
{
	HealthComponent->DamageSelfDestruct(/*bFellOutOfWorld=*/ true);
}

void ALyraCharacter::OnDeathStarted(AActor*)
{
	CharacterDead();
	DisableMovementAndCollision();

	FLyraVerbMessage Message;
	UGameplayMessageSubsystem& MessageSubsystem = UGameplayMessageSubsystem::Get(this);
	Message.Verb = FGameplayTag::RequestGameplayTag(FName("Event.Player.OnDeathStarted"));
	Message.Instigator = this;
	MessageSubsystem.BroadcastMessage(Message.Verb, Message);

	if (CVarNeonCharacterDestroy.GetValueOnAnyThread())
	{
		TArray<UActorComponent*> Components;
		GetComponents(Components);
		for (UActorComponent* Comp : Components)
		{
			if (Comp && Comp->GetClass()->ImplementsInterface(UCharacterCompHookInterface::StaticClass()))
			{
				if (const auto CharacterComp = Cast<ICharacterCompHookInterface>(Comp))
				{
					CharacterComp->OnCharacterDeathStart();
				}
			}
		}
	}
	
}

void ALyraCharacter::OnDeathFinished(AActor*)
{
	GetWorld()->GetTimerManager().SetTimerForNextTick(this, &ThisClass::DestroyDueToDeath);

	FLyraVerbMessage Message;
	UGameplayMessageSubsystem& MessageSubsystem = UGameplayMessageSubsystem::Get(this);
	Message.Verb = FGameplayTag::RequestGameplayTag(FName("Event.Player.OnDeathFinished"));
	Message.Instigator = this;
	MessageSubsystem.BroadcastMessage(Message.Verb, Message);

	if (ALyraPlayerState* LPS = this->GetLyraPlayerState())
	{
		if (GetNetMode() < ENetMode::NM_Client)
		{
			LPS->CountDeath(1);
		}
		
	}
}

void ALyraCharacter::DisableMovementAndCollision()
{
	if (Controller)
	{
		Controller->SetIgnoreMoveInput(true);
	}

	UCapsuleComponent* CapsuleComp = GetCapsuleComponent();
	check(CapsuleComp);
	CapsuleComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	CapsuleComp->SetCollisionResponseToAllChannels(ECR_Ignore);

	ULyraCharacterMovementComponent* LyraMoveComp = CastChecked<ULyraCharacterMovementComponent>(GetCharacterMovement());
	LyraMoveComp->StopMovementImmediately();
	LyraMoveComp->DisableMovement();
}

void ALyraCharacter::EnableMovementAndCollision()
{
	if (Controller)
	{
		Controller->SetIgnoreMoveInput(false);
	}

	UCapsuleComponent* CapsuleComp = GetCapsuleComponent();
	check(CapsuleComp);
	CapsuleComp->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	CapsuleComp->SetCollisionProfileName(NAME_LyraCharacterCollisionProfile_Capsule);
	ULyraCharacterMovementComponent* LyraMoveComp = CastChecked<ULyraCharacterMovementComponent>(GetCharacterMovement());
	//LyraMoveComp->DisableMovement();
	LyraMoveComp->SetMovementMode(MOVE_Walking);
	USkeletalMeshComponent* MeshComp = GetMesh();
	check(MeshComp);
	MeshComp->SetRelativeRotation(FRotator(0.0f, -90.0f, 0.0f));  // Rotate mesh to be X forward since it is exported as Y forward.
	MeshComp->SetCollisionProfileName(NAME_LyraCharacterCollisionProfile_Mesh);
	MeshComp->SetHiddenInGame(false);
}

void ALyraCharacter::DestroyDueToDeath()
{
	K2_OnDeathFinished();

	Uninit();
}


void ALyraCharacter::Uninit()
{
	if (GetLocalRole() == ROLE_Authority)
	{
		if (CVarNeonCharacterDestroy.GetValueOnAnyThread())
		{
			DetachFromControllerPendingDestroy();
			SetLifeSpan(0.1f);
		}
	}

	if (!CVarNeonCharacterDestroy.GetValueOnAnyThread())
	{
		TArray<UActorComponent*> Components;
		GetComponents(Components);
		for (UActorComponent* Comp : Components)
		{
			if (Comp && Comp->GetClass()->ImplementsInterface(UCharacterCompHookInterface::StaticClass()))
			{
				if (const auto CharacterComp = Cast<ICharacterCompHookInterface>(Comp))
				{
					CharacterComp->OnCharacterDeathFinished();
				}
			}
		}
	}

	// Uninitialize the ASC if we're still the avatar actor (otherwise another pawn already did it when they became the avatar actor)
	if (ULyraAbilitySystemComponent* LyraASC = GetLyraAbilitySystemComponent())
	{
		if (LyraASC->GetAvatarActor() == this)
		{
			PawnExtComponent->UninitializeAbilitySystem();
		}
	}

	SetActorHiddenInGame(true);
	SetActorTickEnabled(false);
}

void ALyraCharacter::OnMovementModeChanged(EMovementMode PrevMovementMode, uint8 PreviousCustomMode)
{
	Super::OnMovementModeChanged(PrevMovementMode, PreviousCustomMode);

	ULyraCharacterMovementComponent* LyraMoveComp = CastChecked<ULyraCharacterMovementComponent>(GetCharacterMovement());

	// SetMovementModeTag(PrevMovementMode, PreviousCustomMode, false);
	// SetMovementModeTag(LyraMoveComp->MovementMode, LyraMoveComp->CustomMovementMode, true);

	if (nullptr != LyraMoveComp && LyraMoveComp->MovementMode == EMovementMode::MOVE_Walking)
	{
		const UNeonGameplayGlobalGameSetting* NeonGameplayGlobalGameSetting = GetDefault<UNeonGameplayGlobalGameSetting>(UNeonGameplayGlobalGameSetting::StaticClass());
		ULyraAbilitySystemComponent* LyraAbilitySystemComponent = GetLyraAbilitySystemComponent();
		if (nullptr == NeonGameplayGlobalGameSetting || nullptr == LyraAbilitySystemComponent)
		{
			return;
		}

		if (LyraAbilitySystemComponent->HasMatchingGameplayTag(UNeonGameplayGlobalGameSetting::GetStatusTagMovementInAir()))
		{
			LyraAbilitySystemComponent->SetLooseGameplayTagCount(UNeonGameplayGlobalGameSetting::GetStatusTagMovementInAir(), 0);
		}
		NeonCharacterState.SetState(ENeonCharacterState::InAir, false);		
	}
}

void ALyraCharacter::SetMovementModeTag(EMovementMode MovementMode, uint8 CustomMovementMode, bool bTagEnabled)
{
	if (ULyraAbilitySystemComponent* LyraASC = GetLyraAbilitySystemComponent())
	{
		const FGameplayTag* MovementModeTag = nullptr;
		if (MovementMode == MOVE_Custom)
		{
			MovementModeTag = LyraGameplayTags::CustomMovementModeTagMap.Find(CustomMovementMode);
		}
		else
		{
			MovementModeTag = LyraGameplayTags::MovementModeTagMap.Find(MovementMode);
		}

		if (MovementModeTag && MovementModeTag->IsValid())
		{
			LyraASC->SetLooseGameplayTagCount(*MovementModeTag, (bTagEnabled ? 1 : 0));
		}
	}
}

void ALyraCharacter::ToggleCrouch()
{
	const ULyraCharacterMovementComponent* LyraMoveComp = CastChecked<ULyraCharacterMovementComponent>(GetCharacterMovement());

	if (bIsCrouched || LyraMoveComp->bWantsToCrouch)
	{
		UnCrouch();
	}
	else if (LyraMoveComp->IsMovingOnGround())
	{
		Crouch();
	}
}

void ALyraCharacter::OnStartCrouch(float HalfHeightAdjust, float ScaledHalfHeightAdjust)
{
	if (ULyraAbilitySystemComponent* LyraASC = GetLyraAbilitySystemComponent())
	{
		LyraASC->SetLooseGameplayTagCount(LyraGameplayTags::Status_Crouching, 1);
	}


	Super::OnStartCrouch(HalfHeightAdjust, ScaledHalfHeightAdjust);
}

void ALyraCharacter::OnEndCrouch(float HalfHeightAdjust, float ScaledHalfHeightAdjust)
{
	if (ULyraAbilitySystemComponent* LyraASC = GetLyraAbilitySystemComponent())
	{
		LyraASC->SetLooseGameplayTagCount(LyraGameplayTags::Status_Crouching, 0);
	}

	Super::OnEndCrouch(HalfHeightAdjust, ScaledHalfHeightAdjust);
}

bool ALyraCharacter::CanJumpInternal_Implementation() const
{
	// same as ACharacter's implementation but without the crouch check
	return JumpIsAllowedInternal();
}

void ALyraCharacter::OnRep_ReplicatedAcceleration()
{
	if (ULyraCharacterMovementComponent* LyraMovementComponent = Cast<ULyraCharacterMovementComponent>(GetCharacterMovement()))
	{
		// Decompress Acceleration
		const double MaxAccel         = LyraMovementComponent->MaxAcceleration;
		const double AccelXYMagnitude = double(ReplicatedAcceleration.AccelXYMagnitude) * MaxAccel / 255.0; // [0, 255] -> [0, MaxAccel]
		const double AccelXYRadians   = double(ReplicatedAcceleration.AccelXYRadians) * TWO_PI / 255.0;     // [0, 255] -> [0, 2PI]

		FVector UnpackedAcceleration(FVector::ZeroVector);
		FMath::PolarToCartesian(AccelXYMagnitude, AccelXYRadians, UnpackedAcceleration.X, UnpackedAcceleration.Y);
		UnpackedAcceleration.Z = double(ReplicatedAcceleration.AccelZ) * MaxAccel / 127.0; // [-127, 127] -> [-MaxAccel, MaxAccel]

		LyraMovementComponent->SetReplicatedAcceleration(UnpackedAcceleration);
	}
}

void ALyraCharacter::NotifyRestarted()
{
	if (GetNetMode() != ENetMode::NM_DedicatedServer)
	{
		if (UWorld* World = GetWorld())
		{
			if (!World->bRequestedBlockOnAsyncLoading)
			{
				if (ALyraPlayerController* LyraPlayerController = Cast<ALyraPlayerController>(GetController()))
				{
					LyraPlayerController->ClientFlushLevelStreaming();
					NEON_UE_LOG(this, LogNeonMap, Log, TEXT("BlockTillLevelStreamingCompleted"));
				}
			}
		}
	}
	Super::NotifyRestarted();
}

void ALyraCharacter::SetGenericTeamId(const FGenericTeamId& NewTeamID)
{
	if (GetController() == nullptr)
	{
		if (HasAuthority())
		{
			const FGenericTeamId OldTeamID = MyTeamID;
			MyTeamID = NewTeamID;
			ConditionalBroadcastTeamChanged(this, OldTeamID, MyTeamID);
		}
		else
		{
			NEON_UE_LOG(this, LogLyraTeams, Error, TEXT("You can't set the team ID on a character (%s) except on the authority"), *GetPathNameSafe(this));
		}
	}
	else
	{
		NEON_UE_LOG(this, LogLyraTeams, Error, TEXT("You can't set the team ID on a possessed character (%s); it's driven by the associated controller"), *GetPathNameSafe(this));
	}
}

FGenericTeamId ALyraCharacter::GetGenericTeamId() const
{
	return MyTeamID;
}

FOnLyraTeamIndexChangedDelegate* ALyraCharacter::GetOnTeamIndexChangedDelegate()
{
	return &OnTeamChangedDelegate;
}

void ALyraCharacter::OnControllerChangedTeam(UObject* TeamAgent, int32 OldTeam, int32 NewTeam)
{
	const FGenericTeamId MyOldTeamID = MyTeamID;
	MyTeamID = IntegerToGenericTeamId(NewTeam);
	ConditionalBroadcastTeamChanged(this, MyOldTeamID, MyTeamID);
}

void ALyraCharacter::OnRep_MyTeamID(FGenericTeamId OldTeamID)
{
	ConditionalBroadcastTeamChanged(this, OldTeamID, MyTeamID);
}

bool ALyraCharacter::UpdateSharedReplication()
{
	if (GetLocalRole() == ROLE_Authority)
	{
		FSharedRepMovement SharedMovement;
		if (SharedMovement.FillForCharacter(this))
		{
			// Only call FastSharedReplication if data has changed since the last frame.
			// Skipping this call will cause replication to reuse the same bunch that we previously
			// produced, but not send it to clients that already received. (But a new client who has not received
			// it, will get it this frame)
			if (!SharedMovement.Equals(LastSharedReplication, this))
			{
				LastSharedReplication = SharedMovement;
				ReplicatedMovementMode = SharedMovement.RepMovementMode;

				FastSharedReplication(SharedMovement);
			}
			return true;
		}
	}

	// We cannot fastrep right now. Don't send anything.
	return false;
}

void ALyraCharacter::OperatePressGun(const float& DeltaYaw, const float& DeltaPitch)
{
	if (!NeonWeaponStateComponent.IsValid())
	{
		NeonWeaponStateComponent = UNeonWeaponStateComponent::FindWeaponStateComponent(this);
	}
	
	if (!NeonWeaponStateComponent.IsValid()) return;
	
	UNeonShootWeaponInstance* ShootWeaponInstance =Cast<UNeonShootWeaponInstance>(NeonWeaponStateComponent -> GetActiveEquipItemInstance());
	if (IsValid(ShootWeaponInstance))
	{
		ShootWeaponInstance -> OperatePressGun(DeltaYaw,DeltaPitch);
	}
}

void ALyraCharacter::OperateCrossHair(const float& DeltaYaw, const float& DeltaPitch)
{
	if (!NeonWeaponStateComponent.IsValid())
	{
		NeonWeaponStateComponent = UNeonWeaponStateComponent::FindWeaponStateComponent(this);
	}
	
	if (!NeonWeaponStateComponent.IsValid()) return;
	
	NeonWeaponStateComponent -> InputOperateCrossHair(DeltaYaw,DeltaPitch);
}

void ALyraCharacter::AddControllerInput(FRotator Value, EViewControlReason Reason)
{
	if (Controller && Controller->IsLocalPlayerController())
	{
		APlayerController* const PC = CastChecked<APlayerController>(Controller);

		if (Reason == EViewControlReason::ShootWeaponFireSpring || Reason == EViewControlReason::ShootWeaponFireRecoil)
		{
			Value.Pitch = -Value.Pitch;
		}
		
		if (Value.Pitch != 0.f)
		{
			PC->AddPitchInput(Value.Pitch);
		}
		if (Value.Roll != 0.f)
		{
			PC->AddRollInput(Value.Roll);
		}
		if (Value.Yaw != 0.f)
		{
			PC->AddYawInput(Value.Yaw);
		}

		if (Reason == EViewControlReason::PlayerInput && ( Value.Pitch != 0.f ||  Value.Yaw != 0.f ))
		{
			OperatePressGun(Value.Yaw, -Value.Pitch);
			OperateCrossHair(Value.Yaw, Value.Pitch);
		}

		if (CvarShootWeaponBallisticLogicLog.GetValueOnGameThread() > 0)
		{
			if (Reason == EViewControlReason::ShootWeaponFireSpring || Reason == EViewControlReason::ShootWeaponFireRecoil)
			{
				NEON_UE_LOG(this,LogNeonWeapon, Log,
					TEXT("AddControllerInput Reason=%s Pitch=%.4f Yaw=%.4f Roll=%.4f"),
					Reason == EViewControlReason::ShootWeaponFireSpring ? TEXT("FireSpring") : TEXT("FireRecoil"),
					Value.Pitch, Value.Yaw, Value.Roll);
			}
		}
	}
}

void ALyraCharacter::AddControllerPitchInput(float Val)
{
	FRotator AddRotator = FRotator(Val,0.f,0.f);
	AddControllerInput(AddRotator,EViewControlReason::PlayerInput);
}

void ALyraCharacter::AddControllerYawInput(float Val)
{
	FRotator AddRotator = FRotator(0.f,Val,0.f);
	AddControllerInput(AddRotator,EViewControlReason::PlayerInput);
}

void ALyraCharacter::AddControllerRollInput(float Val)
{
	FRotator AddRotator = FRotator(0.f,0.f,Val);
	AddControllerInput(AddRotator,EViewControlReason::PlayerInput);
}

void ALyraCharacter::FastSharedReplication_Implementation(const FSharedRepMovement& SharedRepMovement)
{
	if (GetWorld()->IsPlayingReplay())
	{
		return;
	}

	// Timestamp is checked to reject old moves.
	if (GetLocalRole() == ROLE_SimulatedProxy)
	{
		// Timestamp
		ReplicatedServerLastTransformUpdateTimeStamp = SharedRepMovement.RepTimeStamp;

		// Movement mode
		if (ReplicatedMovementMode != SharedRepMovement.RepMovementMode)
		{
			ReplicatedMovementMode = SharedRepMovement.RepMovementMode;
			GetCharacterMovement()->bNetworkMovementModeChanged = true;
			GetCharacterMovement()->bNetworkUpdateReceived = true;
		}

		// Location, Rotation, Velocity, etc.
		FRepMovement& MutableRepMovement = GetReplicatedMovement_Mutable();
		MutableRepMovement = SharedRepMovement.RepMovement;

		// This also sets LastRepMovement
		OnRep_ReplicatedMovement();

		// Jump force
		bProxyIsJumpForceApplied = SharedRepMovement.bProxyIsJumpForceApplied;

		// Crouch
		if (bIsCrouched != SharedRepMovement.bIsCrouched)
		{
			bIsCrouched = SharedRepMovement.bIsCrouched;
			OnRep_IsCrouched();
		}
	}
}

FSharedRepMovement::FSharedRepMovement()
{
	RepMovement.LocationQuantizationLevel = EVectorQuantization::RoundTwoDecimals;
}

bool FSharedRepMovement::FillForCharacter(ACharacter* Character)
{
	if (USceneComponent* PawnRootComponent = Character->GetRootComponent())
	{
		UCharacterMovementComponent* CharacterMovement = Character->GetCharacterMovement();

		RepMovement.Location = FRepMovement::RebaseOntoZeroOrigin(PawnRootComponent->GetComponentLocation(), Character);
		RepMovement.Rotation = PawnRootComponent->GetComponentRotation();
		RepMovement.LinearVelocity = CharacterMovement->Velocity;
		RepMovementMode = CharacterMovement->PackNetworkMovementMode();
		bProxyIsJumpForceApplied = Character->bProxyIsJumpForceApplied || (Character->JumpForceTimeRemaining > 0.0f);
		bIsCrouched = Character->bIsCrouched;

		// Timestamp is sent as zero if unused
		if ((CharacterMovement->NetworkSmoothingMode == ENetworkSmoothingMode::Linear) || CharacterMovement->bNetworkAlwaysReplicateTransformUpdateTimestamp)
		{
			RepTimeStamp = CharacterMovement->GetServerLastTransformUpdateTimeStamp();
		}
		else
		{
			RepTimeStamp = 0.f;
		}

		return true;
	}
	return false;
}

bool FSharedRepMovement::Equals(const FSharedRepMovement& Other, ACharacter* Character) const
{
	if (RepMovement.Location != Other.RepMovement.Location)
	{
		return false;
	}

	if (RepMovement.Rotation != Other.RepMovement.Rotation)
	{
		return false;
	}

	if (RepMovement.LinearVelocity != Other.RepMovement.LinearVelocity)
	{
		return false;
	}

	if (RepMovementMode != Other.RepMovementMode)
	{
		return false;
	}

	if (bProxyIsJumpForceApplied != Other.bProxyIsJumpForceApplied)
	{
		return false;
	}

	if (bIsCrouched != Other.bIsCrouched)
	{
		return false;
	}

	return true;
}

bool FSharedRepMovement::NetSerialize(FArchive& Ar, class UPackageMap* Map, bool& bOutSuccess)
{
	bOutSuccess = true;
	RepMovement.NetSerialize(Ar, Map, bOutSuccess);
	Ar << RepMovementMode;
	Ar << bProxyIsJumpForceApplied;
	Ar << bIsCrouched;

	// Timestamp, if non-zero.
	uint8 bHasTimeStamp = (RepTimeStamp != 0.f);
	Ar.SerializeBits(&bHasTimeStamp, 1);
	if (bHasTimeStamp)
	{
		Ar << RepTimeStamp;
	}
	else
	{
		RepTimeStamp = 0.f;
	}

	return true;
}

#pragma region Debug
void ALyraCharacter::TickDebugDrawDir()
{
#if ENABLE_DRAW_DEBUG
#if WITH_EDITOR

	bool bDebugDraw = false;
	if (NeonCharacter::DrawDir.IsEmpty())
	{
		return;
	}

	int64 TmpDrawPlayerUID = FCString::Atoi64(*NeonCharacter::DrawDir);
	if (TmpDrawPlayerUID == 1)
	{
		// 判断1P的满足条件
		if (GetNetMode() == NM_Standalone)
		{
			if (GetLocalRole() == ROLE_Authority)
			{
				bDebugDraw = true;
			}
		}

		if (GetNetMode() == NM_Client)
		{
			if ((GetLocalRole() == ROLE_AutonomousProxy) && (GetRemoteRole() == ROLE_Authority))
			{
				bDebugDraw = true;
			}
		}
	}

	if (GetNetMode() == NM_Client)
	{
		ALyraPlayerState* LyraPlayerState = GetLyraPlayerState();
		if (nullptr != LyraPlayerState &&  LyraPlayerState->GetPlayerUID() == TmpDrawPlayerUID)
		{
			bDebugDraw = true;
		}
	}
	
	if (bDebugDraw)
	{
		FVector ActorLocation = GetActorLocation();
		ActorLocation += DrawOffsetActorLocation;

		FRotator ControlRotation = GetControlRotation();
		ControlRotation.Normalize();
		FRotator ActorRotation = GetActorRotation();
		ActorRotation.Normalize();

		FVector2D LastMovementInput = GetLastInputMove();
		const FVector ForwardDir = FRotationMatrix(FRotator(0.f, ControlRotation.Yaw, 0.f)).GetUnitAxis(EAxis::X);
		const FVector RightDir = FRotationMatrix(FRotator(0.f, ControlRotation.Yaw, 0.f)).GetUnitAxis(EAxis::Y);
		FVector LastMovementInputVector = (ForwardDir * LastMovementInput.Y + RightDir * LastMovementInput.X).GetSafeNormal();
		LastMovementInputVector.Normalize();

		FVector ControlRotationVectorStart = ActorLocation;
		ControlRotationVectorStart.Z += ControlRotationZ;
		FVector ControlRotationVectorEnd = ActorLocation + ControlRotation.Vector() * PawnDirArrowLength;
		ControlRotationVectorEnd.Z = ActorLocation.Z + ControlRotationZ;

		FVector PawnRotationVectorStart = ActorLocation;
		PawnRotationVectorStart.Z += PawnRotationZ;
		FVector PawnRotationVectorEnd = ActorLocation + ActorRotation.Vector() * PawnDirArrowLength;
		PawnRotationVectorEnd.Z = ActorLocation.Z + PawnRotationZ;

		FVector LastMovementVectorStart = ActorLocation;
		LastMovementVectorStart.Z += LastMovementZ;
		FVector LastMovementVectorEnd = ActorLocation + LastMovementInputVector * PawnDirArrowLength;
		LastMovementVectorEnd.Z = ActorLocation.Z + LastMovementZ;

		// 对两个向量进行归一化处理
		FVector NormalizedVector1 = (LastMovementVectorEnd - LastMovementVectorStart).GetSafeNormal();
		FVector NormalizedVector2 = (PawnRotationVectorEnd - PawnRotationVectorStart).GetSafeNormal();
		// 计算两个归一化向量的点积
		float DotProduct = FVector::DotProduct(NormalizedVector1, NormalizedVector2);
		// 确保点积在 -1 到 1 的范围内，避免因浮点数误差导致的问题
		DotProduct = FMath::Clamp(DotProduct, -1.0f, 1.0f);
		// 通过反余弦函数计算夹角（弧度制）
		float AngleInRadians = FMath::Acos(DotProduct);
		// 将弧度制转换为角度制
		float AngleInDegrees = FMath::RadiansToDegrees(AngleInRadians);

		// DrawDebugDirectionalArrow(World, Location[0], Location[1], 40, Color, false, -1, DepthPriority, 1.5);			
		DrawDebugDirectionalArrow(GetWorld(), ControlRotationVectorStart, ControlRotationVectorEnd, PawnDirArrowSize, FColor::Blue, false, -1, 0, PawnDirArrowThickness);
		DrawDebugDirectionalArrow(GetWorld(), PawnRotationVectorStart, PawnRotationVectorEnd, PawnDirArrowSize, FColor::Red, false, -1, 0, PawnDirArrowThickness);
		DrawDebugDirectionalArrow(GetWorld(), LastMovementVectorStart, LastMovementVectorEnd, PawnDirArrowSize, FColor::Yellow, false, -1, 0, PawnDirArrowThickness);

		int32 MessageID = 2;
		FString Message = FString::Printf(TEXT("ALyraCharacter::DebugDrawCharacterInfo: AngleInDegrees:%f"), AngleInDegrees);
		GEngine->AddOnScreenDebugMessage(MessageID, 5.f, FColor::Red, Message);
	}
#endif
#endif
}

void ALyraCharacter::TickDebugDrawInfo()
{
#if ENABLE_DRAW_DEBUG
#if WITH_EDITOR

	bool bDebugDraw = false;
	if (NeonCharacter::bDrawInfo)
	{
		// 判断1P的满足条件
		if (GetNetMode() == NM_Standalone)
		{
			if (GetLocalRole() == ROLE_Authority)
			{
				bDebugDraw = true;
			}
		}

		if (GetNetMode() == NM_Client)
		{
			if ((GetLocalRole() == ROLE_AutonomousProxy) && (GetRemoteRole() == ROLE_Authority))
			{
				bDebugDraw = true;
			}
		}
	}

	if (bDebugDraw)
	{
		FString Message = GetPawnStateInfoString();

		int32 MessageID = 1;
		GEngine->AddOnScreenDebugMessage(MessageID, -1.f, FColor::Green, *Message);

		// NEON_UE_LOG(this, LogNeonDefault, Log, TEXT("%s  %d"), *Message, MessageID);
		// NEON_UE_CLOG(this, LogNeonDefault, Important, TEXT("%s"), *Message);
		// NEON_UE_LOG(this, LogNeonCharacter, Log, TEXT("%s"), *Message);
		// NEON_UE_LOG(this, LogNeonCharacter, Important, TEXT("%s"), *Message);
		
		NEON_UE_LOG(this, LogNeonDefault, Log, TEXT("%d"), MessageID);

		NEON_UE_LOG(this, LogNeonBase, Log, TEXT("%s"), *Message);
#if ENABLE_VISUAL_LOG
		UE_VLOG(this, LogNeonBase, Log, TEXT("%s"), *Message);
#endif
	}
#endif
#endif
}

void ALyraCharacter::TickDebugDrawLocation()
{
#if ENABLE_DRAW_DEBUG
#if WITH_EDITOR
	bool bDebugDraw = false;
	if (NeonCharacter::DrawLocation.IsEmpty())
	{
		return;
	}

	int64 TmpDrawPlayerUID = FCString::Atoi64(*NeonCharacter::DrawLocation);
	if (TmpDrawPlayerUID == 1)
	{
		// 判断1P的满足条件
		if (GetNetMode() == NM_Standalone)
		{
			if (GetLocalRole() == ROLE_Authority)
			{
				bDebugDraw = true;
			}
		}

		if (GetNetMode() == NM_Client)
		{
			if ((GetLocalRole() == ROLE_AutonomousProxy) && (GetRemoteRole() == ROLE_Authority))
			{
				bDebugDraw = true;
			}
		}
	}

	if (GetNetMode() == NM_Client)
	{
		ALyraPlayerState* LyraPlayerState = GetLyraPlayerState();
		if (nullptr != LyraPlayerState && LyraPlayerState->GetPlayerUID() == TmpDrawPlayerUID)
		{
			bDebugDraw = true;
		}
	}

	if (bDebugDraw)
	{
		// 画玩家的位置
		FVector ActorLocation = GetActorLocation();
		DrawDebugSphere(GetWorld(), ActorLocation, 10, 1, FColor::Red, false, 50.f);
		NEON_UE_LOG(this, LogNeonBase, Log, TEXT("ALyraCharacter::DebugDrawCharacterInfo: %s"), *ActorLocation.ToString());
	}
#endif
#endif
}

void ALyraCharacter::TickDebugDrawServerPlayer()
{
#if ENABLE_DRAW_DEBUG
#if WITH_EDITOR
	bool bDebugDraw = false;
	if (NeonCharacter::DrawServerPlayer.IsEmpty())
	{
		return;
	}

	ALyraPlayerState* LyraPlayerState = GetLyraPlayerState();
	int64 TmpDrawPlayerUID = FCString::Atoi64(*NeonCharacter::DrawServerPlayer);

	// 需要同步服务器数据
	if (GetNetMode() == NM_ListenServer || GetNetMode() == NM_DedicatedServer)
	{
		if (nullptr != LyraPlayerState && ((TmpDrawPlayerUID == 1) || LyraPlayerState->GetPlayerUID() == TmpDrawPlayerUID))
		{
			DOREPLIFETIME_ACTIVE_OVERRIDE_FAST(ThisClass, ServerCharacterLocation, true);
			DOREPLIFETIME_ACTIVE_OVERRIDE_FAST(ThisClass, ServerCharacterRotator, true);
		}
		else
		{
			DOREPLIFETIME_ACTIVE_OVERRIDE_FAST(ThisClass, ServerCharacterLocation, false);
			DOREPLIFETIME_ACTIVE_OVERRIDE_FAST(ThisClass, ServerCharacterRotator, false);
		}

		ServerCharacterLocation = GetActorLocation();
		ServerCharacterRotator = GetActorRotation();

		ForceNetUpdate();
		return;
	}

	if (nullptr != LyraPlayerState && ((TmpDrawPlayerUID == 1) || LyraPlayerState->GetPlayerUID() == TmpDrawPlayerUID))
	{
		bDebugDraw = true;
	}

	// DrawServerPlayerUID指定的数据
	if (bDebugDraw)
	{
		UCapsuleComponent* CapsuleComponentPtr = GetCapsuleComponent();
		if (nullptr == CapsuleComponentPtr)
		{
			return;
		}

		float CapsuleHalfHeight = CapsuleComponentPtr->GetScaledCapsuleHalfHeight();
		float CapsuleRadius = CapsuleComponentPtr->GetScaledCapsuleRadius();

		FVector ActorLocation = ServerCharacterLocation;
		FRotator ActorRotator = ServerCharacterRotator;
		FVector ServerRotationVectorStart = ActorLocation;
		FVector ServerRotationVectorEnd = ActorLocation + ActorRotator.Vector() * 100;
		ServerRotationVectorEnd.Z = ActorLocation.Z;

		DrawDebugCapsule(GetWorld(), ActorLocation, CapsuleHalfHeight, CapsuleRadius, ActorRotator.Quaternion(), FColor::Green, false, -1, 0, 3.f);
		DrawDebugDirectionalArrow(GetWorld(), ServerRotationVectorStart, ServerRotationVectorEnd, 100, FColor::Green, false, -1, 0, 5.f);

		FVector CurActorLocation = GetActorLocation();
		FRotator CurActorRotator = GetActorRotation();
		FVector CurRotationVectorStart = CurActorLocation;
		FVector CurRotationVectorEnd = CurActorLocation + CurActorRotator.Vector() * 100;
		CurRotationVectorEnd.Z = CurActorLocation.Z;

		DrawDebugDirectionalArrow(GetWorld(), CurRotationVectorStart, CurRotationVectorEnd, 100, FColor::Red, false, -1, 0, 5.f);
	}
#endif
#endif	
}

void ALyraCharacter::TickDebugDrawCharacter()
{
#if ENABLE_DRAW_DEBUG
#if WITH_EDITOR

	TickDebugDrawDir();
	TickDebugDrawInfo();
	TickDebugDrawLocation();
	TickDebugDrawServerPlayer();
	
#endif
#endif	
}
#pragma endregion

#pragma region Rotation
TArray<FGameplayTag> ALyraCharacter::GetRotationModeGameplayTags()
{
	TArray<FGameplayTag> RotationModeTags;
	RotationModeTags.Add(UNeonGameplayGlobalGameSetting::GetLocomotionRotationModePivotal());
	RotationModeTags.Add(UNeonGameplayGlobalGameSetting::GetLocomotionRotationModeTargeted());

	if (RotationModeTags.IsEmpty())
	{
		NEON_UE_LOG(this, LogNeonBase, Warning, TEXT("ALyraCharacter::GetRotationModeGameplayTags - 未获取到任何有效的旋转模式标签"));
	}

	return RotationModeTags;
}

bool ALyraCharacter::OnRotationModeChanged(const FGameplayTag& InRotationModeGameplayTag, bool bNotify)
{
	UAbilitySystemComponent* ASC = GetAbilitySystemComponent();
	if (nullptr == ASC)
	{
		return false;
	}

	// 旋转模式同一时刻只能存在一个, 遍历所有的旋转模式
	TArray<FGameplayTag> RotationModeGameplayTags = GetRotationModeGameplayTags();
	for (FGameplayTag& GameplayTag : RotationModeGameplayTags)
	{
		if (InRotationModeGameplayTag != GameplayTag && ASC->HasMatchingGameplayTag(GameplayTag))
		{
			ASC->SetLooseGameplayTagCount(GameplayTag, 0);

			// 网络复制, 删除Tag
			FGameplayTagContainer GameplayTagContainer;
			GameplayTagContainer.AddTag(GameplayTag);
			ASC->RemoveMinimalReplicationGameplayTags(GameplayTagContainer);
		}
	}


	UpdateCharacterRotationModeFrame = GFrameCounter;
	// Cache current rotation mode
	LastRotationModeGameplayTag = CurrentRotationModeGameplayTag;
	// Cache new rotation mode
	CurrentRotationModeGameplayTag = InRotationModeGameplayTag;

	// 如果存在旋转模式RotationModeGameplayTag
	if (!ASC->HasMatchingGameplayTag(CurrentRotationModeGameplayTag))
	{
		ASC->AddLooseGameplayTag(CurrentRotationModeGameplayTag);
	}
	
	// 网络复制, 添加Tag
	FGameplayTagContainer CurrentRotationModeGameplayTagContainer;
	CurrentRotationModeGameplayTagContainer.AddTag(CurrentRotationModeGameplayTag);
	ASC->AddMinimalReplicationGameplayTags(CurrentRotationModeGameplayTagContainer);

#if ENABLE_VISUAL_LOG
	if (UNeonGameplayGlobalGameSetting::IsEnableDebugNeonCharacter() || NeonCharacter::bLog3CState)
	{
		UE_VLOG(this, LogNeonBase, Log, TEXT("LyraCharacter::OnRotationModeChanged->GFrameCounter:%lld, bHoldGun:%d,\n"
			"Gait-->Current:%s, Last:%s,\n"
			"Rotation-->Current:%s, Last:%s,\n"
			"Stance-->Current:%s, Last:%s\n"
		),
			GFrameCounter, GetNeonCharacterState().bHoldGun,
			*CurrentGaitGameplayTag.ToString(), *LastGaitGameplayTag.ToString(),
			*CurrentRotationModeGameplayTag.ToString(), *LastRotationModeGameplayTag.ToString(),
			*CurrentStanceGameplayTag.ToString(), *LastStanceGameplayTag.ToString()
		);
	}
#endif

	if (UNeonGameplayGlobalGameSetting::IsEnableDebugNeonCharacter() || NeonCharacter::bLog3CState)
	{
		NEON_UE_LOG(this, LogNeonBase, Log, TEXT("LyraCharacter::OnRotationModeChanged->GFrameCounter:%lld, bHoldGun:%d,\n"
			"Gait-->Current:%s, Last:%s,"
			"Rotation-->Current:%s, Last:%s,\n"
			"Stance-->Current:%s, Last:%s\n"
		),
			GFrameCounter, GetNeonCharacterState().bHoldGun,
			*CurrentGaitGameplayTag.ToString(), *LastGaitGameplayTag.ToString(),
			*CurrentRotationModeGameplayTag.ToString(), *LastRotationModeGameplayTag.ToString(),
			*CurrentStanceGameplayTag.ToString(), *LastStanceGameplayTag.ToString()
		);
	}
	return true;
}

bool ALyraCharacter::SetRotationMode4GameplayTag(const FGameplayTag& InRotationModeGameplayTag)
{
	if (UNeonGameplayGlobalGameSetting::IsEnableDebugNeonCharacter() || NeonCharacter::bLog3CState)
	{
		NEON_UE_LOG(this, LogNeonBase, Log, TEXT("LyraCharacter::SetRotationMode4GameplayTag, GFrameCounter:%lld, bHoldGun:%d,\n"
			"Rotation-->Current:%s, InDesired:%s\n"),
			GFrameCounter, GetNeonCharacterState().bHoldGun,
			*CurrentRotationModeGameplayTag.ToString(), *DesiredRotationModeGameplayTag.ToString());
	}

	bRotationModeGameplayTagDirty = true;
	DesiredRotationModeGameplayTag = InRotationModeGameplayTag;

#if ENABLE_VISUAL_LOG
	if (UNeonGameplayGlobalGameSetting::IsEnableDebugNeonCharacter() || NeonCharacter::bLog3CState)
	{
		UE_VLOG(this, LogNeonBase, Log, TEXT("LyraCharacter::SetRotationMode4GameplayTag, GFrameCounter:%lld, bHoldGun:%d,\n"
			"Rotation-->Current:%s, InDesired:%s\n"),
			GFrameCounter, GetNeonCharacterState().bHoldGun,
			*CurrentRotationModeGameplayTag.ToString(), *DesiredRotationModeGameplayTag.ToString());
	}
#endif


	if (nullptr != GetWorld() && GetWorld()->GetNetMode() == NM_Client
		&& nullptr != GetController() && GetController()->IsLocalController()
		&& GetLocalRole() == ROLE_AutonomousProxy && GetRemoteRole() == ROLE_Authority)
	{
		ServerSetRotationMode4GameplayTag(InRotationModeGameplayTag);
	}
	return true;
}

void ALyraCharacter::ResetAndStartRlx2AdsBlockFire(float BlockDuration)
{
	if (UWorld* World = GetWorld())
	{
		SetRlx2AdsWaitFire(true);
		World->GetTimerManager().ClearTimer(RemoveRlx2AdsBlockFireTimer);
		World->GetTimerManager().SetTimer(
			RemoveRlx2AdsBlockFireTimer, 
			this, 
			&ALyraCharacter::StopRlx2AdsBlockFireTimer, 
			BlockDuration
		);
	}
}

void ALyraCharacter::StopRlx2AdsBlockFireTimer()
{
	SetRlx2AdsWaitFire(false);
}

void ALyraCharacter::SetRlx2AdsWaitFire(bool NewValue)
{
	bRlx2AdsWaitFire = NewValue;
}

bool ALyraCharacter::GetRlx2AdsWaitFire() const
{
	return bRlx2AdsWaitFire;
}

void ALyraCharacter::ServerSetRotationMode4GameplayTag_Implementation(const FGameplayTag& InRotationModeGameplayTag)
{
	SetRotationMode4GameplayTag(InRotationModeGameplayTag);
}
#pragma endregion

#pragma region Gait
TArray<FGameplayTag> ALyraCharacter::GetGaitGameplayTags()
{
	TArray<FGameplayTag> GaitTags;
	GaitTags.Add(UNeonGameplayGlobalGameSetting::GetLocomotionGaitModeWalk());
	GaitTags.Add(UNeonGameplayGlobalGameSetting::GetLocomotionGaitModeRun());
	GaitTags.Add(UNeonGameplayGlobalGameSetting::GetLocomotionGaitModeSprint());

	if (GaitTags.IsEmpty())
	{
		NEON_UE_LOG(this, LogNeonBase, Warning, TEXT("ALyraCharacter::GetGaitGameplayTags - 未获取到任何有效的步态标签"));
	}

	return GaitTags;
}

void ALyraCharacter::OnGaitGameplayTagChanged(const FGameplayTag& InGaitGameplayTag, bool bGaitDelegate)
{
	UAbilitySystemComponent* ASC = GetAbilitySystemComponent();
	if (nullptr == ASC)
	{
		return;
	}

	// 步态的设置应该是互斥的, Idle, Walk, Run, Sprint不能同时存在
	TArray<FGameplayTag> GaitGameplayTags = GetGaitGameplayTags();
	for (FGameplayTag& GameplayTag : GaitGameplayTags)
	{
		if (InGaitGameplayTag != GameplayTag && ASC->HasMatchingGameplayTag(GameplayTag))
		{
			ASC->SetLooseGameplayTagCount(GameplayTag, 0);

			// 网络复制, 删除Tag
			FGameplayTagContainer GameplayTagContainer;
			GameplayTagContainer.AddTag(GameplayTag);
			ASC->RemoveMinimalReplicationGameplayTags(GameplayTagContainer);
		}
	}

	// ZLF TODO: 新版本使用Tag, 是使用Tag进行网络同步, 本地和远程触发会引起Tag的计数新增或者删除, 待修改实现
	// TODO: 修复Bug， OnRep 复制触发时，GaitAxis已被设置为新值，此时LasGaitAxis与GaitAxis相同
	LastGaitGameplayTag = CurrentGaitGameplayTag;
	CurrentGaitGameplayTag = InGaitGameplayTag;

	// 如果存在旋转模式RotationModeGameplayTag
	if (!ASC->HasMatchingGameplayTag(CurrentGaitGameplayTag))
	{
		ASC->AddLooseGameplayTag(CurrentGaitGameplayTag);
	}

	// 网络复制, 删除Tag
	FGameplayTagContainer CurrentGaitGameplayTagContainer;
	CurrentGaitGameplayTagContainer.AddTag(CurrentGaitGameplayTag);
	ASC->AddMinimalReplicationGameplayTags(CurrentGaitGameplayTagContainer);

#if ENABLE_VISUAL_LOG
	if (UNeonGameplayGlobalGameSetting::IsEnableDebugNeonCharacter() || NeonCharacter::bLog3CState)
	{
		UE_VLOG(this, LogNeonBase, Log, TEXT("ALyraCharacter::OnGaitGameplayTagChanged->GFrameCounter:%lld, bHoldGun:%d,\n"
			"Gait-->Current:%s, LastGait:%s,\n"
			"Rotation-->Current:%s, Last:%s,\n"
			"Stance-->Current:%s, Last:%s\n"
		),
			GFrameCounter, GetNeonCharacterState().bHoldGun,
			*CurrentGaitGameplayTag.ToString(), *LastGaitGameplayTag.ToString(),
			*CurrentRotationModeGameplayTag.ToString(), *LastRotationModeGameplayTag.ToString(),
			*CurrentStanceGameplayTag.ToString(), *LastStanceGameplayTag.ToString()
		);
	}
#endif

	if (UNeonGameplayGlobalGameSetting::IsEnableDebugNeonCharacter() || NeonCharacter::bLog3CState)
	{
		NEON_UE_LOG(this, LogNeonBase, Log, TEXT("ALyraCharacter::OnGaitGameplayTagChanged->GFrameCounter:%lld, bHoldGun:%d,\n"
			"Gait-->Current:%s, Last:%s,\n"
			"Rotation-->Current:%s, Last:%s,\n"
			"Stance-->Current:%s, Last:%s\n"
		),
			GFrameCounter, GetNeonCharacterState().bHoldGun,
			*CurrentGaitGameplayTag.ToString(), *LastGaitGameplayTag.ToString(),
			*CurrentRotationModeGameplayTag.ToString(), *LastRotationModeGameplayTag.ToString(),
			*CurrentStanceGameplayTag.ToString(), *LastStanceGameplayTag.ToString()
		);
	}

	ULyraCharacterMovementComponent* LyraCharacterMovementComponent = Cast<ULyraCharacterMovementComponent>(GetCharacterMovement());
	if (nullptr == LyraCharacterMovementComponent)
	{
		return;
	}

	if (NeonCharacterState.bRolling || NeonCharacterState.bInAir || NeonCharacterState.bProne)
	{
		NeonCharacterState.SetState(ENeonCharacterState::Walk, false);
		NeonCharacterState.SetState(ENeonCharacterState::Run, false);
		NeonCharacterState.SetState(ENeonCharacterState::Sprint, false);
	}
	else
	{
		NeonCharacterState.SetState(ENeonCharacterState::Stand, LyraCharacterMovementComponent->Velocity.IsNearlyZero(VelocityIsNearlyZeroThreshold));
		if (NeonCharacterState.bStand)
		{
			NeonCharacterState.SetState(ENeonCharacterState::Run, false);
			NeonCharacterState.SetState(ENeonCharacterState::Sprint, false);
			NeonCharacterState.bSprint2Stand = false;
		}
		else
		{
			NeonCharacterState.SetState(ENeonCharacterState::Stand, GetCurrentGaitGameplayTag() == UNeonGameplayGlobalGameSetting::GetLocomotionGaitModeWalk());
			bool bHasPlayerInput = LyraCharacterMovementComponent->HasPlayerInput();
			if (GetCurrentGaitGameplayTag() == UNeonGameplayGlobalGameSetting::GetLocomotionGaitModeWalk())
			{
				NeonCharacterState.SetState(ENeonCharacterState::Run, false);
				NeonCharacterState.SetState(ENeonCharacterState::Sprint, false);
			}
			else if (GetCurrentGaitGameplayTag() == UNeonGameplayGlobalGameSetting::GetLocomotionGaitModeRun())
			{
				if (GetCurrentGaitGameplayTag() == UNeonGameplayGlobalGameSetting::GetLocomotionGaitModeSprint() && !bHasPlayerInput)
				{
					NeonCharacterState.SetState(ENeonCharacterState::Run, false);
					NeonCharacterState.SetState(ENeonCharacterState::Sprint, true);
					NeonCharacterState.bSprint2Stand = true;
				}
				else
				{
					NeonCharacterState.SetState(ENeonCharacterState::Run, true);
					NeonCharacterState.SetState(ENeonCharacterState::Sprint, false);
					NeonCharacterState.bSprint2Stand = false;
				}
			}
			else if (GetCurrentGaitGameplayTag() == UNeonGameplayGlobalGameSetting::GetLocomotionGaitModeSprint())
			{
				NeonCharacterState.SetState(ENeonCharacterState::Run, false);
				NeonCharacterState.SetState(ENeonCharacterState::Sprint, true);
				NeonCharacterState.bSprint2Stand = true;
			}
		}
	}
}

void ALyraCharacter::SetGait4GameplayTag(const FGameplayTag& InGaitGameplayTag, bool bGaitDelegate)
{
	bGaitGameplayTagDirty = true;
	DesiredGaitGameplayTag = InGaitGameplayTag;

#if ENABLE_VISUAL_LOG
	if (UNeonGameplayGlobalGameSetting::IsEnableDebugNeonCharacter() || NeonCharacter::bLog3CState)
	{
		UE_VLOG(this, LogNeonBase, Log, TEXT("LyraCharacter::SetGait4GameplayTag, GFrameCounter:%lld, bHoldGun:%d,\n"
			"Gait-->Current:%s, InDesired:%s\n"),
			GFrameCounter, GetNeonCharacterState().bHoldGun,
			*CurrentGaitGameplayTag.ToString(), *DesiredGaitGameplayTag.ToString());
	}
#endif

	if (UNeonGameplayGlobalGameSetting::IsEnableDebugNeonCharacter() || NeonCharacter::bLog3CState)
	{
		NEON_UE_LOG(this, LogNeonBase, Log, TEXT("LyraCharacter::SetGait4GameplayTag, GFrameCounter:%lld, bHoldGun:%d,\n"
			"Gait-->Current:%s, InDesired:%s\n"),
			GFrameCounter, GetNeonCharacterState().bHoldGun,
			*CurrentGaitGameplayTag.ToString(), *DesiredGaitGameplayTag.ToString());
	}

	if (nullptr != GetWorld() && GetWorld()->GetNetMode() == NM_Client 
		&& nullptr != GetController() && GetController()->IsLocalController()
		&& GetLocalRole() == ROLE_AutonomousProxy && GetRemoteRole() == ROLE_Authority)
	{
		ServerSetGait4GameplayTag(InGaitGameplayTag, bGaitDelegate);
	}
}

void ALyraCharacter::ServerSetGait4GameplayTag_Implementation(const FGameplayTag& InGaitGameplayTag, bool bGaitDelegate)
{
	SetGait4GameplayTag(InGaitGameplayTag, bGaitDelegate);
}
#pragma endregion

#pragma region Stance
TArray<FGameplayTag> ALyraCharacter::GetStanceGameplayTags()
{
	TArray<FGameplayTag> StanceTags;
	StanceTags.Add(UNeonGameplayGlobalGameSetting::GetLocomotionStanceStand());
	StanceTags.Add(UNeonGameplayGlobalGameSetting::GetLocomotionStanceCrouch());
	StanceTags.Add(UNeonGameplayGlobalGameSetting::GetLocomotionStanceDive());
	StanceTags.Add(UNeonGameplayGlobalGameSetting::GetLocomotionStanceProne());

	if (StanceTags.IsEmpty())
	{
		NEON_UE_LOG(this, LogNeonBase, Warning, TEXT("ALyraCharacter::GetStanceGameplayTags - 未获取到任何有效的姿态标签"));
	}

	return StanceTags;
}

void ALyraCharacter::OnStanceGameplayTagChanged(FGameplayTag InStanceGameplayTag)
{
	UAbilitySystemComponent* ASC = GetAbilitySystemComponent();
	if (nullptr == ASC)
	{
		return;
	}

	// 某个时刻步态只能同时存在一个
	TArray<FGameplayTag> StanceGameplayTags = GetStanceGameplayTags();
	for (FGameplayTag& GameplayTag : StanceGameplayTags)
	{
		if (InStanceGameplayTag != GameplayTag && ASC->HasMatchingGameplayTag(GameplayTag))
		{
			ASC->SetLooseGameplayTagCount(GameplayTag, 0);

			// 网络复制, 删除Tag
			FGameplayTagContainer GameplayTagContainer;
			GameplayTagContainer.AddTag(GameplayTag);
			ASC->RemoveMinimalReplicationGameplayTags(GameplayTagContainer);
		}
	}

	LastStanceGameplayTag = CurrentStanceGameplayTag;
	CurrentStanceGameplayTag = InStanceGameplayTag;

	if (!ASC->HasMatchingGameplayTag(CurrentStanceGameplayTag))
	{
		ASC->AddLooseGameplayTag(CurrentStanceGameplayTag);
	}

	// 添加复制Tag
	FGameplayTagContainer CurrentStanceGameplayTagContainer;
	CurrentStanceGameplayTagContainer.AddTag(CurrentStanceGameplayTag);
	ASC->AddMinimalReplicationGameplayTags(CurrentStanceGameplayTagContainer);

#if ENABLE_VISUAL_LOG
	if (UNeonGameplayGlobalGameSetting::IsEnableDebugNeonCharacter() || NeonCharacter::bLog3CState)
	{
		UE_VLOG(this, LogNeonBase, Log, TEXT("LyraCharacter::OnStanceGameplayTagChanged->GFrameCounter:%lld, bHoldGun:%d,\n"
			"Gait-->Current:%s, Last:%s,\n"
			"Rotation-->Current:%s, Last:%s,\n"
			"Stance-->Current:%s, Last:%s\n"
		),
			GFrameCounter, GetNeonCharacterState().bHoldGun,
			*CurrentGaitGameplayTag.ToString(), *LastGaitGameplayTag.ToString(),
			*CurrentRotationModeGameplayTag.ToString(), *LastRotationModeGameplayTag.ToString(),
			*CurrentStanceGameplayTag.ToString(), *LastStanceGameplayTag.ToString()
		);
	}
#endif
	if (UNeonGameplayGlobalGameSetting::IsEnableDebugNeonCharacter() || NeonCharacter::bLog3CState)
	{
		NEON_UE_LOG(this, LogNeonBase, Log, TEXT("LyraCharacter::OnStanceGameplayTagChanged->GFrameCounter:%lld, bHoldGun:%d,\n"
			"Gait-->Current:%s, Last:%s,\n"
			"Rotation-->Current:%s, Last:%s,\n"
			"Stance-->Current:%s, Last:%s\n"
		),
			GFrameCounter, GetNeonCharacterState().bHoldGun,
			*CurrentGaitGameplayTag.ToString(), *LastGaitGameplayTag.ToString(),
			*CurrentRotationModeGameplayTag.ToString(), *LastRotationModeGameplayTag.ToString(),
			*CurrentStanceGameplayTag.ToString(), *LastStanceGameplayTag.ToString()
		);
	}

	if (CharacterStanceDelegate.IsBound())
	{
		CharacterStanceDelegate.Broadcast(this);
	}
	if (OnStanceChangedDelegate.IsBound())
	{
		OnStanceChangedDelegate.Broadcast(LastStanceGameplayTag, CurrentStanceGameplayTag);
	}
}

bool ALyraCharacter::SetStance4GameplayTag(FGameplayTag InStanceGameplayTag)
{
	DesiredStanceGameplayTag = InStanceGameplayTag;
	bStanceGameplayTagDirty = true;

#if ENABLE_VISUAL_LOG
	if (UNeonGameplayGlobalGameSetting::IsEnableDebugNeonCharacter() || NeonCharacter::bLog3CState)
	{
		UE_VLOG(this, LogNeonBase, Log, TEXT("LyraCharacter::SetStance4GameplayTag GFrameCounter:%lld, bHoldGun:%d,\n"
			"Stance-->Current:%s, InDesired:%s\n"),
			GFrameCounter, GetNeonCharacterState().bHoldGun,
			*CurrentStanceGameplayTag.ToString(), *DesiredStanceGameplayTag.ToString());
	}
#endif

	if (UNeonGameplayGlobalGameSetting::IsEnableDebugNeonCharacter() || NeonCharacter::bLog3CState)
	{
		NEON_UE_LOG(this, LogNeonBase, Log, TEXT("LyraCharacter::SetStance4GameplayTag GFrameCounter:%lld, bHoldGun:%d,\n"
			"Stance-->Current:%s, InDesired:%s\n"),
			GFrameCounter, GetNeonCharacterState().bHoldGun,
			*CurrentStanceGameplayTag.ToString(), *DesiredStanceGameplayTag.ToString());
	}

	if (nullptr != GetWorld() && GetWorld()->GetNetMode() == NM_Client
		&& nullptr != GetController() && GetController()->IsLocalController()
		&& GetLocalRole() == ROLE_AutonomousProxy && GetRemoteRole() == ROLE_Authority)
	{
		ServerSetStance4GameplayTag(InStanceGameplayTag);
	}
	return true;
}

void ALyraCharacter::ServerSetStance4GameplayTag_Implementation(const FGameplayTag& InStanceGameplayTag)
{
	SetStance4GameplayTag(InStanceGameplayTag);
}
#pragma endregion

#pragma region Dive
void ALyraCharacter::PlayDiveEffects(const FHitResult& HitResult, bool bEffect, FName SocketName, float AttachTime, UAkAudioEvent* AkAudioEvent)
{
	if (UNeonGlobalWeaponSubsystem* WeaponSubsystem = UNeonGlobalWeaponSubsystem::Get(GetWorld()))
	{
		const FSurfaceImpactEffect* Effect = WeaponSubsystem->GetImpactEffectFromHit(HitResult);
		if (!Effect || !IsValid(HitResult.GetActor()))
		{
			return;
		}

		UWorld* World = HitResult.GetActor()->GetWorld();
		if (!World)
		{
			return;
		}

		FVector Location = HitResult.ImpactPoint;
		Location.Z += 3.f;

		if (Effect->Dive2FloorEffects.Num() > 0)
		{
			if (bEffect)
			{
				for (int i = 0; i < Effect->Dive2FloorEffects.Num(); ++i)
				{
					UNeonBlueprintFunctionLibrary::SpawnAttachAutoReleaseFX(Cast<UFXSystemAsset>(Effect->Dive2FloorEffects[i]), GetMesh(), SocketName, AttachTime);
				}
			}

			if (nullptr != AkAudioEvent)
			{
				UNeonBlueprintFunctionLibrary::PlayPhysicsSoundAtLocation(HitResult.GetActor(), Location,
					AkAudioEvent, Effect->TypeName, GetLocalRole() == ROLE_AutonomousProxy, nullptr);
			}
		}
	}

	if (nullptr != GetWorld() && GetWorld()->GetNetMode() == NM_Client
		&& nullptr != GetController() && GetController()->IsLocalController()
		&& GetLocalRole() == ROLE_AutonomousProxy && GetRemoteRole() == ROLE_Authority)
	{
		ServerPlayDiveEffects(HitResult, bEffect, SocketName, AttachTime, AkAudioEvent);
	}
}

void ALyraCharacter::ServerPlayDiveEffects_Implementation(const FHitResult& HitResult, bool bEffect, FName SocketName, float AttachTime, UAkAudioEvent* AkAudioEvent)
{
	MulticastPlayDiveEffects(HitResult, bEffect, SocketName, AttachTime, AkAudioEvent);
}

void ALyraCharacter::MulticastPlayDiveEffects_Implementation(const FHitResult& HitResult, bool bEffect, FName SocketName, float AttachTime, UAkAudioEvent* AkAudioEvent)
{
	if (nullptr != GetWorld() && NM_DedicatedServer == GetWorld()->GetNetMode())
	{
		return;
	}

	if (GetLocalRole() == ROLE_AutonomousProxy)
	{
		return;
	}

	PlayDiveEffects(HitResult, bEffect, SocketName, AttachTime, AkAudioEvent);
}
#pragma endregion Dive

#pragma region AnimationState

void ALyraCharacter::OnTimer0_001()
{
	bGaitGameplayTagChanged = false;
	bRotationModeGameplayTagChanged = false;
	bStanceGameplayTagChanged = false;


	{
		// 在同一帧内多次调用,
		// 比如步态由Run->Sprint->Run, 这个时候bGaitGameplayTagDirty = true;
		// 但是期望的步态和当前的步态是一致的, 步态并没有改变
		if (bGaitGameplayTagDirty && CurrentGaitGameplayTag != DesiredGaitGameplayTag)
		{
			bGaitGameplayTagChanged = true;
		}

		if (bRotationModeGameplayTagDirty && CurrentRotationModeGameplayTag != DesiredRotationModeGameplayTag)
		{
			bRotationModeGameplayTagChanged = true;
		}

		if (bStanceGameplayTagDirty && CurrentStanceGameplayTag != DesiredStanceGameplayTag)
		{
			bStanceGameplayTagChanged = true;
		}
	}

	{
		// 同帧改变多个状态, VMM只希望有对应的改变通知
		if (bGaitGameplayTagChanged && bRotationModeGameplayTagChanged)
		{
			bSkipVMMGaitChanged = true;
		}

		if (bGaitGameplayTagChanged && bStanceGameplayTagChanged)
		{
			bSkipVMMGaitChanged = true;
		}

		if (bRotationModeGameplayTagChanged && bStanceGameplayTagChanged)
		{
			bSkipVMMRotationModeChanged = true;
		}
	}

#if ENABLE_VISUAL_LOG
	if (UNeonGameplayGlobalGameSetting::IsEnableDebugNeonCharacter() || NeonCharacter::bLog3CState)
	{
		UE_VLOG(this, LogNeonBase, Log, TEXT("LyraCharacter::OnTimer0_001_Start, GFrameCounter:%lld, bHoldGun:%d ->\n"
			"Gait-->Current:%s, Last:%s, Desired:%s\n"
			"Rotation-->Current:%s, Last:%s, Desired:%s\n"
			"Stance-->Current:%s, Last:%s, Desired:%s\n"
		),
			GFrameCounter, GetNeonCharacterState().bHoldGun,
			*CurrentGaitGameplayTag.ToString(), *LastGaitGameplayTag.ToString(), *DesiredGaitGameplayTag.ToString(),
			*CurrentRotationModeGameplayTag.ToString(), *LastRotationModeGameplayTag.ToString(), *DesiredRotationModeGameplayTag.ToString(),
			*CurrentStanceGameplayTag.ToString(), *LastStanceGameplayTag.ToString(), *DesiredStanceGameplayTag.ToString()
		);
	}
#endif

	if (bGaitGameplayTagChanged)
	{
		bGaitGameplayTagDirty = false;
		OnGaitGameplayTagChanged(DesiredGaitGameplayTag);
	}

	if (bRotationModeGameplayTagChanged)
	{
		bRotationModeGameplayTagDirty = false;
		OnRotationModeChanged(DesiredRotationModeGameplayTag);
	}

	if (bStanceGameplayTagChanged)
	{
		bStanceGameplayTagDirty = false;
		OnStanceGameplayTagChanged(DesiredStanceGameplayTag);
	}

	bRotationModeGameplayTagDirty = false;
	bGaitGameplayTagDirty = false;
	bStanceGameplayTagDirty = false;

	bSkipVMMGaitChanged = false;
	bSkipVMMRotationModeChanged = false;


#if ENABLE_VISUAL_LOG
	if (UNeonGameplayGlobalGameSetting::IsEnableDebugNeonCharacter() || NeonCharacter::bLog3CState)
	{
		UE_VLOG(this, LogNeonBase, Log, TEXT("LyraCharacter::OnTimer0_001_End, GFrameCounter:%lld, bHoldGun:%d ->\n"
			"Gait-->Current:%s, Last:%s, Desired:%s\n"
			"Rotation-->Current:%s, Last:%s, Desired:%s\n"
			"Stance-->Current:%s, Last:%s, Desired:%s\n"
		),
			GFrameCounter, GetNeonCharacterState().bHoldGun,
			*CurrentGaitGameplayTag.ToString(), *LastGaitGameplayTag.ToString(), *DesiredGaitGameplayTag.ToString(),
			*CurrentRotationModeGameplayTag.ToString(), *LastRotationModeGameplayTag.ToString(), *DesiredRotationModeGameplayTag.ToString(),
			*CurrentStanceGameplayTag.ToString(), *LastStanceGameplayTag.ToString(), *DesiredStanceGameplayTag.ToString()
		);
	}
#endif

	if (UNeonGameplayGlobalGameSetting::IsEnableDebugNeonCharacter() || NeonCharacter::bLog3CState)
	{
		NEON_UE_LOG(this, LogNeonBase, Log, TEXT("LyraCharacter::OnTimer0_001_End, GFrameCounter:%lld, bHoldGun:%d ->\n"
			"Gait-->Current:%s, Last:%s, Desired:%s\n"
			"Rotation-->Current:%s, Last:%s, Desired:%s\n"
			"Stance-->Current:%s, Last:%s, Desired:%s\n"
		),
			GFrameCounter, GetNeonCharacterState().bHoldGun,
			*CurrentGaitGameplayTag.ToString(), *LastGaitGameplayTag.ToString(), *DesiredGaitGameplayTag.ToString(),
			*CurrentRotationModeGameplayTag.ToString(), *LastRotationModeGameplayTag.ToString(), *DesiredRotationModeGameplayTag.ToString(),
			*CurrentStanceGameplayTag.ToString(), *LastStanceGameplayTag.ToString(), *DesiredStanceGameplayTag.ToString()
		);
	}
	// UE_VLOG(GetCharacterMovement(), LogNeonCMC, Log, TEXT("%llu, %hs"), GFrameCounter, __FUNCTION__);
}


void ALyraCharacter::RegisterAnimationTagCallback()
{
	RegisteroAbilityTag2LocostateTagCallback();
	RegisteroOwnedTag2LocostateTagCallback();
	Register1PAnimationTagCallback();
	Register3PAnimationTagCallback();
}

void ALyraCharacter::RegisteroAbilityTag2LocostateTagCallback()
{
	if (!HeroAbilityTag2LocostateDataTablePath.IsValid())
	{
		NEON_UE_LOG(this, LogNeonBase, Log, TEXT("HeroAbilityTag2LocostateDataTablePath is null ......."));
		return;
	}

	UDataTable* HeroAbilityTag2LocostateTagDataTable = nullptr;
	if (HeroAbilityTag2LocostateDataTablePath.IsAsset())
	{
		HeroAbilityTag2LocostateTagDataTable = Cast<UDataTable>(HeroAbilityTag2LocostateDataTablePath.TryLoad());
	}

	if (nullptr != HeroAbilityTag2LocostateTagDataTable)
	{
		TArray<FHeroMutualExclusionLocostateTableRow*> HeroAbilityTag2LocostateTags;
		HeroAbilityTag2LocostateTagDataTable->GetAllRows(TEXT("HeroAbilityTag2LocostateTagDataTable"), HeroAbilityTag2LocostateTags);

		for (FHeroMutualExclusionLocostateTableRow* TableRow : HeroAbilityTag2LocostateTags)
		{
			if (nullptr != TableRow)
			{
				HeroAbilityTag2LocostateMap.FindOrAdd(TableRow->ASCTag) = *TableRow;
			}
		}
	}
	else
	{
		NEON_UE_LOG(this, LogNeonBase, Log, TEXT("HeroAbilityTag2LocostateDataTablePath Load Failure ....... %s"), *HeroAbilityTag2LocostateDataTablePath.GetAssetName());
	}
}

void ALyraCharacter::RegisteroOwnedTag2LocostateTagCallback()
{
	if (!HeroOwnedTag2LocostateDataTablePath.IsValid())
	{
		NEON_UE_LOG(this, LogNeonBase, Log, TEXT("HeroOwnedTag2LocostateDataTablePath is null ......."));
		return;
	}

	UDataTable* HeroOwnedTag2LocostateTagDataTable = nullptr;
	if (HeroOwnedTag2LocostateDataTablePath.IsAsset())
	{
		HeroOwnedTag2LocostateTagDataTable = Cast<UDataTable>(HeroOwnedTag2LocostateDataTablePath.TryLoad());
	}

	if (nullptr != HeroOwnedTag2LocostateTagDataTable)
	{
		TArray<FHeroMutualExclusionLocostateTableRow*> HeroOwnedTag2LocostateTags;
		HeroOwnedTag2LocostateTagDataTable->GetAllRows(TEXT("HeroOwnedTag2LocostateTagDataTable"), HeroOwnedTag2LocostateTags);

		for (FHeroMutualExclusionLocostateTableRow* TableRow : HeroOwnedTag2LocostateTags)
		{
			if (nullptr != TableRow)
			{
				HeroOwnedTag2LocostateMap.FindOrAdd(TableRow->ASCTag) = *TableRow;

				FGameplayTagEventInfo& GameplayTagEventInfo = GameplayTagEventInfos.FindOrAdd(TableRow->ASCTag);
				GameplayTagEventInfo.EventTag = TableRow->ASCTag;
				GameplayTagEventInfo.NewOrRemoveHandle = AbilitySystemComponent->RegisterGameplayTagEvent(TableRow->ASCTag,
					EGameplayTagEventType::NewOrRemoved).AddUObject(this, &ALyraCharacter::OnAnimationStateGameplayTagNewOrRemovedCallback);
			}
		}
	}
	else
	{
		NEON_UE_LOG(this, LogNeonBase, Log, TEXT("HeroOwnedTag2LocostateDataTablePath Load Failure ....... %s"), *HeroOwnedTag2LocostateDataTablePath.GetAssetName());
	}
}

void ALyraCharacter::Register1PAnimationTagCallback()
{
	if (nullptr == GetLyraAbilitySystemComponent())
	{
		NEON_UE_LOG(this, LogNeonBase, Error, TEXT("RegisterAnimationTagCallback AbilitySystemComponent is nullptr"));
		return;
	}

	if (GetLocalRole() != ROLE_SimulatedProxy)
	{
		// 注册1P事件
		// EventTag_Movement_ADS
		FGameplayTagEventInfo& GameplayTagEventInfo = GameplayTagEventInfos.FindOrAdd(UNeonGameplayGlobalGameSetting::GetEventTagMovementADS());
		GameplayTagEventInfo.EventTag = UNeonGameplayGlobalGameSetting::GetEventTagMovementADS();
		GameplayTagEventInfo.NewOrRemoveHandle = AbilitySystemComponent->RegisterGameplayTagEvent(UNeonGameplayGlobalGameSetting::GetEventTagMovementADS(),
			EGameplayTagEventType::NewOrRemoved).AddUObject(this, &ALyraCharacter::OnAnimationStateGameplayTagNewOrRemovedCallback);

		// OnAbilityActivatedCallbackHandle = GetLyraAbilitySystemComponent()->AbilityActivatedCallbacks.AddUObject(this, &ALyraCharacter::OnAbilityActivatedCallback);
		OnAbilityActivatedCallbackHandle = GetLyraAbilitySystemComponent()->AbilityPreActivatePostCallbacks.AddUObject(this, &ALyraCharacter::OnAbilityActivatedCallback);
		OnAbilityEndedHandle = AbilitySystemComponent->OnAbilityEnded.AddUObject(this, &ALyraCharacter::OnAbilityEnded);
	}
}

void ALyraCharacter::Register3PAnimationTagCallback()
{
	if (nullptr == GetLyraAbilitySystemComponent())
	{
		NEON_UE_LOG(this, LogNeonBase, Error, TEXT("RegisterAnimationTagCallback AbilitySystemComponent is nullptr"));
		return;
	}

	if (GetLocalRole() == ROLE_SimulatedProxy)
	{
		// 注册3P事件
		// 注冊步态
		{
			FGameplayTagEventInfo& GameplayTagEventInfo = GameplayTagEventInfos.FindOrAdd(UNeonGameplayGlobalGameSetting::GetLocomotionGaitModeSprint());
			GameplayTagEventInfo.EventTag = UNeonGameplayGlobalGameSetting::GetLocomotionGaitModeSprint();
			GameplayTagEventInfo.NewOrRemoveHandle = AbilitySystemComponent->RegisterGameplayTagEvent(UNeonGameplayGlobalGameSetting::GetLocomotionGaitModeSprint(),
				EGameplayTagEventType::NewOrRemoved).AddUObject(this, &ALyraCharacter::OnAnimationStateGameplayTagNewOrRemovedCallback);
		}

		{
			FGameplayTagEventInfo& GameplayTagEventInfo = GameplayTagEventInfos.FindOrAdd(UNeonGameplayGlobalGameSetting::GetLocomotionGaitModeRun());
			GameplayTagEventInfo.EventTag = UNeonGameplayGlobalGameSetting::GetLocomotionGaitModeRun();
			GameplayTagEventInfo.NewOrRemoveHandle = AbilitySystemComponent->RegisterGameplayTagEvent(UNeonGameplayGlobalGameSetting::GetLocomotionGaitModeRun(),
				EGameplayTagEventType::NewOrRemoved).AddUObject(this, &ALyraCharacter::OnAnimationStateGameplayTagNewOrRemovedCallback);
		}

		{
			FGameplayTagEventInfo& GameplayTagEventInfo = GameplayTagEventInfos.FindOrAdd(UNeonGameplayGlobalGameSetting::GetLocomotionGaitModeWalk());
			GameplayTagEventInfo.EventTag = UNeonGameplayGlobalGameSetting::GetLocomotionGaitModeWalk();
			GameplayTagEventInfo.NewOrRemoveHandle = AbilitySystemComponent->RegisterGameplayTagEvent(UNeonGameplayGlobalGameSetting::GetLocomotionGaitModeWalk(),
				EGameplayTagEventType::NewOrRemoved).AddUObject(this, &ALyraCharacter::OnAnimationStateGameplayTagNewOrRemovedCallback);
		}

		{
			FGameplayTagEventInfo& GameplayTagEventInfo = GameplayTagEventInfos.FindOrAdd(UNeonGameplayGlobalGameSetting::GetLocomotionGaitModeIdle());
			GameplayTagEventInfo.EventTag = UNeonGameplayGlobalGameSetting::GetLocomotionGaitModeIdle();
			GameplayTagEventInfo.NewOrRemoveHandle = AbilitySystemComponent->RegisterGameplayTagEvent(UNeonGameplayGlobalGameSetting::GetLocomotionGaitModeIdle(),
				EGameplayTagEventType::NewOrRemoved).AddUObject(this, &ALyraCharacter::OnAnimationStateGameplayTagNewOrRemovedCallback);
		}

		// 注册旋转模式
		{
			FGameplayTagEventInfo& GameplayTagEventInfo = GameplayTagEventInfos.FindOrAdd(UNeonGameplayGlobalGameSetting::GetLocomotionRotationModePivotal());
			GameplayTagEventInfo.EventTag = UNeonGameplayGlobalGameSetting::GetLocomotionRotationModePivotal();
			GameplayTagEventInfo.NewOrRemoveHandle = AbilitySystemComponent->RegisterGameplayTagEvent(UNeonGameplayGlobalGameSetting::GetLocomotionRotationModePivotal(),
				EGameplayTagEventType::NewOrRemoved).AddUObject(this, &ALyraCharacter::OnAnimationStateGameplayTagNewOrRemovedCallback);
		}

		{
			FGameplayTagEventInfo& GameplayTagEventInfo = GameplayTagEventInfos.FindOrAdd(UNeonGameplayGlobalGameSetting::GetLocomotionRotationModeTargeted());
			GameplayTagEventInfo.EventTag = UNeonGameplayGlobalGameSetting::GetLocomotionRotationModeTargeted();
			GameplayTagEventInfo.NewOrRemoveHandle = AbilitySystemComponent->RegisterGameplayTagEvent(UNeonGameplayGlobalGameSetting::GetLocomotionRotationModeTargeted(),
				EGameplayTagEventType::NewOrRemoved).AddUObject(this, &ALyraCharacter::OnAnimationStateGameplayTagNewOrRemovedCallback);
		}

		// 注册姿态
		{
			FGameplayTagEventInfo& GameplayTagEventInfo = GameplayTagEventInfos.FindOrAdd(UNeonGameplayGlobalGameSetting::GetLocomotionStanceStand());
			GameplayTagEventInfo.EventTag = UNeonGameplayGlobalGameSetting::GetLocomotionStanceStand();
			GameplayTagEventInfo.NewOrRemoveHandle = AbilitySystemComponent->RegisterGameplayTagEvent(UNeonGameplayGlobalGameSetting::GetLocomotionStanceStand(),
				EGameplayTagEventType::NewOrRemoved).AddUObject(this, &ALyraCharacter::OnAnimationStateGameplayTagNewOrRemovedCallback);
		}

		{
			FGameplayTagEventInfo& GameplayTagEventInfo = GameplayTagEventInfos.FindOrAdd(UNeonGameplayGlobalGameSetting::GetLocomotionStanceCrouch());
			GameplayTagEventInfo.EventTag = UNeonGameplayGlobalGameSetting::GetLocomotionStanceCrouch();
			GameplayTagEventInfo.NewOrRemoveHandle = AbilitySystemComponent->RegisterGameplayTagEvent(UNeonGameplayGlobalGameSetting::GetLocomotionStanceCrouch(),
				EGameplayTagEventType::NewOrRemoved).AddUObject(this, &ALyraCharacter::OnAnimationStateGameplayTagNewOrRemovedCallback);
		}

		{
			FGameplayTagEventInfo& GameplayTagEventInfo = GameplayTagEventInfos.FindOrAdd(UNeonGameplayGlobalGameSetting::GetLocomotionStanceProne());
			GameplayTagEventInfo.EventTag = UNeonGameplayGlobalGameSetting::GetLocomotionStanceProne();
			GameplayTagEventInfo.NewOrRemoveHandle = AbilitySystemComponent->RegisterGameplayTagEvent(UNeonGameplayGlobalGameSetting::GetLocomotionStanceProne(),
				EGameplayTagEventType::NewOrRemoved).AddUObject(this, &ALyraCharacter::OnAnimationStateGameplayTagNewOrRemovedCallback);
		}

		{
			FGameplayTagEventInfo& GameplayTagEventInfo = GameplayTagEventInfos.FindOrAdd(UNeonGameplayGlobalGameSetting::GetLocomotionStanceDive());
			GameplayTagEventInfo.EventTag = UNeonGameplayGlobalGameSetting::GetLocomotionStanceDive();
			GameplayTagEventInfo.NewOrRemoveHandle = AbilitySystemComponent->RegisterGameplayTagEvent(UNeonGameplayGlobalGameSetting::GetLocomotionStanceDive(),
				EGameplayTagEventType::NewOrRemoved).AddUObject(this, &ALyraCharacter::OnAnimationStateGameplayTagNewOrRemovedCallback);
		}

	}
}

void ALyraCharacter::UnRegisterAnimationTagCallback()
{	
	if (nullptr  == GetLyraAbilitySystemComponent())
	{
		return;
	}

	// AbilitySystemComponent->AbilityActivatedCallbacks.Remove(OnAbilityActivatedCallbackHandle);
	GetLyraAbilitySystemComponent()->AbilityPreActivatePostCallbacks.Remove(OnAbilityActivatedCallbackHandle);
	AbilitySystemComponent->OnAbilityEnded.Remove(OnAbilityEndedHandle);

	TMap<FGameplayTag, FGameplayTagEventInfo>::TIterator It = GameplayTagEventInfos.CreateIterator();
	for (; It; ++It)
	{
		FGameplayTagEventInfo& GameplayTagEventInfo = It.Value();
		if (GameplayTagEventInfo.NewOrRemoveHandle.IsValid())
		{
			AbilitySystemComponent->UnregisterGameplayTagEvent(GameplayTagEventInfo.NewOrRemoveHandle, It.Key(), EGameplayTagEventType::NewOrRemoved);
		}
		if (GameplayTagEventInfo.AnyCountChangeHandle.IsValid())
		{
			AbilitySystemComponent->UnregisterGameplayTagEvent(GameplayTagEventInfo.AnyCountChangeHandle, It.Key(), EGameplayTagEventType::AnyCountChange);
		}
	}
}

void ALyraCharacter::OnAnimationStateGameplayTagNewOrRemovedCallback(const FGameplayTag OwnedTag, int32 NewCount)
{
	if (GetNetMode() == NM_DedicatedServer)
	{
		OnDSAnimationStateGameplayTagNewOrRemovedCallback(OwnedTag, NewCount);
	}
	else
	{
		OnClientAnimationStateGameplayTagNewOrRemovedCallback(OwnedTag, NewCount);
	}
}

void ALyraCharacter::OnClientAnimationStateGameplayTagNewOrRemovedCallback(const FGameplayTag OwnedTag, int32 NewCount)
{
	if (GetLocalRole() == ROLE_SimulatedProxy)
	{
		// 3P
		if (NewCount > 0)
		{
			// AddTag
			// 处理姿态
			if (OwnedTag == UNeonGameplayGlobalGameSetting::GetLocomotionStanceStand()
				|| OwnedTag == UNeonGameplayGlobalGameSetting::GetLocomotionStanceProne()
				|| OwnedTag == UNeonGameplayGlobalGameSetting::GetLocomotionStanceDive()
				|| OwnedTag == UNeonGameplayGlobalGameSetting::GetLocomotionStanceCrouch())
			{
				// 只处理姿态
				if (CharacterStanceDelegate.IsBound())
				{
					CharacterStanceDelegate.Broadcast(this);
				}
			}
		}
		else
		{
			// RemoveTag
		}
	}
	else
	{
		// 1P
		if (NewCount > 0)
		{
			// AddTag
		}
		else
		{
			// RemoveTag
		}
	}
}

void ALyraCharacter::OnDSAnimationStateGameplayTagNewOrRemovedCallback(const FGameplayTag InTag, int32 NewCount)
{

}

void ALyraCharacter::OnAbilityActivatedCallback(UGameplayAbility* Ability)
{
	ULyraGameplayAbility* LyraGameplayAbility = Cast<ULyraGameplayAbility>(Ability);
	if (nullptr == LyraGameplayAbility)
	{
		return;
	}

	// 注: 这里要标注每一种技能影响3C什么行为
	// 1.影响步态, 进入技能时, 期望结果是Walk/Run/Sprint
	// 2.影响旋转, 进入技能时, 期望结果是轴向/靶向
	// 3.影响姿态, 进入技能时, 期望结果是站/蹲/匍匐
	// 4.影响冲刺, 进入技能时, 如果是冲刺模式, 是否接冲刺

	
	const FGameplayTagContainer& AbilityTags = LyraGameplayAbility->GetAbilityTags();
	const FGameplayTagContainer& ActivationOwnedTags = LyraGameplayAbility->GetActivationOwnedTags();

	/////////////////////////////////AbilityTags(AssetTags)分割线/////////////////////////////////////////
	{
		// 注意: 这里使用的是AbilityTags(AssetTags)
		// 1004 CommandCenter / 1002 Mark / 1003 ChargeAttack
		// 1.影响步态, 进入技能时, 期望结果是Walk
		// 2.影响旋转, 进入技能时, 期望结果是靶向
		// 4.影响冲刺, 不冲刺
		
		/*
		if (AbilityTags.HasTag(UNeonGameplayGlobalGameSetting::GetAbilityCoreCommandCenter()) ||
			AbilityTags.HasTag(UNeonGameplayGlobalGameSetting::GetAbilityReplaceableMark()) ||
			AbilityTags.HasTag(UNeonGameplayGlobalGameSetting::GetAbilityReplaceableChargeAttack()) ||
			AbilityTags.HasTag(FGameplayTag::RequestGameplayTag(FName("Ability.Replaceable.Connect")))  ||// 1002 Q3 
			// 战略大招, 都要进靶向
			AbilityTags.HasTag(FGameplayTag::RequestGameplayTag(FName("Skill.Ultimate.Nuke"))) ||
			AbilityTags.HasTag(FGameplayTag::RequestGameplayTag(FName("Skill.Ultimate.ElecTower"))) ||
			AbilityTags.HasTag(FGameplayTag::RequestGameplayTag(FName("Skill.Ultimate.TrainLaser"))) ||
			AbilityTags.HasTag(FGameplayTag::RequestGameplayTag(FName("Skill.Ultimate.HellFire"))) ||
			AbilityTags.HasTag(FGameplayTag::RequestGameplayTag(FName("Skill.Ultimate.AutoHoming"))) ||
			AbilityTags.HasTag(FGameplayTag::RequestGameplayTag(FName("Ability.Tactical.HomingMissle"))) || 
			AbilityTags.HasTag(FGameplayTag::RequestGameplayTag(FName("Status.SkillEquip.TrainLaser")))
			)
		{
			if (GetWorld()->GetNetMode() != NM_DedicatedServer)
			{
				// 临时使用SkillADS状态
				GetNeonCharacterState().AddState(ENeonCharacterState::SkillADS);

				SetRotationMode4GameplayTag(UNeonGameplayGlobalGameSetting::GetLocomotionRotationModeTargeted());
				SetGait4GameplayTag(UNeonGameplayGlobalGameSetting::GetLocomotionGaitModeWalk(), false);
			}
			
		}

		// 1005Q2激活时期望结果是RunMode
		if (AbilityTags.HasTag(UNeonGameplayGlobalGameSetting::GetAbilityReplaceable1005Q2()))
		{
			if (GetWorld()->GetNetMode() != NM_DedicatedServer)
			{
				SetRotationMode4GameplayTag(UNeonGameplayGlobalGameSetting::GetLocomotionRotationModePivotal());
				SetGait4GameplayTag(UNeonGameplayGlobalGameSetting::GetLocomotionGaitModeRun(), false);
			}
		}

		// 1005被动一激活时期望结果是轴向/RunMode
		if (AbilityTags.HasTag(UNeonGameplayGlobalGameSetting::GetAbility1005SlowDescent()))
		{
			// SetRotationMode4GameplayTag(UNeonGameplayGlobalGameSetting::GetLocomotionRotationModeTargeted());
			// SetGait4GameplayTag(UNeonGameplayGlobalGameSetting::GetLocomotionGaitModeWalk(), false);
		}
		*/

		if (nullptr != GetWorld() && GetWorld()->GetNetMode() != NM_DedicatedServer)
		{
			// 疲劳值为0时, 断开冲刺, 并且断开冲刺的持久按键, 必须重新按一下, 才可以激活冲刺
			if (AbilityTags.HasTag(UNeonGameplayGlobalGameSetting::GetAbilityTypeActionFatigue()))
			{
				// 因为疲劳值技能激活时, GAS系统的中断机制已经把冲刺技能中断了, 所以这里不需要调用结束冲刺技能
				this->bInputPressSprint = false;
			}
		}

		
			const FHeroMutualExclusionLocostateTableRow* EnterHeroAbilityTag2Locostate = HeroAbilityTag2LocostateMap.Find(AbilityTags.First());
			if (nullptr != EnterHeroAbilityTag2Locostate)
			{
				if (EnterHeroAbilityTag2Locostate->bOnlyClient)
				{
					if (GetNetMode() == NM_Client || GetNetMode() == NM_Standalone)
					{
						// Client
						OnClientAbilityActivated(LyraGameplayAbility, *EnterHeroAbilityTag2Locostate);
					}
				}
				else
				{
					if (GetNetMode() == NM_DedicatedServer)
					{
						// DS
						OnDSAbilityActivated(LyraGameplayAbility, *EnterHeroAbilityTag2Locostate);
					}
					else
					{
						// Client
						OnClientAbilityActivated(LyraGameplayAbility, *EnterHeroAbilityTag2Locostate);
					}
				}
			}
		
	}
	
	/////////////////////////////////ActivationOwnedTags(EventTag)分割线/////////////////////////////////////////
	{
		// 注意：这里使用的是ActivationOwnedTags(EventTag)
		if (ActivationOwnedTags.HasTag(UNeonGameplayGlobalGameSetting::GetEventTagMovementGunPreFire()))
		{
			ChangePreFireState(true);
		}
		else if (ActivationOwnedTags.HasTag(UNeonGameplayGlobalGameSetting::GetEventTagMovementReload()))
		{
			NeonCharacterState.SetState(ENeonCharacterState::GunReload, true);
		}
	}	
}


void ALyraCharacter::OnClientAbilityActivated(ULyraGameplayAbility* Ability, const FHeroMutualExclusionLocostateTableRow& EnterHeroAbilityTag2Locostate)
{
	if (EnterHeroAbilityTag2Locostate.EffectLocostate.bEnterEffectLocostate)
	{

		FGameplayTagContainer LococtateTag;
		LococtateTag.AddTag(FGameplayTag::RequestGameplayTag(TEXT("Locomotion.Gait")));
		if (EnterHeroAbilityTag2Locostate.EffectLocostate.EnterGait4GameplayTag.MatchesAny(LococtateTag))
		{
			SetGait4GameplayTag(EnterHeroAbilityTag2Locostate.EffectLocostate.EnterGait4GameplayTag);
		}

		LococtateTag.Reset();
		LococtateTag.AddTag(FGameplayTag::RequestGameplayTag(TEXT("Locomotion.RotationMode")));
		if (EnterHeroAbilityTag2Locostate.EffectLocostate.EnterRotationMode4GameplayTag == UNeonGameplayGlobalGameSetting::GetLocomotionRotationModeTargeted())
		{
			// GetNeonCharacterState().AddState(ENeonCharacterState::SkillADS);
			SetGait4GameplayTag(UNeonGameplayGlobalGameSetting::GetLocomotionGaitModeWalk());
			SetRotationMode4GameplayTag(EnterHeroAbilityTag2Locostate.EffectLocostate.EnterRotationMode4GameplayTag);
		}
		else if (EnterHeroAbilityTag2Locostate.EffectLocostate.EnterRotationMode4GameplayTag == UNeonGameplayGlobalGameSetting::GetLocomotionRotationModePivotal())
		{
			SetRotationMode4GameplayTag(EnterHeroAbilityTag2Locostate.EffectLocostate.EnterRotationMode4GameplayTag);
		}

		LococtateTag.Reset();
		LococtateTag.AddTag(FGameplayTag::RequestGameplayTag(TEXT("Locomotion.Stance")));
		if (EnterHeroAbilityTag2Locostate.EffectLocostate.EnterStance4GameplayTag.MatchesAny(LococtateTag))
		{
			SetStance4GameplayTag(EnterHeroAbilityTag2Locostate.EffectLocostate.EnterStance4GameplayTag);
		}
	}
}

void ALyraCharacter::OnDSAbilityActivated(ULyraGameplayAbility* Ability, const FHeroMutualExclusionLocostateTableRow& HeroAbilityTag2Locostate)
{

}


void ALyraCharacter::OnAbilityEnded(const FAbilityEndedData& AbilityEndedData)
{
	ULyraGameplayAbility* LyraGameplayAbility = Cast<ULyraGameplayAbility>(AbilityEndedData.AbilityThatEnded);
	if (nullptr == LyraGameplayAbility)
	{
		return;
	}

	ULyraAbilitySystemComponent* LyraAbilitySystemComponent = GetLyraAbilitySystemComponent();
	if (nullptr == LyraAbilitySystemComponent)
	{
		return;
	}

	// 注:
	// 角色激活技能：
	// 角色激活技能时设置步态, 旋转, 姿态一定可以设置成功, 可以收敛, 也可以不收敛;
	// 因为角色能否成功激活技能, 用技能的互斥关系就可以配置;
	// 如果需要收敛, 可以在ALyraCharacter::OnAbilityActivatedCallback中实现即可


	// 角色释放技能：
	// 因为角色释放技能时, 可能同时存在多个状态, 不能简单的设置角色3C的状态, 
	// 由于具有通用性质, 特收敛到这里处理, 这样就省去了其他开发同学去关注一些状态不能设置轴向靶向的问题
	// 
	// 这里通常只处理角色释放技能结束时, 角色3C的后续状态; 
	// 是否影响步态, 旋转, 姿态; 因为可能还有其他状态存在, 不能去修改3C的状态;
	// 是否继续冲刺, 冲刺由GA的互斥关系进一步校验是否激活, 这里只是尝试触发;
	

	// 注: 这里要标注每一种技能影响3C什么行为
	// 1.影响步态, 退出技能时, 期望结果是Walk/Run/Sprint
	// 2.影响旋转, 退出技能时, 期望结果是轴向/靶向
	// 3.影响姿态, 退出技能时, 期望结果是站/蹲/匍匐
	// 4.影响冲刺, 退出技能时, 如果是冲刺模式, 是否接冲刺
	FGameplayTagContainer AllOwnedGameplayTags;
	LyraAbilitySystemComponent->GetOwnedGameplayTags(AllOwnedGameplayTags);
	const FGameplayTagContainer& AbilityTags = LyraGameplayAbility->GetAbilityTags();
	const FGameplayTagContainer& ActivationOwnedTags = LyraGameplayAbility->GetActivationOwnedTags();


	/////////////////////////////////AbilityTags(AssetTags)分割线/////////////////////////////////////////
	{	
		// 注意: 这里使用的是AbilityTags(AssetTags)
		/*
		if (AbilityTags.HasTag(UNeonGameplayGlobalGameSetting::GetAbilityTypeActionMultiTargetProjectiles())
			|| AbilityTags.HasTag(UNeonGameplayGlobalGameSetting::GetAbilityReplaceableChargeAttack())
			|| AbilityTags.HasTag(UNeonGameplayGlobalGameSetting::GetAbilityCoreCommandCenter())
			|| AbilityTags.HasTag(UNeonGameplayGlobalGameSetting::GetAbilityReplaceableMark())
			|| AbilityTags.HasTag(UNeonGameplayGlobalGameSetting::GetAbilityReplaceable1005Q2())
			|| AbilityTags.HasTag(FGameplayTag::RequestGameplayTag(FName("Ability.Replaceable.Connect"))) //
			// 战略大招, 都要进靶向
			|| AbilityTags.HasTag(FGameplayTag::RequestGameplayTag(FName("Skill.Ultimate.Nuke")))
			|| AbilityTags.HasTag(FGameplayTag::RequestGameplayTag(FName("Skill.Ultimate.ElecTower")))
			|| AbilityTags.HasTag(FGameplayTag::RequestGameplayTag(FName("Skill.Ultimate.TrainLaser")))
			|| AbilityTags.HasTag(FGameplayTag::RequestGameplayTag(FName("Skill.Ultimate.HellFire")))
			|| AbilityTags.HasTag(FGameplayTag::RequestGameplayTag(FName("Skill.Ultimate.AutoHoming")))
			|| AbilityTags.HasTag(FGameplayTag::RequestGameplayTag(FName("Status.SkillEquip.TrainLaser")))
			// 被取消的话才会退出靶向
			|| (AbilityTags.HasTag(FGameplayTag::RequestGameplayTag(FName("Ability.Tactical.HomingMissle"))) && AbilityEndedData.bWasCancelled)
			

			// 背景：当前跳包在空中进入被动1，同时按住右键进入ADS，当落地结束被动1角色需要进入靶向状态，但目前统一返回轴向
			// 导致：#74544 【3C】女跳包，空中瞄准射击，落地后wasd的操作，都是往前
			// 临时内容---------------------------start-------------------------------
			|| AbilityTags.HasTag(UNeonGameplayGlobalGameSetting::GetAbility1005SlowDescent()) 
			)
		{
			if (GetWorld()->GetNetMode() != NM_DedicatedServer)
			{
				GetNeonCharacterState().RemoveState(ENeonCharacterState::SkillADS);
				// 退出GetAbilityTypeActionMultiTargetProjectiles或者GetAbilityReplaceableChargeAttack技能时;
				// 退出 AbilityCoreCommandCenter时
				// 1.影响旋转, 期望结果是轴向
				// 2.影响冲刺, 期望接冲刺

				// 因当前可能还处于HoldGun, 飞扑, 匍匐等, 保持原来的状态; 
				if (!(GetNeonCharacterState().bHoldGun || GetNeonCharacterState().bDive || GetNeonCharacterState().bProne))
				{
					SetRotationMode4GameplayTag(UNeonGameplayGlobalGameSetting::GetLocomotionRotationModePivotal());
					if (!TryActivateSprint())
					{
						SetGait4GameplayTag(UNeonGameplayGlobalGameSetting::GetLocomotionGaitModeRun());
					}
				}
			}
			return;
		}
		

		if (GetWorld()->GetNetMode() != NM_DedicatedServer)
		{
			// 仅在主控端
			if (AbilityTags.HasTag(UNeonGameplayGlobalGameSetting::GetAbilityNeonHeroLevelTrap()))
			{
				// 当结束关卡障碍时, 期望接冲刺
				TryActivateSprint();
			}
		}
		*/

		const FHeroMutualExclusionLocostateTableRow* HeroLeaveAbilityTag2Locostate = HeroAbilityTag2LocostateMap.Find(AbilityTags.First());
		if (nullptr != HeroLeaveAbilityTag2Locostate)
		{
			if (HeroLeaveAbilityTag2Locostate->bOnlyClient)
			{
				if (GetNetMode() == NM_Client || GetNetMode() == NM_Standalone)
				{
					// Client
					OnClientAbilityEnded(AbilityEndedData, *HeroLeaveAbilityTag2Locostate);
				}
			}
			else
			{
				if (GetNetMode() == NM_DedicatedServer)
				{
					// DS
					OnDSAbilityEnded(AbilityEndedData, *HeroLeaveAbilityTag2Locostate);
				}
				else
				{
					// Client
					OnClientAbilityEnded(AbilityEndedData, *HeroLeaveAbilityTag2Locostate);
				}
			}
		}
	}

	/////////////////////////////////ActivationOwnedTags(EventTag)分割线/////////////////////////////////////////
	{
		// 注意：这里使用的是ActivationOwnedTags(EventTag)
		/*
		if (ActivationOwnedTags.HasTag(UNeonGameplayGlobalGameSetting::GetEventTagMovementGunHold()))
		{
			// 退出GetEventTagMovementGunHold技能时;
			// 1.影响旋转, 期望结果是轴向
			// 2.影响冲刺, 期望接冲刺

			// 如果当前导爆索激活, 则不处理
			if (GetWorld()->GetNetMode() != NM_DedicatedServer)
			{
				if (!(AllOwnedGameplayTags.HasTagExact(UNeonGameplayGlobalGameSetting::GetEventTagChargeAttack()) || GetNeonCharacterState().bHoldGun || GetNeonCharacterState().bDive || GetNeonCharacterState().bProne || GetNeonCharacterState().bSkillADS))
				{
					SetRotationMode4GameplayTag(UNeonGameplayGlobalGameSetting::GetLocomotionRotationModePivotal());
					if (!TryActivateSprint())
					{
						SetGait4GameplayTag(UNeonGameplayGlobalGameSetting::GetLocomotionGaitModeRun());
					}
				}
			}
		}
		else if (ActivationOwnedTags.HasTag(UNeonGameplayGlobalGameSetting::GetEventTagMovementObstacleCrossing()))
		{
			// 退出攀爬
			// 影响冲刺, 期望接冲刺
			if (!TryActivateSprint())
			{
				
			}
		}
		else */
		if (ActivationOwnedTags.HasTag(UNeonGameplayGlobalGameSetting::GetEventTagMovementGunPreFire()))
		{
			// 退出预开火
			// 改变开火状态
			ChangePreFireState(false);
		}
		else if (ActivationOwnedTags.HasTag(UNeonGameplayGlobalGameSetting::GetEventTagMovementReload()))
		{
			NeonCharacterState.SetState(ENeonCharacterState::GunReload, false);
		}
	}
}

void ALyraCharacter::OnClientAbilityEnded(const FAbilityEndedData& AbilityEndedData, const FHeroMutualExclusionLocostateTableRow& LeaveHeroAbilityTag2Locostate)
{
	ULyraGameplayAbility* LyraGameplayAbility = Cast<ULyraGameplayAbility>(AbilityEndedData.AbilityThatEnded);
	if (nullptr == LyraGameplayAbility)
	{
		return;
	}

	ULyraAbilitySystemComponent* LyraAbilitySystemComponent = GetLyraAbilitySystemComponent();
	if (nullptr == LyraAbilitySystemComponent)
	{
		return;
	}

	bool bLocomotionRotationModeTargeted = false;
	bool bLocomotionStanceStand = true;
	const TArray<FGameplayAbilitySpec>& GameplayAbilitySpecs = LyraAbilitySystemComponent->GetActivatableAbilities();

	for (const FGameplayAbilitySpec& Spec : GameplayAbilitySpecs)
	{
		if (Spec.IsActive() && nullptr != Spec.Ability)
		{
			const FHeroMutualExclusionLocostateTableRow* HeroEnterAbilityTag2Locostate = HeroAbilityTag2LocostateMap.Find(Spec.Ability->GetAssetTags().First());
			if (nullptr == HeroEnterAbilityTag2Locostate)
			{
				continue;
			}

			if (!HeroEnterAbilityTag2Locostate->EffectLocostate.bEnterEffectLocostate)
			{
				continue;
			}

			if (HeroEnterAbilityTag2Locostate->EffectLocostate.bCheckCurrentRotationMode &&
				GetCurrentRotationModeGameplayTag() == UNeonGameplayGlobalGameSetting::GetLocomotionRotationModeTargeted())
			{
				// 判断当前是否还存在激活的技能拥有靶向状态; 有的话, 不能退出靶向
				// 比如匍匐：动态进入靶向, 并且进入了靶向不在退出;
				bLocomotionRotationModeTargeted = true;
			}

			if (HeroEnterAbilityTag2Locostate->EffectLocostate.EnterRotationMode4GameplayTag.IsValid() &&
				HeroEnterAbilityTag2Locostate->EffectLocostate.EnterRotationMode4GameplayTag == UNeonGameplayGlobalGameSetting::GetLocomotionRotationModeTargeted())
			{
				// 判断当前是否还存在激活的技能拥有靶向状态; 有的话, 不能退出靶向
				bLocomotionRotationModeTargeted = true;
			}

			if (HeroEnterAbilityTag2Locostate->EffectLocostate.EnterStance4GameplayTag.IsValid() &&
				HeroEnterAbilityTag2Locostate->EffectLocostate.EnterStance4GameplayTag != UNeonGameplayGlobalGameSetting::GetLocomotionStanceStand())
			{
				// 判断当前是否还存在激活的技能不在Stand姿态; 然后在进一步决定是否能切换其他姿态
				bLocomotionStanceStand = false;
			}
		}
	}


	if (bLocomotionStanceStand)
	{
		// 当前是Stand
		if (bLocomotionRotationModeTargeted)
		{
			// 当前是靶向
			SetRotationMode4GameplayTag(UNeonGameplayGlobalGameSetting::GetLocomotionRotationModeTargeted());
			SetGait4GameplayTag(UNeonGameplayGlobalGameSetting::GetLocomotionGaitModeWalk());
		}
		else
		{
			// TODO: 一些特殊条件是不能进入的
			// 当前不是靶向, 离开时又需要收到影响
			if (LeaveHeroAbilityTag2Locostate.EffectLocostate.bLeaveEffectLocostate)
			{
				SetRotationMode4GameplayTag(UNeonGameplayGlobalGameSetting::GetLocomotionRotationModePivotal());
				SetGait4GameplayTag(UNeonGameplayGlobalGameSetting::GetLocomotionGaitModeRun());
			}
			// 离开时尝试进入冲刺
			if (LeaveHeroAbilityTag2Locostate.EffectLocostate.bLeaveEffectTrySprint && !TryActivateSprint())
			{

			}
		}
	}
	else
	{
		// 当前不是StanceStand, 尝试设置到离开需要进入的Stance状态
		if (LeaveHeroAbilityTag2Locostate.EffectLocostate.bLeaveEffectLocostate 
			&& LeaveHeroAbilityTag2Locostate.EffectLocostate.LeaveStance4GameplayTag.IsValid())
		{
			SetStance4GameplayTag(LeaveHeroAbilityTag2Locostate.EffectLocostate.LeaveStance4GameplayTag);
		}

		if (bLocomotionRotationModeTargeted)
		{
			// 当前是靶向
			SetRotationMode4GameplayTag(UNeonGameplayGlobalGameSetting::GetLocomotionRotationModeTargeted());
			SetGait4GameplayTag(UNeonGameplayGlobalGameSetting::GetLocomotionGaitModeWalk());
		}
		else
		{
			// 当前不是靶向
			if (LeaveHeroAbilityTag2Locostate.EffectLocostate.bLeaveEffectLocostate)
			{
				SetRotationMode4GameplayTag(UNeonGameplayGlobalGameSetting::GetLocomotionRotationModePivotal());
				SetGait4GameplayTag(UNeonGameplayGlobalGameSetting::GetLocomotionGaitModeRun());
			}
			
			// 姿态如果不是Stand, 不能进入冲刺
			// if (LeaveHeroAbilityTag2Locostate.bLeaveTrySprint && !TryActivateSprint())
			{

			}
		}
	}

	const FGameplayTagContainer& ActivationOwnedTags = LyraGameplayAbility->GetActivationOwnedTags();
	const FGameplayTagContainer& AbilityTags = LyraGameplayAbility->GetAbilityTags();
	/////////////////////////////////StatusTag分割线/////////////////////////////////////////
	{
		// 先改为信任客户端, 未来反作弊要信任服务器的方式
		// StatusTag的影响
		if (ActivationOwnedTags.HasTag(UNeonGameplayGlobalGameSetting::GetStatusTagInLevelTrap()))
		{
			// 如果玩家此时在关卡障碍中
			// 如果是隐身技能, 退出时, 需要激活关卡障碍技能
			if (AbilityTags.HasTag(UNeonGameplayGlobalGameSetting::GetAbilityPassiveCamouflage()))
			{
				// 客户端操控3C, 尝试激活
				FGameplayEventData LevelTrapEventData;
				FGameplayAbilityTargetDataHandle LevelTrapTargetData;;
				FNeonGameplayAbilityTargetData_LevelTrap* LevelTrapDataPtr = new FNeonGameplayAbilityTargetData_LevelTrap;
				LevelTrapDataPtr->LevelTrapInfo = LastLevelTrapInfo;
				LevelTrapTargetData.Add(LevelTrapDataPtr);
				LevelTrapEventData.TargetData = LevelTrapTargetData;
				if (LyraAbilitySystemComponent->HandleGameplayEvent(UNeonGameplayGlobalGameSetting::GetTriggerTagLevelTrap(), &LevelTrapEventData) > 0)
				{
					NEON_UE_LOG(this, LogNeonBase, Log, TEXT("StatusTagInLevelTrap, TriggerTagLevelTrap, LevelTrapInfo:%s"), *LevelTrapDataPtr->LevelTrapInfo.ToString());
				}
			}
		}
	}
}

void ALyraCharacter::OnDSAbilityEnded(const FAbilityEndedData& AbilityEndedData, const FHeroMutualExclusionLocostateTableRow& HeroAbilityTag2Locostate)
{

}

void ALyraCharacter::Landed(const FHitResult& Hit)
{
	Super::Landed(Hit);
	if (GetWorld() && IsLocallyControlled())
	{
		LastLandedTime = GetWorld()->GetTimeSeconds();
		NEON_UE_LOG(this, LogNeonBase, Log, TEXT("Jump Check - Character Landed at: %.2f"), LastLandedTime);
	}

	ULyraAbilitySystemComponent* LyraAbilitySystemComponent = GetLyraAbilitySystemComponent();
	if (nullptr == LyraAbilitySystemComponent)
	{
		return;
	}
	
	if (LyraAbilitySystemComponent->HasMatchingGameplayTag(UNeonGameplayGlobalGameSetting::GetStatusTagMovementInAir()))
	{
		LyraAbilitySystemComponent->RemoveLooseGameplayTag(UNeonGameplayGlobalGameSetting::GetStatusTagMovementInAir());
	}
	NeonCharacterState.SetState(ENeonCharacterState::InAir, false);

	/*
	if (GetWorld()->GetNetMode() != NM_DedicatedServer)
	{
		
		FGameplayAbilitySpec* GameplayAbilitySpec = LyraAbilitySystemComponent->GetAbilitySpecByInputTag(UNeonGameplayGlobalGameSetting::GetInputTagSprint());
		if (nullptr != GameplayAbilitySpec && (GameplayAbilitySpec->InputHold || (!this->bHoldSprint && this->bInputPressSprint)))
		{
			FGameplayEventData EventData;
			LyraAbilitySystemComponent->HandleGameplayEvent(UNeonGameplayGlobalGameSetting::GetTriggerTagSprint(), &EventData);
		}
	}
	*/
}

void ALyraCharacter::OnWeaponStartFire(UNeonShootWeaponInstance* WeaponInstance)
{
	ChangeGunFireState(true);
}

void ALyraCharacter::OnWeaponStopFire(UNeonShootWeaponInstance* WeaponInstance)
{
	ChangeGunFireState(false);
}

void ALyraCharacter::OnEnterLevelTrap(AActor* Actor, const FLevelTrapInfo& LevelTrapInfo)
{
	if (!IsValid(Actor))
	{
		return;
	}

	ULyraCharacterMovementComponent* LyraCharacterMovementComponent = Cast<ULyraCharacterMovementComponent>(GetCharacterMovement());
	if (nullptr == LyraCharacterMovementComponent)
	{
		return;
	}

	ULyraAbilitySystemComponent* LyraAbilitySystemComponent = GetLyraAbilitySystemComponent();
	if (nullptr == LyraAbilitySystemComponent)
	{
		return;
	}

	LastLevelTrapInfo = LevelTrapInfo;

	bool bLevelTrapActive = false;

	// if (GetWorld()->GetNetMode() == NM_DedicatedServer
	//	|| GetWorld()->GetNetMode() == NM_Standalone)
	{
		// 这个技能放在服务器校验, 用服务器来同步
		// 进入场景, 添加在场景里的标志
		LyraAbilitySystemComponent->AddLooseGameplayTag(UNeonGameplayGlobalGameSetting::GetStatusTagInLevelTrap(), 1, EGameplayTagReplicationState::TagAndCountToAll);

		// 中断冲刺
		if (LevelTrapInfo.isBreakSprint)
		{
			// this->TryEndSprint();
		}

		// 客户端操控3C, 尝试激活
		FGameplayEventData LevelTrapEventData;
		FGameplayAbilityTargetDataHandle LevelTrapTargetData;;
		FNeonGameplayAbilityTargetData_LevelTrap* LevelTrapDataPtr = new FNeonGameplayAbilityTargetData_LevelTrap;
		LevelTrapDataPtr->LevelTrapInfo = LevelTrapInfo;

		LevelTrapTargetData.Add(LevelTrapDataPtr);
		LevelTrapEventData.TargetData = LevelTrapTargetData;
		if (LyraAbilitySystemComponent->HandleGameplayEvent(LevelTrapInfo.TriggerTag_LevelTrap, &LevelTrapEventData) > 0)
		{
			bLevelTrapActive = true;
		}
	}
	// else
	{
		// 中断冲刺
		if (LevelTrapInfo.isBreakSprint)
		{
			// this->TryEndSprint();
		}
	}

	NEON_UE_LOG(this, LogNeonBase, Log, TEXT("OnSceneInteractionBegin, NetMode:%s  SrcActor:%s, LevelTrapInfo:%s"),
		(GetWorld()->GetNetMode() == NM_DedicatedServer ? TEXT("Server") : TEXT("Client")), *Actor->GetName(), *LevelTrapInfo.ToString());
}

void ALyraCharacter::OnLeaveLevelTrap(AActor* Actor, const FLevelTrapInfo& LevelTrapInfo)
{
	if (!IsValid(Actor))
	{
		return;
	}

	ULyraCharacterMovementComponent* LyraCharacterMovementComponent = Cast<ULyraCharacterMovementComponent>(GetCharacterMovement());
	if (nullptr == LyraCharacterMovementComponent)
	{
		return;
	}

	ULyraAbilitySystemComponent* LyraAbilitySystemComponent = GetLyraAbilitySystemComponent();
	if (nullptr == LyraAbilitySystemComponent)
	{
		return;
	}

	// if (GetWorld()->GetNetMode() == NM_DedicatedServer
	//	|| GetWorld()->GetNetMode() == NM_Standalone)
	{
		// 离开场景, 删除在场景里的标志
		LyraAbilitySystemComponent->SetLooseGameplayTagCount(LevelTrapInfo.TriggerTag_LevelTrap, 0);

		// 如果激活了LevelTrap技能, 需要结束技能
		FGameplayTagContainer GameplayTagContainer;
		GameplayTagContainer.AddTag(UNeonGameplayGlobalGameSetting::GetAbilityNeonHeroLevelTrap());
		TArray<UGameplayAbility*> ActiveAbilities = LyraAbilitySystemComponent->GetActiveAbilitiesByTags(GameplayTagContainer);

		for (UGameplayAbility* GameplayAbility : ActiveAbilities)
		{
			ULyraGameplayAbility* LyraGameplayAbility = Cast<ULyraGameplayAbility>(GameplayAbility);
			if (IsValid(LyraGameplayAbility) && LyraGameplayAbility->IsActive())
			{
				LyraGameplayAbility->K2_EndAbility();
			}
		}
		// 离开场景, 恢复角色的移动速度
		// LyraCharacterMovementComponent->SetSpeedScale(1.f);
	}

	NEON_UE_LOG(this, LogNeonBase, Log, TEXT("OnSceneInteractionEnd, SrcActor:%s, LevelTrapInfo:%s"), *Actor->GetName(), *LevelTrapInfo.ToString());
}

void ALyraCharacter::TryEndSprint()
{
	ULyraAbilitySystemComponent* LyraAbilitySystemComponent = GetLyraAbilitySystemComponent();
	if (nullptr != LyraAbilitySystemComponent)
	{
		int i = 0;
		for (const FGameplayAbilitySpec& AbilitySpec : LyraAbilitySystemComponent->GetActivatableAbilities())
		{
			if (AbilitySpec.Ability && (AbilitySpec.GetDynamicSpecSourceTags().HasTagExact(UNeonGameplayGlobalGameSetting::GetInputTagSprint())))
			{
				if (ULyraGameplayAbility* LyraGameplayAbility = Cast<ULyraGameplayAbility>(AbilitySpec.GetPrimaryInstance()))
				{
					if (AbilitySpec.IsActive())
					{
						LyraGameplayAbility->K2_EndAbility();
						++i;
					}
				}
			}
		}
	}
}

bool ALyraCharacter::TryActivateSprint()
{
	ULyraCharacterMovementComponent* LyraCharacterMovementComponent = Cast<ULyraCharacterMovementComponent>(GetCharacterMovement());
	if (nullptr == LyraCharacterMovementComponent)
	{
		return false;
	}

	ULyraAbilitySystemComponent* LyraAbilitySystemComponent = GetLyraAbilitySystemComponent();
	if (nullptr == LyraAbilitySystemComponent)
	{
		return false;
	}

	if (nullptr != GetController() && GetController()->IsLocalController())
	{
		if (LyraAbilitySystemComponent->HasMatchingGameplayTag(FGameplayTag::RequestGameplayTag("AnimTag.Block.Sprint")))
		{
			return false;
		}
	}

	if (!NeonCharacterState.bSprint && LyraCharacterMovementComponent->IsMovingOnGround())
	{
		FGameplayAbilitySpec* GameplayAbilitySpec = LyraAbilitySystemComponent->GetAbilitySpecByInputTag(UNeonGameplayGlobalGameSetting::GetInputTagSprint());
		if (nullptr != GameplayAbilitySpec && (GameplayAbilitySpec->InputHold || (!this->bHoldSprint && this->bInputPressSprint)))
		{
			FGameplayEventData EventData;
			if (LyraAbilitySystemComponent->HandleGameplayEvent(UNeonGameplayGlobalGameSetting::GetTriggerTagSprint(), &EventData))
			{
				return true;
			}
		}
	}
	return false;
}

void ALyraCharacter::StartSprintLockAfterADSExit(float DurationSeconds)
{
	ULyraAbilitySystemComponent* LyraAbilitySystemComponent = GetLyraAbilitySystemComponent();
	if (LyraAbilitySystemComponent)
	{
		LyraAbilitySystemComponent->SetLooseGameplayTagCount(FGameplayTag::RequestGameplayTag("AnimTag.Block.Sprint"),1);
	}
	bHoldSprint = true;
	TryEndSprint();
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(SprintLockAfterADSExitTimerHandle);
		World->GetTimerManager().SetTimer(SprintLockAfterADSExitTimerHandle, this, &ThisClass::OnSprintLockAfterADSExitTimer, DurationSeconds, false);
	}
}

void ALyraCharacter::OnSprintLockAfterADSExitTimer()
{
    ULyraAbilitySystemComponent* LyraAbilitySystemComponent = GetLyraAbilitySystemComponent();
    if (LyraAbilitySystemComponent)
    {
        LyraAbilitySystemComponent->SetLooseGameplayTagCount(FGameplayTag::RequestGameplayTag("AnimTag.Block.Sprint"), 0);
    }
    bHoldSprint = false;
    TryActivateSprint();
}

void ALyraCharacter::TickAnimationState()
{
#if WITH_EDITOR
	if (!NeonCharacter::bUpdateAnimationState)
	{
		return;
	}
#endif

	ULyraAbilitySystemComponent* LyraAbilitySystemComponent = GetLyraAbilitySystemComponent();
	if (nullptr == LyraAbilitySystemComponent)
	{
		return;
	}

	ULyraCharacterMovementComponent* LyraCharacterMovementComponent = Cast<ULyraCharacterMovementComponent>(GetCharacterMovement());
	if (nullptr == LyraCharacterMovementComponent)
	{
		return;
	}

	do 
	{
		if (LyraCharacterMovementComponent->IsFalling() || LyraCharacterMovementComponent->IsFlying() || LyraCharacterMovementComponent->IsJumping())
		{
			if (!LyraAbilitySystemComponent->HasMatchingGameplayTag(UNeonGameplayGlobalGameSetting::GetStatusTagMovementInAir()))
			{
				LyraAbilitySystemComponent->AddLooseGameplayTag(UNeonGameplayGlobalGameSetting::GetStatusTagMovementInAir());

				FGameplayTagContainer AbilityTags(UNeonGameplayGlobalGameSetting::GetStatusTagMovementInAir());
				LyraAbilitySystemComponent->ApplyAbilityBlockAndCancelTags(AbilityTags, nullptr, false, FGameplayTagContainer(), true, FGameplayTagContainer());
				NeonCharacterState.SetState(ENeonCharacterState::InAir, true);
			}
		}
		else
		{
			// if (GetWorld()->GetNetMode() == NM_DedicatedServer || GetWorld()->GetNetMode() == NM_Standalone)
			{
				if (LyraAbilitySystemComponent->HasMatchingGameplayTag(UNeonGameplayGlobalGameSetting::GetStatusTagMovementInAir()))
				{
					LyraAbilitySystemComponent->RemoveLooseGameplayTag(UNeonGameplayGlobalGameSetting::GetStatusTagMovementInAir());
				}
				NeonCharacterState.SetState(ENeonCharacterState::InAir, false);
			}
		}

		if (GetNetMode() == NM_Client || GetNetMode() == NM_Standalone)
		{
			if (NeonWeaponStateComponent.IsValid())
			{
				// NeonCharacterState.SetState(ENeonCharacterState::RaiseGun, NeonWeaponStateComponent->GetContinueShootCount() > 0);
			}

			// 尝试激活冲刺
			TryActivateSprint();

			// 刷新运动状态
			if (NeonCharacterState.bRolling || NeonCharacterState.bInAir || NeonCharacterState.bProne)
			{
				NeonCharacterState.SetState(ENeonCharacterState::Walk, false);
				NeonCharacterState.SetState(ENeonCharacterState::Run, false);
				NeonCharacterState.SetState(ENeonCharacterState::Sprint, false);
			}
			else
			{

				NeonCharacterState.SetState(ENeonCharacterState::Stand, LyraCharacterMovementComponent->Velocity.IsNearlyZero(VelocityIsNearlyZeroThreshold) && !LyraCharacterMovementComponent->HasPlayerInput());
				if (NeonCharacterState.bStand)
				{
					NeonCharacterState.SetState(ENeonCharacterState::Run, false);
					NeonCharacterState.SetState(ENeonCharacterState::Sprint, false);
					NeonCharacterState.bSprint2Stand = false;

					CharacterStandEvent.Broadcast(this);
				}
				else
				{
					NeonCharacterState.SetState(ENeonCharacterState::Walk, GetCurrentGaitGameplayTag() == UNeonGameplayGlobalGameSetting::GetLocomotionGaitModeWalk());
					if (NeonCharacterState.bWalk)
					{
						NeonCharacterState.SetState(ENeonCharacterState::Run, false);
					}
					if (GetCurrentGaitGameplayTag() == UNeonGameplayGlobalGameSetting::GetLocomotionGaitModeRun())
					{
						if (NeonCharacterState.bSprint2Stand || NeonCharacterState.bInputReleaseSprint)
						{
							NeonCharacterState.SetState(ENeonCharacterState::Run, false);
							NeonCharacterState.SetState(ENeonCharacterState::Sprint, NeonCharacterState.bSprint2Stand);
							NeonCharacterState.SetState(ENeonCharacterState::Sprint, NeonCharacterState.bInputReleaseSprint);
						}
						else
						{
							NeonCharacterState.SetState(ENeonCharacterState::Run, true);
							NeonCharacterState.SetState(ENeonCharacterState::Sprint, false);
						}
					}
					else if (GetCurrentGaitGameplayTag() == UNeonGameplayGlobalGameSetting::GetLocomotionGaitModeSprint())
					{
						NeonCharacterState.SetState(ENeonCharacterState::Run, false);
						NeonCharacterState.SetState(ENeonCharacterState::Sprint, true);
					}
				}
			}
		}
	} while (0);
	

	if (GetNetMode() == NM_Client && IsLocallyControlled())
	{
		RPCNeonCharacterState(NeonCharacterState);
	}

	/*
	if (GetLyraPlayerState())
	{
		NEON_UE_LOG(this, LogNeonBase, Log, TEXT("PlayerUID:%lld, ALyraCharacter::TickAnimationState Role:%d, RemoteRole:%d, ActorLocation:%s, CapsuleHalfHeight:%f, CapsuleRadius:%f, MeshRelativeLocation:%s"),
			GetLyraPlayerState()->GetPlayerUID(), GetLocalRole(), GetRemoteRole(), *GetActorLocation().ToString(), GetCapsuleComponent()->GetScaledCapsuleHalfHeight(), GetCapsuleComponent()->GetScaledCapsuleRadius(), *GetMesh()->GetRelativeLocation().ToString());
	}
	*/
}

void ALyraCharacter::RPCNeonCharacterState_Implementation(FNeonCharacterState InNeonCharacterState)
{
	NeonCharacterState = InNeonCharacterState;
}


void ALyraCharacter::OnRep_NeonCharacterState(const FNeonCharacterState& OldState)
{
	if (OldState.bRolling != NeonCharacterState.bRolling)
	{
		if (NeonCharacterState.bRolling)
		{
			float CapsuleHalfHeight = GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
			GetCapsuleComponent()->SetCapsuleSize(RollCharacterCapsuleRadius, RollCharacterCapsuleHalfHeight);
			FVector SkeletalMeshRelativeLocation = GetMesh()->GetRelativeLocation();
			// float RollCharacterMeshOffset = InitCharacterCapsuleHalfHeight / 4;
			SkeletalMeshRelativeLocation.Z = RollCharacterMeshOffset3P;
			GetMesh()->SetRelativeLocation(SkeletalMeshRelativeLocation);	
		}
		else
		{
			
			GetCapsuleComponent()->SetCapsuleSize(InitCharacterCapsuleRadius, InitCharacterCapsuleHalfHeight);
		}
	}
	else if (OldState.bDive != NeonCharacterState.bDive)
	{
		if (NeonCharacterState.bDive)
		{

		}
		else
		{
			if (nullptr != this->GetMesh())
			{
				SetStance4GameplayTag(UNeonGameplayGlobalGameSetting::GetLocomotionStanceStand());

				UVMM_AnimInstance* theCustomAnimInstance = Cast<UVMM_AnimInstance>(this->GetMesh()->GetAnimInstance());
				if (nullptr != theCustomAnimInstance)
				{
					theCustomAnimInstance->LerpAnimLayerWeight(1.f);
				}
			}
		}
	}
}

FString ALyraCharacter::GetPawnStateInfoString() const
{
	// 状态, 按需详细输出, 开发人员针对自己的模块按需增加
	// @赵灵枫 @叶清 @慕辰 @徐流云 @马小熊 @龚俊文 @颜可
	UNeonCharacterMovementComponentBase* CharacterMovementComponentPtr = Cast<UNeonCharacterMovementComponentBase>(GetCharacterMovement());
	if (nullptr == CharacterMovementComponentPtr)
	{
		return FString("");
	}

	ULyraAbilitySystemComponent* LyraAbilitySystemComponent = GetLyraAbilitySystemComponent();
	if (nullptr == LyraAbilitySystemComponent)
	{
		return FString("");
	}

	FString MovementModeString = UEnum::GetValueAsString(CharacterMovementComponentPtr->MovementMode);
	const FGameplayTagContainer& OwnedExplicitTags = LyraAbilitySystemComponent->GetOwnedGameplayTags();
	const FGameplayTagContainer& BlockedAbilityTags = LyraAbilitySystemComponent->GetBlockedAbilityTags();
	const TArray<FGameplayAbilitySpec>& GameplayAbilitySpecs = LyraAbilitySystemComponent->GetActivatableAbilities();
	FString ActiveAbilityStr("");
	FString ActiveAbilityTagStr("");
	FString GiveAbilityStr("");
	FString GiveAbilityTagStr("");
	int Index = 0;
	int Index2 = 0;
	for (const FGameplayAbilitySpec& Spec : GameplayAbilitySpecs)
	{
		if (Spec.IsActive() && nullptr != Spec.Ability)
		{
			ActiveAbilityStr += Spec.Ability->GetName();
			ActiveAbilityTagStr += Spec.Ability->GetAssetTags().ToStringSimple();
			++Index;
			if (Index % 5 == 0)
			{
				ActiveAbilityStr += ",\n";
				ActiveAbilityTagStr += ",\n";
			}
			else
			{
				ActiveAbilityStr += ",";
				ActiveAbilityTagStr += ",";
			}
		}

		if (nullptr != Spec.Ability)
		{
			GiveAbilityStr += Spec.Ability->GetName();
			GiveAbilityTagStr += Spec.Ability->GetAssetTags().ToStringSimple();
			++Index2;
			if (Index2 % 5 == 0)
			{
				GiveAbilityStr += ",\n";
				GiveAbilityTagStr += ",\n";
			}
			else
			{
				GiveAbilityStr += ",";
				GiveAbilityTagStr += ",";
			}
		}
	}
	
	UVMM_AnimInstance* VMMAnimInstance = GetMesh() ? Cast<UVMM_AnimInstance>(GetMesh()->GetAnimInstance()) : nullptr;

	// 收集 UVMM_GameplayAbility_Locomotion 的主要信息
	FString VMMInfoString("");
	for (const FGameplayAbilitySpec& Spec : GameplayAbilitySpecs)
	{
		TArray<UGameplayAbility*> Instances = Spec.GetAbilityInstances();
		for (UGameplayAbility* AbilityInstance : Instances)
		{
			if (AbilityInstance == nullptr)
			{
				continue;
			}

			UVMM_GameplayAbility_Locomotion* VMMAbility = Cast<UVMM_GameplayAbility_Locomotion>(AbilityInstance);
			if (VMMAbility == nullptr)
			{
				continue;
			}

			// 当前 Locomotion 状态
			const ELocomotionStatus& LocStatus = VMMAbility->GetLocomotionStatus();
			FString LocStatusStr = StaticEnum<ELocomotionStatus>()->GetNameStringByValue((int64)LocStatus);

			// 当前 montage 和 本地网络ID
			UAnimMontage* CurrentMontage = VMMAbility->GetLocomotionMontage();
			FString MontageName = CurrentMontage ? CurrentMontage->GetName() : FString(TEXT("None"));
			int32 MontageNetID = VMMAbility->GetLocomotionMontageNetworkID(LocStatus);

			FAnimMontageInstance* MontageInstance = UVMM_MontageLibrary::GetMontageInstance(VMMAnimInstance, CurrentMontage);
			const FName SlotName = CurrentMontage && CurrentMontage->SlotAnimTracks.Num() >0 ? CurrentMontage->SlotAnimTracks[0].SlotName : FName(TEXT("None"));
			const float AnimWeight = MontageInstance ? MontageInstance->GetWeight() : -1.f;
			const float RootMotionSlotWeight = VMMAnimInstance ? VMMAnimInstance->GetSlotNodeGlobalWeight(SlotName) : -1.f;
			const float RootMotionInstanceWeight = MontageInstance ? (MontageInstance->IsEnableMotionWeightBlend() ? AnimWeight * RootMotionSlotWeight :1.f) : -1.f;
			
			// 把信息追加
			VMMInfoString += FString::Printf(TEXT("[VMM] Ability:%s, Status:%s, Montage:%s, NetID:%d, OverlayWeight: %f, OverlayPose: %s, AnimWeight:%f, SlotWeight:%f, InstanceWeight:%f, FootIK: Pinning: %s, SlopeWarping: %s\n"),
				*Spec.Ability->GetName(),
				*LocStatusStr,
				*MontageName,
				MontageNetID,
				VMMAnimInstance ? VMMAnimInstance->OverlayPoseWeight : -1.f,
				VMMAnimInstance ? *GetNameSafe(VMMAnimInstance->GetOverlayPose()) : TEXT("None"),
				AnimWeight,
				RootMotionSlotWeight,
				RootMotionInstanceWeight,
				VMMAnimInstance ? VMMAnimInstance->bEnableFootPinning ? TEXT("Yes") : TEXT("No") : TEXT("N/A"),
				VMMAnimInstance ? VMMAnimInstance->bEnableFootSlopeWarping ? TEXT("Yes") : TEXT("No") : TEXT("N/A"));
		}
	}

	FString JumpInfoString = CharacterMovementComponentPtr->GetJumpInfoString();

	FString Message = FString::Printf(TEXT("GFrameCounter:%llu, Role:%s, Name:%s, ActorLocation:%s, ActorRotator:%s\n"
		"MovementMode: %s, InputRotation:%s, LastInputRotation:%s\n"
		"CharacterInputState->bHoldSprint:%d, bInputPressSprint:%d\n"
		"NeonCharacterState-->Current-->GaitMode:%s, RotationMode:%s, Stance:%s \n"
		"NeonCharacterState-->Desired-->GaitMode:%s, RotationMode:%s, Stance:%s \n"
		"NeonCharacterState-->Velocity:%s, Velocity2D:%f, VelocitySize:%f\n"
		"%s\n"
		"ASC->AbilityTags:%s\n\n"
		"ASC->OwnedExplicitTags:%s\n"
		"ASC->BlockedAbilityTags:%s\n\n"
		"ASC->ActiveAbility:%s\n\n"
		"ASC->GiveAbility:%s\n\n"
		"VMM->VMM_GameplayAbility_Locomotion:%s\n"
		"JumpInfo:%s\n"
		"Speed: RateScale: %f, StrideScale: %f, CachedSpeedScaleRatio: %f\n"
		"ASC->GiveAbilityTagStr:%s\n"
	),
		GFrameCounter, *UVMM_Library::GetRoleName(this), *GetName(), *GetActorLocation().ToString(), *GetActorRotation().ToString(),
		*MovementModeString, *CharacterMovementComponentPtr->InputRotation.ToString(), *CharacterMovementComponentPtr->LastInputRotation.ToString(),
		this->bHoldSprint, this->bInputPressSprint,
		*GetCurrentGaitGameplayTag().ToString(), *GetCurrentRotationModeGameplayTag().ToString(), *GetCurrentStanceGameplayTag().ToString(),
		*GetDesiredGaitGameplayTag().ToString(), *GetDesiredRotationModeGameplayTag().ToString(), *GetDesiredStanceGameplayTag().ToString(),
		*CharacterMovementComponentPtr->Velocity.ToString(), CharacterMovementComponentPtr->Velocity.Size2D(), CharacterMovementComponentPtr->Velocity.Size(),
		*NeonCharacterState.ToString(),
		*ActiveAbilityTagStr,
		*OwnedExplicitTags.ToStringSimple(),
		*BlockedAbilityTags.ToStringSimple(),
		*ActiveAbilityStr,
		*GiveAbilityStr,
		*VMMInfoString,
		*JumpInfoString,
		CharacterMovementComponentPtr->RateScale,
		CharacterMovementComponentPtr->StrideScale,
		CharacterMovementComponentPtr->CachedSpeedScaleRatio,
		*GiveAbilityTagStr);
	return Message;
}

void ALyraCharacter::PawnReset()
{
	if (nullptr == GetWorld())
	{
		return;
	}

	if (GetWorld()->GetNetMode() == NM_Standalone)
	{
		RealPawnReset();
		return;
	}

	if (GetWorld()->GetNetMode() == NM_Client)
	{
		RealPawnReset();
		ServerPawnReset();
	}
}

void ALyraCharacter::ServerPawnReset_Implementation()
{
	RealPawnReset();
}

void ALyraCharacter::RealPawnReset()
{
	// 在CE测试以及平时测试时, 针对3C卡状态不能继续流程, 实现一个重置状态的方法, 让体验能正常运行, 同时增加日志, 分析当时大概是什么问题影响
	// @赵灵枫 @叶清 @慕辰 @徐流云 @马小熊 @龚俊文 @颜可

	UNeonCharacterMovementComponentBase* CharacterMovementComponentPtr = Cast<UNeonCharacterMovementComponentBase>(GetCharacterMovement());
	if (nullptr == CharacterMovementComponentPtr)
	{
		return;
	}

	ULyraAbilitySystemComponent* LyraAbilitySystemComponent = GetLyraAbilitySystemComponent();
	if (nullptr == LyraAbilitySystemComponent)
	{
		return;
	}

	// 重置前的状态日志
	FString Message = GetPawnStateInfoString();
	NEON_UE_LOG(this, LogNeonBase, Log, TEXT("RealPawnReset->Start, %s"), *Message);

	// 强制解锁输入
	ALyraPlayerController* LyraPlayerController = Cast<ALyraPlayerController>(GetController());
	if (nullptr != LyraPlayerController && nullptr != LyraPlayerController->Player)
	{
		UGameViewportClient* GameViewportClient = GetWorld()->GetGameViewport();
		ULocalPlayer* LocalPlayer = Cast<ULocalPlayer>(LyraPlayerController->Player);
		if (GameViewportClient && LocalPlayer)
		{
			GameViewportClient->SetMouseLockMode(EMouseLockMode::DoNotLock);
			GameViewportClient->SetIgnoreInput(false);
			// GameViewportClient.SetHideCursorDuringCapture(bHideCursorDuringCapture);
			// GameViewportClient.SetMouseCaptureMode(EMouseCaptureMode::CaptureDuringMouseDown);
		}
	}

	// TODO:重置飞扑
	// TODO:重置跳跃
	// 如果技能有激活, 直接关闭
	const TArray<FGameplayAbilitySpec>& GameplayAbilitySpecs = LyraAbilitySystemComponent->GetActivatableAbilities();
	for (const FGameplayAbilitySpec& Spec : GameplayAbilitySpecs)
	{
		if (Spec.IsActive() && nullptr != Spec.GetPrimaryInstance())
		{
			ULyraGameplayAbility* LyraGameplayAbility = Cast<ULyraGameplayAbility>(Spec.GetPrimaryInstance());
			if (nullptr == LyraGameplayAbility)
			{
				continue;
			}

			const FGameplayTagContainer& ActivationOwnedTags = LyraGameplayAbility->GetActivationOwnedTags();
			if (ActivationOwnedTags.HasTag(UNeonGameplayGlobalGameSetting::GetEventTagMovementDive()))
			{
				// 结束飞扑
				LyraGameplayAbility->K2_EndAbility();
			}
			else if (ActivationOwnedTags.HasTag(UNeonGameplayGlobalGameSetting::GetEventTagMovementProne()))
			{
				// 结束匍匐
				LyraGameplayAbility->K2_EndAbility();
			}

			// TODO:重置其他影响3C状态的技能
			// 注意, 有一些技能是全局是初始化一次的技能, 不能直接调用K2_EndAbility, 需要单独处理
		}
	}

	// TODO:重置UVMM_GameplayAbility_Locomotion状态
	for (const FGameplayAbilitySpec& Spec : GameplayAbilitySpecs)
	{
		TArray<UGameplayAbility*> Instances = Spec.GetAbilityInstances();
		for (UGameplayAbility* AbilityInstance : Instances)
		{
			if (AbilityInstance == nullptr)
			{
				continue;
			}
	
			UVMM_GameplayAbility_Locomotion* VMMAbility = Cast<UVMM_GameplayAbility_Locomotion>(AbilityInstance);
			if (VMMAbility)
			{				
				// 将运动状态强制重置为待机，避免残留 MOVING/START/PIVOT 等状态
				VMMAbility->ForceResetLocomotionStatus(ELocomotionStatus::IDLEBREAKS);
			}
		}
	}

	//重置武器/射击状态
	for (const FGameplayAbilitySpec& Spec : GameplayAbilitySpecs)
	{
		if (Spec.IsActive() && nullptr != Spec.GetPrimaryInstance())
		{
			ULyraGameplayAbility* LyraGameplayAbility = Cast<ULyraGameplayAbility>(Spec.GetPrimaryInstance());
			if (nullptr == LyraGameplayAbility)
			{
				continue;
			}

			const FGameplayTagContainer& AbilityTags = LyraGameplayAbility->GetAbilityTags();
			if (AbilityTags.HasTag(UNeonGameplayGlobalGameSetting::GetEventTagMovementGunPreFire()))
			{
				// 结束预开火
				LyraGameplayAbility->K2_EndAbility();
				NEON_UE_LOG(this, LogNeonBase, Log, TEXT("RealPawnReset EndPreFire"));
			}
			else if (AbilityTags.HasTag(UNeonGameplayGlobalGameSetting::GetEventTagMovementGunFire()))
			{
				// 结束开火
				LyraGameplayAbility->K2_EndAbility();
				NEON_UE_LOG(this, LogNeonBase, Log, TEXT("RealPawnReset EndFire"));
			}
			else if (AbilityTags.HasTag(UNeonGameplayGlobalGameSetting::GetEventTagMovementADS()))
			{
				// 结束瞄准
				LyraGameplayAbility->K2_EndAbility();
				NEON_UE_LOG(this, LogNeonBase, Log, TEXT("RealPawnReset EndADS"));
			}
			else if (AbilityTags.HasTag(UNeonGameplayGlobalGameSetting::GetEventTagMovementGunHold()))
			{
				// 结束端枪
				LyraGameplayAbility->K2_EndAbility();
				NEON_UE_LOG(this, LogNeonBase, Log, TEXT("RealPawnReset EndGunHold"));
			}
		}
	}
	if (NeonCharacterState.bPreFire)
	{
		ChangePreFireState(false);
		NEON_UE_LOG(this, LogNeonBase, Log, TEXT("RealPawnReset ChangePreFireState false"));
	}
	if (NeonCharacterState.bGunFire)
	{
		ChangeGunFireState(false);
		NEON_UE_LOG(this, LogNeonBase, Log, TEXT("RealPawnReset ChangeGunFireState false"));
	}
	if (NeonCharacterState.bGunADS)
	{
		ChangeGunADSState(false);
		NEON_UE_LOG(this, LogNeonBase, Log, TEXT("RealPawnReset ChangeGunADSState false"));
	}
	if (NeonCharacterState.bHoldGun)
	{
		ChangeGunHoldState(false);
		NEON_UE_LOG(this, LogNeonBase, Log, TEXT("RealPawnReset ChangeGunHoldState false"));
	}

	// 结束冲刺
	CharacterStandEvent.Broadcast(this);

	// 停止输入移动
	FGameplayEventData NewEventData;
	FGameplayAbilityTargetDataHandle TargetData = FNeonGameplayAbilityTargetData_Input::MakeTargetDataHandle(FVector(0.f, 0.f, 0.f), EInputActionValueType::Axis2D, true);
	NewEventData.TargetData = TargetData;
	LyraAbilitySystemComponent->HandleGameplayEvent(UNeonGameplayGlobalGameSetting::GetTriggerTagMove(), &NewEventData);

	// 恢复基本的状态
	SetGait4GameplayTag(UNeonGameplayGlobalGameSetting::GetLocomotionGaitModeRun());
	SetRotationMode4GameplayTag(UNeonGameplayGlobalGameSetting::GetLocomotionRotationModePivotal());
	SetStance4GameplayTag(UNeonGameplayGlobalGameSetting::GetLocomotionStanceStand());

	// 重置跳跃
	if (CharacterMovementComponentPtr->MovementMode == MOVE_Jumping)
	{
		CharacterMovementComponentPtr->ExitJumping(0.f, 0.f);
	}

	// 重置后的状态日志
	Message = GetPawnStateInfoString();
	NEON_UE_LOG(this, LogNeonBase, Log, TEXT("RealPawnReset->End, %s"), *Message);


	// 开启定时器, 观察5秒之后的状态
	// 因为有一些状态是要帧尾才设置成功, 观察5S之后的状态, 看看是不是异常
	FTimerManagerTimerParameters TimerManagerTimerParameters;
	TimerManagerTimerParameters.bLoop = false;
	TimerManagerTimerParameters.bMaxOncePerFrame = true;
	TimerManagerTimerParameters.FirstDelay = -1.f;
	GetWorld()->GetTimerManager().SetTimer(PawnResetTimerHandle, this, &ALyraCharacter::OnTimerPawnReset, 5.f, TimerManagerTimerParameters);
}

void ALyraCharacter::OnTimerPawnReset()
{
	FString Message = GetPawnStateInfoString();
	NEON_UE_LOG(this, LogNeonBase, Log, TEXT("OnTimerPawnReset, %s"), *Message);
}

#pragma endregion AnimationState


#pragma region Backpack
UNeonBackpackComponent* ALyraCharacter::GetBackpackComponent()
{
	if (!NeonBackpackComponent.IsValid())
	{
		NeonBackpackComponent = UNeonBackpackComponent::FindNeonBackpackComponent(GetLyraPlayerState());
	}
	return NeonBackpackComponent.Get();
}
#pragma endregion


#pragma region InventoryManager
ULyraInventoryManagerComponent* ALyraCharacter::GetInventoryManagerComponent()
{
	if (!LyraInventoryManagerComponent.IsValid())
	{
		LyraInventoryManagerComponent = ULyraInventoryManagerComponent::FindInventoryManagerComponent(GetLyraPlayerState());
	}
	return LyraInventoryManagerComponent.Get();
}
#pragma endregion


#pragma region Hero
void ALyraCharacter::ClearData()
{

}
void ALyraCharacter::RPC_MulticastCollisionEnabled_Implementation(ECollisionEnabled::Type NewType)
{
	if (UCapsuleComponent* Capsule = GetCapsuleComponent())
	{
		Capsule->SetCollisionEnabled(NewType);
	}
}

#pragma endregion			

#pragma region Locomotion

FGameplayTagContainer ALyraCharacter::GetLocomotionTags_Implementation()
{
	// Initialize locomotion tag container
	FGameplayTagContainer LocomotionTags;
	
	// Get ability system component and collect all owned gameplay tags
	if (UAbilitySystemComponent* ASC = GetAbilitySystemComponent())
	{
		ASC->GetOwnedGameplayTags(LocomotionTags);
	}
	
	// Add character's current MainHandEquipmentInstance tag
	if (ULyraEquipmentManagerComponent* OwnEquipmentManagerComponent = GetEquipmentManagerComponent())
	{
		LocomotionTags.AddTag(OwnEquipmentManagerComponent -> GetMainHandActiveEquipmentInstanceLocomotionTag());
	}
	
	// Return combined locomotion tag container
	return LocomotionTags;
}



