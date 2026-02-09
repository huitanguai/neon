// Copyright Epic Games, Inc. All Rights Reserved.

#include "LyraGameState.h"

#include "AbilitySystem/LyraAbilitySystemComponent.h"
#include "Async/TaskGraphInterfaces.h"
#include "GameFramework/GameplayMessageSubsystem.h"
#include "GameModes/LyraExperienceManagerComponent.h"
#include "Messages/LyraVerbMessage.h"
#include "Player/LyraPlayerState.h"
#include "LyraLogChannels.h"
#include "LyraWorldSettings.h"
#include "Engine/AssetManager.h"
#include "Engine/StreamableManager.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Net/UnrealNetwork.h"
#include "System/Asset/NeonAssetSettings.h"
#include "Tools/NeonBlueprintFunctionLibrary.h"
#include "UI/Subsystem/LyraUIManagerSubsystem.h"
#include "Tools/NeonLogSetting.h"
#include "ScriptSystem/NeonClientScriptSystemMgr.h"
#include "CppCallAsFunc/ClientCppCallAs.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(LyraGameState)

class APlayerState;
class FLifetimeProperty;

extern ENGINE_API float GAverageFPS;


ALyraGameState::ALyraGameState(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = true;

	AbilitySystemComponent = ObjectInitializer.CreateDefaultSubobject<ULyraAbilitySystemComponent>(this, TEXT("AbilitySystemComponent"));
	AbilitySystemComponent->SetIsReplicated(true);
	AbilitySystemComponent->SetReplicationMode(EGameplayEffectReplicationMode::Mixed);

	ExperienceManagerComponent = CreateDefaultSubobject<ULyraExperienceManagerComponent>(TEXT("ExperienceManagerComponent"));

	ServerFPS = 0.0f;
	ServerMonsterAliveCount = 0;
	ServerMonsterDeadBodyCount = 0;
	ClientMonsterAliveCount = 0;
	ClientMonsterDeadBodyCount = 0;
}

void ALyraGameState::PreInitializeComponents()
{
	Super::PreInitializeComponents();
}

void ALyraGameState::PostInitializeComponents()
{
	Super::PostInitializeComponents();

	check(AbilitySystemComponent);
	AbilitySystemComponent->InitAbilityActorInfo(/*Owner=*/ this, /*Avatar=*/ this);
}

UAbilitySystemComponent* ALyraGameState::GetAbilitySystemComponent() const
{
	return AbilitySystemComponent;
}

void ALyraGameState::BeginPlay()
{
	Super::BeginPlay();

	if (GetNetMode() == ENetMode::NM_Client)
	{
		FNeonGameVersionInfo GameVersionInfo = UNeonBlueprintFunctionLibrary::GetGameVersionInfo();
		if (GameVersionInfo.IsDataValid)
		{
			NEON_UE_LOG(this, LogLyra, Log, TEXT("ALyraGameState::BeginPlay GameVersionInfo %s"), *(GameVersionInfo.ToString()));
		}
	}
}

void ALyraGameState::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Super::EndPlay(EndPlayReason);
}

void ALyraGameState::AddPlayerState(APlayerState* PlayerState)
{
	Super::AddPlayerState(PlayerState);
}

void ALyraGameState::RemovePlayerState(APlayerState* PlayerState)
{
	//@TODO: This isn't getting called right now (only the 'rich' AGameMode uses it, not AGameModeBase)
	// Need to at least comment the engine code, and possibly move things around
	Super::RemovePlayerState(PlayerState);
}

void ALyraGameState::SeamlessTravelTransitionCheckpoint(bool bToTransitionMap)
{
	// Remove inactive and bots
	for (int32 i = PlayerArray.Num() - 1; i >= 0; i--)
	{
		APlayerState* PlayerState = PlayerArray[i];
		if (PlayerState && (PlayerState->IsABot() || PlayerState->IsInactive()))
		{
			RemovePlayerState(PlayerState);
		}
	}
}

void ALyraGameState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ThisClass, ServerFPS);
	DOREPLIFETIME(ThisClass, ServerMonsterAliveCount);
	DOREPLIFETIME(ThisClass, ServerMonsterDeadBodyCount);
	DOREPLIFETIME(ThisClass, ServerMonsterInactiveCount);

	DOREPLIFETIME_CONDITION(ThisClass, RecorderPlayerState, COND_ReplayOnly);

	FDoRepLifetimeParams SharedParams;
	SharedParams.bIsPushBased = true;

	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, CurrentDifficultyLevel, SharedParams);
	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, PlayerCountDatas, SharedParams);
	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, TaskLineID, SharedParams);
}

