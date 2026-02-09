// Copyright Epic Games, Inc. All Rights Reserved.

#include "LyraAbilitySystemComponent.h"

#include "AbilitySystemLog.h"
#include "AbilitySystem/Abilities/LyraGameplayAbility.h"
#include "AbilitySystem/LyraAbilityTagRelationshipMapping.h"
#include "Animation/LyraAnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "LyraGlobalAbilitySystem.h"
#include "LyraLogChannels.h"
#include "Abilities/3CSkill/NeonGameplayAbility_Dash.h"
#include "Abilities/3CSkill/NeonGameplayAbility_Dive.h"
#include "Abilities/3CSkill/NeonGameplayAbility_ObstacleCrossing.h"
#include "Abilities/3CSkill/NeonGameplayAbility_Rope.h"
#include "System/Asset/NeonAssetManager.h"
#include "System/LyraGameData.h"
#include "Net/Core/PushModel/PushModel.h"
#include "RootMotion/VMM_MontageLibrary.h"
#include "Net/UnrealNetwork.h"
#include "RootMotion/VMM_AnimInstance.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Tools/NeonGameplayGlobalGameSetting.h"
#include "AbilitySystem/TargetData/NeonGameplayAbilityTargetData_Dash.h"
#include "AbilitySystem/TargetData/NeonGameplayAbilityTargetData_ObstacleCrossing.h"
#include "AbilitySystem/TargetData/NeonGameplayAbilityTargetData_Dive.h"
#include "AbilitySystem/TargetData/NeonGameplayAbilityTargetData_3CSkill.h"
#include "Character/LyraCharacter.h"
#include "Character/LyraCharacterMovementComponent.h"
#include "GameFramework/GameplayMessageSubsystem.h"
#include "Interaction/LyraInteractionDurationMessage.h"
#include "RootMotion/VMM_LocomotionData.h"
#include "Tools/NeonBlueprintFunctionLibrary.h"
#include "Tools/NeonLogSetting.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(LyraAbilitySystemComponent)

UE_DEFINE_GAMEPLAY_TAG(TAG_Gameplay_AbilityInputBlocked, "Gameplay.AbilityInputBlocked");
UE_DEFINE_GAMEPLAY_TAG(TAG_AnimTag_AbilityInputBlocked, "AnimTag.Block.Input");

// CVars for AbilitySystem
namespace AbilitySystemCVars
{
	static bool bDebugLocomotionMontageInfo = false;
	FAutoConsoleVariableRef CVarDebugLocomotionMontageInfo(
		TEXT("a.AbilitySystem.DebugLocomotionMontageInfo"),
		bDebugLocomotionMontageInfo,
		TEXT("This enabled to be debug montage info for ability system.\n"),
		ECVF_Default);
}

FString FPredictionMontageInfo::ToString() const
{
	return FString::Printf(TEXT("LocalID:%d, AnimMontage:%s, CurrCharacterRopeStep:%d"), LocalID, AnimMontage != nullptr ? *AnimMontage->GetName() : TEXT("None"), CurrCharacterRopeStep);
}

void ULyraAbilitySystemComponent::CancelAbilitySpec(FGameplayAbilitySpec& Spec, UGameplayAbility* Ignore)
{
	if (Ignore)
	{
		BroadcastAbilityCancelSource(Ignore->GetAssetTags());
	}
	Super::CancelAbilitySpec(Spec, Ignore);
}

void ULyraAbilitySystemComponent::BroadcastAbilityCancelSource(const FGameplayTagContainer& SourceTags)
{
	OnAbilitySourceCancelled.Broadcast(SourceTags);

	if (GetOwnerRole() == ROLE_Authority)
	{
		ClientBroadcastAbilityCancelSource(SourceTags);
	}
	else
	{
		ServerBroadcastAbilityCancelSource(SourceTags);
	}
}

void ULyraAbilitySystemComponent::ClientBroadcastAbilityCancelSource_Implementation(const FGameplayTagContainer& SourceTags)
{
	OnAbilitySourceCancelled.Broadcast(SourceTags);
}

void ULyraAbilitySystemComponent::ServerBroadcastAbilityCancelSource_Implementation(const FGameplayTagContainer& SourceTags)
{
	OnAbilitySourceCancelled.Broadcast(SourceTags);
	ClientBroadcastAbilityCancelSource(SourceTags);
}

ULyraAbilitySystemComponent::ULyraAbilitySystemComponent(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	InputPressedSpecHandles.Reset();
	InputReleasedSpecHandles.Reset();
	InputHeldSpecHandles.Reset();

	FMemory::Memset(ActivationGroupCounts, 0, sizeof(ActivationGroupCounts));
}

void ULyraAbilitySystemComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (ULyraGlobalAbilitySystem* GlobalAbilitySystem = UWorld::GetSubsystem<ULyraGlobalAbilitySystem>(GetWorld()))
	{
		GlobalAbilitySystem->UnregisterASC(this);
	}

	Super::EndPlay(EndPlayReason);
}

void ULyraAbilitySystemComponent::InitAbilityActorInfo(AActor* InOwnerActor, AActor* InAvatarActor)
{
	FGameplayAbilityActorInfo* ActorInfo = AbilityActorInfo.Get();
	check(ActorInfo);
	check(InOwnerActor);

	const bool bHasNewPawnAvatar = Cast<APawn>(InAvatarActor) && (InAvatarActor != ActorInfo->AvatarActor);

	Super::InitAbilityActorInfo(InOwnerActor, InAvatarActor);

	if (bHasNewPawnAvatar)
	{
		// Notify all abilities that a new pawn avatar has been set
		for (const FGameplayAbilitySpec& AbilitySpec : ActivatableAbilities.Items)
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

		// Register with the global system once we actually have a pawn avatar. We wait until this time since some globally-applied effects may require an avatar.
		if (ULyraGlobalAbilitySystem* GlobalAbilitySystem = UWorld::GetSubsystem<ULyraGlobalAbilitySystem>(GetWorld()))
		{
			GlobalAbilitySystem->RegisterASC(this);
		}

		if (ULyraAnimInstance* LyraAnimInst = Cast<ULyraAnimInstance>(ActorInfo->GetAnimInstance()))
		{
			LyraAnimInst->InitializeWithAbilitySystem(this);
		}

		TryActivateAbilitiesOnSpawn();
	}
}

void ULyraAbilitySystemComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	// Fast Arrays don't use push model, but there's no harm in marking them with it.
	// The flag will just be ignored.

	FDoRepLifetimeParams Params;
	Params.bIsPushBased = true;

	DOREPLIFETIME_WITH_PARAMS_FAST(ULyraAbilitySystemComponent, RepLocomotionMontageInfo, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(ULyraAbilitySystemComponent, ReplicatedPredictionMontageInfo, Params);
	

	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
}

void ULyraAbilitySystemComponent::TryActivateAbilitiesOnSpawn()
{
	ABILITYLIST_SCOPE_LOCK();

	InputEventGameplayTags.AddUnique(UNeonGameplayGlobalGameSetting::GetInputTagDash());
	InputEventGameplayTags.AddUnique(UNeonGameplayGlobalGameSetting::GetInputTagObstacleCrossing());
	InputEventGameplayTags.AddUnique(UNeonGameplayGlobalGameSetting::GetInputTagSprint());
	InputEventGameplayTags.AddUnique(UNeonGameplayGlobalGameSetting::GetInputTagDive());
	InputEventGameplayTags.AddUnique(UNeonGameplayGlobalGameSetting::GetInputTagProne());
	InputEventGameplayTags.AddUnique(UNeonGameplayGlobalGameSetting::GetInputTagHeroActionlocostateSpecialRope());
	
	
	for (const FGameplayAbilitySpec& AbilitySpec : ActivatableAbilities.Items)
	{
		if (const ULyraGameplayAbility* LyraAbilityCDO = Cast<ULyraGameplayAbility>(AbilitySpec.Ability))
		{
			LyraAbilityCDO->TryActivateAbilityOnSpawn(AbilityActorInfo.Get(), AbilitySpec);
		}
	}
}


FOnAbilityKeyInputEvent& ULyraAbilitySystemComponent::GetOrCreatInputEventDelegate(const FGameplayTag& KeyTag, EAbilityGenericReplicatedEvent::Type InputEvent)
{
	return KeyInputArray.GetOrCreatInputEventDelegate(KeyTag, InputEvent);
}

void ULyraAbilitySystemComponent::TriggerKeyInputEvent(const FGameplayTag& KeyTag, EAbilityGenericReplicatedEvent::Type InputEvent, const FPredictionKey& PredictionKey)
{
	KeyInputArray.TriggerInputEvent(KeyTag, InputEvent, PredictionKey);
}

void ULyraAbilitySystemComponent::Server_TriggerKeyInputEvent_Implementation(const FGameplayTag& KeyTag, EAbilityGenericReplicatedEvent::Type InputEvent,const FPredictionKey& PredictionKey)
{
	if (PredictionKey.IsLocalClientKey())
	{
		FScopedPredictionWindow NewScopedWindow(this,PredictionKey);
	}
	KeyInputArray.TriggerInputEvent(KeyTag, InputEvent,PredictionKey);
}

