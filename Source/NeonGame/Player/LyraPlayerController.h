// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "Camera/LyraCameraAssistInterface.h"
#include "CommonPlayerController.h"
#include "Teams/LyraTeamAgentInterface.h"
#include "GameplayTagContainer.h"
#include "NeonDsLogic/NeonDsDefine.h"
#include "LyraPlayerController.generated.h"

class ALyraCharacter;
class ANeonCharacterBase;
struct FGenericTeamId;

class ALyraHUD;
class ALyraPlayerState;
class APawn;
class APlayerState;
class FPrimitiveComponentId;
class IInputInterface;
class ULyraAbilitySystemComponent;
class ULyraSettingsShared;
class UObject;
class UPlayer;
struct FFrame;
struct FInputActionInstance;
enum class ETriggerEvent : uint8;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnInputGMPanelDelegate);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnInteractDeviceInputDelegate, ETriggerEvent, TriggerType, const FInputActionInstance&, InputActionInstance, FGameplayTag, InputTag);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FNeonNetDelegate, AActor*, PlayerController);



USTRUCT()
struct FReLoginInfo
{
	GENERATED_BODY()

	UPROPERTY(Transient)
	int32 ReLoginCount = 0;

	UPROPERTY(Transient)
	FVector ActorLocation = FVector::ZeroVector;
};

/**
 * ALyraPlayerController
 *
 *	The base player controller class used by this project.
 */
UCLASS(Config = Game, Meta = (ShortTooltip = "The base player controller class used by this project."))
class NEONGAME_API ALyraPlayerController : public ACommonPlayerController, public ILyraCameraAssistInterface, public ILyraTeamAgentInterface
{
	GENERATED_BODY()

public:

	ALyraPlayerController(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

	UFUNCTION(BlueprintCallable, Category = "Lyra|PlayerController")
	ALyraPlayerState* GetLyraPlayerState() const;

	UFUNCTION(BlueprintCallable, Category = "Lyra|PlayerController")
	ULyraAbilitySystemComponent* GetLyraAbilitySystemComponent() const;

	UFUNCTION(BlueprintCallable, Category = "Lyra|PlayerController")
	ALyraHUD* GetLyraHUD() const;

	// Call from game state logic to start recording an automatic client replay if ShouldRecordClientReplay returns true
	UFUNCTION(BlueprintCallable, Category = "Lyra|PlayerController")
	bool TryToRecordClientReplay();

	// Call to see if we should record a replay, subclasses could change this
	virtual bool ShouldRecordClientReplay();

	// Run a cheat command on the server.
	UFUNCTION(Reliable, Server, WithValidation)
	void ServerCheat(const FString& Msg);

	// Run a cheat command on the server for all players.
	UFUNCTION(Reliable, Server, WithValidation)
	void ServerCheatAll(const FString& Msg);

	UFUNCTION(Reliable, Server, WithValidation)
	void ReqGetServerMonsterName(AActor* ChooseMonster);

	UFUNCTION(Reliable, Client, WithValidation)
	void SendMonsterName(const FString& MonsterName);
	
	//~AActor interface
	virtual void PreInitializeComponents() override;
	virtual void BeginPlay() override;
	UFUNCTION()
	virtual void OnMainWindowDeactivated();
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	//~End of AActor interface

	//~AController interface
	virtual void OnPossess(APawn* InPawn) override;
	virtual void OnUnPossess() override;
	virtual void InitPlayerState() override;
	virtual void CleanupPlayerState() override;
	virtual void OnRep_PlayerState() override;
	virtual void OnRep_Pawn() override;
	//~End of AController interface

	//~APlayerController interface
	virtual void ReceivedPlayer() override;
	virtual void PlayerTick(float DeltaTime) override;
	virtual void SetPlayer(UPlayer* InPlayer) override;
	virtual void AddCheats(bool bForce) override;
	virtual void UpdateForceFeedback(IInputInterface* InputInterface, const int32 ControllerId) override;
	virtual void UpdateHiddenComponents(const FVector& ViewLocation, TSet<FPrimitiveComponentId>& OutHiddenComponents) override;
	virtual void PreProcessInput(const float DeltaTime, const bool bGamePaused) override;
	virtual void PostProcessInput(const float DeltaTime, const bool bGamePaused) override;
	//~End of APlayerController interface

	//~ILyraCameraAssistInterface interface
	virtual void OnCameraPenetratingTarget() override;
	//~End of ILyraCameraAssistInterface interface
	
	//~ILyraTeamAgentInterface interface
	virtual void SetGenericTeamId(const FGenericTeamId& NewTeamID) override;
	virtual FGenericTeamId GetGenericTeamId() const override;
	virtual FOnLyraTeamIndexChangedDelegate* GetOnTeamIndexChangedDelegate() override;
	//~End of ILyraTeamAgentInterface interface

	UFUNCTION(BlueprintCallable, Category = "Lyra|Character")
	void SetIsAutoRunning(const bool bEnabled);

	UFUNCTION(BlueprintCallable, Category = "Lyra|Character")
	bool GetIsAutoRunning() const;

	UFUNCTION(BlueprintCallable, Category = "Lyra|Character")
	void SetAutoManageActiveCameraTarget(bool NewValue);

	virtual void DisplayDebug(class UCanvas* Canvas, const class FDebugDisplayInfo& DebugDisplay, float& YL, float& YPos) override;

private:
	UPROPERTY()
	FOnLyraTeamIndexChangedDelegate OnTeamChangedDelegate;

	UPROPERTY()
	TObjectPtr<APlayerState> LastSeenPlayerState;

private:
	UFUNCTION()
	void OnPlayerStateChangedTeam(UObject* TeamAgent, int32 OldTeam, int32 NewTeam);
	
	bool bNeonSetShouldFlushKeysWhenViewportFocusChanged = false; 

protected:
	// Called when the player state is set or cleared
	virtual void OnPlayerStateChanged();

private:
	void BroadcastOnPlayerStateChanged();
protected:

	//~APlayerController interface

	//~End of APlayerController interface

	void OnSettingsChanged(ULyraSettingsShared* Settings);
	
	void OnStartAutoRun();
	void OnEndAutoRun();

	UFUNCTION(BlueprintImplementableEvent, meta=(DisplayName="OnStartAutoRun"))
	void K2_OnStartAutoRun();

	UFUNCTION(BlueprintImplementableEvent, meta=(DisplayName="OnEndAutoRun"))
	void K2_OnEndAutoRun();

	bool bHideViewTargetPawnNextFrame = false;

public:
	UFUNCTION(BlueprintCallable, Exec)
	void CC(int Type);

	UFUNCTION(Server, Reliable)
	void ServerCC(int Type);

	UFUNCTION(Exec)
	void GmQuitMatch();

	UFUNCTION(Exec)
	void GmKickPlayer(int64 UID);

	UFUNCTION(Server, Reliable)
	void ServerGmKickPlayer(int64 UID);
	
	UFUNCTION(Exec)
	void GmRecursionDead();	//用GM测试DS递归死循环

	UFUNCTION(Server, Reliable)
	void ServerGmRecursionDead();	//用GM测试DS递归死循环

	void TestGmRecursionDead();	//用GM测试DS递归死循环

	UFUNCTION(Exec)
	void GmCoreDead();	//用GM测试除0 core错误

	UFUNCTION(Server, Reliable)
	void ServerGmCoreDead(); //用GM测试除0 core错误
	
	virtual bool ShouldFlushKeysWhenViewportFocusChanges() const override { return bNeonSetShouldFlushKeysWhenViewportFocusChanged; } // 覆盖PlayerController的默认行为。
	
	UFUNCTION(BlueprintCallable, BlueprintCosmetic, Category = "Lyra|Character")
	void SetShouldFlushKeysWhenViewportFocusChanged_Neon(bool bEnable); // 自行设置变量

	UPROPERTY(EditAnywhere)
	TSubclassOf<ACharacter> CharacterClass;
	
	UPROPERTY(Transient)
	TObjectPtr<ACharacter> Character1;
	
	UPROPERTY(Transient)
	TObjectPtr<ACharacter> Character2;


#pragma region Hero
	UFUNCTION(Server, Reliable)
	void ServerChooseHero(int32 HeroID, bool bNeedQueryHeroSkin=false);
	void ConfirmHero(bool bIsRePick=false, bool bIsImmediatelyChange=false);
	UFUNCTION(Server, Reliable)
	void ServerConfirmHero(bool bIsRePick=false, bool bIsImmediatelyChange=false);

	/** 修改角色模型
	 * Param: bDeepClean 是否执行深度清理
	*/
	UFUNCTION(Server, Reliable)
	void ServerApplyHero(int32 HeroID, bool bDeepClean=true, bool bIsRePick=true, bool bIsImmediatelyChange=true);

	// 重登陆时, 尝试用这个状态来确定权限
	UPROPERTY(Transient, Replicated, ReplicatedUsing=OnRep_WantAcknowledgePawnOnRelogin)
	TObjectPtr<APawn> WantAcknowledgePawnOnRelogin;

	// 客户端标记已经退出了比赛
	UPROPERTY(Transient)
	bool bRequestQuitMatchOnClient = false;

	// 服务器重新登录开始
	FNeonNetDelegate ServerReLoginBeginDelegate;
	// 服务器重新登录结束
	FNeonNetDelegate ServerReLoginFinishedDelegate;
	// 客户端重新登录结束
	FNeonNetDelegate ClientReLoginFinishedDelegate;
	// 当网络断开时, 服务器的网络委托处理
	UPROPERTY(BlueprintReadOnly)
	FNeonNetDelegate ServerOnNetCleanupDelegate;

	// 不连接gamesvr后台, 本机测试时使用
	UFUNCTION(exec)
	void TestSetUID(int64 UID);

	// 客户端退出当前比赛, 尝试返回大厅
	UFUNCTION(BlueprintCallable)
	virtual void QuitMatch(int32 Reason);
	virtual void OnQuitMatch(int32 Reason);
	UFUNCTION(Server, Reliable)
	virtual void ServerQuitMatch(int32 Reason);
	UFUNCTION(Client, Reliable)
	virtual void ClientQuitMatch(int32 KickReason);

	UFUNCTION(Client, Reliable)
	virtual void OnClientLogin(ELoginDsResult LoginResult);
	UFUNCTION(Client, Reliable)
	void OnMemberClientLogout(int64 SelfUid, int64 LeaveUid, EQuitMatchReason QuitMatchReason);

	virtual void OnReLoginBegin();
	virtual void OnReLoginFinished();

	UFUNCTION()
	virtual void AcknowledgePossessionOnRelogin(APawn* InPawn);
	UFUNCTION(Reliable, Client)
	virtual void ClientAcknowledgePossessionOnRelogin(APawn* InPawn);
	UFUNCTION(Reliable, Server)
	virtual void ServerAcknowledgePossessionOnRelogin(APawn* InPawn);
	UFUNCTION()
	void  OnRep_WantAcknowledgePawnOnRelogin();

	// 客户端重新登录流程结束
	UFUNCTION(Reliable, Client)
	virtual void ClientReLoginFinished();

	virtual void OnNetCleanup(class UNetConnection* Connection) override;

	FReLoginInfo& GetReLoginInfo() { return ReLoginInfo; }
	UPROPERTY(ReplicatedUsing = OnRep_ReLoginInfo)
	FReLoginInfo ReLoginInfo;
	FTimerHandle ReLoginTimerHandle;
	bool bRequiredReLogin = false;
	UFUNCTION()
	void OnRep_ReLoginInfo();
#pragma endregion

#pragma region Delegate
	UPROPERTY(BlueprintReadWrite)
	FOnInputGMPanelDelegate OnInputGMPanelDelegate;

	UPROPERTY(BlueprintReadWrite)
	FOnInteractDeviceInputDelegate OnInteractDeviceInputDelegate;
#pragma endregion

#pragma region DS
public:
	UFUNCTION(Server, Reliable, BlueprintCallable)
	void WarComplete();
#pragma endregion

#pragma region Character3C
public:
	// Run a cheat command on the server.
	UFUNCTION(Reliable, Server)
	void ServerSetSprintMode(int InValue);
#pragma endregion
};


// A player controller used for replay capture and playback
UCLASS()
class NEONGAME_API ALyraReplayPlayerController : public ALyraPlayerController
{
	GENERATED_BODY()

	virtual void Tick(float DeltaSeconds) override;
	virtual void SmoothTargetViewRotation(APawn* TargetPawn, float DeltaSeconds) override;
	virtual bool ShouldRecordClientReplay() override;

	// Callback for when the game state's RecorderPlayerState gets replicated during replay playback
	void RecorderPlayerStateUpdated(APlayerState* NewRecorderPlayerState);

	// Callback for when the followed player state changes pawn
	UFUNCTION()
	void OnPlayerStatePawnSet(APlayerState* ChangedPlayerState, APawn* NewPlayerPawn, APawn* OldPlayerPawn);

	// The player state we are currently following */
	UPROPERTY(Transient)
	TObjectPtr<APlayerState> FollowedPlayerState;
};