void ALyraGameState::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (GetLocalRole() == ROLE_Authority)
	{
		ServerFPS = GAverageFPS;

		if (WholeGameCountTime >= WholeGameCountRefreshTime)
		{
			RefreshPlayerCountDatas();
			WholeGameCountTime = 0.f;
		}
		else
		{
			WholeGameCountTime += DeltaSeconds;
		}
	}
}

void ALyraGameState::MulticastMessageToClients_Implementation(const FLyraVerbMessage Message)
{
	if (GetNetMode() == NM_Client)
	{
		UGameplayMessageSubsystem::Get(this).BroadcastMessage(Message.Verb, Message);
	}
}

void ALyraGameState::MulticastReliableMessageToClients_Implementation(const FLyraVerbMessage Message)
{
	MulticastMessageToClients_Implementation(Message);
}

float ALyraGameState::GetServerFPS() const
{
	return ServerFPS;
}

void ALyraGameState::SetRecorderPlayerState(APlayerState* NewPlayerState)
{
	if (RecorderPlayerState == nullptr)
	{
		// Set it and call the rep callback so it can do any record-time setup
		RecorderPlayerState = NewPlayerState;
		OnRep_RecorderPlayerState();
	}
	else
	{
		NEON_UE_LOG(this, LogLyra, Warning, TEXT("SetRecorderPlayerState was called on %s but should only be called once per game on the primary user"), *GetName());
	}
}

APlayerState* ALyraGameState::GetRecorderPlayerState() const
{
	// TODO: Maybe auto select it if null?

	return RecorderPlayerState;
}

void ALyraGameState::OnRep_RecorderPlayerState()
{
	OnRecorderPlayerStateChangedEvent.Broadcast(RecorderPlayerState);
}

#pragma region GameDifficulty
void ALyraGameState::SetGameDifficultyLevel(EGameDifficultyLevel InGameDifficultyLevel)
{
	EGameDifficultyLevel OldDifficultyLevel = CurrentDifficultyLevel;
	MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, CurrentDifficultyLevel, this);
	CurrentDifficultyLevel = InGameDifficultyLevel;
	if (OnGameplayDifficultyChanged.IsBound())
	{
		OnGameplayDifficultyChanged.Broadcast(OldDifficultyLevel, CurrentDifficultyLevel);
	}
}

EGameDifficultyLevel ALyraGameState::GetGameDifficultyLevel()
{
	return CurrentDifficultyLevel;
}

void ALyraGameState::OnRep_CurrentDifficultyLevel()
{

}
#pragma endregion

#pragma region Task
void ALyraGameState::SetTaskLineID(int32 InTaskLineID)
{
	if (!HasAuthority()) return;
	TaskLineID = InTaskLineID;
	MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, TaskLineID, this);

	ENetMode NM = GetNetMode();
	if (NM != ENetMode::NM_DedicatedServer)
	{
		OnRep_TaskLineID();
	} 
} 

int32 ALyraGameState::GetTaskLineID() const
{
	return TaskLineID;
}

void ALyraGameState::OnRep_TaskLineID()
{
	UE_LOG(LogLyra, Warning, TEXT("ALyraGameState::OnRep_TaskLineID : TaskID:%d"), TaskLineID);
	if (UNeonClientScriptSystemMgr* ClientSysMgr = UNeonClientScriptSystemMgr::Get(this))
	{
		if (UClientCppCallAs* Cpp2AsProxy = ClientSysMgr->GetCppCallAsProxy())
		{
			Cpp2AsProxy->OnRepTaskLineIDFromServer(TaskLineID);
		}
	}
}
#pragma endregion

#pragma region 结算数据
void ALyraGameState::AddPlayerCountDatas(FWholeGameCountData Data)
{
	PlayerCountDatas.Add(MoveTemp(Data));
}

TArray<FWholeGameCountData>& ALyraGameState::GetPlayerCountDatas()
{
	return PlayerCountDatas;
}

FWholeGameCountData ALyraGameState::GetPlayerCountData(int64 PlayerUID)
{
	for (FWholeGameCountData& PlayerCountData : PlayerCountDatas)
	{
		if (PlayerCountData.PlayerUID == PlayerUID)
		{
			return PlayerCountData;
		}
	}
	return FWholeGameCountData();
}

void ALyraGameState::SetPlayerWholeGameCountData(int64 PlayerUID)
{
	for (FWholeGameCountData& PlayerCountData : PlayerCountDatas)
	{
		if (PlayerCountData.PlayerUID == PlayerUID)
		{
			return;
		}
	}

	FWholeGameCountData Temp;
	Temp.PlayerUID = PlayerUID;
	PlayerCountDatas.Add(MoveTemp(Temp));
	MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, PlayerCountDatas, this);
}

