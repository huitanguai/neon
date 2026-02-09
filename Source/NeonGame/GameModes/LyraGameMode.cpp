// Copyright Epic Games, Inc. All Rights Reserved.

#include "LyraGameMode.h"
#include "AssetRegistry/AssetData.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "LyraLogChannels.h"
#include "Misc/CommandLine.h"
#include "System/Asset/NeonAssetManager.h"
#include "LyraGameState.h"
#include "System/LyraGameSession.h"
#include "Player/LyraPlayerController.h"
#include "Player/LyraPlayerBotController.h"
#include "Player/LyraPlayerState.h"
#include "Player/LyraCheatManager.h"
#include "Character/LyraCharacter.h"
#include "UI/LyraHUD.h"
#include "Character/LyraPawnExtensionComponent.h"
#include "Character/LyraPawnData.h"
#include "GameModes/LyraWorldSettings.h"
#include "GameModes/LyraExperienceDefinition.h"
#include "GameModes/LyraExperienceManagerComponent.h"
#include "GameModes/LyraUserFacingExperienceDefinition.h"
#include "Kismet/GameplayStatics.h"
#include "Development/LyraDeveloperSettings.h"
#include "Player/LyraPlayerSpawningManagerComponent.h"
#include "CommonUserSubsystem.h"
#include "CommonSessionSubsystem.h"
#include "TimerManager.h"
#include "GameMapsSettings.h"
#include "Character/NeonPawnDataConfig.h"
#include "Components/CapsuleComponent.h"
#include "DataRegistrySubsystem.h"
#include "Algo/RandomShuffle.h"
#include "WorldPartition/DataLayer/DataLayerManager.h"
#include "GameModes/LyraWorldSettings.h"
#include "Base/NeonGameTypes.h"
#include "Misc/ConfigCacheIni.h"
#include "Player/NeonPlayerRespawnComponent.h"
#include "Engine/OverlapResult.h"
#include "Tools/NeonBlueprintFunctionLibrary.h"
#include "GameModes/PlayerNameColorData.h"
#include "Kismet/KismetMathLibrary.h"
#include "Sockets.h"
#include "SocketSubsystem.h"
#include "Engine/World.h"
#include "GameFramework/PlayerStart.h"
#include "EngineUtils.h"
#include "Engine/PlayerStartPIE.h"
#include "OnlineSubsystem.h"
#include "OnlineSessionSettings.h"
#include "OnlineSubsystemUtils.h"
#include "AI/Volume/NeonAIVolume_BossArea.h"
#include "AI/Volume/NeonRestartSpawnVolume.h"
#include "GameModes/RespawnPipeline/NeonRespawnPipelineAsset.h"
#include "Interfaces/OnlineSessionInterface.h"
#include "Player/NeonHeroSkillDefine.h"
#include "WorldPartition/WorldPartitionSubsystem.h"
#include "NeonDsLogic/NeonDsLogicSubsystem.h"
#include "Engine/NetConnection.h"
#include "NeonSystems/NeonInteractDevice/NeonInteractDeviceSubsystem.h"
#include "AbilitySystem/Abilities/Hero/Hero1004/NeonCommandCenter.h" 
#include "Net/DataChannel.h"
// Bitingqi modify begain: #81148
#include "Item/ItemInteract/FirePoint/FirePointBase.h"
// Bitingqi modify end: #81148

#include "Tools/NeonLogSetting.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(LyraGameMode)

DECLARE_CYCLE_STAT(TEXT("NeonGameMode CreateHero"), STAT_Neon_CreateHero, STATGROUP_Game);

ALyraGameMode::ALyraGameMode(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	GameStateClass = ALyraGameState::StaticClass();
	GameSessionClass = ALyraGameSession::StaticClass();
	PlayerControllerClass = ALyraPlayerController::StaticClass();
	ReplaySpectatorPlayerControllerClass = ALyraReplayPlayerController::StaticClass();
	PlayerStateClass = ALyraPlayerState::StaticClass();
	DefaultPawnClass = ALyraCharacter::StaticClass();
	HUDClass = ALyraHUD::StaticClass();
}

const ULyraPawnData* ALyraGameMode::GetPawnDataForController(const AController* InController) const
{
	// See if pawn data is already set on the player state
	if (InController != nullptr)
	{
		if (const ALyraPlayerState* LyraPS = InController->GetPlayerState<ALyraPlayerState>())
		{
			if (const ULyraPawnData* PawnData = LyraPS->GetPawnData<ULyraPawnData>())
			{
				return PawnData;
			}
		}
	}

	// If not, fall back to the the default for the current experience
	check(GameState);
	ULyraExperienceManagerComponent* ExperienceComponent = GameState->FindComponentByClass<ULyraExperienceManagerComponent>();
	check(ExperienceComponent);

	if (ExperienceComponent->IsExperienceLoaded())
	{
		const ULyraExperienceDefinition* Experience = ExperienceComponent->GetCurrentExperienceChecked();
		if (Experience->GetDefaultPawnData() != nullptr)
		{
			return Experience->GetDefaultPawnData();
		}

		// Experience is loaded and there's still no pawn data, fall back to the default for now
		return UNeonAssetManager::Get().GetDefaultPawnData();
	}

	// Experience not loaded yet, so there is no pawn data to be had
	return nullptr;
}

const ULyraPawnData* ALyraGameMode::GetPawnDataForCharacter(const ACharacter* InCharacter) const
{
	// If not, fall back to the the default for the current experience
	check(GameState);
	ULyraExperienceManagerComponent* ExperienceComponent = GameState->FindComponentByClass<ULyraExperienceManagerComponent>();
	check(ExperienceComponent);
	
	if (ExperienceComponent->IsExperienceLoaded())
	{
		const ULyraExperienceDefinition* Experience = ExperienceComponent->GetCurrentExperienceChecked();
		if (InCharacter && Experience->PawnDataConfig != nullptr)
		{
			const UClass* PawnClass = InCharacter->GetClass();
			TMap<TSoftClassPtr<ANeonCharacterBase>, TSoftObjectPtr<ULyraPawnData>> ConfigMap = Experience->PawnDataConfig->PawnDataMap;
			for (auto& Elem : ConfigMap)
			{
				// 直接Get()，软引用在Bundle加载完毕，已经进入内存
				const UClass* MatchingPawnClass = Elem.Key.Get();
				if (MatchingPawnClass && PawnClass == MatchingPawnClass)
				{
					ULyraPawnData* PawnData = Elem.Value.Get();
					if (PawnData)
					{
						return PawnData;
					}
				}
			}
		}
		
		if (Experience->GetDefaultPawnData() != nullptr)
		{
			return Experience->GetDefaultPawnData();
		}

		// Experience is loaded and there's still no pawn data, fall back to the default for now
		return UNeonAssetManager::Get().GetDefaultPawnData();
	}

	// Experience not loaded yet, so there is no pawn data to be had
	return nullptr;
}

void ALyraGameMode::InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage)
{
	NEON_UE_LOG(this, LogLyra, Log, TEXT("%hs,MapName %s Options %s"), __FUNCTION__, *MapName, *Options);
	Super::InitGame(MapName, Options, ErrorMessage);

	// Wait for the next frame to give time to initialize startup settings
	GetWorld()->GetTimerManager().SetTimerForNextTick(this, &ThisClass::HandleMatchAssignmentIfNotExpectingOne);

	// Listen PostLoadMap Event
	PostLoadMapDelegateHandle = FCoreUObjectDelegates::PostLoadMapWithWorld.AddUObject(this, &ALyraGameMode::OnPostLoadMapWithWorld);

#if WITH_EDITOR
	if (GetWorld()->IsNetMode(ENetMode::NM_Standalone))
	{
		// 解决Standalone模式下, PostLoadMapWithWorld委托不触发的问题
		IsMapLoaded = true;
	}
#endif
}

void ALyraGameMode::HandleMatchAssignmentIfNotExpectingOne()
{
	FPrimaryAssetId ExperienceId;
	FString ExperienceIdSource;

	// Precedence order (highest wins)
	//  - Matchmaking assignment (if present)
	//  - URL Options override
	//  - Developer Settings (PIE only)
	//  - Command Line override
	//  - World Settings
	//  - Dedicated server
	//  - Default experience

	UWorld* World = GetWorld();

	if (!ExperienceId.IsValid() && UGameplayStatics::HasOption(OptionsString, TEXT("Experience")))
	{
		const FString ExperienceFromOptions = UGameplayStatics::ParseOption(OptionsString, TEXT("Experience"));
		ExperienceId = FPrimaryAssetId(FPrimaryAssetType(ULyraExperienceDefinition::StaticClass()->GetFName()), FName(*ExperienceFromOptions));
		ExperienceIdSource = TEXT("OptionsString");
	}

	if (!ExperienceId.IsValid() && World->IsPlayInEditor())
	{
		ExperienceId = GetDefault<ULyraDeveloperSettings>()->ExperienceOverride;
		ExperienceIdSource = TEXT("DeveloperSettings");
	}

	// see if the command line wants to set the experience
	if (!ExperienceId.IsValid())
	{
		FString ExperienceFromCommandLine;
		if (FParse::Value(FCommandLine::Get(), TEXT("Experience="), ExperienceFromCommandLine))
		{
			ExperienceId = FPrimaryAssetId::ParseTypeAndName(ExperienceFromCommandLine);
			if (!ExperienceId.PrimaryAssetType.IsValid())
			{
				ExperienceId = FPrimaryAssetId(FPrimaryAssetType(ULyraExperienceDefinition::StaticClass()->GetFName()), FName(*ExperienceFromCommandLine));
			}
			ExperienceIdSource = TEXT("CommandLine");
		}
	}

	// see if the world settings has a default experience
	if (!ExperienceId.IsValid())
	{
		if (ALyraWorldSettings* TypedWorldSettings = Cast<ALyraWorldSettings>(GetWorldSettings()))
		{
			ExperienceId = TypedWorldSettings->GetDefaultGameplayExperience();
			ExperienceIdSource = TEXT("WorldSettings");
		}
	}

	UNeonAssetManager& AssetManager = UNeonAssetManager::Get();
	FAssetData Dummy;
	if (ExperienceId.IsValid() && !AssetManager.GetPrimaryAssetData(ExperienceId, /*out*/ Dummy))
	{
		NEON_UE_LOG(this, LogLyraExperience, Error, TEXT("EXPERIENCE: Wanted to use %s but couldn't find it, falling back to the default)"), *ExperienceId.ToString());
		ExperienceId = FPrimaryAssetId();
	}

	if (IsRunningDedicatedServer())
	{
		//HostDedicatedServerMatch(ECommonSessionOnlineMode::Online);
		CreatePublicSession();
	}
	
	// Final fallback to the default experience
	if (!ExperienceId.IsValid())
	{

		//@TODO: Pull this from a config setting or something
		ExperienceId = FPrimaryAssetId(FPrimaryAssetType("LyraExperienceDefinition"), FName("B_LyraDefaultExperience"));
		ExperienceIdSource = TEXT("Default");
	}

	OnMatchAssignmentGiven(ExperienceId, ExperienceIdSource);
}

bool ALyraGameMode::TryDedicatedServerLogin()
{
	// Some basic code to register as an active dedicated server, this would be heavily modified by the game
	FString DefaultMap = UGameMapsSettings::GetGameDefaultMap();
	UWorld* World = GetWorld();
	UGameInstance* GameInstance = GetGameInstance();
	if (GameInstance && World && World->GetNetMode() == NM_DedicatedServer /* && World->URL.Map == DefaultMap */)
	{
		// Only register if this is the default map on a dedicated server
		UCommonUserSubsystem* UserSubsystem = GameInstance->GetSubsystem<UCommonUserSubsystem>();

		// Dedicated servers may need to do an online login
		UserSubsystem->OnUserInitializeComplete.AddDynamic(this, &ALyraGameMode::OnUserInitializedForDedicatedServer);

		// There are no local users on dedicated server, but index 0 means the default platform user which is handled by the online login code
		if (!UserSubsystem->TryToLoginForOnlinePlay(0))
		{
			OnUserInitializedForDedicatedServer(nullptr, false, FText(), ECommonUserPrivilege::CanPlayOnline, ECommonUserOnlineContext::Default);
		}

		return true;
	}

	return false;
}

