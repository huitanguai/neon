#include "NeonGameplayAbility_Rope.h"

#include "AbilitySystem/Abilities/Tasks/NeonAbilityTask_PlayPredictionMontageWaitForEvent.h"
#include "Abilities/Tasks/AbilityTask_PlayMontageAndWait.h"
#include "AbilitySystem/Abilities/LyraGameplayAbility.h"
#include "Character/LyraCharacter.h"
#include "Player/LyraPlayerState.h"
#include "GameplayTagContainer.h"
#include "RootMotion/VMM_Library.h"
#include "Kismet/KismetMathLibrary.h"
#include "Character/LyraCharacterMovementComponent.h"
#include "Character/LyraHealthComponent.h"
#include "Character/NeonCharacterDefines.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/CapsuleComponent.h"
#include "Tools/NeonGameplayGlobalGameSetting.h"
#include "AbilitySystem/LyraAbilitySystemComponent.h"
#include "RootMotion/VMM_AnimInstance.h"
#include "AbilitySystem/TargetData/NeonGameplayAbilityTargetData_Prone.h"
#include "AbilitySystem/TargetData/NeonGameplayAbilityTargetData_Input.h"
#include "Engine/World.h"
#include "RootMotion/VMM_MontageLibrary.h"
#include "Tools/NeonBlueprintFunctionLibrary.h"
#include "VisualLogger/VisualLogger.h"
#include "LyraLogChannels.h"
#include "Tools/NeonLogSetting.h"
#include "MotionWarpingComponent.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(NeonGameplayAbility_Rope)

 
UNeonGameplayAbility_Rope::UNeonGameplayAbility_Rope(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::LocalPredicted;
}

void UNeonGameplayAbility_Rope::StartTick()
{
	FTimerManagerTimerParameters TimerManagerTimerParameters;
	TimerManagerTimerParameters.bLoop = true;
	TimerManagerTimerParameters.bMaxOncePerFrame = true;
	TimerManagerTimerParameters.FirstDelay = -1.f;

	GetWorld()->GetTimerManager().SetTimer(TimerHandle, [this]
		{
			OnTick(FApp::GetDeltaTime());
		}, 0.001f, TimerManagerTimerParameters);
}

void UNeonGameplayAbility_Rope::OnGiveAbility(const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilitySpec& Spec)
{
	if (!RopeChooserTablePath.IsValid())
	{
		NEON_UE_LOG(this, LogNeonCharacterAbility, Log, TEXT("RopeChooserTablePath is null ......."));
		return;
	}

	if (RopeChooserTablePath.IsAsset())
	{
		RopeChooserTable = Cast<UChooserTable>(RopeChooserTablePath.TryLoad());
	}
	else
	{

	}

	if (nullptr == RopeChooserTable)
	{
		NEON_UE_LOG(this, LogNeonCharacterAbility, Warning, TEXT("RopeChooserTablePath TryLoad Failure, %s"), *RopeChooserTablePath.GetAssetName());
	}
	else
	{
		// NEON_UE_LOG(this, LogNeonCharacterAbility, Warning, TEXT("Dive->OnGiveAbility %lld, DiveChooserTable.IsNull"), GFrameCounter);
	}
}

bool UNeonGameplayAbility_Rope::CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayTagContainer* SourceTags, const FGameplayTagContainer* TargetTags, FGameplayTagContainer* OptionalRelevantTags) const
{
	return Super::CanActivateAbility(Handle, ActorInfo, SourceTags, TargetTags, OptionalRelevantTags);
}

bool UNeonGameplayAbility_Rope::ShouldAbilityRespondToEvent(const FGameplayAbilityActorInfo* ActorInfo, const FGameplayEventData* TriggerEventData) const
{
	if (nullptr == TriggerEventData)
	{
		return false;
	}

	if (!TriggerEventData->TargetData.IsValid(0))
	{
		return false;
	}


	const FNeonGameplayAbilityTargetData_Rope* RopeData = static_cast<const FNeonGameplayAbilityTargetData_Rope*>(TriggerEventData->TargetData.Get(0));
	if (nullptr == RopeData->AnimMontage)
	{
		NEON_UE_LOG(this, LogNeonCharacterAbility, Log, TEXT("RopeData->AnimMontage is nullptr"));
		return false;
	}

	return Super::ShouldAbilityRespondToEvent(ActorInfo, TriggerEventData);
}

