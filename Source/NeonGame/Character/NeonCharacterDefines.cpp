
#include "NeonCharacterDefines.h"
#include "CoreMinimal.h"

FNeonCharacterState& FNeonCharacterState::operator=(const FNeonCharacterState& Rhs)
{
	SetState(ENeonCharacterState::Walk, Rhs.bWalk);
	SetState(ENeonCharacterState::Run, Rhs.bRun);
	SetState(ENeonCharacterState::Sprint, Rhs.bSprint);
	SetState(ENeonCharacterState::Stand, Rhs.bStand);
	SetState(ENeonCharacterState::Jump, Rhs.bJump);
	SetState(ENeonCharacterState::Crouch, Rhs.bCrouch);
	SetState(ENeonCharacterState::Rolling, Rhs.bRolling);
	SetState(ENeonCharacterState::InAir, Rhs.bInAir);
	SetState(ENeonCharacterState::Dive, Rhs.bDive);
	SetState(ENeonCharacterState::Prone, Rhs.bProne);
	SetState(ENeonCharacterState::ObstacleCrossing, Rhs.bObstacleCrossing);

	SetState(ENeonCharacterState::HoldGun, Rhs.bHoldGun);
	SetState(ENeonCharacterState::GunFire, Rhs.bGunFire);
	SetState(ENeonCharacterState::GunReload, Rhs.bGunReload);
	SetState(ENeonCharacterState::GunADS, Rhs.bGunADS);
	SetState(ENeonCharacterState::RaiseGun, Rhs.bRaiseGun);
	SetState(ENeonCharacterState::ThrowingGrenade, Rhs.bThrowingGrenade);
	SetState(ENeonCharacterState::EmptyHand, Rhs.bEmptyHand);
	SetState(ENeonCharacterState::SkillADS, Rhs.bSkillADS);
	SetState(ENeonCharacterState::PreFire, Rhs.bPreFire);
	return *this;
}

void FNeonCharacterState::SetState(ENeonCharacterState NewState, bool bValue)
{
	if (bValue)
	{
		AddState(NewState);
	}
	else
	{
		RemoveState(NewState);
	}
}

void FNeonCharacterState::AddState(ENeonCharacterState NewState)
{
	StateMask |= (1ULL << static_cast<uint8>(NewState));
	bool bOldState = false;
	switch (NewState)
	{
	case ENeonCharacterState::Run:
		bOldState = bRun;
		bRun = true;
		break;
	case ENeonCharacterState::Sprint:
		bOldState = bSprint;
		bSprint = true;
		break;
	case ENeonCharacterState::Walk:
	case ENeonCharacterState::Stand:
		bOldState = bStand;
		bStand = true;
		bWalk = true;
		break;
	case ENeonCharacterState::Jump:
		bOldState = bJump;
		bJump = true;
		break;
	case ENeonCharacterState::Crouch:
		bOldState = bCrouch;
		bCrouch = true;
		break;
	case ENeonCharacterState::Rolling:
		bOldState = bRolling;
		bRolling = true;
		break;
	case ENeonCharacterState::InAir:
		bOldState = bInAir;
		bInAir = true;
		break;
	case ENeonCharacterState::Dive:
		bOldState = bDive;
		bDive = true;
		break;
	case ENeonCharacterState::Prone:
		bOldState = bProne;
		bProne = true;
		break;
	case ENeonCharacterState::ObstacleCrossing:
		bOldState = bObstacleCrossing;
		bObstacleCrossing = true;
		break;
	case ENeonCharacterState::HoldGun:
		bOldState = bHoldGun;
		bHoldGun = true;
		break;
	case ENeonCharacterState::GunFire:
		bOldState = bGunFire;
		bGunFire = true;
		break;
	case ENeonCharacterState::GunADS:
		bOldState = bGunADS;
		bGunADS = true;
		break;
	case ENeonCharacterState::GunReload:
		bOldState = bRun;
		bGunReload = true;
		break;
	case ENeonCharacterState::RaiseGun:
		bOldState = bRaiseGun;
		bRaiseGun = true;
		break;
	case ENeonCharacterState::ThrowingGrenade:
		bOldState = bThrowingGrenade;
		bThrowingGrenade = true;
		break;
	case ENeonCharacterState::EmptyHand:
		bOldState = bEmptyHand;
		bEmptyHand = true;
		break;
	case ENeonCharacterState::SkillADS:
		bOldState = bSkillADS;
		bSkillADS = true;
		break;
	case ENeonCharacterState::PreFire:
		bOldState = bPreFire;
		bPreFire = true;
		break;
	}
	if (!bOldState)
	{
		NeonCharacterStateChange.Broadcast(NewState, true);
	}
}

