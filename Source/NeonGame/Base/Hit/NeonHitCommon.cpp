// Fill out your copyright notice in the Description page of Project Settings.


#include "Base/Hit/NeonHitCommon.h"
#include "Base/Character/NeonCharacterBase.h"
#include "Base/Hit/NeonDismemberPart.h"
#include "Base/Hit/HitReactionComponent.h"
#include "RootMotion/VMM_Library.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraComponent.h"
#include "CollisionQueryParams.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Pawn.h"
#include "AkGameplayStatics.h"
#include "Tools/NeonDamageManagerSubsystem.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "AI/NeonAIBlueprintLibrary.h"
#include "AI/Character/NeonAICharacter.h"
#include "AI/Component/NeonAIInteractionTargetComponent.h"
#include "Animation/AnimInstance.h"
#include "Engine/NetDriver.h"
#include "Engine/NetConnection.h"
#include "Engine/PackageMapClient.h"
#include "Chooser/Public/IObjectChooser.h"
#include "Chooser/Public/ChooserFunctionLibrary.h"
#include "ObjectChooser_Asset.h"
#include "OutputStructColumn.h"
#include "Animation/AnimMontage.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/MessageDialog.h"
#include "Engine/Engine.h"
#include "DrawDebugHelpers.h"
#include "Animation/AnimMetaData.h"
#include "PhysicsEngine/BodyInstance.h"
#include "PhysicsEngine/PhysicsAsset.h"
#include "Misc/FileHelper.h"
#include "HAL/IConsoleManager.h"
#include "Components/PrimitiveComponent.h"
#include "Tools/NeonLogSetting.h"

//DEFINE_LOG_CATEGORY(LogNeonHitReaction);

#pragma region ConsoleVariable

static TAutoConsoleVariable<bool> CVarNeonAIDeathRagdollEnable(TEXT("Neon.AI.DeathRagdollEnable"),
	true,
	TEXT("Defines whether enable ragdoll for AI when death."));

static TAutoConsoleVariable<bool> CVarNeonDissolveDebugInfo(TEXT("Neo.CorpseDebug.Dissolve"),
	false,
	TEXT("Enable dissolve effect debug info (screen display)."));

static TAutoConsoleVariable<bool> CVarNeonRagdollPhysicsDebugInfo(TEXT("Neo.CorpseDebug.RagdollPhysics"),
	false,
	TEXT("Enable ragdoll physics debug info (screen display and debug shapes)."));

static TAutoConsoleVariable<bool> CVarNeonDeathImpulseDebugInfo(TEXT("Neo.CorpseDebug.DeathImpulse"),
	false,
	TEXT("Enable death impulse debug info (screen display and line visualization). Shows impulse force, target object name, mass, etc., and draws impulse force as lines with direction and magnitude."));

static TAutoConsoleVariable<float> CVarNeonDeathImpulseDrawScale(TEXT("Neo.CorpseDebug.DeathImpulse.DeathImpulseDrawScale"),
	1.0f,
	TEXT("Scale factor for death impulse debug draw line length. Line length = ImpulseMagnitude * Scale. Default: 100.0 (100 units impulse = 10000 cm line)."));

static TAutoConsoleVariable<bool> CVarNeonHitReactionAnimDebugInfo(TEXT("Neon.HitReaction.AnimDebug"),
	false,
	TEXT("Enable hit reaction animation debug info (screen display in editor only). Shows hit direction enum, monster name, and animation name."));
#pragma endregion

#pragma region HitSoundEffect
void FHitSoundEffectRuntimeInfo::Init(const FHitSoundEffectCofing& HitSoundEffectCofing)
{
	TriggerHitHealthPercentages = HitSoundEffectCofing.TriggerHitHealthPercentages;
	// 初始化已处理百分比数组
	ProcessedPercentages.Init(false, TriggerHitHealthPercentages.Num());

	// 确保百分比是从低到高排序的
	TriggerHitHealthPercentages.Sort([](const float A, const float B) {
		return A < B; // 升序排序
		});
}

void FHitSoundEffectRuntimeInfo::CheckAndPlayHitSound(const FHitSoundEffectCofing& HitSoundEffectCofing, float CurrentHealthPercent, float CurrentTime, AActor* Owner)
{
	if (nullptr == Owner || nullptr == HitSoundEffectCofing.HitAkEvent || TriggerHitHealthPercentages.Num() == 0 || CurrentTime - LastSoundPlayTime < HitSoundEffectCofing.SoundCooldown)
	{
		return;
	}

	if (TriggerHitHealthPercentages.Num() != ProcessedPercentages.Num())
		ProcessedPercentages.Init(false, TriggerHitHealthPercentages.Num());

	bool bShouldPlaySound = false;
	// 检查所有百分比点
	for (int32 i = 0; i < TriggerHitHealthPercentages.Num(); ++i)
	{
		if (ProcessedPercentages[i])
		{//更小的已经触发过了，没必要再触发高的
			break;
		}
		else if (CurrentHealthPercent <= TriggerHitHealthPercentages[i])
		{
			ProcessedPercentages[i] = true;
			bShouldPlaySound = true;
			break;
		}
	}

	// 如果需要播放音效且冷却时间已过
	if (bShouldPlaySound)
	{
		int32 HitSoundPlayingID = UAkGameplayStatics::PostEvent(
			HitSoundEffectCofing.HitAkEvent,
			Owner,
			0,
			FOnAkPostEventCallback(),
			true
		);
		LastSoundPlayTime = CurrentTime;
	}
}

void FHitSoundEffectRuntimeInfo::Reset()
{
	for (int32 i = 0; i < ProcessedPercentages.Num(); ++i)
	{
		ProcessedPercentages[i] = false;
	}
}
#pragma endregion

#pragma region RepDamageInfo

#pragma region Damage
void FRepDamageInfo::SetDamageType(ENeonDamageType InDamageType)
{
	DamageType = InDamageType;
}

ENeonDamageType FRepDamageInfo::GetDamageType() const
{
	return DamageType;
}

void FRepDamageInfo::SetDamageCauserType(ENeonDamageCauserType InDamageCauserType)
{
	DamageCauserType = InDamageCauserType;
}

ENeonDamageCauserType FRepDamageInfo::GetDamageCauserType() const
{
	return DamageCauserType;
}

void FRepDamageInfo::SetDamageInstigator(AActor* InDamageInstigator)
{
	DamageInstigator = InDamageInstigator;
}

AActor* FRepDamageInfo::GetDamageInstigator() const
{
	return DamageInstigator;
}

void FRepDamageInfo::SetDamageCauser(AActor* InDamageCauser)
{
	DamageCauser = InDamageCauser;
}

AActor* FRepDamageInfo::GetDamageCauser() const
{
	return DamageCauser;
}

void FRepDamageInfo::SetDamageOrigin(const FVector& InDamageOrigin)
{
	DamageOrigin = InDamageOrigin;
}

const FVector& FRepDamageInfo::GetDamageOrigin() const
{
	return DamageOrigin;
}

void FRepDamageInfo::SetHitLocation(const FVector& InHitLocation)
{
	HitLocation = InHitLocation;
}

const FVector& FRepDamageInfo::GetHitLocation() const
{
	return HitLocation;
}

void FRepDamageInfo::SetImpactNormal(const FVector& InImpactNormal)
{
	ImpactNormal = InImpactNormal;
}

const FVector& FRepDamageInfo::GetImpactNormal() const
{
	return ImpactNormal;
}

void FRepDamageInfo::SetHitImpulse(float InHitImpulse)
{
	HitImpulse = InHitImpulse;
}

float FRepDamageInfo::GetHitImpulse() const
{
	return HitImpulse;
}

void FRepDamageInfo::SetAttackLevel(int32 InAttackLevel)
{
	AttackLevel = InAttackLevel;
}

int32 FRepDamageInfo::GetAttackLevel() const
{
	return AttackLevel;
}

void FRepDamageInfo::SetDamage(float InDamage)
{
	Damage = InDamage;
}

float FRepDamageInfo::GetDamage() const
{
	return Damage;
}

void FRepDamageInfo::SetHitVal(float InHitVal)
{
	HitVal = InHitVal;
}

float FRepDamageInfo::GetHitVal() const
{
	return HitVal;
}

void FRepDamageInfo::SetDamageTypeTag(FGameplayTag InDamageTypeTag)
{
	DamageTypeTag = InDamageTypeTag;
}

FGameplayTag FRepDamageInfo::GetDamageTypeTag() const
{
	return DamageTypeTag;
}

void FRepDamageInfo::SetHitSocketName(const FName& SocketName)
{
	HitSocketName = SocketName;
}

const FName& FRepDamageInfo::GetHitSocketName() const
{
	return HitSocketName;
}

#pragma endregion

#pragma region Death
void FRepDamageInfo::SetAlreadyDead(bool InIsAlreadyDead)
{
	if (InIsAlreadyDead)
	{
		DamageFlags |= (1 << 0);
	}
	else
	{
		DamageFlags &= ~(1 << 0);
	}
}

bool FRepDamageInfo::IsAlreadyDead() const
{
	return (DamageFlags & (1 << 0)) != 0;
}

void FRepDamageInfo::SetFatalDamage(bool InIsFatalDamage)
{
	if (InIsFatalDamage)
	{
		DamageFlags |= (1 << 1);
	}
	else
	{
		DamageFlags &= ~(1 << 1);
	}
}

bool FRepDamageInfo::IsFatalDamage() const
{
	return (DamageFlags & (1 << 1)) != 0;
}

void FRepDamageInfo::SetTriggerSpecialDeathEffect(bool IsTrigger)
{
	if (IsTrigger)
	{
		DamageFlags |= (1 << 2);
	}
	else
	{
		DamageFlags &= ~(1 << 2);
	}
}

bool FRepDamageInfo::IsTriggerSpecialDeathEffect() const
{
	return (DamageFlags & (1 << 2)) != 0;
}

void FRepDamageInfo::SetBlockGeneralDeathAppearance(bool InIsBlockGeneralDeathAppearance)
{
	bBlockGeneralDeathAppearance = InIsBlockGeneralDeathAppearance;
}

bool FRepDamageInfo::IsBlockGeneralDeathAppearance() const
{
	return bBlockGeneralDeathAppearance;
}

void FRepDamageInfo::SetSpecialDeathEffectType(EHitReactionEffectType InSpecialDeathEffectType)
{
	SpecialDeathEffectType = InSpecialDeathEffectType;
}

EHitReactionEffectType FRepDamageInfo::GetSpecialDeathEffectType() const
{
	return SpecialDeathEffectType;
}

#pragma endregion

#pragma region BitOp
void FRepDamageInfo::SetBitIndex(int64& Storage, int32 BitIndex)
{
	if (BitIndex >= 0 && BitIndex < 64)
	{
		Storage |= (1LL << BitIndex);
	}
	else
	{
		NEON_UE_LOG(nullptr, LogNeonHitReaction, Error, TEXT("FRepDamageInfo failed, BoneIndex %d is out of range (0-63)"), BitIndex);
	}
}

// 清除位数组索引位
void FRepDamageInfo::ClearBitIndex(int64& Storage, int32 BitIndex)
{
	if (BitIndex >= 0 && BitIndex < 64)
	{
		Storage &= ~(1LL << BitIndex);
	}
}

// 检查骨骼索引位是否设置
bool FRepDamageInfo::HasBitIndex(const int64& Storage, int32 BitIndex) const
{
	if (BitIndex >= 0 && BitIndex < 64)
	{
		return (Storage & (1LL << BitIndex)) != 0;
	}
	return false;
}

// 获取所有设置的骨骼索引
TArray<int32> FRepDamageInfo::GetBitIndexes(const int64& Storage) const
{
	TArray<int32> Result;
	for (int32 i = 0; i < 64; ++i)
	{
		if (HasBitIndex(Storage, i))
		{
			Result.Add(i);
		}
	}
	return Result;
}

#pragma endregion

#pragma region HitBone
void FRepDamageInfo::SetBoneIndex(ENeonDamageBoneType DamageBoneType, int32 BoneIndex)
{
	switch (DamageBoneType)
	{
	case ENeonDamageBoneType::HitBone:
		SetBitIndex(HitBoneIndexs, BoneIndex);
		break;
	case ENeonDamageBoneType::DismemberedBone:
		SetBitIndex(DismemberedBoneIndexs, BoneIndex);
		break;
	case ENeonDamageBoneType::DestoriedBone:
		SetBitIndex(DestoriedBoneIndexs, BoneIndex);
		break;
	default:
		break;
	}
}

// 清除某种类型的骨骼索引
void FRepDamageInfo::ClearBoneIndex(ENeonDamageBoneType DamageBoneType, int32 BoneIndex)
{
	switch (DamageBoneType)
	{
	case ENeonDamageBoneType::HitBone:
		ClearBitIndex(HitBoneIndexs, BoneIndex);
		break;
	case ENeonDamageBoneType::DismemberedBone:
		ClearBitIndex(DismemberedBoneIndexs, BoneIndex);
		break;
	case ENeonDamageBoneType::DestoriedBone:
		ClearBitIndex(DestoriedBoneIndexs, BoneIndex);
		break;
	default:
		break;
	}
}

// 检查是否包含某种骨骼索引
bool FRepDamageInfo::HasBoneIndex(ENeonDamageBoneType DamageBoneType, int32 BoneIndex) const
{
	switch (DamageBoneType)
	{
	case ENeonDamageBoneType::HitBone:
		return HasBitIndex(HitBoneIndexs, BoneIndex);
		break;
	case ENeonDamageBoneType::DismemberedBone:
		return HasBitIndex(DismemberedBoneIndexs, BoneIndex);
		break;
	case ENeonDamageBoneType::DestoriedBone:
		return HasBitIndex(DestoriedBoneIndexs, BoneIndex);
		break;
	default:
		break;
	}
	return false;
}

// 获取某种类型的骨骼索引
TArray<int32> FRepDamageInfo::GetBoneIndexes(ENeonDamageBoneType DamageBoneType) const
{
	switch (DamageBoneType)
	{
	case ENeonDamageBoneType::HitBone:
		return GetBitIndexes(HitBoneIndexs);
		break;
	case ENeonDamageBoneType::DismemberedBone:
		return GetBitIndexes(DismemberedBoneIndexs);
		break;
	case ENeonDamageBoneType::DestoriedBone:
		return GetBitIndexes(DestoriedBoneIndexs);
		break;
	default:
		break;
	}
	return TArray<int32>();
}

void FRepDamageInfo::SetDismemberedBoneIndex(uint32 BoneIndex)
{
	SetBoneIndex(ENeonDamageBoneType::DismemberedBone, BoneIndex);
}

void FRepDamageInfo::SetDestoriedBoneIndex(uint32 BoneIndex)
{
	SetBoneIndex(ENeonDamageBoneType::DestoriedBone, BoneIndex);
}
#pragma endregion

#pragma region HitAnim
int32 FRepDamageInfo::GetRandomAnimIndexFromAnimPack() const
{
	return (HitAnimPack & RANDOM_ANIM_INDEX_MASK) >> RANDOM_ANIM_INDEX_SHIFT;
}

EHitAnimDirection FRepDamageInfo::GetHitDirectionFromAnimPack() const
{
	int32 DirectionValue = (HitAnimPack & HITDIRECTION_MASK) >> HITDIRECTION_SHITF;
	return static_cast<EHitAnimDirection>(DirectionValue);
}

int32 FRepDamageInfo::GetAnimBoneIndexFromAnimPack() const
{
	return (HitAnimPack & HITBONE_INDEX_MASK) >> HITBONE_INDEX_SHIFT;
}

int32 FRepDamageInfo::GetHitLevelFromAnimPack() const
{
	return (HitAnimPack & HITLEVEL_MASK) >> HITLEVEL_SHIFT;
}

void FRepDamageInfo::MakeHitAnimPack(int32 RandomAnimIndex, EHitAnimDirection HitAnimDirection, int32 ReactionAnimBoneIndex, int32 HitLevel)
{
	HitAnimPack = FRepDamageInfo::MakeHitAnimPackImpl(RandomAnimIndex, HitAnimDirection, ReactionAnimBoneIndex, HitLevel);
}

int32 FRepDamageInfo::MakeHitAnimPackImpl(int32 RandomAnimIndex, EHitAnimDirection HitAnimDirection, int32 ReactionAnimBoneIndex, int32 HitLevel)
{
	RandomAnimIndex = RandomAnimIndex & 0xF;                            // 4 bits
	int32 DirectionValue = static_cast<int32>(HitAnimDirection) & 0xF;  // 转换为int并确保 4 bits
	ReactionAnimBoneIndex = ReactionAnimBoneIndex & 0xF;                // 4 bits
	HitLevel = HitLevel & 0xF;                                          // 4 bits
	return (RandomAnimIndex << FRepDamageInfo::RANDOM_ANIM_INDEX_SHIFT) | (DirectionValue << FRepDamageInfo::HITDIRECTION_SHITF) |
		(ReactionAnimBoneIndex << FRepDamageInfo::HITBONE_INDEX_SHIFT) | (HitLevel << FRepDamageInfo::HITLEVEL_SHIFT);
}

void FRepDamageInfo::HitAnimPackReset()
{
	HitAnimPack = -1;
}

bool FRepDamageInfo::IsHitAnimPackValid() const
{
	return HitAnimPack != -1;
}

void FRepDamageInfo::SetHitAnimPack(int32 InHitAnimPack)
{
	HitAnimPack = InHitAnimPack;
}

void FRepDamageInfo::SetCHTData(
	UHitReactionDataAsset* InHitReactionData,
	int32 InResultIndex,
	float InPlayRate,
	bool InServerInclude)
{
	// Validate parameters (learned from VMM_Locomotion)
	if (!InHitReactionData)
	{
		NEON_UE_LOG(nullptr, LogNeonHitReaction, Error, TEXT("[DamageReaction-CHT] SetCHTData: InHitReactionData is null!"));
		return;
	}

	// Validate PlayRate range
	if (InPlayRate <= 0.0f || InPlayRate > 10.0f)
	{
		NEON_UE_LOG(nullptr, LogNeonHitReaction, Warning, TEXT("[DamageReaction-CHT] SetCHTData: Invalid PlayRate %.2f, clamping to [0.1, 10.0]"), InPlayRate);
		InPlayRate = FMath::Clamp(InPlayRate, 0.1f, 10.0f);
	}

	// Set reconstruction data
	HitReactionDataRef = InHitReactionData;
	CHTResultIndex = InResultIndex;  // CHT evaluation result index

	// Conditional replication optimization (learned from VMM_Locomotion)
	// Only set flag when PlayRate is non-default, client decides whether to use transmitted value
	const bool bNonDefaultPlayRate = !FMath::IsNearlyEqual(InPlayRate, 1.0f, 0.01f);
	SetCHTFlag(static_cast<uint8>(ECHTFlagBit::HasNonDefaultPlayRate), bNonDefaultPlayRate);
	CHTPlayRateValue = InPlayRate;  // Always assign, but client uses flag to decide

	// Set ServerInclude flag
	SetCHTFlag(static_cast<uint8>(ECHTFlagBit::ServerInclude), InServerInclude);
}

void FRepDamageInfo::SetCHTMontageForClient(UAnimMontage* InMontage)
{
	CHTSelectedMontage = InMontage;
}

void FRepDamageInfo::ResetCHTData()
{
	CHTSelectedMontage = nullptr;
	HitReactionDataRef = nullptr;
	CHTResultIndex = 0;
	CHTFlags = 0;
	CHTPlayRateValue = 1.0f;
}

float FRepDamageInfo::GetCHTPlayRate() const
{
	return GetCHTFlag(static_cast<uint8>(ECHTFlagBit::HasNonDefaultPlayRate)) ? CHTPlayRateValue : 1.0f;
}

bool FRepDamageInfo::IsCHTServerInclude() const
{
	return GetCHTFlag(static_cast<uint8>(ECHTFlagBit::ServerInclude));
}

void FRepDamageInfo::SetCHTFlag(uint8 BitIndex, bool Value)
{
	if (Value)
	{
		CHTFlags |= (1 << BitIndex);
	}
	else
	{
		CHTFlags &= ~(1 << BitIndex);
	}
}

bool FRepDamageInfo::GetCHTFlag(uint8 BitIndex) const
{
	return (CHTFlags & (1 << BitIndex)) != 0;
}
#pragma endregion

FString FRepDamageInfo::GetInstigatorInfo() const
{
	if (!IsValid(DamageInstigator))
	{
		return TEXT("None(Invalid)");
	}
	if (!DamageInstigator)
	{
		return TEXT("None(Null)");
	}
	// 获取基本信息
	const FString& ActorName = DamageInstigator->GetName();
	const FVector& Location = DamageInstigator->GetActorLocation();
	const FRotator& Rotation = DamageInstigator->GetActorRotation();

	// 格式化字符串
	const FString& InfoString = FString::Printf(TEXT("%s(Loc:%s Rot:%s)"), *ActorName, *Location.ToCompactString(), *Rotation.ToCompactString());

	return InfoString;
}

FString FRepDamageInfo::ToString() const
{
	return FString::Printf(TEXT("DamageType:%d DamageInstigator:%s DamageOrigin:%s HitLocation:%s ImpactNormal:%s HitImpulse:%.2f DamageFlags:%d HitAnimPack:%d HitBoneIndexs:%ld DismemberedBoneIndexs:%ld DestoriedBoneIndexs:%ld HitVal:%.2f AttackLevel:%d Damage:%.2f IsAlreadyDead:%d IsFatalDamage:%d IsTriggerSpecialDeathEffect:%d"),
		DamageType,
		*GetInstigatorInfo(),
		*DamageOrigin.ToString(),
		*HitLocation.ToString(),
		*ImpactNormal.ToString(),
		HitImpulse,
		DamageFlags,
		HitAnimPack,
		HitBoneIndexs,
		DismemberedBoneIndexs,
		DestoriedBoneIndexs,
		HitVal,
		AttackLevel,
		Damage,
		IsAlreadyDead(),
		IsFatalDamage(),
		IsTriggerSpecialDeathEffect());
}
#pragma endregion

// float FBodyPartRuntimeInfo::GetDamageMultip() const
// {
// 	return DamageMultip;
// }
// 
// int32 FBodyPartRuntimeInfo::GetArmorLevel() const
// {
// 	return ArmorLevel;
// }



// ========== FDeathRagdollTickState 方法实现 ========== Start

#pragma region FDeathRagdollTickState

void FDeathRagdollTickState::Reset()
{
	DissolveDelayStartTime = -1.0f;
	DissolveDelayDuration = 0.0f;
	DisablePhysicsStartTime = -1.0f;
	DisablePhysicsDuration = 0.0f;
	StopCCDStartTime = -1.0f;
	StopCCDDuration = 0.0f;
	PauseAnimStartTime = -1.0f;
	PauseAnimDuration = 0.0f;
	bApplyImpulseNextTick = false;
	PendingImpulse = FVector::ZeroVector;
	PendingBoneName = NAME_None;
	PendingVelChange = false;
}

void FDeathRagdollTickState::SetDissolveDelay(float CurrentTime, float Duration)
{
	DissolveDelayStartTime = CurrentTime;
	DissolveDelayDuration = Duration;
}

void FDeathRagdollTickState::ClearDissolveDelay()
{
	DissolveDelayStartTime = -1.0f;
	DissolveDelayDuration = 0.0f;
}

bool FDeathRagdollTickState::IsDissolveDelaySet() const
{
	return DissolveDelayStartTime >= 0.0f && DissolveDelayDuration > 0.0f;
}

void FDeathRagdollTickState::SetDisablePhysicsDelay(float CurrentTime, float Duration)
{
	DisablePhysicsStartTime = CurrentTime;
	DisablePhysicsDuration = Duration;
}

void FDeathRagdollTickState::ClearDisablePhysicsDelay()
{
	DisablePhysicsStartTime = -1.0f;
	DisablePhysicsDuration = 0.0f;
}

bool FDeathRagdollTickState::IsDisablePhysicsDelaySet() const
{
	return DisablePhysicsStartTime >= 0.0f && DisablePhysicsDuration > 0.0f;
}

void FDeathRagdollTickState::SetStopCCDDelay(float CurrentTime, float Duration)
{
	StopCCDStartTime = CurrentTime;
	StopCCDDuration = Duration;
}

void FDeathRagdollTickState::ClearStopCCDDelay()
{
	StopCCDStartTime = -1.0f;
	StopCCDDuration = 0.0f;
}

bool FDeathRagdollTickState::IsStopCCDDelaySet() const
{
	return StopCCDStartTime >= 0.0f && StopCCDDuration > 0.0f;
}

void FDeathRagdollTickState::SetPauseAnimDelay(float CurrentTime, float Duration)
{
	PauseAnimStartTime = CurrentTime;
	PauseAnimDuration = Duration;
}

void FDeathRagdollTickState::ClearPauseAnimDelay()
{
	PauseAnimStartTime = -1.0f;
	PauseAnimDuration = 0.0f;
}

bool FDeathRagdollTickState::IsPauseAnimDelaySet() const
{
	return PauseAnimStartTime >= 0.0f && PauseAnimDuration > 0.0f;
}

void FDeathRagdollTickState::SetApplyImpulseNextTick(const FVector& Impulse, const FName& BoneName, bool bVelChange)
{
	bApplyImpulseNextTick = true;
	PendingImpulse = Impulse;
	PendingBoneName = BoneName;
	PendingVelChange = bVelChange;
}

void FDeathRagdollTickState::ClearApplyImpulseNextTick()
{
	bApplyImpulseNextTick = false;
	PendingImpulse = FVector::ZeroVector;
	PendingBoneName = NAME_None;
	PendingVelChange = false;
}

bool FDeathRagdollTickState::IsApplyImpulseNextTickSet() const
{
	return bApplyImpulseNextTick;
}

#pragma endregion

// ========== FDeathRagdollTickState 方法实现 ========== End

#pragma region BodyPartRuntimeInfo

const FBodyPartHitInfo* FBodyPartRuntimeInfo::GetBodyPartHitInfo(UHitReactionDataAsset* HitReactionData) const
{
	if (HitReactionData)
	{
#if HIT_WITH_NEW_PLAN == 0
		if (CombinationBodyPartIndex >= 0 && CombinationBodyPartIndex < HitReactionData->CombinationBodyParts.Num())
			return &HitReactionData->CombinationBodyParts[CombinationBodyPartIndex].HitInfo;

		if (SeparateBodyPartIndex >= 0 && SeparateBodyPartIndex < HitReactionData->SeparateBodyParts.Num())
			return &HitReactionData->SeparateBodyParts[SeparateBodyPartIndex].HitInfo;
#else
		if(BodyPartIndex >= 0 && BodyPartIndex < HitReactionData->CombinationBodyParts.Num())
			return &HitReactionData->CombinationBodyParts[BodyPartIndex].HitInfo;
#endif
	}
	return nullptr;
}