void ALyraGameMode::HostDedicatedServerMatch(ECommonSessionOnlineMode OnlineMode)
{
	NEON_UE_LOG(this, LogLyraExperience, Log, TEXT("ALyraGameMode::HostDedicatedServerMatch"));

	FPrimaryAssetType UserExperienceType = ULyraUserFacingExperienceDefinition::StaticClass()->GetFName();
	
	// Figure out what UserFacingExperience to load
	FPrimaryAssetId UserExperienceId;
	FString UserExperienceFromCommandLine;
	if (FParse::Value(FCommandLine::Get(), TEXT("UserExperience="), UserExperienceFromCommandLine) ||
		FParse::Value(FCommandLine::Get(), TEXT("Playlist="), UserExperienceFromCommandLine))
	{
		UserExperienceId = FPrimaryAssetId::ParseTypeAndName(UserExperienceFromCommandLine);
		if (!UserExperienceId.PrimaryAssetType.IsValid())
		{
			UserExperienceId = FPrimaryAssetId(FPrimaryAssetType(UserExperienceType), FName(*UserExperienceFromCommandLine));
		}
	}	

	TArray<FPrimaryAssetId> AssetList;
	UAssetManager::Get().GetPrimaryAssetIdList(UserExperienceType, AssetList);
	if (AssetList.Num() <= 0)
	{
		NEON_UE_LOG(this, LogLyra, Warning, TEXT("Found %d UserExperience assets"), AssetList.Num());
		return;
	}

	// Search for the matching experience, it's fine to force load them because we're in dedicated server startup
	UNeonAssetManager& AssetManager = UNeonAssetManager::Get();
	TSharedPtr<FStreamableHandle> Handle = AssetManager.LoadPrimaryAssetsWithType(UserExperienceType);
	if (Handle.IsValid())
	{
		Handle->WaitUntilComplete();
	}
	

	TArray<UObject*> UserExperiences;
	AssetManager.GetPrimaryAssetObjectList(UserExperienceType, UserExperiences);
	ULyraUserFacingExperienceDefinition* FoundExperience = nullptr;
	ULyraUserFacingExperienceDefinition* DefaultExperience = nullptr;

	for (UObject* Object : UserExperiences)
	{
		ULyraUserFacingExperienceDefinition* UserExperience = Cast<ULyraUserFacingExperienceDefinition>(Object);
		if (ensure(UserExperience))
		{
			FPrimaryAssetId AId = UserExperience->GetPrimaryAssetId();
			if (AId == UserExperienceId)
			{
				FoundExperience = UserExperience;
				break;
			}
			
			if (UserExperience->bIsDefaultExperience && DefaultExperience == nullptr)
			{
				DefaultExperience = UserExperience;
			}
		}
	}

	if (FoundExperience == nullptr)
	{
		FoundExperience = DefaultExperience;
	}
	
	UGameInstance* GameInstance = GetGameInstance();
	if (FoundExperience && GameInstance)
	{
		// Actually host the game
		UCommonSession_HostSessionRequest* HostRequest = FoundExperience->CreateHostingRequest(this);
		if (ensure(HostRequest))
		{
			HostRequest->OnlineMode = OnlineMode;
			// TODO override other parameters?

			UCommonSessionSubsystem* SessionSubsystem = GameInstance->GetSubsystem<UCommonSessionSubsystem>();
			if (!SessionSubsystem->HasActiveSession())
			{
				HostRequest->IP = UNeonBlueprintFunctionLibrary::GetLocalIP();

				GetWarInfo(
					HostRequest->CreaterPlayerUID,
					HostRequest->MaxPlayerCount,
					HostRequest->DifficultyLevel,
					HostRequest->WarName,
					HostRequest->WarMapName
				);

				////获取难度
				//EGameDifficultyLevel DifficultyLevel = UNeonBlueprintFunctionLibrary::GetGameDifficultyLevel(GetWorld());
				//static const UEnum* EnumPtr = StaticEnum<EGameDifficultyLevel>();
				//HostRequest->DifficultyLevel = EnumPtr->GetDisplayNameTextByValue(static_cast<int64>(DifficultyLevel)).ToString();

				SessionSubsystem->HostSession(nullptr, HostRequest);
			}
			
			// This will handle the map travel
		}
	}

}

void ALyraGameMode::OnUserInitializedForDedicatedServer(const UCommonUserInfo* UserInfo, bool bSuccess, FText Error, ECommonUserPrivilege RequestedPrivilege, ECommonUserOnlineContext OnlineContext)
{
	UGameInstance* GameInstance = GetGameInstance();
	if (GameInstance)
	{
		// Unbind
		UCommonUserSubsystem* UserSubsystem = GameInstance->GetSubsystem<UCommonUserSubsystem>();
		UserSubsystem->OnUserInitializeComplete.RemoveDynamic(this, &ALyraGameMode::OnUserInitializedForDedicatedServer);

		// Dedicated servers do not require user login, but some online subsystems may expect it
		if (bSuccess && ensure(UserInfo))
		{
			NEON_UE_LOG(this, LogLyraExperience, Log, TEXT("Dedicated server user login succeeded for id %s, starting online server"), *UserInfo->GetNetId().ToString());
		}
		else
		{
			NEON_UE_LOG(this, LogLyraExperience, Log, TEXT("Dedicated server user login unsuccessful, starting online server as login is not required"));
		}
		
		HostDedicatedServerMatch(ECommonSessionOnlineMode::Online);
	}
}

void ALyraGameMode::OnMatchAssignmentGiven(FPrimaryAssetId ExperienceId, const FString& ExperienceIdSource)
{
	if (ExperienceId.IsValid())
	{
		NEON_UE_LOG(this, LogLyraExperience, Log, TEXT("Identified experience %s (Source: %s)"), *ExperienceId.ToString(), *ExperienceIdSource);

		ULyraExperienceManagerComponent* ExperienceComponent = GameState->FindComponentByClass<ULyraExperienceManagerComponent>();
		check(ExperienceComponent);
		ExperienceComponent->SetCurrentExperience(ExperienceId);
	}
	else
	{
		NEON_UE_LOG(this, LogLyraExperience, Error, TEXT("Failed to identify experience, loading screen will stay up forever"));
	}
}

void ALyraGameMode::OnExperienceLoaded(const ULyraExperienceDefinition* CurrentExperience)
{
	// Spawn any players that are already attached
	//@TODO: Here we're handling only *player* controllers, but in GetDefaultPawnClassForController_Implementation we skipped all controllers
	// GetDefaultPawnClassForController_Implementation might only be getting called for players anyways
	for (FConstPlayerControllerIterator Iterator = GetWorld()->GetPlayerControllerIterator(); Iterator; ++Iterator)
	{
		APlayerController* PC = Cast<APlayerController>(*Iterator);
		if ((PC != nullptr) && (PC->GetPawn() == nullptr))
		{
			if (PlayerCanRestart(PC))
			{
				RestartPlayer(PC);
			}
		}
	}

	StartWaitWorldPartition();
}

bool ALyraGameMode::IsExperienceLoaded() const
{
	check(GameState);
	ULyraExperienceManagerComponent* ExperienceComponent = GameState->FindComponentByClass<ULyraExperienceManagerComponent>();
	check(ExperienceComponent);

	return ExperienceComponent->IsExperienceLoaded();
}

UClass* ALyraGameMode::GetDefaultPawnClassForController_Implementation(AController* InController)
{
	if (const ULyraPawnData* PawnData = GetPawnDataForController(InController))
	{
		if (PawnData->PawnClass)
		{
			return PawnData->PawnClass;
		}
	}

	return Super::GetDefaultPawnClassForController_Implementation(InController);
}

APawn* ALyraGameMode::SpawnDefaultPawnAtTransform_Implementation(AController* NewPlayer, const FTransform& SpawnTransform)
{
	FActorSpawnParameters SpawnInfo;
	SpawnInfo.Instigator = GetInstigator();
	SpawnInfo.ObjectFlags |= RF_Transient;	// Never save the default player pawns into a map.
	SpawnInfo.bDeferConstruction = true;

	if (UClass* PawnClass = GetDefaultPawnClassForController(NewPlayer))
	{
		if (APawn* SpawnedPawn = GetWorld()->SpawnActor<APawn>(PawnClass, SpawnTransform, SpawnInfo))
		{
			if (ULyraPawnExtensionComponent* PawnExtComp = ULyraPawnExtensionComponent::FindPawnExtensionComponent(SpawnedPawn))
			{
				if (const ULyraPawnData* PawnData = GetPawnDataForController(NewPlayer))
				{
					PawnExtComp->SetPawnData(PawnData);
				}
				else
				{
					NEON_UE_LOG(this, LogLyra, Error, TEXT("Game mode was unable to set PawnData on the spawned pawn [%s]."), *GetNameSafe(SpawnedPawn));
				}
			}

			SpawnedPawn->FinishSpawning(SpawnTransform);

			return SpawnedPawn;
		}
		else
		{
			NEON_UE_LOG(this, LogLyra, Error, TEXT("Game mode was unable to spawn Pawn of class [%s] at [%s]."), *GetNameSafe(PawnClass), *SpawnTransform.ToHumanReadableString());
		}
	}
	else
	{
		NEON_UE_LOG(this, LogLyra, Error, TEXT("Game mode was unable to spawn Pawn due to NULL pawn class."));
	}

	return nullptr;
}

bool ALyraGameMode::ShouldSpawnAtStartSpot(AController* Player)
{
	// We never want to use the start spot, always use the spawn management component.
	return false;
}

void ALyraGameMode::HandleStartingNewPlayer_Implementation(APlayerController* NewPlayer)
{
	// Delay starting new players until the experience has been loaded
	// (players who log in prior to that will be started by OnExperienceLoaded)
	if (IsExperienceLoaded())
	{
		Super::HandleStartingNewPlayer_Implementation(NewPlayer);
	}
}

AActor* ALyraGameMode::ChoosePlayerStart_Implementation(AController* Player)
{
	if (ULyraPlayerSpawningManagerComponent* PlayerSpawningComponent = GameState->FindComponentByClass<ULyraPlayerSpawningManagerComponent>())
	{
		// 通过出生管理组件选择出生点
		AActor* StartSpot = PlayerSpawningComponent->ChoosePlayerStart(Player);
		if(IsValid(StartSpot)) return StartSpot;
	}

	// 由ALyraGameMode::RestartPlayerAtPlayerStart()选取出生点
	// return Super::ChoosePlayerStart_Implementation(Player);
	return ChooseHeroStart_Implementation(Player);
}

void ALyraGameMode::FinishRestartPlayer(AController* NewPlayer, const FRotator& StartRotation)
{
	if (ULyraPlayerSpawningManagerComponent* PlayerSpawningComponent = GameState->FindComponentByClass<ULyraPlayerSpawningManagerComponent>())
	{
		PlayerSpawningComponent->FinishRestartPlayer(NewPlayer, StartRotation);
	}

	Super::FinishRestartPlayer(NewPlayer, StartRotation);
}

bool ALyraGameMode::PlayerCanRestart_Implementation(APlayerController* Player)
{
	return ControllerCanRestart(Player);
}

bool ALyraGameMode::ControllerCanRestart(AController* Controller)
{
	if (APlayerController* PC = Cast<APlayerController>(Controller))
	{	
		if (!Super::PlayerCanRestart_Implementation(PC))
		{
			return false;
		}
	}
	else
	{
		// Bot version of Super::PlayerCanRestart_Implementation
		if ((Controller == nullptr) || Controller->IsPendingKillPending())
		{
			return false;
		}
	}

	if (ULyraPlayerSpawningManagerComponent* PlayerSpawningComponent = GameState->FindComponentByClass<ULyraPlayerSpawningManagerComponent>())
	{
		return PlayerSpawningComponent->ControllerCanRestart(Controller);
	}

	return true;
}

void ALyraGameMode::RestartPlayerAtPlayerStart(AController* NewPlayer, AActor* StartSpot)
{
	if (!NewPlayer || NewPlayer->IsPendingKillPending())
	{
		NEON_UE_LOG(this, LogNeonBase, Error, TEXT("%hs Player is nullptr or IsPendingKillPending"), __FUNCTION__);
		return;
	}

	if (!StartSpot)
	{
		NEON_UE_LOG(this, LogNeonBase, Error, TEXT("%hs PlayerStart not found"), __FUNCTION__);
		return;
	}

	NEON_UE_LOG(this, LogNeonBase, Verbose, TEXT("%hs for PlayerName: %s"), __FUNCTION__, (NewPlayer&&NewPlayer->PlayerState) ? *(NewPlayer->PlayerState->GetPlayerName()) : TEXT("Unknown"));

	if (MustSpectate(Cast<APlayerController>(NewPlayer)))
	{
		NEON_UE_LOG(this, LogNeonBase, Log, TEXT("%hs Tried to restart a spectator-only player!"), __FUNCTION__);
		return;
	}
	//RespawnComponent是不是已经选好点
	// 通过PlayerState获取上一次死亡的位置
	ALyraPlayerState* LyraPlayerState = NewPlayer->GetPlayerState<ALyraPlayerState>();
	if (nullptr == LyraPlayerState)
	{
		NEON_UE_LOG(this, LogNeonBase, Log, TEXT("%hs, During player spawn, PlayerState invalid"), __FUNCTION__);
		return;
	}

	APlayerController* PlayerController = LyraPlayerState->GetPlayerController();
	if (nullptr == PlayerController)
	{
		NEON_UE_LOG(this, LogNeonBase, Log, TEXT("%hs, During player spawn, PlayerController invalid"), __FUNCTION__);
		return;
	}

	UNeonPlayerRespawnComponent* PlayerRespawnComponent = PlayerController->FindComponentByClass<UNeonPlayerRespawnComponent>();
	if (!IsValid(PlayerRespawnComponent))
	{
		NEON_UE_LOG(this, LogNeonBase, Log, TEXT("%hs, During player spawn, PlayerRespawnComponent invalid"), __FUNCTION__);
		return;
	}

	FTransform RespawnTransform;
	if(PlayerRespawnComponent->SpawnTransform.Identical(&FTransform::Identity, 0))
	{
		if (!GetRespawnPoint(NewPlayer, StartSpot, RespawnTransform))
		{
			NEON_UE_LOG(this, LogNeonBase, Log, TEXT("%hs, GetRespawnPoint failed"), __FUNCTION__);
			return;
		}
	}
	else
	{
		RespawnTransform = PlayerRespawnComponent->SpawnTransform;
	}
	APawn* Pawn;
	// 玩家复活于校正的位置
	if (CVarNeonCharacterDestroy.GetValueOnAnyThread() || !IsValid(NewPlayer->GetPawn()))
	{
		Pawn = SpawnHeroAtTransform(NewPlayer, RespawnTransform);
		NewPlayer->SetPawn(Pawn);

		// Tell the start spot it was used
		InitStartSpot(StartSpot, NewPlayer);
		FinishRestartPlayer(NewPlayer, RespawnTransform.Rotator());
	}
	else
	{
		Pawn = NewPlayer->GetPawn();
		if (IsValid(Pawn))
		{
			NewPlayer->SetPawn(Pawn);
			Pawn->SetActorLocation(RespawnTransform.GetLocation());
			if (ALyraCharacter* Char = Cast<ALyraCharacter>(Pawn))
			{
				Char->OnReSpawn();
			}
			PlayerRespawnComponent->InitInventoryOnPossessed();
		}
	}

	//重置出生点参数
	if (PlayerRespawnComponent)
	{
		PlayerRespawnComponent->ResetRespawnRuntimeParams();
	}
	NEON_UE_LOG(this, LogLyra, Log, TEXT("%hs, player spawn at safe pos: %s"), __FUNCTION__, *RespawnTransform.ToString());

	if (!IsValid(NewPlayer->GetPawn()))
	{
		// 玩家重生失败
		FailedToRestartPlayer(NewPlayer);
		NEON_UE_LOG(this, LogLyra, Log, TEXT("%hs, Player Failed To Restart !!!"), __FUNCTION__);
	}
}


