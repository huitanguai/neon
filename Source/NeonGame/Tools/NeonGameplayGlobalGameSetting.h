// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Engine/DeveloperSettings.h"
#include "NeonGameplayGlobalGameSetting.generated.h"

/**
 * Gameplay全局配置, 请使用者按照分类添加;
 * 如果分类不是很明确, 添加在Misc标签下
 */
UCLASS(MinimalAPI, Config=Game, DefaultConfig, meta=(DisplayName="Neon Gameplay Global Settings"))
class UNeonGameplayGlobalGameSetting : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UNeonGameplayGlobalGameSetting(const FObjectInitializer& ObjectInitializer=FObjectInitializer::Get());

	// 角色输入的Tag, 通常用于输入触发的技能
#pragma region InputTag
public:
	// InputTag
	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "InputTag")
	FGameplayTag InputTag_Dash;

	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "InputTag")
	FGameplayTag InputTag_ObstacleCrossing;

	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "InputTag")
	FGameplayTag InputTag_Jump;

	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "InputTag")
	FGameplayTag InputTag_Sprint;

	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "InputTag")
	FGameplayTag InputTag_Prone;

	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "InputTag")
	FGameplayTag InputTag_Dive;

	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "InputTag")
	FGameplayTag InputTagHeroCommonLookMouse;

	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "InputTag")
	FGameplayTag InputTagHeroCommonLookStick;

	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "InputTag")
	FGameplayTag InputTagHeroActionlocostateGroundedMove;

	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "InputTag")
	FGameplayTag InputTagHeroActionlocostateSpecialRope;

	// InputTag
	UFUNCTION(BlueprintPure)
	static const FGameplayTag& GetInputTagDash();
	UFUNCTION(BlueprintPure)
	static const FGameplayTag& GetInputTagObstacleCrossing();
	UFUNCTION(BlueprintPure)
	static const FGameplayTag& GetInputTagJump();
	UFUNCTION(BlueprintPure)
	static const FGameplayTag& GetInputTagSprint();
	UFUNCTION(BlueprintPure)
	static const FGameplayTag& GetInputTagProne();
	UFUNCTION(BlueprintPure)
	static const FGameplayTag& GetInputTagDive();
	UFUNCTION(BlueprintPure)
	static const FGameplayTag& GetInputTagHeroCommonLookMouse();
	UFUNCTION(BlueprintPure)
	static const FGameplayTag& GetInputTagHeroCommonLookStick();
	UFUNCTION(BlueprintPure)
	static const FGameplayTag& GetInputTagHeroActionlocostateGroundedMove();
	UFUNCTION(BlueprintPure)
	static const FGameplayTag& GetInputTagHeroActionlocostateSpecialRope();
#pragma endregion 

	// 技能的EventTag