FName FBodyPartRuntimeInfo::GetActualDismemberBone(UHitReactionDataAsset* HitReactionData)
{
#if HIT_WITH_NEW_PLAN == 0
	if (HitReactionData)
	{
		if (CombinationBodyPartIndex >= 0 && CombinationBodyPartIndex < HitReactionData->CombinationBodyParts.Num())
		{
			const FDismemberPartInfo& DismemberPartInfo = HitReactionData->CombinationBodyParts[CombinationBodyPartIndex].HitInfo.DismemberPartInfo;
			if (DismemberPartInfo.DismemberSocketName.IsNone())
			{
				return HitReactionData->CombinationBodyParts[CombinationBodyPartIndex].CombinedSocketNames[0];
			}
			else 
			{
				return DismemberPartInfo.DismemberSocketName;
			}
		}
		if (SeparateBodyPartIndex >= 0 && SeparateBodyPartIndex < HitReactionData->SeparateBodyParts.Num())
		{
			const FDismemberPartInfo& DismemberPartInfo = HitReactionData->SeparateBodyParts[SeparateBodyPartIndex].HitInfo.DismemberPartInfo;
			if (!DismemberPartInfo.DismemberSocketName.IsNone())
				return DismemberPartInfo.DismemberSocketName;
		}
	}
	return SocketName;
#else
	if (HitReactionData && BodyPartIndex >= 0 && BodyPartIndex < HitReactionData->CombinationBodyParts.Num())
	{
		const FDismemberPartInfo& DismemberPartInfo = HitReactionData->CombinationBodyParts[BodyPartIndex].HitInfo.DismemberPartInfo;

		if (!DismemberPartInfo.DismemberSocketName.IsNone())
		{
			return DismemberPartInfo.DismemberSocketName;
		}
		else if(HitReactionData->CombinationBodyParts[BodyPartIndex].CombinedSocketNames.Num() > 0)
		{
			return HitReactionData->CombinationBodyParts[BodyPartIndex].CombinedSocketNames[0];
		}
	}
	return FName("None");
#endif
}

TArray<FName> FBodyPartRuntimeInfo::GetActuralHiddenBonesFromDestory(UHitReactionDataAsset* HitReactionData)
{
	TArray<FName> ResultBones;
#if HIT_WITH_NEW_PLAN == 0
	if (HitReactionData)
	{
		if (CombinationBodyPartIndex >= 0 && CombinationBodyPartIndex < HitReactionData->CombinationBodyParts.Num())
		{
			const FDestoriedPartInfo& DestoriedPartInfo = HitReactionData->CombinationBodyParts[CombinationBodyPartIndex].HitInfo.DestoriedPartInfo;
			if (DestoriedPartInfo.HideDestoriedBodyPartInfo.HideBoneNames.Num() > 0)
			{
				return DestoriedPartInfo.HideDestoriedBodyPartInfo.HideBoneNames;
			}
			else
			{
				ResultBones.Add(HitReactionData->CombinationBodyParts[CombinationBodyPartIndex].CombinedSocketNames[0]);
				return ResultBones;
			}
		}
		if (SeparateBodyPartIndex >= 0 && SeparateBodyPartIndex < HitReactionData->SeparateBodyParts.Num())
		{
			const FDestoriedPartInfo& DestoriedPartInfo = HitReactionData->SeparateBodyParts[SeparateBodyPartIndex].HitInfo.DestoriedPartInfo;
			if (DestoriedPartInfo.HideDestoriedBodyPartInfo.HideBoneNames.Num() > 0)
			{
				return DestoriedPartInfo.HideDestoriedBodyPartInfo.HideBoneNames;
			}
			else
			{
				ResultBones.Add(SocketName);
				return ResultBones;
			}
		}
	}

	ResultBones.Add(SocketName);
#else
	if (HitReactionData && BodyPartIndex >= 0 && BodyPartIndex < HitReactionData->CombinationBodyParts.Num())
	{
		const FDestoriedPartInfo& DestoriedPartInfo = HitReactionData->CombinationBodyParts[BodyPartIndex].HitInfo.DestoriedPartInfo;
		if (DestoriedPartInfo.HideDestoriedBodyPartInfo.HideBoneNames.Num() > 0)
		{
			return DestoriedPartInfo.HideDestoriedBodyPartInfo.HideBoneNames;
		}
		else if(HitReactionData->CombinationBodyParts[BodyPartIndex].CombinedSocketNames.Num() > 0)
		{
			ResultBones.Add(HitReactionData->CombinationBodyParts[BodyPartIndex].CombinedSocketNames[0]);
			return ResultBones;
		}
	}
#endif
	return ResultBones;
}

TArray<FName> FBodyPartRuntimeInfo::GetAssociatedSocketNames(UHitReactionDataAsset* HitReactionData) const
{
	TArray<FName> ResultBones;
#if HIT_WITH_NEW_PLAN == 0
	if (HitReactionData)
	{
		if (CombinationBodyPartIndex >= 0 && CombinationBodyPartIndex < HitReactionData->CombinationBodyParts.Num())
		{
			return HitReactionData->CombinationBodyParts[CombinationBodyPartIndex].CombinedSocketNames;
		}
		if (SeparateBodyPartIndex >= 0 && SeparateBodyPartIndex < HitReactionData->SeparateBodyParts.Num())
		{
			ResultBones.Add(SocketName);
			return ResultBones;
		}
	}
	ResultBones.Add(SocketName);
#else
	if (HitReactionData && BodyPartIndex >= 0 && BodyPartIndex < HitReactionData->CombinationBodyParts.Num())
	{
		return HitReactionData->CombinationBodyParts[BodyPartIndex].CombinedSocketNames;
	}
#endif
	return ResultBones;
}

void FBodyPartRuntimeInfo::PlayTargetTypeEffect(const UObject* WorldContextObject, UHitReactionDataAsset* HitReactionData, EHitReactionEffectType TargetEffectType, const FVector& Location, const FRotator& Rotation)
{
	if (WorldContextObject == nullptr || HitReactionData == nullptr)
		return;

#if HIT_WITH_NEW_PLAN == 0
	if (CombinationBodyPartIndex >= 0 && CombinationBodyPartIndex < HitReactionData->CombinationBodyParts.Num())
	{// 看一下组合部位中是否有重载特效
		const FBodyPartHitInfo& BodyPartHitInfo = HitReactionData->CombinationBodyParts[CombinationBodyPartIndex].HitInfo;
		const FHitReactionEffects& HitReactionEffects = BodyPartHitInfo.OverrideHitReactionEffects;
		if (BodyPartHitInfo.bOverrideHitReactionEffect)
		{
			if (const FHitReactionEffectInfo* pHitReactionEffectInfo = BodyPartHitInfo.OverrideHitReactionEffects.HitReactionEffectInfos.FindByKey(TargetEffectType))
			{
				UNeonHitCommon::PlayEffectAtLocation(WorldContextObject, *pHitReactionEffectInfo, Location, Rotation);
				return;
			}
		}
	}
	if (SeparateBodyPartIndex >= 0 && SeparateBodyPartIndex < HitReactionData->SeparateBodyParts.Num())
	{// 看一下单独部位配置中是否有重载此特效
		const FBodyPartHitInfo& BodyPartHitInfo = HitReactionData->SeparateBodyParts[SeparateBodyPartIndex].HitInfo;
		const FHitReactionEffects& HitReactionEffects = BodyPartHitInfo.OverrideHitReactionEffects;
		if (BodyPartHitInfo.bOverrideHitReactionEffect)
		{
			if (const FHitReactionEffectInfo* pHitReactionEffectInfo = BodyPartHitInfo.OverrideHitReactionEffects.HitReactionEffectInfos.FindByKey(TargetEffectType))
			{
				UNeonHitCommon::PlayEffectAtLocation(WorldContextObject, *pHitReactionEffectInfo, Location, Rotation);
				return;
			}
			
		}
	}
#else
	if (BodyPartIndex >= 0 && BodyPartIndex < HitReactionData->CombinationBodyParts.Num())
	{// 看一下组合部位中是否有重载特效
		const FBodyPartHitInfo& BodyPartHitInfo = HitReactionData->CombinationBodyParts[BodyPartIndex].HitInfo;
		const FHitReactionEffects& HitReactionEffects = BodyPartHitInfo.OverrideHitReactionEffects;
		if (BodyPartHitInfo.bOverrideHitReactionEffect)
		{
			if (const FHitReactionEffectInfo* pHitReactionEffectInfo = BodyPartHitInfo.OverrideHitReactionEffects.HitReactionEffectInfos.FindByKey(TargetEffectType))
			{
				UNeonHitCommon::PlayEffectAtLocation(WorldContextObject, *pHitReactionEffectInfo, Location, Rotation);
				return;
			}
		}
	}
#endif
	const FHitReactionEffects& HitReactionEffects = HitReactionData->GlobalDefaultInfo.DefaultHitEffects;
	if (const FHitReactionEffectInfo* pHitReactionEffectInfo = HitReactionEffects.HitReactionEffectInfos.FindByKey(TargetEffectType))
	{// 读取默认配置中的特效
		UNeonHitCommon::PlayEffectAtLocation(WorldContextObject, *pHitReactionEffectInfo, Location, Rotation);
		return;
	}
}

void FBodyPartRuntimeInfo::PlayTargetTypeEffect(const UObject* WorldContextObject, UHitReactionDataAsset* HitReactionData, EHitReactionEffectType TargetEffectType, USceneComponent* AttachToComponent, const FName& AttachPointName, EAttachLocation::Type LocationType, const FVector& Location, const FRotator& Rotation /*= FRotator::ZeroRotator*/)
{
	if (WorldContextObject == nullptr || HitReactionData == nullptr || AttachToComponent == nullptr)
		return;
#if HIT_WITH_NEW_PLAN == 0
	if (CombinationBodyPartIndex >= 0 && CombinationBodyPartIndex < HitReactionData->CombinationBodyParts.Num())
	{// 看一下组合部位中是否有重载特效
		const FBodyPartHitInfo& BodyPartHitInfo = HitReactionData->CombinationBodyParts[CombinationBodyPartIndex].HitInfo;
		const FHitReactionEffects& HitReactionEffects = BodyPartHitInfo.OverrideHitReactionEffects;
		if (BodyPartHitInfo.bOverrideHitReactionEffect)
		{
			if (const FHitReactionEffectInfo* pHitReactionEffectInfo = BodyPartHitInfo.OverrideHitReactionEffects.HitReactionEffectInfos.FindByKey(TargetEffectType))
			{
				UNeonHitCommon::PlayEffectAttached(WorldContextObject, *pHitReactionEffectInfo, AttachToComponent, AttachPointName, LocationType, Location, Rotation);
				return;
			}
		}
	}
	if (SeparateBodyPartIndex >= 0 && SeparateBodyPartIndex < HitReactionData->SeparateBodyParts.Num())
	{// 看一下单独部位配置中是否有重载此特效
		const FBodyPartHitInfo& BodyPartHitInfo = HitReactionData->SeparateBodyParts[SeparateBodyPartIndex].HitInfo;
		const FHitReactionEffects& HitReactionEffects = BodyPartHitInfo.OverrideHitReactionEffects;
		if (BodyPartHitInfo.bOverrideHitReactionEffect)
		{
			if (const FHitReactionEffectInfo* pHitReactionEffectInfo = BodyPartHitInfo.OverrideHitReactionEffects.HitReactionEffectInfos.FindByKey(TargetEffectType))
			{
				UNeonHitCommon::PlayEffectAttached(WorldContextObject, *pHitReactionEffectInfo, AttachToComponent, AttachPointName, LocationType, Location, Rotation);
				return;
			}

		}
	}
#else
	if (BodyPartIndex >= 0 && BodyPartIndex < HitReactionData->CombinationBodyParts.Num())
	{// 看一下组合部位中是否有重载特效
		const FBodyPartHitInfo& BodyPartHitInfo = HitReactionData->CombinationBodyParts[BodyPartIndex].HitInfo;
		const FHitReactionEffects& HitReactionEffects = BodyPartHitInfo.OverrideHitReactionEffects;
		if (BodyPartHitInfo.bOverrideHitReactionEffect)
		{
			if (const FHitReactionEffectInfo* pHitReactionEffectInfo = BodyPartHitInfo.OverrideHitReactionEffects.HitReactionEffectInfos.FindByKey(TargetEffectType))
			{
				UNeonHitCommon::PlayEffectAttached(WorldContextObject, *pHitReactionEffectInfo, AttachToComponent, AttachPointName, LocationType, Location, Rotation);
				return;
			}
		}
	}
#endif
	const FHitReactionEffects& HitReactionEffects = HitReactionData->GlobalDefaultInfo.DefaultHitEffects;
	if (const FHitReactionEffectInfo* pHitReactionEffectInfo = HitReactionEffects.HitReactionEffectInfos.FindByKey(TargetEffectType))
	{// 读取默认配置中的特效
		UNeonHitCommon::PlayEffectAttached(WorldContextObject, *pHitReactionEffectInfo, AttachToComponent, AttachPointName, LocationType, Location, Rotation);
		return;
	}
}

void FBodyPartRuntimeInfo::PlayTargetTypeDecal(const UObject* WorldContextObject, UHitReactionDataAsset* HitReactionData, EHitReactionDecalType TargetDecalType, USceneComponent* AttachToComponent, const FName& AttachPointName, EAttachLocation::Type LocationType, const FVector& Location, const FRotator& Rotation, float LifeSpan)
{
	if (WorldContextObject == nullptr || HitReactionData == nullptr || AttachToComponent == nullptr)
		return;
#if HIT_WITH_NEW_PLAN == 0
	if (CombinationBodyPartIndex >= 0 && CombinationBodyPartIndex < HitReactionData->CombinationBodyParts.Num())
	{// 看一下组合部位中是否有重载特效
		const FBodyPartHitInfo& BodyPartHitInfo = HitReactionData->CombinationBodyParts[CombinationBodyPartIndex].HitInfo;
		const FHitReactionEffects& HitReactionEffects = BodyPartHitInfo.OverrideHitReactionEffects;
		if (BodyPartHitInfo.bOverrideHitReactionEffect)
		{
			if (const FHitReactionDecalInfo* pHitReactionDecalInfo = BodyPartHitInfo.OverrideHitReactionEffects.HitReactionDecalInfos.FindByKey(TargetDecalType))
			{
				UNeonHitCommon::PlayDecalAttached(WorldContextObject, *pHitReactionDecalInfo, AttachToComponent, AttachPointName, LocationType, Location, Rotation);
				return;
			}
		}
	}
	if (SeparateBodyPartIndex >= 0 && SeparateBodyPartIndex < HitReactionData->SeparateBodyParts.Num())
	{// 看一下单独部位配置中是否有重载此特效
		const FBodyPartHitInfo& BodyPartHitInfo = HitReactionData->SeparateBodyParts[SeparateBodyPartIndex].HitInfo;
		const FHitReactionEffects& HitReactionEffects = BodyPartHitInfo.OverrideHitReactionEffects;
		if (BodyPartHitInfo.bOverrideHitReactionEffect)
		{
			if (const FHitReactionDecalInfo* pHitReactionDecalInfo = BodyPartHitInfo.OverrideHitReactionEffects.HitReactionDecalInfos.FindByKey(TargetDecalType))
			{
				UNeonHitCommon::PlayDecalAttached(WorldContextObject, *pHitReactionDecalInfo, AttachToComponent, AttachPointName, LocationType, Location, Rotation);
				return;
			}

		}
	}
#else
	if (BodyPartIndex >= 0 && BodyPartIndex < HitReactionData->CombinationBodyParts.Num())
	{// 看一下组合部位中是否有重载特效
		const FBodyPartHitInfo& BodyPartHitInfo = HitReactionData->CombinationBodyParts[BodyPartIndex].HitInfo;
		const FHitReactionEffects& HitReactionEffects = BodyPartHitInfo.OverrideHitReactionEffects;
		if (BodyPartHitInfo.bOverrideHitReactionEffect)
		{
			if (const FHitReactionDecalInfo* pHitReactionDecalInfo = BodyPartHitInfo.OverrideHitReactionEffects.HitReactionDecalInfos.FindByKey(TargetDecalType))
			{
				UNeonHitCommon::PlayDecalAttached(WorldContextObject, *pHitReactionDecalInfo, AttachToComponent, AttachPointName, LocationType, Location, Rotation);
				return;
			}
		}
	}
#endif
	const FHitReactionEffects& HitReactionEffects = HitReactionData->GlobalDefaultInfo.DefaultHitEffects;
	if (const FHitReactionDecalInfo* pHitReactionDecalInfo = HitReactionEffects.HitReactionDecalInfos.FindByKey(TargetDecalType))
	{// 读取默认配置中的特效
		UNeonHitCommon::PlayDecalAttached(WorldContextObject, *pHitReactionDecalInfo, AttachToComponent, AttachPointName, LocationType, Location, Rotation);
		return;
	}
}

void FBodyPartRuntimeInfo::PlayTargetTypeSound(const UObject* WorldContextObject, UHitReactionDataAsset* HitReactionData, AActor* Owner, EHitReactionSoundType TargetSoundType)
{
	if (WorldContextObject == nullptr || HitReactionData == nullptr || Owner == nullptr)
		return;
#if HIT_WITH_NEW_PLAN == 0
	if (CombinationBodyPartIndex >= 0 && CombinationBodyPartIndex < HitReactionData->CombinationBodyParts.Num())
	{// 看一下组合部位中是否有重载音效
		const FBodyPartHitInfo& BodyPartHitInfo = HitReactionData->CombinationBodyParts[CombinationBodyPartIndex].HitInfo;
		const FHitReactionEffects& HitReactionEffects = BodyPartHitInfo.OverrideHitReactionEffects;
		if (BodyPartHitInfo.bOverrideHitReactionEffect)
		{
			if (const FHitReactionSoundInfo* pHitReactionSoundInfo = HitReactionEffects.HitReactionSoundInfos.FindByKey(TargetSoundType))
			{
				UNeonHitCommon::PlayTargetTypeSound(WorldContextObject, Owner, *pHitReactionSoundInfo);
				return;
			}
		}
	}
	if (SeparateBodyPartIndex >= 0 && SeparateBodyPartIndex < HitReactionData->SeparateBodyParts.Num())
	{// 看一下单独部位配置中是否有重载此音效
		const FBodyPartHitInfo& BodyPartHitInfo = HitReactionData->SeparateBodyParts[SeparateBodyPartIndex].HitInfo;
		const FHitReactionEffects& HitReactionEffects = BodyPartHitInfo.OverrideHitReactionEffects;
		if (BodyPartHitInfo.bOverrideHitReactionEffect)
		{
			if (const FHitReactionSoundInfo* pHitReactionSoundInfo = HitReactionEffects.HitReactionSoundInfos.FindByKey(TargetSoundType))
			{
				UNeonHitCommon::PlayTargetTypeSound(WorldContextObject, Owner, *pHitReactionSoundInfo);
				return;
			}
		}
	}
#else
	if (BodyPartIndex >= 0 && BodyPartIndex < HitReactionData->CombinationBodyParts.Num())
	{// 看一下组合部位中是否有重载音效
		const FBodyPartHitInfo& BodyPartHitInfo = HitReactionData->CombinationBodyParts[BodyPartIndex].HitInfo;
		const FHitReactionEffects& HitReactionEffects = BodyPartHitInfo.OverrideHitReactionEffects;
		if (BodyPartHitInfo.bOverrideHitReactionEffect)
		{
			if (const FHitReactionSoundInfo* pHitReactionSoundInfo = HitReactionEffects.HitReactionSoundInfos.FindByKey(TargetSoundType))
			{
				UNeonHitCommon::PlayTargetTypeSound(WorldContextObject, Owner, *pHitReactionSoundInfo);
				return;
			}
		}
	}
#endif

	const FHitReactionEffects& HitReactionEffects = HitReactionData->GlobalDefaultInfo.DefaultHitEffects;
	if (const FHitReactionSoundInfo* pHitReactionSoundInfo = HitReactionEffects.HitReactionSoundInfos.FindByKey(TargetSoundType))
	{// 读取默认配置中的特效
		UNeonHitCommon::PlayTargetTypeSound(WorldContextObject, Owner, *pHitReactionSoundInfo);
		return;
	}
}

float FBodyPartRuntimeInfo::GetExplosionResistanceFactor(const UHitReactionDataAsset* HitReactionData) const
{
#if HIT_WITH_NEW_PLAN == 1
	if (HitReactionData && BodyPartIndex >= 0 && HitReactionData->CombinationBodyParts.Num() > BodyPartIndex)
	{
		return HitReactionData->CombinationBodyParts[BodyPartIndex].HitInfo.ExplosionResistanceFactor;
	}
	else
	{
		return 0.0f;
	}
#else
	return ExplosionResistanceFactor;
#endif
}

float FBodyPartRuntimeInfo::GetPartDamageMultip(const UHitReactionDataAsset* HitReactionData) const
{
#if HIT_WITH_NEW_PLAN == 1
	if (HitReactionData && BodyPartIndex >= 0 && HitReactionData->CombinationBodyParts.Num() > BodyPartIndex)
	{
		return HitReactionData->CombinationBodyParts[BodyPartIndex].HitInfo.PartDamageMultip;
	}
	else
	{
		return 1.0f;
	}
#else
	return PartDamageMultip;
#endif
}

float FBodyPartRuntimeInfo::GetMainDamageMultip(const UHitReactionDataAsset* HitReactionData) const
{
#if HIT_WITH_NEW_PLAN == 1
	if (HitReactionData && BodyPartIndex >= 0 && HitReactionData->CombinationBodyParts.Num() > BodyPartIndex)
	{
		return HitReactionData->CombinationBodyParts[BodyPartIndex].HitInfo.MainDamageMultip;
	}
	else
	{
		return 1.0f;
	}
#else
	return MainDamageMultip;
#endif
}
#pragma endregion

#pragma region DeathRagdollRuntimeInfo

void UDeathRagdollRuntimeInfo::Initialize()
{
	HitBoneName = NAME_None;
	InputImpulseValue = 0.0f;
	InputHitDirection = FVector::ZeroVector;
	DamageInstigator = nullptr;
	VelocityWhenDead = FVector::ZeroVector;
    Owner = nullptr;
	RootMeshComponent = nullptr;
	HitReactionData = nullptr;
	DeathRagdollExecuted = false;
	LastImpulseTime = -1.0f;
	bDeathApplied = false;
	bPhysicsDisabled = false;
	
	// 初始化 Tick 相关的状态变量
	TickState.Reset();
	DissolveStartTime = 0.0f;
	bDissolveStarted = false;
	bDissolveFinished = false;
}

void UDeathRagdollRuntimeInfo::CopyDataFrom(UDeathRagdollRuntimeInfo* Src)
{
	if (Src)
	{
		HitBoneName = Src->HitBoneName;
		InputImpulseValue = Src->InputImpulseValue;
		InputHitDirection = Src->InputHitDirection;
		DamageInstigator = Src->DamageInstigator;
		VelocityWhenDead = Src->VelocityWhenDead;
		Owner = Src->Owner;
		OwnerName = Src->OwnerName;
		RootMeshComponent = Src->RootMeshComponent;
		HitReactionData = Src->HitReactionData;
		HitReactionComponent = Src->HitReactionComponent;
	}
}

