
// Copyright Epic Games, Inc. All Rights Reserved.

#include "LyraHeroComponent.h"
#include "Components/GameFrameworkComponentDelegates.h"
#include "Logging/MessageLog.h"
#include "LyraLogChannels.h"
#include "EnhancedInputSubsystems.h"
#include "Player/LyraPlayerController.h"
#include "Player/LyraPlayerState.h"
#include "Player/LyraLocalPlayer.h"
#include "Character/LyraPawnExtensionComponent.h"
#include "Character/LyraPawnData.h"
#include "Character/LyraCharacter.h"
#include "AbilitySystem/LyraAbilitySystemComponent.h"
#include "AbilitySystem/TargetData/NeonGameplayAbilityTargetData_Input.h"
#include "AbilitySystem/TargetData/NeonGameplayAbilityTargetData_LookMouseOrStick.h"
#include "Input/LyraInputConfig.h"
#include "Input/LyraInputComponent.h"
#include "Camera/LyraCameraComponent.h"
#include "LyraGameplayTags.h"
#include "Components/GameFrameworkComponentManager.h"
#include "Camera/LyraCameraMode.h"
#include "UserSettings/EnhancedInputUserSettings.h"
#include "InputMappingContext.h"
#include "CharacterComponent/Camera/NeonCameraDataComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "InputAction.h"
#include "LyraCharacterMovementComponent.h"
#include "AbilitySystem/Abilities/NeonSkillGameplayAbilityBase.h"
#include "Base/Components/NeonCharacterMovementComponentBase.h"
#include "Camera/CameraManager/NeonPlayerCameraManager.h"
#include "Kismet/KismetMathLibrary.h"
#include "RootMotion/VMM_Library.h"
#include "Tools/NeonBlueprintFunctionLibrary.h"
#include "Tools/NeonGameplayGlobalGameSetting.h"
#include "Tools/BugReport/NeonBugReportFunctionLibrary.h"
#include "Tools/MonsterInfoReport/NeonMonsterInfoReportFunctionLibrary.h"
#include "Tools/NeonLogSetting.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(LyraHeroComponent)

#if WITH_EDITOR
#include "Misc/UObjectToken.h"
#endif	// WITH_EDITOR

namespace LyraHero
{
	static const float LookYawRate = 300.0f;
	static const float LookPitchRate = 165.0f;
};

const FName ULyraHeroComponent::NAME_BindInputsNow("BindInputsNow");
const FName ULyraHeroComponent::NAME_ActorFeatureName("Hero");

ULyraHeroComponent::ULyraHeroComponent(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	bReadyToBindInputs = false;
}

void ULyraHeroComponent::OnRegister()
{
	Super::OnRegister();

	if (!GetPawn<APawn>())
	{
		UE_LOG(LogLyra, Error, TEXT("[ULyraHeroComponent::OnRegister] This component has been added to a blueprint whose base class is not a Pawn. To use this component, it MUST be placed on a Pawn Blueprint."));

#if WITH_EDITOR
		if (GIsEditor)
		{
			static const FText Message = NSLOCTEXT("LyraHeroComponent", "NotOnPawnError", "has been added to a blueprint whose base class is not a Pawn. To use this component, it MUST be placed on a Pawn Blueprint. This will cause a crash if you PIE!");
			static const FName HeroMessageLogName = TEXT("LyraHeroComponent");
			
			FMessageLog(HeroMessageLogName).Error()
				->AddToken(FUObjectToken::Create(this, FText::FromString(GetNameSafe(this))))
				->AddToken(FTextToken::Create(Message));
				
			FMessageLog(HeroMessageLogName).Open();
		}
#endif
	}
	else
	{
		// Register with the init state system early, this will only work if this is a game world
		RegisterInitStateFeature();
	}
}