#pragma region EventTag
public:	
	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "EventTag")
	FGameplayTag EventTag_Movement_Dash;

	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "EventTag")
	FGameplayTag EventTag_Movement_ObstacleCrossing;

	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "EventTag")
	FGameplayTag EventTag_Respawn_DeathStart;

	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "EventTag")
	FGameplayTag EventTag_Respawn_Duration;

	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "EventTag")
	FGameplayTag EventTag_Respawn_SelectTeammatePoint;

	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "EventTag")
	FGameplayTag EventTag_Respawn_ZeroResume;

	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "EventTag")
	FGameplayTag EventTag_Respawn_Complete;

	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "EventTag")
	FGameplayTag EventTag_Player_OnDeathStarted;

	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "EventTag")
	FGameplayTag EventTag_Player_OnDeathFinished;
	
	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "EventTag")
	FGameplayTag EventTag_Player_Offline;

	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "EventTag")
	FGameplayTag EventTag_Team_AllTeamMemberDeath;

	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "EventTag")
	FGameplayTag EventTag_AttachmentChanged;

	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "EventTag")
	FGameplayTag EventTag_Movement_Prone;

	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "EventTag")
	FGameplayTag EventTag_Movement_Dive;

	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "EventTag")
	FGameplayTag EventTag_Movement_GunHold;

	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "EventTag")
	FGameplayTag Event_Damage_SuppressAggroBroadcast;

	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "EventTag")
	FGameplayTag Event_Damage_SuppressThreat;

	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "EventTag")
	FGameplayTag EventTag_DropPointMessage;

	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "EventTag")
	FGameplayTag EventTag_Movement_Walk;

	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "EventTag")
	FGameplayTag EventTag_Movement_Run;

	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "EventTag")
	FGameplayTag EventTag_Movement_Sprint;

	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "EventTag")
	FGameplayTag EventTag_Movement_Stand;

	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "EventTag")
	FGameplayTag EventTag_Movement_Jump;

	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "EventTag")
	FGameplayTag EventTag_Movement_Crouch;

	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "EventTag")
	FGameplayTag EventTag_Movement_Rolling;
	
	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "EventTag")
	FGameplayTag EventTag_Movement_GunPreFire;

	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "EventTag")
	FGameplayTag EventTag_Movement_GunFire;

	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "EventTag")
	FGameplayTag EventTag_Movement_ADS;

	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "EventTag")
	FGameplayTag EventTag_Movement_Reload;

	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "EventTag")
	FGameplayTag EventTag_Fatigue;
	
	// EventTag
	UFUNCTION(BlueprintPure)
	static const FGameplayTag& GetEventTagMovementWalk();
	UFUNCTION(BlueprintPure)
	static const FGameplayTag& GetEventTagMovementRun();
	UFUNCTION(BlueprintPure)
	static const FGameplayTag& GetEventTagMovementSprint();
	UFUNCTION(BlueprintPure)
	static const FGameplayTag& GetEventTagMovementStand();
	UFUNCTION(BlueprintPure)
	static const FGameplayTag& GetEventTagMovementCrouch();
	UFUNCTION(BlueprintPure)
	static const FGameplayTag& GetEventTagMovementADS();
	UFUNCTION(BlueprintPure)
	static const FGameplayTag& GetEventTagMovementGunFire();
	UFUNCTION(BlueprintPure)
	static const FGameplayTag& GetEventTagMovementGunPreFire();
	UFUNCTION(BlueprintPure)
	static const FGameplayTag& GetEventTagMovementReload();
	UFUNCTION(BlueprintPure)
	static const FGameplayTag& GetEventTagMovementDash();
	UFUNCTION(BlueprintPure)
	static const FGameplayTag& GetEventTagMovementObstacleCrossing();
	UFUNCTION(BlueprintPure)
	static const FGameplayTag& GetEventTagMovementProne();
	UFUNCTION(BlueprintPure)
	static const FGameplayTag& GetEventTagMovementDive();
	UFUNCTION(BlueprintPure)
	static const FGameplayTag& GetEventTagMovementGunHold();
	UFUNCTION(BlueprintPure)
	static const FGameplayTag& GetEventTagChargeAttack();
#pragma endregion

	// 技能的OwnedTag, 可以用于互斥和打断等, 并且在技能上支持网络同步
#pragma region OwnedTag
public:
	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "OwnedTag")
	FGameplayTag OwnedTag_HeroActionlocostateGroundedJump;

	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "OwnedTag")
	FGameplayTag OwnedTag_1003Q2ChargeAttack;
	
	UFUNCTION(BlueprintPure)
	static const FGameplayTag& GetOwnedTagHeroActionlocostateGroundedJump();
#pragma endregion
	
	// 技能的TriggerTag, 通常是事件触发激活技能使用