void ULyraAbilitySystemComponent::CancelAbilitiesByFunc(TShouldCancelAbilityFunc ShouldCancelFunc, bool bReplicateCancelAbility)
{
	ABILITYLIST_SCOPE_LOCK();
	for (const FGameplayAbilitySpec& AbilitySpec : ActivatableAbilities.Items)
	{
		if (!AbilitySpec.IsActive())
		{
			continue;
		}

		ULyraGameplayAbility* LyraAbilityCDO = Cast<ULyraGameplayAbility>(AbilitySpec.Ability);
		if (!LyraAbilityCDO)
		{
			NEON_UE_LOG(this, LogLyraAbilitySystem, Error, TEXT("CancelAbilitiesByFunc: Non-LyraGameplayAbility %s was Granted to ASC. Skipping."), *AbilitySpec.Ability.GetName());
			continue;
		}

PRAGMA_DISABLE_DEPRECATION_WARNINGS
		ensureMsgf(AbilitySpec.Ability->GetInstancingPolicy() != EGameplayAbilityInstancingPolicy::NonInstanced, TEXT("CancelAbilitiesByFunc: All Abilities should be Instanced (NonInstanced is being deprecated due to usability issues)."));
PRAGMA_ENABLE_DEPRECATION_WARNINGS
			
		// Cancel all the spawned instances.
		TArray<UGameplayAbility*> Instances = AbilitySpec.GetAbilityInstances();
		for (UGameplayAbility* AbilityInstance : Instances)
		{
			ULyraGameplayAbility* LyraAbilityInstance = CastChecked<ULyraGameplayAbility>(AbilityInstance);

			if (ShouldCancelFunc(LyraAbilityInstance, AbilitySpec.Handle))
			{
				if (LyraAbilityInstance->CanBeCanceled())
				{
					LyraAbilityInstance->CancelAbility(AbilitySpec.Handle, AbilityActorInfo.Get(), LyraAbilityInstance->GetCurrentActivationInfo(), bReplicateCancelAbility);
				}
				else
				{
					NEON_UE_LOG(this, LogLyraAbilitySystem, Error, TEXT("CancelAbilitiesByFunc: Can't cancel ability [%s] because CanBeCanceled is false."), *LyraAbilityInstance->GetName());
				}
			}
		}
	}
}

void ULyraAbilitySystemComponent::CancelInputActivatedAbilities(bool bReplicateCancelAbility)
{
	auto ShouldCancelFunc = [this](const ULyraGameplayAbility* LyraAbility, FGameplayAbilitySpecHandle Handle)
	{
		const ELyraAbilityActivationPolicy ActivationPolicy = LyraAbility->GetActivationPolicy();
		return ((ActivationPolicy == ELyraAbilityActivationPolicy::OnInputTriggered) || (ActivationPolicy == ELyraAbilityActivationPolicy::WhileInputActive));
	};

	CancelAbilitiesByFunc(ShouldCancelFunc, bReplicateCancelAbility);
}

void ULyraAbilitySystemComponent::AbilitySpecInputPressed(FGameplayAbilitySpec& Spec)
{
	Super::AbilitySpecInputPressed(Spec);

	// We don't support UGameplayAbility::bReplicateInputDirectly.
	// Use replicated events instead so that the WaitInputPress ability task works.
	if (Spec.IsActive())
	{
PRAGMA_DISABLE_DEPRECATION_WARNINGS
		const UGameplayAbility* Instance = Spec.GetPrimaryInstance();
		FPredictionKey OriginalPredictionKey = Instance ? Instance->GetCurrentActivationInfo().GetActivationPredictionKey() : Spec.ActivationInfo.GetActivationPredictionKey();
PRAGMA_ENABLE_DEPRECATION_WARNINGS

		// Invoke the InputPressed event. This is not replicated here. If someone is listening, they may replicate the InputPressed event to the server.
		InvokeReplicatedEvent(EAbilityGenericReplicatedEvent::InputPressed, Spec.Handle, OriginalPredictionKey);
	}
}

void ULyraAbilitySystemComponent::AbilitySpecInputReleased(FGameplayAbilitySpec& Spec)
{
	Super::AbilitySpecInputReleased(Spec);

	// We don't support UGameplayAbility::bReplicateInputDirectly.
	// Use replicated events instead so that the WaitInputRelease ability task works.
	if (Spec.IsActive())
	{
PRAGMA_DISABLE_DEPRECATION_WARNINGS
		const UGameplayAbility* Instance = Spec.GetPrimaryInstance();
		FPredictionKey OriginalPredictionKey = Instance ? Instance->GetCurrentActivationInfo().GetActivationPredictionKey() : Spec.ActivationInfo.GetActivationPredictionKey();
PRAGMA_ENABLE_DEPRECATION_WARNINGS

		// Invoke the InputReleased event. This is not replicated here. If someone is listening, they may replicate the InputReleased event to the server.
		InvokeReplicatedEvent(EAbilityGenericReplicatedEvent::InputReleased, Spec.Handle, OriginalPredictionKey);
	}
}

void ULyraAbilitySystemComponent::AbilityInputTagPressed(const FGameplayTag& InputTag)
{
	if (InputTag.IsValid())
	{
		OnAbilityInputTagPressed(InputTag);
		
		// LJL1012 GameplayAbilitySpe增加优先级与独占消耗标记
		for (const FGameplayAbilitySpec& AbilitySpec : SortedAbilityItems)
		{
			if (AbilitySpec.Ability && (AbilitySpec.GetDynamicSpecSourceTags().HasTagExact(InputTag)))
			{
				if (HasInputEventGameplayTag(InputTag))
				{
					FInputEventAbility InputEventAbility;
					InputEventAbility.GameplayTag = InputTag;
					InputEventAbility.SpecHandle = AbilitySpec.Handle;
					InputPressedEventGameplayTags.AddUnique(InputEventAbility);
				}
				else
				{
					InputPressedSpecHandles.AddUnique(AbilitySpec.Handle);
					InputHeldSpecHandles.AddUnique(AbilitySpec.Handle);
				}

				// NEON_UE_LOG(this, LogNeonAbilitySystem, Warning, TEXT("ULyraAbilitySystemComponent::AbilityInputTagPressed: %s"), *InputTag.ToString());
				
				// LJL1012 Check exclusive consume
				// if (AbilitySpec.bExclusiveConsume)
				// {
				// 	NEON_UE_LOG(this, LogLyraAbilitySystem, Log, TEXT("Ability %s which trigger by %s is exclusive consume, break loop."), *AbilitySpec.Ability.GetName(), *InputTag.ToString());
				// 	break;
				// }
			}
		}
	}
}

void ULyraAbilitySystemComponent::AbilityInputTagReleased(const FGameplayTag& InputTag)
{
	if (InputTag.IsValid())
	{
		OnAbilityInputTagReleased(InputTag);
		for (const FGameplayAbilitySpec& AbilitySpec : ActivatableAbilities.Items)
		{
			if (AbilitySpec.Ability && (AbilitySpec.GetDynamicSpecSourceTags().HasTagExact(InputTag)))
			{
				InputReleasedSpecHandles.AddUnique(AbilitySpec.Handle);
				InputHeldSpecHandles.Remove(AbilitySpec.Handle);

				AbilityBlockInputHeldSpecHandles.Remove(InputTag);
			}
		}
	}
}

void ULyraAbilitySystemComponent::OnAbilityInputTagPressed(const FGameplayTag& InputTag)
{
	TriggerKeyInputEvent(InputTag, EAbilityGenericReplicatedEvent::Type::InputPressed,{});
}

void ULyraAbilitySystemComponent::OnAbilityInputTagReleased(const FGameplayTag& InputTag)
{
	TriggerKeyInputEvent(InputTag, EAbilityGenericReplicatedEvent::Type::InputReleased,{});
}

void ULyraAbilitySystemComponent::ProcessAbilityInput(float DeltaTime, bool bGamePaused)
{
	if (HasMatchingGameplayTag(TAG_Gameplay_AbilityInputBlocked))
	{
		// TODO: AbilityBlockInputHeldSpecHandles

		ClearAbilityInput();
		return;
	}

	static TArray<FGameplayAbilitySpecHandle> AbilitiesToActivate;
	AbilitiesToActivate.Reset();

	//@TODO: See if we can use FScopedServerAbilityRPCBatcher ScopedRPCBatcher in some of these loops

	//
	// Process all abilities that activate when the input is held.
	//
	for (FGameplayAbilitySpecHandle& SpecHandle : InputHeldSpecHandles)
	{
		if (FGameplayAbilitySpec* AbilitySpec = FindAbilitySpecFromHandle(SpecHandle))
		{
			AbilitySpec->InputHold = true;
			if (AbilitySpec->Ability && !AbilitySpec->IsActive())
			{
				const ULyraGameplayAbility* LyraAbilityCDO = Cast<ULyraGameplayAbility>(AbilitySpec->Ability);
				if (LyraAbilityCDO && LyraAbilityCDO->GetActivationPolicy() == ELyraAbilityActivationPolicy::WhileInputActive)
				{
					AbilitiesToActivate.AddUnique(AbilitySpec->Handle);
				}
			}
		}
	}

	//
	// Process all abilities that had their input pressed this frame.
	//
	for (const FGameplayAbilitySpecHandle& SpecHandle : InputPressedSpecHandles)
	{
		if (FGameplayAbilitySpec* AbilitySpec = FindAbilitySpecFromHandle(SpecHandle))
		{
			if (AbilitySpec->Ability)
			{
				AbilitySpec->InputPressed = true;
				AbilitySpec->InputHold = true;
				if (AbilitySpec->IsActive())
				{
					// Ability is active so pass along the input event.
					AbilitySpecInputPressed(*AbilitySpec);
				}
				else
				{
					const ULyraGameplayAbility* LyraAbilityCDO = Cast<ULyraGameplayAbility>(AbilitySpec->Ability);
					if (LyraAbilityCDO && LyraAbilityCDO->GetActivationPolicy() == ELyraAbilityActivationPolicy::OnInputTriggered)
					{
						AbilitiesToActivate.AddUnique(AbilitySpec->Handle);
					}
				}
			}
		}
	}

	TMap<FGameplayTag, FGameplayAbilitySpecHandle>::TIterator It = AbilityBlockInputHeldSpecHandles.CreateIterator();
	for (;It;++It)
	{
		if (FGameplayAbilitySpec* AbilitySpec = FindAbilitySpecFromHandle(It.Value()))
		{
			if (AbilitySpec->Ability && !AbilitySpec->IsActive())
			{
				const ULyraGameplayAbility* LyraAbilityCDO = Cast<ULyraGameplayAbility>(AbilitySpec->Ability);
				if (LyraAbilityCDO && LyraAbilityCDO->GetActivationPolicy() == ELyraAbilityActivationPolicy::OnInputTriggered)
				{
					AbilitySpec->InputPressed = true;
					AbilitySpec->InputHold = true;
					AbilitiesToActivate.AddUnique(AbilitySpec->Handle);
				}
			}
		}
	}
	

	//
	// Try to activate all the abilities that are from presses and holds.
	// We do it all at once so that held inputs don't activate the ability
	// and then also send a input event to the ability because of the press.
	//
	for (const FGameplayAbilitySpecHandle& AbilitySpecHandle : AbilitiesToActivate)
	{
		// NEON_UE_LOG(this, LogNeonAbilitySystem, Warning, TEXT("ULyraAbilitySystemComponent::AbilitiesToActivate: %s"), *AbilitySpecHandle.ToString());
		TryActivateAbility(AbilitySpecHandle);
	}


	// Try to activate all the abilities that are from presses and holds. use event data;
	for (const FInputEventAbility& InputEventAbility : InputPressedEventGameplayTags)
	{
		// NEON_UE_LOG(this, LogNeonAbilitySystem, Warning, TEXT("ULyraAbilitySystemComponent::AbilitiesToActivate: %s"), *AbilitySpecHandle.ToString());
		HandleInputEventGameplayTag(InputEventAbility);
	}

	//
	// Process all abilities that had their input released this frame.
	//
	for (const FGameplayAbilitySpecHandle& SpecHandle : InputReleasedSpecHandles)
	{
		if (FGameplayAbilitySpec* AbilitySpec = FindAbilitySpecFromHandle(SpecHandle))
		{
			if (AbilitySpec->Ability)
			{
				AbilitySpec->InputPressed = false;
				AbilitySpec->InputRelease = true;
				AbilitySpec->InputHold = false;

				ULyraGameplayAbility* LyraGameplayAbility = Cast<ULyraGameplayAbility>(AbilitySpec->GetPrimaryInstance());
				if (nullptr != LyraGameplayAbility)
				{
					LyraGameplayAbility->OnInputRelease();
				}

				if (AbilitySpec->IsActive())
				{
					// Ability is active so pass along the input event.
					AbilitySpecInputReleased(*AbilitySpec);
				}
			}
		}
	}

	//
	// Clear the cached ability handles.
	//
	InputPressedSpecHandles.Reset();
	InputReleasedSpecHandles.Reset();
	AbilityBlockInputHeldSpecHandles.Reset();
	InputPressedEventGameplayTags.Reset();
}