bool ALyraGameMode::GetRespawnPoint(AController* NewPlayer, AActor* StartSpot, FTransform& RespawnTransform)
{

	// 获取出生点朝向
	FRotator SpawnRotation = StartSpot->GetActorRotation();
	if (IsValid(NewPlayer->GetPawn()) && CVarNeonCharacterDestroy.GetValueOnAnyThread())
	{
		// If we have an existing pawn, just use it's rotation
		SpawnRotation = NewPlayer->GetPawn()->GetActorRotation();
		FVector Location = NewPlayer->GetPawn()->GetActorLocation();
		NEON_UE_LOG(this, LogNeonBase, Warning, TEXT("%hs, New PlayerController existing pawn, location: %s"), __FUNCTION__, *(Location.ToString()));
		RespawnTransform = NewPlayer->GetPawn()->GetActorTransform();
		return true;
	}
	else
	{
		// Try to create a pawn to use of the default class for this player
		UClass* PawnClass = GetHeroClassForController(NewPlayer);
		if (PawnClass != nullptr)
		{
			bool bIsFallback = true;
			do
			{
				if (nullptr == PawnClass)
				{
					NEON_UE_LOG(this, LogNeonBase, Error, TEXT("%hs, During player spawn, PawnClass invalid"), __FUNCTION__);
					break;
				}

				ALyraCharacter* Character = PawnClass->GetDefaultObject<ALyraCharacter>();
				if (nullptr == Character)
				{
					NEON_UE_LOG(this, LogNeonBase, Error, TEXT("%hs, During player spawn, Character invalid"), __FUNCTION__);
					break;
				}

				UCapsuleComponent* CapsuleComponent = Character->GetCapsuleComponent();
				if (nullptr == CapsuleComponent)
				{
					NEON_UE_LOG(this, LogNeonBase, Error, TEXT("%hs, During player spawn, CapsuleComponent invalid"), __FUNCTION__);
					break;
				}

				// 通过PlayerState获取上一次死亡的位置
				ALyraPlayerState* LyraPlayerState = NewPlayer->GetPlayerState<ALyraPlayerState>();
				if (nullptr == LyraPlayerState)
				{
					NEON_UE_LOG(this, LogNeonBase, Error, TEXT("%hs, During player spawn, PlayerState invalid"), __FUNCTION__);
					break;
				}

				APlayerController* PlayerController = LyraPlayerState->GetPlayerController();
				if (nullptr == PlayerController)
				{
					NEON_UE_LOG(this, LogNeonBase, Error, TEXT("%hs, During player spawn, PlayerController invalid"), __FUNCTION__);
					break;
				}

				FVector OriginPoint = LyraPlayerState->GetLastDiedLocation();
				if (!StartSpot->IsA<APlayerStart>())
				{
					// 如果StartSpot不是玩家出生点类, 则以其位置作为搜索原点
					OriginPoint = StartSpot->GetActorLocation();
					NEON_UE_LOG(this, LogNeonBase, Log, TEXT("%hs, RespawnOrigin:  %s"), __FUNCTION__, *(OriginPoint.ToString()));
				}
				else
				{
					// 当玩家初次出生时, 不走候选点逻辑
					if (LyraPlayerState->GetLastDiedLocation().IsZero())
					{
						NEON_UE_LOG(this, LogNeonBase, Error, TEXT("%hs, During player spawn, GetLastDiedLocation is zero"), __FUNCTION__);
						break;
					}

					NEON_UE_LOG(this, LogNeonBase, Log, TEXT("%hs, LastDiedLocation:  %s"), __FUNCTION__, *(LyraPlayerState->GetLastDiedLocation().ToString()));
				}

				UNeonPlayerRespawnComponent* PlayerRespawnComponent = PlayerController->FindComponentByClass<UNeonPlayerRespawnComponent>();
				if (!IsValid(PlayerRespawnComponent))
				{
					NEON_UE_LOG(this, LogNeonBase, Error, TEXT("%hs, During player spawn, PlayerRespawnComponent invalid"), __FUNCTION__);
					break;
				}
				// 设置标记位
				bIsFallback = false;

				// if PlayerRespawnComponent exists, use respawn parameters in it
				FNeonRespawnLocationParams RespawnParams = FNeonRespawnLocationParams();
				if (PlayerRespawnComponent)
				{
					// 复活选点参数, 主要是地形判定规则
					RespawnParams = PlayerRespawnComponent->GetRespawnLocationParams();
				}
				else
				{
					NEON_UE_LOG(this, LogLyra, Error, TEXT("%hs, PlayerRespawnComponent invalid, using default respawn params"), __FUNCTION__);
				}

				// 获取角色胶囊体的高度与宽度
				float CapsuleHalfHeight = CapsuleComponent->GetScaledCapsuleHalfHeight();
				float CapsuleRadius = CapsuleComponent->GetScaledCapsuleRadius();

				//// 查找安全的出生点
				//FTransform RespawnTransform;
				bool bFind = FindSafeRespawnLocation(RespawnTransform, PlayerRespawnComponent, OriginPoint, RespawnParams, CapsuleHalfHeight, CapsuleRadius, StartSpot);
				if (!bFind)
				{
					FVector RespawnLocation = OriginPoint;
					FindLowestPriorityRespawnLocation(RespawnLocation, NewPlayer, OriginPoint, CapsuleHalfHeight, CapsuleRadius);
					RespawnTransform.SetLocation(RespawnLocation);
				}

				// 出生点位置修正
				FVector CorrectLocation = RespawnTransform.GetLocation();
				CorrectLocation.Z += CapsuleHalfHeight + RespawnParams.CapsuleZOffset;
				RespawnTransform.SetLocation(CorrectLocation);

				return true;
			} while (false);


			// 无法根据PlayerState获取出生点, 则在传入actor位置复活
			if (bIsFallback)
			{
				// 出生点位置修正
				FRotator CorrectRotation = StartSpot->GetActorRotation();
				CorrectRotation.Pitch = 0.f;
				CorrectRotation.Roll = 0.f;
				RespawnTransform = StartSpot->GetActorTransform();
				RespawnTransform.SetRotation(CorrectRotation.Quaternion());
				NEON_UE_LOG(this, LogLyra, Log, TEXT("%hs, player spawn at default, PlayerStart:%s, Position:%s"), __FUNCTION__, *(StartSpot->GetName()), *(StartSpot->GetActorLocation().ToString()));
				return true;
			}
		}
	}
	return false;
}

APlayerController* ALyraGameMode::FindPlayerControllerByUniqueNetId(const FUniqueNetId& UniqueId)
{
	if (!HasAuthority())
		return NULL;
	if (!IsValid(GameState))
		return NULL;
	if (!UniqueId.IsValid())
		return NULL;
	UWorld* World = GetWorld();
	if (!IsValid(World))
		return NULL;

	return GetPlayerControllerFromNetId(World, UniqueId);
}

APlayerState* ALyraGameMode::FindPlayerStateByUniqueNetId(const FUniqueNetId& UniqueId)
{
	if (!HasAuthority())
		return nullptr;
	if (!IsValid(GameState))
		return nullptr;
	if (!UniqueId.IsValid())
		return nullptr;

	for (int i = 0; i < GameState->PlayerArray.Num(); ++i)
	{
		if (IsValid(GameState->PlayerArray[i])
			&& GameState->PlayerArray[i]->GetUniqueId().IsValid() 
			&& *GameState->PlayerArray[i]->GetUniqueId() == UniqueId)
		{
			return GameState->PlayerArray[i];
		}
	}
	return nullptr;
}

ALyraPlayerController* ALyraGameMode::FindPlayerControllerByUID(uint64 UID)
{
	for (FConstPlayerControllerIterator Iterator = GetWorld()->GetPlayerControllerIterator(); Iterator; ++Iterator)
	{
		ALyraPlayerController* LyraPlayerController = Cast<ALyraPlayerController>(Iterator->Get());
		if (IsValid(LyraPlayerController) && IsValid(LyraPlayerController->GetLyraPlayerState()))
		{
			if (LyraPlayerController->GetLyraPlayerState()->GetPlayerUID() == UID)
			{
				return LyraPlayerController;
			}
		}
	}
	return nullptr;
}

ALyraPlayerState* ALyraGameMode::FindPlayerStateByUID(uint64 UID)
{
	if (!HasAuthority())
		return nullptr;
	if (UID <= 0)
		return nullptr;

	for (int i = 0; i < GameState->PlayerArray.Num(); ++i)
	{
		ALyraPlayerState* LyraPlayerState = Cast<ALyraPlayerState>(GameState->PlayerArray[i]);
		if (IsValid(LyraPlayerState) && LyraPlayerState->GetPlayerUID() == UID)
		{
			return LyraPlayerState;
		}
	}
	return nullptr;
}

void ALyraGameMode::PreLoginAsyncAndErrorMessage(const FString& Options, const FString& Address, const FUniqueNetIdRepl& UniqueId, const FOnPreLoginCompleteDelegate& OnComplete, FString& ErrorMessage)
{
	Super::PreLogin(Options, Address, UniqueId, ErrorMessage);
	OnComplete.ExecuteIfBound(ErrorMessage);
}