#pragma region TriggerTag
public:
	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "TriggerTag")
	FGameplayTag TriggerTag_Sprint;

	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "TriggerTag")
	FGameplayTag TriggerTag_Dash;

	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "TriggerTag")
	FGameplayTag TriggerTag_ObstacleCrossing;

	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "TriggerTag")
	FGameplayTag TriggerTag_Dive;

	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "TriggerTag")
	FGameplayTag TriggerTag_Prone;

	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "TriggerTag")
	FGameplayTag TriggerTag_Move;

	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "TriggerTag")
	FGameplayTag TriggerTag_LookMouseOrStick;

	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "TriggerTag")
	FGameplayTag TriggerTag_Jump;

	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "TriggerTag")
	FGameplayTag TriggerTag_LevelTrap;
	
	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "TriggerTag")
	FGameplayTag TriggerTag_Notify_Hero_ThrowBeacon_Cancel;

	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "TriggerTag")
	FGameplayTag TriggerTagHeroActionlocostateSpecialRope;

	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "TriggerTag")
	FGameplayTag TriggerTagHeroRopeStepEvent;

	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "TriggerTag")
	FGameplayTag TriggerTagHeroSkillMultiTargetProjectilesEvent;
	
	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "TriggerTag")
	FGameplayTag TriggerTag_Notify_Hero_CheatDeath;

	// TriggerTag		
	UFUNCTION(BlueprintPure)
	static const FGameplayTag& GetTriggerTagSprint();
	UFUNCTION(BlueprintPure)
	static const FGameplayTag& GetTriggerTagDash();
	UFUNCTION(BlueprintPure)
	static const FGameplayTag& GetTriggerTagObstacleCrossing();
	UFUNCTION(BlueprintPure)
	static const FGameplayTag& GetTriggerTagDive();
	UFUNCTION(BlueprintPure)
	static const FGameplayTag& GetTriggerTagProne();
	UFUNCTION(BlueprintPure)
	static const FGameplayTag& GetTriggerTagMove();
	UFUNCTION(BlueprintPure)
	static const FGameplayTag& GetTriggerTagLookMouseOrStick();
	UFUNCTION(BlueprintPure)
	static const FGameplayTag& GetTriggerTagJump();
	UFUNCTION(BlueprintPure)
	static const FGameplayTag& GetTriggerTagLevelTrap();
	UFUNCTION(BlueprintPure)
	static const FGameplayTag& GetTriggerTagCancelThrowBeacon();
	UFUNCTION(BlueprintPure)
	static const FGameplayTag& GetTriggerTagHeroActionlocostateSpecialRope();
	UFUNCTION(BlueprintPure)
	static const FGameplayTag& GetTriggerTagHeroRopeStepEvent();
	UFUNCTION(BlueprintPure)
	static const FGameplayTag& GetTriggerTagHeroSkillMultiTargetProjectilesEvent();
	UFUNCTION(BlueprintPure)
	static const FGameplayTag& GetTriggerTagCheatDeath();
	
#pragma endregion

	// 状态Tag, 程序运行时动态添加和删除的Tag, 用于标识当时的某个状态, 可以用于GA的互斥和打断
#pragma region StatusTag
public:
	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "StatusTag")
	FGameplayTag StatusTag_Movement_Dive;

	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "StatusTag")
	FGameplayTag StatusTag_Movement_DiveDisableRotationMode;

	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "StatusTag")
	FGameplayTag StatusTag_Movement_DiveGod;

	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "StatusTag")
	FGameplayTag StatusTag_Movement_InAir;

	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "StatusTag")
	FGameplayTag StatusTag_DiveBlockFire;

	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "StatusTag")
	FGameplayTag StatusTag_Active_GhostTrigger;

	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "StatusTag")
	FGameplayTag StatusTag_SceneInteractionBlockSprint;

	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "StatusTag")
	FGameplayTag StatusTag_InLevelTrap;

	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "StatusTag")
	FGameplayTag StatusTag_Prone2Stand_BlockFire;
	
	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "StatusTag")
	FGameplayTag Status_CheatDeath;

	// StatusTag
	UFUNCTION(BlueprintPure)
	static const FGameplayTag& GetStatusTagMovementInAir();
	UFUNCTION(BlueprintPure)
	static const FGameplayTag& GetStatusTagMovementDive();
	UFUNCTION(BlueprintPure)
	static const FGameplayTag& GetStatusTagMovementDiveDisableRotationMode();
	UFUNCTION(BlueprintPure)
	static const FGameplayTag& GetStatusTagMovementDiveGod();
	UFUNCTION(BlueprintPure)
	static const FGameplayTag& GetStatusTagDiveBlockFire();
	UFUNCTION(BlueprintPure)
	static const FGameplayTag& GetStatusTagSceneInteractionBlockSprint();
	UFUNCTION(BlueprintPure)
	static const FGameplayTag& GetStatusTagInLevelTrap();
	UFUNCTION(BlueprintPure)
	static const FGameplayTag& GetStatusTagProne2StandBlockFire();
	UFUNCTION(BlueprintPure)
	static const FGameplayTag& GetStatusTagCheatDeath();

