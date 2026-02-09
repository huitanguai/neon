// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "GameFramework/CheatManager.h"
#include "GameplayTagContainer.h"
#include "Character/LyraCharacter.h"
#include "LyraCheatManager.generated.h"

class UInputComponent;
class ULyraHeroComponent;
class ULyraPawnData;
class ULyraAbilitySystemComponent;
class UNeonCheatDebugComponent;

struct FNeonAICharacterConfigTableRow;



#ifndef USING_CHEAT_MANAGER
#define USING_CHEAT_MANAGER (1 && !UE_BUILD_SHIPPING)
#endif // #ifndef USING_CHEAT_MANAGER

DECLARE_LOG_CATEGORY_EXTERN(LogLyraCheat, Log, All);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FIsEnableDelegate, bool&, bIsEnable);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnGameServerCheatDeleagte, FString, InCmd, FString, InArgs);

/**
 * ULyraCheatManager
 *
 *	Base cheat manager class used by this project.
 */
UCLASS(config = Game, Within = PlayerController, MinimalAPI)
class ULyraCheatManager : public UCheatManager
{
	GENERATED_BODY()

public:

	ULyraCheatManager();

	virtual void InitCheatManager() override;
	virtual void BeginDestroy() override;

	// Helper function to write text to the console and to the log.
	UFUNCTION(BlueprintCallable)
	void CheatOutputText(const FString& TextToOutput);

	// Helper function to display text on screen using AddOnScreenDebugMessage.
	UFUNCTION(BlueprintCallable)
	void CheatDisplayOnScreen(const FString& TextToDisplay, float DisplayTime = 10.0f, FLinearColor TextColor = FLinearColor::White);

	// 清除所有屏幕调试消息
	UFUNCTION(BlueprintCallable)
	void ClearAllOnScreenDebugMessages();

	// Runs a cheat on the server for the owning player. BlueprintCallable version for AS.
	UFUNCTION(BlueprintCallable)
	void ServerCheatCommand(const FString& Cmd);

	// Runs a cheat on the server for the owning player.
	UFUNCTION(Exec, BlueprintCallable)
	void Cheat(const FString& Msg);

	// Runs a cheat on the server for the all players.
	UFUNCTION(Exec, BlueprintCallable)
	void CheatAll(const FString& Msg);

	// Starts the next match
	UFUNCTION(Exec, BlueprintAuthorityOnly)
	void PlayNextGame();

	UFUNCTION(Exec)
	virtual void ToggleFixedCamera();

	UFUNCTION(Exec)
	virtual void CycleDebugCameras();

	UFUNCTION(Exec)
	virtual void CycleAbilitySystemDebug();

	// Forces input activated abilities to be canceled.  Useful for tracking down ability interruption bugs. 
	UFUNCTION(Exec, BlueprintAuthorityOnly)
	virtual void CancelActivatedAbilities();

	// Adds the dynamic tag to the owning player's ability system component.
	UFUNCTION(Exec, BlueprintAuthorityOnly)
	virtual void AddTagToSelf(FString TagName);

	// Removes the dynamic tag from the owning player's ability system component.
	UFUNCTION(Exec, BlueprintAuthorityOnly)
	virtual void RemoveTagFromSelf(FString TagName);

	// Applies the specified damage amount to the owning player.
	UFUNCTION(Exec, BlueprintAuthorityOnly)
	virtual void DamageSelf(float DamageAmount);

	// Applies the specified damage amount to the actor that the player is looking at.
	virtual void DamageTarget(float DamageAmount) override;

	// Applies the specified amount of healing to the owning player.
	UFUNCTION(Exec, BlueprintAuthorityOnly)
	virtual void HealSelf(float HealAmount);

	// Applies the specified amount of healing to the actor that the player is looking at.
	UFUNCTION(Exec, BlueprintAuthorityOnly)
	virtual void HealTarget(float HealAmount);

	// Applies enough damage to kill the owning player.
	UFUNCTION(Exec, BlueprintAuthorityOnly)
	virtual void DamageSelfDestruct();

	// Prevents the owning player from taking any damage.
	virtual void God() override;

	// Prevents the owning player from dropping below 1 health.
	UFUNCTION(Exec, BlueprintAuthorityOnly)
	virtual void UnlimitedHealth(int32 Enabled = -1);

	//快速传送位置XYZ, bUseNavigation是否用导航，bNoCheck是否不检查碰撞
	UFUNCTION(Exec, BlueprintCallable)
	void SetHeroLocation(const FString& Msg);

