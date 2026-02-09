// Copyright Epic Games, Inc. All Rights Reserved.

#include "LyraPlayerController.h"
#include "CommonInputTypeEnum.h"
#include "Components/PrimitiveComponent.h"
#include "LyraLogChannels.h"
#include "LyraCheatManager.h"
#include "LyraPlayerState.h"
#include "Camera/LyraPlayerCameraManager.h"
#include "UI/LyraHUD.h"
#include "AbilitySystem/LyraAbilitySystemComponent.h"
#include "EngineUtils.h"
#include "LyraGameplayTags.h"
#include "GameFramework/Pawn.h"
#include "Net/UnrealNetwork.h"
#include "Engine/GameInstance.h"
#include "AbilitySystemGlobals.h"
#include "CommonInputSubsystem.h"
#include "LyraLocalPlayer.h"
#include "GameModes/LyraGameState.h"
#include "Settings/LyraSettingsLocal.h"
#include "Settings/LyraSettingsShared.h"
#include "Replays/LyraReplaySubsystem.h"
#include "ReplaySubsystem.h"
#include "Development/LyraDeveloperSettings.h"
#include "GameMapsSettings.h"
#if WITH_RPC_REGISTRY
#include "Tests/LyraGameplayRpcRegistrationComponent.h"
#include "HttpServerModule.h"
#endif

#include "DisplayDebugHelpers.h"
#include "NeonPlayerRespawnComponent.h"
#include "Character/LyraCharacter.h"
#include "NeonSelectHeroComponent.h"
#include "Base/Hit/NeonHitCommon.h"
#include "OnlineSubsystem.h"
#include "OnlineSessionSettings.h"
#include "OnlineSubsystemUtils.h"
#include "Interfaces/OnlineSessionInterface.h"
#include "Weapons/NeonWeaponStateComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/NetConnection.h"
#include "NeonDsLogic/NeonDsLogicSubsystem.h"
#include "NeonSystems/NeonLogin/NeonLoginSubsystem.h"
#include "NeonSystems/NeonInteractDevice/NeonInteractDeviceSubsystem.h"
#include "Character/LyraHeroComponent.h"
#include "Tools/MonsterInfoReport/NeonMonsterInfoReportFunctionLibrary.h"
#include "NeonDsLogic/NeonDsDefine.h"
#include "Tools/NeonBlueprintFunctionLibrary.h"
#include "Character/LyraCharacterMovementComponent.h"
#include "ScriptSystem/NeonClientScriptSystemMgr.h"
#include "Engine/GameViewportClient.h"
#include "Widgets/SWindow.h"
#include "Tools/NeonLogSetting.h"



#include UE_INLINE_GENERATED_CPP_BY_NAME(LyraPlayerController)

namespace Lyra
{
	namespace Input
	{
		static int32 ShouldAlwaysPlayForceFeedback = 0;
		static FAutoConsoleVariableRef CVarShouldAlwaysPlayForceFeedback(TEXT("LyraPC.ShouldAlwaysPlayForceFeedback"),
			ShouldAlwaysPlayForceFeedback,
			TEXT("Should force feedback effects be played, even if the last input device was not a gamepad?"));
	}
}

ALyraPlayerController::ALyraPlayerController(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	PlayerCameraManagerClass = ALyraPlayerCameraManager::StaticClass();
	bAutoManageActiveCameraTarget = false;
#if USING_CHEAT_MANAGER
	CheatClass = ULyraCheatManager::StaticClass();
#endif // #if USING_CHEAT_MANAGER
}

void ALyraPlayerController::PreInitializeComponents()
{
	Super::PreInitializeComponents();
}

void ALyraPlayerController::BeginPlay()
{
	Super::BeginPlay();
	#if WITH_RPC_REGISTRY
	FHttpServerModule::Get().StartAllListeners();
	int32 RpcPort = 0;
	if (FParse::Value(FCommandLine::Get(), TEXT("rpcport="), RpcPort))
	{
		ULyraGameplayRpcRegistrationComponent* ObjectInstance = ULyraGameplayRpcRegistrationComponent::GetInstance();
		if (ObjectInstance && ObjectInstance->IsValidLowLevel())
		{
			ObjectInstance->RegisterAlwaysOnHttpCallbacks();
			ObjectInstance->RegisterInMatchHttpCallbacks();
		}
	}
	#endif
	SetActorHiddenInGame(false);
	
	
	if (UNeonBlueprintFunctionLibrary::IsDedicatedServerOrStandalone(this))
	{
		UNeonInteractDeviceSubsystem* InteractDeviceSubsystem = UNeonInteractDeviceSubsystem::Get(this);
		if (nullptr != InteractDeviceSubsystem)
		{
			InteractDeviceSubsystem->OnPlayerBeginPlayHandle_Server(this);
		}
	}

	if (nullptr != GetWorld() && GetWorld()->GetNetMode() != NM_DedicatedServer)
	{
		if (nullptr != GEngine && nullptr != GEngine->GameViewport)
		{
			TSharedPtr<SWindow> MainWindow = GEngine->GameViewport->GetWindow();
			if (MainWindow.IsValid())
			{
				MainWindow->GetOnWindowDeactivatedEvent().AddUObject(this, &ALyraPlayerController::OnMainWindowDeactivated);
			}
		}
	}
}

void ALyraPlayerController::OnMainWindowDeactivated()	
{
	if (IsValid(PlayerInput))
	{
		this->PlayerInput->FlushPressedKeys();
	}
}

void ALyraPlayerController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (nullptr != GetWorld() && GetWorld()->GetNetMode() != NM_DedicatedServer)
	{
		if (nullptr != GEngine && nullptr != GEngine->GameViewport)
		{
			TSharedPtr<SWindow> MainWindow = GEngine->GameViewport->GetWindow();
			if (MainWindow.IsValid())
			{
				MainWindow->GetOnWindowDeactivatedEvent().RemoveAll(this);
			}
		}
	}

	if (UNeonBlueprintFunctionLibrary::IsDedicatedServerOrStandalone(this))
	{
		UNeonInteractDeviceSubsystem* InteractDeviceSubsystem = UNeonInteractDeviceSubsystem::Get(this);
		if (nullptr != InteractDeviceSubsystem)
		{
			InteractDeviceSubsystem->OnPlayerEndPlayHandle_Server(this);
		}
	}
	
	Super::EndPlay(EndPlayReason);
}