void UDeathRagdollRuntimeInfo::ApplyDeath()
{
	if (!IsValid(HitReactionData) || !IsValid(RootMeshComponent) || !IsValid(Owner))
	{
		NEON_UE_LOG(this, LogNeonHitReaction, Error, TEXT("[DamageReaction-Death] ApplyDeath Error, HitReactionData or RootMeshComponent or Owner is null!"));
		return;
	}

	if (bDeathApplied)
	{
		NEON_UE_LOG(this, LogNeonHitReaction, Error, TEXT("[DamageReaction-Death] %s ApplyDeath Error, bDeathApplied is true!"), *(Owner->GetName()));
		return;
	}
	
	NEON_UE_LOG(this, LogNeonHitReaction, Verbose, TEXT("[DamageReaction-Death] %s ApplyDeath Enter"), *Owner->GetName());
	const FDeathRagdollInfo& DeathRagdollInfo = HitReactionData->DeathRagdollInfo;

	if (!DeathRagdollInfo.CollisionProfileName.IsNone())
	{// 设置Ragdoll时候对应的碰撞预设
		RootMeshComponent->SetCollisionProfileName(DeathRagdollInfo.CollisionProfileName);
	}
	
	// ========== 启动死亡溶解效果 ==========
	// 在死亡表现开始前启动溶解效果（如果不需要等待动画结束）
	// bEnableDissolveEffect 的判断在 StartDissolveEffect 内部进行
	if (!DeathRagdollInfo.DissolveInfo.bDissolveOnAnimationEnd)
	{
		StartDissolveEffect();
	}

	bool IsEnterRagdoll = false;
	// 通过速度来判断是否需进入Ragdoll
	float VelocityWhenDeadSize = VelocityWhenDead.Length();
	if (VelocityWhenDeadSize > DeathRagdollInfo.RagdollSpeedThreshold)
	{//按策划需求，上一帧速度大于配置的速度阈值，直接进入Ragdoll
		IsEnterRagdoll = true;
	}

	bool DeathAnimPlay = false;
	if (!IsEnterRagdoll)
		{// 尝试找一下有没有合适的死亡动画
		// 播放死亡动画
		//if (DeathRagdollInfo.DeathAnims.Num() > 0)
		{
			// 使用成员函数绑定替代lambda，更符合UE最佳实践
			// 使用 BindUObject 绑定到成员函数，比 lambda 更高效且类型安全
			// BindUObject 会自动处理对象有效性检查，如果对象被销毁，委托调用会安全失败
			DeathMontageBlendingOutDelegate.BindUObject(this, &UDeathRagdollRuntimeInfo::OnDeathMontageBlendingOut);
			DeathMontageEndedDelegate.BindUObject(this, &UDeathRagdollRuntimeInfo::OnDeathMontageEnded);

			// 直接从 DeathRagdollRuntimeInfo 选择动画（不再使用网络复制的 SelectedDeathAnimMontage）
			UAnimMontage* DeathAnimMontage = SelectDeathAnimation();

			if (DeathAnimMontage)
			{
				UAnimInstance* AnimInstance = RootMeshComponent->GetAnimInstance();
				if (!AnimInstance)
				{
					NEON_UE_LOG(this, LogNeonHitReaction, Error, TEXT("[DamageReaction-Death] ApplyDeath Error! %s AnimInstance is null, cannot play death animation. Will fallback to Ragdoll."),
						*Owner->GetName());
					
#if WITH_EDITOR
					// 在屏幕上显示严重级别的BUG警示信息（仅在编辑器环境下）
					if (GEngine)
					{
						const FString DebugMsg = FString::Printf(TEXT("[严重BUG警告] %s 死亡流程异常：AnimInstance为空，无法播放死亡动画！将使用Ragdoll作为兜底方案。请检查Mesh组件和动画蓝图配置！"), 
							*Owner->GetName());
						GEngine->AddOnScreenDebugMessage(-1, 15.0f, FColor::Red, DebugMsg);
					}
#endif
					
					// 不直接return，而是继续执行后续的Ragdoll兜底逻辑
					// DeathAnimPlay 保持为 false，后续会触发 Ragdoll 和溶解效果
				}
				else
				{
					// 播放蒙太奇
					AnimInstance->StopAllMontages(0.1f);
					AnimInstance->Montage_Play(DeathAnimMontage, DeathRagdollInfo.PlayRate);
					DeathAnimPlay = true;
					
					// 打印蒙太奇播放信息
					const float MontageLength = DeathAnimMontage ? DeathAnimMontage->GetPlayLength() : 0.0f;
					// 基础动画时长（已考虑 PlayRate）
					const float BaseAnimDuration = MontageLength / DeathRagdollInfo.PlayRate;
					// EffectiveLength 需要与服务端 CalculateDeathCountdownDuration 逻辑保持一致，这里需要额外叠加 MainBodyDelayDestoryTime
					const float EffectiveLength = BaseAnimDuration + DeathRagdollInfo.MainBodyDelayDestoryTime;
					const FString AnimInstanceClassName = AnimInstance ? AnimInstance->GetClass()->GetName() : TEXT("None");
					NEON_UE_LOG(this, LogNeonHitReaction, Log, TEXT("[DamageReaction-Death] %s Play Montage: %s | PlayRate: %.2f | MontageLength: %.2fs | EffectiveLength: %.2fs | AnimInstance: %s (Class: %s)"),
						*Owner->GetName(),
						DeathAnimMontage ? *DeathAnimMontage->GetName() : TEXT("None"),
						DeathRagdollInfo.PlayRate,
						MontageLength,
						EffectiveLength,
						AnimInstance ? *AnimInstance->GetName() : TEXT("None"),
						*AnimInstanceClassName);
					
					AnimInstance->Montage_SetBlendingOutDelegate(DeathMontageBlendingOutDelegate, DeathAnimMontage);
					AnimInstance->Montage_SetEndDelegate(DeathMontageEndedDelegate, DeathAnimMontage);
					
					// 如果配置为动画结束后才开始溶解，使用 Tick 延迟启动
					// bEnableDissolveEffect 的判断在 StartDissolveEffect 内部进行
					if (DeathRagdollInfo.DissolveInfo.bDissolveOnAnimationEnd)
					{
						UWorld* World = GetWorld();
						if (World && EffectiveLength > 0.0f)
						{
							// 使用 Tick 替代定时器，延迟启动溶解效果
							TickState.SetDissolveDelay(World->GetTimeSeconds(), EffectiveLength);
							NEON_UE_LOG(this, LogNeonHitReaction, Verbose, TEXT("[DamageReaction-Death][Dissolve] %s Will start dissolve after animation ends (%.2f seconds)"),
								*Owner->GetName(), EffectiveLength);
						}
					}
				}
			}
			else
			{// 未找到对应的死亡动画
				NEON_UE_LOG(this, LogNeonHitReaction, Error, TEXT("[DamageReaction-Death] ApplyDeathRagdoll failed! %s not find target Death Anim, bUseConditionDeathMontage:%d"),
					*Owner->GetName(), DeathRagdollInfo.bUseConditionDeathMontage);
				
				// 如果未找到死亡动画，延迟指定时间后直接播放溶解效果
				// bEnableDissolveEffect 的判断在 StartDissolveEffect 内部进行
				StartDissolveEffectWithDelayWhenNoAnim();
			}
		}
	}
	
	if (!DeathAnimPlay)
	{// 动画未正常播放，大概率是策划没有正确配置，切换回Ragdoll作为兜底
		IsEnterRagdoll = true;
	}

	bool bForceCloseFromCmd = false;
	if (!UNeonHitCommon::IsDeathRagdollEnable())
	{
		IsEnterRagdoll = false; // 外部命令行强制关闭Ragdoll物理模拟
		bForceCloseFromCmd = true;
	}

	if (IsEnterRagdoll)
	{
		if (DeathRagdollInfo.AkEventForDeath != nullptr)
		{
			// 触发死亡音效
			int32 HitSoundPlayingID = UAkGameplayStatics::PostEvent(
				DeathRagdollInfo.AkEventForDeath,
				Owner,
				0,
				FOnAkPostEventCallback(),
				true
			);
		}
		
		// 直接进入 Ragdoll 时，使用延迟启动溶解效果（与未找到死亡动画的逻辑一致）
		StartDissolveEffectWithDelayWhenNoAnim();
		
		EnterRagdoll(true);
	}
	else if (!DeathAnimPlay)
	{
		// Ragdoll 被禁用且死亡动画未播放时，确保至少启动溶解效果作为兜底
		// 避免怪物卡在原地没有任何死亡表现
		NEON_UE_LOG(this, LogNeonHitReaction, Warning, TEXT("[DamageReaction-Death] %s ApplyDeath Warning, DeathAnimPlay is false and Ragdoll is disabled. Will start dissolve effect as fallback."),
			*Owner->GetName());
		
#if WITH_EDITOR
		// 在屏幕上显示BUG警示信息（仅在编辑器环境下）
		if (GEngine)
		{
			const FString DebugMsg = FString::Printf(TEXT("[BUG警告] %s 死亡流程异常：死亡动画未播放且Ragdoll被禁用，将使用溶解效果作为兜底方案。请检查配置！"), 
				*Owner->GetName());
			GEngine->AddOnScreenDebugMessage(-1, 10.0f, FColor::Red, DebugMsg);
		}
#endif
		
		StartDissolveEffectWithDelayWhenNoAnim();
	}

	bDeathApplied = true;
	NEON_UE_LOG(this, LogNeonHitReaction, Log, TEXT("[DamageReaction-Death] %s ApplyDeath End, IsEnterRagdoll:%d DeathAnimPlay:%d VelocityWhenDeadSize:%.2f RagdollSpeedThreshold:%.2f bForceCloseFromCmd:%d"),
		*Owner->GetName(), IsEnterRagdoll, DeathAnimPlay, VelocityWhenDeadSize, DeathRagdollInfo.RagdollSpeedThreshold, bForceCloseFromCmd);
}

void UDeathRagdollRuntimeInfo::OnDeathMontageBlendingOut(UAnimMontage* Montage, bool bInterrupted)
{
	// 当死亡动画开始混合退出时，进入Ragdoll状态
	// BindUObject 会自动检查对象有效性，如果对象已销毁则不会调用此函数
	if (IsValid(this))
	{
		EnterRagdoll(false);
	}
}

void UDeathRagdollRuntimeInfo::OnDeathMontageEnded(UAnimMontage* Montage, bool bInterrupted)
{
	// 当死亡动画播放结束时，进入Ragdoll状态
	// BindUObject 会自动检查对象有效性，如果对象已销毁则不会调用此函数
	if (IsValid(this))
	{
		EnterRagdoll(false);
	}
}

void UDeathRagdollRuntimeInfo::UnapplyDeath()
{
	if(HitReactionData == nullptr || RootMeshComponent == nullptr || Owner == nullptr || !bDeathApplied)
		return;

	// 清理溶解效果
	ResetDissolveEffect(true);
	
	// 清理所有 Tick 相关的延迟状态
	TickState.Reset();
		
	ExitRagdoll();

	if (RootMeshComponent->IsSimulatingPhysics())
	{
		RootMeshComponent->SetSimulatePhysics(false);
	}

	if (!MeshDefaultCollisionProfileName.IsNone() && RootMeshComponent->GetCollisionProfileName() != MeshDefaultCollisionProfileName)
	{// 恢复碰撞预设
		RootMeshComponent->SetCollisionProfileName(MeshDefaultCollisionProfileName);
	}
	bDeathApplied = false;
	LastImpulseTime = -1.0f; // 重置冷却时间跟踪
}

/**
 * 确保冲量方向至少向上指定角度，只调整垂直方向（Z轴），保持水平方向（X、Y轴）不变
 * 
 * 【几何原理说明】
 * 
 * 在3D空间中，我们将方向向量分解为水平分量（XY平面）和垂直分量（Z轴）：
 * 
 *      Z (向上)
 *      |
 *      |    / Result Vector (结果向量)
 *      |   /
 *      |  /  θ (向上角度)
 *      | /
 *      |/___________ X/Y (水平面)
 *     /
 *    / HorizontalLength (水平分量长度)
 *   /
 *  OriginalDirection (原始方向)
 * 
 * 几何关系：
 *   - 水平分量长度: H = sqrt(X² + Y²)
 *   - 垂直分量: Z
 *   - 向上角度: θ = atan2(Z, H)  [从水平面向上测量的角度]
 *   - 三角函数关系: tan(θ) = Z / H  =>  Z = H * tan(θ)
 * 
 * 【算法流程】
 * 
 * 1. 获取角度范围配置（MinAngle, MaxAngle），并在范围内随机选择目标角度
 * 2. 计算原始方向的水平分量长度 H = sqrt(X² + Y²)
 * 3. 根据水平分量长度分三种情况处理：
 * 
 *    【情况A】水平分量为0（完全垂直方向）
 *    ┌─────────────────────────────────────────────┐
 *    │ 原始方向: (0, 0, Z)                          │
 *    │                                              │
 *    │  由于无法从垂直方向直接计算角度，需要：        │
 *    │  1. 生成随机水平方向（随机Yaw角度）          │
 *    │  2. 使用单位水平长度作为基准                 │
 *    │  3. 根据目标角度计算所需Z值: Z = tan(θ)     │
 *    │                                              │
 *    │  几何示意：                                   │
 *    │      Z                                      │
 *    │      |                                      │
 *    │      |  / Result                           │
 *    │      | /  θ                                │
 *    │      |/                                    │
 *    │      +───> (随机水平方向)                  │
 *    │     H=1                                    │
 *    └─────────────────────────────────────────────┘
 * 
 *    【情况B】当前角度小于最小角度要求
 *    ┌─────────────────────────────────────────────┐
 *    │ 原始方向角度不足，需要提升到目标角度范围     │
 *    │                                              │
 *    │  几何示意：                                   │
 *    │      Z                                      │
 *    │      |                                      │
 *    │      |    / Result (新方向)                │
 *    │      |   /  θ_target (目标角度)            │
 *    │      |  /                                   │
 *    │      | /                                    │
 *    │      |/                                     │
 *    │      +───> Original (原始方向，角度不足)   │
 *    │     H (保持不变)                            │
 *    │                                              │
 *    │  计算: Z_new = H * tan(θ_target)           │
 *    │  保持: X, Y 不变                            │
 *    └─────────────────────────────────────────────┘
 * 
 *    【情况C】当前角度已满足要求
 *    ┌─────────────────────────────────────────────┐
 *    │ 原始方向角度已足够，但添加随机性使其更自然   │
 *    │                                              │
 *    │  几何示意：                                   │
 *    │      Z                                      │
 *    │      |                                      │
 *    │      |    / Result (可能略微调整)          │
 *    │      |   /  θ_new (在范围内随机)          │
 *    │      |  /                                   │
 *    │      | /                                    │
 *    │      |/ Original (原始方向，角度已足够)    │
 *    │      +───>                                  │
 *    │     H (保持不变)                            │
 *    │                                              │
 *    │  计算: 在[MinAngle, CurrentAngle]范围内     │
 *    │        随机选择新角度，但不超过90度         │
 *    │        Z_new = H * tan(θ_new)              │
 *    └─────────────────────────────────────────────┘
 * 
 * 【数学公式】
 * 
 * 1. 水平分量长度计算:
 *    H = sqrt(X² + Y²)
 * 
 * 2. 角度计算（从水平面向上）:
 *    θ = atan2(Z, H)  [弧度]
 *    θ_deg = atan2(Z, H) * (180 / π)  [度]
 * 
 * 3. 从角度计算Z值:
 *    tan(θ) = Z / H
 *    Z = H * tan(θ)
 * 
 * 4. 向量归一化:
 *    length = sqrt(X² + Y² + Z²)
 *    normalized = (X/length, Y/length, Z/length)
 * 
 * 【参考】
 * - Unreal Engine: FVector::GetSafeNormal(), FMath::Atan2(), FMath::Tan()
 * - 三角函数: 正切函数用于计算垂直分量，反正切函数用于计算角度
 * 
 * @param OriginalDirection 原始冲量方向向量（未归一化）
 * @param OutUsedAngle 输出参数，返回实际使用的向上角度（度），可为nullptr
 * @return 调整后的方向向量（已归一化），确保至少向上指定角度
 */
FVector UNeonHitCommon::EnsureUpwardImpulseDirection(const FVector& OriginalDirection, float* OutUsedAngle)
{
	// 从UNeonHitSettings获取MinUpwardAngleRange
	const UNeonHitSettings* HitSettings = UNeonHitSettings::Get();
	FVector2D AngleRange = HitSettings ? HitSettings->MinUpwardAngleRange : FVector2D(0.0f, 45.0f);
	
	// 直接使用MinUpwardAngleRange的X和Y，不进行硬编码的CLAMP
	float MinAngle = AngleRange.X;
	float MaxAngle = AngleRange.Y;
	if (MaxAngle < MinAngle)
	{
		MaxAngle = MinAngle;
	}
	
	// 在最小值和最大值之间随机选择一个角度
	float RandomAngle = FMath::RandRange(MinAngle, MaxAngle);
	const float MinUpwardAngleRad = FMath::DegreesToRadians(MinAngle);
	
	// 保持原始方向的X和Y分量不变，只调整Z分量
	FVector Result = OriginalDirection;
	
	// 获取水平分量的长度（X和Y的平方和开根号）
	// H = sqrt(X² + Y²) - 用于后续计算垂直分量
	float HorizontalLength = FMath::Sqrt(OriginalDirection.X * OriginalDirection.X + OriginalDirection.Y * OriginalDirection.Y);
	
	// 用于存储实际使用的角度
	float UsedAngle = RandomAngle;
	
	// 【情况A】如果水平分量为0（完全垂直方向），保持X和Y为0，只调整Z使其满足角度要求
	if (HorizontalLength < KINDA_SMALL_NUMBER)
	{
		// 如果原始方向是向下的（Z < 0），需要反转
		if (OriginalDirection.Z < 0.0f)
		{
			Result.Z = -OriginalDirection.Z;
		}
		
		// 由于X和Y为0，无法满足角度要求，所以需要添加最小的水平分量
		// 使用一个小的单位水平向量，然后计算满足随机角度所需的Z值
		// 几何关系: Z = H * tan(θ)，这里H=1（单位长度）
		float MinHorizontalLength = 1.0f; // 使用单位长度作为基准
		float RandomPitchRad = FMath::DegreesToRadians(RandomAngle);
		float RequiredZ = MinHorizontalLength * FMath::Tan(RandomPitchRad);
		
		// 添加随机水平方向（因为X和Y都为0，所以必须添加）
		// 在XY平面上随机选择一个方向（随机Yaw角度）
		float RandomYaw = FMath::RandRange(0.0f, 360.0f);
		float YawRad = FMath::DegreesToRadians(RandomYaw);
		Result.X = MinHorizontalLength * FMath::Cos(YawRad);
		Result.Y = MinHorizontalLength * FMath::Sin(YawRad);
		Result.Z = RequiredZ;
		
		// 计算实际使用的角度（从结果向量计算）
		// θ = atan2(Z, H)，其中H = sqrt(X² + Y²)
		FVector NormalizedResult = Result.GetSafeNormal();
		float ResultHorizontalLength = FMath::Sqrt(NormalizedResult.X * NormalizedResult.X + NormalizedResult.Y * NormalizedResult.Y);
		if (ResultHorizontalLength > KINDA_SMALL_NUMBER)
		{
			UsedAngle = FMath::RadiansToDegrees(FMath::Atan2(NormalizedResult.Z, ResultHorizontalLength));
		}
		
		if (OutUsedAngle)
		{
			*OutUsedAngle = UsedAngle;
		}
		return NormalizedResult;
	}
	
	// 【情况B和C】计算当前垂直角度（从水平面向上）
	// θ_current = atan2(Z, H) - 当前方向与水平面的夹角
	float CurrentZ = OriginalDirection.Z;
	float CurrentAngleRad = FMath::Atan2(CurrentZ, HorizontalLength);
	
	// 如果当前角度小于最小角度，需要调整Z值
	if (CurrentAngleRad < MinUpwardAngleRad)
	{
		// 【情况B】使用随机角度（在最小值和最大值之间）
		// 将目标角度转换为弧度
		float RandomPitchRad = FMath::DegreesToRadians(RandomAngle);
		
		// 计算新的Z值，保持水平分量长度不变
		// 几何关系: Z_new = H * tan(θ_target)
		// 这样可以在保持水平方向不变的情况下，将垂直角度提升到目标范围
		float NewZ = HorizontalLength * FMath::Tan(RandomPitchRad);
		
		// 保持X和Y不变，只更新Z
		Result.Z = NewZ;
		UsedAngle = RandomAngle;
	}
	else
	{
		// 【情况C】当前角度已经满足要求，但添加一些随机性使其更自然
		// 在最小值和最大值之间随机选择，但确保不超过90度
		float CurrentPitch = FMath::RadiansToDegrees(CurrentAngleRad);
		float ClampedRandomAngle = FMath::Clamp(RandomAngle, MinAngle, FMath::Min(MaxAngle, 90.0f));
		float NewPitch = FMath::Clamp(CurrentPitch, ClampedRandomAngle, 90.0f);
		float NewPitchRad = FMath::DegreesToRadians(NewPitch);
		
		// 保持X和Y不变，只更新Z
		// 几何关系: Z_new = H * tan(θ_new)
		Result.Z = HorizontalLength * FMath::Tan(NewPitchRad);
		UsedAngle = NewPitch;
	}
	
	// 计算最终结果向量的实际角度（用于输出）
	// 归一化结果向量，确保长度为1
	FVector NormalizedResult = Result.GetSafeNormal();
	float ResultHorizontalLength = FMath::Sqrt(NormalizedResult.X * NormalizedResult.X + NormalizedResult.Y * NormalizedResult.Y);
	if (ResultHorizontalLength > KINDA_SMALL_NUMBER)
	{
		// 计算最终角度: θ = atan2(Z, H)
		UsedAngle = FMath::RadiansToDegrees(FMath::Atan2(NormalizedResult.Z, ResultHorizontalLength));
	}
	
	if (OutUsedAngle)
	{
		*OutUsedAngle = UsedAngle;
	}
	
	return NormalizedResult;
}

void UDeathRagdollRuntimeInfo::ApplyImpulseAndUpdateTime(const FVector& Impulse, const FName& BoneName, bool bVelChange)
{
	if (!IsValid(RootMeshComponent))
	{
		NEON_UE_LOG(this, LogNeonHitReaction, Warning, TEXT("[DamageReaction-Death] ApplyImpulseAndUpdateTime Error, RootMeshComponent is invalid!"));
		return;
	}

	// 如果 bVelChange = true 且 ImpulseOverlayValue > 0，直接设置速度而不是使用 AddImpulse
	// 这样可以确保冲量效果不受质量和其他因素影响
	if (bVelChange && HitReactionData && HitReactionData->DeathRagdollInfo.ImpulseOverlayValue > 0.0f)
	{
		// 当 bVelChange = true 时，Impulse 就是速度变化（单位：cm/s）
		// 直接设置所有物理体的线性速度为冲量值，确保效果明显
		RootMeshComponent->SetAllPhysicsLinearVelocity(Impulse);
	}
	else
	{
		// 使用标准的 AddImpulse 方法
		RootMeshComponent->AddImpulse(Impulse, BoneName, bVelChange);
	}

	// 更新上次施加冲量的时间（用于冷却时间检查）
	if (UWorld* World = GetWorld())
	{
		LastImpulseTime = World->GetTimeSeconds();
	}
}

void UDeathRagdollRuntimeInfo::ApplyImpulseAndUpdateTimeDelayed(const FVector& Impulse, const FName& BoneName, bool bVelChange)
{
	// 使用 Tick 替代 SetTimerForNextTick
	TickState.SetApplyImpulseNextTick(Impulse, BoneName, bVelChange);
}

void UDeathRagdollRuntimeInfo::ApplyImpulseAndUpdateTimeDelayed_Internal(FVector Impulse, FName BoneName, bool bVelChange)
{
	// 安全检查：确保对象和组件仍然有效
	if (!IsValid(this) || !IsValid(RootMeshComponent))
	{
		return;
	}

	// 延迟一帧后执行冲量
	ApplyImpulseAndUpdateTime(Impulse, BoneName, bVelChange);
}

UAnimMontage* UDeathRagdollRuntimeInfo::SelectDeathAnimation()
{
	if (HitReactionData == nullptr || Owner == nullptr)
	{
		return nullptr;
	}

	const FDeathRagdollInfo& DeathRagdollInfo = HitReactionData->DeathRagdollInfo;
	UAnimMontage* DeathAnimMontage = nullptr;
	
	// 使用 ChooserTable 选择死亡动画
	if (HitReactionData->DeathAnimationChooser != nullptr)
	{
		// Build ChooserTable input parameters with full context data to maintain logical consistency with CheckNeonAIConditionMontages
		FDeathAnimChooserFilterParameters FilterParams;
		
		// Get AI character reference
		if (ANeonAICharacter* NeonAICharacter = Cast<ANeonAICharacter>(Owner))
		{
			FilterParams.Owner = NeonAICharacter;
			
			// 1 bool 是否受伤
			FilterParams.bIsInjured = (NeonAICharacter->GetInjuredFlags() != ENeonAILimbInjuredFlags::None);
			// 2 受伤状态flags
			FilterParams.InjuredFlags = NeonAICharacter->GetInjuredFlags();
			
			// Set Owner (for Rewind)
		}
		//******************************************start
		if (UHitReactionComponent* HitReactionComp = UNeonHitCommon::GetHitReactionComponent(Owner))
		{
			// Get FilterParams Rely On HitComp
			// 3 Death hit direction
			FilterParams.DeathHitDirection = HitReactionComp->CalculateHitDirectionEnum(InputHitDirection);
					
			// 4 Get HitBodyPartName
			for (const FCombinedBodyPartInfo& CombinedBodyPart : HitReactionData->CombinationBodyParts)
			{
				if(CombinedBodyPart.CombinedSocketNames.Contains(HitBoneName))
				{
					FilterParams.HitBodyPartName = CombinedBodyPart.CustomBodyPartName;
					break;
				}
				if (FilterParams.HitBodyPartName == NAME_None)
				{
					for (const FBodyPartInfo& BodyPart : HitReactionData->SeparateBodyParts)
					{
						if (BodyPart.SocketName == HitBoneName)
						{
							FilterParams.HitBodyPartName = BodyPart.SocketName;
							break;
						}
					}
				}
			}
		}
		else
		{
			FilterParams.DeathHitDirection = EHitAnimDirection::Default;
		}
		
		DeathAnimMontage = UNeonHitCommon::EvaluateDeathAnimationChooser(HitReactionData->DeathAnimationChooser, FilterParams);
		//******************************************e
	}
	else
	{
		// Use legacy logic as fallback
		ANeonAICharacter* NeonAICharacter = Cast<ANeonAICharacter>(Owner);
		if (DeathRagdollInfo.bUseConditionDeathMontage && NeonAICharacter && DeathRagdollInfo.DeathConditionAnims.Num() > 0)
		{
			const int32 RandomIndex = FMath::RandRange(0, DeathRagdollInfo.DeathConditionAnims.Num() - 1);
			DeathAnimMontage = UNeonAIBlueprintLibrary::CheckNeonAIConditionMontages(NeonAICharacter, DeathRagdollInfo.DeathConditionAnims, RandomIndex);
		}
		else if(DeathRagdollInfo.DeathAnims.Num() > 0)
		{
			const int32 AnimIndex = FMath::RandRange(0, DeathRagdollInfo.DeathAnims.Num() - 1);
			DeathAnimMontage = DeathRagdollInfo.DeathAnims[AnimIndex];
		}
	}
	
	return DeathAnimMontage;
}