void FNeonCharacterState::RemoveState(ENeonCharacterState StateToRemove)
{
	StateMask &= ~(1ULL << static_cast<uint8>(StateToRemove));

	bool bOldState = true;
	switch (StateToRemove)
	{
	case ENeonCharacterState::Run:
		bOldState = bRun;
		bRun = false;
		break;
	case ENeonCharacterState::Sprint:
		bOldState = bSprint;
		bSprint = false;
		break;
	case ENeonCharacterState::Walk:
	case ENeonCharacterState::Stand:
		bOldState = bStand;
		bWalk = false;
		bStand = false;
		break;
	case ENeonCharacterState::Jump:
		bOldState = bJump;
		bJump = false;
		break;
	case ENeonCharacterState::Crouch:
		bOldState = bCrouch;
		bCrouch = false;
		break;
	case ENeonCharacterState::Rolling:
		bOldState = bRolling;
		bRolling = false;
		break;
	case ENeonCharacterState::InAir:
		bOldState = bInAir;
		bInAir = false;
		break;
	case ENeonCharacterState::Dive:
		bOldState = bDive;
		bDive = false;
		break;
	case ENeonCharacterState::Prone:
		bOldState = bProne;
		bProne = false;
		break;
	case ENeonCharacterState::ObstacleCrossing:
		bOldState = bObstacleCrossing;
		bObstacleCrossing = false;
		break;
	case ENeonCharacterState::HoldGun:
		bOldState = bHoldGun;
		bHoldGun = false;
		break;
	case ENeonCharacterState::GunFire:
		bOldState = bGunFire;
		bGunFire = false;
		break;
	case ENeonCharacterState::GunADS:
		bOldState = bGunADS;
		bGunADS = false;
		break;
	case ENeonCharacterState::GunReload:
		bOldState = bGunReload;
		bGunReload = false;
		break;
	case ENeonCharacterState::RaiseGun:
		bOldState = bRaiseGun;
		bRaiseGun = false;
		break;
	case ENeonCharacterState::ThrowingGrenade:
		bOldState = bThrowingGrenade;
		bThrowingGrenade = false;
		break;
	case ENeonCharacterState::EmptyHand:
		bOldState = bEmptyHand;
		bEmptyHand = false;
		break;
	case ENeonCharacterState::SkillADS:
		bOldState = bSkillADS;
		bSkillADS = false;
		break;
	case ENeonCharacterState::PreFire:
		bOldState = bPreFire;
		bPreFire = false;
		break;
	}
	if (bOldState)
	{
		NeonCharacterStateChange.Broadcast(StateToRemove, false);
	}
}


FString FNeonCharacterState::ToString() const
{
	return FString::Printf(TEXT("NeonCharacterState-->LocomotionState-->bWalk:%d, bRun:%d, bProne:%d, bSprint:%d, bSprint2Stand:%d, bInputReleaseSprint:%d, bStand:%d\n"
		"NeonCharacterState-->SpecialMotionState--bInAir:%d, bCrouch:%d, bObstacleCrossing:%d, bRolling:%d\n"
		"NeonCharacterState-->WeaponState-->bHoldGun:%d, bGunFire:%d, bGunADS:%d, bPreFire%d,bGunReload:%d, bRaiseGun:%d, bThrowingGrenade:%d\n"
		"NeonCharacterState-->SkillState-->bSkillADS:%d\n"
		"NeonCharacterState-->Dive-->bDive:%d, DiveStep:%d"
		),
		bWalk, bRun, bProne, bSprint, bSprint2Stand, bInputReleaseSprint, bStand,
		bInAir, bCrouch, bObstacleCrossing, bRolling,
		bHoldGun, bGunFire, bGunADS, bPreFire,bGunReload, bRaiseGun, bThrowingGrenade,
		bSkillADS,
		bDive, DiveStep
		);
}

