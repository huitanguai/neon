// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonMovementFXComponent.h"
#include "AkGameplayStatics.h"
#include "Character/LyraCharacter.h"
#include "Character/LyraCharacterMovementComponent.h"
#include "Character/LyraHealthComponent.h"
#include "AkAudioEvent.h"
#include "AkAudioDevice.h"
#include "Audio/NeonAudioDataAsset.h"
#include "Audio/NeonAudioSettings.h"
#include "Audio/NeonMusicSubsystem.h"
#include "Camera/CameraShakeBase.h"
#include "Components/SkeletalMeshComponent.h"
#include "Player/LyraPlayerController.h"
#include "Player/LyraPlayerState.h"
#include "Tools/NeonBlueprintFunctionLibrary.h"
#include "Tools/NeonGameplayGlobalGameSetting.h"
#include "Weapons/NeonWeaponGlobalGameSetting.h"
#include "Chooser.h"

UNeonMovementFXComponent::UNeonMovementFXComponent(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer), CharacterPtr(nullptr)
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UNeonMovementFXComponent::BeginPlay()
{
	Super::BeginPlay();
	CharacterPtr = Cast<ALyraCharacter>(GetOwner());
	if (CharacterPtr.IsValid())
	{
		// 绑定跳跃事件
		CharacterPtr->OnJumpedDelegate.AddUniqueDynamic(this, &UNeonMovementFXComponent::OnCharacterJumped);

		// 绑定落地事件
		CharacterPtr->LandedDelegate.AddUniqueDynamic(this, &UNeonMovementFXComponent::OnCharacterLanded);

		// 添加飞扑落地事件的绑定
		if (UNeonCharacterMovementComponentBase* MovementComp = Cast<UNeonCharacterMovementComponentBase>(CharacterPtr->GetCharacterMovement()))
		{
			MovementComp->OnDiveLanded.AddUniqueDynamic(this, &UNeonMovementFXComponent::OnCharacterDiveLanded);
		}

		CharacterPtr->OnFootstep.AddUniqueDynamic(this, &UNeonMovementFXComponent::OnFootstep);

	    // 添加死亡事件的绑定
	    if (ANeonCharacterBase* NeonCharacter = Cast<ANeonCharacterBase>(CharacterPtr.Get()))
	    {
	        NeonCharacter->OnCharacterDeath.AddUniqueDynamic(this, &UNeonMovementFXComponent::OnCharacterDeath);
	    }

		HealthCompPtr = ULyraHealthComponent::FindHealthComponent(CharacterPtr.Get());
		if (HealthCompPtr.IsValid())
		{
			HealthCompPtr->OnDownedStarted.AddUniqueDynamic(this, &UNeonMovementFXComponent::OnDownedStarted);
			HealthCompPtr->OnDownedEnded.AddUniqueDynamic(this, &UNeonMovementFXComponent::OnDownedEnded);
			HealthCompPtr->OnRescueDragStarted.AddUniqueDynamic(this, &UNeonMovementFXComponent::OnRescueDragStarted);
			HealthCompPtr->OnRescueDragEnded.AddUniqueDynamic(this, &UNeonMovementFXComponent::OnRescueDragEnded);
			HealthCompPtr->OnRescueDragMovingChanged.AddUniqueDynamic(this, &UNeonMovementFXComponent::OnRescueDragMovingChanged);
		}
	}
}

void UNeonMovementFXComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Super::EndPlay(EndPlayReason);
	if (CharacterPtr.IsValid())
	{
		CharacterPtr->OnJumpedDelegate.RemoveAll(this);
		
		CharacterPtr->LandedDelegate.RemoveAll(this);
		
		if (UNeonCharacterMovementComponentBase* MovementComp = Cast<UNeonCharacterMovementComponentBase>(CharacterPtr->GetCharacterMovement()))
		{
			MovementComp->OnDiveLanded.RemoveAll(this);
		}

		CharacterPtr->OnFootstep.RemoveAll(this);

	    // 添加死亡事件的绑定
	    if (ANeonCharacterBase* NeonCharacter = Cast<ANeonCharacterBase>(CharacterPtr.Get()))
	    {
	        NeonCharacter->OnCharacterDeath.RemoveAll(this);
	    }
	}

	if (HealthCompPtr.IsValid())
	{
		HealthCompPtr->OnDownedStarted.RemoveAll(this);
		HealthCompPtr->OnDownedEnded.RemoveAll(this);
		HealthCompPtr->OnRescueDragStarted.RemoveAll(this);
		HealthCompPtr->OnRescueDragEnded.RemoveAll(this);
		HealthCompPtr->OnRescueDragMovingChanged.RemoveAll(this);
		HealthCompPtr = nullptr;
	}

	StopPlayingId(DownedHeartbeatPlayingId);
	StopPlayingId(DownedFilterPlayingId);
	StopPlayingId(DownedDyingVoicePlayingId);
	StopPlayingId(DownedDragPlayingId);
	StopPlayingId(HealerStartPlayingId);
}

int32 UNeonMovementFXComponent::PostEventSoft(const TSoftObjectPtr<UAkAudioEvent>& AudioEvent, AActor* TargetActor) const
{
	if (!IsValid(TargetActor))
	{
		return 0;
	}

	UWorld* World = GetWorld();
	if (!World || World->GetNetMode() == NM_DedicatedServer)
	{
		return 0;
	}

	if (AudioEvent.IsNull())
	{
		return 0;
	}

	UAkAudioEvent* LoadedEvent = AudioEvent.LoadSynchronous();
	if (!LoadedEvent)
	{
		return 0;
	}

	return UAkGameplayStatics::PostEvent(LoadedEvent, TargetActor, 0, FOnAkPostEventCallback(), true);
}

int32 UNeonMovementFXComponent::PostEventRaw(UAkAudioEvent* AudioEvent, AActor* TargetActor) const
{
	if (!IsValid(TargetActor) || !AudioEvent)
	{
		return 0;
	}

	UWorld* World = GetWorld();
	if (!World || World->GetNetMode() == NM_DedicatedServer)
	{
		return 0;
	}

	return UAkGameplayStatics::PostEvent(AudioEvent, TargetActor, 0, FOnAkPostEventCallback(), true);
}

void UNeonMovementFXComponent::StopPlayingId(int32& PlayingId) const
{
	if (PlayingId == 0)
	{
		return;
	}

	if (FAkAudioDevice* AkAudioDevice = FAkAudioDevice::Get())
	{
		AkAudioDevice->StopPlayingID(PlayingId);
	}
	PlayingId = 0;
}

UAkAudioEvent* UNeonMovementFXComponent::EvaluateVoiceFromChooser(const UChooserTable* ChooserTable, ENeonDownedVoiceType VoiceType) const
{
	if (!ChooserTable || !CharacterPtr.IsValid())
	{
		return nullptr;
	}

	int32 HeroId = 0;
	if (ALyraPlayerState* PlayerState = CharacterPtr->GetPlayerState<ALyraPlayerState>())
	{
		HeroId = PlayerState->GetRealHeroID();
	}

	if (HeroId <= 0)
	{
		return nullptr;
	}

	FNeonHeroIdAudioChooserFilter InFilter;
	InFilter.HeroId = HeroId;
	InFilter.VoiceType = VoiceType;
	FNeonHeroIdAudioChooserOutputFilter OutFilter;

	return UNeonBlueprintFunctionLibrary::EvaluateFromHitFilterGeneric<FNeonHeroIdAudioChooserFilter, FNeonHeroIdAudioChooserOutputFilter, UAkAudioEvent>(
		ChooserTable, InFilter, OutFilter);
}