	/**
	 * Enables server->client debug draw for this player only.
	 * Enabled=1 enable, 0 disable, -1 toggle.
	 */
	UFUNCTION(Exec, BlueprintCallable)
	void DebugDrawFromServer(int32 Enabled = -1);

	/** Server-side query used by gameplay systems to decide whether to send debug draw. */
	bool IsServerToClientDebugDrawEnabled() const { return bServerToClientDebugDrawEnabled; }

	/** Server-side DS->Client debug draw API (single client). */
	void DrawDebugSphereOnOwningClient(const FVector& Center, float Radius, int32 Segments, const FLinearColor& Color, float Duration, float Thickness);

	// 设置指定分类日志输出级别
	UFUNCTION(Exec)
	void SetLogCategoryAndLevel(const FString& cmd);

private:
	UNeonCheatDebugComponent* GetOrCreateCheatDebugComponent_Server();
	void DestroyCheatDebugComponent_Server();

	UPROPERTY(Transient)
	TObjectPtr<UNeonCheatDebugComponent> CheatDebugDrawComponent;

	UPROPERTY(Transient)
	bool bServerToClientDebugDrawEnabled = false;

	UFUNCTION(Exec)
	void InternalSetHeroLocation(double X, double Y, double Z = 0, bool bUseNavigation = true, bool bNoCheck = false);

#pragma region Skill
public:
	// 切换角色ID, 角色ID为4位数字ID, 例如1001, 1002
	UFUNCTION(Exec)
	void ChangeHeroID(FString HeroID);

	// 切换战略大招(指定技能ID): UltimateSkillID
	UFUNCTION(Exec)
	void ChangeUltiSkill(FString UltimateSkillID);

	//加载WorlPartition 并传送
	UFUNCTION(Exec, BlueprintCallable)
	void StreamingAndSetHeroLocation(const FString& Msg);

	UFUNCTION(Exec)
	void InternalStreamingAndSetHeroLocation(double X, double Y, double Z, bool bUseNavigation, bool bNoCheck);

	UFUNCTION()
	void OnStreamCompleteForSetLocation(const FVector& Location);

	// 切换角色替换技能, 参数为数组索引(从1开始), 仅支持在替换技能数组中选择.
	UFUNCTION(Exec)
	void SwitchReplaceSkill(FString NewIndex);

	// 禁用被动技能
	UFUNCTION(Exec)
	void TogglePassiveSkill(bool bEnable);
#pragma endregion Skill

public:
	//作弊生成很多很多怪物，生成规则根据参数：标签Tag，数量Count，玩家距离密度
	UFUNCTION(Exec)
	void CheatTestSpawnAI(const FGameplayTag& AssetTag, int32 Count = 1, float RandomDistance = 0);
	// 切换全局无限子弹
	UFUNCTION(Exec)
	void ToggleGlobalUnlimitedAmmo(bool bEnable);

	// 切换单人无限子弹
	UFUNCTION(Exec)
	void TogglePersonalUnlimitedAmmo(bool bEnable);
	
	UFUNCTION(Exec)
	void TestChangeToEmptyHand(bool bForceChangeOldToBack);

	// 切换单人无限备弹
	UFUNCTION(Exec)
	void TogglePersonalUnlimitedSpareAmmo(bool bEnable);

	// 切换全局无限备弹
	UFUNCTION(Exec)
	void ToggleGlobalUnlimitedSpareAmmo(bool bEnable);

	//添加一点子弹
	UFUNCTION(Exec)
	void AddAmmoBox(int32 index,int32 Count);

	UFUNCTION(Exec)
	void SetPersonalShootWeaponDamageRate(float NewRate);

	// 准心预测跳动切换逻辑
	UFUNCTION(Exec)
	void ToggleCrossHairPredictLogic(bool bEnable);

	// 准心预测跳动切换腰射特殊逻辑
	UFUNCTION(Exec)
	void ToggleCrossHairNoAimSpecialLogic(bool bEnable);

	// 准心预测跳动切换腰射特殊逻辑
	UFUNCTION(Exec)
	void TestChangeCurrentMagazineItemID(int32 ItemID);
	
	UFUNCTION(Exec)
	void ResetAllSkillCoolDowns();

	/** 无限CD以及充能次数 */
	UFUNCTION(Exec)
	void EnableInfiniteCooldownAndCharges(bool bEnable);
	
	UFUNCTION(Exec)
	void ChangeHeroSpeed(float Speed = 1000.f);

