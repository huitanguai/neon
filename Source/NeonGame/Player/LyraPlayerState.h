// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "AbilitySystemInterface.h"
#include "ModularPlayerState.h"
#include "System/GameplayTagStack.h"
#include "Teams/LyraTeamAgentInterface.h"
#include "Character/NeonCharacterDefines.h"
#include "GameFramework/GameplayMessageSubsystem.h"
#include "Interaction/LyraInteractionDurationMessage.h"
#include "Messages/LyraVerbMessage.h"
#include "Weapons/NeonWeaponDefine.h"
#include "LyraPlayerState.generated.h"

//struct FLyraVerbMessage;

class AController;
class ALyraPlayerController;
class APlayerState;
class FName;
class UAbilitySystemComponent;
class ULyraAbilitySystemComponent;
class ULyraExperienceDefinition;
class ULyraPawnData;
class UObject;
struct FFrame;
struct FGameplayTag;
struct FProjectileHitInfoData;


/** Defines the types of client connected */
UENUM()
enum class ELyraPlayerConnectionType : uint8
{
	// An active player
	Player = 0,

	// Spectator connected to a running game
	LiveSpectator,

	// Spectating a demo recording offline
	ReplaySpectator,

	// A deactivated player (disconnected)
	InactivePlayer
};


/** 针对单个玩家的统计数据 */
USTRUCT(BlueprintType)
struct FWholeGameCountData
{
	GENERATED_USTRUCT_BODY()
	FWholeGameCountData(){}

	// 玩家名字
	UPROPERTY(BlueprintReadOnly, Category = "FWholeGameCountData")
	FString PlayerName{ "" };

	UPROPERTY(BlueprintReadOnly, Category = "FWholeGameCountData")
	int64 PlayerUID{ 0 };

	UPROPERTY(BlueprintReadOnly, Category = "FWholeGameCountData")
	FLinearColor PlayerNameColor{ 0.0f , 0.0f , 0.0f , 0.0f };

	// 整局总伤害
	UPROPERTY(BlueprintReadOnly, Category = "FWholeGameCountData")
	float WholeGameDamage{ 0.f };

	// 整局总回复量
	UPROPERTY(BlueprintReadOnly, Category = "FWholeGameCountData")
	float WholeGameHealing{ 0.f };

	// 整局总消灭敌人数
	UPROPERTY(BlueprintReadOnly, Category = "FWholeGameCountData")
	int32 WholeGameKills{ 0 };

	// 死亡数量
	UPROPERTY(BlueprintReadOnly, Category = "FWholeGameCountData")
	int32 DeathCount{ 0 };

	// 本局收获
	UPROPERTY(BlueprintReadOnly, Category =  "FWholeGameCountData")
	int32 WholeGameGetValue { 0 };

	// 是否最高击杀
	UPROPERTY(NotReplicated, BlueprintReadWrite, Category = "FWholeGameCountData")
	bool bHighestWholeGameKills{ false };

	// 是否最低死亡
	UPROPERTY(NotReplicated, BlueprintReadWrite, Category = "FWholeGameCountData")
	bool bLowestDeathCount{ false };

	// 是否最高伤害
	UPROPERTY(NotReplicated, BlueprintReadWrite, Category = "FWholeGameCountData")
	bool bHighestWholeGameDamage{ false };

	// 是否最高治疗
	UPROPERTY(NotReplicated, BlueprintReadWrite, Category = "FWholeGameCountData")
	bool bHighestWholeGameHealing{ false };

	// 是否MVP
	UPROPERTY(NotReplicated, BlueprintReadWrite, Category = "FWholeGameCountData")
	bool IsMVP{ false };
	
	//是否离线
	UPROPERTY(BlueprintReadOnly, Category = "FWholeGameCountData")
	bool bOffline{ false };
	
	//是否撤离成功
	UPROPERTY(BlueprintReadOnly, Category = "FWholeGameCountData")
	bool bEvacuationSucceed { false };
};

/** 英雄技能的冷却以及消耗数据 */
USTRUCT(BlueprintType)
struct FNeonHeroSkillCooldownAndChargeData
{
	GENERATED_USTRUCT_BODY()

	/** 该GE所属技能Tag */
	UPROPERTY()
	FGameplayTag AbilityTag;
	
	/** 是否是冷却数据 */
	UPROPERTY()
	bool bIsCooldownData = false;

