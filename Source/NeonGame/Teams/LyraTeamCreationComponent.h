// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "Components/GameStateComponent.h"
#include "GameFramework/GameplayMessageSubsystem.h"

#include "LyraTeamCreationComponent.generated.h"

class ULyraExperienceDefinition;
class ALyraTeamPublicInfo;
class ALyraTeamPrivateInfo;
class ALyraPlayerState;
class AGameModeBase;
class APlayerController;
class ULyraTeamDisplayAsset;
struct FLyraVerbMessage;

USTRUCT(BlueprintType)
struct FNeonBaseTeamInfo
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Display")
	TObjectPtr<ULyraTeamDisplayAsset> DisplayAsset = nullptr;

	/** 阵营伤害系数*/
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Damage")
	float TeamDamageMulti = 0.5f;

	/** 是否为怪物阵营 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Setting")
	bool bIsMonsterTeam = false;
};

/** 相同阵营的玩家列表 */
USTRUCT(BlueprintType)
struct FNeonTeamPlayerInfo
{
	GENERATED_BODY()

	FNeonTeamPlayerInfo()
	{}

	// FindByKey/IndexOfByKey
	inline bool operator==(int32 InTeamID) const
	{
		return InTeamID > 0 && InTeamID == TeamID;
	}

public:

	FNeonTeamPlayerInfo(int32 InTeamID)
		:TeamID(InTeamID)
	{
	}
	TArray<APlayerState*> GetPlayerList() { return PlayerList; }

	void AddPlayer(APlayerState* PS);

private:
	// 阵营ID
	int32 TeamID;

	// 玩家列表
	TArray<APlayerState*> PlayerList;
};

UCLASS(Blueprintable)
class ULyraTeamCreationComponent : public UGameStateComponent
{
	GENERATED_BODY()

public:
	ULyraTeamCreationComponent(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

	/** 获取当前UltraSky系统的白天黑夜状态 */
	UFUNCTION(BlueprintNativeEvent)
	bool IsDayTime();

	//~UObject interface
#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(class FDataValidationContext& Context) const override;
#endif
	//~End of UObject interface

	//~UActorComponent interface
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	//~End of UActorComponent interface

private:
	void OnExperienceLoaded(const ULyraExperienceDefinition* Experience);

protected:
	// List of teams to create (id to display asset mapping, the display asset can be left unset if desired)
	UPROPERTY(EditDefaultsOnly, Category=Teams)
	TMap<uint8, FNeonBaseTeamInfo> TeamsToCreate;

	UPROPERTY(EditDefaultsOnly, Category=Teams)
	TSubclassOf<ALyraTeamPublicInfo> PublicTeamInfoClass;

	UPROPERTY(EditDefaultsOnly, Category=Teams)
	TSubclassOf<ALyraTeamPrivateInfo> PrivateTeamInfoClass;

	/** 玩家是否处于相同队伍 */
	UPROPERTY(EditDefaultsOnly, Category=Teams)
	bool bIsPlayerAtSameTeam;

	/** 是否开启任务失败判断 */
	UPROPERTY(EditDefaultsOnly, Category="Mission")
	bool bEnableMissionJudgment = true;

	/** 复活道具ID */
	UPROPERTY(EditDefaultsOnly, Category="Mission")
	int32 ResurreItemID = 50501101;

	UPROPERTY(EditDefaultsOnly, Category="Mission")
	int32 ResurrectItemIDFree = 50501102;//赠送复活道具，只能用于复活自己

	/** 不同阵营的玩家列表 */
	TArray<FNeonTeamPlayerInfo> TeamPlayerList;

	FGameplayMessageListenerHandle DeathEventHandle;

	FGameplayMessageListenerHandle DeathFinishedEventHandle;

#if WITH_SERVER_CODE
protected:
	virtual void ServerCreateTeams();
	virtual void ServerAssignPlayersToTeams();

	/** Sets the team ID for the given player state. Spectator-only player states will be stripped of any team association. */
	virtual void ServerChooseTeamForPlayer(ALyraPlayerState* PS);

private:
	void OnPlayerInitialized(AGameModeBase* GameMode, AController* NewPlayer);
	void ServerCreateTeam(int32 TeamId, const FNeonBaseTeamInfo& NeonBaseTeamInfo);

	/** returns the Team ID with the fewest active players, or INDEX_NONE if there are no valid teams */
	int32 GetLeastPopulatedTeamID() const;
#endif

public:
	/** 根据阵营ID获取玩家列表 */
	bool GetPlayerListByTeamID(int32 TeamID, TArray<APlayerState*>& PlayerList);

	/** 将玩家添加到指定列表 */
	void AddPlayerToListByTeamID(int32 TeamID, APlayerState* PlayerState);

	/** 指定阵营的所有玩家是否都已阵亡 */
	bool IsAllTeamMemberDeath(int32 TeamID);

	/** 指定阵营的所有玩家是否都已欠缺复活道具 */
	bool IsAllTeamMemberOutOfResurre(int32 TeamID);

	/** 获取阵营内所有玩家的复活道具数量 */
	int32 GetAllTeamMemberResurreItemCount(int32 TeamID);

	/** 处理玩家死亡事件 */
	void OnPlayerDeathEvent(FGameplayTag Channel, const FLyraVerbMessage& Payload);

	/** 处理玩家死亡完成事件 */
	void OnPlayerDeathFinishedEvent(FGameplayTag Channel, const FLyraVerbMessage& Payload);

	//游戏结束后
	void OnGameOver();
};