void ULyraAbilitySystemComponent::ClearAbilityInput()
{
	InputPressedSpecHandles.Reset();
	InputReleasedSpecHandles.Reset();
	InputHeldSpecHandles.Reset();
	InputPressedEventGameplayTags.Reset();
}

bool ULyraAbilitySystemComponent::HasInputEventGameplayTag(FGameplayTag InputTag)
{
	return InputEventGameplayTags.FindByKey(InputTag) != nullptr;
}

void ULyraAbilitySystemComponent::HandleInputEventGameplayTag(FInputEventAbility InputEventAbility)
{
	if (!InputEventAbility.GameplayTag.IsValid())
	{
		return;
	}

	ALyraCharacter* LyraCharacter = Cast<ALyraCharacter>(GetAvatarActor());
	if (nullptr == LyraCharacter)
	{
		return;
	}

	if (InputEventAbility.GameplayTag == UNeonGameplayGlobalGameSetting::GetInputTagDash())
	{
		FGameplayAbilitySpec* AbilitySpec = FindAbilitySpecFromHandle(InputEventAbility.SpecHandle);
		if (nullptr == AbilitySpec->Ability)
		{
			return;
		}
		
		if (AbilitySpec->IsActive())
		{
			return;
		}
		UNeonGameplayAbility_Dash* NeonGameplayAbility_Dash = Cast<UNeonGameplayAbility_Dash>(AbilitySpec->Ability);
		if (nullptr == NeonGameplayAbility_Dash)
		{
			return;
		}

		ULyraCharacterMovementComponent* LyraCharacterMovementComponent = Cast<ULyraCharacterMovementComponent>(LyraCharacter->GetCharacterMovement());
		if (nullptr == LyraCharacterMovementComponent)
		{
			return;
		}

		FVector InFacingDirection = LyraCharacter->GetActorForwardVector();
		FVector InMovementDirection = LyraCharacter->GetRootComponent()->GetForwardVector();
		FVector LastMovementInputVector1 = LyraCharacter->GetLastMovementInputVector();

		FRotator ControlRotation = LyraCharacter->GetControlRotation();
		ControlRotation.Normalize();
		FRotator ActorRotation = LyraCharacter->GetActorRotation();
		ActorRotation.Normalize();

		FVector2D LastMovementInput = LyraCharacter->GetLastInputMove();
		const FVector ForwardDir = FRotationMatrix(FRotator(0.f, ControlRotation.Yaw, 0.f)).GetUnitAxis(EAxis::X);
		const FVector RightDir = FRotationMatrix(FRotator(0.f, ControlRotation.Yaw, 0.f)).GetUnitAxis(EAxis::Y);
		FVector LastMovementInputVector2 = (ForwardDir * LastMovementInput.Y + RightDir * LastMovementInput.X).GetSafeNormal();
		LastMovementInputVector2.Normalize();

		FVector InDir = FVector::ZeroVector;
		if (LastMovementInputVector1.IsNearlyZero(0.0001f))
		{
			LastMovementInputVector1 = InFacingDirection;
		}
		
		if (!LyraCharacterMovementComponent->HasPlayerInput())
		{
			LastMovementInputVector2 = InFacingDirection;
		}

		UAnimMontage* OutAnimMontage = nullptr;
		bool bOutBiasForwardMovement = false;
		NeonGameplayAbility_Dash->SelectDirectionalMontage(InFacingDirection, LastMovementInputVector2, OutAnimMontage, bOutBiasForwardMovement);

		if (LyraCharacterMovementComponent->HasPlayerInput())
		{
			InDir = LastMovementInputVector2;
		}
		else
		{
			InDir = InFacingDirection;
		}

		FGameplayEventData NewEventData;
		FGameplayAbilityTargetDataHandle TargetData = FNeonGameplayAbilityTargetData_Dash::MakeTargetDataHandle(InDir, OutAnimMontage);
		NewEventData.TargetData = TargetData;

		HandleGameplayEvent(UNeonGameplayGlobalGameSetting::GetTriggerTagDash(), &NewEventData);
	}
	else if (InputEventAbility.GameplayTag == UNeonGameplayGlobalGameSetting::GetInputTagSprint())
	{
		FGameplayAbilitySpec* AbilitySpec = FindAbilitySpecFromHandle(InputEventAbility.SpecHandle);
		if (nullptr == AbilitySpec->Ability)
		{
			return;
		}

		if (AbilitySpec->IsActive())
		{
			AbilitySpecInputPressed(*AbilitySpec);
		}
		else
		{
			AbilitySpec->InputPressed = true;
			FGameplayEventData NewEventData;
			HandleGameplayEvent(UNeonGameplayGlobalGameSetting::GetTriggerTagSprint(), &NewEventData);
		}

		FallingCheckObstacleCrossing();
	}
	else if (InputEventAbility.GameplayTag == UNeonGameplayGlobalGameSetting::GetInputTagObstacleCrossing())
	{
		if (!FallingCheckObstacleCrossing())
		{
			// ZLF->TODO: 匍匐状态下空格起身, 目前没有资源, 暂时屏蔽功能
			if (LyraCharacter->GetNeonCharacterState().bProne)
			{
				LyraCharacter->CharacterInputTagEvent.Broadcast(LyraCharacter, InputEventAbility.GameplayTag);
				/*
				FGameplayAbilitySpec* AbilitySpec = this->GetAbilitySpecByInputTag(UNeonGameplayGlobalGameSetting::GetInputTagProne());
				if (nullptr != AbilitySpec->Ability && AbilitySpec->IsActive() && AbilitySpec->GetPrimaryInstance())
				{
					AbilitySpec->GetPrimaryInstance()->K2_CancelAbility();
					return;
				}
				*/
			}
			else
			{
				FGameplayEventData NewEventData;
				HandleGameplayEvent(UNeonGameplayGlobalGameSetting::GetTriggerTagJump(), &NewEventData);
			}
		}
	}
	else if (InputEventAbility.GameplayTag == UNeonGameplayGlobalGameSetting::GetInputTagDive())
	{
		// NEON_UE_LOG(this, LogNeonAbilitySystem, Log, TEXT("ULyraAbilitySystemComponent::HandleInputEventGameplayTag1 InputTag_Dive %lld"), GFrameCounter);
		FGameplayAbilitySpec* AbilitySpec = FindAbilitySpecFromHandle(InputEventAbility.SpecHandle);
		if (nullptr == AbilitySpec->Ability)
		{
			return;
		}

		if (AbilitySpec->IsActive())
		{
			return;
		}

		FNeonGameplayAbilityTargetData_Dive* DiveData = new FNeonGameplayAbilityTargetData_Dive();
		UNeonGameplayAbility_Dive* NeonGameplayAbility_Dive = Cast<UNeonGameplayAbility_Dive>(AbilitySpec->Ability);
		if (nullptr != NeonGameplayAbility_Dive)
		{
			if (!NeonGameplayAbility_Dive->SelectDiveMontage(LyraCharacter, *DiveData))
			{
				NEON_UE_LOG(this, LogNeonAbilitySystem, Warning, TEXT("NeonGameplayAbility_Dive->SelectDiveMontage Failure ......"));
				return;
			}
		}


		FGameplayEventData NewEventData;
		FGameplayAbilityTargetDataHandle TargetData;;
		TargetData.Add(DiveData);
		NewEventData.TargetData = TargetData;

		HandleGameplayEvent(UNeonGameplayGlobalGameSetting::GetTriggerTagDive(), &NewEventData);
	}
	else if (InputEventAbility.GameplayTag == UNeonGameplayGlobalGameSetting::GetInputTagProne())
	{
		// NEON_UE_LOG(this, LogNeonAbilitySystem, Log, TEXT("ULyraAbilitySystemComponent::HandleInputEventGameplayTag1 InputTag_Dive %lld"), GFrameCounter);
		FGameplayAbilitySpec* AbilitySpec = FindAbilitySpecFromHandle(InputEventAbility.SpecHandle);
		if (nullptr == AbilitySpec->Ability)
		{
			return;
		}

		if (AbilitySpec->IsActive())
		{
			CancelAbilityHandle(InputEventAbility.SpecHandle);
		}
		else
		{
			FGameplayEventData NewEventData;
			HandleGameplayEvent(UNeonGameplayGlobalGameSetting::GetTriggerTagProne(), &NewEventData);
		}
	}
	else if (InputEventAbility.GameplayTag == UNeonGameplayGlobalGameSetting::GetInputTagHeroActionlocostateSpecialRope())
	{
		FGameplayAbilitySpec* AbilitySpec = FindAbilitySpecFromHandle(InputEventAbility.SpecHandle);
		if (nullptr == AbilitySpec->Ability)
		{
			return;
		}

		if (AbilitySpec->IsActive())
		{
			return;
		}

		FNeonGameplayAbilityTargetData_Rope* RopeData = new FNeonGameplayAbilityTargetData_Rope();
		UNeonGameplayAbility_Rope* NeonGameplayAbility_Rope = Cast<UNeonGameplayAbility_Rope>(AbilitySpec->GetPrimaryInstance());
		if (nullptr != NeonGameplayAbility_Rope)
		{
			if (!NeonGameplayAbility_Rope->SelectRopeMontage(LyraCharacter, *RopeData))
			{
				NEON_UE_LOG(this, LogNeonAbilitySystem, Warning, TEXT("NeonGameplayAbility_Rope->SelectRopeMontage Failure ......"));
				return;
			}
		}

		FGameplayEventData NewEventData;
		FGameplayAbilityTargetDataHandle TargetData;;
		TargetData.Add(RopeData);
		NewEventData.TargetData = TargetData;

		HandleGameplayEvent(UNeonGameplayGlobalGameSetting::GetTriggerTagHeroActionlocostateSpecialRope(), &NewEventData);
	}
}