bool ULyraHeroComponent::CanChangeInitState(UGameFrameworkComponentManager* Manager, FGameplayTag CurrentState, FGameplayTag DesiredState) const
{
	check(Manager);

	APawn* Pawn = GetPawn<APawn>();

	if (!CurrentState.IsValid() && DesiredState == LyraGameplayTags::InitState_Spawned)
	{
		// As long as we have a real pawn, let us transition
		if (Pawn)
		{
			return true;
		}
	}
	else if (CurrentState == LyraGameplayTags::InitState_Spawned && DesiredState == LyraGameplayTags::InitState_DataAvailable)
	{
		// The player state is required.
		if (!GetPlayerState<ALyraPlayerState>())
		{
			return false;
		}

		// If we're authority or autonomous, we need to wait for a controller with registered ownership of the player state.
		if (Pawn->GetLocalRole() != ROLE_SimulatedProxy)
		{
			AController* Controller = GetController<AController>();

			const bool bHasControllerPairedWithPS = (Controller != nullptr) && \
				(Controller->PlayerState != nullptr) && \
				(Controller->PlayerState->GetOwner() == Controller);

			if (!bHasControllerPairedWithPS)
			{
				return false;
			}
		}

		const bool bIsLocallyControlled = Pawn->IsLocallyControlled();
		const bool bIsBot = Pawn->IsBotControlled();

		if (bIsLocallyControlled && !bIsBot)
		{
			ALyraPlayerController* LyraPC = GetController<ALyraPlayerController>();

			// The input component and local player is required when locally controlled.
			if (!Pawn->InputComponent || !LyraPC || !LyraPC->GetLocalPlayer())
			{
				return false;
			}
		}

		return true;
	}
	else if (CurrentState == LyraGameplayTags::InitState_DataAvailable && DesiredState == LyraGameplayTags::InitState_DataInitialized)
	{
		// Wait for player state and extension component
		ALyraPlayerState* LyraPS = GetPlayerState<ALyraPlayerState>();

		return LyraPS && Manager->HasFeatureReachedInitState(Pawn, ULyraPawnExtensionComponent::NAME_ActorFeatureName, LyraGameplayTags::InitState_DataInitialized);
	}
	else if (CurrentState == LyraGameplayTags::InitState_DataInitialized && DesiredState == LyraGameplayTags::InitState_GameplayReady)
	{
		// TODO add ability initialization checks?
		return true;
	}

	return false;
}

void ULyraHeroComponent::HandleChangeInitState(UGameFrameworkComponentManager* Manager, FGameplayTag CurrentState, FGameplayTag DesiredState)
{
	if (CurrentState == LyraGameplayTags::InitState_DataAvailable && DesiredState == LyraGameplayTags::InitState_DataInitialized)
	{
		ALyraCharacter* Pawn = GetPawn<ALyraCharacter>();
		const ULyraPawnData* PawnData = nullptr;

		if (ULyraPawnExtensionComponent* PawnExtComp = ULyraPawnExtensionComponent::FindPawnExtensionComponent(Pawn))
		{
			PawnData = PawnExtComp->GetPawnData<ULyraPawnData>();

			// The player state holds the persistent data for this player (state that persists across deaths and multiple pawns).
			// The ability system component and attribute sets live on the player state.
			PawnExtComp->InitializeAbilitySystem(Pawn->GetLyraAbilitySystemComponent(), Pawn);
		}

		if (ALyraPlayerController* LyraPC = GetController<ALyraPlayerController>())
		{
			if (Pawn->InputComponent != nullptr)
			{
				InitializePlayerInput(Pawn->InputComponent);
			}
		}
		
	}
}

void ULyraHeroComponent::OnActorInitStateChanged(const FActorInitStateChangedParams& Params)
{
	if (Params.FeatureName == ULyraPawnExtensionComponent::NAME_ActorFeatureName)
	{
		if (Params.FeatureState == LyraGameplayTags::InitState_DataInitialized)
		{
			// If the extension component says all all other components are initialized, try to progress to next state
			CheckDefaultInitialization();
		}
	}
}

void ULyraHeroComponent::CheckDefaultInitialization()
{
	static const TArray<FGameplayTag> StateChain = { LyraGameplayTags::InitState_Spawned, LyraGameplayTags::InitState_DataAvailable, LyraGameplayTags::InitState_DataInitialized, LyraGameplayTags::InitState_GameplayReady };

	// This will try to progress from spawned (which is only set in BeginPlay) through the data initialization stages until it gets to gameplay ready
	ContinueInitStateChain(StateChain);
}

void ULyraHeroComponent::BeginPlay()
{
	Super::BeginPlay();

	// Listen for when the pawn extension component changes init state
	BindOnActorInitStateChanged(ULyraPawnExtensionComponent::NAME_ActorFeatureName, FGameplayTag(), false);

	// Notifies that we are done spawning, then try the rest of initialization
	ensure(TryToChangeInitState(LyraGameplayTags::InitState_Spawned));
	CheckDefaultInitialization();
}

void ULyraHeroComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	UnregisterInitStateFeature();

	Super::EndPlay(EndPlayReason);
}