#pragma endregion 

	// 相机
#pragma region CameraTag
public:
	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "CameraTag")
	FGameplayTag CameraTag_Dive;

	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "CameraTag")
	FGameplayTag CameraTag_Prone;

	// CameraTag
	UFUNCTION(BlueprintPure)
	static const FGameplayTag& GetCameraTagDive();

	UFUNCTION(BlueprintPure)
	static const FGameplayTag& GetCameraTagProne();
#pragma endregion 

	// 角色的运动
#pragma region Locomotion
public:
	// GaitMode
	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "Locomotion | GaitMode")
	FGameplayTag Locomotion_GaitMode_Walk;

	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "Locomotion | GaitMode")
	FGameplayTag Locomotion_GaitMode_Run;

	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "Locomotion | GaitMode")
	FGameplayTag Locomotion_GaitMode_Sprint;

	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "Locomotion | GaitMode")
	FGameplayTag Locomotion_GaitMode_Idle;

	// RotationMode
	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "Locomotion | RotationMode")
	FGameplayTag Locomotion_RotationMode_Pivotal;

	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "Locomotion | RotationMode")
	FGameplayTag Locomotion_RotationMode_Targeted;

	// Stance
	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "Locomotion | Stance")
	FGameplayTag Locomotion_Stance_Stand;

	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "Locomotion | Stance")
	FGameplayTag Locomotion_Stance_Crouch;

	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "Locomotion | Stance")
	FGameplayTag Locomotion_Stance_Prone;

	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "Locomotion | Stance")
	FGameplayTag Locomotion_Stance_Dive;
	//emotion 
	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "Locomotion | Emotion",meta = (Tooltip = "默认随机情绪就是Group1"))
	FGameplayTag Locomotion_Emotion_Group_1;

	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "Locomotion | Emotion")
	FGameplayTag Locomotion_Emotion_Group_2;

	// Environment 
	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "Locomotion | Environment", meta = (Tooltip = "预留环境标签，默认，可为空"))
	FGameplayTag Locomotion_Environment_Default;

	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "Locomotion | Environment", meta = (Tooltip = "预留环境标签，类型1"))
	FGameplayTag Locomotion_Environment_Type1;

	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "Locomotion | Environment", meta = (Tooltip = "预留环境标签，类型2"))
	FGameplayTag Locomotion_Environment_Type2;

	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "Locomotion | Environment", meta = (Tooltip = "预留环境标签，类型3"))
	FGameplayTag Locomotion_Environment_Type3;

	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "Locomotion | Environment", meta = (Tooltip = "预留环境标签，类型4"))
	FGameplayTag Locomotion_Environment_Type4;

	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "Locomotion | Environment", meta = (Tooltip = "预留环境标签，类型5"))
	FGameplayTag Locomotion_Environment_Type5;

	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "Locomotion | Environment", meta = (Tooltip = "预留环境标签，类型6"))
	FGameplayTag Locomotion_Environment_Type6;

	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "Locomotion | Environment", meta = (Tooltip = "预留环境标签，类型7"))
	FGameplayTag Locomotion_Environment_Type7;

	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "Locomotion | Environment", meta = (Tooltip = "预留环境标签，类型8"))
	FGameplayTag Locomotion_Environment_Type8;

	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "Locomotion | Environment", meta = (Tooltip = "预留环境标签，类型9"))
	FGameplayTag Locomotion_Environment_Type9;

	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "Locomotion | Environment", meta = (Tooltip = "预留环境标签，类型10"))
	FGameplayTag Locomotion_Environment_Type10;
	
	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "Locomotion | ObstacleCrossingTag")
	FName BlockObstacleCrossingTag = TEXT("BlockObstacleCrossingTag");
	
	//Locomotion Status 
	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "Locomotion | Status", meta = (Tooltip = "Locomotion起步状态Tag"))
	FGameplayTag Locomotion_Status_Start;

	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "Locomotion | Status", meta = (Tooltip = "Locomotion移动状态Tag"))
	FGameplayTag Locomotion_Status_Moving;

	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "Locomotion | Status", meta = (Tooltip = "Locomotion停步状态Tag"))
	FGameplayTag Locomotion_Status_Stop;

	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "Locomotion | Status", meta = (Tooltip = "Locomotion情绪状态Tag"))
	FGameplayTag Locomotion_Status_Emotion;


	// Locomotion
	UFUNCTION(BlueprintPure)
	static const FGameplayTag& GetLocomotionGaitModeWalk();
	UFUNCTION(BlueprintPure)
	static const FGameplayTag& GetLocomotionGaitModeRun();
	UFUNCTION(BlueprintPure)
	static const FGameplayTag& GetLocomotionGaitModeSprint();
	UFUNCTION(BlueprintPure)
	static const FGameplayTag& GetLocomotionGaitModeIdle();
	UFUNCTION(BlueprintPure)
	static const FGameplayTag& GetLocomotionRotationModePivotal();
	UFUNCTION(BlueprintPure)
	static const FGameplayTag& GetLocomotionRotationModeTargeted();
	UFUNCTION(BlueprintPure)
	static const FGameplayTag& GetLocomotionStanceStand();
	UFUNCTION(BlueprintPure)
	static const FGameplayTag& GetLocomotionStanceCrouch();
	UFUNCTION(BlueprintPure)
	static const FGameplayTag& GetLocomotionStanceProne();
	UFUNCTION(BlueprintPure)
	static const FGameplayTag& GetLocomotionStanceDive();
	UFUNCTION(BlueprintPure)
	static const FGameplayTag& GetLocomotionDefaultEmotionTag();
	UFUNCTION(BlueprintPure)
	static const TArray<FGameplayTag> GetLocomotionEmotionTags();
	UFUNCTION(BlueprintPure)
	static const FGameplayTag& GetLocomotionDefaultEnvironmentTag();
	UFUNCTION(BlueprintPure)
	static const TArray<FGameplayTag> GetLocomotionEnvironmentTags();
	

	//Locomotion Status 
	UFUNCTION(BlueprintPure)
	static const FGameplayTag& GetLocomotion_Status_Start_Tag();
	UFUNCTION(BlueprintPure)
	static const FGameplayTag& GetLocomotion_Status_Moving_Tag();
	UFUNCTION(BlueprintPure)
	static const FGameplayTag& GetLocomotion_Status_Stop_Tag();
	UFUNCTION(BlueprintPure)
	static const FGameplayTag& GetLocomotion_Status_Emotion_Tag();