void ALyraPlayerController::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	// Disable replicating the PC target view as it doesn't work well for replays or client-side spectating.
	// The engine TargetViewRotation is only set in APlayerController::TickActor if the server knows ahead of time that 
	// a specific pawn is being spectated and it only replicates down for COND_OwnerOnly.
	// In client-saved replays, COND_OwnerOnly is never true and the target pawn is not always known at the time of recording.
	// To support client-saved replays, the replication of this was moved to ReplicatedViewRotation and updated in PlayerTick.
	DISABLE_REPLICATED_PROPERTY(APlayerController, TargetViewRotation);

	FDoRepLifetimeParams SharedParams;
	SharedParams.bIsPushBased = true;

	FDoRepLifetimeParams ReplicationParams{ COND_InitialOrOwner, REPNOTIFY_Always, true };
	DOREPLIFETIME_WITH_PARAMS_FAST(ALyraPlayerController, WantAcknowledgePawnOnRelogin, ReplicationParams);

	DOREPLIFETIME_WITH_PARAMS_FAST(ALyraPlayerController, ReLoginInfo, ReplicationParams);
}

void ALyraPlayerController::ReceivedPlayer()
{
	Super::ReceivedPlayer();
}

void ALyraPlayerController::PlayerTick(float DeltaTime)
{
	Super::PlayerTick(DeltaTime);

	// If we are auto running then add some player input
	if (GetIsAutoRunning())
	{
		if (APawn* CurrentPawn = GetPawn())
		{
			const FRotator MovementRotation(0.0f, GetControlRotation().Yaw, 0.0f);
			const FVector MovementDirection = MovementRotation.RotateVector(FVector::ForwardVector);
			CurrentPawn->AddMovementInput(MovementDirection, 1.0f);	
		}
	}

	ALyraPlayerState* LyraPlayerState = GetLyraPlayerState();

	if (PlayerCameraManager && LyraPlayerState)
	{
		APawn* TargetPawn = PlayerCameraManager->GetViewTargetPawn();

		if (TargetPawn)
		{
			// Update view rotation on the server so it replicates
			if (HasAuthority() || TargetPawn->IsLocallyControlled())
			{
				LyraPlayerState->SetReplicatedViewRotation(TargetPawn->GetViewRotation());
			}

			// Update the target view rotation if the pawn isn't locally controlled
			if (!TargetPawn->IsLocallyControlled())
			{
				LyraPlayerState = TargetPawn->GetPlayerState<ALyraPlayerState>();
				if (LyraPlayerState)
				{
					// Get it from the spectated pawn's player state, which may not be the same as the PC's playerstate
					TargetViewRotation = LyraPlayerState->GetReplicatedViewRotation();
				}
			}
		}
	}
}

ALyraPlayerState* ALyraPlayerController::GetLyraPlayerState() const
{
	return CastChecked<ALyraPlayerState>(PlayerState, ECastCheckedType::NullAllowed);
}

ULyraAbilitySystemComponent* ALyraPlayerController::GetLyraAbilitySystemComponent() const
{
	//++++++ZFL1013_TODO
	// const ALyraPlayerState* LyraPS = GetLyraPlayerState();
	// return (LyraPS ? LyraPS->GetLyraAbilitySystemComponent() : nullptr);
	const ALyraCharacter* LyraCharacter = Cast<ALyraCharacter>(GetCharacter());
	return (LyraCharacter ? LyraCharacter->GetLyraAbilitySystemComponent() : nullptr);
	//------ZFL1013
}

ALyraHUD* ALyraPlayerController::GetLyraHUD() const
{
	return CastChecked<ALyraHUD>(GetHUD(), ECastCheckedType::NullAllowed);
}

bool ALyraPlayerController::TryToRecordClientReplay()
{
	// See if we should record a replay
	if (ShouldRecordClientReplay())
	{
		if (ULyraReplaySubsystem* ReplaySubsystem = GetGameInstance()->GetSubsystem<ULyraReplaySubsystem>())
		{
			APlayerController* FirstLocalPlayerController = GetGameInstance()->GetFirstLocalPlayerController();
			if (FirstLocalPlayerController == this)
			{
				// If this is the first player, update the spectator player for local replays and then record
				if (ALyraGameState* GameState = Cast<ALyraGameState>(GetWorld()->GetGameState()))
				{
					GameState->SetRecorderPlayerState(PlayerState);

					ReplaySubsystem->RecordClientReplay(this);
					return true;
				}
			}
		}
	}
	return false;
}

bool ALyraPlayerController::ShouldRecordClientReplay()
{
	UWorld* World = GetWorld();
	UGameInstance* GameInstance = GetGameInstance();
	if (GameInstance != nullptr &&
		World != nullptr &&
		!World->IsPlayingReplay() &&
		!World->IsRecordingClientReplay() &&
		NM_DedicatedServer != GetNetMode() &&
		IsLocalPlayerController())
	{
		FString DefaultMap = UGameMapsSettings::GetGameDefaultMap();
		FString CurrentMap = World->URL.Map;

#if WITH_EDITOR
		CurrentMap = UWorld::StripPIEPrefixFromPackageName(CurrentMap, World->StreamingLevelsPrefix);
#endif
		if (CurrentMap == DefaultMap)
		{
			// Never record demos on the default frontend map, this could be replaced with a better check for being in the main menu
			return false;
		}

		if (UReplaySubsystem* ReplaySubsystem = GameInstance->GetSubsystem<UReplaySubsystem>())
		{
			if (ReplaySubsystem->IsRecording() || ReplaySubsystem->IsPlaying())
			{
				// Only one at a time
				return false;
			}
		}

		// If this is possible, now check the settings
		/*if (const ULyraLocalPlayer* LyraLocalPlayer = Cast<ULyraLocalPlayer>(GetLocalPlayer()))
		{
			if (LyraLocalPlayer->GetLocalSettings()->ShouldAutoRecordReplays())
			{
				return true;
			}
		}*/
	}
	return false;
}

void ALyraPlayerController::OnPlayerStateChangedTeam(UObject* TeamAgent, int32 OldTeam, int32 NewTeam)
{
	ConditionalBroadcastTeamChanged(this, IntegerToGenericTeamId(OldTeam), IntegerToGenericTeamId(NewTeam));
}

void ALyraPlayerController::OnPlayerStateChanged()
{
	// Empty, place for derived classes to implement without having to hook all the other events
}

void ALyraPlayerController::BroadcastOnPlayerStateChanged()
{
	OnPlayerStateChanged();

	// Unbind from the old player state, if any
	FGenericTeamId OldTeamID = FGenericTeamId::NoTeam;
	if (LastSeenPlayerState != nullptr)
	{
		if (ILyraTeamAgentInterface* PlayerStateTeamInterface = Cast<ILyraTeamAgentInterface>(LastSeenPlayerState))
		{
			OldTeamID = PlayerStateTeamInterface->GetGenericTeamId();
			PlayerStateTeamInterface->GetTeamChangedDelegateChecked().RemoveAll(this);
		}
	}

	// Bind to the new player state, if any
	FGenericTeamId NewTeamID = FGenericTeamId::NoTeam;
	if (PlayerState != nullptr)
	{
		if (ILyraTeamAgentInterface* PlayerStateTeamInterface = Cast<ILyraTeamAgentInterface>(PlayerState))
		{
			NewTeamID = PlayerStateTeamInterface->GetGenericTeamId();
			PlayerStateTeamInterface->GetTeamChangedDelegateChecked().AddDynamic(this, &ThisClass::OnPlayerStateChangedTeam);
		}
	}

	// Broadcast the team change (if it really has)
	ConditionalBroadcastTeamChanged(this, OldTeamID, NewTeamID);

	LastSeenPlayerState = PlayerState;
}