	/** 是否是充能数据 */
	UPROPERTY()
	bool bIsChargeData = false;

	/** 冷却的总时长 */
	UPROPERTY()
	float CooldownDuration;

	/** 当前充能次数 */
	UPROPERTY()
	int32 ChargeStackCount;

	/** GE应用的服务器时间戳 */
	UPROPERTY()
	float StartServerWorldTimeStamp;
	
	/** 优先级 用于排序 先处理ChargeData再处理ChargeRegenData */
	UPROPERTY()
	int32 Priority = 0;

	bool operator==(const FNeonHeroSkillCooldownAndChargeData& Other) const
	{
		return AbilityTag == Other.AbilityTag && bIsCooldownData == Other.bIsCooldownData && bIsChargeData == Other.bIsChargeData;
	}
};

/**
 * ALyraPlayerState
 *
 *	Base player state class used by this project.
 */
UCLASS(Config = Game)
class NEONGAME_API ALyraPlayerState : public AModularPlayerState, public IAbilitySystemInterface, public ILyraTeamAgentInterface
{
	GENERATED_BODY()

public:
	ALyraPlayerState(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

	UFUNCTION(BlueprintCallable, Category = "Lyra|PlayerState")
	ALyraPlayerController* GetLyraPlayerController() const;

	UFUNCTION(BlueprintCallable, Category = "Lyra|PlayerState")
	ULyraAbilitySystemComponent* GetLyraAbilitySystemComponent() const { return AbilitySystemComponent; }
	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override;

	template <class T>
	const T* GetPawnData() const { return Cast<T>(PawnData); }

	void SetPawnData(const ULyraPawnData* InPawnData);

	virtual void Tick(float DeltaTime) override;
	//~AActor interface
	virtual void PreInitializeComponents() override;
	virtual void PostInitializeComponents() override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	//~End of AActor interface

	//~APlayerState interface
	virtual void Reset() override;
	virtual void ClientInitialize(AController* C) override;
	virtual void CopyProperties(APlayerState* PlayerState) override;
	virtual void OnDeactivated() override;
	virtual void OnReactivated() override;
	//~End of APlayerState interface

	//~ILyraTeamAgentInterface interface
	virtual void SetGenericTeamId(const FGenericTeamId& NewTeamID) override;
	virtual FGenericTeamId GetGenericTeamId() const override;
	virtual FOnLyraTeamIndexChangedDelegate* GetOnTeamIndexChangedDelegate() override;
	//~End of ILyraTeamAgentInterface interface

	static const FName NAME_LyraAbilityReady;

	void SetPlayerConnectionType(ELyraPlayerConnectionType NewType);
	ELyraPlayerConnectionType GetPlayerConnectionType() const { return MyPlayerConnectionType; }

	/** Returns the Squad ID of the squad the player belongs to. */
	UFUNCTION(BlueprintCallable)
	int32 GetSquadId() const
	{
		return MySquadID;
	}

	/** Returns the Team ID of the team the player belongs to. */
	UFUNCTION(BlueprintCallable)
	int32 GetTeamId() const
	{
		return GenericTeamIdToInteger(MyTeamID);
	}

	void SetSquadID(int32 NewSquadID);

	// Adds a specified number of stacks to the tag (does nothing if StackCount is below 1)
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category=Teams)
	void AddStatTagStack(FGameplayTag Tag, int32 StackCount);