void UNeonGameplayAbility_Rope::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	ALyraCharacter* LyraCharacter = Cast<ALyraCharacter>(ActorInfo->AvatarActor.Get());
	if (nullptr == LyraCharacter)
	{
		return;
	}

	ULyraCharacterMovementComponent* LyraCharacterMovementComponent = Cast<ULyraCharacterMovementComponent>(LyraCharacter->GetCharacterMovement());
	if (nullptr == LyraCharacterMovementComponent)
	{
		return;
	}

	if (nullptr == GetAbilitySystemComponentFromActorInfo())
	{
		return;
	}

	IsTickOnBegin = true;
	IsTickEveryFrame = true;

	LyraCharacterMovementComponent->SetMovementMode(MOVE_Custom, ENeonCustomMovementMode::CMOVE_Roping);
	CurrCharacterRopeStep = ECharacterRopeStep::RopeUp;
	
	RopeEventHandle = GetAbilitySystemComponentFromActorInfo()->GenericGameplayEventCallbacks.FindOrAdd(UNeonGameplayGlobalGameSetting::GetTriggerTagHeroRopeStepEvent()).AddUObject(this, &UNeonGameplayAbility_Rope::OnRopeStepEvent);

	ClearAbilityTask();

	if (LyraCharacter->GetNetMode() == NM_DedicatedServer)
	{
		Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);
	}
	else
	{
		if (PlayRopeUp())
		{
			Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);
		}
		else
		{
			NEON_UE_LOG(this, LogNeonCharacterAbility, Warning, TEXT("PlayRopeUp Failure"));

			RopeEndAbility();
		}
	}
}

bool UNeonGameplayAbility_Rope::PlayRopeUp()
{
	const FNeonGameplayAbilityTargetData_Rope* RopeData = static_cast<const FNeonGameplayAbilityTargetData_Rope*>(CurrentEventData.TargetData.Get(0));
	if (nullptr == RopeData)
	{
		NEON_UE_LOG(this, LogNeonCharacterAbility, Warning, TEXT("PlayRopeUp, RopeData == nullptr"));
		return false;
	}

	ALyraCharacter* LyraCharacter = GetLyraCharacterFromActorInfo();
	if (nullptr == LyraCharacter)
	{
		NEON_UE_LOG(this, LogNeonCharacterAbility, Warning, TEXT("PlayRopeUp, LyraCharacter == nullptr"));
		return false;
	}

	if (LyraCharacter->GetNetMode() == NM_DedicatedServer)
	{
		return false;
	}

	LyraCharacter->StopAllMontage();

	CurrCharacterRopeStep = ECharacterRopeStep::RopeUp;

	if (UMotionWarpingComponent* WarpingComponent = LyraCharacter->MotionWarpingComponent)
	{
		FMotionWarpingTarget WarpingTarget;
		WarpingTarget.Name = "FrontLedge";
		WarpingTarget.Location = RopeData->RopeLocation;
		WarpingTarget.Rotation = LyraCharacter->GetActorRotation();
		// WarpingTarget.Rotation = ObstacleCrossing->ObstacleRotation;
		// WarpingTarget.Rotation.Pitch = 0.f;
		// WarpingTarget.Rotation.Roll = 0.f;
		WarpingComponent->AddOrUpdateWarpTarget(WarpingTarget);
	}


	UNeonAbilityTask_PlayPredictionMontageWaitForEvent* AbilityTask_PlayPredictionMontage = UNeonAbilityTask_PlayPredictionMontageWaitForEvent::CreatePlayPredictionMontageWaitForEvent(this, FName(TEXT("PlayRopeUp")), RopeData->AnimMontage);
	AbilityTaskRopeUp = AbilityTask_PlayPredictionMontage;

	AbilityTask_PlayPredictionMontage->GetMontageInfo_Mutable().CurrCharacterRopeStep = (int)CurrCharacterRopeStep;

	AbilityTask_PlayPredictionMontage->OnCompleted.AddDynamic(this, &UNeonGameplayAbility_Rope::OnRopeUpMontageBlendOut);
	AbilityTask_PlayPredictionMontage->OnBlendOut.AddDynamic(this, &UNeonGameplayAbility_Rope::OnRopeUpMontageBlendOut);
	AbilityTask_PlayPredictionMontage->OnCancelled.AddDynamic(this, &UNeonGameplayAbility_Rope::OnRopeUpMontageBlendOut);
	AbilityTask_PlayPredictionMontage->OnInterrupted.AddDynamic(this, &UNeonGameplayAbility_Rope::OnRopeUpMontageBlendOut);

	AbilityTask_PlayPredictionMontage->ReadyForActivation();

	if (nullptr != LyraCharacter->GetMesh())
	{
		if (UAnimInstance* AnimInstance = LyraCharacter->GetMesh()->GetAnimInstance())
		{
			FAnimMontageInstance* AnimMontageInstance = AnimInstance->GetActiveInstanceForMontage(RopeData->AnimMontage);
			for (FAnimMontageInstance* MontageInstance : AnimInstance->MontageInstances)
			{
				if (MontageInstance && MontageInstance != AnimMontageInstance)
				{
					MontageInstance->SetEnableVirtualRootMotion(false);
				}
			}
		}
	}

	return true;
}