void ULyraHeroComponent::InitializePlayerInput(UInputComponent* PlayerInputComponent)
{
	check(PlayerInputComponent);

	const APawn* Pawn = GetPawn<APawn>();
	if (!Pawn)
	{
		return;
	}

	const APlayerController* PC = GetController<APlayerController>();
	check(PC);

	const ULyraLocalPlayer* LP = Cast<ULyraLocalPlayer>(PC->GetLocalPlayer());
	check(LP);

	UEnhancedInputLocalPlayerSubsystem* Subsystem = LP->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>();
	check(Subsystem);

	Subsystem->ClearAllMappings();

	if (const ULyraPawnExtensionComponent* PawnExtComp = ULyraPawnExtensionComponent::FindPawnExtensionComponent(Pawn))
	{
		if (const ULyraPawnData* PawnData = PawnExtComp->GetPawnData<ULyraPawnData>())
		{
			if (const ULyraInputConfig* InputConfig = PawnData->InputConfig)
			{
				for (const FInputMappingContextAndPriority& Mapping : DefaultInputMappings)
				{
					if (UInputMappingContext* IMC = Mapping.InputMapping.Get())
					{
						if (Mapping.bRegisterWithSettings)
						{
							if (UEnhancedInputUserSettings* Settings = Subsystem->GetUserSettings())
							{
								Settings->RegisterInputMappingContext(IMC);
							}
							
							FModifyContextOptions Options = {};
							Options.bIgnoreAllPressedKeysUntilRelease = false;
							// Actually add the config to the local player							
							Subsystem->AddMappingContext(IMC, Mapping.Priority, Options);
						}
					}
				}

				// The Lyra Input Component has some additional functions to map Gameplay Tags to an Input Action.
				// If you want this functionality but still want to change your input component class, make it a subclass
				// of the ULyraInputComponent or modify this component accordingly.
				ULyraInputComponent* LyraIC = Cast<ULyraInputComponent>(PlayerInputComponent);
				if (ensureMsgf(LyraIC, TEXT("Unexpected Input Component class! The Gameplay Abilities will not be bound to their inputs. Change the input component to ULyraInputComponent or a subclass of it.")))
				{
					// Add the key mappings that may have been set by the player
					LyraIC->AddInputMappings(InputConfig, Subsystem);

					// This is where we actually bind and input action to a gameplay tag, which means that Gameplay Ability Blueprints will
					// be triggered directly by these input actions Triggered events. 
					TArray<uint32> BindHandles;
					LyraIC->BindAllAbilityActions(InputConfig, this, &ThisClass::Input_AbilityInputTagTriggered, &ThisClass::Input_AbilityInputTagStarted,
						&ThisClass::Input_AbilityInputTagOngoing, &ThisClass::Input_AbilityInputTagCanceled, &ThisClass::Input_AbilityInputTagCompleted, /*out*/ BindHandles);

					LyraIC->BindNativeActionEx(InputConfig, UNeonGameplayGlobalGameSetting::GetInputTagHeroActionlocostateGroundedMove(),  /*LyraGameplayTags::InputTag_Move,*/ ETriggerEvent::Triggered, this, &ThisClass::Input_MoveEx, /*bLogIfNotFound=*/ false);
					LyraIC->BindNativeActionEx(InputConfig, UNeonGameplayGlobalGameSetting::GetInputTagHeroActionlocostateGroundedMove(),  /*LyraGameplayTags::InputTag_Move,*/ ETriggerEvent::Completed, this, &ThisClass::Input_MoveEx, /*bLogIfNotFound=*/ false);
					
					LyraIC->BindNativeActionEx(InputConfig, UNeonGameplayGlobalGameSetting::GetInputTagHeroCommonLookMouse(), /*LyraGameplayTags::InputTag_Look_Mouse,*/ ETriggerEvent::Triggered, this, &ThisClass::Input_LookMouseOrStickEx, /*bLogIfNotFound=*/ false);
					LyraIC->BindNativeActionEx(InputConfig, UNeonGameplayGlobalGameSetting::GetInputTagHeroCommonLookStick(), /*LyraGameplayTags::InputTag_Look_Stick,*/ ETriggerEvent::Triggered, this, &ThisClass::Input_LookMouseOrStickEx, /*bLogIfNotFound=*/ false);

					LyraIC->BindNativeActionEx(InputConfig, LyraGameplayTags::InputTag_GM_GMPanel, ETriggerEvent::Triggered, this, &ThisClass::Input_GMPanel, /*bLogIfNotFound=*/ false);

					#if !UE_BUILD_SHIPPING || ENABLE_GM_IN_SHIPPING
					LyraIC->BindNativeActionEx(InputConfig, LyraGameplayTags::InputTag_DataReport_MonsterInfoReport, ETriggerEvent::Triggered, this, &ThisClass::Input_MonsterInfoReportWithLog, /*bLogIfNotFound=*/ false);
					
					LyraIC->BindNativeActionEx(InputConfig, LyraGameplayTags::InputTag_DataReport_BugReport, ETriggerEvent::Started, this, &ThisClass::Input_BugReport, /*bLogIfNotFound=*/ false);
					#endif
					
				}
			}
		}
	}

	if (!bReadyToBindInputs)
	{
		bReadyToBindInputs = true;
	}

	UGameFrameworkComponentManager::SendGameFrameworkComponentExtensionEvent(const_cast<APlayerController*>(PC), NAME_BindInputsNow);
	UGameFrameworkComponentManager::SendGameFrameworkComponentExtensionEvent(const_cast<APawn*>(Pawn), NAME_BindInputsNow);

	// 第一次PossessedBy的时候会走这里, 在上面ClearAllMappings, 所以需要在这里添加自己的IMC
	if (ALyraCharacter* LyraCharacter = GetPawn<ALyraCharacter>())
	{
		LyraCharacter->CharacterStandEvent.AddDynamic(this, &ThisClass::OnCharacterStandEvent);
		LyraCharacter->OnInputInitialized.Broadcast();
	}
}

