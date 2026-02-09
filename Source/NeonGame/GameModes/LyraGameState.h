// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "AbilitySystemInterface.h"
#include "ModularGameState.h"
#include "Base/NeonGameTypes.h"
#include "LyraGameState.generated.h"

struct FLyraVerbMessage;

class APlayerState;
class UAbilitySystemComponent;
class ULyraAbilitySystemComponent;
class ULyraExperienceManagerComponent;
class UObject;
struct FFrame;
struct FStreamableHandle;
struct FWholeGameCountData;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnGameplayDifficultyChanged, EGameDifficultyLevel, OldDifficultyLevel, EGameDifficultyLevel, NewDifficultyLevel);

/**
 * ALyraGameState
 *
 *	The base game state class used by this project.
 */
UCLASS(Config = Game)
class NEONGAME_API ALyraGameState : public AModularGameStateBase, public IAbilitySystemInterface
{
	GENERATED_BODY()

public:

	ALyraGameState(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

	//~AActor interface
	virtual void PreInitializeComponents() override;
	virtual void PostInitializeComponents() override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void Tick(float DeltaSeconds) override;
	//~End of AActor interface

	//~AGameStateBase interface
	virtual void AddPlayerState(APlayerState* PlayerState) override;
	virtual void RemovePlayerState(APlayerState* PlayerState) override;
	virtual void SeamlessTravelTransitionCheckpoint(bool bToTransitionMap) override;
	//~End of AGameStateBase interface

	//~IAbilitySystemInterface
	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override;
	//~End of IAbilitySystemInterface

	// Gets the ability system component used for game wide things
	UFUNCTION(BlueprintCallable, Category = "Lyra|GameState")
	ULyraAbilitySystemComponent* GetLyraAbilitySystemComponent() const { return AbilitySystemComponent; }

	// Send a message that all clients will (probably) get
	// (use only for client notifications like eliminations, server join messages, etc... that can handle being lost)
	UFUNCTION(NetMulticast, Unreliable, BlueprintCallable, Category = "Lyra|GameState")
	void MulticastMessageToClients(const FLyraVerbMessage Message);

	// Send a message that all clients will be guaranteed to get
	// (use only for client notifications that cannot handle being lost)
	UFUNCTION(NetMulticast, Reliable, BlueprintCallable, Category = "Lyra|GameState")
	void MulticastReliableMessageToClients(const FLyraVerbMessage Message);

	// Gets the server's FPS, replicated to clients
	float GetServerFPS() const;

	// Indicate the local player state is recording a replay
	void SetRecorderPlayerState(APlayerState* NewPlayerState);

	// Gets the player state that recorded the replay, if valid
	APlayerState* GetRecorderPlayerState() const;

	// Delegate called when the replay player state changes
	DECLARE_MULTICAST_DELEGATE_OneParam(FOnRecorderPlayerStateChanged, APlayerState*);
	FOnRecorderPlayerStateChanged OnRecorderPlayerStateChangedEvent;

private:
	// Handles loading and managing the current gameplay experience
	UPROPERTY()
	TObjectPtr<ULyraExperienceManagerComponent> ExperienceManagerComponent;

	// The ability system component subobject for game-wide things (primarily gameplay cues)
	UPROPERTY(VisibleAnywhere, Category = "Lyra|GameState")
	TObjectPtr<ULyraAbilitySystemComponent> AbilitySystemComponent;

protected:
	UPROPERTY(Replicated)
	float ServerFPS;

	UPROPERTY(Replicated)
	int ServerMonsterAliveCount;

	UPROPERTY(Replicated)
	int ServerMonsterDeadBodyCount;

	int ClientMonsterAliveCount;
	int ClientMonsterDeadBodyCount;
	
	// 服务器怪物无效数量
	UPROPERTY(Replicated)
	int ServerMonsterInactiveCount;
	// 客户端无效怪物数量
	int ClientMonsterInactiveCount = 0;

	// The player state that recorded a replay, it is used to select the right pawn to follow
	// This is only set in replay streams and is not replicated normally
	UPROPERTY(Transient, ReplicatedUsing = OnRep_RecorderPlayerState)
	TObjectPtr<APlayerState> RecorderPlayerState;

	UFUNCTION()
	void OnRep_RecorderPlayerState();

	// begin #ZLF1003 Add TimeLine
public:
	float BaseSyncWorldTime = 0.f;
	double BaseSyncPlatformTime = 0;
	// end #ZLF1003

	void AddMonsterAliveCount(int DeltaCount);
	void AddMonsterDeadBodyCount(int DeltaCount);

	int GetMonsterAliveCount(bool IsServer) const;
	int GetMonsterDeadBodyCount(bool IsServer) const;

	void AddMonsterInactiveCount(int DeltaCount);
	int GetMonsterInactiveCount(bool IsServer) const;

protected:
	void ResetMonsterInactiveCount();

#pragma region GameDifficulty
public:
	void SetGameDifficultyLevel(EGameDifficultyLevel InGameDifficultyLevel);
	EGameDifficultyLevel GetGameDifficultyLevel();
	
	FOnGameplayDifficultyChanged& GetGameplayDifficultyChangeDelegate() { return OnGameplayDifficultyChanged; }

protected:
	UPROPERTY(BlueprintAssignable)
	FOnGameplayDifficultyChanged OnGameplayDifficultyChanged;
	
	UPROPERTY(ReplicatedUsing = OnRep_CurrentDifficultyLevel)
	EGameDifficultyLevel CurrentDifficultyLevel = EGameDifficultyLevel::None;

	UFUNCTION()
	void OnRep_CurrentDifficultyLevel();
#pragma endregion

#pragma region Task
public:
	void SetTaskLineID(int32 InTaskLineID);
	UFUNCTION(BlueprintCallable)
	int32 GetTaskLineID() const;

protected:

	UPROPERTY(ReplicatedUsing = OnRep_TaskLineID)
	int32 TaskLineID = INDEX_NONE;

	UFUNCTION()
	void OnRep_TaskLineID();
#pragma endregion

#pragma region 结算数据
public:
	UFUNCTION(BlueprintCallable)
	void AddPlayerCountDatas(FWholeGameCountData Data);

	UFUNCTION(BlueprintCallable)
	TArray<FWholeGameCountData> & GetPlayerCountDatas();

	UFUNCTION(BlueprintCallable)
	FWholeGameCountData GetPlayerCountData(int64 PlayerUID);

	void SetPlayerWholeGameCountData(int64 PlayerUID);

	void ReSetPlayerWholeGameCountData(int64 OldPlayUID, int64 NewPlayerUID);

	// 统计总伤害
	void CountWholeGameDamage(int64 PlayerUID, float value);

	// 统计总恢复
	void CountWholeGameHealing(int64 PlayerUID, float value);

	// 统计总击杀
	void CountWholeGameKills(int64 PlayerUID, int32 value);

	// 统计死亡
	void CountDeath(int64 PlayerUID, int32 value);

	// 结算统计收获
	void CountWholeGameGetValue(int64 PlayerUID, int32 Value);

	void SetCountWholeGamePlayerColor(int64 PlayerUID, const FLinearColor& Color);

	void SetCountWholeGamePlayerName(int64 PlayerUID, const FString& PlayerName);
	
	void SetCountWholeGamePlayerOffline(int64 PlayerUID, bool Offline);
	
	void SetCountWholeGamePlayerEvacuationResult(int64 PlayerUID, bool bEvacuationSucceed);

protected:
	// 玩家结算数据
	UPROPERTY(ReplicatedUsing = OnRep_PlayerCountDatas)
	TArray<FWholeGameCountData> PlayerCountDatas;

	UFUNCTION()
	void OnRep_PlayerCountDatas();
private:

	void RefreshPlayerCountDatas();

	float WholeGameCountTime = 0.f;

	float WholeGameCountRefreshTime = 1.f;
public:
#pragma endregion
};