void ALyraGameMode::PreLoginAsync(const FString& Options, const FString& Address, const FUniqueNetIdRepl& UniqueId, const FOnPreLoginCompleteDelegate& OnComplete)
{
	NEON_UE_LOG(this, LogLyra, Log, TEXT("ZLF->Net->PreLoginAsync->%hs, Options:%s, Address:%s, UniqueId:%s"), __FUNCTION__, *Options, *Address, UniqueId.IsValid() ? *UniqueId.ToDebugString() : TEXT("UNKNOWN"));
	
	FString ErrorMessage;
	UNeonDsLogicSubsystem* NeonDsLogicSubsystem = UNeonDsLogicSubsystem::Get(this);

	if (nullptr != NeonDsLogicSubsystem && NeonDsLogicSubsystem->RoomMemberInfoMap.Num() > 0)
	{
		// 非直连, Linux
		FString PlayerUID = ParseOptionsPlayerUID(Options);
		int64 UID = 0;
		if (PlayerUID.IsEmpty())
		{
			// 登陆失败, 没有UID的, 不走OnPlayerLogin流程, 需要排查是受到攻击了吗?
			ErrorMessage = FString::Printf(TEXT("UID:%lld not find in Options"), UID);
			NEON_UE_LOG(this, LogLyra, Log, TEXT("ZLF->Net->PreLoginAsync->ErrorMessage:%s"), *ErrorMessage);
			PreLoginAsyncAndErrorMessage(Options, Address, UniqueId, OnComplete, ErrorMessage);
			return;

		}
		else
		{
			UID = FCString::Atoi64(*PlayerUID);
		}

		if (!UniqueId.IsValid())
		{
			// 登陆失败
			ErrorMessage = FString::Printf(TEXT("UniqueId is invalid, UID:%lld"), UID);
			NEON_UE_LOG(this, LogLyra, Log, TEXT("ZLF->Net->PreLoginAsync->ErrorMessage:%s"), *ErrorMessage);
			PreLoginAsyncAndErrorMessage(Options, Address, UniqueId, OnComplete, ErrorMessage);

			// TODO: UE协议唯一ID无效
			// LoginResult = kUserLoginDsFailUniqueIdInvalid
			OnLogin(UID, ELoginDsResult::LDSR_UniqueIdInvalid);
			return;
		}


		URoomMemberInfoObject* RoomMemberInfoObject = NeonDsLogicSubsystem->GetRoomMemberInfoById(UID);
		if (nullptr == RoomMemberInfoObject)
		{
			ErrorMessage = FString::Printf(TEXT("UID:%lld not found in RoomMemberInfoById"), UID) ;
			NEON_UE_LOG(this, LogLyra, Log,  TEXT("ZLF->Net->PreLoginAsync->ErrorMessage:%s"), *ErrorMessage);
		
			// 登陆失败
			// TODO: 原因没找到玩家
			// TODO: 未来不能单纯只查询RoomMemberInfoObject, 可能是观察者
			bHasPlayerLogined = true;
			PreLoginAsyncAndErrorMessage(Options, Address, UniqueId, OnComplete, ErrorMessage);

			// LoginResult = kUserLoginDsFailNotInRoom
			OnLogin(UID, ELoginDsResult::LDSR_NotDsRoomMember);
		}
		else
		{
			// TODO: 观察者, GM, 解说等, 需要限制进入个数

			// 有用户登陆过该DS, 但这个玩家不一定是房间玩家
			// 房间玩家, 战斗玩家
			bHasPlayerLogined = true;

			auto EnterStatus = EMemberEnterStatus(RoomMemberInfoObject->GetEnterStatus());
			//登陆失败原因:玩家登出状态, 或者掉线状态, 或者已放弃对局
			if (EnterStatus == EMemberEnterStatus::EMemberEnterStatus_Offline || EnterStatus == EMemberEnterStatus::EMemberEnterStatus_Abandon)
			{
				ErrorMessage = FString::Printf(TEXT("Refuse player:%lld to ReLogin, Because player has logout or dropout ......"), UID);
				NEON_UE_LOG(this, LogLyra, Log, TEXT("ZLF->Net->PreLoginAsync->ErrorMessage:%s"), *ErrorMessage);

				PreLoginAsyncAndErrorMessage(Options, Address, UniqueId, OnComplete, ErrorMessage);

				// LoginResult = bHasLogout ? kUserLoginDsFailHasDropout : kUserLoginDsFailHasLogout
				OnLogin(UID, ELoginDsResult::LDSR_AlreadyDropOut);
				return;
			}
		
			ALyraPlayerState* LyraPlayerState = Cast<ALyraPlayerState>(FindPlayerStateByUniqueNetId(*UniqueId));
			APlayerController* PlayerController = FindPlayerControllerByUniqueNetId(*UniqueId);
			if (nullptr != LyraPlayerState)
			{
				if (nullptr != PlayerController)
				{
					if (nullptr != PlayerController->GetNetConnection())
					{
						// TODO: 如果存在旧的连接, 是否要关闭旧的连接????
						// PlayerController->GetNetConnection()->Close();
						// PlayerController->NetConnection = nullptr;
					}
				}
				else
				{
					ErrorMessage = FString::Printf(TEXT("Refuse player to relogin, because playercontroller not find! UID:%lld, PSUID:%lld, UniqueNetId:%s"), UID, LyraPlayerState->GetPlayerUID(), *(UniqueId->ToString()));
					NEON_UE_LOG(this, LogLyra, Log, TEXT("ZLF->Net->PreLoginAsync->ErrorMessage:%s"), *ErrorMessage);
					

					PreLoginAsyncAndErrorMessage(Options, Address, UniqueId, OnComplete, ErrorMessage);

					// LoginResult = kUserReloginDsFailPlayerControllerNotFound
					OnLogin(UID, ELoginDsResult::LDSR_PlayerControllerNotFound);
					return;
				}

				if (nullptr != NeonDsLogicSubsystem)
				{
					if (NeonDsLogicSubsystem->IsPreLoginTooLate(UID) == true)
					{
						OnLogin(UID, ELoginDsResult::LDSR_LoginDSTooLate);
						return;
					}
				}
			}

			NEON_UE_LOG(this, LogLyra, Log, TEXT("ZLF->Net->PreLoginAsync, Player:%llu process Succ!"), UID);
			PreLoginAsyncAndErrorMessage(Options, Address, UniqueId, OnComplete, ErrorMessage);

			// PreLogin Success ......
			NeonDsLogicSubsystem->OnPlayerPreLogin(UID);
		}
	}
	else
	{
		PreLoginAsyncAndErrorMessage(Options, Address, UniqueId, OnComplete, ErrorMessage);
	}
}

APlayerController* ALyraGameMode::Login(UPlayer* NewPlayer, ENetRole InRemoteRole, const FString& Portal, const FString& Options, const FUniqueNetIdRepl& UniqueId, FString& ErrorMessage)
{
	NEON_UE_LOG(this, LogLyra, Log, TEXT("ZLF->Net->Login->%hs, Portal:%s, Options:%s"), __FUNCTION__, *Portal, *Options);

	UNeonDsLogicSubsystem* NeonDsLogicSubsystem = UNeonDsLogicSubsystem::Get(this);
	if (nullptr != NeonDsLogicSubsystem && NeonDsLogicSubsystem->RoomMemberInfoMap.Num() > 0)
	{
		FString PlayerUID = ParseOptionsPlayerUID(Options);
		int64 UID = 0;
		if (PlayerUID.IsEmpty())
		{
			// 登陆失败, 没有UID的, 不走OnPlayerLogin流程, 需要排查是受到攻击了吗?
			ErrorMessage = FString::Printf(TEXT("UID:%lld not find in Options"), UID);
			NEON_UE_LOG(this, LogLyra, Log, TEXT("ZLF->Net->Login->ErrorMessage:%s"), *ErrorMessage);
		}
		else
		{
			UID = FCString::Atoi64(*PlayerUID);
		}

		ALyraPlayerState* ExistLyraPlayerState = Cast<ALyraPlayerState>(FindPlayerStateByUniqueNetId(*UniqueId));
		ALyraPlayerController* LyraPlayerController = Cast<ALyraPlayerController>(FindPlayerControllerByUniqueNetId(*UniqueId));
		if (nullptr != ExistLyraPlayerState)
		{
			if (nullptr == LyraPlayerController) // already clean up by ds
			{
				ErrorMessage = FString::Printf(TEXT("Refuse player:%lld to relogin, because LyraPlayerController not find ......"), UID);
				

				FString Msg(TEXT(""));
				UNetConnection* NetConnection = Cast<UNetConnection>(NewPlayer);
				if (IsValid(NetConnection) && NetConnection->GetConnectionState() == USOCK_Open)
				{
					FNetControlMessage<NMT_Failure>::Send(NetConnection, ErrorMessage);
					NetConnection->FlushNet(true);
				}

				NEON_UE_LOG(this, LogLyra, Log, TEXT("ZLF->Net->Login->ErrorMessage:%s"), *ErrorMessage);

				// PlayerController沒有找到, 这种情况一定有问题
				// LoginResult = kUserReloginDsFailPlayerControllerNotFound
				OnLogin(UID, ELoginDsResult::LDSR_PlayerControllerNotFound);
				return nullptr;
			}

			if (ExistLyraPlayerState->IsQuitMatchOnServer())
			{
				// 玩家已经退出了游戏
				ErrorMessage = FString::Printf(TEXT("Refuse player:%lld to relogin, because LyraPlayerController not find ......"), UID);
				UNetConnection* NetConnection = Cast<UNetConnection>(NewPlayer);
				if (IsValid(NetConnection) && NetConnection->GetConnectionState() == USOCK_Open)
				{
					FNetControlMessage<NMT_Failure>::Send(NetConnection, ErrorMessage);
					NetConnection->FlushNet(true);
				}

				NEON_UE_LOG(this, LogLyra, Log, TEXT("ZLF->Net->Login->ErrorMessage:%s"), *ErrorMessage);
				
				// LoginResult = kUserLoginDsFailHasLogout
				OnLogin(UID, ELoginDsResult::LDSR_AlreadyDropOut);
				return nullptr;
			}

			if (IsValid(LyraPlayerController))
			{
				NEON_UE_LOG(this, LogLyra, Log, TEXT("ZLF->Net->Login->ReLogin PlayerUID:%lld"), UID);

				NeonDsLogicSubsystem->OnPlayerRelogin(LyraPlayerController, ELoginDsResult::LDSR_Succeed);

				if (nullptr != LyraPlayerController->GetLyraPlayerState() && UniqueId.IsValid())
				{
					NEON_UE_LOG(this, LogLyra, Log, TEXT("ZLF->Net->Login->Player relogin PlayerController[%s] Uin[%llu] UniqueNetId[%s] Connection[%s]"), 
						*(LyraPlayerController->GetName()), LyraPlayerController->GetLyraPlayerState()->GetPlayerUID(), *(UniqueId->ToString()), (IsValid(NewPlayer) ? *NewPlayer->GetName() : TEXT("NULL")));
				}

				if (IsValid(LyraPlayerController->GetCharacter()))
				{
					NEON_UE_LOG(this, LogLyra, Log, TEXT("ZLF->Net->Login->Player relogin PlayerController[%s] Uin[%llu] UniqueNetId[%s] Connection[%s], ActorLocation:%s, ActorRotation:%s"),
						*(LyraPlayerController->GetName()), LyraPlayerController->GetLyraPlayerState()->GetPlayerUID(), *(UniqueId->ToString()), (IsValid(NewPlayer) ? *NewPlayer->GetName() : TEXT("NULL")),
						*LyraPlayerController->GetCharacter()->GetActorLocation().ToString(), *LyraPlayerController->GetCharacter()->GetActorRotation().ToString());
				}
			}
			// 到这里, 重新登录大体成功, 还未真正登录, 不需要在走Super::Login流程
			return LyraPlayerController; 
		}
	}

	APlayerController* PC = Super::Login(NewPlayer, InRemoteRole, Portal, Options, UniqueId, ErrorMessage);
	if (PC != nullptr && !Options.IsEmpty())
	{
		if (ALyraPlayerState* LyraPS = Cast<ALyraPlayerState>(PC->PlayerState))
		{
			FString PlayerUID = ParseOptionsPlayerUID(Options);
			if (!PlayerUID.IsEmpty())
			{
				int64 UID = FCString::Atoi64(*PlayerUID);
				LyraPS->SetPlayerUID(UID);
				if (UNeonDsLogicSubsystem* DsLoginSub = UNeonDsLogicSubsystem::Get(this))
				{
					URoomMemberInfoObject* FindRmio = DsLoginSub->GetRoomMemberInfoById(UID);
					if (FindRmio != nullptr)
					{
						int32 CharacterConfigID = FindRmio->GetCharacterConfigID();
						// 看看是否有必要打印RoomMemberInfoObject的详细信息, 用于进一步分析问题
						NEON_UE_LOG(this, LogLyra, Log, TEXT("ZLF->Net->Login->%hs, Portal:%s, Options:%s, PlayerUUID:%s, CharacterConfigID:%d"), __FUNCTION__, *Portal, *Options,*PlayerUID,CharacterConfigID);
						SetHeroId(CharacterConfigID, LyraPS);
					}
				}

				// 因为到这里, 必然要创建PC和PS, DS已经存在了此对象, 设置首次登录时间分析
				LyraPS->SetFirstLoginTime(GetWorld()->GetTimeSeconds());
			}

			if (nullptr != PC->GetNetConnection())
			{
				NEON_UE_LOG(this, LogLyra, Log, TEXT("ZLF->Net->Login->%hs, PlayerUID:%lld, Describe:%s"), __FUNCTION__, LyraPS->GetPlayerUID(), *PC->GetNetConnection()->Describe());
			}

			// 此处直接得到玩家名称
			FString CustomPlayerName = UGameplayStatics::ParseOption(Options, TEXT("InitPlayerName"));
			if (!CustomPlayerName.IsEmpty())
			{
				LyraPS->SetPlayerName(CustomPlayerName);
			}
		}
	}

	return PC;
}

void ALyraGameMode::OnLogin(uint64 UID, ELoginDsResult LoginResult)
{
	UNeonDsLogicSubsystem* NeonDsLogicSubsystem = UNeonDsLogicSubsystem::Get(this);
	if (nullptr != NeonDsLogicSubsystem)
	{
		NeonDsLogicSubsystem->OnPlayerLogin(UID, LoginResult);
	}
}

void ALyraGameMode::OnRelogin(ALyraPlayerController* Player, ELoginDsResult LoginResult)
{
	UNeonDsLogicSubsystem* NeonDsLogicSubsystem = UNeonDsLogicSubsystem::Get(this);
	if (nullptr != NeonDsLogicSubsystem)
	{
		NeonDsLogicSubsystem->OnPlayerRelogin(Player, LoginResult);
	}
}