	// Removes a specified number of stacks from the tag (does nothing if StackCount is below 1)
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category=Teams)
	void RemoveStatTagStack(FGameplayTag Tag, int32 StackCount);

	// Returns the stack count of the specified tag (or 0 if the tag is not present)
	UFUNCTION(BlueprintCallable, Category=Teams)
	int32 GetStatTagStackCount(FGameplayTag Tag) const;

	// Returns true if there is at least one stack of the specified tag
	UFUNCTION(BlueprintCallable, Category=Teams)
	bool HasStatTag(FGameplayTag Tag) const;

	// Send a message to just this player
	// (use only for client notifications like accolades, quest toasts, etc... that can handle being occasionally lost)
	UFUNCTION(Client, Unreliable, BlueprintCallable, Category = "Lyra|PlayerState")
	void ClientBroadcastMessage(const FLyraVerbMessage Message);

	// Gets the replicated view rotation of this player, used for spectating
	FRotator GetReplicatedViewRotation() const;

	// Sets the replicated view rotation, only valid on the server
	void SetReplicatedViewRotation(const FRotator& NewRotation);

	UFUNCTION(BlueprintCallable)
	int64 GetPlayerUID()
	{
		return PlayerUID;
	}
	static int64 PlayerUIDCounter;

	UFUNCTION(BlueprintCallable)
	FVector GetLastDiedLocation()
	{
		return LastDiedLocation;
	}
	UFUNCTION(BlueprintCallable)
	void SetLastDiedLocation(FVector Location)
	{
		LastDiedLocation = Location;
	}

	/** 初始出生判定 */
	UFUNCTION(BlueprintCallable, BlueprintPure)
	bool IsFirstSpawn();

	/** 判断玩家的死亡状态 */
	UFUNCTION(BlueprintCallable, BlueprintPure)
	bool IsDeathOrDying();

	/** 判断该PlayerState是否为自主代理端 */
	UFUNCTION(BlueprintCallable, BlueprintPure)
	bool IsLocallyControlled() const;
	
	UFUNCTION(Client, Unreliable, BlueprintCallable, Category = "Lyra|PlayerState")
	void ClientPlaySoundAudio(AActor* TriggerActor, int32 EventId);

private:
	void OnExperienceLoaded(const ULyraExperienceDefinition* CurrentExperience);

protected:
	UFUNCTION()
	void OnRep_PawnData();

protected:
	UPROPERTY(ReplicatedUsing = OnRep_PawnData)
	TObjectPtr<const ULyraPawnData> PawnData;

public:
	UFUNCTION(Server, Reliable)
	void SetHoldSprint(bool bNewHoldSprint);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Replicated)
	bool bHoldSprint = true;

	void SetPlayerUID(int64 UID);

	UFUNCTION(Server, Reliable)
	void ServerProcessProjectileHit(const FProjectileHitInfoData& HitInfo);

	bool ValidateHitInfo(const FProjectileHitInfoData& HitInfo) const;

	void SendHitInfoToServer(const FProjectileHitInfoData& HitInfo);

	void ProcessHitInfo(const FProjectileHitInfoData& HitInfo);

	UFUNCTION(Server, Reliable)
	void ServerProcessExplosionInfo(const FProjectileExplosionInfoData& ExplosionInfo);

	void SendExplosionInfoToServer(const FProjectileExplosionInfoData& ExplosionInfo);

	void ProcessExplosionInfo(const FProjectileExplosionInfoData& ExplosionInfo);

	private:

	// The ability system component sub-object used by player characters.
	UPROPERTY(VisibleAnywhere, Category = "Lyra|PlayerState")
	TObjectPtr<ULyraAbilitySystemComponent> AbilitySystemComponent;

	UPROPERTY(Replicated)
	ELyraPlayerConnectionType MyPlayerConnectionType;

	UPROPERTY()
	FOnLyraTeamIndexChangedDelegate OnTeamChangedDelegate;

	UPROPERTY(ReplicatedUsing=OnRep_MyTeamID)
	FGenericTeamId MyTeamID;

	UPROPERTY(ReplicatedUsing=OnRep_MySquadID)
	int32 MySquadID;

	UPROPERTY(Replicated)
	FGameplayTagStackContainer StatTags;

	UPROPERTY(Replicated)
	FRotator ReplicatedViewRotation;

	UPROPERTY(Replicated)
	int64 PlayerUID;

	UPROPERTY()
	FVector LastDiedLocation = FVector::ZeroVector;

#pragma region 经分统计
public:

	virtual void SetPlayerName(const FString& S) override;

	virtual void OnRep_PlayerName() override;

	// 构建角色的伤害统计
	void InitCountWholeGame();

	void ResetCountWholeGame(int64 OldPlayUID, int64 NewPlayerUID);

	//监听击杀事件
	UFUNCTION()
	void OnDamageKilled(AActor* Target, const FNeonDamageContext& DamageContext, const FNeonDamageResult& DamageResult);

	// 监听伤害事件
	UFUNCTION()
	void OnDamageAppliedEvent(AActor* Target, const FNeonDamageContext& DamageContext, const FNeonDamageResult& DamageResult);

	// 统计总恢复
	void CountWholeGameHealing(float value);

	// 统计总击杀
	void CountWholeGameKills(int32 value);

	// 统计死亡
	void CountDeath(int32 value);

	// 结算统计收获
	UFUNCTION(BlueprintCallable, Category = "Lyra|PlayerState")
	void CountWholeGameGetValue(int32 Value);