bool UNeonGameplayAbility_Rope::PlayRopeMove()
{
	ALyraCharacter* LyraCharacter = GetLyraCharacterFromActorInfo();
	if (nullptr == LyraCharacter)
	{
		NEON_UE_LOG(this, LogNeonCharacterAbility, Warning, TEXT("PlayRopeMove, LyraCharacter == nullptr"));
		RopeEndAbility();
		return false;
	}

	if (LyraCharacter->GetNetMode() == NM_DedicatedServer)
	{
		return false;
	}

	ULyraCharacterMovementComponent* LyraCharacterMovementComponent = Cast<ULyraCharacterMovementComponent>(LyraCharacter->GetCharacterMovement());
	if (nullptr == LyraCharacterMovementComponent)
	{
		NEON_UE_LOG(this, LogNeonCharacterAbility, Warning, TEXT("PlayRopeMove, LyraCharacterMovementComponent == nullptr"));
		RopeEndAbility();
		return false;
	}

	CurrCharacterRopeStep = ECharacterRopeStep::RopeMove;
	
	UAnimMontage* OutAnimMontage = nullptr;
	FRopeInputFilter RopeInputFilter;

	RopeInputFilter.HeroID = bUseDefaultHeroID ? DefaultHeroID : LyraCharacter->GetLyraPlayerState()->GetRealHeroID();
	RopeInputFilter.CharacterRopeStep = CurrCharacterRopeStep;

	FRopeOutputFilter RopeOutputFilter;
	OutAnimMontage = EvaluateRopeMontage(RopeInputFilter, RopeOutputFilter, LyraCharacter);

	if (nullptr == OutAnimMontage)
	{
		NEON_UE_LOG(this, LogNeonCharacterAbility, Warning, TEXT("PlayRopeMove, OutAnimMontage Failure, RopeInputFilter:%s"), *RopeInputFilter.ToString());
		RopeEndAbility();
		return false;
	}

	ClearAbilityTask();


	FVector ActorLocation = LyraCharacter->GetActorLocation();

	FRotator ActorRotation = LyraCharacter->GetActorRotation();
	ActorRotation.Pitch = 0.f;
	ActorRotation.Roll = 0.f;
	ActorRotation.Normalize();

	LyraCharacterMovementComponent->RopeTargetLocation = ActorLocation + 2000 * ActorRotation.Vector();

	UNeonAbilityTask_PlayPredictionMontageWaitForEvent* AbilityTask_PlayPredictionMontage = UNeonAbilityTask_PlayPredictionMontageWaitForEvent::CreatePlayPredictionMontageWaitForEvent(this, FName(TEXT("PlayRopeMove")), OutAnimMontage);
	AbilityTaskRopeMove = AbilityTask_PlayPredictionMontage;

	AbilityTask_PlayPredictionMontage->GetMontageInfo_Mutable().CurrCharacterRopeStep = (int)CurrCharacterRopeStep;

	AbilityTask_PlayPredictionMontage->OnCompleted.AddDynamic(this, &UNeonGameplayAbility_Rope::OnRopeMoveMontageBlendOut);
	AbilityTask_PlayPredictionMontage->OnBlendOut.AddDynamic(this, &UNeonGameplayAbility_Rope::OnRopeMoveMontageBlendOut);
	AbilityTask_PlayPredictionMontage->OnCancelled.AddDynamic(this, &UNeonGameplayAbility_Rope::OnRopeMoveMontageBlendOut);
	AbilityTask_PlayPredictionMontage->OnInterrupted.AddDynamic(this, &UNeonGameplayAbility_Rope::OnRopeMoveMontageBlendOut);
	AbilityTask_PlayPredictionMontage->ReadyForActivation();
	return true;
}