	UFUNCTION(Exec)
	void ClearAllMonster();

	UFUNCTION(Exec)
	void ChangePOIState(const FString& POINameOrId, const FName& Function = TEXT("SetPause"), const FString& Args = TEXT("true")/*, const FString& SubName = TEXT(""), bool bSubTrueFalse = true*/);

	UFUNCTION(Exec)
	void AddUltimateCharges();

	// 切换技能无限道具消耗
	UFUNCTION(Exec)
	void ToggleUnlimitSkillItemCost(bool bEnable);

	UFUNCTION(Exec)
	void ToggleTopDownMode(bool bEnable) const;

	// 切换无限精力
	UFUNCTION(Exec)
	void ToggleUnlimitEnergy(bool bEnable);

	// 切换武器
	UFUNCTION(Exec)
	void ChangeWeaponByID(int32 WeaponID);

	// 自动跳过cg
	UFUNCTION(Exec)
	void AutoSkipStartVideo(bool bEnable);

	UFUNCTION(Exec)
	void AutoSkipStartVideoLog(bool bEnable);
	
	UFUNCTION(Exec)
	void ToggleToolLog(bool bEnable);
	
	// 给自身施加伤害，并带冲量，主要是测试布娃娃
	UFUNCTION(Exec)
	void ApplyDamageToSelf(int32 DamageValue,int32 HitVal);

	//打开武器调试面板
	UFUNCTION(Exec)
	void OpenWeaponDebugPanel();

	//虚拟增加击杀数 主要测试连杀
	UFUNCTION(Exec)
	void SimulateAddKillCount(int32 KillCount);
	
	// 设置是否允许AI生成
	UFUNCTION(Exec)
	void EnableNeonAISpawn(bool bEnable);

	//停止入侵事件
	UFUNCTION(Exec)
	void StopAllInvasion();

	// 设置AI生成最大数量
	UFUNCTION(Exec)
	void SetNeonAISpawnMaxNum(FString MaxNum);

	UFUNCTION(Exec)
	void SetSprintMode(int Value);
	
	// 设置是否允许AI仇恨目标选择
	UFUNCTION(Exec)
	void SetEnableAIHatredTargetSelection(bool bEnable);

	// 设置是否允许AI开启行为逻辑
	UFUNCTION(Exec)
	void SetEnableAILogic(bool bEnable);

	// 开启GM
	UFUNCTION(Exec)
	void OpenGMPanel(bool bEnable);

	// 本地拉起DS
	UFUNCTION(Exec)
	void LocalDS(bool bEnable);

	// 是否使用PIE拉DS
	UFUNCTION(Exec)
	void SetPIERunDS(bool bEnable);

	// 是否使用PIE拉DS
	UFUNCTION(Exec)
	void QuitMatch(bool bEnable);

	// 往GameServer发的作弊命令
	UFUNCTION(Exec)
	void GameServerCheat(FString InCmd, FString InArgs);
	void ReportBasicCharacterInfo(ALyraCharacter* PlayerCharacter);

	// 上报角色信息到日志
	UFUNCTION(Exec)
	void ReportCharacterInfo();

	// 计时器上报角色信息到日志
	UFUNCTION(Exec)
	void ReportCharacterInfoByTimer(float Interval = 0.1f);
	FTimerHandle ReportCharacterInfoTimerHandle;

	// 重置角色状态
	UFUNCTION(Exec)
	void PawnReset();

	//提高怪物日志优先级
	UFUNCTION(Exec)
	void ImproveMonsterLogPriority(bool bEnable);
	
	//强制修改玩家离线
	UFUNCTION(Exec)
	void SetPlayerOffline(bool bOffline);

#pragma region NPC/Monster Helper Functions

	/**
	 * 根据NPC ID获取怪物的蓝图路径
	 * @param NPCID NPC的ID（来自FTableCfg_NPC）
	 * @param OutBlueprintPath 输出的蓝图路径（格式：/Game/Path/To/Blueprint.Blueprint_C）
	 * @return 是否成功找到
	 */
	UFUNCTION(BlueprintCallable, Category = "NPC|Monster")
	bool GetMonsterBlueprintPathByNPCID(int32 NPCID, FString& OutBlueprintPath);