private:

public:
#pragma endregion 经分统计

#pragma region 名字颜色
	// 用于存储玩家名字颜色
	UPROPERTY(Replicated, ReplicatedUsing = OnRep_PlayerNameColor)
	FLinearColor PlayerNameColor{ 0.0f , 0.0f , 0.0f , 0.0f };

	UFUNCTION()
	void OnRep_PlayerNameColor();

	void SetPlayerNameColor(const FLinearColor & Color);

	UFUNCTION(BlueprintCallable)
	FLinearColor GetPlayerNameColor()
	{
		return PlayerNameColor;
	}

#pragma endregion

#pragma region 死亡判断
public:
	UFUNCTION(BlueprintCallable)
	bool IsDeath() { return bDeath; }

	inline void SetbDeath(bool value) { bDeath = value; }

	UFUNCTION()
	void OnPlayerRespawnComplete(FGameplayTag Channel, const FLyraVerbMessage& Message);

	UFUNCTION()
	void OnPlayerOndeathstarted(FGameplayTag Channel, const FLyraVerbMessage& Message);
private:
	bool bDeath{ false };

	FGameplayMessageListenerHandle RespawnCompleteEventHandle;
	FGameplayMessageListenerHandle PlayerOndeathstartedHandle;
public:
#pragma endregion

#pragma region Hero
public:
	UFUNCTION(BlueprintCallable, Category = Skill)
	void SetHeroID(FName InHeroID);

	UFUNCTION(BlueprintCallable, Category = Skill)
	FName GetHeroID();

	UFUNCTION(BlueprintCallable)
	void SetSex(bool bismale);

	UFUNCTION(BlueprintCallable)
	bool GetSexIsMale();

protected:
	/** 角色性别 */
	UPROPERTY(Replicated)
	bool bIsMale = false;
	
	/** 角色ID */
	UPROPERTY(Replicated)
	FName HeroID;

	// 选择角色ID, 一般用于选择角色的界面
	UPROPERTY(ReplicatedUsing = OnRep_ChooseHeroID)
	int32 ChooseHeroID = -1;

	// 提交的角色ID
	UPROPERTY(ReplicatedUsing = OnRep_ConfirmHeroID)
	int32 ConfirmHeroID = -1;

	UPROPERTY(ReplicatedUsing = OnRep_RealHeroID)
	int32 RealHeroID = -1;

	// 已经被服务器标记为退出游戏
	UPROPERTY(Transient, Replicated)
	bool bQuitMatchOnServer = false;

	// 玩家掉线
	UPROPERTY(Transient, Replicated)
	bool bOffline = false;

	// 重新登录次数
	UPROPERTY(Transient)
	int32 ReLoginCount = 0;

	// 第一次登录时间
	UPROPERTY(Transient)
	double FirstLoginTime = 0.f;

	// 假设游戏已经结束处于DS回收阶段, 或者玩家是真正明确退出, 或者作弊, 或者被后台gamesvr等强制踢掉
	UPROPERTY(Transient)
	bool bFullyQuitedMatch = false;
	
	// todo:临时数据, 当角色死亡不销毁后删除
	UPROPERTY(BlueprintReadWrite)
	bool bHasTriggeredCheatDeath = false;
public:
	UFUNCTION(BlueprintCallable)
	void SetQuitMatchOnServer(bool b);

	UFUNCTION(BlueprintCallable)
	bool IsQuitMatchOnServer();

	UFUNCTION(BlueprintCallable)
	void SetOffline(bool b);
	
	UFUNCTION(BlueprintCallable)
	bool IsOffline();
	
	UFUNCTION(BlueprintCallable)
	void SetEvacuation(bool bEvacuation);
	
	UFUNCTION(BlueprintCallable)
	void SetReLoginCount(int Count);

	UFUNCTION(BlueprintCallable)
	int GetReLoginCount();

	UFUNCTION(BlueprintCallable)
	void SetFirstLoginTime(double t);

	UFUNCTION(BlueprintCallable)
	double GetFirstLoginTime();

	UFUNCTION(BlueprintCallable)
	void SetFullyQuitedMatch(bool b);

	UFUNCTION(BlueprintCallable)
	bool IsFullyQuitedMatch();	
	
	int32 GetChooseHeroID()
	{
		return ChooseHeroID;
	}
	int32 GetConfirmHeroID()
	{
		return ConfirmHeroID;
	}
	int32 GetRealHeroID()
	{
		return RealHeroID;
	}

	void SetChooseHeroID(int32 InChooseHeroID, bool bNeedQueryHeroSkin = false);
	void SetConfirmHeroID(int32 InConfirmHeroID, bool bNeedQueryHeroSkin = false);

	void InitHeroInfo();

	UFUNCTION()
	virtual void OnRep_ChooseHeroID();
	UFUNCTION()
	virtual void OnRep_ConfirmHeroID();
	UFUNCTION()
	virtual void OnRep_RealHeroID();