bool UNeonGameplayAbility_Rope::PlayRopeDown()
{
	ALyraCharacter* LyraCharacter = GetLyraCharacterFromActorInfo();
	if (nullptr == LyraCharacter)
	{
		NEON_UE_LOG(this, LogNeonCharacterAbility, Warning, TEXT("PlayRopeMove, LyraCharacter == nullptr"));
		RopeEndAbility();
		return false;
	}

	if (LyraCharacter->GetNetMode() == NM_DedicatedServer)
	{
		return false;
	}

	ULyraCharacterMovementComponent* LyraCharacterMovementComponent = Cast<ULyraCharacterMovementComponent>(LyraCharacter->GetCharacterMovement());
	if (nullptr == LyraCharacterMovementComponent)
	{
		NEON_UE_LOG(this, LogNeonCharacterAbility, Warning, TEXT("PlayRopeMove, LyraCharacterMovementComponent == nullptr"));
		RopeEndAbility();
		return false;
	}

	CurrCharacterRopeStep = ECharacterRopeStep::RopeDown;

	UAnimMontage* OutAnimMontage = nullptr;
	FRopeInputFilter RopeInputFilter;

	RopeInputFilter.HeroID = bUseDefaultHeroID ? DefaultHeroID : LyraCharacter->GetLyraPlayerState()->GetRealHeroID();
	RopeInputFilter.CharacterRopeStep = CurrCharacterRopeStep;

	FRopeOutputFilter RopeOutputFilter;
	OutAnimMontage = EvaluateRopeMontage(RopeInputFilter, RopeOutputFilter, LyraCharacter);

	if (nullptr == OutAnimMontage)
	{
		NEON_UE_LOG(this, LogNeonCharacterAbility, Warning, TEXT("PlayRopeMove, OutAnimMontage Failure, RopeInputFilter:%s"), *RopeInputFilter.ToString());
		RopeEndAbility();
		return false;
	}

	ClearAbilityTask();

	UNeonAbilityTask_PlayPredictionMontageWaitForEvent* AbilityTask_PlayPredictionMontage = UNeonAbilityTask_PlayPredictionMontageWaitForEvent::CreatePlayPredictionMontageWaitForEvent(this, FName(TEXT("PlayRopeDown")), OutAnimMontage);
	AbilityTaskRopeDown = AbilityTask_PlayPredictionMontage;

	AbilityTask_PlayPredictionMontage->GetMontageInfo_Mutable().CurrCharacterRopeStep = (int)CurrCharacterRopeStep;

	AbilityTask_PlayPredictionMontage->OnCompleted.AddDynamic(this, &UNeonGameplayAbility_Rope::OnRopeDownMontageBlendOut);
	AbilityTask_PlayPredictionMontage->OnBlendOut.AddDynamic(this, &UNeonGameplayAbility_Rope::OnRopeDownMontageBlendOut);
	AbilityTask_PlayPredictionMontage->OnCancelled.AddDynamic(this, &UNeonGameplayAbility_Rope::OnRopeDownMontageBlendOut);
	AbilityTask_PlayPredictionMontage->OnInterrupted.AddDynamic(this, &UNeonGameplayAbility_Rope::OnRopeDownMontageBlendOut);
	AbilityTask_PlayPredictionMontage->ReadyForActivation();
	return true;
}

void UNeonGameplayAbility_Rope::OnRopeUpMontageBlendOut(FGameplayTag EventTag, FGameplayEventData EventData)
{
	ALyraCharacter* LyraCharacter = GetLyraCharacterFromActorInfo();
	if (nullptr == LyraCharacter)
	{
		NEON_UE_LOG(this, LogNeonCharacterAbility, Log, TEXT("OnRopeUpMontageBlendOut LyraCharacter == nullptr"));
		RopeEndAbility();
		return;
	}

	PlayRopeMove();

	return;
}

void UNeonGameplayAbility_Rope::OnRopeMoveMontageBlendOut(FGameplayTag EventTag, FGameplayEventData EventData)
{
	/*
	ALyraCharacter* LyraCharacter = GetLyraCharacterFromActorInfo();
	if (nullptr == LyraCharacter)
	{
		NEON_UE_LOG(this, LogNeonCharacterAbility, Log, TEXT("OnRopeMoveMontageBlendOut LyraCharacter == nullptr"));
		return;
	}
	*/
	RopeEndAbility();
}