void ULyraHeroComponent::AddAdditionalInputConfig(const ULyraInputConfig* InputConfig)
{
	TArray<uint32> BindHandles;

	const APawn* Pawn = GetPawn<APawn>();
	if (!Pawn)
	{
		return;
	}
	
	const APlayerController* PC = GetController<APlayerController>();
	check(PC);

	const ULocalPlayer* LP = PC->GetLocalPlayer();
	check(LP);

	UEnhancedInputLocalPlayerSubsystem* Subsystem = LP->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>();
	check(Subsystem);

	if (const ULyraPawnExtensionComponent* PawnExtComp = ULyraPawnExtensionComponent::FindPawnExtensionComponent(Pawn))
	{
		ULyraInputComponent* LyraIC = Pawn->FindComponentByClass<ULyraInputComponent>();
		if (ensureMsgf(LyraIC, TEXT("Unexpected Input Component class! The Gameplay Abilities will not be bound to their inputs. Change the input component to ULyraInputComponent or a subclass of it.")))
		{
			LyraIC->BindAllAbilityActions(InputConfig, this, &ThisClass::Input_AbilityInputTagTriggered, &ThisClass::Input_AbilityInputTagStarted,
				&ThisClass::Input_AbilityInputTagOngoing, &ThisClass::Input_AbilityInputTagCanceled, &ThisClass::Input_AbilityInputTagCompleted, /*out*/ BindHandles);
		}
	}
}

void ULyraHeroComponent::RemoveAdditionalInputConfig(const ULyraInputConfig* InputConfig)
{
	//@TODO: Implement me!
}

bool ULyraHeroComponent::IsReadyToBindInputs() const
{
	return bReadyToBindInputs;
}

void ULyraHeroComponent::Input_MoveEx(const FInputActionInstance& InputActionInstance, FGameplayTag InputTag)
{
	if (bDebug)
	{
		NEON_UE_LOG(this, LogLyra, Log, TEXT("Input_MoveEx, GFrameCounter:%lld, TriggerEvent:%d, XY:(%f,%f)"), GFrameCounter, InputActionInstance.GetTriggerEvent(), InputActionInstance.GetValue().Get<FVector2D>().X, InputActionInstance.GetValue().Get<FVector2D>().Y);
	}
	
	APawn* Pawn = GetPawn<APawn>();
	if (nullptr == Pawn)
	{
		return;
	}

	ULyraPawnExtensionComponent* PawnExtComp = ULyraPawnExtensionComponent::FindPawnExtensionComponent(Pawn);
	if (nullptr == PawnExtComp)
	{
		return;
	}

	ULyraAbilitySystemComponent* LyraASC = PawnExtComp->GetLyraAbilitySystemComponent();
	if (nullptr == LyraASC)
	{
		return;
	}

	ALyraCharacter* LyraCharacter = Cast<ALyraCharacter>(Pawn);
	if (nullptr == LyraCharacter)
	{
		return;
	}

	FVector2D Value = InputActionInstance.GetValue().Get<FVector2D>();
	if (auto MovementComponent = Cast<UNeonCharacterMovementComponentBase>(LyraCharacter->GetCharacterMovement()))
	{
		
		if (InputActionInstance.GetTriggerEvent() == ETriggerEvent::Completed)
		{
			Value.X = 0.f;
			Value.Y = 0.f;

			// 没有输入打断冲刺
			{
				LyraCharacter->bInputPressSprint = false;
				for (const FGameplayAbilitySpec& AbilitySpec : LyraASC->GetActivatableAbilities())
				{
					if (AbilitySpec.Ability && (AbilitySpec.GetDynamicSpecSourceTags().HasTagExact(LyraCharacter->InputTagSprint)))
					{
						if (AbilitySpec.IsActive())
						{
							if (ULyraGameplayAbility* LyraGameplayAbility = Cast<ULyraGameplayAbility>(AbilitySpec.GetPrimaryInstance()))
							{
								LyraGameplayAbility->K2_EndAbility();
							}
						}
					}
				}
			}
		}
		LyraCharacter->SetLastInputMove(Value);
		MovementComponent->SetMovementInput(!Value.IsNearlyZero());
	}

	FGameplayEventData NewEventData;
	FGameplayAbilityTargetDataHandle TargetData = FNeonGameplayAbilityTargetData_Input::MakeTargetDataHandle(
		FVector(Value.X, Value.Y, 0.f), InputActionInstance.GetValue().GetValueType(), InputActionInstance.GetTriggerEvent() == ETriggerEvent::Completed);
	NewEventData.TargetData = TargetData;
	LyraASC->HandleGameplayEvent(UNeonGameplayGlobalGameSetting::GetTriggerTagMove(), &NewEventData);
}