void UDeathRagdollRuntimeInfo::EnterRagdoll(bool AddImpluse)
{
	if (HitReactionData == nullptr || !IsValid(RootMeshComponent) || !IsValid(Owner))
	{
		NEON_UE_LOG(Owner, LogNeonHitReaction, Error, TEXT("[DamageReaction-Death] EnterRagdoll Error, HitReactionData or RootMeshComponent or Owner is null!"));
		return;
	}

	if (DeathRagdollExecuted)
	{
		NEON_UE_LOG(Owner, LogNeonHitReaction, Error, TEXT("[DamageReaction-Death] EnterRagdoll Error, DeathRagdollExecuted is true!"));
		return;
	}

	if (AddImpluse)
	{
		DelayPauseRootMotionMeshAnim(2.f);
	}
	else
	{
		RootMeshComponent->bPauseAnims = 1;
	}

	const FDeathRagdollInfo& DeathRagdollInfo = HitReactionData->DeathRagdollInfo;
	if (DeathRagdollInfo.bEnableContinuousCollisionDetection)
	{
		EnableContinuousCollisionDetection(DeathRagdollInfo.DisableContinuousCollisionDetectionTime);
	}
	float VelocityWhenDeadSize = VelocityWhenDead.Size();
	if (DeathRagdollInfo.RagdollDirection == EDeathRagdollDirectionType::VelocityDirection)
	{
		// 确保冲量方向至少向上指定角度，只调整垂直方向，保持水平方向不变
		float UpwardAngle = -1.0f;
		FVector ImpulseDirection = UNeonHitCommon::EnsureUpwardImpulseDirection(VelocityWhenDead.GetSafeNormal(0.01f), &UpwardAngle);
		const FVector& Impulse = ImpulseDirection * (InputImpulseValue + DeathRagdollInfo.ImpulseOverlayValue);
		RootMeshComponent->SetSimulatePhysics(true);

		
#if WITH_EDITOR
		UNeonHitCommon::DebugCheckPhysicsVelocityAfterSetSimulatePhysics(RootMeshComponent, Owner, TEXT("EnterRagdoll-VelocityDirection"), VelocityWhenDeadSize);
#endif
		
		// 修复：如果 ImpulseOverlayValue > 0，即使 VelocityWhenDeadSize <= 10.0f 也应该应用冲量
		bool bShouldApplyImpulse = AddImpluse && (VelocityWhenDeadSize > 10.0f || DeathRagdollInfo.ImpulseOverlayValue > 0.0f);
		
		if (bShouldApplyImpulse)
		{
#if WITH_EDITOR
			// 调试信息输出 - AddImpulse调用时
			if (CVarNeonDeathImpulseDebugInfo.GetValueOnGameThread() && GEngine)
			{
				FString SocketNameStr = DeathRagdollInfo.ImpulseSocketName != NAME_None ? DeathRagdollInfo.ImpulseSocketName.ToString() : TEXT("Root/None");
				FString DebugMsg = FString::Printf(
					TEXT("[EnterRagdoll] Object: %s | AddImpulse Called | Impulse: %.2f | Direction: %s | Socket: %s | bVelChange: %d | InputImpulseValue: %.2f | ImpulseOverlayValue: %.2f | RagdollDirection: VelocityDirection | VelocityWhenDeadSize: %.2f | FinalImpulseValue: %.2f"),
					*Owner->GetName(),
					Impulse.Size(),
					*Impulse.GetSafeNormal().ToString(),
					*SocketNameStr,
					DeathRagdollInfo.ImpulseChangeVelocity ? 1 : 0,
					InputImpulseValue,
					DeathRagdollInfo.ImpulseOverlayValue,
					VelocityWhenDeadSize,
					InputImpulseValue + DeathRagdollInfo.ImpulseOverlayValue
				);
				// 使用半透明颜色（Alpha=128，约50%透明度）和较大的Key值让信息显示在屏幕上半部分
				FColor SemiTransparentCyan(0, 255, 255, 128);
				GEngine->AddOnScreenDebugMessage(1000, 5.0f, SemiTransparentCyan, DebugMsg);
			}
#endif
			// 修复：如果 ImpulseOverlayValue > 0，使用 bVelChange = true（不受质量影响，与残肢保持一致）
			// 这样即使质量很大，冲量效果也能明显体现
			bool bUseVelChange = DeathRagdollInfo.ImpulseChangeVelocity || (DeathRagdollInfo.ImpulseOverlayValue > 0.0f);
			ApplyImpulseAndUpdateTimeDelayed(Impulse, DeathRagdollInfo.ImpulseSocketName, bUseVelChange);
			
#if WITH_EDITOR
			// 绘制死亡冲量的线状图形
			UNeonHitCommon::DebugDrawEnterRagdollImpulse(RootMeshComponent, Impulse, DeathRagdollInfo.ImpulseSocketName, InputImpulseValue, Owner, UpwardAngle);
#endif
		}
	}
	else if (DeathRagdollInfo.RagdollDirection == EDeathRagdollDirectionType::HitDirection)
	{
		// 确保冲量方向至少向上指定角度，只调整垂直方向，保持水平方向不变
		float UpwardAngle = -1.0f;
		FVector ImpulseDirection = UNeonHitCommon::EnsureUpwardImpulseDirection(InputHitDirection.GetSafeNormal(0.01f), &UpwardAngle);
		const FVector& Impulse = ImpulseDirection * (InputImpulseValue + DeathRagdollInfo.ImpulseOverlayValue);
		RootMeshComponent->SetSimulatePhysics(true);

		
#if WITH_EDITOR
		UNeonHitCommon::DebugCheckPhysicsVelocityAfterSetSimulatePhysics(RootMeshComponent, Owner, TEXT("EnterRagdoll-HitDirection"), InputImpulseValue);
#endif
		
		// 修复：如果 ImpulseOverlayValue > 0，即使 InputImpulseValue <= 10.0f 也应该应用冲量
		bool bShouldApplyImpulse = AddImpluse && (InputImpulseValue > 10.0f || DeathRagdollInfo.ImpulseOverlayValue > 0.0f);
		
		if (bShouldApplyImpulse)
		{
#if WITH_EDITOR
			// 调试信息输出 - AddImpulse调用时
			if (CVarNeonDeathImpulseDebugInfo.GetValueOnGameThread() && GEngine)
			{
				FString SocketNameStr = DeathRagdollInfo.ImpulseSocketName != NAME_None ? DeathRagdollInfo.ImpulseSocketName.ToString() : TEXT("Root/None");
				FString HitDirectionStr = InputHitDirection.GetSafeNormal(0.01f).ToString();
				FString DebugMsg = FString::Printf(
					TEXT("[EnterRagdoll] Object: %s | AddImpulse Called | Impulse: %.2f | Direction: %s | Socket: %s | bVelChange: %d | InputImpulseValue: %.2f | ImpulseOverlayValue: %.2f | RagdollDirection: HitDirection | HitDirection: %s | FinalImpulseValue: %.2f"),
					*Owner->GetName(),
					Impulse.Size(),
					*Impulse.GetSafeNormal().ToString(),
					*SocketNameStr,
					DeathRagdollInfo.ImpulseChangeVelocity ? 1 : 0,
					InputImpulseValue,
					DeathRagdollInfo.ImpulseOverlayValue,
					*HitDirectionStr,
					InputImpulseValue + DeathRagdollInfo.ImpulseOverlayValue
				);
				// 使用半透明颜色（Alpha=128，约50%透明度）和较大的Key值让信息显示在屏幕上半部分
				FColor SemiTransparentCyan(0, 255, 255, 128);
				GEngine->AddOnScreenDebugMessage(1002, 5.0f, SemiTransparentCyan, DebugMsg);
			}
#endif
			// 修复：如果 ImpulseOverlayValue > 0，使用 bVelChange = true（不受质量影响，与残肢保持一致）
			// 这样即使质量很大，冲量效果也能明显体现
			bool bUseVelChange = DeathRagdollInfo.ImpulseChangeVelocity || (DeathRagdollInfo.ImpulseOverlayValue > 0.0f);
			ApplyImpulseAndUpdateTimeDelayed(Impulse, DeathRagdollInfo.ImpulseSocketName, bUseVelChange);
			
#if WITH_EDITOR
			// 绘制死亡冲量的线状图形
			UNeonHitCommon::DebugDrawEnterRagdollImpulse(RootMeshComponent, Impulse, DeathRagdollInfo.ImpulseSocketName, InputImpulseValue, Owner, UpwardAngle);
#endif
		}
	}
	NEON_UE_LOG(Owner, LogNeonHitReaction, Log, TEXT("[DamageReaction-Death] %s EnterRagdoll Enter, RagdollDirection:%d AddImpluse:%d VelocityWhenDeadSize:%.2f InputImpulseValue:%.2f ImpulseOverlayValue:%.2f"),
		*Owner->GetName(), DeathRagdollInfo.RagdollDirection, AddImpluse, VelocityWhenDeadSize, InputImpulseValue, DeathRagdollInfo.ImpulseOverlayValue);
	DeathRagdollExecuted = true;

	// 如果配置了延迟关闭物理的时间，则在进入Ragdoll后启动定时器，超时后自动调用 ExitRagdoll 关闭尸体物理响应
	if (DeathRagdollInfo.DisablePhysicsTime > 0.0f)
	{
		if (UWorld* World = GetWorld())
		{
			// 使用 Tick 替代定时器
			TickState.SetDisablePhysicsDelay(World->GetTimeSeconds(), DeathRagdollInfo.DisablePhysicsTime);
		}
	}
}

void UDeathRagdollRuntimeInfo::Tick(float DeltaTime)
{
	const UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	// ========== 处理所有"下一帧执行"的任务（必须在最前面，确保真正在下一帧执行）==========
	
	// 处理下一帧执行冲量（必须在最前面）
	if (TickState.IsApplyImpulseNextTickSet())
	{
		FVector Impulse = TickState.PendingImpulse;
		FName BoneName = TickState.PendingBoneName;
		bool bVelChange = TickState.PendingVelChange;
		TickState.ClearApplyImpulseNextTick();
		ApplyImpulseAndUpdateTimeDelayed_Internal(Impulse, BoneName, bVelChange);
	}

	// ========== 处理延迟任务（基于时间的延迟）==========
	
	float CurrentTime = World->GetTimeSeconds();

	// 处理溶解延迟启动
	if (TickState.IsDissolveDelaySet())
	{
		float ElapsedTime = CurrentTime - TickState.DissolveDelayStartTime;
		if (ElapsedTime >= TickState.DissolveDelayDuration)
		{
			// 延迟时间到，清理延迟状态并调用 StartDissolveEffect 真正启动溶解效果
			TickState.ClearDissolveDelay();
			
			// 调用 StartDissolveEffect(0.0f) 来真正启动溶解（0.0f 表示无延迟，立即开始）
			// StartDissolveEffect 内部会设置 DissolveStartTime 并广播 OnDissolveEffectStarted
			StartDissolveEffect(0.0f);
		}
	}

	// 处理溶解进度更新（如果已经开始溶解）
	if (bDissolveStarted && !bDissolveFinished && DissolveStartTime > 0.0f)
	{
		UpdateDissolveEffect();
	}

	// 处理延迟关闭物理
	if (TickState.IsDisablePhysicsDelaySet())
	{
		float ElapsedTime = CurrentTime - TickState.DisablePhysicsStartTime;
		if (ElapsedTime >= TickState.DisablePhysicsDuration)
		{
			// 延迟时间到，关闭物理
			TickState.ClearDisablePhysicsDelay();
			DisableRagdollPhysics();
		}
	}

	// 处理延迟停止CCD
	if (TickState.IsStopCCDDelaySet())
	{
		float ElapsedTime = CurrentTime - TickState.StopCCDStartTime;
		if (ElapsedTime >= TickState.StopCCDDuration)
		{
			// 延迟时间到，停止CCD
			TickState.ClearStopCCDDelay();
			StopContinuousCollisionDetection();
		}
	}

	// 处理延迟暂停动画
	if (TickState.IsPauseAnimDelaySet())
	{
		float ElapsedTime = CurrentTime - TickState.PauseAnimStartTime;
		if (ElapsedTime >= TickState.PauseAnimDuration)
		{
			// 延迟时间到，暂停动画
			TickState.ClearPauseAnimDelay();
			PauseRootMotionMeshAnim();
		}
	}
}

void UDeathRagdollRuntimeInfo::DisableRagdollPhysics()
{
	UWorld* World = GetWorld();
	// 清掉自身的关闭物理定时器状态，避免重复触发
	TickState.ClearDisablePhysicsDelay();

	// 如果开启了连续碰撞检测，这里一并关闭，避免尸体物理已经停了但CCD仍然开启
	if (HitReactionData)
	{
		const FDeathRagdollInfo& DeathRagdollInfo = HitReactionData->DeathRagdollInfo;
		if (DeathRagdollInfo.bEnableContinuousCollisionDetection)
		{
			StopContinuousCollisionDetection();
		}
	}

	if (RootMeshComponent)
	{
		// 只关闭物理模拟，但保留查询碰撞（QueryOnly），这样射线检测还能命中尸体，但物理模拟关闭
		if (RootMeshComponent->IsSimulatingPhysics())
		{
			RootMeshComponent->SetSimulatePhysics(false);
		}
		// 保存当前碰撞状态，然后设置为QueryOnly（保留射线检测，关闭物理碰撞）
		CachedMeshCollisionEnabled = RootMeshComponent->GetCollisionEnabled();
		RootMeshComponent->SetCollisionEnabled(ECollisionEnabled::QueryOnly);

		// 冻结当前姿势：暂停动画并关闭组件Tick，避免动画蓝图后续更新把姿势拉回默认状态
		RootMeshComponent->bPauseAnims = 1;
		RootMeshComponent->SetComponentTickEnabled(false);
	}

	// 标记物理已关闭
	bPhysicsDisabled = true;

#if WITH_EDITOR
	UNeonHitCommon::DebugPrintRagdollPhysicsState(World, Owner, RootMeshComponent, false);
#endif

	// 通知监听者（例如断肢的 UDeathRagdollRuntimeInfo）同步关闭物理
	OnRagdollPhysicsDisabled.Broadcast();
}

void UDeathRagdollRuntimeInfo::EnableRagdollPhysics()
{
	if (!bPhysicsDisabled || !RootMeshComponent)
	{
		return;
	}

	// 如果溶解已完成，不再恢复物理响应，保持关闭状态
	if (bDissolveFinished)
	{
		NEON_UE_LOG(Owner, LogNeonHitReaction, Verbose, TEXT("[DamageReaction-Death][Dissolve] %s Cannot re-enable physics, dissolve already finished"),
			*OwnerName);
		return;
	}

	// 重新启用物理模拟
	if (!RootMeshComponent->IsSimulatingPhysics())
	{
		RootMeshComponent->SetSimulatePhysics(true);
	}

	// 恢复碰撞（从QueryOnly恢复到之前保存的状态，通常是QueryAndPhysics）
	RootMeshComponent->SetCollisionEnabled(CachedMeshCollisionEnabled);

	// 恢复动画和Tick（如果需要的话，但通常尸体保持冻结状态）
	// RootMeshComponent->bPauseAnims = 0;
	// RootMeshComponent->SetComponentTickEnabled(true);

	// 如果开启了连续碰撞检测，重新启用
	if (HitReactionData)
	{
		const FDeathRagdollInfo& DeathRagdollInfo = HitReactionData->DeathRagdollInfo;
		if (DeathRagdollInfo.bEnableContinuousCollisionDetection)
		{
			EnableContinuousCollisionDetection(DeathRagdollInfo.DisableContinuousCollisionDetectionTime);
		}
	}

	// 清除关闭物理的标记
	bPhysicsDisabled = false;

	UWorld* World = GetWorld();

#if WITH_EDITOR
	UNeonHitCommon::DebugPrintRagdollPhysicsState(World, Owner, RootMeshComponent, true);
#endif

	// 根据FDeathHitResponseInfo的DisablePhysicsTime参数，设置定时器再次关闭物理响应
	if (HitReactionData && Owner)
	{
		// 判断是主躯体还是断肢，选择对应的配置
		const FDeathHitResponseInfo* DeathHitResponseInfo = nullptr;
		if (Cast<ANeonDismemberPart>(Owner))
		{
			// 断肢使用LimbDeathHitResponse
			DeathHitResponseInfo = &HitReactionData->LimbDeathHitResponse;
		}
		else
		{
			// 主躯体使用MainBodyDeathHitResponse
			DeathHitResponseInfo = &HitReactionData->MainBodyDeathHitResponse;
		}

		if (DeathHitResponseInfo && DeathHitResponseInfo->DisablePhysicsTime > 0.0f)
		{
			// 使用 Tick 替代定时器
			if (World)
			{
				TickState.SetDisablePhysicsDelay(World->GetTimeSeconds(), DeathHitResponseInfo->DisablePhysicsTime);
			}
		}
	}
}

void UDeathRagdollRuntimeInfo::ExitRagdoll()
{
	if (HitReactionData == nullptr || RootMeshComponent == nullptr || Owner == nullptr)
	{
		NEON_UE_LOG(Owner, LogNeonHitReaction, Error, TEXT("[DamageReaction-Death] ExitRagdoll Error, HitReactionData or RootMeshComponent or Owner is null!"));
		return;
	}
	if (!DeathRagdollExecuted)
	{
		NEON_UE_LOG(Owner, LogNeonHitReaction, Error, TEXT("[DamageReaction-Death] ExitRagdoll Error, DeathRagdollExecuted is false!"));
		return;
	}

	// 先统一关闭物理、物理碰撞和CCD（如果之前还开着）
	DisableRagdollPhysics();

	// 重新允许动画与Tick更新（DisableRagdollPhysics 中曾关闭）
	RootMeshComponent->bPauseAnims = 0;
	RootMeshComponent->SetComponentTickEnabled(true);
	UWorld* World = GetWorld();
	// 清理暂停动画的延迟状态
	TickState.ClearPauseAnimDelay();

	if (MeshDefaultCollisionProfileName != NAME_None)
	{
		RootMeshComponent->SetSimulatePhysics(false);
		RootMeshComponent->SetCollisionEnabled(CachedMeshCollisionEnabled);
		RootMeshComponent->SetAnimationMode(EAnimationMode::AnimationBlueprint, true);
		// RootMeshComponent->SetCollisionProfileName(MeshDefaultCollisionProfileName);
		// RootMeshComponent->SetRelativeTransform(CachedMeshRelativeTransform, false, nullptr, ETeleportType::TeleportPhysics);
		RootMeshComponent->SetRelativeTransform(CachedMeshRelativeTransform);
	}
	NEON_UE_LOG(Owner, LogNeonHitReaction, Log, TEXT("[DamageReaction-Death] %s ExitRagdoll Enter"), *Owner->GetName());
	DeathRagdollExecuted = false;
	bPhysicsDisabled = false; // 完全恢复角色状态时，重置物理禁用标记
}

void UDeathRagdollRuntimeInfo::EnableContinuousCollisionDetection(float StopTime)
{
	UWorld* World = GetWorld();
	if (RootMeshComponent && World)
	{
		for (struct FBodyInstance* Body : RootMeshComponent->Bodies)
		{
			if (Body)
			{
				Body->SetUseCCD(true);
			}
		}
		// 使用 Tick 替代定时器
		TickState.SetStopCCDDelay(World->GetTimeSeconds(), StopTime);
	}
}

void UDeathRagdollRuntimeInfo::StopContinuousCollisionDetection()
{
	UWorld* World = GetWorld();
	if (RootMeshComponent && World)
	{
		for (struct FBodyInstance* Body : RootMeshComponent->Bodies)
		{
			if (Body && Body->bUseCCD)
			{
				Body->SetUseCCD(false);
			}
		}
		// 清理停止CCD的延迟状态
		TickState.ClearStopCCDDelay();
	}
}

void UDeathRagdollRuntimeInfo::DelayPauseRootMotionMeshAnim(float PauseTime)
{
	UWorld* World = GetWorld();
	if (RootMeshComponent && World)
	{
		// 使用 Tick 替代定时器
		TickState.SetPauseAnimDelay(World->GetTimeSeconds(), PauseTime);
	}
}

void UDeathRagdollRuntimeInfo::PauseRootMotionMeshAnim()
{
	UWorld* World = GetWorld();
	if (RootMeshComponent && World)
	{
		RootMeshComponent->bPauseAnims = 1;
		NEON_UE_LOG(Owner, LogNeonHitReaction, Log, TEXT("[DamageReaction-Death] DelayPauseRootMotionMeshAnim Enter"))
		// 清理暂停动画的延迟状态
		TickState.ClearPauseAnimDelay();
	}
}

void UDeathRagdollRuntimeInfo::Reset()
{
	ResetDissolveEffect(true);
	TickState.Reset();
	DeathRagdollExecuted = false;
	bDeathApplied = false;
	bPhysicsDisabled = false;
	LastImpulseTime = -1.0f;
}

// ========== 死亡溶解效果实现 ==========

/**
 * @brief 启动死亡溶解效果
 * 
 * 【功能】
 * 创建材质实例动态（MID），初始化溶解参数，启动溶解定时器
 * 
 * 【执行流程】
 * 1. 检查是否启用溶解效果
 * 2. 遍历所有材质，创建MID并检查是否支持溶解参数
 * 3. 初始化溶解值为0（完全不溶解）
 * 4. 根据配置的延迟时间启动溶解定时器
 */
void UDeathRagdollRuntimeInfo::StartDissolveEffect()
{
	// 调用带参数版本，使用默认值 -1.0f（表示使用配置中的延迟时间）
	StartDissolveEffect(-1.0f);
}

void UDeathRagdollRuntimeInfo::StartDissolveEffectWithDelayWhenNoAnim()
{
	if (HitReactionData == nullptr || Owner == nullptr)
	{
		return;
	}

	const FDeathRagdollInfo& DeathRagdollInfo = HitReactionData->DeathRagdollInfo;
	const FDeathDissolveInfo& DissolveInfo = DeathRagdollInfo.DissolveInfo;
	
	// 使用 DissolveDelayWhenNoAnim 作为延迟时间
	const float DissolveDelay = DissolveInfo.DissolveDelayWhenNoAnim;
	UWorld* World = GetWorld();
	
	if (World && DissolveDelay > 0.0f)
	{
		// 使用 Tick 替代定时器，延迟后启动溶解效果
		TickState.SetDissolveDelay(World->GetTimeSeconds(), DissolveDelay);
		NEON_UE_LOG(Owner, LogNeonHitReaction, Verbose, TEXT("[DamageReaction-Death][Dissolve] %s Will start dissolve after delay (%.2f seconds) - No Death Anim or Enter Ragdoll directly"),
			*Owner->GetName(), DissolveDelay);
	}
	else if (World)
	{
		// 延迟为0，立即启动
		StartDissolveEffect();
	}
}

void UDeathRagdollRuntimeInfo::StartDissolveEffect(float OverrideDelayTime)
{
	// 如果已经完成溶解，直接跳过
	if (bDissolveFinished)
	{
		return;
	}
	
	if (HitReactionData == nullptr || RootMeshComponent == nullptr || Owner == nullptr)
	{
		NEON_UE_LOG(Owner, LogNeonHitReaction, Warning, TEXT("[DamageReaction-Death][Dissolve] StartDissolveEffect Error, HitReactionData or RootMeshComponent or Owner is null!"));
		return;
	}

	const FDeathRagdollInfo& DeathRagdollInfo = HitReactionData->DeathRagdollInfo;
	const FDeathDissolveInfo& DissolveInfo = DeathRagdollInfo.DissolveInfo;
	
	// 如果提供了覆盖延迟时间，使用它；否则使用配置中的延迟时间
	float ActualDelayTime = (OverrideDelayTime >= 0.0f) ? OverrideDelayTime : DissolveInfo.DissolveStartDelay;

	// 检查是否启用溶解效果
	if (!DissolveInfo.bEnableDissolveEffect)
	{
		return;
	}

	
	// 如果已经初始化过材质（bDissolveStarted 为 true），但还没有真正开始溶解（DissolveStartTime <= 0），
	// 说明之前设置了延迟，现在延迟时间到了，应该真正开始溶解
	bool bAlreadyInitialized = bDissolveStarted;
	
	// 如果已经初始化过，跳过材质初始化步骤，直接开始溶解
	if (!bAlreadyInitialized)
	{
		// 清空之前的材质引用
		DissolveMaterials.Empty();

		// 遍历所有材质，创建MID并检查是否支持溶解参数
		int32 MaterialCount = RootMeshComponent->GetNumMaterials();
		int32 ValidMaterialCount = 0;

		for (int32 MaterialIndex = 0; MaterialIndex < MaterialCount; MaterialIndex++)
		{
			UMaterialInterface* Material = RootMeshComponent->GetMaterial(MaterialIndex);
			if (!Material)
			{
				continue;
			}

			// 尝试获取或创建材质实例动态
			UMaterialInstanceDynamic* MID = Cast<UMaterialInstanceDynamic>(Material);
			if (!MID)
			{
				// 创建新的MID
				MID = UMaterialInstanceDynamic::Create(Material, Owner);
				if (MID)
				{
					RootMeshComponent->SetMaterial(MaterialIndex, MID);
				}
			}

			if (MID)
			{
				// 检查材质是否有溶解参数
				float TestValue = 0.0f;
				if (MID->GetScalarParameterValue(NeonDissolveConstants::DISSOLVE_PARAMETER_NAME, TestValue))
				{
					// 材质支持溶解参数，添加到数组
					DissolveMaterials.Add(MID);
					// 初始化溶解值为最小值（完全不溶解）
					MID->SetScalarParameterValue(NeonDissolveConstants::DISSOLVE_PARAMETER_NAME, NeonDissolveConstants::DISSOLVE_MIN_VALUE);
					// 设置溶解距离到材质参数
					float CalculatedDissolveDistance = CalculateDissolveDistance(DissolveInfo);
					MID->SetScalarParameterValue(NeonDissolveConstants::FADE_DISTANCE_PARAMETER_NAME, CalculatedDissolveDistance);
					ValidMaterialCount++;

				}
			}
		}

		if (ValidMaterialCount == 0)
		{
			NEON_UE_LOG(Owner, LogNeonHitReaction, Warning, TEXT("[DamageReaction-Death][Dissolve] %s StartDissolveEffect Warning, No materials support dissolve parameter: %s. Marking as finished immediately."),
				*Owner->GetName(), *NeonDissolveConstants::DISSOLVE_PARAMETER_NAME.ToString());
			// 如果没有材质支持溶解参数，直接标记为已完成（因为没有材质需要溶解）
			FinishDissolveEffect();
			return;
		}

		// 标记已初始化溶解材质
		bDissolveStarted = true;

		// 自动计算溶解距离
		float CalculatedDissolveDistance = CalculateDissolveDistance(DissolveInfo);

		// 自动计算溶解时长
		CalculatedDissolveDuration = CalculateDissolveDuration(CalculatedDissolveDistance);

		if (!bAlreadyInitialized)
		{
			NEON_UE_LOG(Owner, LogNeonHitReaction, Verbose, TEXT("[DamageReaction-Death][Dissolve] %s StartDissolveEffect Success, ValidMaterialCount:%d, DissolveParameterName:%s, CalculatedDistance:%.2f, CalculatedDuration:%.2f, StartDelay:%.2f"),
				*Owner->GetName(), DissolveMaterials.Num(), *NeonDissolveConstants::DISSOLVE_PARAMETER_NAME.ToString(),
				CalculatedDissolveDistance, CalculatedDissolveDuration, ActualDelayTime);

#if WITH_EDITOR
			// 屏幕调试信息输出（仅在编辑器运行时）
			if (CVarNeonDissolveDebugInfo.GetValueOnGameThread() && GEngine)
			{
				const FString ConfigTableName = HitReactionData ? HitReactionData->GetName() : TEXT("None");
				const FString DissolveStatus = DissolveInfo.bEnableDissolveEffect ? TEXT("Enabled") : TEXT("Disabled");
				const FString AnimTiming = DissolveInfo.bDissolveOnAnimationEnd ? TEXT("After Anim") : TEXT("Before Anim");
				// 使用计算出的溶解时长
				const FString DebugMsg = FString::Printf(TEXT("[Dissolve Start] Object: %s | Config: %s | Status: %s | Timing: %s | Duration: %.2fs"),
					*Owner->GetName(), *ConfigTableName, *DissolveStatus, *AnimTiming, CalculatedDissolveDuration);
				GEngine->AddOnScreenDebugMessage(-1, 10.0f, FColor::Cyan, DebugMsg);
			}
#endif
		}
	}

	// 根据配置的延迟时间设置溶解延迟状态或立即开始溶解（由 Tick 处理）
	UWorld* World = GetWorld();
	if (World)
	{
		if (ActualDelayTime > 0.0f)
		{
			// 有延迟，使用 Tick 延迟启动
			TickState.SetDissolveDelay(World->GetTimeSeconds(), ActualDelayTime);
		}
		else
		{
			// 无延迟，立即开始更新
			DissolveStartTime = World->GetTimeSeconds();
			
			// 广播溶解效果启动委托（在真正开始更新溶解进度时广播，供外部监听，如 ANeonDismemberPart）
			OnDissolveEffectStarted.Broadcast();
		}
	}
}