void UNeonMovementFXComponent::OnDownedStarted(ULyraHealthComponent* HealthComponent)
{
	if (!CharacterPtr.IsValid())
	{
		return;
	}

	bSuppressRecoverCues = false;

	StopPlayingId(DownedHeartbeatPlayingId);
	StopPlayingId(DownedFilterPlayingId);
	StopPlayingId(DownedDyingVoicePlayingId);
	StopPlayingId(DownedDragPlayingId);
	StopPlayingId(HealerStartPlayingId);

	if (!DownedAudioDA)
	{
		return;
	}

	if (CharacterPtr->IsLocallyControlled())
	{
		PostEventSoft(DownedAudioDA->DyingImpactEvent, CharacterPtr.Get());
		DownedHeartbeatPlayingId = PostEventSoft(DownedAudioDA->DyingHeartbeatLoopEvent, CharacterPtr.Get());
		DownedFilterPlayingId = PostEventSoft(DownedAudioDA->DyingFilterLoopEvent, CharacterPtr.Get());
	}

	const UChooserTable* VoiceChooser = DownedAudioDA->VoiceChooser.LoadSynchronous();
	if (UAkAudioEvent* DownedVoice = EvaluateVoiceFromChooser(VoiceChooser, ENeonDownedVoiceType::Downed))
	{
		PostEventRaw(DownedVoice, CharacterPtr.Get());
	}
	if (UAkAudioEvent* DyingLoopVoice = EvaluateVoiceFromChooser(VoiceChooser, ENeonDownedVoiceType::DyingLoop))
	{
		DownedDyingVoicePlayingId = PostEventRaw(DyingLoopVoice, CharacterPtr.Get());
	}
}

void UNeonMovementFXComponent::OnDownedEnded(ULyraHealthComponent* HealthComponent)
{
	if (!CharacterPtr.IsValid())
	{
		return;
	}

	StopPlayingId(DownedHeartbeatPlayingId);
	StopPlayingId(DownedFilterPlayingId);
	StopPlayingId(DownedDyingVoicePlayingId);
	StopPlayingId(DownedDragPlayingId);
	StopPlayingId(HealerStartPlayingId);

	if (!DownedAudioDA)
	{
		return;
	}

	if (bSuppressRecoverCues)
	{
		return;
	}

	if (CharacterPtr->IsLocallyControlled())
	{
		PostEventSoft(DownedAudioDA->DyingRecoverEvent, CharacterPtr.Get());
	}

	const UChooserTable* VoiceChooser = DownedAudioDA->VoiceChooser.LoadSynchronous();
	if (UAkAudioEvent* RecoverVoice = EvaluateVoiceFromChooser(VoiceChooser, ENeonDownedVoiceType::Recover))
	{
		PostEventRaw(RecoverVoice, CharacterPtr.Get());
	}
}

void UNeonMovementFXComponent::OnRescueDragStarted(AActor* RescuerActor)
{
	if (!CharacterPtr.IsValid())
	{
		return;
	}

	StopPlayingId(DownedDragPlayingId);
	StopPlayingId(HealerStartPlayingId);

	if (!DownedAudioDA)
	{
		return;
	}

	LastRescuerActorPtr = RescuerActor;
	HealerStartPlayingId = PostEventSoft(DownedAudioDA->HealerStartEvent, RescuerActor);
}

void UNeonMovementFXComponent::OnRescueDragEnded(AActor* RescuerActor)
{
	StopPlayingId(DownedDragPlayingId);
	StopPlayingId(HealerStartPlayingId);

	if (!DownedAudioDA)
	{
		LastRescuerActorPtr = nullptr;
		return;
	}

	AActor* Rescuer = RescuerActor ? RescuerActor : LastRescuerActorPtr.Get();
	PostEventSoft(DownedAudioDA->HealerStopEvent, Rescuer);
	LastRescuerActorPtr = nullptr;
}

void UNeonMovementFXComponent::OnRescueDragMovingChanged(AActor* RescuerActor, bool bMoving)
{
	if (!CharacterPtr.IsValid())
	{
		return;
	}

	if (RescuerActor)
	{
		LastRescuerActorPtr = RescuerActor;
	}

	if (!DownedAudioDA)
	{
		StopPlayingId(DownedDragPlayingId);
		return;
	}

	if (!bMoving)
	{
		StopPlayingId(DownedDragPlayingId);
		return;
	}

	if (DownedDragPlayingId != 0)
	{
		return;
	}

	DownedDragPlayingId = PostEventSoft(DownedAudioDA->DyingDragLoopEvent, CharacterPtr.Get());
}