	/**
	 * 根据GameplayTag获取怪物的蓝图路径
	 * @param TagString 怪物的GameplayTag字符串（例如："GameplayTag.Monster.Zombie"）
	 * @param OutBlueprintPath 输出的蓝图路径（格式：/Game/Path/To/Blueprint.Blueprint_C）
	 * @return 是否成功找到
	 */
	UFUNCTION(BlueprintCallable, Category = "NPC|Monster")
	bool GetMonsterBlueprintPathByTag(const FString& TagString, FString& OutBlueprintPath);
	
	UFUNCTION(Exec, BlueprintCallable, Category = "Cheat Manager")
	void TeleportToNavigableLocation(double X, double Y, double Z, float Extent = 300.f, bool RandomLocation = false);
	void StreamingAndTeleportCharacter(FVector Loc);

	UFUNCTION()
	void TeleportToLocation(const FVector& Loc);
	
	UFUNCTION(exec, BlueprintCallable, Category = "Cheat Manager")
	void DrawRespawnLocationDebugSphere(float SphereRadius);

#pragma endregion
	
protected:
	/**
	 * 从CharacterConfig获取蓝图路径的辅助方法
	 * @param CharacterConfigRow 角色配置表行
	 * @param Identifier 标识符字符串（用于日志，如"NPCID 1001"或"Tag GameplayTag"）
	 * @param OutBlueprintPath 输出的蓝图路径
	 * @return 是否成功获取
	 */
	bool GetBlueprintPathFromCharacterConfig(const FNeonAICharacterConfigTableRow* CharacterConfigRow, const FString& Identifier, FString& OutBlueprintPath);

	/**
	 * 生成Actor（可指定碰撞处理方式）
	 * @param ActorClass 要生成的Actor类
	 * @param SpawnLocation 生成位置
	 * @param SpawnRotation 生成旋转
	 * @param CollisionHandlingMethod 碰撞处理方式（默认：AlwaysSpawn）
	 * @return 生成的Actor，如果失败返回nullptr
	 */
	UFUNCTION(BlueprintCallable, Category = "NPC|Monster")
	AActor* SpawnActorWithCollisionHandling(UClass* ActorClass, const FVector& SpawnLocation, const FRotator& SpawnRotation, ESpawnActorCollisionHandlingMethod CollisionHandlingMethod = ESpawnActorCollisionHandlingMethod::AlwaysSpawn);

#if WITH_EDITOR
	/**
	 * 根据蓝图路径获取怪物ID和Tag（编辑器专用，直接输出到屏幕）
	 * @param BlueprintPath 蓝图路径（例如："/Game/Gameplay/Monster/GameMonsterAssets/MB/MB001/BP_MB001.BP_MB001_C"）
	 */
	UFUNCTION(Exec, BlueprintCallable, Category = "NPC|Monster", meta = (ToolTip = "根据蓝图路径查找怪物ID和Tag，结果直接显示在屏幕上。示例：GetMonsterIDAndTagByBlueprintPath \"/Game/Gameplay/Monster/GameMonsterAssets/MB/MB001/BP_MB001.BP_MB001\""))
	void GetMonsterIDAndTagByBlueprintPath(const FString& BlueprintPath);
#endif

	virtual void EnableDebugCamera() override;
	virtual void DisableDebugCamera() override;
	bool InDebugCamera() const;

	virtual void EnableFixedCamera();
	virtual void DisableFixedCamera();
	bool InFixedCamera() const;

	void ApplySetByCallerDamage(ULyraAbilitySystemComponent* LyraASC, float DamageAmount);
	void ApplySetByCallerHeal(ULyraAbilitySystemComponent* LyraASC, float HealAmount);

	ULyraAbilitySystemComponent* GetPlayerAbilitySystemComponent() const;
	
	void InitializePlayerInputForMode(ULyraHeroComponent* HeroComponent, UInputComponent* PlayerInputComponent, bool bTopDownMode, const ULyraPawnData* PawnData, const ULyraPawnData* PrevPawnData) const;

public:
	UPROPERTY(BlueprintAssignable)
	FIsEnableDelegate OnAutoSkipStartVideoDelegate;

	UPROPERTY(BlueprintAssignable)
	FIsEnableDelegate OnOpenGMPanelDelegate;
	
	UPROPERTY(BlueprintAssignable)
	FIsEnableDelegate OnLocalDSDelegate;
	
	UPROPERTY(BlueprintAssignable)
	FIsEnableDelegate OnSetPIERunDSDeleagte;

	UPROPERTY(BlueprintAssignable)
	FIsEnableDelegate OnQuitMatchDeleagte;

	UPROPERTY(BlueprintAssignable)
	FOnGameServerCheatDeleagte OnGameServerCheatDeleagte;
};