/**
 * @brief 更新溶解进度
 * 
 * 【功能】
 * 逐帧更新所有材质的溶解参数值，实现溶解效果。整个溶解过程由配置的 DissolveDuration 参数控制。
 * 
 * 【执行流程】
 * 1. 计算从开始溶解到当前经过的时间（ElapsedTime）
 * 2. 根据配置的溶解总时长（DissolveDuration）计算时间进度（0.0 → 1.0）
 * 3. 使用 Clamp 函数确保时间进度在有效范围内（0.0 - 1.0）
 * 4. 通过 Lerp 函数将时间进度映射到溶解值范围（DissolveMinValue → DissolveMaxValue）
 * 5. 更新所有材质的溶解参数
 * 6. 检查溶解是否完成（通过多个条件判断）
 * 
 * 【重要说明 - 视觉表现与数学进度的差异】
 * - 在视觉表现上，怪物完全溶解入地的时间可能远小于 DissolveDuration 配置值
 * - TimeProgress 虽然在数学上可以达到 1.0，但在实际表现中，怪物可能在 TimeProgress 很小（如 0.1）时就已完全溶解入地
 * - TimeProgress = 1.0 并不意味着怪物此时才完全溶解，而是材质参数变化的完整过程
 * - 因此需要 BoundsBasedDissolveTime 作为额外的触发条件，确保怪物在视觉上完全溶解后及时完成溶解效果
 * 
 * 【参数说明】
 * - DissolveDuration: 溶解总时长（秒），控制材质参数变化的持续时间（可能远长于视觉上完全溶解的时间）
 * - DissolveMinValue: 溶解参数最小值（初始值，完全不溶解时的值）
 * - DissolveMaxValue: 溶解参数最大值（完全溶解时的值）
 * - BoundsBasedDissolveTime: 基于怪物Bounds Size计算的溶解时间（1.0-5.0秒），用于判断怪物是否已在视觉上完全溶解入地
 */
void UDeathRagdollRuntimeInfo::UpdateDissolveEffect()
{
	// 如果已经完成溶解，直接跳过
	if (bDissolveFinished)
	{
		return;
	}

	if (HitReactionData == nullptr)
	{
		FinishDissolveEffect();
		return;
	}

	// 如果材质列表为空，说明没有材质支持溶解，直接标记为已完成
	if (DissolveMaterials.Num() == 0)
	{
		FinishDissolveEffect();
		return;
	}

	const FDeathRagdollInfo& DeathRagdollInfo = HitReactionData->DeathRagdollInfo;
	const FDeathDissolveInfo& DissolveInfo = DeathRagdollInfo.DissolveInfo;
	UWorld* World = GetWorld();
	if (!World)
	{
		FinishDissolveEffect();
		return;
	}

	// 步骤1：计算从开始溶解到当前经过的时间
	float CurrentTime = World->GetTimeSeconds();
	float ElapsedTime = CurrentTime - DissolveStartTime;

	// 步骤2：根据计算出的溶解时长（CalculatedDissolveDuration）计算时间进度
	// Clamp 函数确保时间进度在 0.0 - 1.0 范围内，防止超出配置的溶解总时长
	// 注意：TimeProgress 虽然在数学上可以达到 1.0，但在视觉表现上，怪物可能早在 TimeProgress 较小（如 0.1）时就已经完全溶解入地
	// 因此 TimeProgress = 1.0 并不意味着怪物此时才完全溶解，而是材质参数变化的完整过程
	// 当 ElapsedTime >= CalculatedDissolveDuration 时，TimeProgress 被限制为 1.0（表示材质参数变化完成）
	float TimeProgress = FMath::Clamp(ElapsedTime / CalculatedDissolveDuration, 0.0f, 1.0f);

	// 步骤3：将时间进度（0.0 → 1.0）映射到溶解值范围（DissolveMinValue → DissolveMaxValue）
	// 当 TimeProgress = 0.0 时，DissolveAmount = DISSOLVE_MIN_VALUE（初始状态，完全不溶解）
	// 当 TimeProgress = 1.0 时，DissolveAmount = DISSOLVE_MAX_VALUE（材质参数达到最大值）
#pragma region 溶解进度更新和完成检查

	// 注意：视觉上完全溶解可能在 TimeProgress 很小（如 0.1）时就已经完成，此时 DissolveAmount 还未达到 DISSOLVE_MAX_VALUE
	float DissolveAmount = FMath::Lerp(NeonDissolveConstants::DISSOLVE_MIN_VALUE, NeonDissolveConstants::DISSOLVE_MAX_VALUE, TimeProgress);

	// 步骤4：更新所有材质的溶解参数
	// 使用配置的 DISSOLVE_PARAMETER_NAME 参数名和计算出的 DissolveAmount 值
	for (UMaterialInstanceDynamic* MID : DissolveMaterials)
	{
		if (MID && IsValid(MID))
		{
			MID->SetScalarParameterValue(NeonDissolveConstants::DISSOLVE_PARAMETER_NAME, DissolveAmount);
		}
	}

	// 步骤5：检查溶解是否完成
	// 当满足以下任一条件时，表示溶解过程已完成：
	// 1. 溶解值达到或超过配置的最大值（DISSOLVE_MAX_VALUE）- 材质参数达到最大值
	// 2. 经过的时间达到计算出的溶解时长（CalculatedDissolveDuration）- 材质参数变化的完整过程完成
	// 此时停止定时器更新并清理资源
	if (DissolveAmount >= NeonDissolveConstants::DISSOLVE_MAX_VALUE ||
		ElapsedTime >= CalculatedDissolveDuration)
	{
		FinishDissolveEffect();
	}

#pragma endregion
}

bool UDeathRagdollRuntimeInfo::IsDissolveStarted() const
{
	return bDissolveStarted;
}

bool UDeathRagdollRuntimeInfo::IsDissolveFinished() const
{
	return bDissolveFinished;
}

float UDeathRagdollRuntimeInfo::GetDissolveStartTime() const
{
	return DissolveStartTime;
}

/**
 * @brief 完成溶解效果
 * 
 * 【功能】
 * 停止溶解定时器，清理材质引用
 * 
 * 【执行流程】
 * 1. 停止定时器
 * 2. 清理材质引用
 * 3. 重置标志
 */
float UDeathRagdollRuntimeInfo::CalculateDissolveDistance(const FDeathDissolveInfo& DissolveInfo) const
{
	// 如果配置了正数距离，直接使用配置值
	if (DissolveInfo.DissolveDistance > 0.0f)
	{
		return DissolveInfo.DissolveDistance;
	}

	// 【暂时禁用自动计算】配置值为 0 或负数时，自动计算功能已暂时禁用，返回默认值 150
	// 配置值为 0 或负数，启用自动计算，基于 Actor Bounds 计算
	/*if (Owner && IsValid(Owner))
	{
		FVector Origin;
		FVector BoxExtent;
		Owner->GetActorBounds(false, Origin, BoxExtent);

		// 使用 Z 轴（高度）作为溶解距离
		// BoxExtent 是半轴，需要乘以 2 得到完整高度
		float CalculatedDistance = BoxExtent.Z * 2.0f;

		UE_LOG(LogNeonHitReaction, Verbose, TEXT("[Dissolve] CalculateDissolveDistance: Auto calculated from Bounds, Distance=%.2f"),
			CalculatedDistance);

		return CalculatedDistance;
	}

	// Actor 无效，返回 0（不溶解）
	UE_LOG(LogNeonHitReaction, Warning, TEXT("[Dissolve] CalculateDissolveDistance Warning, Owner is invalid, returning 0"));

	return 0.0f;*/

	// 自动计算已禁用，返回默认值
	return 150.0f;
}

float UDeathRagdollRuntimeInfo::CalculateDissolveDuration(float DissolveDistance) const
{
	 // 边界检查
	 if (DissolveDistance <= 0.0f)
	 {
 		return 0.0f;
	 }

	 // 获取全局溶解速度
	 const UNeonHitSettings* HitSettings = UNeonHitSettings::Get();
	 if (!HitSettings || HitSettings->DissolveSpeed <= 0.0f)
	 {
		 NEON_UE_LOG(Owner, LogNeonHitReaction, Warning, TEXT("[DamageReaction-Death][Dissolve] CalculateDissolveDuration Warning, DissolveSpeed is invalid"));
 		return 0.0f;
	 }

	 // 计算溶解时长
	 float CalculatedDuration = DissolveDistance / HitSettings->DissolveSpeed;

	 // 限制范围
	 CalculatedDuration = FMath::Clamp(CalculatedDuration, 0.1f, 30.0f);

	 NEON_UE_LOG(Owner, LogNeonHitReaction, Verbose, TEXT("[DamageReaction-Death][Dissolve] CalculateDissolveDuration: Distance=%.2f, Speed=%.2f, Duration=%.2f"),
 		DissolveDistance, HitSettings->DissolveSpeed, CalculatedDuration);

	 return CalculatedDuration;
}

void UDeathRagdollRuntimeInfo::FinishDissolveEffect()
{
	// 清理溶解相关的延迟状态

	TickState.ClearDissolveDelay();
	DissolveStartTime = 0.0f;

	// 同时清理用于延迟关闭Ragdoll物理的状态，避免溶解结束后仍然触发 ExitRagdoll
	TickState.ClearDisablePhysicsDelay();
	
#pragma region 溶解完成处理
	
	// 在清理材质引用之前，先将所有材质的溶解参数设置为最大值，确保瞬间完成溶解值
	if (HitReactionData != nullptr && DissolveMaterials.Num() > 0)
	{
		const FDeathRagdollInfo& DeathRagdollInfo = HitReactionData->DeathRagdollInfo;
		const FDeathDissolveInfo& DissolveInfo = DeathRagdollInfo.DissolveInfo;
		
		// 遍历所有材质，将溶解参数设置为消失值
		for (UMaterialInstanceDynamic* MID : DissolveMaterials)
		{
			if (MID && IsValid(MID))
			{
				MID->SetScalarParameterValue(NeonDissolveConstants::DISSOLVE_PARAMETER_NAME, NeonDissolveConstants::DISSOLVE_DISAPPEAR_VALUE);
			}
		}
	}

#pragma endregion

	// 清理材质引用
	DissolveMaterials.Empty();

	// 重置标志
	bDissolveStarted = false;
	DissolveStartTime = 0.0f;
	CalculatedDissolveDuration = 0.0f;
	
	// 标记溶解已完成
	bDissolveFinished = true;

	// 溶解完成后，完全关闭物理事件响应（物理模拟和碰撞检测），防止继续接受子弹射击事件
	if (RootMeshComponent && IsValid(RootMeshComponent))
	{
		// 关闭物理模拟
		if (RootMeshComponent->IsSimulatingPhysics())
		{
			RootMeshComponent->SetSimulatePhysics(false);
		}
		
		// 关闭碰撞检测
		RootMeshComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		RootMeshComponent->SetGenerateOverlapEvents(false);
		
		NEON_UE_LOG(Owner, LogNeonHitReaction, Verbose, TEXT("[DamageReaction-Death][Dissolve] %s Closed physics and collision after dissolve finished"),
			*OwnerName);
	}

#if WITH_EDITOR
	// 屏幕调试信息输出（仅在编辑器运行时）
	if (CVarNeonDissolveDebugInfo.GetValueOnGameThread() && GEngine)
	{
		// 使用保存的OwnerName，避免Owner为空时崩溃
		const FString& SafeOwnerName = OwnerName.IsEmpty() ? (Owner ? Owner->GetName() : TEXT("Unknown")) : OwnerName;
		const FString ConfigTableName = HitReactionData ? HitReactionData->GetName() : TEXT("None");
		const FString DebugMsg = FString::Printf(TEXT("[Dissolve End] Object: %s | Config: %s"),
			*SafeOwnerName, *ConfigTableName);
		GEngine->AddOnScreenDebugMessage(-1, 3.0f, FColor::Magenta, DebugMsg);
	}
#endif
}

void UDeathRagdollRuntimeInfo::ResetDissolveEffect(bool bRestoreVisible)
{
	// 清理溶解相关的延迟状态
	TickState.ClearDissolveDelay();
	TickState.ClearDisablePhysicsDelay();
	DissolveStartTime = 0.0f;

	if (bRestoreVisible)
	{
		bool bRestoredFromList = false;
		if (DissolveMaterials.Num() > 0)
		{
			for (UMaterialInstanceDynamic* MID : DissolveMaterials)
			{
				if (MID && IsValid(MID))
				{
					float TestValue = 0.0f;
					if (MID->GetScalarParameterValue(NeonDissolveConstants::DISSOLVE_PARAMETER_NAME, TestValue))
					{
						MID->SetScalarParameterValue(NeonDissolveConstants::DISSOLVE_PARAMETER_NAME, NeonDissolveConstants::DISSOLVE_MIN_VALUE);
						bRestoredFromList = true;
					}
				}
			}
		}

		if (!bRestoredFromList && RootMeshComponent)
		{
			const int32 MaterialCount = RootMeshComponent->GetNumMaterials();
			for (int32 MaterialIndex = 0; MaterialIndex < MaterialCount; ++MaterialIndex)
			{
				UMaterialInstanceDynamic* MID = Cast<UMaterialInstanceDynamic>(RootMeshComponent->GetMaterial(MaterialIndex));
				if (!MID || !IsValid(MID))
				{
					continue;
				}

				float TestValue = 0.0f;
				if (MID->GetScalarParameterValue(NeonDissolveConstants::DISSOLVE_PARAMETER_NAME, TestValue))
				{
					MID->SetScalarParameterValue(NeonDissolveConstants::DISSOLVE_PARAMETER_NAME, NeonDissolveConstants::DISSOLVE_MIN_VALUE);
				}
			}
		}
	}

	DissolveMaterials.Empty();
	bDissolveStarted = false;
	bDissolveFinished = false;
	CalculatedDissolveDuration = 0.0f;
}
#pragma endregion

#pragma region NeonHitSetting
UNeonHitSettings::UNeonHitSettings(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
}


const FDamageTypeWithReaction* UNeonHitSettings::GetDamageTypeWithReaction(const FGameplayTag& DamageTypeTag) const
{
	const FDamageTypeWithReaction* DamageTypeWithReaction = DamageTypeWithReactions.FindByKey(DamageTypeTag);
	if(DamageTypeWithReaction)
		return DamageTypeWithReaction;
	else
		return &DefaultHitReaction;
}
#pragma endregion

FString FDamageTypeWithReaction::ToString() const
{
	return FString::Printf(TEXT("DamageTypeTag:%s DamageType:%d DamageCalculationMethod:%d EnableBodypartDismembered:%d EnableBodypartDestroyed:%d EnableSpecialDeathEffects:%d EnableHitAnimReaction:%d IgnoreTeamOrSizeLimit:%d"),
		*DamageTypeTag.ToString(),
		DamageType,
		DamageCalculationMethod,
		bEnableBodypartDismembered,
		bEnableBodypartDestroyed,
		bEnableSpecialDeathEffects,
		bEnableHitAnimReaction,
		IgnoreTeamOrSizeLimit);
}

#pragma region NeonHitCommon
UNeonHitCommon::UNeonHitCommon(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
}


UHitReactionComponent* UNeonHitCommon::GetHitReactionComponent(AActor* Actor)
{
	if (ANeonCharacterBase* Character = Cast<ANeonCharacterBase>(Actor))
	{
		return Character->GetHitReactionComponent();
	}
	return nullptr;
}


UDeathRagdollRuntimeInfo* UNeonHitCommon::GetDeathRagdollRuntimeInfo(AActor* Actor)
{
	if (UHitReactionComponent* HitReactionComp = GetHitReactionComponent(Actor))
	{
		return HitReactionComp->GetDeathRagdollRuntimeInfo();
	}
	// 检查是否是断肢（ANeonDismemberPart）
	if (ANeonDismemberPart* DismemberPart = Cast<ANeonDismemberPart>(Actor))
	{
		return DismemberPart->GetDeathRagdollRuntimeInfo();
	}
	return nullptr;
}

#if HIT_WITH_NEW_PLAN == 0
FBodyPartRuntimeInfo& UNeonHitCommon::FindOrAddElementByName(TArray<FBodyPartRuntimeInfo>& Array, const FName& SearchName)
{
	FBodyPartRuntimeInfo* pRuntimeInfo = Array.FindByKey(SearchName);
	if (pRuntimeInfo)
	{
		return *pRuntimeInfo;
	}
	else
	{
		FBodyPartRuntimeInfo& RuntimeInfo = Array.AddDefaulted_GetRef();
		RuntimeInfo.SocketName = SearchName;
		return RuntimeInfo;
	}
}
#endif

void UNeonHitCommon::GetAllChildBonesRecursive(const FReferenceSkeleton& RefSkeleton, int32 ParentBoneIndex, TArray<FName>& OutChildBones)
{
	// 获取当前骨骼的直接子骨骼
	TArray<int32> ChildBoneIndices;
	RefSkeleton.GetDirectChildBones(ParentBoneIndex, ChildBoneIndices);

	// 遍历所有直接子骨骼
	for (int32 ChildBoneIndex : ChildBoneIndices)
	{
		// 获取子骨骼的名称
		FName ChildBoneName = RefSkeleton.GetBoneName(ChildBoneIndex);
		OutChildBones.Add(ChildBoneName);

		// 递归获取子骨骼的子骨骼
		GetAllChildBonesRecursive(RefSkeleton, ChildBoneIndex, OutChildBones);
	}
}

TArray<FName> UNeonHitCommon::GetAllChildBones(const USkeletalMesh* SkeletalMesh, const FName& BoneName)
{
	TArray<FName> ChildBones;

	if (!SkeletalMesh || !SkeletalMesh->GetSkeleton())
	{
		return ChildBones;
	}

	const FReferenceSkeleton& RefSkeleton = SkeletalMesh->GetSkeleton()->GetReferenceSkeleton();
	int32 BoneIndex = RefSkeleton.FindBoneIndex(BoneName);

	if (BoneIndex == INDEX_NONE)
	{
		return ChildBones;
	}

	// 递归获取所有子骨骼
	UNeonHitCommon::GetAllChildBonesRecursive(RefSkeleton, BoneIndex, ChildBones);

	return ChildBones;
}

bool UNeonHitCommon::AreArraysEqualUnordered(const TArray<FName>& ArrayA, const TArray<FName>& ArrayB)
{
	// 快速检查：大小不同直接返回false
	if (ArrayA.Num() != ArrayB.Num())
	{
		return false;
	}

	// 转换为TSet自动去重并忽略顺序
	TSet<FName> SetA(ArrayA);
	TSet<FName> SetB(ArrayB);

	// 再次检查大小（处理重复元素情况）
	if (SetA.Num() != SetB.Num())
	{
		return false;
	}

	// 遍历检查所有元素
	for (const FName& Name : SetA)
	{
		if (!SetB.Contains(Name))
		{
			return false;
		}
	}

	return true;
}

bool UNeonHitCommon::ContainsAllElements(const TArray<FName>& ArrayA, const TArray<FName>& ArrayB)
{
	if (ArrayB.Num() == 0) 
		return true;  // 空集总是被包含
	if (ArrayA.Num() < ArrayB.Num()) 
		return false;  // 快速失败

	const TSet<FName> ContainerSet(ArrayA);

	for (const FName& Element : ArrayB)
	{
		if (!ContainerSet.Contains(Element)) 
			return false;
	}
	return true;
}

#if HIT_WITH_NEW_PLAN == 0
void UNeonHitCommon::InitBodyPartRuntimeInfo(UHitReactionDataAsset* HitReactionData, const TArray<FName>& IncludedBones, TArray<FBodyPartRuntimeInfo>& BodyPartRuntimeInfos)
{
	if (HitReactionData && IncludedBones.Num() > 0)
	{
		const FBodyPartGlobalDefaultInfo& GlobalDefaultInfo = HitReactionData->GlobalDefaultInfo;
		TArray<FBodyPartInfo>& SeparateParts = HitReactionData->SeparateBodyParts;
		for (int Index = 0; Index < SeparateParts.Num(); ++Index)
		{// 单体部位初始化，只需存放部位索引和血量

			if (IncludedBones.Contains(SeparateParts[Index].SocketName))
			{
				FBodyPartRuntimeInfo& BodyPartRuntimeInfo = UNeonHitCommon::FindOrAddElementByName(BodyPartRuntimeInfos, SeparateParts[Index].SocketName);
				BodyPartRuntimeInfo.BodyPartName = SeparateParts[Index].CustomBodyPartName;
				const FBodyPartHitInfo& BodyPartHitInfo = SeparateParts[Index].HitInfo;
				BodyPartRuntimeInfo.CurrentHealth = BodyPartHitInfo.MaxHealth;
				BodyPartRuntimeInfo.MaxHealth = BodyPartHitInfo.MaxHealth;
				BodyPartRuntimeInfo.SeparateBodyPartIndex = Index;

				if(BodyPartHitInfo.PartDamageMultip >= 0.f)
					BodyPartRuntimeInfo.PartDamageMultip = BodyPartHitInfo.PartDamageMultip;
				else
					BodyPartRuntimeInfo.PartDamageMultip = GlobalDefaultInfo.DefaultPartDamageMultip;

				if(BodyPartHitInfo.MainDamageMultip >= 0.f)
					BodyPartRuntimeInfo.MainDamageMultip = BodyPartHitInfo.MainDamageMultip;
				else
					BodyPartRuntimeInfo.MainDamageMultip = GlobalDefaultInfo.DefaultMainDamageMultip;

				if(BodyPartHitInfo.ArmorLevel >= 0)
					BodyPartRuntimeInfo.ArmorLevel = BodyPartHitInfo.ArmorLevel;
				else
					BodyPartRuntimeInfo.ArmorLevel = GlobalDefaultInfo.DefaultArmorLevel;

				if(BodyPartHitInfo.ExplosionResistanceFactor >= 0.f)
					BodyPartRuntimeInfo.ExplosionResistanceFactor = BodyPartHitInfo.ExplosionResistanceFactor;
				else
					BodyPartRuntimeInfo.ExplosionResistanceFactor = GlobalDefaultInfo.DefaultExplosionResistanceFactor;
			}
		}

		TArray<FCombinedBodyPartInfo>& CombinationParts = HitReactionData->CombinationBodyParts;
		for (int Index = 0; Index < CombinationParts.Num(); ++Index)
		{// 组合部位初始化，只需存放部位索引和血量
			for (const FName& SocketName : CombinationParts[Index].CombinedSocketNames)
			{
				if (IncludedBones.Contains(SocketName))
				{
					FBodyPartRuntimeInfo& BodyPartRuntimeInfo = UNeonHitCommon::FindOrAddElementByName(BodyPartRuntimeInfos, SocketName);
					BodyPartRuntimeInfo.BodyPartName = CombinationParts[Index].CustomBodyPartName;
					BodyPartRuntimeInfo.CurrentHealth = CombinationParts[Index].HitInfo.MaxHealth;
					BodyPartRuntimeInfo.MaxHealth = CombinationParts[Index].HitInfo.MaxHealth;
					BodyPartRuntimeInfo.CombinationBodyPartIndex = Index;
					const FBodyPartHitInfo& BodyPartHitInfo = CombinationParts[Index].HitInfo;

					if (BodyPartHitInfo.PartDamageMultip >= 0.f)
						BodyPartRuntimeInfo.PartDamageMultip = BodyPartHitInfo.PartDamageMultip;
					else if (BodyPartRuntimeInfo.SeparateBodyPartIndex < 0)
					{
						BodyPartRuntimeInfo.PartDamageMultip = GlobalDefaultInfo.DefaultPartDamageMultip;
					}

					if(BodyPartHitInfo.MainDamageMultip >= 0.f)
						BodyPartRuntimeInfo.MainDamageMultip = BodyPartHitInfo.MainDamageMultip;
					else if (BodyPartRuntimeInfo.SeparateBodyPartIndex < 0)
					{
						BodyPartRuntimeInfo.MainDamageMultip = GlobalDefaultInfo.DefaultMainDamageMultip;
					}

					if (BodyPartHitInfo.ArmorLevel >= 0)
						BodyPartRuntimeInfo.ArmorLevel = BodyPartHitInfo.ArmorLevel;
					else if (BodyPartRuntimeInfo.SeparateBodyPartIndex < 0)
					{
						BodyPartRuntimeInfo.ArmorLevel = GlobalDefaultInfo.DefaultArmorLevel;
					}

					if (BodyPartHitInfo.ExplosionResistanceFactor >= 0.f)
						BodyPartRuntimeInfo.ExplosionResistanceFactor = BodyPartHitInfo.ExplosionResistanceFactor;
					else if (BodyPartRuntimeInfo.SeparateBodyPartIndex < 0)
					{
						BodyPartRuntimeInfo.ExplosionResistanceFactor = GlobalDefaultInfo.DefaultExplosionResistanceFactor;
					}
				}
			}
		}
	}
}

