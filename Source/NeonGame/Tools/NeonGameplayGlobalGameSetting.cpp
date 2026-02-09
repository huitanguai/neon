// Fill out your copyright notice in the Description page of Project Settings.

#include "NeonGameplayGlobalGameSetting.h"


UNeonGameplayGlobalGameSetting::UNeonGameplayGlobalGameSetting(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{

	// InputTag
	

	// EventTag

	// OwnedTag

	// TriggerTag

	// StatusTag

	// CameraTag

	// Locomotion

	// AbilityTag
}


// InputTag
#pragma region InputTag
const FGameplayTag& UNeonGameplayGlobalGameSetting::GetInputTagDash()
{
	const UNeonGameplayGlobalGameSetting* GlobalSettings = GetDefault<UNeonGameplayGlobalGameSetting>();
	if (nullptr == GlobalSettings)
	{
		return FGameplayTag::EmptyTag;
	}
	return GlobalSettings->InputTag_Dash;
}

const FGameplayTag& UNeonGameplayGlobalGameSetting::GetInputTagObstacleCrossing()
{
	const UNeonGameplayGlobalGameSetting* GlobalSettings = GetDefault<UNeonGameplayGlobalGameSetting>();
	if (nullptr == GlobalSettings)
	{
		return FGameplayTag::EmptyTag;
	}
	return GlobalSettings->InputTag_ObstacleCrossing;
}

const FGameplayTag& UNeonGameplayGlobalGameSetting::GetInputTagJump()
{
	const UNeonGameplayGlobalGameSetting* GlobalSettings = GetDefault<UNeonGameplayGlobalGameSetting>();
	if (nullptr == GlobalSettings)
	{
		return FGameplayTag::EmptyTag;
	}
	return GlobalSettings->InputTag_Jump;
}

const FGameplayTag& UNeonGameplayGlobalGameSetting::GetInputTagSprint()
{
	const UNeonGameplayGlobalGameSetting* GlobalSettings = GetDefault<UNeonGameplayGlobalGameSetting>();
	if (nullptr == GlobalSettings)
	{
		return FGameplayTag::EmptyTag;
	}
	return GlobalSettings->InputTag_Sprint;
}

const FGameplayTag& UNeonGameplayGlobalGameSetting::GetInputTagProne()
{
	const UNeonGameplayGlobalGameSetting* GlobalSettings = GetDefault<UNeonGameplayGlobalGameSetting>();
	if (nullptr == GlobalSettings)
	{
		return FGameplayTag::EmptyTag;
	}
	return GlobalSettings->InputTag_Prone;
}

const FGameplayTag& UNeonGameplayGlobalGameSetting::GetInputTagDive()
{
	const UNeonGameplayGlobalGameSetting* GlobalSettings = GetDefault<UNeonGameplayGlobalGameSetting>();
	if (nullptr == GlobalSettings)
	{
		return FGameplayTag::EmptyTag;
	}
	return GlobalSettings->InputTag_Dive;
}


const FGameplayTag& UNeonGameplayGlobalGameSetting::GetInputTagHeroCommonLookMouse()
{
	const UNeonGameplayGlobalGameSetting* GlobalSettings = GetDefault<UNeonGameplayGlobalGameSetting>();
	if (nullptr == GlobalSettings)
	{
		return FGameplayTag::EmptyTag;
	}

	if (!GlobalSettings->InputTagHeroCommonLookMouse.IsValid())
	{
		UNeonGameplayGlobalGameSetting* TmpSetting = const_cast<UNeonGameplayGlobalGameSetting*>(GlobalSettings);
		TmpSetting->InputTagHeroCommonLookMouse = FGameplayTag::RequestGameplayTag(TEXT("InputTag.Hero.Common.LookMouse"));
	}
	return GlobalSettings->InputTagHeroCommonLookMouse;
}

const FGameplayTag& UNeonGameplayGlobalGameSetting::GetInputTagHeroCommonLookStick()
{
	const UNeonGameplayGlobalGameSetting* GlobalSettings = GetDefault<UNeonGameplayGlobalGameSetting>();
	if (nullptr == GlobalSettings)
	{
		return FGameplayTag::EmptyTag;
	}
	if (!GlobalSettings->InputTagHeroCommonLookStick.IsValid())
	{
		UNeonGameplayGlobalGameSetting* TmpSetting = const_cast<UNeonGameplayGlobalGameSetting*>(GlobalSettings);
		TmpSetting->InputTagHeroCommonLookStick = FGameplayTag::RequestGameplayTag(TEXT("InputTag.Hero.Common.LookStick"));
	}
	return GlobalSettings->InputTagHeroCommonLookStick;
}


const FGameplayTag& UNeonGameplayGlobalGameSetting::GetInputTagHeroActionlocostateGroundedMove()
{
	const UNeonGameplayGlobalGameSetting* GlobalSettings = GetDefault<UNeonGameplayGlobalGameSetting>();
	if (nullptr == GlobalSettings)
	{
		return FGameplayTag::EmptyTag;
	}
	if (!GlobalSettings->InputTagHeroActionlocostateGroundedMove.IsValid())
	{
		UNeonGameplayGlobalGameSetting* TmpSetting = const_cast<UNeonGameplayGlobalGameSetting*>(GlobalSettings);
		TmpSetting->InputTagHeroActionlocostateGroundedMove = FGameplayTag::RequestGameplayTag(TEXT("InputTag.Hero.Action.locostate.Grounded.Move"));
	}
	return GlobalSettings->InputTagHeroActionlocostateGroundedMove;	
}

const FGameplayTag& UNeonGameplayGlobalGameSetting::GetInputTagHeroActionlocostateSpecialRope()
{
	const UNeonGameplayGlobalGameSetting* GlobalSettings = GetDefault<UNeonGameplayGlobalGameSetting>();
	if (nullptr == GlobalSettings)
	{
		return FGameplayTag::EmptyTag;
	}
	if (!GlobalSettings->InputTagHeroActionlocostateSpecialRope.IsValid())
	{
		UNeonGameplayGlobalGameSetting* TmpSetting = const_cast<UNeonGameplayGlobalGameSetting*>(GlobalSettings);
		TmpSetting->InputTagHeroActionlocostateSpecialRope = FGameplayTag::RequestGameplayTag(TEXT("InputTag.Hero.Action.locostate.Special.Rope"));
	}
	return GlobalSettings->InputTagHeroActionlocostateSpecialRope;
}

#pragma endregion

// EventTag
#pragma region EventTag
const FGameplayTag& UNeonGameplayGlobalGameSetting::GetEventTagMovementWalk()
{
	const UNeonGameplayGlobalGameSetting* GlobalSettings = GetDefault<UNeonGameplayGlobalGameSetting>();
	if (nullptr == GlobalSettings)
	{
		return FGameplayTag::EmptyTag;
	}
	return GlobalSettings->EventTag_Movement_Walk;
}

const FGameplayTag& UNeonGameplayGlobalGameSetting::GetEventTagMovementRun()
{
	const UNeonGameplayGlobalGameSetting* GlobalSettings = GetDefault<UNeonGameplayGlobalGameSetting>();
	if (nullptr == GlobalSettings)
	{
		return FGameplayTag::EmptyTag;
	}
	return GlobalSettings->EventTag_Movement_Run;
}

const FGameplayTag& UNeonGameplayGlobalGameSetting::GetEventTagMovementSprint()
{
	const UNeonGameplayGlobalGameSetting* GlobalSettings = GetDefault<UNeonGameplayGlobalGameSetting>();
	if (nullptr == GlobalSettings)
	{
		return FGameplayTag::EmptyTag;
	}
	return GlobalSettings->EventTag_Movement_Sprint;
}

const FGameplayTag& UNeonGameplayGlobalGameSetting::GetEventTagMovementStand()
{
	const UNeonGameplayGlobalGameSetting* GlobalSettings = GetDefault<UNeonGameplayGlobalGameSetting>();
	if (nullptr == GlobalSettings)
	{
		return FGameplayTag::EmptyTag;
	}
	return GlobalSettings->EventTag_Movement_Stand;
}

const FGameplayTag& UNeonGameplayGlobalGameSetting::GetEventTagMovementCrouch()
{
	const UNeonGameplayGlobalGameSetting* GlobalSettings = GetDefault<UNeonGameplayGlobalGameSetting>();
	if (nullptr == GlobalSettings)
	{
		return FGameplayTag::EmptyTag;
	}
	return GlobalSettings->EventTag_Movement_Crouch;
}

const FGameplayTag& UNeonGameplayGlobalGameSetting::GetEventTagMovementADS()
{
	const UNeonGameplayGlobalGameSetting* GlobalSettings = GetDefault<UNeonGameplayGlobalGameSetting>();
	if (nullptr == GlobalSettings)
	{
		return FGameplayTag::EmptyTag;
	}
	return GlobalSettings->EventTag_Movement_ADS;
}

const FGameplayTag& UNeonGameplayGlobalGameSetting::GetEventTagMovementGunFire()
{
	const UNeonGameplayGlobalGameSetting* GlobalSettings = GetDefault<UNeonGameplayGlobalGameSetting>();
	if (nullptr == GlobalSettings)
	{
		return FGameplayTag::EmptyTag;
	}
	return GlobalSettings->EventTag_Movement_GunFire;
}

const FGameplayTag& UNeonGameplayGlobalGameSetting::GetEventTagMovementGunPreFire()
{
	const UNeonGameplayGlobalGameSetting* GlobalSettings = GetDefault<UNeonGameplayGlobalGameSetting>();
	if (nullptr == GlobalSettings)
	{
		return FGameplayTag::EmptyTag;
	}
	return GlobalSettings->EventTag_Movement_GunPreFire;
}

const FGameplayTag& UNeonGameplayGlobalGameSetting::GetEventTagMovementReload()
{
	const UNeonGameplayGlobalGameSetting* GlobalSettings = GetDefault<UNeonGameplayGlobalGameSetting>();
	if (nullptr == GlobalSettings)
	{
		return FGameplayTag::EmptyTag;
	}
	return GlobalSettings->EventTag_Movement_Reload;
}

const FGameplayTag& UNeonGameplayGlobalGameSetting::GetEventTagMovementDash()
{
	const UNeonGameplayGlobalGameSetting* GlobalSettings = GetDefault<UNeonGameplayGlobalGameSetting>();
	if (nullptr == GlobalSettings)
	{
		return FGameplayTag::EmptyTag;
	}
	return GlobalSettings->EventTag_Movement_Dash;
}

const FGameplayTag& UNeonGameplayGlobalGameSetting::GetEventTagMovementObstacleCrossing()
{
	const UNeonGameplayGlobalGameSetting* GlobalSettings = GetDefault<UNeonGameplayGlobalGameSetting>();
	if (nullptr == GlobalSettings)
	{
		return FGameplayTag::EmptyTag;
	}
	return GlobalSettings->EventTag_Movement_ObstacleCrossing;
}

const FGameplayTag& UNeonGameplayGlobalGameSetting::GetEventTagMovementProne()
{
	const UNeonGameplayGlobalGameSetting* GlobalSettings = GetDefault<UNeonGameplayGlobalGameSetting>();
	if (nullptr == GlobalSettings)
	{
		return FGameplayTag::EmptyTag;
	}
	return GlobalSettings->EventTag_Movement_Prone;
}

const FGameplayTag& UNeonGameplayGlobalGameSetting::GetEventTagMovementDive()
{
	const UNeonGameplayGlobalGameSetting* GlobalSettings = GetDefault<UNeonGameplayGlobalGameSetting>();
	if (nullptr == GlobalSettings)
	{
		return FGameplayTag::EmptyTag;
	}
	return GlobalSettings->EventTag_Movement_Dive;
}

const FGameplayTag& UNeonGameplayGlobalGameSetting::GetEventTagMovementGunHold()
{
	const UNeonGameplayGlobalGameSetting* GlobalSettings = GetDefault<UNeonGameplayGlobalGameSetting>();
	if (nullptr == GlobalSettings)
	{
		return FGameplayTag::EmptyTag;
	}
	return GlobalSettings->EventTag_Movement_GunHold;
}

const FGameplayTag& UNeonGameplayGlobalGameSetting::GetEventTagChargeAttack()
{
	const UNeonGameplayGlobalGameSetting* GlobalSettings = GetDefault<UNeonGameplayGlobalGameSetting>();
	if (nullptr == GlobalSettings)
	{
		return FGameplayTag::EmptyTag;
	}
	return GlobalSettings->OwnedTag_1003Q2ChargeAttack;
}

const FGameplayTag& UNeonGameplayGlobalGameSetting::GetTriggerTagCancelThrowBeacon()
{
	const UNeonGameplayGlobalGameSetting* GlobalSettings = GetDefault<UNeonGameplayGlobalGameSetting>();
	if (nullptr == GlobalSettings)
	{
		return FGameplayTag::EmptyTag;
	}
	return GlobalSettings->TriggerTag_Notify_Hero_ThrowBeacon_Cancel;
}
#pragma endregion

#pragma region OwnedTag
const FGameplayTag& UNeonGameplayGlobalGameSetting::GetOwnedTagHeroActionlocostateGroundedJump()
{
	const UNeonGameplayGlobalGameSetting* GlobalSettings = GetDefault<UNeonGameplayGlobalGameSetting>();
	if (nullptr == GlobalSettings)
	{
		return FGameplayTag::EmptyTag;
	}
	return GlobalSettings->OwnedTag_HeroActionlocostateGroundedJump;
}
#pragma endregion

// TriggerTag		
#pragma region TriggerTag
const FGameplayTag& UNeonGameplayGlobalGameSetting::GetTriggerTagSprint()
{
	const UNeonGameplayGlobalGameSetting* GlobalSettings = GetDefault<UNeonGameplayGlobalGameSetting>();
	if (nullptr == GlobalSettings)
	{
		return FGameplayTag::EmptyTag;
	}
	return GlobalSettings->TriggerTag_Sprint;
}

const FGameplayTag& UNeonGameplayGlobalGameSetting::GetTriggerTagDash()
{
	const UNeonGameplayGlobalGameSetting* GlobalSettings = GetDefault<UNeonGameplayGlobalGameSetting>();
	if (nullptr == GlobalSettings)
	{
		return FGameplayTag::EmptyTag;
	}
	return GlobalSettings->TriggerTag_Dash;
}

const FGameplayTag& UNeonGameplayGlobalGameSetting::GetTriggerTagObstacleCrossing()
{
	const UNeonGameplayGlobalGameSetting* GlobalSettings = GetDefault<UNeonGameplayGlobalGameSetting>();
	if (nullptr == GlobalSettings)
	{
		return FGameplayTag::EmptyTag;
	}
	return GlobalSettings->TriggerTag_ObstacleCrossing;
}

const FGameplayTag& UNeonGameplayGlobalGameSetting::GetTriggerTagDive()
{
	const UNeonGameplayGlobalGameSetting* GlobalSettings = GetDefault<UNeonGameplayGlobalGameSetting>();
	if (nullptr == GlobalSettings)
	{
		return FGameplayTag::EmptyTag;
	}
	return GlobalSettings->TriggerTag_Dive;
}

const FGameplayTag& UNeonGameplayGlobalGameSetting::GetTriggerTagProne()
{
	const UNeonGameplayGlobalGameSetting* GlobalSettings = GetDefault<UNeonGameplayGlobalGameSetting>();
	if (nullptr == GlobalSettings)
	{
		return FGameplayTag::EmptyTag;
	}
	return GlobalSettings->TriggerTag_Prone;
}

const FGameplayTag& UNeonGameplayGlobalGameSetting::GetTriggerTagMove()
{
	const UNeonGameplayGlobalGameSetting* GlobalSettings = GetDefault<UNeonGameplayGlobalGameSetting>();
	if (nullptr == GlobalSettings)
	{
		return FGameplayTag::EmptyTag;
	}
	return GlobalSettings->TriggerTag_Move;
}

const FGameplayTag& UNeonGameplayGlobalGameSetting::GetTriggerTagLookMouseOrStick()
{
	const UNeonGameplayGlobalGameSetting* GlobalSettings = GetDefault<UNeonGameplayGlobalGameSetting>();
	if (nullptr == GlobalSettings)
	{
		return FGameplayTag::EmptyTag;
	}
	return GlobalSettings->TriggerTag_LookMouseOrStick;
}

const FGameplayTag& UNeonGameplayGlobalGameSetting::GetTriggerTagJump()
{
	const UNeonGameplayGlobalGameSetting* GlobalSettings = GetDefault<UNeonGameplayGlobalGameSetting>();
	if (nullptr == GlobalSettings)
	{
		return FGameplayTag::EmptyTag;
	}
	return GlobalSettings->TriggerTag_Jump;
}

const FGameplayTag& UNeonGameplayGlobalGameSetting::GetTriggerTagLevelTrap()
{
	const UNeonGameplayGlobalGameSetting* GlobalSettings = GetDefault<UNeonGameplayGlobalGameSetting>();
	if (nullptr == GlobalSettings)
	{
		return FGameplayTag::EmptyTag;
	}
	return GlobalSettings->TriggerTag_LevelTrap;
}

const FGameplayTag& UNeonGameplayGlobalGameSetting::GetTriggerTagHeroActionlocostateSpecialRope()
{
	const UNeonGameplayGlobalGameSetting* GlobalSettings = GetDefault<UNeonGameplayGlobalGameSetting>();
	if (nullptr == GlobalSettings)
	{
		return FGameplayTag::EmptyTag;
	}
	if (!GlobalSettings->TriggerTagHeroActionlocostateSpecialRope.IsValid())
	{
		UNeonGameplayGlobalGameSetting* TmpSetting = const_cast<UNeonGameplayGlobalGameSetting*>(GlobalSettings);
		TmpSetting->TriggerTagHeroActionlocostateSpecialRope = FGameplayTag::RequestGameplayTag(TEXT("TriggerTag.Hero.Action.locostate.Special.Rope"));
	}
	return GlobalSettings->TriggerTagHeroActionlocostateSpecialRope;
}

const FGameplayTag& UNeonGameplayGlobalGameSetting::GetTriggerTagHeroRopeStepEvent()
{
	const UNeonGameplayGlobalGameSetting* GlobalSettings = GetDefault<UNeonGameplayGlobalGameSetting>();
	if (nullptr == GlobalSettings)
	{
		return FGameplayTag::EmptyTag;
	}
	if (!GlobalSettings->TriggerTagHeroRopeStepEvent.IsValid())
	{
		UNeonGameplayGlobalGameSetting* TmpSetting = const_cast<UNeonGameplayGlobalGameSetting*>(GlobalSettings);
		TmpSetting->TriggerTagHeroRopeStepEvent = FGameplayTag::RequestGameplayTag(TEXT("TriggerTag.Hero.Rope.StepEvent"));
	}
	return GlobalSettings->TriggerTagHeroRopeStepEvent;
}

const FGameplayTag& UNeonGameplayGlobalGameSetting::GetTriggerTagHeroSkillMultiTargetProjectilesEvent()
{
	const UNeonGameplayGlobalGameSetting* GlobalSettings = GetDefault<UNeonGameplayGlobalGameSetting>();
	if (nullptr == GlobalSettings)
	{
		return FGameplayTag::EmptyTag;
	}
	return GlobalSettings->TriggerTagHeroSkillMultiTargetProjectilesEvent;
}

const FGameplayTag& UNeonGameplayGlobalGameSetting::GetTriggerTagCheatDeath()
{
	const UNeonGameplayGlobalGameSetting* GlobalSettings = GetDefault<UNeonGameplayGlobalGameSetting>();
	if (nullptr == GlobalSettings)
	{
		return FGameplayTag::EmptyTag;
	}
	return GlobalSettings->TriggerTag_Notify_Hero_CheatDeath;
}

#pragma endregion

// StatusTag
#pragma region StatusTag
const FGameplayTag& UNeonGameplayGlobalGameSetting::GetStatusTagMovementInAir()
{
	const UNeonGameplayGlobalGameSetting* GlobalSettings = GetDefault<UNeonGameplayGlobalGameSetting>();
	if (nullptr == GlobalSettings)
	{
		return FGameplayTag::EmptyTag;
	}
	return GlobalSettings->StatusTag_Movement_InAir;
}

const FGameplayTag& UNeonGameplayGlobalGameSetting::GetStatusTagMovementDive()
{
	const UNeonGameplayGlobalGameSetting* GlobalSettings = GetDefault<UNeonGameplayGlobalGameSetting>();
	if (nullptr == GlobalSettings)
	{
		return FGameplayTag::EmptyTag;
	}
	return GlobalSettings->StatusTag_Movement_Dive;
}

const FGameplayTag& UNeonGameplayGlobalGameSetting::GetStatusTagMovementDiveDisableRotationMode()
{
	const UNeonGameplayGlobalGameSetting* GlobalSettings = GetDefault<UNeonGameplayGlobalGameSetting>();
	if (nullptr == GlobalSettings)
	{
		return FGameplayTag::EmptyTag;
	}
	return GlobalSettings->StatusTag_Movement_DiveDisableRotationMode;
}

const FGameplayTag& UNeonGameplayGlobalGameSetting::GetStatusTagMovementDiveGod()
{
	const UNeonGameplayGlobalGameSetting* GlobalSettings = GetDefault<UNeonGameplayGlobalGameSetting>();
	if (nullptr == GlobalSettings)
	{
		return FGameplayTag::EmptyTag;
	}
	return GlobalSettings->StatusTag_Movement_DiveGod;
}

const FGameplayTag& UNeonGameplayGlobalGameSetting::GetStatusTagDiveBlockFire()
{
	const UNeonGameplayGlobalGameSetting* GlobalSettings = GetDefault<UNeonGameplayGlobalGameSetting>();
	if (nullptr == GlobalSettings)
	{
		return FGameplayTag::EmptyTag;
	}
	return GlobalSettings->StatusTag_DiveBlockFire;
}

const FGameplayTag& UNeonGameplayGlobalGameSetting::GetStatusTagSceneInteractionBlockSprint()
{
	const UNeonGameplayGlobalGameSetting* GlobalSettings = GetDefault<UNeonGameplayGlobalGameSetting>();
	if (nullptr == GlobalSettings)
	{
		return FGameplayTag::EmptyTag;
	}
	return GlobalSettings->StatusTag_SceneInteractionBlockSprint;
}

const FGameplayTag& UNeonGameplayGlobalGameSetting::GetStatusTagInLevelTrap()
{
	const UNeonGameplayGlobalGameSetting* GlobalSettings = GetDefault<UNeonGameplayGlobalGameSetting>();
	if (nullptr == GlobalSettings)
	{
		return FGameplayTag::EmptyTag;
	}
	return GlobalSettings->StatusTag_InLevelTrap;
}

const FGameplayTag& UNeonGameplayGlobalGameSetting::GetStatusTagProne2StandBlockFire()
{
	const UNeonGameplayGlobalGameSetting* GlobalSettings = GetDefault<UNeonGameplayGlobalGameSetting>();
	if (nullptr == GlobalSettings)
	{
		return FGameplayTag::EmptyTag;
	}
	return GlobalSettings->StatusTag_Prone2Stand_BlockFire;
}

const FGameplayTag& UNeonGameplayGlobalGameSetting::GetStatusTagCheatDeath()
{
	const UNeonGameplayGlobalGameSetting* GlobalSettings = GetDefault<UNeonGameplayGlobalGameSetting>();
	if (nullptr == GlobalSettings)
	{
		return FGameplayTag::EmptyTag;
	}
	return GlobalSettings->Status_CheatDeath;
}

#pragma endregion

// CameraTag
#pragma region CameraTag
const FGameplayTag& UNeonGameplayGlobalGameSetting::GetCameraTagDive()
{
	const UNeonGameplayGlobalGameSetting* GlobalSettings = GetDefault<UNeonGameplayGlobalGameSetting>();
	if (nullptr == GlobalSettings)
	{
		return FGameplayTag::EmptyTag;
	}
	return GlobalSettings->CameraTag_Dive;
}

const FGameplayTag& UNeonGameplayGlobalGameSetting::GetCameraTagProne()
{
	const UNeonGameplayGlobalGameSetting* GlobalSettings = GetDefault<UNeonGameplayGlobalGameSetting>();
	if (nullptr == GlobalSettings)
	{
		return FGameplayTag::EmptyTag;
	}
	return GlobalSettings->CameraTag_Prone;
}
#pragma endregion

// Locomotion
#pragma region Locomotion
const FGameplayTag& UNeonGameplayGlobalGameSetting::GetLocomotionGaitModeWalk()
{
	const UNeonGameplayGlobalGameSetting* GlobalSettings = GetDefault<UNeonGameplayGlobalGameSetting>();
	if (nullptr == GlobalSettings)
	{
		return FGameplayTag::EmptyTag;
	}
	return GlobalSettings->Locomotion_GaitMode_Walk;
}

const FGameplayTag& UNeonGameplayGlobalGameSetting::GetLocomotionGaitModeRun()
{
	const UNeonGameplayGlobalGameSetting* GlobalSettings = GetDefault<UNeonGameplayGlobalGameSetting>();
	if (nullptr == GlobalSettings)
	{
		return FGameplayTag::EmptyTag;
	}
	return GlobalSettings->Locomotion_GaitMode_Run;
}

const FGameplayTag& UNeonGameplayGlobalGameSetting::GetLocomotionGaitModeSprint()
{
	const UNeonGameplayGlobalGameSetting* GlobalSettings = GetDefault<UNeonGameplayGlobalGameSetting>();
	if (nullptr == GlobalSettings)
	{
		return FGameplayTag::EmptyTag;
	}
	return GlobalSettings->Locomotion_GaitMode_Sprint;
}

const FGameplayTag& UNeonGameplayGlobalGameSetting::GetLocomotionGaitModeIdle()
{
	const UNeonGameplayGlobalGameSetting* GlobalSettings = GetDefault<UNeonGameplayGlobalGameSetting>();
	if (nullptr == GlobalSettings)
	{
		return FGameplayTag::EmptyTag;
	}
	return GlobalSettings->Locomotion_GaitMode_Idle;
}

const FGameplayTag& UNeonGameplayGlobalGameSetting::GetLocomotionRotationModePivotal()
{
	const UNeonGameplayGlobalGameSetting* GlobalSettings = GetDefault<UNeonGameplayGlobalGameSetting>();
	if (nullptr == GlobalSettings)
	{
		return FGameplayTag::EmptyTag;
	}
	return GlobalSettings->Locomotion_RotationMode_Pivotal;
}

const FGameplayTag& UNeonGameplayGlobalGameSetting::GetLocomotionRotationModeTargeted()
{
	const UNeonGameplayGlobalGameSetting* GlobalSettings = GetDefault<UNeonGameplayGlobalGameSetting>();
	if (nullptr == GlobalSettings)
	{
		return FGameplayTag::EmptyTag;
	}
	return GlobalSettings->Locomotion_RotationMode_Targeted;
}

const FGameplayTag& UNeonGameplayGlobalGameSetting::GetLocomotionStanceStand()
{
	const UNeonGameplayGlobalGameSetting* GlobalSettings = GetDefault<UNeonGameplayGlobalGameSetting>();
	if (nullptr == GlobalSettings)
	{
		return FGameplayTag::EmptyTag;
	}
	return GlobalSettings->Locomotion_Stance_Stand;
}

const FGameplayTag& UNeonGameplayGlobalGameSetting::GetLocomotionStanceCrouch()
{
	const UNeonGameplayGlobalGameSetting* GlobalSettings = GetDefault<UNeonGameplayGlobalGameSetting>();
	if (nullptr == GlobalSettings)
	{
		return FGameplayTag::EmptyTag;
	}
	return GlobalSettings->Locomotion_Stance_Crouch;
}

const FGameplayTag& UNeonGameplayGlobalGameSetting::GetLocomotionStanceProne()
{
	const UNeonGameplayGlobalGameSetting* GlobalSettings = GetDefault<UNeonGameplayGlobalGameSetting>();
	if (nullptr == GlobalSettings)
	{
		return FGameplayTag::EmptyTag;
	}
	return GlobalSettings->Locomotion_Stance_Prone;
}

const FGameplayTag& UNeonGameplayGlobalGameSetting::GetLocomotionStanceDive()
{
	const UNeonGameplayGlobalGameSetting* GlobalSettings = GetDefault<UNeonGameplayGlobalGameSetting>();
	if (nullptr == GlobalSettings)
	{
		return FGameplayTag::EmptyTag;
	}
	return GlobalSettings->Locomotion_Stance_Dive;
}

const FGameplayTag& UNeonGameplayGlobalGameSetting::GetLocomotionDefaultEmotionTag()
{
	const UNeonGameplayGlobalGameSetting* GlobalSettings = GetDefault<UNeonGameplayGlobalGameSetting>();
	if (nullptr == GlobalSettings)
	{
		return FGameplayTag::EmptyTag;
	}
	return GlobalSettings->Locomotion_Emotion_Group_1;
}

const TArray<FGameplayTag> UNeonGameplayGlobalGameSetting::GetLocomotionEmotionTags()
{
	TArray<FGameplayTag> Res;
	const UNeonGameplayGlobalGameSetting* GlobalSettings = GetDefault<UNeonGameplayGlobalGameSetting>();
	if (nullptr != GlobalSettings)
	{
		Res.Add(GlobalSettings->Locomotion_Emotion_Group_1);
		Res.Add(GlobalSettings->Locomotion_Emotion_Group_2);
	}
	return Res;
}

const FGameplayTag& UNeonGameplayGlobalGameSetting::GetLocomotionDefaultEnvironmentTag()
{
	const UNeonGameplayGlobalGameSetting* GlobalSettings = GetDefault<UNeonGameplayGlobalGameSetting>();
	if (nullptr == GlobalSettings)
	{
		return FGameplayTag::EmptyTag;
	}
	return GlobalSettings->Locomotion_Environment_Default;
}

const TArray<FGameplayTag> UNeonGameplayGlobalGameSetting::GetLocomotionEnvironmentTags()
{
	TArray<FGameplayTag> EnvironmentTags;
	const UNeonGameplayGlobalGameSetting* GlobalSettings = GetDefault<UNeonGameplayGlobalGameSetting>();
	if (nullptr != GlobalSettings)
	{
		EnvironmentTags.Add(GlobalSettings->Locomotion_Environment_Default);
		EnvironmentTags.Add(GlobalSettings->Locomotion_Environment_Type1);
		EnvironmentTags.Add(GlobalSettings->Locomotion_Environment_Type2);
		EnvironmentTags.Add(GlobalSettings->Locomotion_Environment_Type3);
		EnvironmentTags.Add(GlobalSettings->Locomotion_Environment_Type4);
		EnvironmentTags.Add(GlobalSettings->Locomotion_Environment_Type5);
		EnvironmentTags.Add(GlobalSettings->Locomotion_Environment_Type6);
		EnvironmentTags.Add(GlobalSettings->Locomotion_Environment_Type7);
		EnvironmentTags.Add(GlobalSettings->Locomotion_Environment_Type8);
		EnvironmentTags.Add(GlobalSettings->Locomotion_Environment_Type9);
		EnvironmentTags.Add(GlobalSettings->Locomotion_Environment_Type10);
	}
	return EnvironmentTags;
}
const FGameplayTag& UNeonGameplayGlobalGameSetting::GetLocomotion_Status_Start_Tag()
{
	const UNeonGameplayGlobalGameSetting* GlobalSettings = GetDefault<UNeonGameplayGlobalGameSetting>();
	if (nullptr == GlobalSettings)
	{
		return FGameplayTag::EmptyTag;
	}
	return GlobalSettings->Locomotion_Status_Start;
}
const FGameplayTag& UNeonGameplayGlobalGameSetting::GetLocomotion_Status_Moving_Tag()
{
	const UNeonGameplayGlobalGameSetting* GlobalSettings = GetDefault<UNeonGameplayGlobalGameSetting>();
	if (nullptr == GlobalSettings)
	{
		return FGameplayTag::EmptyTag;
	}
	return GlobalSettings->Locomotion_Status_Moving;
}
const FGameplayTag& UNeonGameplayGlobalGameSetting::GetLocomotion_Status_Stop_Tag()
{
	const UNeonGameplayGlobalGameSetting* GlobalSettings = GetDefault<UNeonGameplayGlobalGameSetting>();
	if (nullptr == GlobalSettings)
	{
		return FGameplayTag::EmptyTag;
	}
	return GlobalSettings->Locomotion_Status_Stop;
}
const FGameplayTag& UNeonGameplayGlobalGameSetting::GetLocomotion_Status_Emotion_Tag()
{
	const UNeonGameplayGlobalGameSetting* GlobalSettings = GetDefault<UNeonGameplayGlobalGameSetting>();
	if (nullptr == GlobalSettings)
	{
		return FGameplayTag::EmptyTag;
	}
	return GlobalSettings->Locomotion_Status_Emotion;
}
#pragma endregion

// AbilityTag
#pragma region AbilityTag
const FGameplayTag& UNeonGameplayGlobalGameSetting::GetAbilityTypeActionMultiTargetProjectiles()
{
	const UNeonGameplayGlobalGameSetting* GlobalSettings = GetDefault<UNeonGameplayGlobalGameSetting>();
	if (nullptr == GlobalSettings)
	{
		return FGameplayTag::EmptyTag;
	}
	return GlobalSettings->Ability_Type_Action_MultiTargetProjectiles;
}

const FGameplayTag& UNeonGameplayGlobalGameSetting::GetAbilityReplaceableChargeAttack()
{
	const UNeonGameplayGlobalGameSetting* GlobalSettings = GetDefault<UNeonGameplayGlobalGameSetting>();
	if (nullptr == GlobalSettings)
	{
		return FGameplayTag::EmptyTag;
	}
	return GlobalSettings->Ability_Replaceable_ChargeAttack;
}

const FGameplayTag& UNeonGameplayGlobalGameSetting::GetAbilityWeakScanOwned()
{
	const UNeonGameplayGlobalGameSetting* GlobalSettings = GetDefault<UNeonGameplayGlobalGameSetting>();
	if (nullptr == GlobalSettings)
	{
		return FGameplayTag::EmptyTag;
	}
	return GlobalSettings->Ability_WeakScan_Owned;
}

const FGameplayTag& UNeonGameplayGlobalGameSetting::GetAbilityCoreCommandCenter()
{
	const UNeonGameplayGlobalGameSetting* GlobalSettings = GetDefault<UNeonGameplayGlobalGameSetting>();
	if (nullptr == GlobalSettings)
	{
		return FGameplayTag::EmptyTag;
	}
	return GlobalSettings->Ability_Core_CommandCenter;
}

const FGameplayTag& UNeonGameplayGlobalGameSetting::GetAbilityReplaceableMark()
{
	const UNeonGameplayGlobalGameSetting* GlobalSettings = GetDefault<UNeonGameplayGlobalGameSetting>();
	if (nullptr == GlobalSettings)
	{
		return FGameplayTag::EmptyTag;
	}
	return GlobalSettings->Ability_Replaceable_Mark;
}

const FGameplayTag& UNeonGameplayGlobalGameSetting::GetAbilityNeonHeroLevelTrap()
{
	const UNeonGameplayGlobalGameSetting* GlobalSettings = GetDefault<UNeonGameplayGlobalGameSetting>();
	if (nullptr == GlobalSettings)
	{
		return FGameplayTag::EmptyTag;
	}
	return GlobalSettings->Ability_Neon_Hero_LevelTrap;
}

const FGameplayTag& UNeonGameplayGlobalGameSetting::GetAbilityPassiveCamouflage()
{
	const UNeonGameplayGlobalGameSetting* GlobalSettings = GetDefault<UNeonGameplayGlobalGameSetting>();
	if (nullptr == GlobalSettings)
	{
		return FGameplayTag::EmptyTag;
	}
	return GlobalSettings->Ability_Passive_Camouflage;
}

UFUNCTION(BlueprintPure)
const FGameplayTag& UNeonGameplayGlobalGameSetting::GetAbilityTypeActionFatigue()
{
	const UNeonGameplayGlobalGameSetting* GlobalSettings = GetDefault<UNeonGameplayGlobalGameSetting>();
	if (nullptr == GlobalSettings)
	{
		return FGameplayTag::EmptyTag;
	}
	return GlobalSettings->Ability_Type_Action_Fatigue;
}

const FGameplayTag& UNeonGameplayGlobalGameSetting::GetAbilityReplaceable1005Q2()
{
	const UNeonGameplayGlobalGameSetting* GlobalSettings = GetDefault<UNeonGameplayGlobalGameSetting>();
	if (nullptr == GlobalSettings)
	{
		return FGameplayTag::EmptyTag;
	}
	return GlobalSettings->Ability_Replaceable_1005Q2;
}

const FGameplayTag& UNeonGameplayGlobalGameSetting::GetAbility1005SlowDescent()
{
	const UNeonGameplayGlobalGameSetting* GlobalSettings = GetDefault<UNeonGameplayGlobalGameSetting>();
	if (nullptr == GlobalSettings)
	{
		return FGameplayTag::EmptyTag;
	}
	return GlobalSettings->Ability_1005SlowDescent;
}

const FGameplayTag& UNeonGameplayGlobalGameSetting::GetAbilityUltimateNuke()
{
	const UNeonGameplayGlobalGameSetting* GlobalSettings = GetDefault<UNeonGameplayGlobalGameSetting>();
	if (nullptr == GlobalSettings)
	{
		return FGameplayTag::EmptyTag;
	}
	return GlobalSettings->Ability_Ultimate_Nuke;
}

#pragma endregion

// Debug
#pragma region Debug
bool UNeonGameplayGlobalGameSetting::IsEnableDebugNeonCharacterMovement()
{
	const UNeonGameplayGlobalGameSetting* GlobalSettings = GetDefault<UNeonGameplayGlobalGameSetting>();
	if (nullptr == GlobalSettings)
	{
		return false;
	}
	return GlobalSettings->bDebugNeonCharacterMovement;
}

bool UNeonGameplayGlobalGameSetting::IsEnableDebugNeonCharacter()
{
	const UNeonGameplayGlobalGameSetting* GlobalSettings = GetDefault<UNeonGameplayGlobalGameSetting>();
	if (nullptr == GlobalSettings)
	{
		return false;
	}
	return GlobalSettings->bDebugNeonCharacter;
}

bool UNeonGameplayGlobalGameSetting::IsEnableDebugNeonASC()
{
	const UNeonGameplayGlobalGameSetting* GlobalSettings = GetDefault<UNeonGameplayGlobalGameSetting>();
	if (nullptr == GlobalSettings)
	{
		return false;
	}
	return GlobalSettings->bDebugNeonASC;
}

#pragma endregion

// Misc
#pragma region Misc
const FGameplayTag& UNeonGameplayGlobalGameSetting::GetMessageTagAbilityCommandCenterRespawn()
{
	const UNeonGameplayGlobalGameSetting* GlobalSettings = GetDefault<UNeonGameplayGlobalGameSetting>();
	if (nullptr == GlobalSettings)
	{
		return FGameplayTag::EmptyTag;
	}
	return GlobalSettings->MessageTag_Ability_CommandCenterRespawn;
}
#pragma endregion