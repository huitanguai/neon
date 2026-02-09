// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "ModularGameMode.h"
#include "NeonDsLogic/NeonDsDefine.h"
#include "LyraGameMode.generated.h"

struct FNeonRespawnLocationParams;
enum class ECommonUserOnlineContext : uint8;
class AActor;
class AController;
class AGameModeBase;
class APawn;
class APlayerController;
class ALyraPlayerController;
class UClass;
class ULyraExperienceDefinition;
class ULyraPawnData;
class UObject;
class ALyraPlayerState;
class UNeonPlayerRespawnComponent;
class UNeonRespawnPipelineAsset;
struct FFrame;
struct FPrimaryAssetId;
struct FSlateBrush;
struct FPlayerNameColorData;
enum class ECommonSessionOnlineMode : uint8;

/**
 * Post login event, triggered when a player or bot joins the game as well as after seamless and non seamless travel
 *
 * This is called after the player has finished initialization
 */
DECLARE_MULTICAST_DELEGATE_TwoParams(FOnLyraGameModePlayerInitialized, AGameModeBase* /*GameMode*/, AController* /*NewPlayer*/);

/**
 * ALyraGameMode
 *
 *	The base game mode class used by this project.
 */
UCLASS(Config = Game, Meta = (ShortTooltip = "The base game mode class used by this project."))
class NEONGAME_API ALyraGameMode : public AModularGameModeBase
{
	GENERATED_BODY()

public:

	ALyraGameMode(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

	UFUNCTION(BlueprintCallable, Category = "Lyra|Pawn")
	const ULyraPawnData* GetPawnDataForController(const AController* InController) const;

	UFUNCTION(BlueprintCallable, Category = "Lyra|Pawn")
	const ULyraPawnData* GetPawnDataForCharacter(const ACharacter* InCharacter) const;

	//~AGameModeBase interface
	virtual void InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage) override;
	virtual UClass* GetDefaultPawnClassForController_Implementation(AController* InController) override;
	virtual APawn* SpawnDefaultPawnAtTransform_Implementation(AController* NewPlayer, const FTransform& SpawnTransform) override;
	virtual bool ShouldSpawnAtStartSpot(AController* Player) override;
	virtual void HandleStartingNewPlayer_Implementation(APlayerController* NewPlayer) override;
	virtual AActor* ChoosePlayerStart_Implementation(AController* Player) override;
	virtual void FinishRestartPlayer(AController* NewPlayer, const FRotator& StartRotation) override;
	virtual bool PlayerCanRestart_Implementation(APlayerController* Player) override;
	virtual void InitGameState() override;
	virtual bool UpdatePlayerStartSpot(AController* Player, const FString& Portal, FString& OutErrorMessage) override;
	virtual void GenericPlayerInitialization(AController* NewPlayer) override;
	virtual void FailedToRestartPlayer(AController* NewPlayer) override;
	virtual void PostLogin(APlayerController* NewPlayer) override;
	virtual void Logout(AController* Exiting) override;
	virtual void RestartPlayerAtTransform(AController* NewPlayer, const FTransform& SpawnTransform) override;
	virtual void RestartPlayer(AController* NewPlayer) override;

	//~End of AGameModeBase interface

	// Restart (respawn) the specified player or bot next frame
	// - If bForceReset is true, the controller will be reset this frame (abandoning the currently possessed pawn, if any)
	UFUNCTION(BlueprintCallable)
	void RequestPlayerRestartNextFrame(AController* Controller, bool bForceReset = false);

	// Agnostic version of PlayerCanRestart that can be used for both player bots and players
	virtual bool ControllerCanRestart(AController* Controller);

	/** 玩家复活关键函数 */
	virtual void RestartPlayerAtPlayerStart(AController* NewPlayer, AActor* StartSpot) override;

	bool GetRespawnPoint(AController* NewPlayer, AActor* StartSpot, FTransform& RespawnTransform);

	/**
	 * 复活寻点管线配置（DataAsset），用于组合：类型判断 / 找点 / 点位验证
	 * 若未配置，将回退到旧逻辑
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Lyra|Respawn")
	TObjectPtr<UNeonRespawnPipelineAsset> RespawnPipelineAsset;

	// Delegate called on player initialization, described above 
	FOnLyraGameModePlayerInitialized OnGameModePlayerInitialized;

	APlayerController* FindPlayerControllerByUniqueNetId(const FUniqueNetId& UniqueId);
	APlayerState* FindPlayerStateByUniqueNetId(const FUniqueNetId& UniqueId);
	ALyraPlayerController* FindPlayerControllerByUID(uint64 UID);
	ALyraPlayerState* FindPlayerStateByUID(uint64 UID);
	virtual void PreLoginAsyncAndErrorMessage(const FString& Options, const FString& Address, const FUniqueNetIdRepl& UniqueId, const FOnPreLoginCompleteDelegate& OnComplete, FString& ErrorMessage);

	virtual void PreLoginAsync(const FString& Options, const FString& Address, const FUniqueNetIdRepl& UniqueId, const FOnPreLoginCompleteDelegate& OnComplete) override;
	virtual APlayerController* Login(UPlayer* NewPlayer, ENetRole InRemoteRole, const FString& Portal, const FString& Options, const FUniqueNetIdRepl& UniqueId, FString& ErrorMessage) override;
	void OnLogin(uint64 UID, ELoginDsResult LoginResult);
	void OnRelogin(ALyraPlayerController* Player, ELoginDsResult LoginResult);

	static FString ParseOptionsPlayerUID(const FString& Options);
protected:	
	virtual void OnExperienceLoaded(const ULyraExperienceDefinition* CurrentExperience);
	bool IsExperienceLoaded() const;

	void OnMatchAssignmentGiven(FPrimaryAssetId ExperienceId, const FString& ExperienceIdSource);

	void HandleMatchAssignmentIfNotExpectingOne();

	bool TryDedicatedServerLogin();
	void HostDedicatedServerMatch(ECommonSessionOnlineMode OnlineMode);

	UFUNCTION()
	void OnUserInitializedForDedicatedServer(const UCommonUserInfo* UserInfo, bool bSuccess, FText Error, ECommonUserPrivilege RequestedPrivilege, ECommonUserOnlineContext OnlineContext);

	void SetHeroId(int32 HeroID,ALyraPlayerState* LyraPS);

#pragma region Respawn
private:
	/**
	 * Try find safe respawn location by setting different parameters
	 * @param OutSpawnTransform 输出位置
	 * @param OriginPoint 死亡位置 or 队友位置
	 * @param Params 复活寻点参数
	 * @param CapsuleHalfHeight
	 * @param CapsuleRadius 
	 * @return True the safe location is found
	 */
	bool FindSafeRespawnLocation(FTransform& OutSpawnTransform, UNeonPlayerRespawnComponent* PlayerRespawnComponent, const FVector& OriginPoint,
				const FNeonRespawnLocationParams& Params, float CapsuleHalfHeight, float CapsuleRadius, AActor* StartSpot);