void ALyraGameMode::PostLogin(APlayerController* NewPlayer)
{
	NEON_UE_LOG(this, LogLyra, Log, TEXT("ZLF->Net->PostLogin->%hs"), __FUNCTION__);

	ALyraPlayerController* LyraPlayerController = Cast<ALyraPlayerController>(NewPlayer);
	if (IsValid(LyraPlayerController))
	{
		if (IsValid(LyraPlayerController->GetCharacter()))
		{
			NEON_UE_LOG(this, LogLyra, Log, TEXT("ZLF->Net->PostLogin->%hs, ActorLocation:%s, ActorRotation:%s"), __FUNCTION__, 
				*LyraPlayerController->GetCharacter()->GetActorLocation().ToString(), *LyraPlayerController->GetCharacter()->GetActorRotation().ToString());
		}

		ALyraPlayerState* LyraPlayerState = LyraPlayerController->GetLyraPlayerState();
		if (nullptr != LyraPlayerState)
		{
			if (nullptr != NewPlayer->GetNetConnection())
			{
				NEON_UE_LOG(this, LogLyra, Log, TEXT("ZLF->Net->PostLogin->%hs, PlayerUID:%lld, Describe:%s"), __FUNCTION__, LyraPlayerState->GetPlayerUID(), *NewPlayer->GetNetConnection()->Describe());
			}

			UNeonDsLogicSubsystem* NeonDsLogicSubsystem = UNeonDsLogicSubsystem::Get(this);
			if (nullptr != NeonDsLogicSubsystem && NeonDsLogicSubsystem->RoomMemberInfoMap.Num() > 0)
			{
				if (LyraPlayerState->GetReLoginCount() > 0)
				{
					InitializeHUDForPlayer(NewPlayer);
					HandleStartingNewPlayer(NewPlayer);

					// 注意: 这里是重新登录成功
					// LoginResult = kUserLoginDsReloginSucc
					NeonDsLogicSubsystem->OnPlayerLogin(LyraPlayerState->GetPlayerUID(), ELoginDsResult::LDSR_Succeed, LyraPlayerController);
					
					NEON_UE_LOG(this, LogLyra, Log, TEXT("ZLF->Net->PostLogin->ReLogin Success, %hs, PlayerUID:%lld, Describe:%s"), __FUNCTION__, LyraPlayerState->GetPlayerUID(), *NewPlayer->GetNetConnection()->Describe());
					return;
				}
			}
		}
	}
	
	Super::PostLogin(NewPlayer);

	SetPlayerNameColor(NewPlayer);
	UpdateCurPlayerNum();

	UNeonDsLogicSubsystem* NeonDsLogicSubsystem = UNeonDsLogicSubsystem::Get(this);
	if (nullptr != NeonDsLogicSubsystem && NeonDsLogicSubsystem->RoomMemberInfoMap.Num() > 0)
	{
		if (IsValid(LyraPlayerController))
		{
			ALyraPlayerState* LyraPlayerState = LyraPlayerController->GetLyraPlayerState();
			if (nullptr != LyraPlayerState)
			{
				// LoginResult = kUserLoginDsSucc
				// 注意: 这里是正常登录成功
				NeonDsLogicSubsystem->OnPlayerLogin(LyraPlayerState->GetPlayerUID(), ELoginDsResult::LDSR_Succeed, LyraPlayerController);
				NEON_UE_LOG(this, LogLyra, Log, TEXT("ZLF->Net->PostLogin->Login Success, %hs, PlayerUID:%lld, Describe:%s"), __FUNCTION__, LyraPlayerState->GetPlayerUID(), *NewPlayer->GetNetConnection()->Describe());
			}
		}
	}	
}

void ALyraGameMode::RestartPlayer(AController* NewPlayer)
{
	// 检查是否是重新登录的玩家
	ALyraPlayerController* LyraPlayerController = Cast<ALyraPlayerController>(NewPlayer);
	if (IsValid(LyraPlayerController))
	{
		ALyraPlayerState* LyraPlayerState = LyraPlayerController->GetLyraPlayerState();
		if (IsValid(LyraPlayerState) && LyraPlayerState->GetReLoginCount() > 0)
		{
			// 当重新登录时, 我们考虑一些模式, 或者当时的一些权限, 是由服务器接管的, 我们要获得真正的权限归属
			ALyraCharacter* LyraCharacter = Cast<ALyraCharacter>(LyraPlayerController->GetCharacter());
			if (IsValid(LyraCharacter) && !LyraCharacter->GetTearOff())
			{
				NEON_UE_LOG(this, LogLyra, Log, TEXT("ZLF->Net->RestartPlayer %hs, PlayerUID:%lld, LyraCharacter:%s"), __FUNCTION__, LyraPlayerState->GetPlayerUID(), *LyraCharacter->GetName());

				LyraPlayerController->AcknowledgePossessionOnRelogin(LyraCharacter);
				return; // stop spawn new pawn
			}
		}
	}
	
	Super::RestartPlayer(NewPlayer);

	// TODO: 重生之后做某事
}

void ALyraGameMode::Logout(AController* Exiting)
{
	NEON_UE_LOG(this, LogLyra, Log, TEXT("ZLF->Net->Logout->%hs"), __FUNCTION__);
	if (nullptr != Exiting)
	{
		ALyraPlayerState* LyraPlayerState = Exiting->GetPlayerState<ALyraPlayerState>();
		if (nullptr != LyraPlayerState && nullptr != Exiting->GetNetConnection())
		{
			NEON_UE_LOG(this, LogLyra, Log, TEXT("ZLF->Net->Logout->%hs, PlayerUID:%lld, Describe:%s"), __FUNCTION__, LyraPlayerState->GetPlayerUID(),
				*Exiting->GetNetConnection()->Describe());
		}
	}

	AddPlayerNameColor(Exiting);
	Super::Logout(Exiting);
	UpdateCurPlayerNum();
}

void ALyraGameMode::SetHeroId(int32 HeroID, ALyraPlayerState* LyraPS)
{
	if (HeroID > 0 && LyraPS != nullptr)
	{
		LyraPS->SetConfirmHeroID(HeroID);
		LyraPS->SetHeroID(FName(FString::FromInt(HeroID)));
	}
}

FString ALyraGameMode::ParseOptionsPlayerUID(const FString& Options)
{
	FString PlayerUID;
	if (FParse::Value(*Options, TEXT("PlayerID="), PlayerUID))
	{
		NEON_UE_LOG(nullptr, LogLyra, Warning, TEXT("Parsed PlayerUUID: %s"), *PlayerUID);
	}
	else
	{
		NEON_UE_LOG(nullptr, LogLyra, Error, TEXT("Failed to parse PlayerUUID from command: %s"), *Options);
	}

	return PlayerUID;
}

void ALyraGameMode::InitGameState()
{
	Super::InitGameState();

	// Listen for the experience load to complete	
	ULyraExperienceManagerComponent* ExperienceComponent = GameState->FindComponentByClass<ULyraExperienceManagerComponent>();
	check(ExperienceComponent);
	ExperienceComponent->CallOrRegister_OnExperienceLoaded(FOnLyraExperienceLoaded::FDelegate::CreateUObject(this, &ThisClass::OnExperienceLoaded));
	InitGameDifficultyInfo();
	InitTaskLineID();
}

void ALyraGameMode::GenericPlayerInitialization(AController* NewPlayer)
{
	Super::GenericPlayerInitialization(NewPlayer);

	OnGameModePlayerInitialized.Broadcast(this, NewPlayer);
}

void ALyraGameMode::RequestPlayerRestartNextFrame(AController* Controller, bool bForceReset)
{
	if (bForceReset && (Controller != nullptr))
	{
		Controller->Reset();
	}

	if (APlayerController* PC = Cast<APlayerController>(Controller))
	{
		GetWorldTimerManager().SetTimerForNextTick(PC, &APlayerController::ServerRestartPlayer_Implementation);
	}
	else if (ALyraPlayerBotController* BotController = Cast<ALyraPlayerBotController>(Controller))
	{
		GetWorldTimerManager().SetTimerForNextTick(BotController, &ALyraPlayerBotController::ServerRestartController);
	}
}

bool ALyraGameMode::UpdatePlayerStartSpot(AController* Player, const FString& Portal, FString& OutErrorMessage)
{
	// Do nothing, we'll wait until PostLogin when we try to spawn the player for real.
	// Doing anything right now is no good, systems like team assignment haven't even occurred yet.
	return true;
}

void ALyraGameMode::FailedToRestartPlayer(AController* NewPlayer)
{
	Super::FailedToRestartPlayer(NewPlayer);

	// If we tried to spawn a pawn and it failed, lets try again *note* check if there's actually a pawn class
	// before we try this forever.
	if (UClass* PawnClass = GetDefaultPawnClassForController(NewPlayer))
	{
		if (APlayerController* NewPC = Cast<APlayerController>(NewPlayer))
		{
			// If it's a player don't loop forever, maybe something changed and they can no longer restart if so stop trying.
			if (PlayerCanRestart(NewPC))
			{
				RequestPlayerRestartNextFrame(NewPlayer, false);			
			}
			else
			{
				NEON_UE_LOG(this, LogLyra, Log, TEXT("FailedToRestartPlayer(%s) and PlayerCanRestart returned false, so we're not going to try again."), *GetPathNameSafe(NewPlayer));
			}
		}
		else
		{
			RequestPlayerRestartNextFrame(NewPlayer, false);
		}
	}
	else
	{
		NEON_UE_LOG(this, LogLyra, Log, TEXT("FailedToRestartPlayer(%s) but there's no pawn class so giving up."), *GetPathNameSafe(NewPlayer));
	}
}

void ALyraGameMode::RestartPlayerAtTransform(AController* NewPlayer, const FTransform& SpawnTransform)
{
	if (NewPlayer == nullptr || NewPlayer->IsPendingKillPending())
	{
		return;
	}

	UE_LOG(LogGameMode, Log, TEXT("RestartPlayerAtTransform %s"), (NewPlayer && NewPlayer->PlayerState) ? *NewPlayer->PlayerState->GetPlayerName() : TEXT("Unknown"));

	if (MustSpectate(Cast<APlayerController>(NewPlayer)))
	{
		UE_LOG(LogGameMode, Log, TEXT("RestartPlayerAtTransform: Tried to restart a spectator-only player!"));
		return;
	}

	FRotator SpawnRotation = SpawnTransform.GetRotation().Rotator();

	if (NewPlayer->GetPawn() != nullptr)
	{
		// If we have an existing pawn, just use it's rotation
		SpawnRotation = NewPlayer->GetPawn()->GetActorRotation();
	}
	else
	{
		// Try to create a pawn to use of the default class for this player
		NewPlayer->SetPawn(SpawnHeroAtTransform(NewPlayer, SpawnTransform, true));
	}

	if (NewPlayer->GetPawn() == nullptr)
	{
		NewPlayer->FailedToSpawnPawn();
	}
	else
	{
		FinishRestartPlayer(NewPlayer, SpawnRotation);
	}
}

bool ALyraGameMode::FindSafeRespawnLocation(FTransform& OutSpawnTransform, UNeonPlayerRespawnComponent* PlayerRespawnComponent, const FVector& OriginPoint, const
                                            FNeonRespawnLocationParams& Params, float CapsuleHalfHeight, float CapsuleRadius, AActor* StartSpot)
{
	const bool bHasRespawnPipeline = (RespawnPipelineAsset != nullptr) && (RespawnPipelineAsset->TypePipelines.Num() > 0);
	ensureMsgf(
		bHasRespawnPipeline,
		TEXT("%hs [RespawnPipeline] RespawnPipelineAsset 未配置或 TypePipelines 为空；请在 B_LyraGameMode/BP_NeonBaseGameMode 默认值里配置 `RespawnPipelineAsset`（Lyra|Respawn），并至少添加 1 个 TypePipeline（否则将使用默认点）。"),
		__FUNCTION__);

	// 使用可配置管线（若配置存在）
	if (bHasRespawnPipeline)
	{
		FNeonRespawnPipelineContext Context;
		Context.GameMode = this;
		Context.World = GetWorld();
		Context.PlayerRespawnComponent = PlayerRespawnComponent;
		Context.OriginPoint = OriginPoint;
		Context.StartSpot = StartSpot;
		Context.Params = Params;
		Context.CapsuleHalfHeight = CapsuleHalfHeight;
		Context.CapsuleRadius = CapsuleRadius;

		for (int32 TypeIndex = 0; TypeIndex < RespawnPipelineAsset->TypePipelines.Num(); ++TypeIndex)
		{
			const FNeonRespawnPipelineTypeConfig& TypeConfig = RespawnPipelineAsset->TypePipelines[TypeIndex];
			const bool bIsCurrentType = (TypeConfig.TypeCondition == nullptr) ? true : TypeConfig.TypeCondition->IsMatch(Context);
			if (!bIsCurrentType)
			{
				continue;
			}

			const FName PipelineName = !TypeConfig.DebugName.IsNone() ? TypeConfig.DebugName : FName(*FString::Printf(TEXT("Pipeline_%d"), TypeIndex));
			NEON_UE_LOG(this, LogNeonBase, Log, TEXT("%hs [RespawnPipeline] Matched=%s StartSpot=%s Origin=%s"),
				__FUNCTION__,
				*PipelineName.ToString(),
				*GetNameSafe(StartSpot),
				*OriginPoint.ToString());

			// 2) 遍历当前类型配置的所有找点类，生成候选点列表
			TArray<FHitResult> Candidates;
			for (const TObjectPtr<UNeonRespawnPointFinder>& Finder : TypeConfig.Finders)
			{
				if (Finder)
				{
					Finder->GetCandidates(Context, Candidates);
				}
			}
			NEON_UE_LOG(this, LogNeonBase, Verbose, TEXT("%hs [RespawnPipeline] Matched=%s StartSpot=%s Candidates=%d"),
				__FUNCTION__,
				*PipelineName.ToString(),
				*GetNameSafe(StartSpot),
				Candidates.Num());

			// 3) 遍历配置的点位验证类，找到第一个满足所有验证的点
			for (const FHitResult& Candidate : Candidates)
			{
				bool bAllValid = true;
				for (const TObjectPtr<UNeonRespawnPointValidator>& Validator : TypeConfig.Validators)
				{
					if (Validator && !Validator->IsValidCandidate(Context, Candidate))
					{
						bAllValid = false;
						break;
					}
				}
				
				// --- CheatManager DebugDraw ---
#if USING_CHEAT_MANAGER
				if (RespawnPipelineAsset->bEnableDebugDraw)
				{
					ALyraPlayerController* OwningPC = Cast<ALyraPlayerController>(IsValid(PlayerRespawnComponent) ? PlayerRespawnComponent->GetOwner() : nullptr);
					if (OwningPC != nullptr)
					{
						ULyraCheatManager* LyraCheatManager = Cast<ULyraCheatManager>(OwningPC->CheatManager);
						if ((LyraCheatManager != nullptr) && LyraCheatManager->IsServerToClientDebugDrawEnabled())
						{
							const FLinearColor SuccessColor = TypeConfig.DebugSuccessColor;
							const FLinearColor DrawColor = bAllValid ? SuccessColor : TypeConfig.DebugFailureColor;
							LyraCheatManager->DrawDebugSphereOnOwningClient(
								Candidate.Location,
								RespawnPipelineAsset->DebugDrawSphereRadius,
								RespawnPipelineAsset->DebugDrawSphereSegments,
								DrawColor,
								RespawnPipelineAsset->DebugDrawDuration,
								RespawnPipelineAsset->DebugDrawLineThickness);
						}
					}
				}
#endif

				if (bAllValid)
				{
					OutSpawnTransform.SetLocation(Candidate.Location);
					NEON_UE_LOG(this, LogNeonBase, Log, TEXT("%hs [RespawnPipeline] Success=%s StartSpot=%s Location=%s"),
						__FUNCTION__,
						*PipelineName.ToString(),
						*GetNameSafe(StartSpot),
						*Candidate.Location.ToString());
					return true;
				}
			}

			NEON_UE_LOG(this, LogNeonBase, Verbose, TEXT("%hs [RespawnPipeline] Failed=%s StartSpot=%s (no candidate passed validators)"),
				__FUNCTION__,
				*PipelineName.ToString(),
				*GetNameSafe(StartSpot));
		}
	}
	// 未配置管线/管线未找到可用点，兜底回原始点
	OutSpawnTransform.SetLocation(OriginPoint);
	return false;
}