void UNeonHitCommon::InitBodyPartMaterial(const UHitReactionDataAsset* HitReactionData, USkeletalMeshComponent* ParentMesh, TArray<FBodyPartRuntimeInfo>& BodyPartRuntimeInfos)
{
	if(HitReactionData == nullptr || ParentMesh == nullptr)
		return;

	// 获取Mesh资源
	auto SkeletalMesh = ParentMesh->GetSkeletalMeshAsset();
	if (SkeletalMesh == nullptr)
	{
		return;
	}

	// 获取所有材质插槽
	const TArray<FSkeletalMaterial>& AllMaterials = SkeletalMesh->GetMaterials();
	if (HitReactionData->ReplaceDismemberPartInfo.InvisableStateMaterial != nullptr && HitReactionData->ReplaceDismemberPartInfo.VisableStateMaterial != nullptr &&
		!HitReactionData->ReplaceDismemberPartInfo.GoreStateSearchKeyword.IsEmpty() && !HitReactionData->ReplaceDismemberPartInfo.NormalStateSearchKeyword.IsEmpty())
	{// 避免每个怪都做这样的初始化
		// 材质插槽初始化
		for (FBodyPartRuntimeInfo& BodyPartRuntimeInfo : BodyPartRuntimeInfos)
		{
			const FString& BoneName = BodyPartRuntimeInfo.SocketName.ToString();
			for (const FSkeletalMaterial& Material : AllMaterials)
			{
				const FString& MaterialSlotName = Material.MaterialSlotName.ToString();
				if (MaterialSlotName.Contains(BoneName, ESearchCase::IgnoreCase))
				{
					if (MaterialSlotName.Contains(HitReactionData->ReplaceDismemberPartInfo.GoreStateSearchKeyword, ESearchCase::IgnoreCase))
					{
						BodyPartRuntimeInfo.DismemberMeshMaterialSlotName = FName(MaterialSlotName);
						BodyPartRuntimeInfo.DismemberMeshVisableStateMaterial = Material.MaterialInterface;
					}
					if (MaterialSlotName.Contains(HitReactionData->ReplaceDismemberPartInfo.NormalStateSearchKeyword, ESearchCase::IgnoreCase))
					{
						BodyPartRuntimeInfo.NormalMeshMaterialSlotName = FName(MaterialSlotName);
						BodyPartRuntimeInfo.NormalMeshVisableStateMaterial = Material.MaterialInterface;
					}
				}
			}
			if (const FBoneSocketWithMaterialSlot* BoneSocketWithMaterialSlot = HitReactionData->ReplaceDismemberPartInfo.BoneSocketWithMaterialSlots.FindByKey(FName(BoneName)))
			{// 如果有配置，则覆盖计算的结果
				if (!BoneSocketWithMaterialSlot->DismemberMeshMaterialSlotName.IsNone() && !BoneSocketWithMaterialSlot->NormalMeshMaterialSlotName.IsNone())
				{
					BodyPartRuntimeInfo.DismemberMeshMaterialSlotName = BoneSocketWithMaterialSlot->DismemberMeshMaterialSlotName;
					BodyPartRuntimeInfo.NormalMeshMaterialSlotName = BoneSocketWithMaterialSlot->NormalMeshMaterialSlotName;
				}
			}
		}
	}
}
#endif

void UNeonHitCommon::BodyPartDismemberImpl(UWorld* RefWorld, USkeletalMeshComponent* ParentMesh, UHitReactionDataAsset* HitReactionData, const FName& BoneName, const FVector& HitDirection, float DiffImpulse, TArray<FName>& BrokenBones)
{
	if (RefWorld && ParentMesh && HitReactionData && HitReactionData->DismemberPartClass)
	{
		//const FTransform& ActorSpawnTransfrom = ParentMesh->GetSocketTransform(BoneName);
		const FTransform& ActorSpawnTransfrom = ParentMesh->GetComponentTransform();
		FActorSpawnParameters SpawnParameters;
		ANeonDismemberPart* NeonDismemberPart = RefWorld->SpawnActorDeferred<ANeonDismemberPart>(HitReactionData->DismemberPartClass, ActorSpawnTransfrom, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn);

		if (NeonDismemberPart)
		{
			TArray<FName> IncludedBones = GetAllChildBones(ParentMesh->GetSkeletalMeshAsset(), BoneName);
			IncludedBones.Add(BoneName);
			NeonDismemberPart->ApplyDismember(HitReactionData, ParentMesh, IncludedBones, BoneName, HitDirection, DiffImpulse, BrokenBones);

			// 修正Mesh位置
			//UNeonHitCommon::CopyPoseFromSkeletalComponent(ParentMesh, NeonDismemberPart->GetMesh());

			//Add bone name to BrokenBones Array
			BrokenBones.Add(BoneName);

			// Hide the Limb of Character's Mesh
			ParentMesh->HideBoneByName(BoneName, EPhysBodyOp::PBO_Term);
			ParentMesh->BreakConstraint(FVector(0), FVector(0), BoneName);

			NeonDismemberPart->FinishSpawning(ActorSpawnTransfrom);
		}
	}
}

void UNeonHitCommon::BodyPartDestoriedImpl(UWorld* RefWorld, USkeletalMeshComponent* ParentMesh, UHitReactionDataAsset* HitReactionData, TArray<FBodyPartRuntimeInfo>& BodyPartRuntimeInfos, int32 DestoriedBoneIndex, const FVector& HitLocation, TArray<FName>& BrokenBones, TMap<FString, TObjectPtr<UMaterialInstanceDynamic>>& MaterialMaskMap)
{
	if(RefWorld == nullptr || ParentMesh == nullptr || HitReactionData == nullptr || BodyPartRuntimeInfos.Num() <= DestoriedBoneIndex)
		return;
#if HIT_WITH_NEW_PLAN == 0
	if (BodyPartRuntimeInfos.Num() > DestoriedBoneIndex && ParentMesh && !BodyPartRuntimeInfos[DestoriedBoneIndex].AlreadyDestoried)

#else
	if (BodyPartRuntimeInfos.Num() > DestoriedBoneIndex && ParentMesh)
#endif
	{
#if HIT_WITH_NEW_PLAN == 0
		const FName& BoneName = BodyPartRuntimeInfos[DestoriedBoneIndex].SocketName;
#endif
		const FBodyPartHitInfo* pBodyPartHitInfo = BodyPartRuntimeInfos[DestoriedBoneIndex].GetBodyPartHitInfo(HitReactionData);
		if (pBodyPartHitInfo && pBodyPartHitInfo->bCanBeDestroyed)
		{
			const FDestoriedPartInfo& DestoriedPartInfo = pBodyPartHitInfo->DestoriedPartInfo;

			if (!DestoriedPartInfo.bEnableDestructionEffects)
			{// 不用做任何部位破坏表现
				return;
			}

			if (DestoriedPartInfo.bHideBoneWhenDestroyed)
			{
				const FHideDestoriedBodyPartInfo& HideDestoriedBodyPartInfo = DestoriedPartInfo.HideDestoriedBodyPartInfo;
				// 需要隐藏的骨骼
				TArray<FName> HiddenBones = BodyPartRuntimeInfos[DestoriedBoneIndex].GetActuralHiddenBonesFromDestory(HitReactionData);
				for (const FName& HideBone : HiddenBones)
				{
					ParentMesh->HideBoneByName(HideBone, EPhysBodyOp::PBO_Term);
					ParentMesh->BreakConstraint(FVector(0), FVector(0), HideBone);

					BrokenBones.Add(HideBone);
				}

				// 播放部位破坏特效
				if (RefWorld->GetNetMode() != ENetMode::NM_DedicatedServer)
				{
					FVector TmpHitLocation = HitLocation;
					if (TmpHitLocation.IsNearlyZero() && HiddenBones.Num() > 0)
					{
						// 如果真的有范围伤害走到这里，需要和策划进一步讨论规则，比如部位破坏的时候，有多个隐藏骨骼，这时候应该在哪里播破坏特效，或者再添加一个骨骼插槽配置
						TmpHitLocation = ParentMesh->GetSocketLocation(HiddenBones[0]);
					}

					BodyPartRuntimeInfos[DestoriedBoneIndex].PlayTargetTypeEffect(ParentMesh->GetOwner(), HitReactionData, EHitReactionEffectType::BodyDestory, TmpHitLocation, FRotator(FMath::RandRange(-180.0f, 180.0f), FMath::RandRange(-180.0f, 180.0f), FMath::RandRange(-180.0f, 180.0f)));
					BodyPartRuntimeInfos[DestoriedBoneIndex].PlayTargetTypeSound(ParentMesh->GetOwner(), HitReactionData, ParentMesh->GetOwner(), EHitReactionSoundType::BodyDestory);
					// 判断是否需要播放溅血特效
					if (HideDestoriedBodyPartInfo.bTriggerBloodSplatterWhenDestroyed && HideDestoriedBodyPartInfo.BloodSplatterSocketNames.Num() > 0)
					{
						for (const FName& SplatterSocket : HideDestoriedBodyPartInfo.BloodSplatterSocketNames)
						{
							if (ParentMesh->DoesSocketExist(SplatterSocket))
							{
								const FRotator& BloodRotation = ParentMesh->GetSocketRotation(SplatterSocket);
								const FVector& BloodLocation = ParentMesh->GetSocketLocation(SplatterSocket);
								BodyPartRuntimeInfos[DestoriedBoneIndex].PlayTargetTypeEffect(ParentMesh->GetOwner(), HitReactionData, EHitReactionEffectType::BloodSplatter, ParentMesh, SplatterSocket, EAttachLocation::KeepWorldPosition, BloodLocation, BloodRotation);
							}
						}
					}
				}
			}
			else if (DestoriedPartInfo.bArmorBrokenWhenDestroyed)
			{
				const FReplaceDestoriedBodyPartInfo& ReplaceBodyPartHitInfo = DestoriedPartInfo.ReplaceBodyPartHitInfo;
				TArray<FName> AssociatedSockets = BodyPartRuntimeInfos[DestoriedBoneIndex].GetAssociatedSocketNames(HitReactionData);

				if (RefWorld->GetNetMode() != ENetMode::NM_DedicatedServer && AssociatedSockets.Num() > 0)
				{
					for (const auto& [MaterialSlotName, ReplaceMeshMaterial] : ReplaceBodyPartHitInfo.ReplaceMeshMaterials)
					{// 根据材质插槽名替换材质
						ParentMesh->SetMaterialByName(MaterialSlotName, ReplaceMeshMaterial);
					}

					if (ReplaceBodyPartHitInfo.ReplacePhysicalMaterial && ParentMesh->GetPhysicsAsset())
					{// 如果是组合部位，相关骨骼都需要更改物理材质
						for (const FName& TmpSocketName : AssociatedSockets)
						{
							// 获取物理形体
							FBodyInstance* BodyInst = ParentMesh->GetBodyInstance(TmpSocketName);
							if (BodyInst)
							{
								// 设置物理材质
								BodyInst->SetPhysMaterialOverride(ReplaceBodyPartHitInfo.ReplacePhysicalMaterial);
							}
						}
					}
					if (ReplaceBodyPartHitInfo.IsTriggerArmorBrokenEffect)
					{// 触发破甲特效
						FName TmpSocketName = AssociatedSockets[0];
						if (!ReplaceBodyPartHitInfo.ArmorBrokenEffectSocketName.IsNone())
							TmpSocketName = ReplaceBodyPartHitInfo.ArmorBrokenEffectSocketName;

						const FVector& TmpSpawnLocation = ParentMesh->GetSocketLocation(TmpSocketName) + ReplaceBodyPartHitInfo.ArmorBrokenEffectLocationOffset;
						FRotator TmpSpawnRotation = FRotator(FMath::RandRange(-180.0f, 180.0f), FMath::RandRange(-180.0f, 180.0f), FMath::RandRange(-180.0f, 180.0f));
						if (!ReplaceBodyPartHitInfo.ArmorBrokenEffectRandRotation)
						{
							const FQuat& SocketRotation = ParentMesh->GetSocketQuaternion(TmpSocketName);
							const FQuat& DelatRotation = FQuat(ReplaceBodyPartHitInfo.ArmorBrokenEffectRotationOffset);
							TmpSpawnRotation = (SocketRotation * DelatRotation).Rotator();
						}
						BodyPartRuntimeInfos[DestoriedBoneIndex].PlayTargetTypeEffect(ParentMesh->GetOwner(), HitReactionData, EHitReactionEffectType::ArmorBroken, TmpSpawnLocation, TmpSpawnRotation);
						BodyPartRuntimeInfos[DestoriedBoneIndex].PlayTargetTypeSound(ParentMesh->GetOwner(), HitReactionData, ParentMesh->GetOwner(), EHitReactionSoundType::ArmorBroken);
					}
				}
#if HIT_WITH_NEW_PLAN == 0
				for (const FName& TmpSocketName : AssociatedSockets)
				{
					// 如果是组合部位，相关骨骼需要更改护甲等级，和伤害倍率
					if (FBodyPartRuntimeInfo* BodyPartRuntimeInfo = BodyPartRuntimeInfos.FindByKey(TmpSocketName))
					{
						BodyPartRuntimeInfo->ArmorLevel = ReplaceBodyPartHitInfo.ArmorLevel;
						BodyPartRuntimeInfo->PartDamageMultip = ReplaceBodyPartHitInfo.PartDamageMultip;
						BodyPartRuntimeInfo->MainDamageMultip = ReplaceBodyPartHitInfo.MainDamageMultip;
					}
				}
#endif
			}
			// 美术新方案接入，处理材质MaskID相关替换
			UNeonHitCommon::ApplyMaterialMaskIDChange(DestoriedPartInfo.MaterialMaskConfigInfos, MaterialMaskMap);
		}
#if HIT_WITH_NEW_PLAN == 0
		if (ParentMesh->GetOwner())
		{
			NEON_UE_LOG(nullptr, LogNeonHitReaction, Verbose, TEXT("[DamageReaction-Destoried] %s BodyPartDestoriedImpl Executed, BoneName:%s"), *ParentMesh->GetOwner()->GetName(), *BoneName.ToString());
		}
		// 服务器客户端都更新一下被破坏的状态
		UNeonHitCommon::UpdateBodyPartDestoryState(BoneName, true, HitReactionData, BodyPartRuntimeInfos);
#endif
	}
}

#if HIT_WITH_NEW_PLAN == 0
void UNeonHitCommon::UpdateBodyPartDestoryState(const FName& TargetBoneName, bool TargetDestoryState, const UHitReactionDataAsset* HitReactionData, TArray<FBodyPartRuntimeInfo>& BodyPartRuntimeInfos)
{// 如果某个骨骼点在组合部位中，应该标记相关关联节点，已经处于Destory状态
	if (FBodyPartRuntimeInfo* BodyPartRuntimeInfo = BodyPartRuntimeInfos.FindByKey(TargetBoneName))
	{
		BodyPartRuntimeInfo->AlreadyDestoried = TargetDestoryState;
		if (BodyPartRuntimeInfo->CombinationBodyPartIndex > 0 && HitReactionData != nullptr && HitReactionData->CombinationBodyParts.Num() > BodyPartRuntimeInfo->CombinationBodyPartIndex)
		{
			for (const FName& AssociatedSocketName : HitReactionData->CombinationBodyParts[BodyPartRuntimeInfo->CombinationBodyPartIndex].CombinedSocketNames)
			{
				if (FBodyPartRuntimeInfo* AssociatedBodyPartRuntimeInfo = BodyPartRuntimeInfos.FindByKey(AssociatedSocketName))
				{
					AssociatedBodyPartRuntimeInfo->AlreadyDestoried = TargetDestoryState;
				}
			}
		}
	}
}
#endif

void UNeonHitCommon::ApplyDeathImpulse(UWorld* RefWorld, const FDeathHitResponseInfo& DeathHitResponseInfo, USkeletalMeshComponent* RootMesh, ENeonDamageType NeonDamageType, const FVector& HitLocation, const FVector& DamageOrigin, float HitImpulse, const FVector& ImpactNormal, const FName& BoneName,
	const FDeathRagdollInfo* DeathRagdollInfo, const FNeonCommonDamageConfig* CommonDamageInfo, const FNeonAIDamageData* AIDamageData, float OverlayDismemberImpulse)
{
	if (RefWorld == nullptr || RootMesh == nullptr)
	{
		NEON_UE_LOG(nullptr, LogNeonHitReaction, Error, TEXT("[DamageReaction-Death] ApplyDeathImpulse Error! BoneName:%s"), *BoneName.ToString());
		return;
	}
	
	// 检查冷却时间：在冷却时间内，不对尸体施加新的物理冲量
	const UNeonHitSettings* HitSettings = UNeonHitSettings::Get();
	float ImpulseCooldownTime = HitSettings ? HitSettings->ImpulseCooldownTime : 1.0f;
	if (ImpulseCooldownTime > 0.0f)
	{
		AActor* Owner = RootMesh->GetOwner();
		if (Owner)
		{
			UDeathRagdollRuntimeInfo* DeathRagdollRuntimeInfo = GetDeathRagdollRuntimeInfo(Owner);
			if (DeathRagdollRuntimeInfo)
			{
				float CurrentTime = RefWorld->GetTimeSeconds();
				float LastImpulseTime = DeathRagdollRuntimeInfo->LastImpulseTime;
				
				// 如果上次施加冲量的时间有效，且仍在冷却时间内，则跳过此次冲量施加
				if (LastImpulseTime >= 0.0f && (CurrentTime - LastImpulseTime) < ImpulseCooldownTime)
				{
					NEON_UE_LOG(Owner, LogNeonHitReaction, Verbose, TEXT("[DamageReaction-Death] %s ApplyDeathImpulse Skipped (Cooldown), TimeSinceLastImpulse: %.3f, CooldownTime: %.3f"),
						*Owner->GetName(), CurrentTime - LastImpulseTime, ImpulseCooldownTime);
					return;
				}
			}
		}
	}
	
	if(!RootMesh->IsSimulatingPhysics())
	{
		RootMesh->SetSimulatePhysics(true);
	}

#if WITH_EDITOR
	if (RootMesh->GetOwner())
	{
		UNeonHitCommon::DebugCheckPhysicsVelocityAfterSetSimulatePhysics(RootMesh, RootMesh->GetOwner(), TEXT("ApplyDeathImpulse"), HitImpulse);
	}
	
	// 记录函数调用信息，帮助诊断为什么调试信息未显示
	if (CVarNeonDeathImpulseDebugInfo.GetValueOnGameThread())
	{
		NEON_UE_LOG(nullptr, LogNeonHitReaction, Log, TEXT("[DamageReaction-Death][DeathImpulseDebug] ApplyDeathImpulse Called - HitImpulse: %.2f, BoneName: %s, Owner: %s"),
			HitImpulse, *BoneName.ToString(), RootMesh->GetOwner() ? *RootMesh->GetOwner()->GetName() : TEXT("None"));
	}
#endif

	FVector DeathImpulse = FVector::ZeroVector;
	FName AppliedBoneName = NAME_None; // 记录实际应用冲量的骨骼名称
	float UpwardAngle = -1.0f; // 用于调试显示的向上角度
	
	if (HitImpulse > 10.0f)
	{
		// 如果没有输入冲量，不需要进一步做冲量模拟
		// 获取DeathRagdollRuntimeInfo以便调用封装方法
		AActor* Owner = RootMesh->GetOwner();
		UDeathRagdollRuntimeInfo* DeathRagdollRuntimeInfo = Owner ? GetDeathRagdollRuntimeInfo(Owner) : nullptr;

		if (NeonDamageType == ENeonDamageType::RadialDamage)
		{
			const FVector& TmpHitDirection = (HitLocation - DamageOrigin).GetSafeNormal();
			// 确保冲量方向至少向上指定角度，只调整垂直方向，保持水平方向不变
			FVector ImpulseDirection = UNeonHitCommon::EnsureUpwardImpulseDirection(TmpHitDirection, &UpwardAngle);
			DeathImpulse = ImpulseDirection * (FMath::Max(HitImpulse + DeathHitResponseInfo.DefaultAdditiveImpulse, 0.1f));
			AppliedBoneName = NAME_None;
			
			// 使用封装方法施加冲量并更新时间
			if (DeathRagdollRuntimeInfo)
			{
				DeathRagdollRuntimeInfo->ApplyImpulseAndUpdateTimeDelayed(DeathImpulse, AppliedBoneName, true);
			}
			else
			{
				NEON_UE_LOG(Owner, LogNeonHitReaction, Warning, TEXT("[DamageReaction-Death] %s ApplyDeathImpulse Skipped - DeathRagdollRuntimeInfo is null, cannot apply impulse. BoneName:%s, HitImpulse:%.2f"),
					Owner ? *Owner->GetName() : TEXT("None"), *BoneName.ToString(), HitImpulse);
			}
		}
		else if (NeonDamageType == ENeonDamageType::PointDamage)
		{
			const FVector& HitDirection = (HitLocation - DamageOrigin).GetSafeNormal();
			if (DeathHitResponseInfo.bCanBounce)
			{
				// 检查被击中物体后方是否有阻挡
				FVector BackCheckStart = HitLocation;
				FVector BackCheckEnd = HitLocation + HitDirection * DeathHitResponseInfo.TraceDistanceForObstacleCheck; // 设置合理检测距离
				FHitResult BackCheckHit;
				// 设置碰撞查询参数
				FCollisionQueryParams QueryParams;
				FCollisionObjectQueryParams CollisionObjectQueryParams;
				QueryParams.AddIgnoredActor(RootMesh->GetOwner()); // 忽略被击中的actor
				for (int32 iC = 0.0f; iC < DeathHitResponseInfo.CollisionChannelsForObstacleCheck.Num(); iC++)
				{
					CollisionObjectQueryParams.AddObjectTypesToQuery(DeathHitResponseInfo.CollisionChannelsForObstacleCheck[iC]);
				}
				// 使用球体检测
				bool bHasObstacleBehind = RefWorld->SweepSingleByObjectType(
					BackCheckHit,
					BackCheckStart,
					BackCheckEnd,
					FQuat::Identity,
					CollisionObjectQueryParams,
					FCollisionShape::MakeSphere(DeathHitResponseInfo.SphereRadiusForObstacleCheck), // 检测半径
					QueryParams
				);
				// 计算冲量方向
				FVector ImpulseDir = bHasObstacleBehind ? FMath::GetReflectionVector(HitDirection, ImpactNormal) : HitDirection;
				// 确保冲量方向至少向上指定角度，只调整垂直方向，保持水平方向不变
				ImpulseDir = UNeonHitCommon::EnsureUpwardImpulseDirection(ImpulseDir.GetSafeNormal(), &UpwardAngle);
				float TmpImpulse = HitImpulse + (bHasObstacleBehind?DeathHitResponseInfo.AdditionalImpulseWithObstacle:DeathHitResponseInfo.AdditiveImpulseWithoutObstacle);
				DeathImpulse = ImpulseDir * (FMath::Max(TmpImpulse, 0.1f));
				AppliedBoneName = BoneName;
				
				// 使用封装方法施加冲量并更新时间
				if (DeathRagdollRuntimeInfo)
				{
					DeathRagdollRuntimeInfo->ApplyImpulseAndUpdateTimeDelayed(DeathImpulse, AppliedBoneName, true);
				}
				else
				{
					NEON_UE_LOG(Owner, LogNeonHitReaction, Warning, TEXT("[DamageReaction-Death] %s ApplyDeathImpulse Skipped - DeathRagdollRuntimeInfo is null, cannot apply impulse. BoneName:%s, HitImpulse:%.2f"),
						Owner ? *Owner->GetName() : TEXT("None"), *BoneName.ToString(), HitImpulse);
				}
			}
			else
			{
				// 确保冲量方向至少向上指定角度，只调整垂直方向，保持水平方向不变
				FVector ImpulseDirection = UNeonHitCommon::EnsureUpwardImpulseDirection(HitDirection.GetSafeNormal(), &UpwardAngle);
				DeathImpulse = ImpulseDirection * (HitImpulse + DeathHitResponseInfo.DefaultAdditiveImpulse);
				AppliedBoneName = BoneName;
				
				// 使用封装方法施加冲量并更新时间
				if (DeathRagdollRuntimeInfo)
				{
					DeathRagdollRuntimeInfo->ApplyImpulseAndUpdateTimeDelayed(DeathImpulse, AppliedBoneName, true);
				}
				else
				{
					NEON_UE_LOG(Owner, LogNeonHitReaction, Warning, TEXT("[DamageReaction-Death] %s ApplyDeathImpulse Skipped - DeathRagdollRuntimeInfo is null, cannot apply impulse. BoneName:%s, HitImpulse:%.2f"),
						Owner ? *Owner->GetName() : TEXT("None"), *BoneName.ToString(), HitImpulse);
				}
			}
		}

		if (RootMesh->GetOwner())
		{
			NEON_UE_LOG(Owner, LogNeonHitReaction, Verbose, TEXT("[DamageReaction-Death] %s ApplyDeathImpulse Executed, BoneName:%s, HitImpulse:%.2f, DeathImpulse:%.2f"),
				*RootMesh->GetOwner()->GetName(), *BoneName.ToString(), HitImpulse, DeathImpulse.Size());
		}

#if WITH_EDITOR
		DebugPrintDeathImpulseInfo(RootMesh, DeathImpulse, AppliedBoneName, HitImpulse, &DeathHitResponseInfo, DeathRagdollInfo, CommonDamageInfo, AIDamageData, OverlayDismemberImpulse, UpwardAngle);
#endif
	}
#if WITH_EDITOR
	else
	{
		// 即使冲量太小未应用，也输出调试信息帮助诊断
		if (CVarNeonDeathImpulseDebugInfo.GetValueOnGameThread() && GEngine && RootMesh && RootMesh->GetOwner())
		{
			NEON_UE_LOG(RootMesh->GetOwner(), LogNeonHitReaction, Warning, TEXT("[DamageReaction-Death][DeathImpulseDebug] HitImpulse too small (%.2f <= 10.0), no impulse applied. Owner: %s, BoneName: %s"),
				HitImpulse, *RootMesh->GetOwner()->GetName(), *BoneName.ToString());
		}
	}
#endif
}

#pragma endregion