#pragma endregion Hero

#pragma region 玩家技能冷却/充能数据以及持续性技能数据
public:
	/** 存储玩家技能数据 */
	void SaveHeroSkillData(AActor* OwningActor);
	/** 存储技能冷却以及充能数据 */
	UFUNCTION(BlueprintCallable)
	void SaveHeroSkillCooldownAndChargeData(AActor* OwningActor);
	/** 记录当前激活的持续性GA */
	void SnapshotActiveLastingAbilityTags(AActor* OwningActor);
	/** 注册事件监听GA结束 */
	void RegisterEndListenersForSavedAbilities();
	/** 移除数据并且取消事件监听 */
	void RemoveAndUnregisterListenerForSavedAbilities(FGameplayTag AbilityTag);
    
	UFUNCTION()
	void OnLastingAbilityEnded(FGameplayTag AbilityTag, const FLyraInteractionDurationMessage& Message);
    
	TArray<FGameplayTag>& GetSavedActiveLastingAbilityTags()
	{
		return SavedActiveLastingAbilityTags;
	}

	TArray<FNeonHeroSkillCooldownAndChargeData>& GetHeroSkillCooldownAndChargeData()
	{
		return HeroSkillCooldownAndChargeDatas;
	}
private:
	// 技能冷却以及充能数据
	UPROPERTY()
	TArray<FNeonHeroSkillCooldownAndChargeData> HeroSkillCooldownAndChargeDatas;
	
	// 存储激活的持续性技能AbilityTag
	UPROPERTY()
	TArray<FGameplayTag> SavedActiveLastingAbilityTags;
	
	UPROPERTY()
	TMap<FGameplayTag, FGameplayMessageListenerHandle> LastingAbilityEndListenerHandles;
#pragma endregion
	
#pragma region 子弹作弊数据
#if !UE_BUILD_SHIPPING || ENABLE_GM_IN_SHIPPING
public:

	void SetShootWeaponUnlimitedBullet(const bool bValue)
	{
		bShootWeaponUnlimitedBullet = bValue;
	}
	
	void SetShootWeaponUnlimitedSpareBullet(const bool bValue)
	{
		bShootWeaponUnlimitedSpareBullet = bValue;
	}

	bool IsShootWeaponUnlimitedSpareBullet() const
	{
		if(CvarGlobalShootWeaponUnlimitSpareBullet.GetValueOnGameThread() > 0)
		{
			return true;
		}
		return bShootWeaponUnlimitedSpareBullet;
	}

	bool IsShootWeaponUnlimitedBullet() const
	{
		if(CvarGlobalShootWeaponUnlimitBullet.GetValueOnGameThread() > 0)
		{
			return true;
		}
		return bShootWeaponUnlimitedBullet;
	}
private:
	bool bShootWeaponUnlimitedBullet = false;

	bool bShootWeaponUnlimitedSpareBullet = false;
#pragma endregion 

	
#pragma region 枪械伤害倍率
public:

	void SetShootWeaponDamageRate(float newShootWeaponDamageRate)
	{
		ShootWeaponDamageRate = newShootWeaponDamageRate;
	}

	float GetShootWeaponDamageRate() const
	{
		return ShootWeaponDamageRate;
	}

private:
	float ShootWeaponDamageRate = 1.f;
#pragma endregion
#endif

private:
	UFUNCTION()
	void OnRep_MyTeamID(FGenericTeamId OldTeamID);

	UFUNCTION()
	void OnRep_MySquadID();
};