bool ALyraGameMode::IsPositionValid(const FHitResult& InHitResult, float CapsuleHalfHeight, float CapsuleRadius, const FNeonRespawnLocationParams& Params)
{
	// 1. 零点检测(0, 0, 0)
	if (InHitResult.Location.IsNearlyZero())
	{
		NEON_UE_LOG(this, LogLyra, Log, TEXT("%hs, candidate location nearly zero"), __FUNCTION__ );
		return false;
	}

	// 2. 空间可用性检测: 使用WeaponTrace
	FVector OverlapPoint = InHitResult.Location + CapsuleHalfHeight + Params.CapsuleZOffset;
	FCollisionShape CollisionShape = FCollisionShape::MakeCapsule(CapsuleRadius, CapsuleHalfHeight);
	bool bOverlap = UNeonBlueprintFunctionLibrary::NeonOverlapAnyByWeaponTraceChannel(this, OverlapPoint, CollisionShape, TArray<TWeakObjectPtr<const AActor>>());
	if (bOverlap)
	{
		NEON_UE_LOG(this, LogLyra, Log, TEXT("%hs, Weapon exists Block"), __FUNCTION__);
		return false;
	}
	
	// 3. 地面倾斜检测
	if(InHitResult.Normal.IsNormalized())
	{
		// 陡峭悬崖
		if (InHitResult.Normal.Z <= 0.2f)
		{
			NEON_UE_LOG(this, LogLyra, Log, TEXT("%hs, Ground exists declining"), __FUNCTION__);
			return false;
		}
	}
	
	
	// 4. 危险区域检测,附近敌人
	if (Params.bDetectEnemy)
	{
		TArray<FOverlapResult> OverlapResults;
		UNeonBlueprintFunctionLibrary::NeonOverlapMultiByObjectType(this, OverlapResults,
			InHitResult.Location, FCollisionShape::MakeSphere(Params.DetectRadius),
			TArray<TWeakObjectPtr<const AActor>>(), Params.ObjectType);

		if (OverlapResults.Num() > Params.MaxAllowEnemyNumbers)
		{
			NEON_UE_LOG(this, LogLyra, Log, TEXT("%hs, Enemy around the candidate point"), __FUNCTION__);
			return false;
		}
	}

	// 4. 封闭区间检测
	if (Params.bCheckInEnclosedSpace)
	{
		if (!CheckIsEnclosedSpace(InHitResult.Location + Params.CapsuleZOffset, Params))
		{
			return false;
		}
	}

	// 5. Vertical Trace Bidirectional
	if (Params.bTraceVertical)
	{
		bool bHitPositive = PerformLinearRayTrace(InHitResult.Location + Params.CapsuleZOffset,
					  FVector(0, 0, 1),
					  Params.VerticalLineTraceLength);
		if (Params.bVerticalBidirectionalTrace)
		{
			bool bHitNegative = PerformLinearRayTrace(InHitResult.Location + Params.VerticalLineTraceLength * FVector(0, 0, 1),
													  FVector(0, 0, -1),
													  Params.VerticalLineTraceLength);
			if (bHitPositive || bHitNegative)
			{
				return false;
			}
		}
		else
		{
			if (bHitPositive)
			{
				return false;
			}
		}

	}
    
	return true;
}

bool ALyraGameMode::CheckIsEnclosedSpace(const FVector& NewRespawnLocation, const FNeonRespawnLocationParams& Params)
{
	int32 TotalTraces = 0;
	int32 HitCount = 0;

	if (Params.VerticalTraceNumber <= 1)
	{
		return true;
	}
	
	for (int32 i = 0; i < Params.HorizontalTraceNumber; i++)
	{
		const float HorizontalAngle = 360.0f * i / Params.HorizontalTraceNumber;
		
		for (int32 v = 0; v < Params.VerticalTraceNumber; v++)
		{

			const float CurrentVerticalAngle = 
				FMath::Lerp(Params.MinVerticalAngle, Params.MaxVerticalAngle, 
							static_cast<float>(v)/(Params.VerticalTraceNumber - 1));
			
			const FVector Direction = UKismetMathLibrary::GetForwardVector(
				FRotator(CurrentVerticalAngle, HorizontalAngle, 0));
            
			if (PerformLinearRayTrace(NewRespawnLocation, Direction, Params.LineTraceLength))
			{
				HitCount++;
			} else
			{
				return false;
			}
            
			TotalTraces++;
		}
	}

	return (HitCount == TotalTraces && TotalTraces > 0);
}

bool ALyraGameMode::PerformLinearRayTrace(const FVector& Start, const FVector& Direction, float TraceLength)
{
	const FVector End = Start + Direction * TraceLength;

	FCollisionQueryParams TraceParams;
	TraceParams.bTraceComplex = false;

	FHitResult HitResult;
	bool bHit = GetWorld()->LineTraceSingleByChannel(
		HitResult,
		Start,
		End,
		ECC_Visibility,
		TraceParams
	);

	return bHit;
}

void ALyraGameMode::FindLowestPriorityRespawnLocation(FVector& OutSpawnLocation, AController* Controller, const FVector& DeathOrigin, float CapsuleHalfHeight, float CapsuleRadius)
{
	NEON_UE_LOG(this, LogLyra, Log, TEXT("%hs, Start Find Lowest Priority Respawn Location !!!!"), __FUNCTION__);
	if (ULyraPlayerSpawningManagerComponent* PlayerSpawningComponent = GameState->FindComponentByClass<ULyraPlayerSpawningManagerComponent>())
	{
		APlayerStart* PlayerStart = PlayerSpawningComponent->GetNearestPlayerStart(DeathOrigin);
		if (nullptr != PlayerStart)
		{
			OutSpawnLocation = PlayerStart->GetActorLocation();
			NEON_UE_LOG(this, LogLyra, Log, TEXT("%hs, Has Find Lowest Priority Respawn Location : %s"), __FUNCTION__, *(OutSpawnLocation.ToString()));
		}
	}
}

#pragma region DataLayer

void ALyraGameMode::InitGameDifficultyInfo()
{
	// 获取并修改常用配置
	UWorld* World = GetWorld();
	if (World)
	{
		ALyraWorldSettings* LyraWorldSettings = Cast<ALyraWorldSettings>(World->GetWorldSettings());
		if (LyraWorldSettings)
		{
			int GameDifficulty = -1;
			EGameDifficultyLevel CurrentDifficultyLevel = LyraWorldSettings->DefaultDifficultyLevel;
			
			if (FParse::Value(FCommandLine::Get(), TEXT("Difficulty="), GameDifficulty))
			{// 命令行传入
				NEON_UE_LOG(this, LogLyra, Log, TEXT("ALyraGameMode::InitGameDifficultyInfo get difficulty [%d] from cmd %s"), GameDifficulty, FCommandLine::Get());
			}
			else if(GConfig && GConfig->GetInt(TEXT("GameDifficulty"), TEXT("Difficulty"), GameDifficulty, GGameIni))
			{// ini配置传入
				NEON_UE_LOG(this, LogLyra, Log, TEXT("ALyraGameMode::InitGameDifficultyInfo get difficulty [%d] from ini"), GameDifficulty);
			}
			else
			{// 使用默认WorldSetting中的配置
				NEON_UE_LOG(this, LogLyra, Log, TEXT("ALyraGameMode::InitGameDifficultyInfo get difficulty [%d] from WorldSetting"), CurrentDifficultyLevel);
			}

			if (GameDifficulty >= 0 && GameDifficulty < static_cast<int32>(EGameDifficultyLevel::Max))
			{// 在正常的枚举范围内
				CurrentDifficultyLevel = EGameDifficultyLevel(GameDifficulty);
			}

			if (ALyraGameState* LyraGameState = GetGameState<ALyraGameState>())
			{// 在GameState里面设置对应关卡难度
				LyraGameState->SetGameDifficultyLevel(CurrentDifficultyLevel);
			}

			// 加载指定的Datalayer
			FDatalayerRuntimeLoadInfo* pDatalayerRuntimeLoadInfo = LyraWorldSettings->DatalayerRuntimeLoadInfos.FindByKey(CurrentDifficultyLevel);
			if (pDatalayerRuntimeLoadInfo)
			{
				if (World)
				{
					if (UDataLayerManager* DataLayerManager = UDataLayerManager::GetDataLayerManager(GetWorld()))
					{
						for (const UDataLayerAsset* DataLayerAsset : pDatalayerRuntimeLoadInfo->DataLayerAssetsToLoad)
						{
							if (const UDataLayerInstance* DataLayerInstance = DataLayerManager->GetDataLayerInstanceFromAsset(DataLayerAsset))
							{
								DataLayerManager->SetDataLayerInstanceRuntimeState(DataLayerInstance, EDataLayerRuntimeState::Activated, false);
							}
						}

						for (const UDataLayerAsset* DataLayerAsset : pDatalayerRuntimeLoadInfo->DataLayerAssetsToUnload)
						{
							if (const UDataLayerInstance* DataLayerInstance = DataLayerManager->GetDataLayerInstanceFromAsset(DataLayerAsset))
							{
								DataLayerManager->SetDataLayerInstanceRuntimeState(DataLayerInstance, EDataLayerRuntimeState::Unloaded, false);
							}
						}
					}
				}
			}
		}
	}
}

void ALyraGameMode::InitTaskLineID()
{
	// 获取并修改常用配置
	UWorld* World = GetWorld();
	if (World)
	{
		ALyraWorldSettings* LyraWorldSettings = Cast<ALyraWorldSettings>(World->GetWorldSettings());
		if (LyraWorldSettings)
		{
			int32 TaskLineID;
			int32 DefaultTaskLineID = LyraWorldSettings->TaskLevelId;
			if (FParse::Value(FCommandLine::Get(), TEXT("taskLineId="), TaskLineID))
			{// 命令行传入
				NEON_UE_LOG(this, LogLyra, Log, TEXT("ALyraGameMode::InitTaskLineID get taskLineId [%d] from cmd %s"), TaskLineID, FCommandLine::Get());
			}
			else
			{// 使用默认WorldSetting中的配置
				TaskLineID = DefaultTaskLineID;
				NEON_UE_LOG(this, LogLyra, Log, TEXT("ALyraGameMode::InitTaskLineID get taskLineId [%d] from WorldSetting"), TaskLineID);
			}

			if (ALyraGameState* LyraGameState = GetGameState<ALyraGameState>())
			{// 在GameState里面设置对应关卡难度
				LyraGameState->SetTaskLineID(TaskLineID);
			}
		}
	}
}