void ALyraPlayerController::InitPlayerState()
{
	Super::InitPlayerState();
	BroadcastOnPlayerStateChanged();
}

void ALyraPlayerController::CleanupPlayerState()
{
	Super::CleanupPlayerState();
	BroadcastOnPlayerStateChanged();
}

void ALyraPlayerController::OnRep_PlayerState()
{
	Super::OnRep_PlayerState();
	BroadcastOnPlayerStateChanged();
}

void ALyraPlayerController::OnRep_Pawn()
{
	Super::OnRep_Pawn();
	NEON_UE_LOG(this, LogLyra, Log, TEXT("ZLF->Net->Client->OnRep_Pawn, %s, bRequiredReLogin:%d"), (GetPawn() == nullptr) ? TEXT("nullptr") : *GetPawn()->GetName(), bRequiredReLogin);

	ALyraCharacter* LyraCharacter =  Cast<ALyraCharacter>(GetPawn());
	if (nullptr != LyraCharacter)
	{
		ULyraAbilitySystemComponent* LyraAbilitySystemComponent = LyraCharacter->GetLyraAbilitySystemComponent();
		if (nullptr != LyraAbilitySystemComponent)
		{
			LyraAbilitySystemComponent->SetLooseGameplayTagCount(FGameplayTag::RequestGameplayTag(TEXT("AnimTag.Block.Input")), 0);
			LyraAbilitySystemComponent->SetLooseGameplayTagCount(FGameplayTag::RequestGameplayTag(TEXT("AnimTag.Block.Rotation")), 0);
			LyraAbilitySystemComponent->SetLooseGameplayTagCount(FGameplayTag::RequestGameplayTag(TEXT("AnimTag.Block.Stop")), 0);

			NEON_UE_LOG(this, LogLyra, Log, TEXT("ZLF->Net->Client->OnRep_Pawn, %s, GetPawnStateInfoString:%s"), *GetPawn()->GetName(), *LyraCharacter->GetPawnStateInfoString());
		}
	}

	if (bRequiredReLogin)
	{
		bRequiredReLogin = false;
		ServerAcknowledgePossessionOnRelogin(GetPawn());
	}
}

void ALyraPlayerController::SetPlayer(UPlayer* InPlayer)
{
	Super::SetPlayer(InPlayer);

	if (const ULyraLocalPlayer* LyraLocalPlayer = Cast<ULyraLocalPlayer>(InPlayer))
	{
		ULyraSettingsShared* UserSettings = LyraLocalPlayer->GetSharedSettings();
		UserSettings->OnSettingChanged.AddUObject(this, &ThisClass::OnSettingsChanged);

		OnSettingsChanged(UserSettings);
	}
}

void ALyraPlayerController::OnSettingsChanged(ULyraSettingsShared* InSettings)
{
	bForceFeedbackEnabled = InSettings->GetForceFeedbackEnabled();
}

void ALyraPlayerController::AddCheats(bool bForce)
{
#if USING_CHEAT_MANAGER
	Super::AddCheats(true);
#else //#if USING_CHEAT_MANAGER
	Super::AddCheats(bForce);
#endif // #else //#if USING_CHEAT_MANAGER
}

void ALyraPlayerController::ServerCheat_Implementation(const FString& Msg)
{
#if USING_CHEAT_MANAGER
	if (CheatManager)
	{
		NEON_UE_LOG(this, LogLyra, Warning, TEXT("ServerCheat: %s"), *Msg);
		ClientMessage(ConsoleCommand(Msg));
	}
#endif // #if USING_CHEAT_MANAGER
}

bool ALyraPlayerController::ServerCheat_Validate(const FString& Msg)
{
	return true;
}

void ALyraPlayerController::ServerCheatAll_Implementation(const FString& Msg)
{
#if USING_CHEAT_MANAGER
	if (CheatManager)
	{
		NEON_UE_LOG(this, LogLyra, Warning, TEXT("ServerCheatAll: %s"), *Msg);
		for (TActorIterator<ALyraPlayerController> It(GetWorld()); It; ++It)
		{
			ALyraPlayerController* LyraPC = (*It);
			if (LyraPC)
			{
				LyraPC->ClientMessage(LyraPC->ConsoleCommand(Msg));
			}
		}
	}
#endif // #if USING_CHEAT_MANAGER
}

bool ALyraPlayerController::ServerCheatAll_Validate(const FString& Msg)
{
	return true;
}

void ALyraPlayerController::ReqGetServerMonsterName_Implementation(AActor* ChooseMonster)
{
#if USING_CHEAT_MANAGER
	if (IsValid(ChooseMonster))
	{
		SendMonsterName(ChooseMonster->GetName());
	}
#endif
}

bool ALyraPlayerController::ReqGetServerMonsterName_Validate(AActor* ChooseMonster)
{
	return true;
}

void ALyraPlayerController::SendMonsterName_Implementation(const FString& MonsterName)
{
#if USING_CHEAT_MANAGER
	UNeonMonsterInfoReportFunctionLibrary::ServerReportMonsterInfo(this, MonsterName);
#endif
}

bool ALyraPlayerController::SendMonsterName_Validate(const FString& MonsterName)
{
	return true;
}

void ALyraPlayerController::PreProcessInput(const float DeltaTime, const bool bGamePaused)
{
	Super::PreProcessInput(DeltaTime, bGamePaused);
}

void ALyraPlayerController::PostProcessInput(const float DeltaTime, const bool bGamePaused)
{
	if (ULyraAbilitySystemComponent* LyraASC = GetLyraAbilitySystemComponent())
	{
		LyraASC->ProcessAbilityInput(DeltaTime, bGamePaused);
	}
	
	Super::PostProcessInput(DeltaTime, bGamePaused);
}

void ALyraPlayerController::OnCameraPenetratingTarget()
{
	bHideViewTargetPawnNextFrame = true;
}

void ALyraPlayerController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);

#if WITH_SERVER_CODE && WITH_EDITOR
	if (GIsEditor && (InPawn != nullptr) && (GetPawn() == InPawn))
	{
		for (const FLyraCheatToRun& CheatRow : GetDefault<ULyraDeveloperSettings>()->CheatsToRun)
		{
			if (CheatRow.Phase == ECheatExecutionTime::OnPlayerPawnPossession)
			{
				ConsoleCommand(CheatRow.Cheat, /*bWriteToLog=*/ true);
			}
		}
	}