void UNeonGameplayAbility_Rope::OnRopeDownMontageBlendOut(FGameplayTag EventTag, FGameplayEventData EventData)
{
	ALyraCharacter* LyraCharacter = GetLyraCharacterFromActorInfo();
	if (nullptr == LyraCharacter)
	{
		NEON_UE_LOG(this, LogNeonCharacterAbility, Log, TEXT("OnRopeDownMontageBlendOut LyraCharacter == nullptr"));
		RopeEndAbility();
		return;
	}

	RopeEndAbility();
}

void UNeonGameplayAbility_Rope::OnRopeStepEvent(const FGameplayEventData* Payload)
{
	if (nullptr == Payload)
	{
		return;
	}

	if (!Payload->TargetData.IsValid(0))
	{
		return;
	}

	const FNeonGameplayAbilityTargetData_RopeStepEvent* RopeData = static_cast<const FNeonGameplayAbilityTargetData_RopeStepEvent*>(Payload->TargetData.Get(0));
	if (RopeData->RopeStepEvent == 1)
	{
		PlayRopeDown();
	}
	else
	{
		RopeEndAbility();
	}
}

bool UNeonGameplayAbility_Rope::OnTick(float DeltaTime)
{
	bool bResult = Super::OnTick(DeltaTime);

	switch (CurrCharacterRopeStep)
	{
	case ECharacterRopeStep::RopeUp:
		break;
	case ECharacterRopeStep::RopeMove:
		break;
	case ECharacterRopeStep::RopeDown:
		break;
	default:
		break;
	}

	return bResult;
}

void UNeonGameplayAbility_Rope::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
	ALyraCharacter* LyraCharacter = Cast<ALyraCharacter>(ActorInfo->AvatarActor.Get());
	if (nullptr == LyraCharacter)
	{
		return;
	}

	ULyraCharacterMovementComponent* LyraCharacterMovementComponent = Cast<ULyraCharacterMovementComponent>(LyraCharacter->GetCharacterMovement());
	if (nullptr == LyraCharacterMovementComponent)
	{
		return;
	}

	if (GetAbilitySystemComponentFromActorInfo())
	{
		GetAbilitySystemComponentFromActorInfo()->GenericGameplayEventCallbacks.FindOrAdd(UNeonGameplayGlobalGameSetting::GetTriggerTagHeroRopeStepEvent()).Remove(RopeEventHandle);
	}

	LyraCharacterMovementComponent->SetMovementMode(MOVE_Falling);
}

void UNeonGameplayAbility_Rope::RopeEndAbility(bool bWasCancelled)
{
	if (UNeonGameplayGlobalGameSetting::IsEnableDebugNeonCharacter())
	{
		NEON_UE_LOG(this, LogNeonCharacterAbility, Log, TEXT("RopeEndAbility Net:%s"), GetWorld()->GetNetMode() == NM_DedicatedServer ? TEXT("Server") : TEXT("Client"));
	}

	if (nullptr != GetWorld() && GetWorld()->GetNetMode() == NM_DedicatedServer)
	{
		K2_EndAbilityLocally();
	}
	else
	{
		if (bWasCancelled)
		{
			K2_CancelAbility();
		}
		else
		{
			K2_EndAbility();
		}
	}
}

void UNeonGameplayAbility_Rope::ClearAbilityTask()
{
	if (nullptr != AbilityTaskRopeUp)
	{
		AbilityTaskRopeUp->UnbindAllDelegate();
		AbilityTaskRopeUp = nullptr;
	}

	if (nullptr != AbilityTaskRopeMove)
	{
		AbilityTaskRopeMove->UnbindAllDelegate();
		AbilityTaskRopeMove = nullptr;
	}

	if (nullptr != AbilityTaskRopeDown)
	{
		AbilityTaskRopeDown->UnbindAllDelegate();
		AbilityTaskRopeDown = nullptr;
	}
}