	/** 出生点位置有效性检测 */
	bool IsPositionValid(const FHitResult& InHitResult, float CapsuleHalfHeight, float CapsuleRadius,
				const FNeonRespawnLocationParams& Params);

	bool CheckIsEnclosedSpace(const FVector& NewRespawnLocation, const FNeonRespawnLocationParams& Params);

	/**
	 * 
	 * @param Start 
	 * @param Direction 
	 * @param TraceLength 
	 * @return true, if we have a hit, false else.
	 */
	bool PerformLinearRayTrace(const FVector& Start, const FVector& Direction, float TraceLength);

	// 找到最低优先级的复活点
	void FindLowestPriorityRespawnLocation(FVector& OutSpawnLocation, AController* Controller, const FVector& DeathOrigin, float CapsuleHalfHeight, float CapsuleRadius);
#pragma endregion

	

#pragma region DataLayer
private:
// 初始化玩法难度信息
	void InitGameDifficultyInfo();
	void InitTaskLineID();
	bool IsAllStreamingCompleted();
	void StartWaitWorldPartition();
	void CheckDependence();
	void OnPostLoadMapWithWorld(UWorld* InWorld);
	void OnMapLoaded(const FString& MapName);

	bool IsMapLoaded = false;
	FTimerHandle DependenceCheckHandle;
	FDelegateHandle PostLoadMapDelegateHandle;
#pragma endregion

#pragma region PlayerNameColor
public:
	void HandlePlayerNameColorDataLoaded(const FPlayerNameColorData* PlayerNameColorData, ALyraPlayerState* PlayerState);
private:
	//设置玩家名字颜色
	void SetPlayerNameColor(APlayerController* NewPlayer);

	void AddPlayerNameColor(AController* Exiting);

	//剩余玩家颜色
	TArray<FLinearColor> RemainingPlayerNameColors;
public:
#pragma endregion

#pragma region Hero
	void ChangeHero(AController* Player);
	void CreateHero(AController* Player, bool ClearData = true, bool ResetHealth = true, const FTransform* UseTransform = nullptr);
	
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = Classes)
	UClass* GetHeroClassForController(AController* InController);
	
	/** GetHeroBP by HeroID and ReplaceableSkillIndex
	 * Param: HeroID 角色ID, 源自DT_HeroConfig
	 * Param: ReplaSkillID: 替换技能ID
	 * Return: HeroBPClass
	*/
	UClass* GetHeroClass(AController* InController, int32 HeroID, int32 ReplaSkillID=0);
	
	UFUNCTION(BlueprintNativeEvent, Category=Game)
	APawn* SpawnHeroAtTransform(AController* NewPlayer, const FTransform& SpawnTransform, bool bAutonomous = false);
	
	UFUNCTION(BlueprintNativeEvent, Category=Game)
	APawn* SpawnHeroFor(AController* NewPlayer, AActor* StartSpot);
	
	/** 选取玩家出生点 */
	UFUNCTION(BlueprintNativeEvent, Category=Game)
	AActor* ChooseHeroStart(AController* Player);
	
	UPROPERTY(EditDefaultsOnly, Category=Gameplay)
	TSoftObjectPtr<const ULyraPawnData> DefaultPawnData;
#pragma endregion

	void GetWarInfo(FString& OutCreaterPlayerUID, int32& OutMaxPlayerCount, FString& OutDifficultyLevel, FString& OutWarName, FString& OutWarMapName);
	void CreatePublicSession();
	void CreatePublicSessionInter(bool bWasSuccessful);
	void OnDestroySessionCompleteDelegates(FName SessionName, bool bWasSuccessful);
	void OnCreateSessionComplete(FName SessionName, bool bWasSuccessful);
	void UpdateCurPlayerNum();


	// 所有玩家断开连接以后，是否立刻关闭DS
	bool bInstantExitWhenAllConnectionLost = false;

	// 是否已有玩家登录过该DS
	bool bHasPlayerLogined = false;
};