#endif

	SetIsAutoRunning(false);
}

void ALyraPlayerController::SetIsAutoRunning(const bool bEnabled)
{
	const bool bIsAutoRunning = GetIsAutoRunning();
	if (bEnabled != bIsAutoRunning)
	{
		if (!bEnabled)
		{
			OnEndAutoRun();
		}
		else
		{
			OnStartAutoRun();
		}
	}
}

bool ALyraPlayerController::GetIsAutoRunning() const
{
	bool bIsAutoRunning = false;
	
	if (const ULyraAbilitySystemComponent* LyraASC = GetLyraAbilitySystemComponent())
	{
		bIsAutoRunning = LyraASC->GetTagCount(LyraGameplayTags::Status_AutoRunning) > 0;
	}
	
	return bIsAutoRunning;
}

void ALyraPlayerController::SetAutoManageActiveCameraTarget(bool NewValue)
{
	bAutoManageActiveCameraTarget = NewValue;
}

void ALyraPlayerController::DisplayDebug(class UCanvas* Canvas, const class FDebugDisplayInfo& DebugDisplay, float& YL,
	float& YPos)
{
	Super::DisplayDebug(Canvas, DebugDisplay, YL, YPos);

	if (DebugDisplay.IsDisplayOn(TEXT("NeonWeapon")))
	{
		if (ALyraCharacter* LyraCharacter = Cast<ALyraCharacter>(GetCharacter()))
		{
			if (UNeonWeaponStateComponent* WeaponStateComponent = LyraCharacter -> GetWeaponStateComponent())
			{
				WeaponStateComponent->DisplayDebug(Canvas, DebugDisplay, YL, YPos);
			}
		}
	}
}

void ALyraPlayerController::OnStartAutoRun()
{
	if (ULyraAbilitySystemComponent* LyraASC = GetLyraAbilitySystemComponent())
	{
		LyraASC->SetLooseGameplayTagCount(LyraGameplayTags::Status_AutoRunning, 1);
		K2_OnStartAutoRun();
	}
}

void ALyraPlayerController::OnEndAutoRun()
{
	if (ULyraAbilitySystemComponent* LyraASC = GetLyraAbilitySystemComponent())
	{
		LyraASC->SetLooseGameplayTagCount(LyraGameplayTags::Status_AutoRunning, 0);
		K2_OnEndAutoRun();
	}
}

void ALyraPlayerController::UpdateForceFeedback(IInputInterface* InputInterface, const int32 ControllerId)
{
	if (bForceFeedbackEnabled)
	{
		if (const UCommonInputSubsystem* CommonInputSubsystem = UCommonInputSubsystem::Get(GetLocalPlayer()))
		{
			const ECommonInputType CurrentInputType = CommonInputSubsystem->GetCurrentInputType();
			if (Lyra::Input::ShouldAlwaysPlayForceFeedback || CurrentInputType == ECommonInputType::Gamepad || CurrentInputType == ECommonInputType::Touch)
			{
				InputInterface->SetForceFeedbackChannelValues(ControllerId, ForceFeedbackValues);
				return;
			}
		}
	}
	
	InputInterface->SetForceFeedbackChannelValues(ControllerId, FForceFeedbackValues());
}

void ALyraPlayerController::UpdateHiddenComponents(const FVector& ViewLocation, TSet<FPrimitiveComponentId>& OutHiddenComponents)
{
	Super::UpdateHiddenComponents(ViewLocation, OutHiddenComponents);

	if (bHideViewTargetPawnNextFrame)
	{
		AActor* const ViewTargetPawn = PlayerCameraManager ? Cast<AActor>(PlayerCameraManager->GetViewTarget()) : nullptr;
		if (ViewTargetPawn)
		{
			// internal helper func to hide all the components
			auto AddToHiddenComponents = [&OutHiddenComponents](const TInlineComponentArray<UPrimitiveComponent*>& InComponents)
			{
				// add every component and all attached children
				for (UPrimitiveComponent* Comp : InComponents)
				{
					if (Comp->IsRegistered())
					{
						OutHiddenComponents.Add(Comp->GetPrimitiveSceneId());

						for (USceneComponent* AttachedChild : Comp->GetAttachChildren())
						{
							static FName NAME_NoParentAutoHide(TEXT("NoParentAutoHide"));
							UPrimitiveComponent* AttachChildPC = Cast<UPrimitiveComponent>(AttachedChild);
							if (AttachChildPC && AttachChildPC->IsRegistered() && !AttachChildPC->ComponentTags.Contains(NAME_NoParentAutoHide))
							{
								OutHiddenComponents.Add(AttachChildPC->GetPrimitiveSceneId());
							}
						}
					}
				}
			};

			//TODO Solve with an interface.  Gather hidden components or something.
			//TODO Hiding isn't awesome, sometimes you want the effect of a fade out over a proximity, needs to bubble up to designers.

			// hide pawn's components
			TInlineComponentArray<UPrimitiveComponent*> PawnComponents;
			ViewTargetPawn->GetComponents(PawnComponents);
			AddToHiddenComponents(PawnComponents);

			//// hide weapon too
			//if (ViewTargetPawn->CurrentWeapon)
			//{
			//	TInlineComponentArray<UPrimitiveComponent*> WeaponComponents;
			//	ViewTargetPawn->CurrentWeapon->GetComponents(WeaponComponents);
			//	AddToHiddenComponents(WeaponComponents);
			//}
		}

		// we consumed it, reset for next frame
		bHideViewTargetPawnNextFrame = false;
	}
}

void ALyraPlayerController::SetGenericTeamId(const FGenericTeamId& NewTeamID)
{
	NEON_UE_LOG(this, LogLyraTeams, Error, TEXT("You can't set the team ID on a player controller (%s); it's driven by the associated player state"), *GetPathNameSafe(this));
}

FGenericTeamId ALyraPlayerController::GetGenericTeamId() const
{
	if (const ILyraTeamAgentInterface* PSWithTeamInterface = Cast<ILyraTeamAgentInterface>(PlayerState))
	{
		return PSWithTeamInterface->GetGenericTeamId();
	}
	return FGenericTeamId::NoTeam;
}

FOnLyraTeamIndexChangedDelegate* ALyraPlayerController::GetOnTeamIndexChangedDelegate()
{
	return &OnTeamChangedDelegate;
}

void ALyraPlayerController::OnUnPossess()
{
	// Make sure the pawn that is being unpossessed doesn't remain our ASC's avatar actor
	if (APawn* PawnBeingUnpossessed = GetPawn())
	{
		if (UAbilitySystemComponent* ASC = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(PlayerState))
		{
			if (ASC->GetAvatarActor() == PawnBeingUnpossessed)
			{
				ASC->SetAvatarActor(nullptr);
			}
		}
	}

	Super::OnUnPossess();
}