void ULyraAbilitySystemComponent::NotifyAbilityActivated(const FGameplayAbilitySpecHandle Handle, UGameplayAbility* Ability)
{
	Super::NotifyAbilityActivated(Handle, Ability);

	if (ULyraGameplayAbility* LyraAbility = Cast<ULyraGameplayAbility>(Ability))
	{
		AddAbilityToActivationGroup(LyraAbility->GetActivationGroup(), LyraAbility);
	}
}

void ULyraAbilitySystemComponent::NotifyAbilityFailed(const FGameplayAbilitySpecHandle Handle, UGameplayAbility* Ability, const FGameplayTagContainer& FailureReason)
{
	Super::NotifyAbilityFailed(Handle, Ability, FailureReason);

	if (APawn* Avatar = Cast<APawn>(GetAvatarActor()))
	{
		if (!Avatar->IsLocallyControlled() && Ability->IsSupportedForNetworking())
		{
			ClientNotifyAbilityFailed(Ability, FailureReason);
			return;
		}
	}

	HandleAbilityFailed(Ability, FailureReason);
}

void ULyraAbilitySystemComponent::NotifyAbilityEnded(FGameplayAbilitySpecHandle Handle, UGameplayAbility* Ability, bool bWasCancelled)
{
	Super::NotifyAbilityEnded(Handle, Ability, bWasCancelled);

	if (ULyraGameplayAbility* LyraAbility = Cast<ULyraGameplayAbility>(Ability))
	{
		RemoveAbilityFromActivationGroup(LyraAbility->GetActivationGroup(), LyraAbility);
	}
}

void ULyraAbilitySystemComponent::ApplyAbilityBlockAndCancelTags(const FGameplayTagContainer& AbilityTags, UGameplayAbility* RequestingAbility, bool bEnableBlockTags, const FGameplayTagContainer& BlockTags, bool bExecuteCancelTags, const FGameplayTagContainer& CancelTags)
{
	FGameplayTagContainer ModifiedBlockTags = BlockTags;
	FGameplayTagContainer ModifiedCancelTags = CancelTags;

	if (TagRelationshipMapping)
	{
		// Use the mapping to expand the ability tags into block and cancel tag
		TagRelationshipMapping->GetAbilityTagsToBlockAndCancel(AbilityTags, &ModifiedBlockTags, &ModifiedCancelTags);
	}

	Super::ApplyAbilityBlockAndCancelTags(AbilityTags, RequestingAbility, bEnableBlockTags, ModifiedBlockTags, bExecuteCancelTags, ModifiedCancelTags);

	//@TODO: Apply any special logic like blocking input or movement
}
\

void ULyraAbilitySystemComponent::HandleChangeAbilityCanBeCanceled(const FGameplayTagContainer& AbilityTags, UGameplayAbility* RequestingAbility, bool bCanBeCanceled)
{
	Super::HandleChangeAbilityCanBeCanceled(AbilityTags, RequestingAbility, bCanBeCanceled);

	//@TODO: Apply any special logic like blocking input or movement
}

void ULyraAbilitySystemComponent::GetAdditionalActivationTagRequirements(const FGameplayTagContainer& AbilityTags, FGameplayTagContainer& OutActivationRequired, FGameplayTagContainer& OutActivationBlocked) const
{
	if (TagRelationshipMapping)
	{
		TagRelationshipMapping->GetRequiredAndBlockedActivationTags(AbilityTags, &OutActivationRequired, &OutActivationBlocked);
	}
}

void ULyraAbilitySystemComponent::SetTagRelationshipMapping(ULyraAbilityTagRelationshipMapping* NewMapping)
{
	TagRelationshipMapping = NewMapping;
}

void ULyraAbilitySystemComponent::ClientNotifyAbilityFailed_Implementation(const UGameplayAbility* Ability, const FGameplayTagContainer& FailureReason)
{
	HandleAbilityFailed(Ability, FailureReason);
}

void ULyraAbilitySystemComponent::HandleAbilityFailed(const UGameplayAbility* Ability, const FGameplayTagContainer& FailureReason)
{
	//NEON_UE_LOG(this, LogLyraAbilitySystem, Warning, TEXT("Ability %s failed to activate (tags: %s)"), *GetPathNameSafe(Ability), *FailureReason.ToString());

	if (const ULyraGameplayAbility* LyraAbility = Cast<const ULyraGameplayAbility>(Ability))
	{
		LyraAbility->OnAbilityFailedToActivate(FailureReason);
	}	
}

bool ULyraAbilitySystemComponent::IsActivationGroupBlocked(ELyraAbilityActivationGroup Group) const
{
	bool bBlocked = false;

	switch (Group)
	{
	case ELyraAbilityActivationGroup::Independent:
		// Independent abilities are never blocked.
		bBlocked = false;
		break;

	case ELyraAbilityActivationGroup::Exclusive_Replaceable:
	case ELyraAbilityActivationGroup::Exclusive_Blocking:
		// Exclusive abilities can activate if nothing is blocking.
		bBlocked = (ActivationGroupCounts[(uint8)ELyraAbilityActivationGroup::Exclusive_Blocking] > 0);
		break;

	default:
		checkf(false, TEXT("IsActivationGroupBlocked: Invalid ActivationGroup [%d]\n"), (uint8)Group);
		break;
	}

	return bBlocked;
}

void ULyraAbilitySystemComponent::AddAbilityToActivationGroup(ELyraAbilityActivationGroup Group, ULyraGameplayAbility* LyraAbility)
{
	check(LyraAbility);
	check(ActivationGroupCounts[(uint8)Group] < INT32_MAX);

	ActivationGroupCounts[(uint8)Group]++;

	const bool bReplicateCancelAbility = false;

	switch (Group)
	{
	case ELyraAbilityActivationGroup::Independent:
		// Independent abilities do not cancel any other abilities.
		break;

	case ELyraAbilityActivationGroup::Exclusive_Replaceable:
	case ELyraAbilityActivationGroup::Exclusive_Blocking:
		CancelActivationGroupAbilities(ELyraAbilityActivationGroup::Exclusive_Replaceable, LyraAbility, bReplicateCancelAbility);
		break;

	default:
		checkf(false, TEXT("AddAbilityToActivationGroup: Invalid ActivationGroup [%d]\n"), (uint8)Group);
		break;
	}

	const int32 ExclusiveCount = ActivationGroupCounts[(uint8)ELyraAbilityActivationGroup::Exclusive_Replaceable] + ActivationGroupCounts[(uint8)ELyraAbilityActivationGroup::Exclusive_Blocking];
	if (!ensure(ExclusiveCount <= 1))
	{
		NEON_UE_LOG(this, LogLyraAbilitySystem, Error, TEXT("AddAbilityToActivationGroup: Multiple exclusive abilities are running."));
	}
}

void ULyraAbilitySystemComponent::RemoveAbilityFromActivationGroup(ELyraAbilityActivationGroup Group, ULyraGameplayAbility* LyraAbility)
{
	check(LyraAbility);
	check(ActivationGroupCounts[(uint8)Group] > 0);

	ActivationGroupCounts[(uint8)Group]--;
}

void ULyraAbilitySystemComponent::CancelActivationGroupAbilities(ELyraAbilityActivationGroup Group, ULyraGameplayAbility* IgnoreLyraAbility, bool bReplicateCancelAbility)
{
	auto ShouldCancelFunc = [this, Group, IgnoreLyraAbility](const ULyraGameplayAbility* LyraAbility, FGameplayAbilitySpecHandle Handle)
	{
		return ((LyraAbility->GetActivationGroup() == Group) && (LyraAbility != IgnoreLyraAbility));
	};

	CancelAbilitiesByFunc(ShouldCancelFunc, bReplicateCancelAbility);
}