void ULyraHeroComponent::Input_LookMouseOrStickEx(const FInputActionInstance& InputActionInstance, FGameplayTag InputTag)
{
	APawn* Pawn = GetPawn<APawn>();
	if (nullptr == Pawn)
	{
		return;
	}

	ULyraPawnExtensionComponent* PawnExtComp = ULyraPawnExtensionComponent::FindPawnExtensionComponent(Pawn);
	if (nullptr == PawnExtComp)
	{
		return;
	}

	ULyraAbilitySystemComponent* LyraASC = PawnExtComp->GetLyraAbilitySystemComponent();
	if (nullptr == LyraASC)
	{
		return;
	}

	ALyraCharacter* LyraCharacter = Cast<ALyraCharacter>(Pawn);
	if (nullptr == LyraCharacter)
	{
		return;
	}

	FGameplayEventData NewEventData;
	FGameplayAbilityTargetDataHandle TargetData = FNeonGameplayAbilityTargetData_LookMouseOrStick::MakeTargetDataHandle(InputActionInstance.GetValue().Get<FVector>(), InputActionInstance.GetValue().GetValueType());
	NewEventData.TargetData = TargetData;
	LyraASC->HandleGameplayEvent(UNeonGameplayGlobalGameSetting::GetTriggerTagLookMouseOrStick(), &NewEventData);
}