#include "Character/LyraPawnExtensionComponent.h"
#include "GameModes/LyraGameMode.h"
void ALyraPlayerController::CC(int Type)
{
	if (Type == 1)
	{
		Character1 = GetCharacter();
		FActorSpawnParameters SpawnInfo;
		SpawnInfo.Instigator = GetInstigator();
		SpawnInfo.ObjectFlags |= RF_Transient;	// Never save the default player pawns into a map.
		SpawnInfo.bDeferConstruction = true;

		FVector SpawnLocation1 = Character1->GetActorLocation() + Character1->GetActorForwardVector() * 500.0f;
		SpawnLocation1.Z += 100.f;

		Character2 = GetWorld()->SpawnActor<ALyraCharacter>(CharacterClass, SpawnLocation1, Character1->GetActorRotation(), SpawnInfo);
		ALyraGameMode* LyraGameMode =  GetWorld()->GetAuthGameMode<ALyraGameMode>();
		if (ULyraPawnExtensionComponent* PawnExtComp = ULyraPawnExtensionComponent::FindPawnExtensionComponent(Character2))
		{
			if (const ULyraPawnData* PawnData = LyraGameMode->GetPawnDataForController(this))
			{
				PawnExtComp->SetPawnData(PawnData);
			}
			else
			{
				NEON_UE_LOG(this, LogLyra, Error, TEXT("Game mode was unable to set PawnData on the spawned pawn [%s]."), *GetNameSafe(Character2));
			}
		}
		FTransform Transform = FTransform(Character1->GetActorRotation(), SpawnLocation1);
		Character2->FinishSpawning(Transform);
	}
	else if (Type == 2)
	{
		Possess(Character1);
	}
	else if (Type == 3)
	{
		Possess(Character2);
	}
	else if (Type == 4)
	{
		ServerCC(Type);
	}
}

void ALyraPlayerController::ServerCC_Implementation(int Type)
{
	if (Type == 4)
	{
		NEON_UE_LOG(this, LogLyra, Log, TEXT("%s"), *Character1->GetActorLocation().ToString());
	}
}


#pragma region Hero
UFUNCTION(Server, Reliable)
void ALyraPlayerController::ServerChooseHero_Implementation(int32 HeroID, bool bNeedQueryHeroSkin)
{
	UNeonSelectHeroComponent* NeonSelectHeroComponent = FindComponentByClass<UNeonSelectHeroComponent>();
	if (nullptr != NeonSelectHeroComponent)
	{
		NeonSelectHeroComponent->ChooseHero(GetLyraPlayerState(), HeroID, bNeedQueryHeroSkin);
	}
}

void ALyraPlayerController::ConfirmHero(bool bIsRePick, bool bIsImmediatelyChange)
{
	ServerConfirmHero(bIsRePick, bIsImmediatelyChange);
}

void ALyraPlayerController::ServerConfirmHero_Implementation(bool bIsRePick, bool bIsImmediatelyChange)
{
	UNeonSelectHeroComponent* NeonSelectHeroComponent = FindComponentByClass<UNeonSelectHeroComponent>();
	if (nullptr != NeonSelectHeroComponent)
	{
		NeonSelectHeroComponent->ConfirmHero(GetLyraPlayerState(), bIsRePick, bIsImmediatelyChange);
	}
}

void ALyraPlayerController::ServerApplyHero_Implementation(int32 HeroID, bool bDeepClean, bool bIsRePick, bool bIsImmediatelyChange)
{
	NEON_UE_LOG(this, LogLyra, Log, TEXT("ALyraPlayerController::ApplyHero %d"), HeroID);

	UNeonSelectHeroComponent* NeonSelectHeroComponent = FindComponentByClass<UNeonSelectHeroComponent>();
	UNeonPlayerRespawnComponent* NeonRespawnComponent = FindComponentByClass<UNeonPlayerRespawnComponent>();
	if (NeonSelectHeroComponent && NeonRespawnComponent)
	{
		// 切换角色时, 需执行深度清理, 移除所有装备
		NeonRespawnComponent->RemoveAllInventoryItemsAndEquipItems(bDeepClean);
		// 更新角色模型
		NeonSelectHeroComponent->ApplyHero(GetLyraPlayerState(), HeroID, bIsRePick, bIsImmediatelyChange);
		NEON_UE_LOG(this, LogLyra, Log, TEXT("%hs %d"), __FUNCTION__, HeroID);
	}
	else
	{
		NEON_UE_LOG(this, LogLyra, Error, TEXT("%hs NeonSelectHeroComponent or NeonRespawnComponent is nullptr"), __FUNCTION__);
	}
}

void ALyraPlayerController::TestSetUID(int64 UID)
{
	if (nullptr == GetWorld())
	{
		return;
	}

	UNeonLoginSubsystem* NeonLoginSubsystem = UNeonLoginSubsystem::Get(this);
	if (nullptr != NeonLoginSubsystem)
	{
		NeonLoginSubsystem->NotifySetUniqueNetId(UID);
	}
}

void ALyraPlayerController::GmQuitMatch()
{
	//ServerQuitMatch(int32(EQuitMatchReason::QMR_Abandon));
	QuitMatch(int32(EQuitMatchReason::QMR_Abandon));
}

void ALyraPlayerController::GmKickPlayer(int64 UID)
{
	ServerGmKickPlayer(UID);
}

void ALyraPlayerController::ServerGmKickPlayer_Implementation(int64 UID)
{
	UWorld* World = GetWorld();
	if (nullptr != World)
	{
		UNeonDsLogicSubsystem* NeonDsLogicSubsystem = UNeonDsLogicSubsystem::Get(this);
		if (nullptr != NeonDsLogicSubsystem)
		{
			NeonDsLogicSubsystem->GmKickPlayer(UID);
		}
	}
}

void ALyraPlayerController::GmRecursionDead()
{
	NEON_UE_LOG(this, LogLyra, Log, TEXT("ZLF->Net->GmRecursionDead"));
	ServerGmRecursionDead();
}

void ALyraPlayerController::ServerGmRecursionDead_Implementation()
{
	NEON_UE_LOG(this, LogLyra, Log, TEXT("ZLF->Net->ServerGmRecursionDead_Implementation"));
	TestGmRecursionDead();
}

void ALyraPlayerController::TestGmRecursionDead()
{
	NEON_UE_LOG(this, LogLyra, Log, TEXT("ZLF->Net->TestGmRecursionDead"));
	ServerGmRecursionDead_Implementation();
}

void ALyraPlayerController::GmCoreDead()
{
	NEON_UE_LOG(this, LogLyra, Log, TEXT("ZLF->Net->GmCoreDead"));
	ServerGmCoreDead();
}

void ALyraPlayerController::ServerGmCoreDead_Implementation()
{
	NEON_UE_LOG(this, LogLyra, Log, TEXT("ZLF->Net->ServerGmCoreDead_Implementation"));
	int32 a = 2;
	int32 b = 1;
	a = a / (b - 1);
}