void ULyraAbilitySystemComponent::AddDynamicTagGameplayEffect(const FGameplayTag& Tag)
{
	const TSubclassOf<UGameplayEffect> DynamicTagGE = UNeonAssetManager::GetSubclass(ULyraGameData::Get().DynamicTagGameplayEffect);
	if (!DynamicTagGE)
	{
		NEON_UE_LOG(this, LogLyraAbilitySystem, Warning, TEXT("AddDynamicTagGameplayEffect: Unable to find DynamicTagGameplayEffect [%s]."), *ULyraGameData::Get().DynamicTagGameplayEffect.GetAssetName());
		return;
	}

	const FGameplayEffectSpecHandle SpecHandle = MakeOutgoingSpec(DynamicTagGE, 1.0f, MakeEffectContext());
	FGameplayEffectSpec* Spec = SpecHandle.Data.Get();

	if (!Spec)
	{
		NEON_UE_LOG(this, LogLyraAbilitySystem, Warning, TEXT("AddDynamicTagGameplayEffect: Unable to make outgoing spec for [%s]."), *GetNameSafe(DynamicTagGE));
		return;
	}

	Spec->DynamicGrantedTags.AddTag(Tag);

	ApplyGameplayEffectSpecToSelf(*Spec);
}

void ULyraAbilitySystemComponent::RemoveDynamicTagGameplayEffect(const FGameplayTag& Tag)
{
	const TSubclassOf<UGameplayEffect> DynamicTagGE = UNeonAssetManager::GetSubclass(ULyraGameData::Get().DynamicTagGameplayEffect);
	if (!DynamicTagGE)
	{
		NEON_UE_LOG(this, LogLyraAbilitySystem, Warning, TEXT("RemoveDynamicTagGameplayEffect: Unable to find gameplay effect [%s]."), *ULyraGameData::Get().DynamicTagGameplayEffect.GetAssetName());
		return;
	}

	FGameplayEffectQuery Query = FGameplayEffectQuery::MakeQuery_MatchAnyOwningTags(FGameplayTagContainer(Tag));
	Query.EffectDefinition = DynamicTagGE;

	RemoveActiveEffects(Query);
}

void ULyraAbilitySystemComponent::GetAbilityTargetData(const FGameplayAbilitySpecHandle AbilityHandle, FGameplayAbilityActivationInfo ActivationInfo, FGameplayAbilityTargetDataHandle& OutTargetDataHandle)
{
	TSharedPtr<FAbilityReplicatedDataCache> ReplicatedData = AbilityTargetDataMap.Find(FGameplayAbilitySpecHandleAndPredictionKey(AbilityHandle, ActivationInfo.GetActivationPredictionKey()));
	if (ReplicatedData.IsValid())
	{
		OutTargetDataHandle = ReplicatedData->TargetData;
	}
}

//Function extension start add by [liuxinghun]
bool ULyraAbilitySystemComponent::ActivateAbilityByTags(const FGameplayTagContainer AbilityTags, ULyraGameplayAbility*& ActivatedAbility, const bool bAllowRemoteActivation)
{
	TArray<FGameplayAbilitySpec*> AbilitiesToActivate;
	GetActivatableGameplayAbilitySpecsByAllMatchingTags(AbilityTags, AbilitiesToActivate);

	const uint32 Count = AbilitiesToActivate.Num();

	if (Count == 0)
	{
		NEON_UE_LOG(this, LogLyraAbilitySystem, Warning, TEXT("ULyraAbilitySystemComponent::ActivateAbilityByTags No matching Ability for %s"), *AbilityTags.ToStringSimple());
		return false;
	}

	const FGameplayAbilitySpec* Spec = AbilitiesToActivate[FMath::RandRange(0, Count - 1)];

	// actually trigger the ability
	const bool bSuccess = TryActivateAbility(Spec->Handle, bAllowRemoteActivation);

	TArray<UGameplayAbility*> ActiveAbilities = GetActiveAbilitiesByTags(AbilityTags);
	if (ActiveAbilities.Num() == 0)
	{
		NEON_UE_LOG(this, LogLyraAbilitySystem, Warning, TEXT("ULyraAbilitySystemComponent::ActivateAbilityByTags Couldn't get back active abilities with tags %s"), *AbilityTags.ToStringSimple());
	}

	if (bSuccess && ActiveAbilities.Num() > 0)
	{
		ULyraGameplayAbility* LyraAbility = Cast<ULyraGameplayAbility>(ActiveAbilities[0]);
		if (LyraAbility)
		{
			ActivatedAbility = LyraAbility;
		}
	}

	return bSuccess;
}

TArray<UGameplayAbility*> ULyraAbilitySystemComponent::GetActiveAbilitiesByTags(const FGameplayTagContainer GameplayTagContainer) const
{
	TArray<UGameplayAbility*> ActiveAbilities;
	TArray<FGameplayAbilitySpec*> MatchingGameplayAbilities;
	GetActivatableGameplayAbilitySpecsByAllMatchingTags(GameplayTagContainer, MatchingGameplayAbilities, false);

	// Iterate the list of all ability specs
	for (const FGameplayAbilitySpec* Spec : MatchingGameplayAbilities)
	{
		// Iterate all instances on this ability spec
		TArray<UGameplayAbility*> AbilityInstances = Spec->GetAbilityInstances();

		for (UGameplayAbility* ActiveAbility : AbilityInstances)
		{
			if (ActiveAbility->IsActive())
			{
				ActiveAbilities.Add(ActiveAbility);
			}
		}
	}

	return ActiveAbilities;;
}

bool ULyraAbilitySystemComponent::ActivateAbilityByClass(const TSubclassOf<UGameplayAbility> AbilityClass, ULyraGameplayAbility*& ActivatedAbility, const bool bAllowRemoteActivation)
{
	if (!AbilityClass)
	{
		return false;
	}

	const bool bSuccess = TryActivateAbilityByClass(AbilityClass, bAllowRemoteActivation);

	TArray<UGameplayAbility*> ActiveAbilities = GetActiveAbilitiesByClass(AbilityClass);
	if (ActiveAbilities.Num() == 0)
	{
		NEON_UE_LOG(this, LogLyraAbilitySystem, Verbose, TEXT("ULyraAbilitySystemComponent::ActivateAbilityByClass Couldn't get back active abilities with Class %s. Won't be able to return ActivatedAbility instance."), *AbilityClass->GetName());
	}

	if (bSuccess && ActiveAbilities.Num() > 0)
	{
		ULyraGameplayAbility* LyraAbility = Cast<ULyraGameplayAbility>(ActiveAbilities[0]);
		if (LyraAbility)
		{
			ActivatedAbility = LyraAbility;
		}
	}

	return bSuccess;
}

TArray<UGameplayAbility*> ULyraAbilitySystemComponent::GetActiveAbilitiesByClass(TSubclassOf<UGameplayAbility> AbilityToSearch) const
{
	TArray<FGameplayAbilitySpec> Specs = GetActivatableAbilities();
	TArray<struct FGameplayAbilitySpec*> MatchingGameplayAbilities;
	TArray<UGameplayAbility*> ActiveAbilities;

	// First, search for matching Abilities for this class
	for (const FGameplayAbilitySpec& Spec : Specs)
	{
		if (Spec.Ability && Spec.Ability->GetClass()->IsChildOf(AbilityToSearch))
		{
			MatchingGameplayAbilities.Add(const_cast<FGameplayAbilitySpec*>(&Spec));
		}
	}

	// Iterate the list of all ability specs
	for (const FGameplayAbilitySpec* Spec : MatchingGameplayAbilities)
	{
		// Iterate all instances on this ability spec, which can include instance per execution abilities
		TArray<UGameplayAbility*> AbilityInstances = Spec->GetAbilityInstances();

		for (UGameplayAbility* ActiveAbility : AbilityInstances)
		{
			if (ActiveAbility->IsActive())
			{
				ActiveAbilities.Add(ActiveAbility);
			}
		}
	}

	return ActiveAbilities;
}

//Function extension end


void ULyraAbilitySystemComponent::ReduceCooldownWithMatchingTag(const FGameplayTag AbilityTag, const FGameplayTag CooldownTag, const float ReductionValue, EGameplayCooldownReductionType ReductionType)
{
	if (ReductionValue <= 0.0f) return;

	const UNeonGameplayGlobalGameSetting* GlobalSettings = GetDefault<UNeonGameplayGlobalGameSetting>();
	if (!GlobalSettings) return;

	FGameplayTagContainer CooldownEffectTags;
	CooldownEffectTags.AddTag(AbilityTag);
	CooldownEffectTags.AddTag(GlobalSettings->EffectTag_Cooldown);

	// 获取该GA的冷却GE
	const TArray<FActiveGameplayEffectHandle> ActiveHandles = GetActiveEffectsWithAllTags(CooldownEffectTags);
	if (ActiveHandles.IsEmpty()) return;

	const FActiveGameplayEffectHandle& ActiveHandle = ActiveHandles[0];
	if (!ActiveHandle.IsValid()) return;

	const FActiveGameplayEffect* ActiveEffect = GetActiveGameplayEffect(ActiveHandle);
	const float Duration = ActiveEffect->GetDuration();
	const float RemainingDuration = ActiveEffect->GetTimeRemaining(GetWorld()->GetTimeSeconds());

	// 计算要减少的时间
	float ReductionSeconds = 0.f;
	switch (ReductionType)
	{
	case EGameplayCooldownReductionType::AbsoluteSeconds:
		ReductionSeconds = ReductionValue;
		break;
	case EGameplayCooldownReductionType::PercentOfTotal:
		ReductionSeconds = Duration * ReductionValue;
		break;
	case EGameplayCooldownReductionType::PercentOfRemaining:
		ReductionSeconds = RemainingDuration * ReductionValue;
		break;
	default:
		break;
	}

	// 只在服务器修改
	if (UNeonBlueprintFunctionLibrary::IsDedicatedServerOrStandalone(this))
	{
		ActiveGameplayEffects.ModifyActiveEffectStartTime(ActiveHandle, -ReductionSeconds);
	}
	
	if (UNeonBlueprintFunctionLibrary::IsClientOrStandalone(this))
	{
		// 客户端通知冷却时间减少
		if (UGameplayMessageSubsystem::HasInstance(this))
		{
			// 已冷却时间
			float ElapsedTime = Duration - RemainingDuration + ReductionSeconds;
			UGameplayMessageSubsystem& MessageSubsystem = UGameplayMessageSubsystem::Get(this);
			// 冷却事件(UI监听)
			FLyraInteractionDurationMessage DurationMessage;
			DurationMessage.Duration = Duration;
			DurationMessage.ElapsedTime = ElapsedTime;
			MessageSubsystem.BroadcastMessage(CooldownTag, DurationMessage);
		}
	}
}