void ULyraHeroComponent::Input_AbilityInputTagTriggered(const FInputActionInstance& InputActionInstance, FGameplayTag InputTag)
{
	const APawn* Pawn = GetPawn<APawn>();
	if (nullptr == Pawn)
	{
		return;
	}

	const ULyraPawnExtensionComponent* PawnExtComp = ULyraPawnExtensionComponent::FindPawnExtensionComponent(Pawn);
	if (nullptr == PawnExtComp)
	{
		return;
	}

	ULyraAbilitySystemComponent* LyraASC = PawnExtComp->GetLyraAbilitySystemComponent();
	if (nullptr == LyraASC)
	{
		return;
	}

	//begin: (Sprint Special Handling)
	if (ALyraCharacter* LyraCharacter = GetPawn<ALyraCharacter>())
	{
		if (LyraCharacter->InputTagSprint == InputTag)
		{
			if (LyraCharacter->bHoldSprint)
			{
				if (InputActionSprintHold && InputActionInstance.GetSourceAction() == InputActionSprintHold)
				{
					if (InputActionInstance.GetValue().GetValueType() == EInputActionValueType::Boolean)
					{
						if (InputActionInstance.GetValue().GetMagnitude() > 0.f)
						{
							LyraASC->AbilityInputTagPressed(InputTag);
						}
					}
					else
					{
						LyraASC->AbilityInputTagPressed(InputTag);
					}
				}
			}
			else
			{
				int i = 0;
				if (InputActionSprintPress && InputActionInstance.GetSourceAction() == InputActionSprintPress)
				{
					for (const FGameplayAbilitySpec& AbilitySpec : LyraASC->GetActivatableAbilities())
					{
						if (AbilitySpec.Ability && (AbilitySpec.GetDynamicSpecSourceTags().HasTagExact(InputTag)))
						{
							// NEON_UE_LOG(this, LogLyra, Warning, TEXT("Input_AbilityInputTagTriggered::InputTag:"), *InputTag.ToString());
							if (ULyraGameplayAbility* LyraGameplayAbility = Cast<ULyraGameplayAbility>(AbilitySpec.GetPrimaryInstance()))
							{
								if (AbilitySpec.IsActive())
								{
									LyraCharacter->bInputPressSprint = false;
									LyraGameplayAbility->K2_EndAbility();
									++i;
								}
								else
								{
									if (LyraASC->TryActivateAbility(AbilitySpec.Handle))
									{
										LyraCharacter->bInputPressSprint = true;
									}
									++i;
								}
							}

							
						}
					}
					if (i > 1)
					{
						NEON_UE_LOG(this, LogLyra, Log, TEXT("Input_AbilityInputTagTriggered::bHoldSprint = false, GA_Sprint Num = %d"), i);
					}
				}
			}
			return;
		}
	}
	//end: (Sprint Special Handling)

	if (InputActionInstance.GetValue().GetValueType() == EInputActionValueType::Boolean)
	{
		if (InputActionInstance.GetValue().GetMagnitude() > 0.f)
		{
			LyraASC->AbilityInputTagPressed(InputTag);
		}
	}
	else
	{
		LyraASC->AbilityInputTagPressed(InputTag);
	}

	// 预输入:监听空格按键事件
	if (InputTag == UNeonGameplayGlobalGameSetting::GetInputTagObstacleCrossing())
	{
		for (const FGameplayAbilitySpec& Spec : LyraASC->GetActivatableAbilities())
		{
			if (Spec.IsActive())
			{
				// 是否是技能GA
				if (UNeonSkillGameplayAbilityBase* PrimaryInstance = Cast<UNeonSkillGameplayAbilityBase>(Spec.GetPrimaryInstance()))
				{
					// 是否具备监听预输入的能力
					if (PrimaryInstance->bIsListenPredictionInput)
					{
						if (PrimaryInstance->PredictionInputAbilityClass)
						{
							LyraASC->TryActivateAbilityByClass(PrimaryInstance->PredictionInputAbilityClass);
						}
					}
				}
			}
		}
	}
	
}

void ULyraHeroComponent::Input_AbilityInputTagStarted(const FInputActionInstance& InputActionInstance, FGameplayTag InputTag)
{
	Input_AbilityInputTagTriggered(InputActionInstance, InputTag);
}

void ULyraHeroComponent::Input_AbilityInputTagOngoing(const FInputActionInstance& InputActionInstance, FGameplayTag InputTag)
{
	Input_AbilityInputTagTriggered(InputActionInstance, InputTag);
}

void ULyraHeroComponent::Input_AbilityInputTagCanceled(const FInputActionInstance& InputActionInstance, FGameplayTag InputTag)
{
	
}

void ULyraHeroComponent::Input_AbilityInputTagCompleted(const FInputActionInstance& InputActionInstance, FGameplayTag InputTag)
{
	const APawn* Pawn = GetPawn<APawn>();
	if (nullptr == Pawn)
	{
		return;
	}

	const ULyraPawnExtensionComponent* PawnExtComp = ULyraPawnExtensionComponent::FindPawnExtensionComponent(Pawn);
	if (nullptr == PawnExtComp)
	{
		return;
	}

	ULyraAbilitySystemComponent* LyraASC = PawnExtComp->GetLyraAbilitySystemComponent();
	if (nullptr == LyraASC)
	{
		return;
	}

	if (ALyraCharacter* LyraCharacter = GetPawn<ALyraCharacter>())
	{
		if (InputTag == LyraCharacter->InputTagSprint && InputActionInstance.GetSourceAction() == InputActionSprintHold && !LyraCharacter->bHoldSprint)
		{
			return;
		}
	}

	LyraASC->AbilityInputTagReleased(InputTag);
}