void ALyraPlayerController::SetShouldFlushKeysWhenViewportFocusChanged_Neon(bool bEnable)
{
	if (bNeonSetShouldFlushKeysWhenViewportFocusChanged != bEnable)
	{
		NEON_UE_LOG(this, LogLyra, Warning, TEXT("SetShouldFlushKeysWhenViewportFocusChanged_Neon, Old:%d -> New:%d"), bNeonSetShouldFlushKeysWhenViewportFocusChanged, bEnable);
		bNeonSetShouldFlushKeysWhenViewportFocusChanged = bEnable;
	}
}

void ALyraPlayerController::QuitMatch(int32 Reason)
{
	NEON_UE_LOG(this, LogLyra, Log, TEXT("ZLF->Net->QuitMatch, Reason[%d]"), Reason);

	if (GetNetMode() == NM_Standalone || GetNetMode() == NM_Client)
	{
		bRequestQuitMatchOnClient = true;
		OnQuitMatch(Reason);
	}

	// 分为几种情况, 需要挨个处理
	if (GetLocalRole() == ROLE_Authority)
	{
		if (GetNetMode() == NM_Standalone)
		{
			// TODO: 立即返回/延迟大厅？？？ 具体根据策划需求的业务逻辑
		}
		else
		{
			// 标记服务器是退出了
			if (nullptr != GetLyraPlayerState())
			{
				if (Reason == int32(EQuitMatchReason::QMR_Abandon))
				{
					GetLyraPlayerState()->SetQuitMatchOnServer(true);
				}
				
			}
			// 告诉客户端退出了, 这个原因不一定能到到客户端, 
			// 假设连接/通道已经不存在了, 不要特别依赖来实现逻辑
			ClientQuitMatch(Reason);
		}
	}
	else
	{
		if (GetNetMode() == NM_DedicatedServer)
		{
			return;
		}

		if (nullptr != GetLyraPlayerState())
		{
			if (GetLyraPlayerState()->IsQuitMatchOnServer())
			{
				// TODO: 立即返回/延迟大厅？？？ 具体根据策划需求的业务逻辑
			}
			else
			{
				// 主动请求退出匹配
				ServerQuitMatch(Reason);
				
				// TODO: 立即返回/延迟大厅？？？ 具体根据策划需求的业务逻辑
			}
		}
	}
}

void ALyraPlayerController::OnQuitMatch(int32 Reason)
{
	// TODO: 立即返回/延迟大厅？？？ 具体根据策划需求的业务逻辑
	// 一般的一些重置逻辑, 比如: UI
}

void ALyraPlayerController::ServerQuitMatch_Implementation(int32 Reason)
{
	NEON_UE_LOG(this, LogLyra, Log, TEXT("ZLF->Net->ServerQueryQuitMatch 1"));

	
	if (nullptr != GetLyraPlayerState())
	{
		NEON_UE_LOG(this, LogLyra, Log, TEXT("ZLF->Net->ServerQueryQuitMatch 2, UID:%lld"), GetLyraPlayerState()->GetPlayerUID());

		if (GetLyraPlayerState()->IsQuitMatchOnServer())
		{
			// 本身就退出了服务器
			return;
		}

		if (Reason == int32(EQuitMatchReason::QMR_Abandon))
		{
			GetLyraPlayerState()->SetQuitMatchOnServer(true);
		}
	}

	UWorld* World = GetWorld();
	if (nullptr != World)
	{
		UNeonDsLogicSubsystem* NeonDsLogicSubsystem = UNeonDsLogicSubsystem::Get(this);
		if (nullptr != NeonDsLogicSubsystem)
		{
			NeonDsLogicSubsystem->PlayerDropMatch(this, Reason);
		}
	}
}

void ALyraPlayerController::ClientQuitMatch_Implementation(int32 KickReason)
{
	NEON_UE_LOG(this, LogLyra, Log, TEXT("ZLF->Net->ALyraPlayerController ClientQuitMatch, KickReason[%d]"), KickReason);

	ALyraPlayerState* LyraPlayerState = GetLyraPlayerState();
	if (IsValid(LyraPlayerState))
	{
		if (KickReason == int32(EQuitMatchReason::QMR_Abandon))
		{
			LyraPlayerState->SetQuitMatchOnServer(true);
		}
		
	}
	
	// 保存退出比赛的原因
	// QuitMatchReason = KickReason;
	
	
	if (bRequestQuitMatchOnClient)
	{
		// 客户端本身就标记了退出比赛
		
		// TODO: 立即返回/延迟大厅？？？ 具体根据策划需求的业务逻辑
	}
	//otherwise, allow stay in scene
	else 
	{
		// 玩家主动退出比赛
		// 比赛本身就已经结束
		// 服务器把客户端踢掉
		// 其他情况

		// TODO: 立即返回/延迟大厅？？？ 具体根据策划需求的业务逻辑
		// 比如弹出对话框等
	}
}

void ALyraPlayerController::OnClientLogin_Implementation(ELoginDsResult LoginResult)
{
	NEON_UE_LOG(this, LogLyra, Log, TEXT("ZLF->Net->ALyraPlayerController::OnClientLogin_Implementation, LoginResult=%d"), LoginResult);
}

void ALyraPlayerController::OnMemberClientLogout_Implementation(int64 SelfUid, int64 LeaveUid, EQuitMatchReason QuitMatchReason)
{
	NEON_UE_LOG(this, LogLyra, Log, TEXT("ZLF->Net->ALyraPlayerController::OnMemberClientLogout_Implementation, SelfUid=%llu, LeaveUid=%llu, QuitMatchReason=%d"), SelfUid, LeaveUid, QuitMatchReason);

}

void ALyraPlayerController::OnReLoginBegin()
{
	// 重新登录逻辑, 需要重置一些状态
	// 比如:
	// 坐在载具上, 要强制下载具
	// 如果在水里要强制水模式
	NEON_UE_LOG(this, LogLyra, Log, TEXT("ZLF->Net->Server->OnReLoginBegin, AcknowledgedPawn=%s"), (AcknowledgedPawn == nullptr ? TEXT("nullptr") : *AcknowledgedPawn->GetName()));

	ALyraPlayerState* LyraPlayerState = GetLyraPlayerState();
	if (nullptr != LyraPlayerState)
	{
		NEON_UE_LOG(this, LogLyra, Log, TEXT("ZLF->Net->Server->OnReLoginBegin, UID=%lld"), LyraPlayerState->GetPlayerUID());

		LyraPlayerState->SetReLoginCount(LyraPlayerState->GetReLoginCount() + 1);
	}

	if (ServerReLoginBeginDelegate.IsBound())
	{
		ServerReLoginBeginDelegate.Broadcast(this);
	}

	// 尝试结束本地预测的GA逻辑
	ALyraCharacter* LyraCharacter = Cast<ALyraCharacter>(GetCharacter());
	if (nullptr != LyraCharacter)
	{
		ULyraAbilitySystemComponent* LyraAbilitySystemComponent = LyraCharacter->GetLyraAbilitySystemComponent();
		if (nullptr != LyraAbilitySystemComponent)
		{
			TArray<FGameplayAbilitySpec>& GameplayAbilitySpecs = LyraAbilitySystemComponent->GetActivatableAbilities();
			for (FGameplayAbilitySpec& Spec : GameplayAbilitySpecs)
			{
				if (Spec.IsActive() && nullptr != Spec.GetPrimaryInstance())
				{
					ULyraGameplayAbility* LyraGameplayAbility = Cast<ULyraGameplayAbility>(Spec.GetPrimaryInstance());
					if (nullptr != LyraGameplayAbility && LyraGameplayAbility->GetNetExecutionPolicy() == EGameplayAbilityNetExecutionPolicy::Type::LocalPredicted)
					{
						LyraGameplayAbility->K2_EndAbility();
					}
				}
			}
		}
	}
}