bool ULyraAbilitySystemComponent::BP_IsAnimatingAbility(UGameplayAbility* Ability) const
{
	return IsAnimatingAbility(Ability);
}

void ULyraAbilitySystemComponent::BP_StopMontageIfCurrent(const UAnimMontage* Montage, float OverrideBlendOutTime)
{
	if (Montage == LocalAnimMontageInfo.AnimMontage)
	{
		CurrentMontageStop(OverrideBlendOutTime);
	}
}

UAnimMontage* ULyraAbilitySystemComponent::BP_GetCurrentMontage() const
{
	return GetCurrentMontage();
}

#if 1 // Virtual Animation Skills
void ULyraAbilitySystemComponent::OnRep_ReplicatedLocomotionMontage()
{
	if (AbilitySystemCVars::bDebugLocomotionMontageInfo)
	{
		NEON_UE_LOG(this, LogLyraAbilitySystem, Warning, TEXT("%llu, %hs, Role: %s, Montage: %s")
			, GFrameCounter, __FUNCTION__, *UEnum::GetValueAsString(GetOwnerRole()), *GetRepLocomotionMontageInfo().ToString());
	}

	if (AbilityActorInfo->IsLocallyControlled())
	{
		return;
	}

	// Play the skill params
	if (RepLocomotionMontageInfo.IsStopped)
	{
		StopSkillMontage(LocallyLocomotionMontageInfo.LocalID);
	}
	else
	{
		PlaySkillMontage(GetRepLocomotionMontageInfo());
	}
}

void ULyraAbilitySystemComponent::SetRepLocomotionMontageInfo(const FLocomotionMontageReplicatedInfo& InData)
{
	GetRepLocomotionMontageInfo_Mutable() = InData;
}

FLocomotionMontageReplicatedInfo& ULyraAbilitySystemComponent::GetRepLocomotionMontageInfo_Mutable()
{
	MARK_PROPERTY_DIRTY_FROM_NAME(ULyraAbilitySystemComponent, RepLocomotionMontageInfo, this);
	return RepLocomotionMontageInfo;
}

UAnimMontage* ULyraAbilitySystemComponent::PlaySkillMontage(const FLocomotionMontageReplicatedInfo& InMontageInfo)
{
	if (InMontageInfo.LocalID == LocallyLocomotionMontageInfo.LocalID){
		return LocallyLocomotionMontageInfo.AnimMontage;
	}
	
	if (InMontageInfo.LocalID < LocallyLocomotionMontageInfo.LocalID)
	{
		NEON_UE_LOG(this, LogLyraAbilitySystem, Warning, TEXT("ULyraAbilitySystemComponent::PlaySkillMontage, Verify Failed, Role: %s, NewID: %d, OldID: %d"),
			*UEnum::GetValueAsString(GetOwnerRole()), InMontageInfo.LocalID, LocallyLocomotionMontageInfo.LocalID);
		//return nullptr;
	}

	// Check the animation instance is valid
	UAnimInstance* theAnimInstance = AbilityActorInfo->GetAnimInstance();
	if (theAnimInstance == nullptr)
	{
		NEON_UE_LOG(this, LogLyraAbilitySystem, Warning, TEXT("ULyraAbilitySystemComponent::PlaySkillMontage, Invalid animation instance"));
		return nullptr;
	}

	// Check the dynamic montage is valid
	UAnimMontage* thePlayMontage = UVMM_MontageLibrary::CreateSlotAnimationAsDynamicMontage(theAnimInstance, InMontageInfo);
	if (thePlayMontage == nullptr)
	{
		NEON_UE_LOG(this, LogLyraAbilitySystem, Warning, TEXT("ULyraAbilitySystemComponent::PlaySkillMontage, Invalid Montage"));
		return nullptr;
	}

	if (UBlendProfile* theBlendInProfile = thePlayMontage->GetSkeleton()->GetBlendProfile(TEXT("LocomotionBlend")))
	{
		thePlayMontage->BlendProfileIn = theBlendInProfile;
		thePlayMontage->BlendProfileOut = theBlendInProfile;
	}

	AActor* LocalAvatarActor = GetAvatarActor_Direct();
	LocallyLocomotionMontageInfo = InMontageInfo;
	LocallyLocomotionMontageInfo.AnimMontage = thePlayMontage;
	
	// Play the montage
	const float theMontageDuration = theAnimInstance->Montage_Play(thePlayMontage, InMontageInfo.PlayRate, EMontagePlayReturnType::MontageLength, InMontageInfo.bRepPosition ? InMontageInfo.Position : 0.f);
	
	if (const FLocomotionParams* Params = InMontageInfo.GetLocomotionParams())
	{
		if (UNeonCharacterMovementComponentBase* MovementComp =
			Cast<UNeonCharacterMovementComponentBase>(AbilityActorInfo->MovementComponent))
		{
			if (Params->LocomotionStatus == ELocomotionStatus::JUMPSTART)
			{
				MovementComp->InitializeJumpMontage(thePlayMontage);
			}
		}

		for (const auto& ParamsStruct : Params->CustomParams)
		{
			if (const auto* CustomParam = ParamsStruct.GetPtr<FLocomotionCustomParamBase>())
			{
				FAnimNotifyEventReference EventReference(nullptr, this);
				CustomParam->Notify(theAnimInstance);
			}
		}
	}
	
	// Check the montage play duration is valid
	if (theMontageDuration <= 0.f)
	{
		LocallyLocomotionMontageInfo = FLocomotionMontageReplicatedInfo();
		return nullptr;
	}		
	
	if (LocalAvatarActor)
	{
		if (LocalAvatarActor->GetLocalRole() == ROLE_SimulatedProxy 
			|| (LocalAvatarActor->GetNetMode() == NM_ListenServer && LocalAvatarActor->GetRemoteRole() == ROLE_AutonomousProxy))
		{
			if (const FLocomotionParams* Params = InMontageInfo.GetLocomotionParams())
			{
				if (Params->LocomotionStatus == ELocomotionStatus::TRANSITION || Params->LocomotionStatus == ELocomotionStatus::GAITTRANSITION)
				{
					// Revert the before animation layer weight
					if (UVMM_AnimInstance* theCustomAnimInstance = Cast<UVMM_AnimInstance>(theAnimInstance))
					{
						if (theCustomAnimInstance->GetLocomotionData() != InMontageInfo.FutureDataAsset)
						{
							// ===== 添加AnimLayerWeight调用栈跟踪日志 =====
							NEON_UE_LOG(theCustomAnimInstance->CharacterOwner, LogNeonHeroVmmAnimLayer, Verbose, TEXT("模拟代理过渡/步态切换, 旧数据:%s -> 新数据:%s, 将调用SetLocomotionData (已注释LerpAnimLayerWeight(0))"),
								*theCustomAnimInstance->GetLocomotionData()->GetName(),
								*GetNameSafe(InMontageInfo.FutureDataAsset));
							// ===== 添加AnimLayerWeight调用栈跟踪日志结束 =====
							
							theCustomAnimInstance->SetLocomotionData(InMontageInfo.FutureDataAsset);
						}
					}
				}
				else if (InMontageInfo.FutureDataAsset)
				{
					if (UVMM_AnimInstance* theCustomAnimInstance = Cast<UVMM_AnimInstance>(theAnimInstance))
					{
						if (theCustomAnimInstance->GetLocomotionData() != InMontageInfo.FutureDataAsset)
						{
							// ===== 添加AnimLayerWeight调用栈跟踪日志 =====
							NEON_UE_LOG(theCustomAnimInstance->CharacterOwner, LogNeonHeroVmmAnimLayer, Verbose, TEXT("模拟代理普通状态, 旧数据:%s -> 新数据:%s, 将调用SetLocomotionData (已注释LerpAnimLayerWeight(1))"),
								*theCustomAnimInstance->GetLocomotionData()->GetName(),
								*GetNameSafe(InMontageInfo.FutureDataAsset));
							// ===== 添加AnimLayerWeight调用栈跟踪日志结束 =====
							
							theCustomAnimInstance->SetLocomotionData(InMontageInfo.FutureDataAsset);
						}
					}
				}
			}
		}
	}

	if (AbilitySystemCVars::bDebugLocomotionMontageInfo)
	{
		NEON_UE_LOG(this, LogLyraAbilitySystem, Warning, TEXT("ULyraAbilitySystemComponent::PlaySkillMontage, %s"), *GetNameSafe(thePlayMontage));
		NEON_UE_LOG(this, LogLyraAbilitySystem, Warning, TEXT("%llu, %hs, Role: %s, RemoteRole: %s, Owner: %s, Montage: %s"), GFrameCounter, __FUNCTION__
			, *UEnum::GetValueAsString(LocalAvatarActor ? LocalAvatarActor->GetLocalRole() : ROLE_None)
			, *UEnum::GetValueAsString(LocalAvatarActor ? LocalAvatarActor->GetRemoteRole() : ROLE_None)
			, *GetNameSafe(GetOwner())
			, *InMontageInfo.ToString());
	}

	if (FAnimMontageInstance* MontageIns = UVMM_MontageLibrary::GetMontageInstance(theAnimInstance, thePlayMontage))
	{
		if (AbilityActorInfo.IsValid())
		{
			if (UCharacterMovementComponent* MovementComponent = Cast<UCharacterMovementComponent>(AbilityActorInfo->MovementComponent))
			{
				if (MovementComponent->bUseVirtualRootMotion)
				{
					MontageIns->SetEnableVirtualRootMotion(true);
				}
				if (IsOwnerActorAuthoritative() && InMontageInfo.TargetMovementMode != MOVE_None)
				{
					MovementComponent->SetMovementMode(static_cast<EMovementMode>(InMontageInfo.TargetMovementMode));
				}
			}
		}

		if (InMontageInfo.IgnoreMotionBlend)
		{
			MontageIns->SetEnableMotionWeightBlend(false);
		}
	}

#if 1
	// 	if (InAnimatingAbility)
	// 	{
	// 		InAnimatingAbility->SetCurrentMontage(NewAnimMontage);
	// 	}

	// Replicate to non owners
	if (IsOwnerActorAuthoritative())
	{
		RepLocomotionMontageInfo = InMontageInfo;
		MARK_PROPERTY_DIRTY_FROM_NAME(ULyraAbilitySystemComponent, RepLocomotionMontageInfo, this);
		ForceAvatarReplication();
	}
	else if (AbilityActorInfo->IsLocallyControlled())
	{
		ServerPlaySkillMontage(InMontageInfo);
	}
#endif

	// Return result
	return thePlayMontage;
}