void ULyraHeroComponent::AddInteractDeviceInputConfig(const ULyraInputConfig* InputConfig)
{
	TArray<uint32> BindHandles;

	const APawn* Pawn = GetPawn<APawn>();
	if (!Pawn)
	{
		return;
	}

	const APlayerController* PC = GetController<APlayerController>();
	check(PC);

	const ULocalPlayer* LP = PC->GetLocalPlayer();
	check(LP);

	UEnhancedInputLocalPlayerSubsystem* Subsystem = LP->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>();
	check(Subsystem);

	if (const ULyraPawnExtensionComponent* PawnExtComp = ULyraPawnExtensionComponent::FindPawnExtensionComponent(Pawn))
	{
		ULyraInputComponent* LyraIC = Pawn->FindComponentByClass<ULyraInputComponent>();
		if (ensureMsgf(LyraIC, TEXT("Unexpected Input Component class! The Gameplay Abilities will not be bound to their inputs. Change the input component to ULyraInputComponent or a subclass of it.")))
		{
			LyraIC->BindAllInputActions(InputConfig, this, &ThisClass::Input_InteractDeviceTriggered, &ThisClass::Input_InteractDeviceStarted,
				&ThisClass::Input_InteractDeviceOngoing, &ThisClass::Input_InteractDeviceCanceled, &ThisClass::Input_InteractDeviceCompleted, /*out*/ BindHandles);
		}
	}
}
 
void ULyraHeroComponent::RemoveInteractDeviceInputConfig(const ULyraInputConfig* InputConfig)
{
	//TODO: 
}