bool ALyraGameMode::IsAllStreamingCompleted()
{
	if (UWorld* CurWorld = GetWorld())
	{
		// 在游戏包体中
		if (CurWorld->WorldType == EWorldType::Type::Game)
		{
			if (CurWorld->bTriggerPostLoadMap)
			{
				return !CurWorld->HasStreamingLevelsToConsider();
			}
		}
	}
	return IsMapLoaded;
}


void ALyraGameMode::StartWaitWorldPartition()
{
	GetWorld()->GetTimerManager().SetTimer(DependenceCheckHandle, this, &ALyraGameMode::CheckDependence, 0.2f, true);
}

void ALyraGameMode::CheckDependence()
{
	if (IsAllStreamingCompleted())
	{
		FString MapName = GetWorld()->GetMapName();
		MapName = UWorld::RemovePIEPrefix(MapName);

		UE_LOG(LogGameMode, Log, TEXT("%s World Parition loading completed!"), *MapName);
		GetWorld()->GetTimerManager().ClearTimer(DependenceCheckHandle);
		OnMapLoaded(MapName);
	}
	else
	{
		UE_LOG(LogGameMode, Log, TEXT("World Parition not ready!"));
	}
}

void ALyraGameMode::OnPostLoadMapWithWorld(UWorld* InWorld)
{
	IsMapLoaded = true;
	FCoreUObjectDelegates::PostLoadMapWithWorld.Remove(PostLoadMapDelegateHandle);
}

void ALyraGameMode::OnMapLoaded(const FString& MapName)
{
	if (UNeonDsLogicSubsystem* DsLogicSubsystem = UNeonDsLogicSubsystem::Get(this))
	{
		DsLogicSubsystem->PostLoadMap(MapName);
	}
}

#pragma endregion

#pragma region PlayerNameColor
void ALyraGameMode::SetPlayerNameColor(APlayerController* NewPlayer)
{
	ALyraPlayerState* LPS = Cast<ALyraPlayerState>(NewPlayer->PlayerState);
	if (!IsValid(LPS)) return;
	if (RemainingPlayerNameColors.Num() > 0)
	{
		LPS->SetPlayerNameColor(RemainingPlayerNameColors.Top());
		RemainingPlayerNameColors.Pop(EAllowShrinking::No);
		return;
	}
	FDataRegistryId ItemRegistryId(FName("PlayerNameColorData"), FName(*FString::FromInt(GameState->PlayerArray.Num())));
	const FPlayerNameColorData* PlayerNameColorData = UDataRegistrySubsystem::Get()->GetCachedItem<FPlayerNameColorData>(ItemRegistryId);
	if (PlayerNameColorData)
	{
		HandlePlayerNameColorDataLoaded(PlayerNameColorData, LPS);
	}
	else
	{
		TWeakObjectPtr<ALyraGameMode> WeakThis = MakeWeakObjectPtr(this);
		TWeakObjectPtr<ALyraPlayerState> WeakLPS = MakeWeakObjectPtr(LPS);
		UDataRegistrySubsystem::Get()->AcquireItem(ItemRegistryId, FDataRegistryItemAcquiredCallback::CreateLambda([WeakThis, WeakLPS](const FDataRegistryAcquireResult& ItemHandle) {
		if (!WeakThis.IsValid()) return;
		if (!WeakLPS.IsValid()) return;

		if (const FPlayerNameColorData* PlayerNameColorData = ItemHandle.GetItem<FPlayerNameColorData>())
		{
			WeakThis->HandlePlayerNameColorDataLoaded(PlayerNameColorData, WeakLPS.Get());
		}
		}));
	}
}
void ALyraGameMode::HandlePlayerNameColorDataLoaded(const FPlayerNameColorData* PlayerNameColorData, ALyraPlayerState* PlayerState)
{
	if (!IsValid(PlayerState)) return;
	PlayerState->SetPlayerNameColor(PlayerNameColorData->PlayerNameColor);
}

void ALyraGameMode::AddPlayerNameColor(AController* Exiting)
{
	APlayerController* PlayerController = Cast<APlayerController>(Exiting);
	if (!IsValid(PlayerController)) return;
	ALyraPlayerState* LPS = Cast<ALyraPlayerState>(PlayerController->PlayerState);
	if (!IsValid(LPS)) return;
	RemainingPlayerNameColors.Add(LPS->GetPlayerNameColor());
}
#pragma endregion

#pragma region Hero
void ALyraGameMode::ChangeHero(AController* Player)
{
	if (!IsValid(Player))
	{
		return;
	}

	
	bool NeedResetRot = false;
	const FTransform* NewTransform = nullptr;
	FRotator OldRotation = FRotator();

	APawn* OldPawn = Player->GetPawn();
	if (OldPawn)
	{
		NeedResetRot = true;
		OldRotation = OldPawn->GetActorRotation();
		if (USceneComponent* OldPawnRoot = OldPawn->GetRootComponent())
		{
			NewTransform = &(OldPawnRoot->GetComponentTransform());
		}

	}
	else
	{
		NewTransform = nullptr;
	}

	CreateHero(Player, true, true, NewTransform);
	if (NeedResetRot)
	{
		if (APawn* NewPawn = Player->GetPawn())
		{
			Player->ClientSetRotation(OldRotation, true);
			FRotator NewControllerRot = Player->GetControlRotation();
			NewControllerRot.Yaw = OldRotation.Yaw;
			Player->SetControlRotation(NewControllerRot);
		}
	}

	if (ALyraPlayerState* PlayerState = Player->GetPlayerState<ALyraPlayerState>())
	{
		PlayerState->InitHeroInfo();
	}
}

void ALyraGameMode::CreateHero(AController* Player, bool ClearData, bool ResetHealth, const FTransform* UseTransform)
{
	SCOPE_CYCLE_COUNTER(STAT_Neon_CreateHero)

	if (Player == nullptr)
	{
		NEON_UE_LOG(this, LogLyra, Log, TEXT("CreateHero :: ControllerNull"));
		return;
	}


	APawn* OldPawn = Player->GetPawn();
	ALyraCharacter* OldCharacter = Cast<ALyraCharacter>(OldPawn);
	if (OldPawn)
	{
		QUICK_SCOPE_CYCLE_COUNTER(Neon_DestroyPawn)

		if (OldCharacter)
		{
			if (ClearData)
			{
				// TODO:
			}

			OldCharacter->ClearData();
			OldCharacter->RPC_MulticastCollisionEnabled(ECollisionEnabled::NoCollision);
			if (ALyraPlayerState* LyraPlayerState = Cast<ALyraPlayerState>(Player->PlayerState))
			{
				// TODO:
				// LyraPlayerState anything
			}
		}
		Player->UnPossess();
	}

	Player->StartSpot = nullptr;

	if (Player->PlayerState && Player->PlayerState->IsABot())
	{
		// TODO AI
	}
	else
	{
		QUICK_SCOPE_CYCLE_COUNTER(Neon_RestartPlayer)
		if (UseTransform)
		{
			RestartPlayerAtTransform(Player, *UseTransform);
		}
		else
		{
			RestartPlayer(Player);
		}
	}
	ALyraCharacter* NewPawn = Cast<ALyraCharacter>(Player->GetPawn());
	if (NewPawn && OldCharacter)
	{
		// TODO Something
	}

	if (OldPawn)
	{
		OldPawn->Destroy(true);
	}
}

UClass* ALyraGameMode::GetHeroClassForController_Implementation(AController* InController)
{
	ALyraPlayerController* LyraPlayerController = Cast<ALyraPlayerController>(InController);
	if (LyraPlayerController == nullptr)
	{
		UE_LOG(LogGameMode, Error, TEXT("ALyraGameMode::GetHeroClassForController_Implementation LyraPlayerController == nullptr. To use defaultpawn."));
		return GetDefaultPawnClassForController(InController);
	}
	ALyraPlayerState* LyraPlayerState = LyraPlayerController->GetLyraPlayerState();
	if (LyraPlayerState == nullptr)
	{
		UE_LOG(LogGameMode, Error, TEXT("ALyraGameMode::GetHeroClassForController_Implementation PlayerState == nullptr. To use defaultpawn."));
		return GetDefaultPawnClassForController(InController);
	}

	if (LyraPlayerState->GetConfirmHeroID() < 0)
	{
		if (const ULyraPawnData* PawnData = GetPawnDataForController(InController))
		{
			UE_LOG(LogGameMode, Log, TEXT("ALyraGameMode::GetHeroClassForController_Implementation need wait ConfirmHeroID"));

			LyraPlayerState->SetConfirmHeroID(PawnData->DefaultHeroID);
		}
	}

	int HeroID = LyraPlayerState->GetConfirmHeroID();
	if (HeroID > 0)
	{
		// 先尝试从RespawnComp获取替换技能ID
		int32 ReplaSkillID = UNeonBlueprintFunctionLibrary::GetHeroSkillIDFromPC(LyraPlayerController, ENeonHeroSkillType::HST_Replaceable);

		if (ReplaSkillID == INDEX_NONE)
		{
			// 再尝试从局外服务获取替换技能ID, 在首次初始化时, ReSpawnComp可能尚未缓存技能ID
			ReplaSkillID = UNeonBlueprintFunctionLibrary::GetHeroSkillIDFromPS(LyraPlayerState, ENeonHeroSkillType::HST_Replaceable);
		}

		return GetHeroClass(InController, HeroID, ReplaSkillID);
	}

	UClass* PawnClass = GetDefaultPawnClassForController(InController);
	if (nullptr == PawnClass)
	{
		UE_LOG(LogGameMode, Error, TEXT("ALyraGameMode::GetHeroClassForController_Implementation PawnClass == nullptr.  To use defaultpawn."));
		return DefaultPawnClass;
	}

	return PawnClass;
}

UClass* ALyraGameMode::GetHeroClass(AController* InController, int32 HeroID, int32 ReplaSkillID)
{
	// 1、读取角色配置总表
	FDataRegistryId HeroRegistryId(FName("HeroConfig"), FName(*FString::FromInt(HeroID)));
	if (const FNeonHeroConfig* HeroConfig = UDataRegistrySubsystem::Get()->GetCachedItem<FNeonHeroConfig>(HeroRegistryId))
	{
		// 2、尝试读取替换技能配置 DT_HeroSkillData
		if (!HeroConfig->ReplaceableSkillIDs.IsEmpty())
		{
			// 如果传入的替换技能ID不在配置数组中, 则取配置数组的首个ID
			if (!HeroConfig->ReplaceableSkillIDs.Contains(ReplaSkillID))
			{
				ReplaSkillID = HeroConfig->ReplaceableSkillIDs[0];
			}

			FDataRegistryId SkillRegistryId(FName("HeroSkillData"), FName(*FString::FromInt(ReplaSkillID)));
			if (const FNeonHeroSkillData* HeroSkillData = UDataRegistrySubsystem::Get()->GetCachedItem<FNeonHeroSkillData>(SkillRegistryId))
			{
				if (!HeroSkillData->SkillHeroBPClass.IsNull())
				{
					UE_LOG(LogGameMode, Log, TEXT("%hs GetHeroBPClass %s by HeroID:%d and ReplaceSkillID:%d from DT_HeroSkillData"),
						__FUNCTION__, *(HeroSkillData->SkillHeroBPClass.ToSoftObjectPath().ToString()), HeroID, ReplaSkillID);
					return HeroSkillData->SkillHeroBPClass.LoadSynchronous();
				}
			}
		}

		// 3、替换技能的角色蓝图配置无效, 使用DT_HeroConfig配置
		if (!HeroConfig->HeroBPClass.IsNull())
		{
			UE_LOG(LogGameMode, Log, TEXT("%hs GetHeroBPClass:%s by HeroID:%d from DT_HeroConfig"), 
				__FUNCTION__, *(HeroConfig->HeroBPClass.ToSoftObjectPath().ToString()), HeroID);
			return HeroConfig->HeroBPClass.LoadSynchronous();
		}
		else
		{
			UE_LOG(LogGameMode, Error, TEXT("ALyraGameMode::GetHeroClass HeroBPClass null config incorrect HeroID %d"), HeroID);
		}
	}
	else
	{
		UE_LOG(LogGameMode, Warning, TEXT("ALyraGameMode::GetHeroClass HeroConfig unload HeroID %d"),HeroID);
		// 异步加载逻辑
		// TWeakObjectPtr<ALyraGameMode> WeakThis = this;
		// UDataRegistrySubsystem::Get()->AcquireItem(
		// 	RegistryId,
		// 	FDataRegistryItemAcquiredCallback::CreateLambda(
		// 		[WeakThis](const FDataRegistryAcquireResult& ItemHandle)
		// 		{
		// 			if (WeakThis.IsValid())
		// 			{
		// 				if (const FNeonHeroConfig* HeroConfig = ItemHandle.GetItem<FNeonHeroConfig>())
		// 				{
		// 					UClass* LoadedClass = HeroConfig->HeroBPClass.LoadSynchronous();
		// 				}
		// 			}
		// 		}
		// 	)
		// );
	}

	// Fallback 默认Pawn
	if (const ULyraPawnData* PawnData = GetPawnDataForController(InController))
	{
		if (PawnData->PawnClass)
		{
			UE_LOG(LogGameMode, Log, TEXT("%hs Get DefaultBPClass:%s from PawnData"), __FUNCTION__, *PawnData->PawnClass->GetName());
			return PawnData->PawnClass;
		}
	}

	return Super::GetDefaultPawnClassForController_Implementation(InController);
}