void ALyraGameState::ReSetPlayerWholeGameCountData(int64 OldPlayUID, int64 NewPlayerUID)
{
	for (FWholeGameCountData& PlayerCountData : PlayerCountDatas)
	{
		if (PlayerCountData.PlayerUID == OldPlayUID)
		{
			PlayerCountData.PlayerUID = NewPlayerUID;
			MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, PlayerCountDatas, this);
			return;
		}
	}
}

void ALyraGameState::CountWholeGameDamage(int64 PlayerUID, float value)
{
	for (FWholeGameCountData &PlayerCountData : PlayerCountDatas)
	{
		if (PlayerCountData.PlayerUID == PlayerUID)
		{
			PlayerCountData.WholeGameDamage += value;
			//NEON_UE_LOG(this, LogLyra, Warning, TEXT("ALyraGameState::CountWholeGameDamage PlayerUID : %lld, WholeGameDamage: %f, addvalue : %f"), PlayerUID, PlayerCountData.WholeGameDamage, value);
			//MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, PlayerCountDatas, this);
			return;
		}
	}
}

void ALyraGameState::CountWholeGameHealing(int64 PlayerUID, float value)
{
	for (FWholeGameCountData& PlayerCountData : PlayerCountDatas)
	{
		if (PlayerCountData.PlayerUID == PlayerUID)
		{
			PlayerCountData.WholeGameHealing += value;
			MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, PlayerCountDatas, this);
			return;
		}
	}
}

void ALyraGameState::CountWholeGameKills(int64 PlayerUID, int32 value)
{
	for (FWholeGameCountData& PlayerCountData : PlayerCountDatas)
	{
		if (PlayerCountData.PlayerUID == PlayerUID)
		{
			PlayerCountData.WholeGameKills += value;
			NEON_UE_LOG(this, LogLyra, Log, TEXT("ALyraGameState::CountWholeGameKills PlayerUID : %lld, WholeGameKills: %d, addvalue : %d"), PlayerUID, PlayerCountData.WholeGameKills, value);
			MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, PlayerCountDatas, this);
			return;
		}
	}

}

void ALyraGameState::CountDeath(int64 PlayerUID, int32 value)
{
	for (FWholeGameCountData& PlayerCountData : PlayerCountDatas)
	{
		if (PlayerCountData.PlayerUID == PlayerUID)
		{
			PlayerCountData.DeathCount += value;
			NEON_UE_LOG(this, LogLyra, Log, TEXT("ALyraGameState::CountDeath PlayerUID : %lld, DeathCount: %d, addvalue : %d"), PlayerUID, PlayerCountData.DeathCount, value);
			MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, PlayerCountDatas, this);
			return;
		}
	}
}

void ALyraGameState::CountWholeGameGetValue(int64 PlayerUID, int32 Value)
{
	for (FWholeGameCountData& PlayerCountData : PlayerCountDatas)
	{
		if (PlayerCountData.PlayerUID == PlayerUID)
		{
			PlayerCountData.WholeGameGetValue = Value;
			NEON_UE_LOG(this, LogLyra, Log, TEXT("ALyraGameState::CountWholeGameGetValue PlayerUID : %lld, WholeGameGetValue: %d, addvalue : %d"), PlayerUID, PlayerCountData.WholeGameGetValue, Value);
			MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, PlayerCountDatas, this);
			return;
		}
	}

}

void ALyraGameState::SetCountWholeGamePlayerColor(int64 PlayerUID, const FLinearColor& Color)
{
	for (FWholeGameCountData & PlayerCountData : PlayerCountDatas)
	{
		if (PlayerCountData.PlayerUID == PlayerUID)
		{
			PlayerCountData.PlayerNameColor = Color;
			NEON_UE_LOG(this, LogLyra, Log, TEXT("ALyraGameState::SetCountWholeGamePlayerColor PlayerUID : %lld, OldPlayerColor: %s, NewPlayerColor : %s"), PlayerUID, *PlayerCountData.PlayerNameColor.ToString(), *Color.ToString());
			MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, PlayerCountDatas, this);
			return;
		}
	}
}

