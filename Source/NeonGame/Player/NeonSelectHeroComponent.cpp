#include "Player/NeonSelectHeroComponent.h"

#include "AbilitySystemComponent.h"
#include "AbilitySystem/Abilities/LyraGameplayAbility.h"
#include "Character/LyraCharacter.h"
#include "Engine/World.h"
#include "GameFramework/GameplayMessageSubsystem.h"
#include "GameModes/LyraGameMode.h"
#include "GameFramework/PlayerController.h"
#include "Player/LyraPlayerState.h"
#include "Net/UnrealNetwork.h"
#include "LyraLogChannels.h"
#include "Tools/NeonLogSetting.h"

UNeonSelectHeroComponent::UNeonSelectHeroComponent(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	SetIsReplicatedByDefault(true);

	bAutoRegister = true;
	bAutoActivate = true;
	bWantsInitializeComponent = true;

	PrimaryComponentTick.bStartWithTickEnabled = false;
	PrimaryComponentTick.bCanEverTick = false;
}

void UNeonSelectHeroComponent::BeginPlay()
{
	Super::BeginPlay();
}

void UNeonSelectHeroComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Super::EndPlay(EndPlayReason);
}


void UNeonSelectHeroComponent::InitializeComponent()
{
	Super::InitializeComponent();
}

void UNeonSelectHeroComponent::TickComponent(float DeltaTime, enum ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
}


void UNeonSelectHeroComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	FDoRepLifetimeParams SharedParams;
	SharedParams.bIsPushBased = true;

	//DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, IsRoomOwner, SharedParams);
}

void UNeonSelectHeroComponent::ConfirmHero(ALyraPlayerState* LyraPlayerState, bool bIsRepick, bool bImmediatelyChange)
{
	// TODO: 
	if (!IsValid(LyraPlayerState))
	{
		return;
	}

	if (LyraPlayerState->GetChooseHeroID() <= 0)
	{
		return;
	}

	LyraPlayerState->SetConfirmHeroID(LyraPlayerState->GetChooseHeroID(), false);

	UWorld* World = GetWorld();
	if (nullptr == World)
	{
		return;
	}

	if (bImmediatelyChange)
	{
		ALyraGameMode* LyraGameMode = World->GetAuthGameMode<ALyraGameMode>();
		if (nullptr != LyraGameMode)
		{
			LyraGameMode->ChangeHero(Cast<AController>(LyraPlayerState->GetOwner()));
		}
	}
}

void UNeonSelectHeroComponent::ChooseHero(ALyraPlayerState* LyraPlayerState, int32 HeroID, bool bNeedQueryHeroSkin)
{
	// TODO:
	if (!IsValid(LyraPlayerState))
	{
		return;
	}

	LyraPlayerState->SetChooseHeroID(HeroID, bNeedQueryHeroSkin);
}

void UNeonSelectHeroComponent::ApplyHero(ALyraPlayerState* LyraPlayerState, int32 HeroID, bool bIsRePick, bool bIsImmediatelyChange)
{
	if (!IsValid(LyraPlayerState))
	{
		UE_LOG(LogLyra, Error, TEXT("%hs LyraPlayerState is nullptr"), __FUNCTION__);
		return;
	}

	ChooseHero(LyraPlayerState, HeroID, true);
	ConfirmHero(LyraPlayerState, bIsRePick, bIsImmediatelyChange);

	UE_LOG(LogLyra, Error, TEXT("%hs ChangeHero Success!"), __FUNCTION__);
}