// ReSharper disable once CppMemberFunctionMayBeConst
void UNeonMovementFXComponent::OnFootstep(UAkAudioEvent* AudioEvent)
{
    if (!CharacterPtr.IsValid())
    {
        return;
    }

    // 处理相机抖动
    if (CharacterPtr->IsLocallyControlled())
    {
        HandleFootstepCameraShake();
    }

    // 处理声音播放
    PlayFootstepSound(AudioEvent);
}

void UNeonMovementFXComponent::PlayFootstepSound(UAkAudioEvent* AudioEvent) const
{
    if (!CharacterPtr.IsValid())
    {
        return;
    }

    // 获取脚步声配置
    const UNeonAudioSettings* FootstepSettings = GetDefault<UNeonAudioSettings>();
    if (!FootstepSettings || FootstepSettings->NeonAudioData.IsNull())
    {
        return;
    }

    UNeonAudioDataAsset* FootStepData = FootstepSettings->NeonAudioData.LoadSynchronous();
    if (!FootStepData)
    {
        return;
    }

    // 获取性别
    bool bIsMale = true;
    if (ALyraPlayerState* PlayerState = CharacterPtr->GetPlayerState<ALyraPlayerState>())
    {
        bIsMale = PlayerState->GetSexIsMale();
    }
    
    UAkAudioEvent* FootStepEvent;
    if (IsValid(AudioEvent))
    {
        FootStepEvent = AudioEvent;
    }
    else
    {
        FootStepEvent = bIsMale ? FootStepData->MaleFootstepEvent.LoadSynchronous() : FootStepData->FemaleFootstepEvent.LoadSynchronous();
    }
    
    // 设置表面类型
    const UNeonWeaponGlobalGameSetting* GlobalSettings = GetDefault<UNeonWeaponGlobalGameSetting>();
    if (!GlobalSettings) 
    {
        return;
    }

    // 获取表面类型
    EPhysicalSurface SurfaceType = SurfaceType_Default;
    if (UNeonCharacterMovementComponentBase* CharacterMovement = Cast<UNeonCharacterMovementComponentBase>(CharacterPtr->GetCharacterMovement()))
    {
        if (UPhysicalMaterial* PhysicalMaterial = CharacterMovement->GetCurrentPhysicsMaterial())
        {
            SurfaceType = PhysicalMaterial->SurfaceType;
        }
    }

    // 设置表面类型开关
    FString SurfaceName = FString(TEXT("Default"));
    if (UEnum* PhysicalSurfaceEnum = StaticEnum<EPhysicalSurface>())
    {
        SurfaceName = PhysicalSurfaceEnum->GetDisplayNameTextByValue(SurfaceType).ToString();
    }
    UAkGameplayStatics::SetSwitchByGroupAndState(CharacterPtr.Get(), GlobalSettings->ImpactEffectSurfaceGroupName, SurfaceName);

    // 播放视角相关音效
    const UNeonMusicSettings* Settings = UNeonMusicSettings::Get();
    if (CharacterPtr->IsLocallyControlled())
    {
        if (!Settings->FirstPersonEvent.IsNull())
        {
            UAkGameplayStatics::PostEvent(Settings->FirstPersonEvent.LoadSynchronous(), CharacterPtr.Get(), 0, FOnAkPostEventCallback(), true);
        }
    }
    else
    {
        if (!Settings->SecondPersonEvent.IsNull())
        {
            UAkGameplayStatics::PostEvent(Settings->SecondPersonEvent.LoadSynchronous(), CharacterPtr.Get(), 0, FOnAkPostEventCallback(), true);
        }
    }
    
    // 播放脚步声
    UAkGameplayStatics::PostEvent(FootStepEvent, CharacterPtr.Get(), 0, FOnAkPostEventCallback(), true);
}