FString FNeonCommonDamageConfig::ToString() const
{
	return FString::Printf(TEXT("AttackLevel:%d AttackImpulse:%.2f HitVal:%.2f SceneDestroyableDamage:%.2f SceneDestroyableLevel:%d SceneDestroyableMagnitude:%.2f OverrideSameTeamDamageMultiplier:%.2f DamageCauserType:%d"),
		AttackLevel,
		AttackImpulse,
		HitVal,
		SceneDestroyableDamage,
		SceneDestroyableLevel,
		SceneDestroyableMagnitude,
		OverrideSameTeamDamageMultiplier,
		DamageCauserType);
}

FString FDamageCauserExtendInfo::ToString() const
{
	return FString::Printf(TEXT("CauserOrigin:%s DamageRadius:%.2f AdditionalDamageTag:%s"),
		*CauserOrigin.ToString(),
		DamageRadius,
		*AdditionalDamageTag.ToString());
}

FString FNeonDamageContext::GetInstigatorInfo() const
{
	if (!Instigator.IsValid())
	{
		return TEXT("None(Invalid)");
	}
	if (!Instigator.Get())
	{
		return TEXT("None(Null)");
	}
	// 获取基本信息
	const FString& ActorName = Instigator->GetName();
	const FVector& Location = Instigator->GetActorLocation();
	const FRotator& Rotation = Instigator->GetActorRotation();

	// 格式化字符串
	const FString& InfoString = FString::Printf(TEXT("%s(Loc:%s Rot:%s)"), *ActorName, *Location.ToCompactString(), *Rotation.ToCompactString());

	return InfoString;
}

FString FNeonDamageContext::ToString() const
{
	return FString::Printf(TEXT("Damage:%.2f DamageTypeTag:%s Instigator:%s DamageCauser:%s DamageCausersAddtional:%s DamageHitResult:%s CommonDamageInfo:%s DamageCauserExtendInfo:%s"),
		Damage,
		*DamageTypeTag.ToString(),
		*GetInstigatorInfo(),
		DamageCauser.IsValid() ? *DamageCauser->GetName() : *FString("Null"),
		DamageCausersAddtional.IsValid() ? *DamageCausersAddtional->GetName() : *FString("Null"),
		*DamageHitResult.ToString(),
		*CommonDamageInfo.ToString(),
		*DamageCauserExtendInfo.ToString());
}

FString FBodypartDamageResult::ToString() const
{
	return FString::Printf(TEXT("BodypartName:%s SocketName:%s BodypartDamage:%.2f MainBodyDamage:%.2f BodyPartRemainHealth:%.2f WasFatal:%d DamageBlocked:%d MainPart:%d WeakPart:%d"),
		*BodypartName,
		*SocketName.ToString(),
		BodypartDamage,
		MainBodyDamage,
		BodyPartRemainHealth,
		bWasFatal,
		bDamageBlocked,
		IsMainPart,
		IsWeakPart);
}

FString FNeonDamageResult::ToString() const
{
	return FString::Printf(TEXT("ActualDamage:%.2f bWasFatal:%d bDamageBlocked:%d"),
		ActualDamage,
		bWasFatal,
		bDamageBlocked);
}

FString FLevelTrapInfo::ToString() const
{
	return FString::Printf(TEXT("Actor:%s, DTId:%d, Speed:%f, isBreakSprint:%d, TriggerTag_LevelTrap:%s, Locomotion_Environment_Tags:%s, CameraPostProcess_Tags:%s"),
		IsValid(Actor) ? *Actor->GetName() : TEXT("None"),
		DTId,
		Speed,
		isBreakSprint,
		*TriggerTag_LevelTrap.ToString(),
		*Locomotion_Environment_Tags.ToString(),
		*CameraPostProcess_Tags.ToString()
	);
}