void ALyraGameState::SetCountWholeGamePlayerName(int64 PlayerUID, const FString& PlayerName)
{
	for (FWholeGameCountData& PlayerCountData : PlayerCountDatas)
	{
		if (PlayerCountData.PlayerUID == PlayerUID)
		{
			PlayerCountData.PlayerName = PlayerName;
			NEON_UE_LOG(this, LogLyra, Log, TEXT("ALyraGameState::SetCountWholeGamePlayerColor PlayerUID : %lld, PlayerName: %s"), PlayerUID, *PlayerName);
			MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, PlayerCountDatas, this);
			return;
		}
	}
}

void ALyraGameState::SetCountWholeGamePlayerOffline(int64 PlayerUID, bool bInOffline)
{
	for (FWholeGameCountData& PlayerCountData : PlayerCountDatas)
	{
		if (PlayerCountData.PlayerUID == PlayerUID)
		{
			PlayerCountData.bOffline = bInOffline;
			NEON_UE_LOG(this, LogLyra, Log, TEXT("ALyraGameState::SetCountWholeGamePlayerOffline PlayerUID : %lld, bOffline: %s"), PlayerUID, bInOffline ? TEXT("true") : TEXT("false"));
			MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, PlayerCountDatas, this);
			return;
		}
	}
}

void ALyraGameState::SetCountWholeGamePlayerEvacuationResult(int64 PlayerUID, bool bEvacuationSucceed)
{
	for (FWholeGameCountData& PlayerCountData : PlayerCountDatas)
	{
		if (PlayerCountData.PlayerUID == PlayerUID)
		{
			PlayerCountData.bEvacuationSucceed = bEvacuationSucceed;
			NEON_UE_LOG(this, LogLyra, Log, TEXT("ALyraGameState::SetCountWholeGamePlayerOffline PlayerUID : %lld, bEvacuationSucceed: %s"), PlayerUID, bEvacuationSucceed ? TEXT("true") : TEXT("false"));
			MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, PlayerCountDatas, this);
			return;
		}
	}
}

void ALyraGameState::OnRep_PlayerCountDatas()
{

}
void ALyraGameState::RefreshPlayerCountDatas()
{
	if (!HasAuthority()) return;
	MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, PlayerCountDatas, this);
	ForceNetUpdate();
	ENetMode NM = GetNetMode();
	if (NM != ENetMode::NM_DedicatedServer)
	{
		OnRep_PlayerCountDatas();
	}
}

#pragma endregion

void ALyraGameState::AddMonsterAliveCount(int DeltaCount)
{
	if (GetNetMode() == ENetMode::NM_Client)
	{
		ClientMonsterAliveCount += DeltaCount;
		if (ClientMonsterAliveCount < 0)
			ClientMonsterAliveCount = 0;
	}
	else
	{
		ServerMonsterAliveCount += DeltaCount;
		if (ServerMonsterAliveCount < 0)
			ServerMonsterAliveCount = 0;
	}
}

void ALyraGameState::AddMonsterDeadBodyCount(int DeltaCount)
{
	if (GetNetMode() == ENetMode::NM_Client)
	{
		ClientMonsterDeadBodyCount += DeltaCount;
		if (ClientMonsterDeadBodyCount < 0)
			ClientMonsterDeadBodyCount = 0;
	}
	else
	{
		ServerMonsterDeadBodyCount += DeltaCount;
		if (ServerMonsterDeadBodyCount < 0)
			ServerMonsterDeadBodyCount = 0;
	}
}

int ALyraGameState::GetMonsterAliveCount(bool IsServer) const
{
	if(IsServer)
		return ServerMonsterAliveCount;
	else
		return ClientMonsterAliveCount;
}

int ALyraGameState::GetMonsterDeadBodyCount(bool IsServer) const
{
	if(IsServer)
		return ServerMonsterDeadBodyCount;
	else
		return ClientMonsterDeadBodyCount;
}

void ALyraGameState::AddMonsterInactiveCount(int DeltaCount)
{
	if (GetNetMode() == ENetMode::NM_Client)
	{
		ClientMonsterInactiveCount += DeltaCount;
		if (ClientMonsterInactiveCount < 0)
			ClientMonsterInactiveCount = 0;
	}
	else
	{
		ServerMonsterInactiveCount += DeltaCount;
		if (ServerMonsterInactiveCount < 0)
			ServerMonsterInactiveCount = 0;
	}
}

int ALyraGameState::GetMonsterInactiveCount(bool IsServer) const
{
	if(IsServer)
		return ServerMonsterInactiveCount;
	else
		return ClientMonsterInactiveCount;	
}

void ALyraGameState::ResetMonsterInactiveCount()
{
	if (GetNetMode() != ENetMode::NM_Client)
	{
		ServerMonsterInactiveCount = 0;
	}
	else
	{
		ClientMonsterInactiveCount = 0;
	}
}