void ULyraHeroComponent::OnCharacterStandEvent(AActor* Actor)
{
	//begin: (Sprint Special Handling)
	const APawn* Pawn = GetPawn<APawn>();
	if (nullptr == Pawn)
	{
		return;
	}

	const ULyraPawnExtensionComponent* PawnExtComp = ULyraPawnExtensionComponent::FindPawnExtensionComponent(Pawn);
	if (nullptr == PawnExtComp)
	{
		return;
	}

	ULyraAbilitySystemComponent* LyraASC = PawnExtComp->GetLyraAbilitySystemComponent();
	if (nullptr == LyraASC)
	{
		return;
	}

	ALyraCharacter* LyraCharacter = GetPawn<ALyraCharacter>();
	if (nullptr == LyraCharacter)
	{
		return;
	}

	LyraCharacter->bInputPressSprint = false;
	if (!LyraCharacter->bHoldSprint)
	{
		int i = 0;
		for (const FGameplayAbilitySpec& AbilitySpec : LyraASC->GetActivatableAbilities())
		{
			if (AbilitySpec.Ability && (AbilitySpec.GetDynamicSpecSourceTags().HasTagExact(LyraCharacter->InputTagSprint)))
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

		if (i > 1)
		{
			NEON_UE_LOG(this, LogLyra, Log, TEXT("OnCharacterStandEvent::bHoldSprint = false, GA_Sprint Num = %d"), i);
		}
	}
	//end: (Sprint Special Handling)
}

void ULyraHeroComponent::Input_TopDownMove(const FInputActionInstance& InputActionInstance, FGameplayTag InputTag)
{
#if !UE_BUILD_SHIPPING
	APawn* Pawn = GetPawn<APawn>();
	ALyraCharacter* LyraCharacter = Cast<ALyraCharacter>(Pawn);
	if (!LyraCharacter)
	{
		return;
	}

	ULyraCharacterMovementComponent* LyraMovementComponent = Cast<ULyraCharacterMovementComponent>(LyraCharacter->GetCharacterMovement());
	if (!LyraMovementComponent)
	{
		return;
	}

	const FVector2D Value = InputActionInstance.GetValue().Get<FVector2D>();

	LyraCharacter->SetLastInputMove(Value);
	LyraMovementComponent->SetMovementInput(!Value.IsNearlyZero());

	auto Camera = UNeonBlueprintFunctionLibrary::GetNeonPlayerCameraManager(this);
	const FRotator CameraRotation = Camera->GetCameraRotation();
	const FRotator MovementRotation(0.0f, CameraRotation.Yaw, 0.0f);
	ALyraPlayerController* LyraPC = GetController<ALyraPlayerController>();
	if (LyraPC)
	{
		LyraPC->SetControlRotation(MovementRotation);
	}

	FVector WorldSpaceMovement;
	if (Value.X != 0.0f)
	{
		WorldSpaceMovement += MovementRotation.RotateVector(FVector::RightVector) * Value.X;
	}
	if (Value.Y != 0.0f)
	{
		WorldSpaceMovement += MovementRotation.RotateVector(FVector::ForwardVector) * Value.Y;
	}

	if (!WorldSpaceMovement.IsNearlyZero())
	{
		LyraCharacter->AddMovementInput(WorldSpaceMovement.GetSafeNormal());

		double InAngle = UKismetMathLibrary::DegAtan2(Value.X, Value.Y);
		EInputDirection InputDirection = UVMM_Library::GetInputDirectionType(InAngle);
		LyraMovementComponent->StartMovement(InputDirection);
	}
	else
	{
		LyraMovementComponent->StopMovement();
	}
#endif
}

void ULyraHeroComponent::Input_GMPanel(const FInputActionInstance& InputActionInstance, FGameplayTag InputTag)
{
	/*UGameplayMessageSubsystem& MessageSubsystem = UGameplayMessageSubsystem::Get(this);
	MessageSubsystem.BroadcastMessage(InputTag, FGMPanelMessage());*/

	ALyraPlayerController* LyraPC = GetController<ALyraPlayerController>();
	if (IsValid(LyraPC))
		LyraPC->OnInputGMPanelDelegate.Broadcast();
}

void ULyraHeroComponent::Input_BugReport(const FInputActionInstance& InputActionInstance, FGameplayTag InputTag)
{
	UWorld* World = GetWorld();
	if (IsValid(World))
	{
		UNeonBugReportFunctionLibrary::BugReportWithLog(World);
	}
	
}

void ULyraHeroComponent::Input_MonsterInfoReportWithLog(const FInputActionInstance& InputActionInstance,
	FGameplayTag InputTag)
{
#if !UE_BUILD_SHIPPING || ENABLE_GM_IN_SHIPPING
	UWorld* World = GetWorld();
	if (IsValid(World))
	{
		UNeonMonsterInfoReportFunctionLibrary::ClientReportMonsterInfoByViewCenter(World);
	}
#endif
}

void ULyraHeroComponent::Input_InteractDeviceTriggered(const FInputActionInstance& InputActionInstance, FGameplayTag InputTag)
{
	ALyraPlayerController* LyraPC = GetController<ALyraPlayerController>();
	if (IsValid(LyraPC))
		LyraPC->OnInteractDeviceInputDelegate.Broadcast(ETriggerEvent::Triggered, InputActionInstance, InputTag);
}

void ULyraHeroComponent::Input_InteractDeviceStarted(const FInputActionInstance& InputActionInstance, FGameplayTag InputTag)
{
	ALyraPlayerController* LyraPC = GetController<ALyraPlayerController>();
	if (IsValid(LyraPC))
		LyraPC->OnInteractDeviceInputDelegate.Broadcast(ETriggerEvent::Started, InputActionInstance, InputTag);

	//老版交互输入
	ALyraCharacter* LCharacter = Cast<ALyraCharacter>(GetOwner());
	if (!IsValid(LCharacter))
		return;

	UNeonInteractionComponent* InteractComp = UNeonBlueprintFunctionLibrary::GetInteractionComponent(GetWorld());
	if (!IsValid(InteractComp))
		return;

	ANeonInteractDeviceBase* Device = InteractComp->GetCurrentInteractDevice();
	if (IsValid(Device))
		Device->Input_InteractDevicePressed(InputActionInstance, InputTag);
}

void ULyraHeroComponent::Input_InteractDeviceOngoing(const FInputActionInstance& InputActionInstance, FGameplayTag InputTag)
{
	ALyraPlayerController* LyraPC = GetController<ALyraPlayerController>();
	if (IsValid(LyraPC))
		LyraPC->OnInteractDeviceInputDelegate.Broadcast(ETriggerEvent::Ongoing, InputActionInstance, InputTag);
}

void ULyraHeroComponent::Input_InteractDeviceCanceled(const FInputActionInstance& InputActionInstance, FGameplayTag InputTag)
{
	ALyraPlayerController* LyraPC = GetController<ALyraPlayerController>();
	if (IsValid(LyraPC))
		LyraPC->OnInteractDeviceInputDelegate.Broadcast(ETriggerEvent::Canceled, InputActionInstance, InputTag);
}

void ULyraHeroComponent::Input_InteractDeviceCompleted(const FInputActionInstance& InputActionInstance, FGameplayTag InputTag)
{
	ALyraPlayerController* LyraPC = GetController<ALyraPlayerController>();
	if (IsValid(LyraPC))
		LyraPC->OnInteractDeviceInputDelegate.Broadcast(ETriggerEvent::Completed, InputActionInstance, InputTag);

	//老版交互输入 TODO: Delete
	ALyraCharacter* LCharacter = Cast<ALyraCharacter>(GetOwner());
	if (!IsValid(LCharacter))
		return;

	UNeonInteractionComponent* InteractComp = UNeonBlueprintFunctionLibrary::GetInteractionComponent(GetWorld());
	if (!IsValid(InteractComp))
		return;

	ANeonInteractDeviceBase* Device = InteractComp->GetCurrentInteractDevice();
	if (IsValid(Device))
		Device->Input_InteractDeviceReleased(InputActionInstance, InputTag);
}