void UNeonMovementFXComponent::HandleFootstepCameraShake() const
{
    if (!CharacterPtr.IsValid() || !CharacterPtr->IsLocallyControlled())
    {
        return;
    }

    USkeletalMeshComponent* SkeletalMesh = CharacterPtr->GetMesh();
    if (!SkeletalMesh)
    {
        return;
    }
    
    if (CharacterPtr->GetCurrentGaitGameplayTag() != UNeonGameplayGlobalGameSetting::GetLocomotionGaitModeSprint())
    {
        return;
    }

    FVector LeftFootLocation = SkeletalMesh->GetBoneLocation(FName("foot_l"));
    FVector RightFootLocation = SkeletalMesh->GetBoneLocation(FName("foot_r"));

    FVector LocalLeftFoot = CharacterPtr->GetActorTransform().InverseTransformPosition(LeftFootLocation);
    FVector LocalRightFoot = CharacterPtr->GetActorTransform().InverseTransformPosition(RightFootLocation);

    ALyraPlayerController* PC = CharacterPtr->GetLyraPlayerController();
    if (!PC || !PC->PlayerCameraManager)
    {
        return;
    }

    if (LocalLeftFoot.Z < LocalRightFoot.Z)
    {
        if (MovementDA && MovementDA->LeftFootstepCameraShake)
        {
            PC->PlayerCameraManager->StartCameraShake(MovementDA->LeftFootstepCameraShake, MovementDA->LeftFootScale);
        }
    }
    else
    {
        if (MovementDA && MovementDA->RightFootstepCameraShake)
        {
            PC->PlayerCameraManager->StartCameraShake(MovementDA->RightFootstepCameraShake, MovementDA->RightFootScale);
        }
    }
}

// ReSharper disable once CppMemberFunctionMayBeConst
void UNeonMovementFXComponent::OnCharacterJumped()
{
    if (!CharacterPtr.IsValid() || !CharacterPtr->IsLocallyControlled())
    {
        return;
    }
    
    // 获取音频配置
    const UNeonAudioSettings* FootstepSettings = GetDefault<UNeonAudioSettings>();
    if (!FootstepSettings || FootstepSettings->NeonAudioData.IsNull())
    {
        return;
    }

    UNeonAudioDataAsset* FootStepData = FootstepSettings->NeonAudioData.LoadSynchronous();
    if (!FootStepData)
    {
        return;
    }

    // 获取性别
    bool bIsMale = true;
    if (ALyraPlayerState* PlayerState = CharacterPtr->GetPlayerState<ALyraPlayerState>())
    {
        bIsMale = PlayerState->GetSexIsMale();
    }

    // 加载并播放对应性别的跳跃音效
    UAkAudioEvent* JumpEvent = bIsMale ? 
        FootStepData->MaleJumpEvent.LoadSynchronous() : 
        FootStepData->FemaleJumpEvent.LoadSynchronous();

    if (JumpEvent)
    {
        UAkGameplayStatics::PostEvent(
            JumpEvent,
            CharacterPtr.Get(),
            0,
            FOnAkPostEventCallback(),
            true
        );
    }
}

// ReSharper disable once CppMemberFunctionMayBeConst
void UNeonMovementFXComponent::OnCharacterLanded(const FHitResult& Hit)
{
    if (!CharacterPtr.IsValid() || !CharacterPtr->IsLocallyControlled())
    {
        return;
    }

    // 播放相机抖动
    PlayLandingCameraShake();

    // 获取音频配置
    const UNeonAudioSettings* FootstepSettings = GetDefault<UNeonAudioSettings>();
    if (!FootstepSettings || FootstepSettings->NeonAudioData.IsNull())
    {
        return;
    }

    UNeonAudioDataAsset* FootStepData = FootstepSettings->NeonAudioData.LoadSynchronous();
    if (!FootStepData)
    {
        return;
    }

    // 获取性别
    bool bIsMale = true;
    if (ALyraPlayerState* PlayerState = CharacterPtr->GetPlayerState<ALyraPlayerState>())
    {
        bIsMale = PlayerState->GetSexIsMale();
    }

    // 加载并播放对应性别的落地音效
    UAkAudioEvent* LandEvent = bIsMale ? 
        FootStepData->MaleLandEvent.LoadSynchronous() : 
        FootStepData->FemaleLandEvent.LoadSynchronous();

    if (LandEvent)
    {
        UAkGameplayStatics::PostEvent(
            LandEvent,
            CharacterPtr.Get(),
            0,
            FOnAkPostEventCallback(),
            true
        );
    }
}