#pragma endregion

	// 技能的AbilityTag
#pragma region AbilityTag
public:
	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "AbilityTag")
	FGameplayTag Ability_Type_Action_MultiTargetProjectiles;

	// 1002
	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "AbilityTag")
	FGameplayTag Ability_WeakScan_Owned;

	// 1004
	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "AbilityTag")
	FGameplayTag Ability_Core_CommandCenter;

	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "AbilityTag")
	FGameplayTag Ability_NoCooldown;

	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "AbilityTag")
	FGameplayTag Ability_Replaceable_ChargeAttack;

	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "AbilityTag")
	FGameplayTag Ability_Replaceable_Mark;

	//1005
	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "AbilityTag")
	FGameplayTag Ability_Replaceable_1005Q2;
	
	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "AbilityTag")
	FGameplayTag Ability_1005SlowDescent;

	// 关卡障碍
	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "AbilityTag")
	FGameplayTag Ability_Neon_Hero_LevelTrap;

	// 被动, 伪装
	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "AbilityTag")
	FGameplayTag Ability_Passive_Camouflage;

	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "AbilityTag")
	FGameplayTag Ability_Type_Action_Fatigue;
	
	// 核弹
	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "AbilityTag")
	FGameplayTag Ability_Ultimate_Nuke;
	
	UFUNCTION(BlueprintPure)
	static const FGameplayTag& GetAbilityTypeActionMultiTargetProjectiles();
	UFUNCTION(BlueprintPure)
	static const FGameplayTag& GetAbilityReplaceableChargeAttack();
	UFUNCTION(BlueprintPure)
	static const FGameplayTag& GetAbilityWeakScanOwned();
	UFUNCTION(BlueprintPure)
	static const FGameplayTag& GetAbilityCoreCommandCenter();
	UFUNCTION(BlueprintPure)
	static const FGameplayTag& GetAbilityReplaceableMark();
	UFUNCTION(BlueprintPure)
	static const FGameplayTag& GetAbilityNeonHeroLevelTrap();
	UFUNCTION(BlueprintPure)
	static const FGameplayTag& GetAbilityPassiveCamouflage();
	UFUNCTION(BlueprintPure)
	static const FGameplayTag& GetAbilityTypeActionFatigue();
	UFUNCTION(BlueprintPure)
	static const FGameplayTag& GetAbilityReplaceable1005Q2();
	UFUNCTION(BlueprintPure)
	static const FGameplayTag& GetAbility1005SlowDescent();
	UFUNCTION(BlueprintPure)
	static const FGameplayTag& GetAbilityUltimateNuke();