void ULyraAbilitySystemComponent::StopSkillMontage(int32 LocalID)
{
	// Stop the montage
	if (LocallyLocomotionMontageInfo.LocalID == LocalID)
	{
		UVMM_MontageLibrary::MontageStop(AbilityActorInfo.IsValid() ? AbilityActorInfo->GetAnimInstance() : nullptr, LocallyLocomotionMontageInfo.AnimMontage);
	}

	// Replicate to non owners
	if (IsOwnerActorAuthoritative())
	{
		if (RepLocomotionMontageInfo.LocalID == LocalID)
		{
			RepLocomotionMontageInfo.IsStopped = true;
			MARK_PROPERTY_DIRTY_FROM_NAME(ULyraAbilitySystemComponent, RepLocomotionMontageInfo, this);
			ForceAvatarReplication();
		}
	}
	else if (AbilityActorInfo->IsLocallyControlled())
	{
		ServerStopSkillMontage(LocalID);
	}
}

void ULyraAbilitySystemComponent::ServerPlaySkillMontage_Implementation(FLocomotionMontageReplicatedInfo InSkillMontageInfo)
{
	PlaySkillMontage(InSkillMontageInfo);
}

bool ULyraAbilitySystemComponent::ServerPlaySkillMontage_Validate(FLocomotionMontageReplicatedInfo InSkillMontageInfo)
{
	return true;
}

void ULyraAbilitySystemComponent::ServerStopSkillMontage_Implementation(uint32 LocalID)
{
	StopSkillMontage(LocalID);
}

bool ULyraAbilitySystemComponent::ServerStopSkillMontage_Validate(uint32 LocalID)
{
	return true;
}

UAnimMontage* ULyraAbilitySystemComponent::GetSkillMontage() const
{
	return RepLocomotionMontageInfo.AnimMontage;
}

#endif // Virtual Animation Skills


FGameplayAbilitySpec* ULyraAbilitySystemComponent::GetAbilitySpecByInputTag(const FGameplayTag& InputTag)
{
	for (FGameplayAbilitySpec& AbilitySpec : ActivatableAbilities.Items)
	{
		if (AbilitySpec.Ability && (AbilitySpec.GetDynamicSpecSourceTags().HasTagExact(InputTag)))
		{
			return &AbilitySpec;
		}
	}
	return nullptr;
}


#pragma region Prediction
void ULyraAbilitySystemComponent::OnRep_ReplicatedPredictionMontageInfo()
{
	//NEON_UE_LOG(this, LogLyraAbilitySystem, Warning, TEXT("%d, %hs, Role: %s, Montage: %s"), GFrameCounter, __FUNCTION__, *UEnum::GetValueAsString(GetOwnerRole()), *GetRepLocomotionMontageInfo().ToString());
	if (AbilityActorInfo->IsLocallyControlled())
	{
		return;
	}

	if (UNeonGameplayGlobalGameSetting::IsEnableDebugNeonASC())
	{
		NEON_UE_LOG(this, LogLyraAbilitySystem, Log, TEXT("PredictionMontageInfo->OnRep_Replicated%llu, %hs, Role: %s, Montage: %s"),
			GFrameCounter, __FUNCTION__, *UEnum::GetValueAsString(GetOwnerRole()), *GetReplicatedPredictionMontageInfo().ToString());
	}

	// Play the skill params
	if (ReplicatedPredictionMontageInfo.bStopped)
	{
		StopPredictionMontage(LocallyPredictionMontageInfo.LocalID);
	}
	else
	{
		PlayPredictionMontage(GetReplicatedPredictionMontageInfo());
	}
}

void ULyraAbilitySystemComponent::SetReplicatedPredictionMontageInfo(const FPredictionMontageInfo& InData)
{
	GetReplicatedPredictionMontageInfo_Mutable() = InData;
}

FPredictionMontageInfo& ULyraAbilitySystemComponent::GetReplicatedPredictionMontageInfo_Mutable()
{
	MARK_PROPERTY_DIRTY_FROM_NAME(ULyraAbilitySystemComponent, ReplicatedPredictionMontageInfo, this);
	return ReplicatedPredictionMontageInfo;
}

UAnimMontage* ULyraAbilitySystemComponent::PlayPredictionMontage(const FPredictionMontageInfo& InMontageInfo)
{
	if (InMontageInfo.LocalID == LocallyPredictionMontageInfo.LocalID)
	{
		NEON_UE_LOG(this, LogLyraAbilitySystem, Warning, TEXT("ULyraAbilitySystemComponent::PlayPredictionMontage, InMontageInfo.LocalID == LocallyPredictionMontageInfo.LocalID, LocalID:%d"), InMontageInfo.LocalID);

		return LocallyPredictionMontageInfo.AnimMontage;
	}

	if (InMontageInfo.LocalID < LocallyPredictionMontageInfo.LocalID)
	{
		NEON_UE_LOG(this, LogLyraAbilitySystem, Warning, TEXT("ULyraAbilitySystemComponent::PlayPredictionMontage, Verify Failed, Role: %s, NewID: %d, OldID: %d"),
			*UEnum::GetValueAsString(GetOwnerRole()), InMontageInfo.LocalID, LocallyPredictionMontageInfo.LocalID);
		//return nullptr;
	}

	// Check the animation instance is valid
	UAnimInstance* theAnimInstance = AbilityActorInfo->GetAnimInstance();
	if (theAnimInstance == nullptr)
	{
		NEON_UE_LOG(this, LogLyraAbilitySystem, Warning, TEXT("ULyraAbilitySystemComponent::PlayPredictionMontage, Invalid animation instance"));
		return nullptr;
	}

	UAnimMontage* thePlayMontage = InMontageInfo.AnimMontage;
	if (nullptr == thePlayMontage)
	{
		NEON_UE_LOG(this, LogLyraAbilitySystem, Warning, TEXT("ULyraAbilitySystemComponent::PlayPredictionMontage, Invalid Montage"));
		return nullptr;;
	}

	if (InMontageInfo.BlendTime >= 0.f && !InMontageInfo.bIgnoreMotionBlend)
	{
		thePlayMontage->BlendIn.SetBlendTime(InMontageInfo.BlendTime);
	}

	ALyraCharacter* LyraCharacter = Cast<ALyraCharacter>(GetAvatarActor_Direct());
	if (nullptr == LyraCharacter)
	{
		NEON_UE_LOG(this, LogLyraAbilitySystem, Warning, TEXT("ULyraAbilitySystemComponent::PlayPredictionMontage, LyraCharacter == nullptr!"));
		return nullptr;
	}

	if (nullptr != LyraCharacter)
	{
		if (InMontageInfo.GaitGameplayTag.IsValid())
		{
			LyraCharacter->SetGait4GameplayTag(InMontageInfo.GaitGameplayTag);
		}

		if (InMontageInfo.RotationModeGameplayTag.IsValid())
		{
			LyraCharacter->SetRotationMode4GameplayTag(InMontageInfo.RotationModeGameplayTag);
		}

		if (InMontageInfo.StanceGameplayTag.IsValid())
		{
			LyraCharacter->SetStance4GameplayTag(InMontageInfo.StanceGameplayTag);
		}
	}

	LocallyPredictionMontageInfo = InMontageInfo;
	LocallyPredictionMontageInfo.AnimMontage = thePlayMontage;

	// 
	if (nullptr != GetWorld() && GetWorld()->GetNetMode() == NM_DedicatedServer)
	{
		if (InMontageInfo.bNetStopAll)
		{
			LyraCharacter->StopAllMontage();
		}
	}

	if (UNeonGameplayGlobalGameSetting::IsEnableDebugNeonASC())
	{
		NEON_UE_LOG(this, LogLyraAbilitySystem, Log, TEXT("PlayPredictionMontage->LocalPlay%llu, %hs, Role: %s, Montage: %s"), 
			GFrameCounter, __FUNCTION__, *UEnum::GetValueAsString(GetOwnerRole()), *GetReplicatedPredictionMontageInfo().ToString());
	}

	// @muchen:
	// 使用预测 Tags 更新 LocomotionData
	if (LyraCharacter)
	{
		// 转换动画实例类型
		if (UVMM_AnimInstance* theCustomAnimInstance = Cast<UVMM_AnimInstance>(theAnimInstance))
		{
			// 构建预测 Tag 容器，主要包含 Desired Tags
			FGameplayTagContainer PredictedTags;
			LyraCharacter->GetAbilitySystemComponent()->GetOwnedGameplayTags(PredictedTags);

			// 移除旧的互斥 Tags，添加新的 Desired Tags
			if (InMontageInfo.GaitGameplayTag.IsValid())
			{
				TArray<FGameplayTag> GaitTags = LyraCharacter->GetGaitGameplayTags();
				for (const FGameplayTag& Tag : GaitTags)
				{
					PredictedTags.RemoveTag(Tag);
				}
				PredictedTags.AddTag(InMontageInfo.GaitGameplayTag);
			}

			if (InMontageInfo.RotationModeGameplayTag.IsValid())
			{
				TArray<FGameplayTag> RotationModeTags = LyraCharacter->GetRotationModeGameplayTags();
				for (const FGameplayTag& Tag : RotationModeTags)
				{
					PredictedTags.RemoveTag(Tag);
				}
				PredictedTags.AddTag(InMontageInfo.RotationModeGameplayTag);
			}

			if (InMontageInfo.StanceGameplayTag.IsValid())
			{
				TArray<FGameplayTag> StanceTags = LyraCharacter->GetStanceGameplayTags();
				for (const FGameplayTag& Tag : StanceTags)
				{
					PredictedTags.RemoveTag(Tag);
				}
				PredictedTags.AddTag(InMontageInfo.StanceGameplayTag);
			}

			// 使用预测版本更新 LocomotionData
			NEON_UE_LOG(LyraCharacter, LogNeonHeroVmmAnimLayer, Verbose, 
				TEXT("使用预测Tags更新LocomotionData - 预测Tags:%s"),
				*PredictedTags.ToStringSimple());

			theCustomAnimInstance->UpdateLocomotionDataWithPredictedTags(PredictedTags);

			NEON_UE_LOG(LyraCharacter, LogNeonHeroVmmAnimLayer, Verbose, 
				TEXT("UpdateLocomotionData完成 - LocomotionData:%s"),
				*GetNameSafe(theCustomAnimInstance->GetLocomotionData()));
		}
	}

	// Play the montage
	const float theMontageDuration = theAnimInstance->Montage_Play(thePlayMontage, InMontageInfo.PlayRate, EMontagePlayReturnType::MontageLength, InMontageInfo.Position);
	// Check the montage play duration is valid
	if (theMontageDuration <= 0.f)
	{
		LocallyPredictionMontageInfo = FPredictionMontageInfo();
		return nullptr;
	}

	if (UCharacterMovementComponent* MovementComponent = Cast<UCharacterMovementComponent>(LyraCharacter->GetCharacterMovement()))
	{
		if (FAnimMontageInstance* MontageIns = UVMM_MontageLibrary::GetMontageInstance(theAnimInstance, thePlayMontage))
		{
			if (MovementComponent->bUseVirtualRootMotion)
			{
				MontageIns->SetEnableVirtualRootMotion(true);
			}
		}
	}

	// Replicate to non owners
	if (IsOwnerActorAuthoritative())
	{
		ReplicatedPredictionMontageInfo = InMontageInfo;
		MARK_PROPERTY_DIRTY_FROM_NAME(ULyraAbilitySystemComponent, ReplicatedPredictionMontageInfo, this);

		if (UNeonGameplayGlobalGameSetting::IsEnableDebugNeonASC())
		{
			NEON_UE_LOG(this, LogLyraAbilitySystem, Log, TEXT("PredictionMontage->Mark%llu, %hs, Role: %s, Montage: %s"),
				GFrameCounter, __FUNCTION__, *UEnum::GetValueAsString(GetOwnerRole()), *GetReplicatedPredictionMontageInfo().ToString());
		}

		ForceAvatarReplication();
	}
	else if (AbilityActorInfo->IsLocallyControlled())
	{
		if (UNeonGameplayGlobalGameSetting::IsEnableDebugNeonASC())
		{
			NEON_UE_LOG(this, LogLyraAbilitySystem, Log, TEXT("PredictionMontage->ServerPlay%llu, %hs, Role: %s, Montage: %s"),
				GFrameCounter, __FUNCTION__, *UEnum::GetValueAsString(GetOwnerRole()), *GetReplicatedPredictionMontageInfo().ToString());
		}

		ServerPlayPredictionMontage(InMontageInfo);
	}
	// Return result
	return thePlayMontage;
}