APawn* ALyraGameMode::SpawnHeroAtTransform_Implementation(AController* NewPlayer, const FTransform& SpawnTransform, bool bAutonomous)
{
	FActorSpawnParameters SpawnInfo;
	SpawnInfo.Instigator = GetInstigator();
	SpawnInfo.ObjectFlags |= RF_Transient;	// Never save the default player pawns into a map.
	SpawnInfo.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
	SpawnInfo.bDeferConstruction = true;

	// 打射线看看当前位置是否已加载地板
	UNeonBlueprintFunctionLibrary::CheckGroundIsLoaded(GetWorld(), SpawnTransform.GetLocation());

	if (UClass* PawnClass = GetHeroClassForController(NewPlayer))
	{
		if (APawn* SpawnedPawn = GetWorld()->SpawnActor<APawn>(PawnClass, SpawnTransform, SpawnInfo))
		{
			if (ULyraPawnExtensionComponent* PawnExtComp = ULyraPawnExtensionComponent::FindPawnExtensionComponent(SpawnedPawn))
			{
				if (const ULyraPawnData* PawnData = GetPawnDataForController(NewPlayer))
				{
					PawnExtComp->SetPawnData(PawnData);
				}
				else
				{
					NEON_UE_LOG(this, LogLyra, Error, TEXT("Game mode was unable to set PawnData on the spawned pawn [%s]."), *GetNameSafe(SpawnedPawn));
				}
			}

			SpawnedPawn->FinishSpawning(SpawnTransform);

			return SpawnedPawn;
		}
		else
		{
			NEON_UE_LOG(this, LogLyra, Error, TEXT("Game mode was unable to spawn Pawn of class [%s] at [%s]."), *GetNameSafe(PawnClass), *SpawnTransform.ToHumanReadableString());
		}
	}
	else
	{
		NEON_UE_LOG(this, LogLyra, Error, TEXT("Game mode was unable to spawn Pawn due to NULL pawn class."));
	}

	return nullptr;
}

APawn* ALyraGameMode::SpawnHeroFor_Implementation(AController* NewPlayer, AActor* StartSpot)
{
	FRotator StartRotation(ForceInit);
	StartRotation.Yaw = StartSpot->GetActorRotation().Yaw;

	// Z轴偏置参数
	FVector ZOffset = FVector(0.0f, 0.0f, 110.0f);
	FVector StartLocation = StartSpot->GetActorLocation() + ZOffset;

	FTransform Transform = FTransform(StartRotation, StartLocation);
	return SpawnHeroAtTransform(NewPlayer, Transform);
}

AActor* ALyraGameMode::ChooseHeroStart_Implementation(AController* Player)
{
	// Choose a player start
	APlayerStart* FoundPlayerStart = nullptr;
	if (UWorld* World = GetWorld())
	{
		// 角色模型蓝图类
		UClass* PawnClass = GetHeroClassForController(Player);
		APawn* PawnToFit = PawnClass ? PawnClass->GetDefaultObject<APawn>() : nullptr;

		// 未占用的出生点数组
		TArray<APlayerStart*> UnOccupiedStartPoints;
		// 被占用的出生点数组
		TArray<APlayerStart*> OccupiedStartPoints;

		// 遍历场景所有的出生点actor
		for (TActorIterator<APlayerStart> It(World); It; ++It)
		{
			if (APlayerStart* PlayerStart = *It)
			{
				if (PlayerStart->IsA<APlayerStartPIE>())
				{
					// Always prefer the first "Play from Here" PlayerStart, if we find one while in PIE mode
					// 适配编辑器模式下的出生于指定位置
					FoundPlayerStart = PlayerStart;
					break;
				}
				else
				{
					FVector ActorLocation = PlayerStart->GetActorLocation();
					const FRotator ActorRotation = PlayerStart->GetActorRotation();
					if (!World->EncroachingBlockingGeometry(PawnToFit, ActorLocation, ActorRotation))
					{
						UnOccupiedStartPoints.Add(PlayerStart);
					}
					else if (World->FindTeleportSpot(PawnToFit, ActorLocation, ActorRotation))
					{
						OccupiedStartPoints.Add(PlayerStart);
					}
				}
			}
		}

		if (FoundPlayerStart == nullptr)
		{
			if (!UnOccupiedStartPoints.IsEmpty())
			{
				// 先在未被占用的出生点中随机取点
				FoundPlayerStart = UnOccupiedStartPoints[FMath::RandRange(0, UnOccupiedStartPoints.Num() - 1)];
			}
			else if (!OccupiedStartPoints.IsEmpty())
			{
				// 实在不行再从被占用的出生点中随机取点
				FoundPlayerStart = OccupiedStartPoints[FMath::RandRange(0, OccupiedStartPoints.Num() - 1)];
			}
		}
	}

	return FoundPlayerStart;
}

#pragma endregion

void ALyraGameMode::GetWarInfo(FString& OutCreaterPlayerUID, int32& OutMaxPlayerCount, FString& OutDifficultyLevel, FString& OutWarName, FString& OutWarMapName)
{
	FString Cmd = FCommandLine::Get();
	FParse::Value(FCommandLine::Get(), TEXT("DifficultyText="), OutDifficultyLevel);
	FParse::Value(FCommandLine::Get(), TEXT("WarMapName="), OutWarMapName);
	FParse::Value(FCommandLine::Get(), TEXT("WarName="), OutWarName);
	FParse::Value(FCommandLine::Get(), TEXT("CreaterPlayerUID="), OutCreaterPlayerUID);
	
	FString MaxPlayerCount;
	FParse::Value(FCommandLine::Get(), TEXT("MaxPlayerCount="), MaxPlayerCount);
	OutMaxPlayerCount = FCString::Atoi(*MaxPlayerCount);
}

void ALyraGameMode::CreatePublicSession()
{
	UGameInstance* GameInstance = GetGameInstance();
	UCommonSessionSubsystem* SessionSubsystem = GameInstance->GetSubsystem<UCommonSessionSubsystem>();
	if (SessionSubsystem)
	{
		if (!SessionSubsystem->IsLocalUserLoggedIn())
		{
			SessionSubsystem->OnLoginComplete_AS.AddUObject(this, &ALyraGameMode::CreatePublicSessionInter);
			SessionSubsystem->EnsureLoggedIn();
		}
		else
		{
			CreatePublicSessionInter(true);
		}
	}
	
}

void ALyraGameMode::CreatePublicSessionInter(bool bWasSuccessful)
{
	IOnlineSubsystem* OnlineSubsystem = IOnlineSubsystem::Get();
	if (!OnlineSubsystem)
	{
		NEON_UE_LOG(this, LogLyra, Error, TEXT("OnlineSubsystem not found"));
		return;
	}
	NEON_UE_LOG(this, LogLyra, Warning, TEXT("OnlineSubsystem: %s"), *OnlineSubsystem->GetSubsystemName().ToString());

	IOnlineSessionPtr SessionInterface = OnlineSubsystem->GetSessionInterface();
	if (!SessionInterface.IsValid())
	{
		NEON_UE_LOG(this, LogLyra, Error, TEXT("SessionInterface is invalid"));
		return;
	}

	if (SessionInterface->GetNamedSession(NAME_GameSession))
	{
		/*SessionInterface->OnDestroySessionCompleteDelegates.AddUObject(this, &ALyraGameMode::OnDestroySessionCompleteDelegates);
		SessionInterface->DestroySession(NAME_GameSession);*/
	}
	else
	{
		OnDestroySessionCompleteDelegates(NAME_GameSession, true);
	}
}

void ALyraGameMode::OnDestroySessionCompleteDelegates(FName SessionName, bool bWasSuccessful)
{
	IOnlineSubsystem* OnlineSubsystem = IOnlineSubsystem::Get();
	if (!OnlineSubsystem)
	{
		NEON_UE_LOG(this, LogLyra, Error, TEXT("OnlineSubsystem not found"));
		return;
	}

	IOnlineSessionPtr SessionInterface = OnlineSubsystem->GetSessionInterface();
	if (!SessionInterface.IsValid())
	{
		NEON_UE_LOG(this, LogLyra, Error, TEXT("SessionInterface is invalid"));
		return;
	}

	int32 MaxPlayerCount;
	FString CreaterPlayerUID, DifficultyLevel, WarName, WarMapName;
	GetWarInfo(
		CreaterPlayerUID,
		MaxPlayerCount,
		DifficultyLevel,
		WarName,
		WarMapName
	);

	// 构建 SessionSettings
	TSharedPtr<FOnlineSessionSettings> SessionSettings = MakeShared<FOnlineSessionSettings>();

	//战局信息
	SessionSettings->Set(FName(TEXT("IP")), UNeonBlueprintFunctionLibrary::GetLocalIP(), EOnlineDataAdvertisementType::ViaOnlineService);
	SessionSettings->Set(FName(TEXT("DIFFICULTY")), DifficultyLevel, EOnlineDataAdvertisementType::ViaOnlineService);
	SessionSettings->Set(FName(TEXT("WARNAME")), WarName, EOnlineDataAdvertisementType::ViaOnlineService);
	SessionSettings->Set(FName(TEXT("WARMAPNAME")), WarMapName, EOnlineDataAdvertisementType::ViaOnlineService);
	SessionSettings->Set(FName(TEXT("CREATERPLAYERUID")), CreaterPlayerUID, EOnlineDataAdvertisementType::ViaOnlineService);
	SessionSettings->Set(FName(TEXT("WARCOMPLETE")), false, EOnlineDataAdvertisementType::ViaOnlineService);
	SessionSettings->Set(FName(TEXT("CURPLAYERNUM")), 0, EOnlineDataAdvertisementType::ViaOnlineService);

	SessionSettings->bIsLANMatch = true;
	SessionSettings->NumPublicConnections = MaxPlayerCount;
	SessionSettings->bShouldAdvertise = true;
	SessionSettings->bUsesPresence = false;
	SessionSettings->bAllowJoinInProgress = true;
	SessionSettings->bAllowJoinViaPresence = true;

	SessionInterface->OnCreateSessionCompleteDelegates.AddUObject(this, &ALyraGameMode::OnCreateSessionComplete);
	bool bStarted = SessionInterface->CreateSession(0, NAME_GameSession, *SessionSettings);

	if (bStarted)
	{
		NEON_UE_LOG(this, LogLyra, Log, TEXT("ALyraGameMode::CreatePublicSession Creating session..."));
		//GetWorld()->ServerTravel(TEXT("/Game/Plugins/NeonBaseGame/Maps/TestMaps/Alexi_TestMap/NewMap_test13?listen"));
	}
	else
	{
		NEON_UE_LOG(this, LogLyra, Error, TEXT("ALyraGameMode::CreatePublicSession Failed to start session creation"));
	}
}

void ALyraGameMode::OnCreateSessionComplete(FName SessionName, bool bWasSuccessful)
{
	NEON_UE_LOG(this, LogLyra, Log, TEXT("Session Created: %s, Success: %s"), *SessionName.ToString(), bWasSuccessful ? TEXT("Yes") : TEXT("No"));

	if (bWasSuccessful)
	{
		UWorld* World = GetWorld();
		if (World)
		{
			int32 MaxPlayerCount;
			FString CreaterPlayerUID, DifficultyLevel, WarName, WarMapName;
			GetWarInfo(
				CreaterPlayerUID,
				MaxPlayerCount,
				DifficultyLevel,
				WarName,
				WarMapName
			);
			/*FString MapName = TEXT("/NeonBaseGame/Maps/TestMaps/Alexi_TestMap/NewMap_test13.NewMap_test13");
			FString Options = FString::Printf(TEXT("?listen?sessionName=%s?WarName=%s?WarMapName=%s?Difficulty=%s?MaxPlayerCount=16?CreaterPlayerUID=%s"),
				*SessionName.ToString(), *WarName, *WarMapName, *DifficultyLevel, *FString::Printf(TEXT("%lld"), CreaterPlayerUID));
			
			NEON_UE_LOG(this, LogLyra, Log, TEXT("%s"), *(MapName + Options));
			World->ServerTravel(MapName + Options, true);*/
		}
	}
	
}

void ALyraGameMode::UpdateCurPlayerNum()
{
	int32 CurrentPlayers = GetGameState<AGameStateBase>()->PlayerArray.Num();

	if (IOnlineSubsystem* OSS = IOnlineSubsystem::Get())
	{
		if (IOnlineSessionPtr SessionInterface = OSS->GetSessionInterface())
		{
			FNamedOnlineSession* Session = SessionInterface->GetNamedSession(NAME_GameSession);
			if (Session)
			{
				Session->SessionSettings.Set(FName("CURPLAYERNUM"), CurrentPlayers, EOnlineDataAdvertisementType::ViaOnlineServiceAndPing);
				SessionInterface->UpdateSession(NAME_GameSession, Session->SessionSettings, true);
				NEON_UE_LOG(this, LogLyra, Warning, TEXT("UNeonPlayerRespawnComponent::WarComplete Set SessionSettings.bShouldAdvertise false"), *GetName());
			}
		}
	}
}