#pragma endregion

	// 全局Debug
#pragma region Debug
public:
	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "Debug")
	bool bDebugEnterMessage = false;

	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "Debug")
	bool bDebugRealTimeMessage = false;

	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "Debug")
	bool bDebugExitMessage = false;

	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "Debug | Character")
	bool bDebugNeonCharacterMovement = false;

	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "Debug | Character")
	bool bDebugNeonCharacter = false;

	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "Debug | Character")
	bool bDebugNeonASC = false;

	UFUNCTION(BlueprintPure)
	static bool IsEnableDebugNeonCharacterMovement();

	UFUNCTION(BlueprintPure)
	static bool IsEnableDebugNeonCharacter();

	UFUNCTION(BlueprintPure)
	static bool IsEnableDebugNeonASC();
#pragma endregion

	// 杂项, 数量少, 没有明确的分类
#pragma region Misc
public:
	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "Misc | WeaponTag")
	FGameplayTag WeaponTag_MagazineAmmo;

	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "Misc | WeaponTag")
	FGameplayTag WeaponTag_SpareAmmo;

	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "Misc | WeaponTag")
	FGameplayTag WeaponTag_MaxCarryAmmo;


	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "Misc | AIBehaviorTag")
	FGameplayTag AIBehaviorTag_ForceSearch;

	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "Misc | MessageTag")
	FGameplayTag MessageTag_Interact_AddItem;

	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "Misc | MessageTag")
	FGameplayTag MessageTag_Hud_PlayHP;

	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "Misc | MessageTag")
	FGameplayTag MessageTag_Hud_PlayEP;

	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "Misc | MessageTag")
	FGameplayTag Message_CameraPostProcess_PlayerBeHurt;

	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "Misc | MessageTag")
	FGameplayTag MessageTag_Ability_CommandCenterRespawn;
	UFUNCTION(BlueprintPure)
	static const FGameplayTag& GetMessageTagAbilityCommandCenterRespawn();

	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "Misc | MessageTag")
	FGameplayTag MessageTag_Ultimate;

	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "Misc | Item")
	FGameplayTag ItemTag_RetainOnDeath;

	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "Misc | UILayer")
	FGameplayTag UI_Layer_Game;

	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "Misc | Actor")
	FGameplayTag UltraDynamicSky;

	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "Misc | EffectTag")
	FGameplayTag EffectTag_PersistOnDeath;

	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "Misc | EffectTag")
	FGameplayTag EffectTag_Charge;

	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "Misc | EffectTag")
	FGameplayTag EffectTag_Cooldown;

	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "Misc | EffectTag")
	FGameplayTag EffectTag_Recharge;

	UPROPERTY(EditDefaultsOnly, GlobalConfig, Category = "Misc | DamageTag")
	FGameplayTag Damage_Falling;
#pragma endregion

};