void ALyraPlayerController::OnReLoginFinished()
{
	// 重新登录逻辑, 需要重置一些状态
	// 比如:
	// 
	NEON_UE_LOG(this, LogLyra, Log, TEXT("ZLF->Net->Server->OnReLoginFinished, AcknowledgedPawn=%s"), (AcknowledgedPawn == nullptr ? TEXT("nullptr") : *AcknowledgedPawn->GetName()));

	ALyraPlayerState* LyraPlayerState = GetLyraPlayerState();
	if (nullptr != LyraPlayerState)
	{
		NEON_UE_LOG(this, LogLyra, Log, TEXT("ZLF->Net->Server->OnReLoginFinished, UID=%lld"), LyraPlayerState->GetPlayerUID());
	}

	ALyraCharacter* LyraCharacter = Cast<ALyraCharacter>(GetCharacter());
	if (nullptr != LyraCharacter)
	{
		// 重置移动组件状态
		UCharacterMovementComponent* CharacterMovementComponent = Cast<UCharacterMovementComponent>(LyraCharacter->GetMovementComponent());
		if (nullptr != CharacterMovementComponent)
		{
			CharacterMovementComponent->ResetPredictionData_Server();
			CharacterMovementComponent->GetPredictionData_Server();
		}


		// 强制游戏状态
		OnPossess(LyraCharacter);
		/*
		if (StateName == NAME_Playing)`
		{
			ClientRestart_Implementation(LyraCharacter);
			ClientGotoState(NAME_Playing);
		}
		*/

		if (ServerReLoginFinishedDelegate.IsBound())
		{
			ServerReLoginFinishedDelegate.Broadcast(this);
		}

		// 重新登录结束
		ClientReLoginFinished();
	}
}

void ALyraPlayerController::ClientReLoginFinished_Implementation()
{
	NEON_UE_LOG(this, LogLyra, Log, TEXT("ZLF->Net->Client->ClientReLoginFinished_Implementation, AcknowledgedPawn=%s"), (AcknowledgedPawn == nullptr ? TEXT("nullptr") : *AcknowledgedPawn->GetName()));

	if (ClientReLoginFinishedDelegate.IsBound())
	{
		ClientReLoginFinishedDelegate.Broadcast(this);
	}
}

void ALyraPlayerController::AcknowledgePossessionOnRelogin(APawn* InPawn)
{
	NEON_UE_LOG(this, LogLyra, Log, TEXT("ZLF->Net->AcknowledgePossessionOnRelogin, OldAcknowledgedPawn = %s, NewAcknowledgedPawn = %s"), 
		(AcknowledgedPawn == nullptr ? TEXT("nullptr") : *AcknowledgedPawn->GetName()), (InPawn == nullptr ? TEXT("nullptr") : *InPawn->GetName()));

	ALyraPlayerState* LyraPlayerState = GetLyraPlayerState();
	if (nullptr != LyraPlayerState)
	{
		NEON_UE_LOG(this, LogLyra, Log, TEXT("ZLF->Net->AcknowledgePossessionOnRelogin, UID=%lld"), LyraPlayerState->GetPlayerUID());
	}

	AcknowledgedPawn = InPawn;
	if (HasAuthority())
	{
		WantAcknowledgePawnOnRelogin = InPawn;
		MARK_PROPERTY_DIRTY_FROM_NAME(ALyraPlayerController, WantAcknowledgePawnOnRelogin, this);

		GetReLoginInfo().ReLoginCount = LyraPlayerState->GetReLoginCount();
		ALyraCharacter* LyraCharacter = Cast<ALyraCharacter>(GetCharacter());
		if (nullptr != LyraCharacter)
		{
			GetReLoginInfo().ActorLocation = LyraCharacter->GetActorLocation();
		}

		MARK_PROPERTY_DIRTY_FROM_NAME(ALyraPlayerController, ReLoginInfo, this);
	}
}

void ALyraPlayerController::ClientAcknowledgePossessionOnRelogin_Implementation(APawn* InPawn)
{
	AcknowledgePossessionOnRelogin(InPawn);
}

void ALyraPlayerController::ServerAcknowledgePossessionOnRelogin_Implementation(APawn* InPawn)
{
	if (InPawn == WantAcknowledgePawnOnRelogin)
	{
		ClientAcknowledgePossessionOnRelogin(InPawn);
		OnReLoginFinished();
		NEON_UE_LOG(this, LogLyra, Log, TEXT("ZLF->Net->Server->ClientOnReLoginFinished success ......"));
	}
	else
	{
		NEON_UE_LOG(this, LogLyra, Error, TEXT("ZLF->Net->Server->ClientOnReLoginFinished failed ......"));
	}
}

void ALyraPlayerController::OnRep_WantAcknowledgePawnOnRelogin()
{
	NEON_UE_LOG(this, LogLyra, Log, TEXT("ZLF->Net->Client->OnRep_WantAcknowledgePawnOnRelogin, WantAcknowledgePawnOnRelogin = %s"),
		(WantAcknowledgePawnOnRelogin == nullptr ? TEXT("nullptr") : *WantAcknowledgePawnOnRelogin->GetName()));

	ServerAcknowledgePossessionOnRelogin(WantAcknowledgePawnOnRelogin);
	if (nullptr != WantAcknowledgePawnOnRelogin)
	{
		bRequiredReLogin = false;
	}
	
	ALyraCharacter* LyraCharacter = Cast<ALyraCharacter>(GetCharacter());
	if (nullptr != LyraCharacter)
	{
		// ClientRestart(LyraCharacter);
		/*
		ULyraHeroComponent* LyraHeroComponent = Cast<ULyraHeroComponent>(LyraCharacter->FindComponentByClass(ULyraHeroComponent::StaticClass()));
		if (nullptr != LyraHeroComponent)
		{
			LyraHeroComponent->CheckDefaultInitialization();
		}
		*/
	}
}