void ULyraAbilitySystemComponent::StopPredictionMontage(int32 LocalID)
{
	// Stop the montage
	if (LocallyPredictionMontageInfo.LocalID == LocalID)
	{
		UVMM_MontageLibrary::MontageStop(AbilityActorInfo.IsValid() ? AbilityActorInfo->GetAnimInstance() : nullptr, LocallyPredictionMontageInfo.AnimMontage);
	}

	// Replicate to non owners
	if (IsOwnerActorAuthoritative())
	{
		if (ReplicatedPredictionMontageInfo.LocalID == LocalID)
		{
			ReplicatedPredictionMontageInfo.bStopped = true;
			MARK_PROPERTY_DIRTY_FROM_NAME(ULyraAbilitySystemComponent, ReplicatedPredictionMontageInfo, this);
			ForceAvatarReplication();
		}
	}
	else if (AbilityActorInfo->IsLocallyControlled())
	{
		ServerStopPredictionMontage(LocalID);
	}
}

void ULyraAbilitySystemComponent::ServerPlayPredictionMontage_Implementation(FPredictionMontageInfo InPredictionMontageInfo)
{
	PlayPredictionMontage(InPredictionMontageInfo);
}

void ULyraAbilitySystemComponent::ServerStopPredictionMontage_Implementation(uint32 LocalID)
{
	StopPredictionMontage(LocalID);
}

UAnimMontage* ULyraAbilitySystemComponent::GetPredictionMontage() const
{
	return ReplicatedPredictionMontageInfo.AnimMontage;
}

#pragma endregion


bool ULyraAbilitySystemComponent::FallingCheckObstacleCrossing(bool bClient)
{
	if (!bClient)
	{
		if (nullptr != GetWorld() && GetWorld()->GetNetMode() == NM_DedicatedServer)
		{
			return false;
		}
	}

	ALyraCharacter* LyraCharacter = Cast<ALyraCharacter>(GetAvatarActor());
	if (nullptr == LyraCharacter)
	{
		return false;
	}

	FGameplayAbilitySpec ObstacleCrossingGameplayAbilitySpec;
	bool bFindAbilitySpec = false;
	for (FGameplayAbilitySpec& Spec : ActivatableAbilities.Items)
	{
		if (Spec.Ability && (Spec.GetDynamicSpecSourceTags().HasTagExact(UNeonGameplayGlobalGameSetting::GetInputTagObstacleCrossing())))
		{
			ObstacleCrossingGameplayAbilitySpec = Spec;
			bFindAbilitySpec = true;
			break;
		}
	}

	if (!bFindAbilitySpec || ObstacleCrossingGameplayAbilitySpec.IsActive())
	{
		return false;
	}

	FNeonGameplayAbilityTargetData_ObstacleCrossingFullInfo ObstacleCrossingFullInfo;
	ObstacleCrossingFullInfo.bResult = false;

	UNeonGameplayAbility_ObstacleCrossing* NeonGameplayAbility_ObstacleCrossing = Cast<UNeonGameplayAbility_ObstacleCrossing>(ObstacleCrossingGameplayAbilitySpec.Ability);
	if (nullptr != NeonGameplayAbility_ObstacleCrossing)
	{
		NeonGameplayAbility_ObstacleCrossing->CheckObstacleCrossing(LyraCharacter, ObstacleCrossingFullInfo);


		if (ObstacleCrossingFullInfo.bResult)
		{
			FGameplayEventData NewEventData;
			FGameplayAbilityTargetDataHandle TargetData;

			FNeonGameplayAbilityTargetData_ObstacleCrossing* AbilityTargetData_ObstacleCrossing = new FNeonGameplayAbilityTargetData_ObstacleCrossing();
			AbilityTargetData_ObstacleCrossing->ActorLocation = ObstacleCrossingFullInfo.ActorLocation;
			AbilityTargetData_ObstacleCrossing->ActorRotator = ObstacleCrossingFullInfo.ActorRotation.Vector();
			AbilityTargetData_ObstacleCrossing->ObstacleCrossingType = ObstacleCrossingFullInfo.ObstacleCrossingType;
			AbilityTargetData_ObstacleCrossing->NeonCharacterState = ObstacleCrossingFullInfo.NeonCharacterState;
			AbilityTargetData_ObstacleCrossing->FootType = ObstacleCrossingFullInfo.FootType;
			AbilityTargetData_ObstacleCrossing->ObstacleActor = ObstacleCrossingFullInfo.ObstacleActor;
			AbilityTargetData_ObstacleCrossing->ObstacleComponent = ObstacleCrossingFullInfo.ObstacleComponent;
			AbilityTargetData_ObstacleCrossing->ObstacleTargetUp = ObstacleCrossingFullInfo.ObstacleTargetUpOffset;
			AbilityTargetData_ObstacleCrossing->ObstacleTargetDown = ObstacleCrossingFullInfo.ObstacleTargetDown;
			AbilityTargetData_ObstacleCrossing->ObstacleTargetGround = ObstacleCrossingFullInfo.ObstacleTargetGround;
			AbilityTargetData_ObstacleCrossing->ObstacleRotation = ObstacleCrossingFullInfo.ObstacleRotation;
			AbilityTargetData_ObstacleCrossing->ObstacleHeight = ObstacleCrossingFullInfo.ObstacleHeight;
			AbilityTargetData_ObstacleCrossing->ObstacleDepth = ObstacleCrossingFullInfo.ObstacleDepth;
			AbilityTargetData_ObstacleCrossing->Dist2DToObstacle = ObstacleCrossingFullInfo.Dist2DToObstacle;

			TargetData.Add(AbilityTargetData_ObstacleCrossing);
			NewEventData.TargetData = TargetData;
			bool bRet = HandleGameplayEvent(UNeonGameplayGlobalGameSetting::GetTriggerTagObstacleCrossing(), &NewEventData) > 0;
			return bRet;
		}
		return false;
	}
	else
	{
		return false;
	}

}