#if WITH_EDITOR
#pragma region DeathImpulseDebugMethods
void UNeonHitCommon::DebugPrintDeathImpulseInfo(USkeletalMeshComponent* RootMesh, const FVector& DeathImpulse, const FName& AppliedBoneName, float HitImpulse,
	const FDeathHitResponseInfo* DeathHitResponseInfo, const FDeathRagdollInfo* DeathRagdollInfo,
	const FNeonCommonDamageConfig* CommonDamageInfo, const FNeonAIDamageData* AIDamageData,
	float OverlayDismemberImpulse, float UpwardAngle)
{
	// 检查调试开关和基本条件
	if (!CVarNeonDeathImpulseDebugInfo.GetValueOnGameThread())
	{
		return;
	}
	
	if (!GEngine || !RootMesh || !RootMesh->GetOwner())
	{
		NEON_UE_LOG(nullptr, LogNeonHitReaction, Warning, TEXT("[DamageReaction-Death][DeathImpulseDebug] DebugPrintDeathImpulseInfo skipped - GEngine: %d, RootMesh: %d, Owner: %d"),
			GEngine != nullptr, RootMesh != nullptr, RootMesh ? (RootMesh->GetOwner() != nullptr) : false);
		return;
	}
	
	if (DeathImpulse.Size() <= 0.0f)
	{
		NEON_UE_LOG(nullptr, LogNeonHitReaction, Warning, TEXT("[DamageReaction-Death][DeathImpulseDebug] DebugPrintDeathImpulseInfo skipped - DeathImpulse.Size() is %.2f (<= 0.0), Owner: %s"),
			DeathImpulse.Size(), *RootMesh->GetOwner()->GetName());
		return;
	}

	// 获取对象名称
	FString ObjectName = RootMesh->GetOwner()->GetName();
	
	// 检查是否是残肢对象，如果是则获取残肢名称和OverlayDismemberImpulse
	FString DismemberPartName;
	float DismemberPartOverlayImpulse = 0.0f;
	if (ANeonDismemberPart* DismemberPart = Cast<ANeonDismemberPart>(RootMesh->GetOwner()))
	{
		// 使用CacheHitBoneName来匹配BodyPartInfo
		FName CacheHitBoneName = DismemberPart->GetCacheHitBoneName();
		if (CacheHitBoneName != NAME_None)
		{
			const TArray<FBodyPartRuntimeInfo>& BodyPartRuntimeInfos = DismemberPart->GetBodyPartRuntimeInfos();
			UHitReactionDataAsset* HitReactionData = DismemberPart->GetHitReactionData();
			
			// 使用CacheHitBoneName匹配BodyPartInfo的SocketName，然后获取BodyPartName和OverlayDismemberImpulse
			for (const FBodyPartRuntimeInfo& BodyPartInfo : BodyPartRuntimeInfos)
			{
				//if (BodyPartInfo.SocketName == CacheHitBoneName)
				if (BodyPartInfo.GetAssociatedSocketNames(HitReactionData).Contains(CacheHitBoneName))
				{
					if (BodyPartInfo.BodyPartName != NAME_None)
					{
						DismemberPartName = BodyPartInfo.BodyPartName.ToString();
					}
					
					// 获取FDismemberPartInfo中的OverlayDismemberImpulse
					if (HitReactionData)
					{
						const FBodyPartHitInfo* BodyPartHitInfo = BodyPartInfo.GetBodyPartHitInfo(HitReactionData);
						if (BodyPartHitInfo && BodyPartHitInfo->bCanBeDismembered)
						{
							DismemberPartOverlayImpulse = BodyPartHitInfo->DismemberPartInfo.OverlayDismemberImpulse;
						}
					}
					break;
				}
			}
		}
	}
	
	// 获取当前对象（怪物/玩家）的物理质量（尝试获取指定骨骼的质量，如果失败则计算总质量）
	float TotalMass = 0.0f;
	int32 BodyCount = 0;
	if (AppliedBoneName != NAME_None)
	{
		// 尝试获取指定骨骼的质量
		FBodyInstance* BodyInst = RootMesh->GetBodyInstance(AppliedBoneName);
		if (BodyInst && BodyInst->IsValidBodyInstance())
		{
			TotalMass = BodyInst->GetBodyMass();
			BodyCount = 1;
		}
	}
	
	// 如果无法获取指定骨骼的质量，则计算总质量
	if (TotalMass <= 0.0f)
	{
		for (FBodyInstance* Body : RootMesh->Bodies)
		{
			if (Body && Body->IsValidBodyInstance())
			{
				TotalMass += Body->GetBodyMass();
				BodyCount++;
			}
		}
	}

	// 构建基础调试信息字符串
	FString BoneNameStr = AppliedBoneName != NAME_None ? AppliedBoneName.ToString() : TEXT("Root/None");
	FString DebugMsg;
	if (!DismemberPartName.IsEmpty())
	{
		// 如果是残肢对象，显示残肢名称
		DebugMsg = FString::Printf(
			TEXT("[DeathImpulse] Object: %s [残肢: %s] | Impulse: %.2f | Direction: %s | Bone: %s | Mass: %.2f (Bodies: %d) | bVelChange: true | HitImpulse: %.2f"),
			*ObjectName,
			*DismemberPartName,
			DeathImpulse.Size(),
			*DeathImpulse.GetSafeNormal().ToString(),
			*BoneNameStr,
			TotalMass,
			BodyCount,
			HitImpulse
		);
	}
	else
	{
		DebugMsg = FString::Printf(
			TEXT("[DeathImpulse] Object: %s | Impulse: %.2f | Direction: %s | Bone: %s | Mass: %.2f (Bodies: %d) | bVelChange: true | HitImpulse: %.2f"),
			*ObjectName,
			DeathImpulse.Size(),
			*DeathImpulse.GetSafeNormal().ToString(),
			*BoneNameStr,
			TotalMass,
			BodyCount,
			HitImpulse
		);
	}
	
	// 添加额外的冲量配置信息
	FString AdditionalInfo;
	
	// DeathHitResponseInfo信息
	if (DeathHitResponseInfo)
	{
		AdditionalInfo += FString::Printf(
			TEXT("\n[DeathHitResponse] DefaultAdditiveImpulse: %.2f | AdditiveImpulseWithoutObstacle: %.2f | AdditionalImpulseWithObstacle: %.2f | bCanBounce: %d"),
			DeathHitResponseInfo->DefaultAdditiveImpulse,
			DeathHitResponseInfo->AdditiveImpulseWithoutObstacle,
			DeathHitResponseInfo->AdditionalImpulseWithObstacle,
			DeathHitResponseInfo->bCanBounce ? 1 : 0
		);
	}
	
	// DeathRagdollInfo信息
	if (DeathRagdollInfo)
	{
		AdditionalInfo += FString::Printf(
			TEXT("\n[DeathRagdoll] ImpulseOverlayValue: %.2f | ImpulseSocketName: %s | ImpulseChangeVelocity: %d | RagdollDirection: %d"),
			DeathRagdollInfo->ImpulseOverlayValue,
			DeathRagdollInfo->ImpulseSocketName != NAME_None ? *DeathRagdollInfo->ImpulseSocketName.ToString() : TEXT("None"),
			DeathRagdollInfo->ImpulseChangeVelocity ? 1 : 0,
			(int32)DeathRagdollInfo->RagdollDirection
		);
	}
	
	// CommonDamageInfo信息（角色武器）
	if (CommonDamageInfo)
	{
		FString DamageCauserTypeString = UEnum::GetValueAsString(CommonDamageInfo->DamageCauserType);
		AdditionalInfo += FString::Printf(
			TEXT("\n[CommonDamage] AttackImpulse: %.2f | AttackLevel: %d | HitVal: %.2f | DamageCauserType: %s"),
			CommonDamageInfo->AttackImpulse,
			CommonDamageInfo->AttackLevel,
			CommonDamageInfo->HitVal,
			*DamageCauserTypeString
		);
	}
	
	// AIDamageData信息（AI怪物）
	if (AIDamageData)
	{
		FString HitTypeString = UEnum::GetValueAsString(AIDamageData->HitType);
		AdditionalInfo += FString::Printf(
			TEXT("\n[AIDamage] AttackImpulse: %.2f | AttackLevel: %d | HitVal: %.2f | HitType: %s | bDamageAllTargets: %d"),
			AIDamageData->AttackImpulse,
			AIDamageData->AttackLevel,
			AIDamageData->HitVal,
			*HitTypeString,
			AIDamageData->bDamageAllTargets ? 1 : 0
		);
	}
	
	// OverlayDismemberImpulse信息（断肢叠加冲量）
	if (OverlayDismemberImpulse > 0.0f)
	{
		AdditionalInfo += FString::Printf(
			TEXT("\n[Dismember] OverlayDismemberImpulse: %.2f | FinalImpulse: %.2f (Overlay + HitImpulse)"),
			OverlayDismemberImpulse,
			OverlayDismemberImpulse + HitImpulse
		);
	}
	
	// 残肢对象的OverlayDismemberImpulse信息（从FDismemberPartInfo获取）
	if (DismemberPartOverlayImpulse > 0.0f)
	{
		AdditionalInfo += FString::Printf(
			TEXT("\n[DismemberPart] OverlayDismemberImpulse: %.2f (from FDismemberPartInfo)"),
			DismemberPartOverlayImpulse
		);
	}
	
	// 合并所有信息
	DebugMsg += AdditionalInfo;
	
	// 输出到屏幕 - 使用半透明颜色（Alpha=128，约50%透明度）和较大的Key值让信息显示在屏幕上半部分
	FColor SemiTransparentYellow(255, 255, 0, 128);
	GEngine->AddOnScreenDebugMessage(1004, 5.0f, SemiTransparentYellow, DebugMsg);
	
	// 绘制死亡冲量的线状图形
	if (CVarNeonDeathImpulseDebugInfo.GetValueOnGameThread())
	{
		UWorld* World = RootMesh->GetWorld();
		if (World)
		{
			DebugDrawDeathImpulse(World, RootMesh, DeathImpulse, AppliedBoneName, HitImpulse, TotalMass, BodyCount, ObjectName, DismemberPartName, UpwardAngle);
		}
	}
}

void UNeonHitCommon::DebugDrawImpulseInternal(UWorld* World, USkeletalMeshComponent* RootMeshComponent, const FVector& Impulse, const FName& AppliedBoneName, 
	float HitImpulse, float TotalMass, int32 BodyCount, const FString& ObjectName, const FString& AdditionalInfo, const FColor& LineColor, const FColor& TextColor, float UpwardAngle)
{
	if (!World || !RootMeshComponent || Impulse.Size() <= 0.0f)
	{
		return;
	}
	
	// 获取冲量的起点位置
	FVector StartLocation = FVector::ZeroVector;
	if (AppliedBoneName != NAME_None)
	{
		// 尝试获取指定骨骼的世界位置
		StartLocation = RootMeshComponent->GetSocketLocation(AppliedBoneName);
	}
	
	// 如果无法获取骨骼位置，使用根组件的位置
	if (StartLocation.IsNearlyZero())
	{
		StartLocation = RootMeshComponent->GetComponentLocation();
	}
	
	// 计算冲量的方向和长度
	FVector ImpulseDirection = Impulse.GetSafeNormal();
	float ImpulseMagnitude = Impulse.Size();
	
	// 计算线的终点（起点 + 方向 * 长度）
	// 使用CVAR控制缩放因子来让线更易观察
	const float ImpulseToLineLengthScale = CVarNeonDeathImpulseDrawScale.GetValueOnGameThread();
	FVector EndLocation = StartLocation + ImpulseDirection * (ImpulseMagnitude * ImpulseToLineLengthScale);
	
	// 绘制参数
	const float LineThickness = 6.0f;
	const float LineDuration = 10.0f; // 线持续显示10秒
	
	// 绘制线
	DrawDebugLine(World, StartLocation, EndLocation, LineColor, false, LineDuration, 0, LineThickness);
	
	// 在起点绘制一个小球表示作用点
	const float SphereRadius = 10.0f;
	DrawDebugSphere(World, StartLocation, SphereRadius, 12, LineColor, false, LineDuration, 0, 1.0f);
	
	// 在终点绘制箭头表示方向
	const float ArrowSize = 70.0f;
	DrawDebugDirectionalArrow(World, StartLocation, EndLocation, ArrowSize, LineColor, false, LineDuration, 0, LineThickness);
	
	// 构建标注文本信息
	FString BoneNameStr = AppliedBoneName != NAME_None ? AppliedBoneName.ToString() : TEXT("Root/None");
	FString DrawText;
	
	// 构建角度信息字符串（如果角度有效）
	FString AngleInfoStr;
	if (UpwardAngle >= 0.0f)
	{
		AngleInfoStr = FString::Printf(TEXT("\n向上角度: %.2f°"), UpwardAngle);
	}
	
	if (!AdditionalInfo.IsEmpty())
	{
		// 如果有AdditionalInfo，检查是否是"残肢"标识
		if (AdditionalInfo == TEXT("残肢"))
		{
			DrawText = FString::Printf(
				TEXT("残肢对象: %s\n冲量大小: %.2f\n方向: %s\n骨骼: %s\n质量: %.2f (Bodies: %d)\nHitImpulse: %.2f%s"),
				*ObjectName,
				ImpulseMagnitude,
				*ImpulseDirection.ToString(),
				*BoneNameStr,
				TotalMass,
				BodyCount,
				HitImpulse,
				*AngleInfoStr
			);
		}
		else
		{
			// 其他情况（如残肢名称）
			DrawText = FString::Printf(
				TEXT("对象: %s [残肢: %s]\n冲量大小: %.2f\n方向: %s\n骨骼: %s\n质量: %.2f (Bodies: %d)\nHitImpulse: %.2f%s"),
				*ObjectName,
				*AdditionalInfo,
				ImpulseMagnitude,
				*ImpulseDirection.ToString(),
				*BoneNameStr,
				TotalMass,
				BodyCount,
				HitImpulse,
				*AngleInfoStr
			);
		}
	}
	else
	{
		DrawText = FString::Printf(
			TEXT("对象: %s\n冲量大小: %.2f\n方向: %s\n骨骼: %s\n质量: %.2f (Bodies: %d)\nHitImpulse: %.2f%s"),
			*ObjectName,
			ImpulseMagnitude,
			*ImpulseDirection.ToString(),
			*BoneNameStr,
			TotalMass,
			BodyCount,
			HitImpulse,
			*AngleInfoStr
		);
	}
	
	// 在线的中点位置绘制文本标注
	FVector TextLocation = (StartLocation + EndLocation) * 0.5f;
	DrawDebugString(World, TextLocation, DrawText, nullptr, TextColor, LineDuration, false, 1.2f);
}

void UNeonHitCommon::DebugDrawDeathImpulse(UWorld* World, USkeletalMeshComponent* RootMesh, const FVector& DeathImpulse, const FName& AppliedBoneName, float HitImpulse, 
	float TotalMass, int32 BodyCount, const FString& ObjectName, const FString& DismemberPartName, float UpwardAngle)
{
	if (!World || !RootMesh || !RootMesh->GetOwner() || DeathImpulse.Size() <= 0.0f)
	{
		return;
	}
	
	// 使用公共方法绘制，红色线条，黄色文本
	DebugDrawImpulseInternal(World, RootMesh, DeathImpulse, AppliedBoneName, HitImpulse, TotalMass, BodyCount, ObjectName, DismemberPartName, FColor::Red, FColor::Yellow, UpwardAngle);
}

void UNeonHitCommon::DebugDrawEnterRagdollImpulse(USkeletalMeshComponent* RootMeshComponent, const FVector& Impulse, const FName& AppliedBoneName, float InputImpulseValue, AActor* Owner, float UpwardAngle)
{
	if (!CVarNeonDeathImpulseDebugInfo.GetValueOnGameThread() || !RootMeshComponent || !Owner)
	{
		return;
	}
	
	UWorld* World = RootMeshComponent->GetWorld();
	if (!World)
	{
		return;
	}
	
	// 计算总质量和Body数量
	float TotalMass = 0.0f;
	int32 BodyCount = 0;
	FName BoneName = AppliedBoneName != NAME_None ? AppliedBoneName : NAME_None;
	if (BoneName != NAME_None)
	{
		FBodyInstance* BodyInst = RootMeshComponent->GetBodyInstance(BoneName);
		if (BodyInst && BodyInst->IsValidBodyInstance())
		{
			TotalMass = BodyInst->GetBodyMass();
			BodyCount = 1;
		}
	}
	if (TotalMass <= 0.0f)
	{
		for (FBodyInstance* Body : RootMeshComponent->Bodies)
		{
			if (Body && Body->IsValidBodyInstance())
			{
				TotalMass += Body->GetBodyMass();
				BodyCount++;
			}
		}
	}
	
	FString ObjectName = Owner ? Owner->GetName() : TEXT("Unknown");
	DebugDrawDeathImpulse(World, RootMeshComponent, Impulse, BoneName, InputImpulseValue, TotalMass, BodyCount, ObjectName, FString(), UpwardAngle);
}

void UNeonHitCommon::DebugDrawDismemberPartImpulse(UWorld* World, USkeletalMeshComponent* RootMeshComponent, const FVector& Impulse, const FName& AppliedBoneName, float HitImpulse, const AActor* Owner, float UpwardAngle)
{
	if (!CVarNeonDeathImpulseDebugInfo.GetValueOnGameThread() || !World || !RootMeshComponent || !Owner || Impulse.Size() <= 0.0f)
	{
		return;
	}
	
	// 计算总质量和Body数量
	float TotalMass = 0.0f;
	int32 BodyCount = 0;
	FName BoneName = AppliedBoneName != NAME_None ? AppliedBoneName : NAME_None;
	if (BoneName != NAME_None)
	{
		FBodyInstance* BodyInst = RootMeshComponent->GetBodyInstance(BoneName);
		if (BodyInst && BodyInst->IsValidBodyInstance())
		{
			TotalMass = BodyInst->GetBodyMass();
			BodyCount = 1;
		}
	}
	if (TotalMass <= 0.0f)
	{
		for (FBodyInstance* Body : RootMeshComponent->Bodies)
		{
			if (Body && Body->IsValidBodyInstance())
			{
				TotalMass += Body->GetBodyMass();
				BodyCount++;
			}
		}
	}
	
	FString ObjectName = Owner ? Owner->GetName() : TEXT("Unknown");
	// 使用公共方法绘制，粉色线条和文本，AdditionalInfo用于标识这是残肢对象
	DebugDrawImpulseInternal(World, RootMeshComponent, Impulse, AppliedBoneName, HitImpulse, TotalMass, BodyCount, ObjectName, TEXT("残肢"), FColor(255, 192, 203), FColor(255, 192, 203), UpwardAngle);
}

void UNeonHitCommon::DebugPrintRagdollPhysicsState(UWorld* World, AActor* Owner, USkeletalMeshComponent* RootMeshComponent, bool bEnablePhysics)
{
	// 检查调试开关和基本条件
	if (!CVarNeonRagdollPhysicsDebugInfo.GetValueOnGameThread() || !Owner || !RootMeshComponent)
	{
		return;
	}

	const FVector& Center = RootMeshComponent->Bounds.Origin;
	const FVector& Extent = RootMeshComponent->Bounds.BoxExtent;
	
	// 绘制调试图形
	if (World)
	{
		const float Radius = Extent.GetMax() * (bEnablePhysics ? 1.2f : 1.0f);
		const FColor DebugColor = bEnablePhysics ? FColor::Green : FColor::Blue;
		// Segments减少，避免影响视野
		DrawDebugSphere(World, Center, Radius, 16, DebugColor, false, 5.0f, 0, 2.0f);
	}
	
	// 输出屏幕调试信息
	if (GEngine)
	{
		const FString ActionName = bEnablePhysics ? TEXT("EnableRagdollPhysics") : TEXT("DisableRagdollPhysics");
		const FString DebugMsg = FString::Printf(TEXT("[RagdollDebug] %s %s at Location: %s"),
			*Owner->GetName(), *ActionName, *Center.ToString());
		const FColor DebugColor = bEnablePhysics ? FColor::Green : FColor::Blue;
		GEngine->AddOnScreenDebugMessage(-1, 5.0f, DebugColor, DebugMsg);
	}
}

void UNeonHitCommon::DebugCheckPhysicsVelocityAfterSetSimulatePhysics(USkeletalMeshComponent* RootMeshComponent, AActor* Owner, const FString& ContextName, float AdditionalInfo)
{
	if (!CVarNeonDeathImpulseDebugInfo.GetValueOnGameThread() || !GEngine || !RootMeshComponent || !Owner)
	{
		return;
	}
	
	// 检查根骨骼的物理速度
	FVector PhysicsLinearVelocity = RootMeshComponent->GetPhysicsLinearVelocity();
	if (PhysicsLinearVelocity.Size() > 1.0f) // 如果速度大于1，说明有速度被自动设置
	{
		FString AdditionalInfoStr = AdditionalInfo > 0.0f ? FString::Printf(TEXT(" | AdditionalInfo: %.2f"), AdditionalInfo) : TEXT("");
		FString DebugMsg = FString::Printf(
			TEXT("[%s] Object: %s | SetSimulatePhysics后检测到自动速度 | PhysicsLinearVelocity: %.2f | Direction: %s%s | 注意：即使AddImpulse未调用，物理体也可能因自动继承的速度而移动"),
			*ContextName,
			*Owner->GetName(),
			PhysicsLinearVelocity.Size(),
			*PhysicsLinearVelocity.GetSafeNormal().ToString(),
			*AdditionalInfoStr
		);
		FColor SemiTransparentYellow(255, 255, 0, 180);
		int32 MessageKey = ContextName.Contains(TEXT("EnterRagdoll")) ? (ContextName.Contains(TEXT("VelocityDirection")) ? 1002 : 1003) : 1004;
		GEngine->AddOnScreenDebugMessage(MessageKey, 5.0f, SemiTransparentYellow, DebugMsg);
		NEON_UE_LOG(nullptr, LogNeonHitReaction, Warning, TEXT("%s"), *DebugMsg);
	}
}
#pragma endregion DeathImpulseDebugMethods
#endif

void UNeonHitCommon::PlayEffectAtLocation(const UObject* WorldContextObject, const FHitReactionEffectInfo& HitReactionEffectInfo, const FVector& Location, const FRotator& Rotation)
{
	if (WorldContextObject && HitReactionEffectInfo.NiagaraEffects.Num() > 0)
	{
		int32 RandomIndex = FMath::RandRange(0, HitReactionEffectInfo.NiagaraEffects.Num() - 1);
		if (UNiagaraSystem* NiagaraSystem = HitReactionEffectInfo.NiagaraEffects[RandomIndex])
		{
			float Scale = FMath::RandRange(HitReactionEffectInfo.EffectScaleValueMin, HitReactionEffectInfo.EffectScaleValueMax);
			if (UNiagaraComponent* NiagaraComp = UNiagaraFunctionLibrary::SpawnSystemAtLocation(
				WorldContextObject, NiagaraSystem, Location, Rotation, FVector(1.0f), true, true))
			{
				NiagaraComp->SetVariableFloat(FName("Scale"), Scale);
			}
		}
	}
}

void UNeonHitCommon::PlayEffectAttached(const UObject* WorldContextObject, const FHitReactionEffectInfo& HitReactionEffectInfo, USceneComponent* AttachToComponent, const FName& AttachPointName, EAttachLocation::Type LocationType, const FVector& Location, const FRotator& Rotation)
{
	if (WorldContextObject && HitReactionEffectInfo.NiagaraEffects.Num() > 0 && AttachToComponent)
	{
		int32 RandomIndex = FMath::RandRange(0, HitReactionEffectInfo.NiagaraEffects.Num() - 1);
		if (UNiagaraSystem* NiagaraSystem = HitReactionEffectInfo.NiagaraEffects[RandomIndex])
		{
			float Scale = FMath::RandRange(HitReactionEffectInfo.EffectScaleValueMin, HitReactionEffectInfo.EffectScaleValueMax);
			if (UNiagaraComponent* NiagaraComp = UNiagaraFunctionLibrary::SpawnSystemAttached(NiagaraSystem, AttachToComponent, AttachPointName, Location, Rotation, LocationType, true))
			{
				NiagaraComp->SetVariableFloat(FName("Scale"), Scale);
			}
		}
	}
}

void UNeonHitCommon::PlayDecalAttached(const UObject* WorldContextObject, const FHitReactionDecalInfo& HitReactionDecalInfo, USceneComponent* AttachToComponent, const FName& AttachPointName, EAttachLocation::Type LocationType, const FVector& Location, const FRotator& Rotation)
{
	if (WorldContextObject && HitReactionDecalInfo.DecalMaterials.Num() > 0 && AttachToComponent)
	{
		int32 RandomIndex = FMath::RandRange(0, HitReactionDecalInfo.DecalMaterials.Num() - 1);
		if (UMaterialInterface* MaterialInterface = HitReactionDecalInfo.DecalMaterials[RandomIndex])
		{
			UDecalComponent* DecalComp = UGameplayStatics::SpawnDecalAttached(MaterialInterface, HitReactionDecalInfo.DecalSize, AttachToComponent, AttachPointName, Location, Rotation, EAttachLocation::Type::KeepWorldPosition, HitReactionDecalInfo.DecalLifespan);
		}
	}
}

void UNeonHitCommon::PlayTargetTypeSound(const UObject* WorldContextObject, AActor* Owner, const FHitReactionSoundInfo& HitReactionSoundInfo)
{
	if (WorldContextObject && Owner && HitReactionSoundInfo.HitAkEvent)
	{
		// 触发对应特殊音效
		int32 HitSoundPlayingID = UAkGameplayStatics::PostEvent(
			HitReactionSoundInfo.HitAkEvent,
			Owner,
			0,
			FOnAkPostEventCallback(),
			true
		);
	}
}

FNeonDamageResult UNeonHitCommon::ApplyDamage(AActor* Target, const FNeonDamageContext& DamageContext)
{
	FNeonDamageResult Result;
	if (Target)
	{
		if (UNeonDamageManagerSubsystem* DamageManager = UNeonDamageManagerSubsystem::Get(Target))
		{
			Result = DamageManager->ApplyDamage(Target, DamageContext);
		}
	}
	return Result;
}

#if HIT_WITH_NEW_PLAN == 0
void UNeonHitCommon::ApplyMaterialReplaceForLimb(UHitReactionDataAsset* HitReactionData, USkeletalMeshComponent* ParentMesh, const FName& TargetBoneName, const TArray<FBodyPartRuntimeInfo>& BodyPartRuntimeInfos)
{
	const FBodyPartRuntimeInfo* BodyPartRuntimeInfo = BodyPartRuntimeInfos.FindByKey(TargetBoneName);
	if(HitReactionData == nullptr || ParentMesh == nullptr || BodyPartRuntimeInfo == nullptr)  
		return;

	if(BodyPartRuntimeInfo->DismemberMeshMaterialSlotName.IsNone() || BodyPartRuntimeInfo->NormalMeshMaterialSlotName.IsNone())
		return;

	const FReplaceDismemberPartInfo& ReplaceDismemberPartInfo = HitReactionData->ReplaceDismemberPartInfo;
	if(ReplaceDismemberPartInfo.InvisableStateMaterial == nullptr || ReplaceDismemberPartInfo.VisableStateMaterial == nullptr)
		return;

	// 材质通道有问题，先按临时方案实现
	ParentMesh->SetMaterialByName(BodyPartRuntimeInfo->NormalMeshMaterialSlotName, ReplaceDismemberPartInfo.InvisableStateMaterial);
	ParentMesh->SetMaterialByName(BodyPartRuntimeInfo->DismemberMeshMaterialSlotName, BodyPartRuntimeInfo->DismemberMeshVisableStateMaterial ? BodyPartRuntimeInfo->DismemberMeshVisableStateMaterial : ReplaceDismemberPartInfo.VisableStateMaterial);
}
#endif