void ALyraPlayerController::OnNetCleanup(class UNetConnection* Connection)
{
	NEON_UE_LOG(this, LogLyra, Log, TEXT("ZLF->Net->OnNetCleanup[%s] player[%llu] disconnected"), ANSI_TO_TCHAR(__FUNCTION__), nullptr != GetLyraPlayerState() ? GetLyraPlayerState()->GetPlayerUID() : 0);

	if (GetLocalRole() == ROLE_Authority && Connection != nullptr)
	{
		
	}

	UNeonDsLogicSubsystem* NeonDsLogicSubsystem = UNeonDsLogicSubsystem::Get(this);
	if (nullptr != NeonDsLogicSubsystem)
	{
		NeonDsLogicSubsystem->OnPlayerDisconnected(this);
	}

	if (GetLocalRole() == ROLE_Authority)
	{
		// TODO: 未来如果有载具, 一般服务器要执行强制下载具的流程
		ServerOnNetCleanupDelegate.Broadcast(this);
	}

	ALyraPlayerState* LyraPlayerState = GetLyraPlayerState();
	if (IsValid(LyraPlayerState))
	{
		if (LyraPlayerState->IsQuitMatchOnServer())
		{
			if (LyraPlayerState->IsFullyQuitedMatch())
			{
				Super::OnNetCleanup(Connection);
			}
		}
		Player = nullptr;
		NetConnection = nullptr;
	}
	else
	{
		// 不存在PlayerState, 必须要Cleanup
		Super::OnNetCleanup(Connection);
	}
}

void ALyraPlayerController::OnRep_ReLoginInfo()
{
	if (ReLoginInfo.ReLoginCount > 0)
	{
		ReLoginInfo.ReLoginCount = 0;

		bRequiredReLogin = true;
		if (nullptr != GetCharacter())
		{
			ULyraCharacterMovementComponent* LyraCharacterMovementComponent = Cast<ULyraCharacterMovementComponent>(GetCharacter()->GetCharacterMovement());
			if (nullptr != LyraCharacterMovementComponent)
			{
				LyraCharacterMovementComponent->SetBlockRootMotion(true);
			}
		}
		
		float TicktimeSec = 10.0f;
		GetWorld()->GetTimerManager().SetTimer(ReLoginTimerHandle, [this]
			{
				if (IsValid(this) && IsValid(GetCharacter()))
				{
					ULyraCharacterMovementComponent* LyraCharacterMovementComponent = Cast<ULyraCharacterMovementComponent>(GetCharacter()->GetCharacterMovement());
					if (nullptr != LyraCharacterMovementComponent)
					{
						LyraCharacterMovementComponent->SetBlockRootMotion(false);
					}
				}
			}, TicktimeSec, false);
		
		// 显示重连tips
		if (UNeonClientScriptSystemMgr * CientSysMgr = UNeonClientScriptSystemMgr::Get(this))
		{
			if (UClientCppCallAs * CppCallAsProxy = CientSysMgr->GetCppCallAsProxy())
			{
				CppCallAsProxy->ShowReconnectTips(TicktimeSec);
			}
		}
	}
}
#pragma endregion

#pragma region DS
void ALyraPlayerController::WarComplete_Implementation()
{
	if (IOnlineSubsystem* OSS = IOnlineSubsystem::Get())
	{
		if (IOnlineSessionPtr SessionInterface = OSS->GetSessionInterface())
		{
			FNamedOnlineSession* Session = SessionInterface->GetNamedSession(NAME_GameSession);
			if (Session)
			{
				Session->SessionSettings.bShouldAdvertise = false;
				Session->SessionSettings.bIsLANMatch = false;
				Session->SessionSettings.Set(FName(TEXT("WARCOMPLETE")), true, EOnlineDataAdvertisementType::ViaOnlineService);
				SessionInterface->UpdateSession(NAME_GameSession, Session->SessionSettings, true);
				NEON_UE_LOG(this, LogLyra, Warning, TEXT("UNeonPlayerRespawnComponent::WarComplete Set SessionSettings.bShouldAdvertise false"), *GetName());
			}
		}
	}
}
#pragma endregion


#pragma region Character3C
void ALyraPlayerController::ServerSetSprintMode_Implementation(int InValue)
{
	ALyraCharacter* LyraCharacter = Cast<ALyraCharacter>(GetCharacter());
	if (nullptr != LyraCharacter)
	{
		if (LyraCharacter->bHoldSprint)
		{
			LyraCharacter->bHoldSprint = false;
		}
		else
		{
			LyraCharacter->bHoldSprint = true;
		}
	}
}
#pragma endregion

//////////////////////////////////////////////////////////////////////
// ALyraReplayPlayerController


void ALyraReplayPlayerController::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	// The state may go invalid at any time due to scrubbing during a replay
	if (!IsValid(FollowedPlayerState))
	{
		UWorld* World = GetWorld();

		// Listen for changes for both recording and playback
		if (ALyraGameState* GameState = Cast<ALyraGameState>(World->GetGameState()))
		{
			if (!GameState->OnRecorderPlayerStateChangedEvent.IsBoundToObject(this))
			{
				GameState->OnRecorderPlayerStateChangedEvent.AddUObject(this, &ThisClass::RecorderPlayerStateUpdated);
			}
			if (APlayerState* RecorderState = GameState->GetRecorderPlayerState())
			{
				RecorderPlayerStateUpdated(RecorderState);
			}
		}
	}
}

void ALyraReplayPlayerController::SmoothTargetViewRotation(APawn* TargetPawn, float DeltaSeconds)
{
	// Default behavior is to interpolate to TargetViewRotation which is set from APlayerController::TickActor but it's not very smooth

	Super::SmoothTargetViewRotation(TargetPawn, DeltaSeconds);
}

bool ALyraReplayPlayerController::ShouldRecordClientReplay()
{
	return false;
}

void ALyraReplayPlayerController::RecorderPlayerStateUpdated(APlayerState* NewRecorderPlayerState)
{
	if (NewRecorderPlayerState)
	{
		FollowedPlayerState = NewRecorderPlayerState;

		// Bind to when pawn changes and call now
		NewRecorderPlayerState->OnPawnSet.AddUniqueDynamic(this, &ALyraReplayPlayerController::OnPlayerStatePawnSet);
		OnPlayerStatePawnSet(NewRecorderPlayerState, NewRecorderPlayerState->GetPawn(), nullptr);
	}
}

void ALyraReplayPlayerController::OnPlayerStatePawnSet(APlayerState* ChangedPlayerState, APawn* NewPlayerPawn, APawn* OldPlayerPawn)
{
	if (ChangedPlayerState == FollowedPlayerState)
	{
		SetViewTarget(NewPlayerPawn);
	}
}

