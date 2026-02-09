#include "NeonAIBotCharacterBase.h"

#include "AIController.h"
#include "NeonAIBotCharacterMovementComponentBase.h"
#include "NeonAIBotControllerBase.h"
#include "Character/LyraCharacterMovementComponent.h"
#include "Character/LyraPawnExtensionComponent.h"
#include "GameModes/LyraExperienceDefinition.h"
#include "GameModes/LyraExperienceManagerComponent.h"
#include "GameModes/LyraGameMode.h"
#include "GameModes/LyraGameState.h"
#include "Tools/NeonGameplayGlobalGameSetting.h"

ANeonAIBotCharacterBase::ANeonAIBotCharacterBase(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer
		.SetDefaultSubobjectClass<UNeonAIBotCharacterMovementComponentBase>(CharacterMovementComponentName))
{
	AIControllerClass = ANeonAIBotControllerBase::StaticClass();
	AutoPossessAI = EAutoPossessAI::Disabled; // 延迟PossessAI，等待Experience初始化完成
}

void ANeonAIBotCharacterBase::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	TickBotAnimationState();
}

void ANeonAIBotCharacterBase::BeginPlay()
{
	Super::BeginPlay();

	if (HasAuthority())
	{
		if (AGameStateBase* GameState = GetWorld()->GetGameState())
		{
			ULyraExperienceManagerComponent* ExperienceComponent = GameState->FindComponentByClass<ULyraExperienceManagerComponent>();
			check(ExperienceComponent);

			ExperienceComponent->CallOrRegister_OnExperienceLoaded(FOnLyraExperienceLoaded::FDelegate::CreateUObject(this, &ANeonAIBotCharacterBase::OnLyraGameExperienceLoaded));
		}
	}
}

void ANeonAIBotCharacterBase::PossessedBy(AController* NewController)
{
	Super::PossessedBy(NewController);
}

void ANeonAIBotCharacterBase::CharacterDead()
{
	Super::CharacterDead();
	if (AAIController* AIController = GetController<AAIController>())
	{
		if (UBrainComponent* BrainComponent = AIController->GetBrainComponent())
		{
			BrainComponent->StopLogic(TEXT("Dead"));
		}
	}
}

void ANeonAIBotCharacterBase::OnDeathFinished(AActor* OwningActor)
{
	Super::OnDeathFinished(OwningActor);
	DetachFromControllerPendingDestroy();
}

void ANeonAIBotCharacterBase::TickBotAnimationState()
{
	if (!HasAuthority())
	{
		return;
	}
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

	const UNeonGameplayGlobalGameSetting* NeonGameplayGlobalGameSetting = GetDefault<UNeonGameplayGlobalGameSetting>(UNeonGameplayGlobalGameSetting::StaticClass());
	if (nullptr == NeonGameplayGlobalGameSetting)
	{
		return;
	}

	if (const ANeonAIBotControllerBase* NeonAIBotControllerBase = Cast<ANeonAIBotControllerBase>(GetController()))
	{
		const FVector FocalPoint = NeonAIBotControllerBase->GetFocalPointForPriority(EAIFocusPriority::Gameplay);
		const bool bHasFocalPoint = FAISystem::IsValidLocation(FocalPoint);
		UpdateCharacterRotationModeFrame = 0;
		SetRotationMode4GameplayTag(bHasFocalPoint ? NeonGameplayGlobalGameSetting->GetLocomotionRotationModeTargeted() : NeonGameplayGlobalGameSetting->GetLocomotionRotationModePivotal());
		LyraCharacterMovementComponent->bOrientRotationToMovement = !bHasFocalPoint;
		LyraCharacterMovementComponent->bUseControllerDesiredRotation = bHasFocalPoint;
	}

	NeonCharacterState.UpdateStateMask();
}

void ANeonAIBotCharacterBase::InitializeAbilitySystemComponent()
{
	if (!bHasInitAbilitySystemComponent)
	{
		bHasInitAbilitySystemComponent = true;
		GetLyraPawnExtensionComponent()->InitializeAbilitySystem(GetLyraAbilitySystemComponent(), this);
	}
}

void ANeonAIBotCharacterBase::OnLyraGameExperienceLoaded(const ULyraExperienceDefinition* Experience)
{
	if (IsValid(Experience))
	{
		// 生成AIController，延迟PossessAI
		SpawnDefaultController();
		InitializeAbilitySystemComponent();
		BP_OnLyraGameExperienceLoaded(Experience);
	}
}