void UNeonHitCommon::ApplyMaterialMaskIDChange(const TArray<FMaterialMaskConfigInfo>& MaterialMaskConfigInfos, TMap<FString, TObjectPtr<UMaterialInstanceDynamic>>& MaterialMaskMap, bool IsRest/* = false*/)
{
	for (const FMaterialMaskConfigInfo& MaterialMaskConfigInfo : MaterialMaskConfigInfos)
	{
		for (auto& Pair : MaterialMaskMap)
		{
			if (Pair.Key.Contains(MaterialMaskConfigInfo.TargetMaterialName))
			{
				if (UMaterialInstanceDynamic* MaterialInstanceDynamic = Pair.Value.Get())
				{
					// 设置材质标量参数
					for (const FMaterialMaskSimpleInfo& MaterialMaskSimpleInfo : MaterialMaskConfigInfo.MaterialMaskIDInfos)
					{	
						if(IsRest)
							MaterialInstanceDynamic->SetScalarParameterValue(MaterialMaskSimpleInfo.TargetMaterialMaskIDName, 0.0f);
						else
							MaterialInstanceDynamic->SetScalarParameterValue(MaterialMaskSimpleInfo.TargetMaterialMaskIDName, MaterialMaskSimpleInfo.TargetMaterialMaskIDWeight);
					}
				}
				break;
			}
		}
	}
}

void UNeonHitCommon::CopyPoseFromSkeletalComponent(USkeletalMeshComponent* InComponentToCopy, USkeletalMeshComponent* OutTargetComponent)
{
	if(InComponentToCopy == nullptr || OutTargetComponent == nullptr || OutTargetComponent->GetSkeletalMeshAsset() == nullptr)
		return;
	
	TArray<FTransform> TargetTransforms = OutTargetComponent->GetBoneSpaceTransforms();
	for (int32 TargetBoneIndex = 0; TargetBoneIndex < TargetTransforms.Num(); ++TargetBoneIndex)
	{
		const FName& TargetBoneName = OutTargetComponent->GetBoneName(TargetBoneIndex);

		// 在源骨骼中查找同名节点
		int32 SourceBoneIndex = InComponentToCopy->GetBoneIndex(TargetBoneName);
		if (SourceBoneIndex == INDEX_NONE)
		{
			continue; // 忽略不匹配的骨骼
		}
		const FTransform& SourceTransform = InComponentToCopy->GetBoneTransform(TargetBoneName, ERelativeTransformSpace::RTS_Component);

		// 应用到目标骨骼
		TargetTransforms[TargetBoneIndex] = SourceTransform;
	}
	OutTargetComponent->GetSkeletalMeshAsset()->FillComponentSpaceTransforms(TargetTransforms, OutTargetComponent->FillComponentSpaceTransformsRequiredBones, OutTargetComponent->GetEditableComponentSpaceTransforms());
	OutTargetComponent->RefreshBoneTransforms();
}

bool UNeonHitCommon::IsDeathRagdollEnable()
{
	const bool bEnableDismemberRagdoll = CVarNeonAIDeathRagdollEnable.GetValueOnGameThread();
	return bEnableDismemberRagdoll;
}

FNetworkGUID UNeonHitCommon::GetActorNetGUID(const AActor* Actor)
{
	if (!Actor)
		return FNetworkGUID();
	const UWorld* World = Actor->GetWorld();
	if (!World)
		return FNetworkGUID();
	// 取得当前世界的 NetDriver（也可用 Actor->GetNetDriverName() 去找指定驱动）
	const UNetDriver* NetDriver = World->GetNetDriver();
	if (!NetDriver)
		return FNetworkGUID();
	// 客户端：通过 ServerConnection
	if (NetDriver->GuidCache)
	{
		FNetworkGUID NetworkGUID = NetDriver->GuidCache->GetNetGUID(Actor);
		return NetworkGUID;
	}
	return FNetworkGUID();
}

UAnimMontage* UNeonHitCommon::EvaluateDeathAnimationChooser(UChooserTable* DeathChooser, FDeathAnimChooserFilterParameters& FilterParams)
{
	// Check if ChooserTable is valid
	if (DeathChooser == nullptr)
	{
		return nullptr;
	}
	
	// Create Chooser evaluation context
	FChooserEvaluationContext Context;
	Context.AddStructParam(FilterParams);
	
	// Add Owner object param if available (Rewind)
	if (FilterParams.Owner)
	{
		Context.AddObjectParam(FilterParams.Owner);
	}

	// callback iterator 
	UObject* Result = nullptr;
	UChooserTable::EvaluateChooser(Context, DeathChooser, 
		FObjectChooserBase::FObjectChooserIteratorCallback::CreateLambda([&Result](UObject* InResult)
		{
			if (InResult && InResult->IsA(UAnimationAsset::StaticClass()))
			{
				Result = InResult;
				return FObjectChooserBase::EIteratorStatus::Stop;
			}
			return FObjectChooserBase::EIteratorStatus::Continue;
		}));

	// Convert result to AnimMontage
	if (UAnimMontage* ResultMontage = Cast<UAnimMontage>(Result))
	{
		return ResultMontage;
	}

	return nullptr;
}

UAnimMontage* UNeonHitCommon::GetHitAnimByIndex(UChooserTable* HitChooser, int32 ResultIndex, FHitAnimPlaybackParams& OutPlaybackParams)
{
	// Learned from VMM_Locomotion: Get result directly from CHT's CookedResults using index
	if (HitChooser == nullptr)
	{
		NEON_UE_LOG(nullptr, LogNeonHitReaction, Warning, TEXT("[CHT] GetHitAnimByIndex: HitChooser is null"));
		return nullptr;
	}
	
	// Parse result - CHT results contain FHitAnimPlaybackParams (with Montage reference)
	if (const FHitAnimPlaybackParams* Params = UVMM_Library::FindChooserParamsByIndex<FHitAnimPlaybackParams>(HitChooser, ResultIndex))
	{
		OutPlaybackParams = *Params;
		// Return montage from params 
		return Params->Montage != nullptr ? Params->Montage.Get() : Cast<UAnimMontage>(Params->Asset);
	}
	
	NEON_UE_LOG(nullptr, LogNeonHitReaction, Warning, TEXT("[CHT] GetHitAnimByIndex: Failed to get params at index %d"), ResultIndex);
	return nullptr;
}

UAnimMontage* UNeonHitCommon::EvaluateHitAnimationChooser(UChooserTable* HitChooser, const FHitAnimChooserFilterParameters& FilterParams, FHitAnimPlaybackParams& OutPlaybackParams)
{
	// Check if ChooserTable is valid
	if (HitChooser == nullptr)
	{
		NEON_UE_LOG(nullptr, LogNeonHitReaction, Warning, TEXT("[CHT] EvaluateHitAnimationChooser: HitChooser is null"));
		return nullptr;
	}

	// Reset output parameters to default
	OutPlaybackParams = FHitAnimPlaybackParams();

	// Get CHT's cooked results array
	const TArray<FInstancedStruct>* ResultsArray = &HitChooser->CookedResults;

#if WITH_EDITORONLY_DATA
	// In editor, use ResultsStructs if not cooked
	if (!HitChooser->IsCookedData())
	{
		ResultsArray = &HitChooser->ResultsStructs;
	}
#endif

	// Validate results array
	if (!ResultsArray || ResultsArray->Num() == 0)
	{
		NEON_UE_LOG(nullptr, LogNeonHitReaction, Warning, TEXT("[CHT] EvaluateHitAnimationChooser: Results array is empty"));
		return nullptr;
	}

	// Chooser Evaluation Context
	FChooserEvaluationContext EvaluationContext;
	FHitAnimChooserFilterParameters MutableFilterParams = FilterParams;
	EvaluationContext.AddStructParam(MutableFilterParams);
	
	// Add temporary playback params for CHT to fill (MUST add BEFORE evaluation)
	// CHT will populate this with the baked Index and other params from FOutputStructColumn
	FHitAnimPlaybackParams TempPlaybackParams;
	EvaluationContext.AddStructParam(TempPlaybackParams);
	
	// Add Owner object param if available (for Rewind)
	if (FilterParams.Owner)
	{
		EvaluationContext.AddObjectParam(FilterParams.Owner);
	}

	// Capture chosen index and montage
	int32 ChosenIndex = INDEX_NONE;
	UAnimMontage* ChosenMontage = nullptr;

	// Evaluate CHT - for nested choosers, we rely on baked Index
	UChooserTable::EvaluateChooser(EvaluationContext, HitChooser, 
		FObjectChooserBase::FObjectChooserIteratorCallback::CreateLambda(
			[&ChosenIndex, &ChosenMontage, &TempPlaybackParams](UObject* InResult)
		{
			if (InResult && InResult->IsA(UAnimMontage::StaticClass()))
			{
				ChosenMontage = Cast<UAnimMontage>(InResult);
				ChosenIndex = TempPlaybackParams.Index;
				
				return FObjectChooserBase::EIteratorStatus::Stop;
			}
			return FObjectChooserBase::EIteratorStatus::Continue;
		}));
	
	// Validate result
	if (!ChosenMontage)
	{
		NEON_UE_LOG(nullptr, LogNeonHitReaction, Warning, TEXT("[CHT] No valid montage selected"));
		return nullptr;
	}

	/**Use TempPlaybackParams filled by CHT; This is Only reliable way to get the correct params*/
	OutPlaybackParams = TempPlaybackParams;
	OutPlaybackParams.Montage = ChosenMontage; 
	
	// Validate Index (must be valid after Bake)
	if (OutPlaybackParams.Index < 0)
	{
		NEON_UE_LOG(nullptr, LogNeonHitReaction, Error, TEXT("[CHT] Invalid Index=%d for Montage=%s. Did you run Bake?"),
			OutPlaybackParams.Index, *ChosenMontage->GetName());
		return nullptr;
	}
	
	// UE_LOG(LogNeonHitReaction, Log, TEXT("[CHT] Selected: Index=%d, Montage=%s, PlayRate=%.2f, Section=%s"), 
	// 	OutPlaybackParams.Index, 
	// 	*ChosenMontage->GetName(), 
	// 	OutPlaybackParams.PlayRate,
	// 	*OutPlaybackParams.StartSectionName.ToString());
	
	return ChosenMontage;
}

// Main function: Initialize and call recursive helper (learned from VMM_Library::BakeChooserOutputLocomotionParams)
void UNeonHitCommon::BakeHitAnimChooserParams(UChooserTable* InChooserTable, int32& ParamsNum)
{
#if WITH_EDITORONLY_DATA
	if (InChooserTable == nullptr)
	{
		NEON_UE_LOG(nullptr, LogNeonHitReaction, Error, TEXT("[CHT Bake] InChooserTable is null!"));
		return;
	}
	
	// Initialize params count
	ParamsNum = 0;
	
	// Create temporary params for recursive helper
	FHitAnimPlaybackParams TempParams;
	
	// Call recursive helper to process all rows (including nested choosers)
	OnBakeHitAnimChooserParams(InChooserTable, ParamsNum, TempParams);

	// Mark as dirty (only once at the end)
	InChooserTable->PostEditChange();
	InChooserTable->MarkPackageDirty();
	
	NEON_UE_LOG(nullptr, LogNeonHitReaction, Log, TEXT("[CHT Bake] Completed! Baked %d params for %s"),
		ParamsNum, *InChooserTable->GetName());
#else
	NEON_UE_LOG(nullptr, LogNeonHitReaction, Warning, TEXT("[CHT Bake] Bake functions only available in editor builds!"));
#endif
}

// Recursive helper: Process rows and handle nested choosers (learned from VMM_Library::OnBakeChooserOutputLocomotionParams)
void UNeonHitCommon::OnBakeHitAnimChooserParams(UChooserTable* InChooserTable, int32& ParamsNum, FHitAnimPlaybackParams& InParams)
{
#if WITH_EDITORONLY_DATA
	if (InChooserTable == nullptr)
	{
		return;
	}
	
	// Clear cooked data
	if (InChooserTable->IsCookedData())
	{
		InChooserTable->CookedResults.Empty();
	}

	int32 RowCount = InChooserTable->ResultsStructs.Num();
	for (int32 RowIdx = 0; RowIdx < RowCount; ++RowIdx)
	{
		const FInstancedStruct& ResultStruct = InChooserTable->ResultsStructs[RowIdx];
		if (!ResultStruct.IsValid()) continue;

		const UScriptStruct* ScriptStruct = ResultStruct.GetScriptStruct();

		// Handle nested chooser (recursion)
		if (ScriptStruct == FNestedChooser::StaticStruct())
		{
			const FNestedChooser* Nested = ResultStruct.GetPtr<FNestedChooser>();
			if (Nested && Nested->Chooser)
			{
				// Recursively process nested chooser
				OnBakeHitAnimChooserParams(Nested->Chooser, ParamsNum, InParams);
			}
		}
		// Handle evaluate chooser (recursion)
		else if (ScriptStruct == FEvaluateChooser::StaticStruct())
		{
			const FEvaluateChooser* Eval = ResultStruct.GetPtr<FEvaluateChooser>();
			if (Eval && Eval->Chooser)
			{
				// Recursively process evaluate chooser
				OnBakeHitAnimChooserParams(Eval->Chooser, ParamsNum, InParams);
			}
		}
		// Handle asset chooser (set parameters)
		else if (ScriptStruct == FAssetChooser::StaticStruct())
		{
			const FAssetChooser* AssetChooser = ResultStruct.GetPtr<FAssetChooser>();
			if (AssetChooser)
			{
				// Find OutputStructColumn
				for (FInstancedStruct& ColumnStruct : InChooserTable->ColumnsStructs)
				{
					if (FOutputStructColumn* OutputColumn = ColumnStruct.GetMutablePtr<FOutputStructColumn>())
					{
						FHitAnimPlaybackParams* Params = OutputColumn->GetValueForIndex(RowIdx).GetMutablePtr<FHitAnimPlaybackParams>();
						if (Params)
						{
							// Handle empty asset
							if (AssetChooser->Asset == nullptr)
							{
								Params->Index = -1;
								continue;
							}

							// Set Asset/Montage
							if (UAnimSequenceBase* Asset = Cast<UAnimSequenceBase>(AssetChooser->Asset))
							{
								Params->Asset = Asset;
							}
							else if (UAnimMontage* Montage = Cast<UAnimMontage>(AssetChooser->Asset))
							{
								Params->Montage = Montage;
							}

							// Set baked Index (incrementing across all nested tables)
							Params->Index = ParamsNum;
							++ParamsNum;
						}
					}
				}
			}
		}
	}
#endif
}

// Main function: Call recursive helper (learned from VMM_Library::SortChooserParamsIndex)
void UNeonHitCommon::SortHitAnimChooserParams(UChooserTable* InChooserTable, int32& InIndex, TArray<FHitAnimPlaybackParams>& OutParams)
{
#if WITH_EDITORONLY_DATA
	if (InChooserTable == nullptr)
	{
		NEON_UE_LOG(nullptr, LogNeonHitReaction, Error, TEXT("[CHT Sort] InChooserTable is null!"));
		return;
	}
	
	// Call recursive helper to process all rows (including nested choosers)
	OnSortHitAnimChooserParams(InChooserTable, InIndex, OutParams);
	
	// Mark as dirty (only once at the end)
	InChooserTable->MarkPackageDirty();
	
	NEON_UE_LOG(nullptr, LogNeonHitReaction, Log, TEXT("[CHT Sort] Completed! Sorted %d params, collected %d entries"),
		InIndex, OutParams.Num());
#else
	NEON_UE_LOG(nullptr, LogNeonHitReaction, Warning, TEXT("[CHT Sort] Sort functions only available in editor builds!"));
#endif
}

// Recursive helper: Process rows and handle nested choosers (learned from VMM_Library::OnSortChooserLocomotionParamsIndex)
void UNeonHitCommon::OnSortHitAnimChooserParams(UChooserTable* InChooserTable, int32& InIndex, TArray<FHitAnimPlaybackParams>& OutParams)
{
#if WITH_EDITORONLY_DATA
	if (InChooserTable == nullptr)
	{
		return;
	}
	
	int32 RowCount = InChooserTable->ResultsStructs.Num();
	for (int32 RowIdx = 0; RowIdx < RowCount; ++RowIdx)
	{
		const FInstancedStruct& ResultStruct = InChooserTable->ResultsStructs[RowIdx];
		if (!ResultStruct.IsValid()) continue;

		const UScriptStruct* ScriptStruct = ResultStruct.GetScriptStruct();

		// Handle nested chooser (recursion)
		if (ScriptStruct == FNestedChooser::StaticStruct())
		{
			const FNestedChooser* Nested = ResultStruct.GetPtr<FNestedChooser>();
			if (Nested && Nested->Chooser)
			{
				// Recursively process nested chooser
				OnSortHitAnimChooserParams(Nested->Chooser, InIndex, OutParams);
			}
		}
		// Handle evaluate chooser (recursion)
		else if (ScriptStruct == FEvaluateChooser::StaticStruct())
		{
			const FEvaluateChooser* Eval = ResultStruct.GetPtr<FEvaluateChooser>();
			if (Eval && Eval->Chooser)
			{
				// Recursively process evaluate chooser
				OnSortHitAnimChooserParams(Eval->Chooser, InIndex, OutParams);
			}
		}
		// Collect params from AssetChooser
		else if (ScriptStruct == FAssetChooser::StaticStruct())
		{
			for (const FInstancedStruct& ColumnStruct : InChooserTable->ColumnsStructs)
			{
				if (const FOutputStructColumn* OutputColumn = ColumnStruct.GetPtr<FOutputStructColumn>())
				{
					if (const FHitAnimPlaybackParams* Params = OutputColumn->GetValueForIndex(RowIdx).GetPtr<FHitAnimPlaybackParams>())
					{
						if (Params->Index == InIndex)
						{
							OutParams.Add(*Params);
							++InIndex;
							return;
						}
					}
				}
			}
		}
	}
#endif
}

UAnimMontage* UNeonHitCommon::EvaluateSpawnAnimationChooser(UChooserTable* SpawnChooser, const FSpawnAnimChooserFilterParameters& FilterParams, FSpawnAnimPlaybackParams& OutPlaybackParams)
{
	// Check if ChooserTable is valid
	if (SpawnChooser == nullptr)
	{
		NEON_UE_LOG(nullptr, LogNeonHitReaction, Warning, TEXT("[CHT] EvaluateSpawnAnimationChooser: SpawnChooser is null"));
		return nullptr;
	}
	
	// Chooser Evaluation
	FChooserEvaluationContext EvaluationContext;
	FSpawnAnimChooserFilterParameters MutableFilterParams = FilterParams;
	EvaluationContext.AddStructParam(MutableFilterParams);     // 输入条件
	EvaluationContext.AddStructParam(OutPlaybackParams);       // 输出结果 (CHT会自动填充)
	
	// Add Owner object param if available (for Rewind)
	if (FilterParams.Owner)
	{
		EvaluationContext.AddObjectParam(FilterParams.Owner);
	}

	// CHT返回AnimMontage，同时填充OutPlaybackParams
	UObject* Result = nullptr;
	UChooserTable::EvaluateChooser(EvaluationContext, SpawnChooser, 
		FObjectChooserBase::FObjectChooserIteratorCallback::CreateLambda([&Result](UObject* InResult)
		{
			if (InResult && InResult->IsA(UAnimMontage::StaticClass()))
			{
				Result = InResult;
				return FObjectChooserBase::EIteratorStatus::Stop;
			}
			return FObjectChooserBase::EIteratorStatus::Continue;
		}));
	
	UAnimMontage* SelectedMontage = Cast<UAnimMontage>(Result);
	if (SelectedMontage)
	{
		NEON_UE_LOG(nullptr, LogNeonHitReaction, Log, TEXT("[CHT] Selected Spawn AnimMontage: %s, PlayRate: %.2f, Section: %s, ServerInclude: %d, TickBones: %d"),
			*SelectedMontage->GetName(), OutPlaybackParams.PlayRate, *OutPlaybackParams.StartSectionName.ToString(), 
			OutPlaybackParams.bShouldRunOnServer, OutPlaybackParams.bTickPoseAndRefreshBones);
	}
	else
	{
		NEON_UE_LOG(nullptr, LogNeonHitReaction, Warning, TEXT("[CHT] No valid Spawn AnimMontage selected from SpawnChooser"));
	}
	
	return SelectedMontage;
}

void UHitReactionDataAsset::PostLoad()
{
	Super::PostLoad();

// 	GlobalDefaultInfo.DefaultPartDamageMultip = GlobalDefaultInfo.DefaultDamageMultiplier;
// 	GlobalDefaultInfo.DefaultMainDamageMultip = GlobalDefaultInfo.DefaultDamageMultiplier;
// 	GlobalDefaultInfo.DefaultExplosionResistanceFactor = GlobalDefaultInfo.ExplosionResistanceFactor;
//
// 	for (FBodyPartInfo& BodyPartInfo : SeparateBodyParts)
// 	{
// 		BodyPartInfo.HitInfo.PartDamageMultip = BodyPartInfo.HitInfo.DamageMultip;
// 		BodyPartInfo.HitInfo.MainDamageMultip = BodyPartInfo.HitInfo.DamageMultip;
// 	}
//
// 	for (FCombinedBodyPartInfo& BodyPartInfo : CombinationBodyParts)
// 	{
// 		BodyPartInfo.HitInfo.PartDamageMultip = BodyPartInfo.HitInfo.DamageMultip;
// 		BodyPartInfo.HitInfo.MainDamageMultip = BodyPartInfo.HitInfo.DamageMultip;
// 	}
// 	for (FBodyPartInfo& BodyPartInfo : SeparateBodyParts)
// 	{
// 		FReplaceDestoriedBodyPartInfo& DestoriedBodyPartInfo = BodyPartInfo.HitInfo.DestoriedPartInfo.ReplaceBodyPartHitInfo;
// 		DestoriedBodyPartInfo.MainDamageMultip = DestoriedBodyPartInfo.DamageMultip;
// 		DestoriedBodyPartInfo.PartDamageMultip = DestoriedBodyPartInfo.DamageMultip;
// 	}
//
// 	for (FCombinedBodyPartInfo& BodyPartInfo : CombinationBodyParts)
// 	{
// 		FReplaceDestoriedBodyPartInfo& DestoriedBodyPartInfo = BodyPartInfo.HitInfo.DestoriedPartInfo.ReplaceBodyPartHitInfo;
// 		DestoriedBodyPartInfo.MainDamageMultip = DestoriedBodyPartInfo.DamageMultip;
// 		DestoriedBodyPartInfo.PartDamageMultip = DestoriedBodyPartInfo.DamageMultip;
// 	}
// 	for (FCombinedBodyPartInfo& BodyPartInfo : CombinationBodyParts)
// 	{
// 		if(BodyPartInfo.HitInfo.ArmorLevel < 0)
// 			BodyPartInfo.HitInfo.ArmorLevel = 0;
// 		if(BodyPartInfo.HitInfo.ExplosionResistanceFactor < 0)
// 			BodyPartInfo.HitInfo.ExplosionResistanceFactor = 0;
// 	}
}

#if WITH_EDITOR
void UHitReactionDataAsset::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);
	// 每次编辑器中修改属性后，自动检测重复的CustomBodyPartName
	ValidateBodyPartNames();
}

void UHitReactionDataAsset::ValidateBodyPartNames()
{
	TSet<FName> UsedNames;
	TArray<FName> DuplicateNames;
	// 检查 SeparateBodyParts
	for (int32 i = 0; i < SeparateBodyParts.Num(); ++i)
	{
		const FName& PartName = SeparateBodyParts[i].CustomBodyPartName;
		if (PartName != NAME_None)
		{
			if (UsedNames.Contains(PartName))
			{
				DuplicateNames.AddUnique(PartName);
				NEON_UE_LOG(this, LogNeonHitReaction, Error, TEXT("[配置错误] SeparateBodyParts[%d] 的 CustomBodyPartName '%s' 重复了！"),
					i, *PartName.ToString());
			}
			else
			{
				UsedNames.Add(PartName);
			}
		}
	}

	// 检查 CombinationBodyParts
	for (int32 i = 0; i < CombinationBodyParts.Num(); ++i)
	{
		const FName& PartName = CombinationBodyParts[i].CustomBodyPartName;
		if (PartName != NAME_None)
		{
			if (UsedNames.Contains(PartName))
			{
				DuplicateNames.AddUnique(PartName);
				NEON_UE_LOG(this, LogNeonHitReaction, Error, TEXT("[配置错误] CombinationBodyParts[%d] 的 CustomBodyPartName '%s' 重复了！"),
					i, *PartName.ToString());
			}
			else
			{
				UsedNames.Add(PartName);
			}
		}
	}

	// 如果发现重复，在编辑器中弹窗提醒
	if (DuplicateNames.Num() > 0)
	{
		FString ErrorMsg = TEXT("发现重复的 CustomBodyPartName:\n");
		for (const FName& DupName : DuplicateNames)
		{
			ErrorMsg += FString::Printf(TEXT("  - %s\n"), *DupName.ToString());
		}
		ErrorMsg += TEXT("\n请修改为唯一的名称！");

		FMessageDialog::Open(EAppMsgType::Ok, FText::FromString(ErrorMsg));
	}
}
#endif

bool UHitReactionDataAsset::GetPassiveThresholdPercentForPart(FName BodyPartName, float& OutThresholdPercent) const
{
	for (const FBodyPartInfo& Part : SeparateBodyParts)
	{
		if (Part.CustomBodyPartName == BodyPartName && Part.bEnablePassiveThreshold)
		{
			OutThresholdPercent = Part.PassiveThresholdPercent;
			return true;
		}
	}
	for (const FCombinedBodyPartInfo& Part : CombinationBodyParts)
	{
		if (Part.CustomBodyPartName == BodyPartName && Part.bEnablePassiveThreshold)
		{
			OutThresholdPercent = Part.PassiveThresholdPercent;
			return true;
		}
	}
	return false;
}

#pragma endregion


#pragma region BodyPartNetInfo

void FBodyPartNetInfoList::PreReplicatedRemove(const TArrayView<int32> RemovedIndices, int32 FinalSize)
{
	if (OwnerHitComponent)
	{
		OwnerHitComponent->PreReplicatedRemove(RemovedIndices, FinalSize);
	}
}

void FBodyPartNetInfoList::PostReplicatedAdd(const TArrayView<int32> AddedIndices, int32 FinalSize)
{
	if (OwnerHitComponent)
	{
		OwnerHitComponent->PostReplicatedAdd(AddedIndices, FinalSize);
	}
}

void FBodyPartNetInfoList::PostReplicatedChange(const TArrayView<int32> ChangedIndices, int32 FinalSize)
{
	if (OwnerHitComponent)
	{
		OwnerHitComponent->PostReplicatedChange(ChangedIndices, FinalSize);
	}
}
#pragma endregion