void UNeonMovementFXComponent::PlayLandingCameraShake() const
{
    if (!MovementDA)
    {
        return;
    }

    ALyraPlayerController* PC = CharacterPtr->GetLyraPlayerController();
    if (!PC || !PC->PlayerCameraManager)
    {
        return;
    }

    ULyraCharacterMovementComponent* MovementComp = Cast<ULyraCharacterMovementComponent>(CharacterPtr->GetCharacterMovement());
    if (!MovementComp)
    {
        return;
    }

    ELandingType LandingType = MovementComp->DetermineLandingType();
    bool bIsGunFiring = CharacterPtr->GetNeonCharacterState().HasState(ENeonCharacterState::GunFire);
    TSubclassOf<UCameraShakeBase> SelectedShake = nullptr;

    switch (LandingType)
    {
    case ELandingType::LightLanding:
        SelectedShake = bIsGunFiring ? MovementDA->LightLandingGunFireCameraShake : MovementDA->LightLandingCameraShake;
        break;
    case ELandingType::MediumLanding:
        SelectedShake = bIsGunFiring ? MovementDA->MediumLandingGunFireCameraShake : MovementDA->MediumLandingCameraShake;
        break;
    case ELandingType::HeavyLanding:
        SelectedShake = bIsGunFiring ? MovementDA->HeavyLandingGunFireCameraShake : MovementDA->HeavyLandingCameraShake;
        break;
    default:
        break;
    }

    if (SelectedShake)
    {
        PC->PlayerCameraManager->StartCameraShake(SelectedShake, 1.0f);
    }
}

// ReSharper disable once CppMemberFunctionMayBeConst
void UNeonMovementFXComponent::OnCharacterDiveLanded()
{
	if (!CharacterPtr.IsValid() || !CharacterPtr->IsLocallyControlled() || !MovementDA)
	{
		return;
	}

	// 播放飞扑落地的Camera Shake
	ALyraPlayerController* PC = CharacterPtr->GetLyraPlayerController();
	if (PC && PC->PlayerCameraManager && MovementDA->DiveLandingCameraShake)
	{
		PC->PlayerCameraManager->StartCameraShake(MovementDA->DiveLandingCameraShake, 1.0f);
	}
}

// ReSharper disable once CppMemberFunctionMayBeConst
void UNeonMovementFXComponent::OnCharacterDeath(ACharacter* DeadCharacter)
{
    if (!CharacterPtr.IsValid())
    {
        return;
    }

	bSuppressRecoverCues = true;
	StopPlayingId(DownedHeartbeatPlayingId);
	StopPlayingId(DownedFilterPlayingId);
	StopPlayingId(DownedDyingVoicePlayingId);
	StopPlayingId(DownedDragPlayingId);
	StopPlayingId(HealerStartPlayingId);

    // 获取音频配置
    const UNeonAudioSettings* FootstepSettings = GetDefault<UNeonAudioSettings>();
    if (!FootstepSettings || FootstepSettings->NeonAudioData.IsNull())
    {
        return;
    }

    UNeonAudioDataAsset* FootStepData = FootstepSettings->NeonAudioData.LoadSynchronous();
    if (!FootStepData)
    {
        return;
    }
    
    bool bIsMale = true;
    if (ALyraPlayerState* PlayerState = CharacterPtr->GetPlayerState<ALyraPlayerState>())
    {
        bIsMale = PlayerState->GetSexIsMale();
    }

    UAkAudioEvent* DeathEvent = bIsMale ? 
        FootStepData->MaleDeathEvent.LoadSynchronous() : 
        FootStepData->FemaleDeathEvent.LoadSynchronous();

    if (DeathEvent)
    {
        UAkGameplayStatics::PostEvent(
            DeathEvent,
            CharacterPtr.Get(),
            0,
            FOnAkPostEventCallback(),
            true
        );
    }
}