bool UNeonGameplayAbility_Rope::SelectRopeMontage(ALyraCharacter* LyraCharacter, FNeonGameplayAbilityTargetData_Rope& RopeData)
{
	if (nullptr == LyraCharacter)
	{
		return false;
	}

	ULyraCharacterMovementComponent* LyraCharacterMovementComponent = Cast<ULyraCharacterMovementComponent>(LyraCharacter->GetCharacterMovement());
	if (nullptr == LyraCharacterMovementComponent)
	{
		return false;
	}

	ALyraPlayerState* LyraPlayerState = Cast<ALyraPlayerState>(LyraCharacter->GetPlayerState());
	if (nullptr == LyraPlayerState)
	{
		return false;
	}

	if (nullptr == RopeChooserTable)
	{
		NEON_UE_LOG(this, LogNeonCharacterAbility, Warning, TEXT("SelectRopeMontage RopeChooserTable.IsNull()"));
		return false;
	}

	if (!UNeonGameplayAbility_Rope::GetRopeClosestLocation(LyraCharacter, RopeData.RopeLocation))
	{
		NEON_UE_LOG(this, LogNeonCharacterAbility, Warning, TEXT("SelectRopeMontage GetRopeClosestLocation Failure, CharacterLocation:%s"), *LyraCharacter->GetActorLocation().ToString());
		return false;
	}

	int32 RealHeroID = LyraPlayerState->GetRealHeroID();
	FVector2D Value = LyraCharacter->GetLastInputMove();

	TObjectPtr<UAnimMontage> OutAnimMontage = nullptr;
	FRopeInputFilter RopeInputFilter;
	RopeInputFilter.HeroID = bUseDefaultHeroID ? DefaultHeroID : LyraCharacter->GetLyraPlayerState()->GetRealHeroID();
	RopeInputFilter.CharacterRopeStep = ECharacterRopeStep::RopeUp;

	FRopeOutputFilter RopeOutputFilter;
	OutAnimMontage = EvaluateRopeMontage(RopeInputFilter, RopeOutputFilter, LyraCharacter);

	if (nullptr == OutAnimMontage)
	{
		NEON_UE_LOG(this, LogNeonCharacterAbility, Warning, TEXT("SelectRopeMontage, OutAnimMontage Failure, RopeInputFilter:%s"), *RopeInputFilter.ToString());
		return false;
	}

	RopeData.AnimMontage = OutAnimMontage;

	return true;
}

UAnimMontage* UNeonGameplayAbility_Rope::EvaluateRopeMontage(FRopeInputFilter& InRopeInputFilter, FRopeOutputFilter& InRopeOutputFilter, ALyraCharacter* LyraCharacter)
{
	if (!RopeChooserTable)
	{
		return nullptr;
	}

	FChooserEvaluationContext EvaluationContext;
	EvaluationContext.AddStructParam(InRopeInputFilter);
	EvaluationContext.AddStructParam(InRopeOutputFilter);
	if (nullptr != LyraCharacter)
	{
		EvaluationContext.AddObjectParam(LyraCharacter);
	}

	UObject* Result = nullptr;
	UChooserTable::EvaluateChooser(EvaluationContext, RopeChooserTable,
		FObjectChooserBase::FObjectChooserIteratorCallback::CreateLambda([&Result](UObject* InResult)
			{
				if (InResult && (InResult->IsA(UAnimationAsset::StaticClass())))
				{
					Result = InResult;
					return FObjectChooserBase::EIteratorStatus::Stop;
				}
				return FObjectChooserBase::EIteratorStatus::Continue;
			}));

	return Cast<UAnimMontage>(Result);
}

bool UNeonGameplayAbility_Rope::GetRopeClosestLocation(ALyraCharacter* LyraCharacter, FVector& OutRopeLocation)
{
	if (nullptr == LyraCharacter)
	{
		return false;
	}

	OutRopeLocation = LyraCharacter->GetActorLocation();
	OutRopeLocation.Z += 1000.f;
	return true;
}

bool UNeonGameplayAbility_Rope::GetRopeClosestLocationAtTime(ALyraCharacter* LyraCharacter, double DeltaTimes, FVector& OutRopeLocation)
{
	if (nullptr == LyraCharacter)
	{
		return false;
	}

	ULyraCharacterMovementComponent* LyraCharacterMovementComponent = Cast<ULyraCharacterMovementComponent>(LyraCharacter->GetCharacterMovement());
	if (nullptr == LyraCharacterMovementComponent)
	{
		return false;
	}

	double MaxSpeed = LyraCharacterMovementComponent->GetMaxSpeed();
	FVector ActorLocation = LyraCharacter->GetActorLocation();

	FRotator ActorRotation = LyraCharacter->GetActorRotation();
	ActorRotation.Pitch = 0.f;
	ActorRotation.Roll = 0.f;
	ActorRotation.Normalize();

	OutRopeLocation = ActorLocation + MaxSpeed * ActorRotation.Vector();

	return true;
}