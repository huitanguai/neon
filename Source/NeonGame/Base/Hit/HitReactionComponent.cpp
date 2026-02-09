// Fill out your copyright notice in the Description page of Project Settings.


#include "Base/Hit/HitReactionComponent.h"
#include "GameFramework/GameStateBase.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "AI/Character/NeonAICharacter.h"
#include "AI/NeonAIBlueprintLibrary.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Base/Character/NeonCharacterBase.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Teams/LyraTeamSubsystem.h"
#include "NiagaraFunctionLibrary.h"
#include "Kismet/KismetMathLibrary.h"
#include "Animation/AnimInstance.h"
#include "Algo/RandomShuffle.h"
#include "Physics/LyraCollisionChannels.h"
#include "AbilitySystemComponent.h"
#include "PostProcess/CameraPostProcess/NeonCameraPostProcessMgrComponent.h"
#include "Messages/LyraVerbMessage.h"
#include "GameFramework/GameplayMessageSubsystem.h"
#include "AkGameplayStatics.h"
#include "Components/DecalComponent.h"
#include "RootMotion/VMM_AnimInstance.h"
#include "Tools/NeonBlueprintFunctionLibrary.h"
#include "Tools/NeonGameplayGlobalGameSetting.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/Engine.h"
#include "HAL/IConsoleManager.h"
#include "Net/UnrealNetwork.h"
#include "Base/Hit/NeonAICorpseManagerSubsystem.h"
#include "Base/Hit/NeonDismemberPart.h"
#include "UObject/FindObjectFlags.h"
#include "Tools/NeonLogSetting.h"

#pragma region StructDefine

#pragma endregion

// ========== FHitReactionTickState 方法实现 ========== Start
#pragma region FHitReactionTickState

void FHitReactionTickState::Reset()
{
	DestroyDelayStartTime = -1.0f;
	DestroyDelayDuration = 0.0f;
}

void FHitReactionTickState::SetDestroyDelay(float CurrentTime, float Duration)
{
	DestroyDelayStartTime = CurrentTime;
	DestroyDelayDuration = Duration;
}

void FHitReactionTickState::ClearDestroyDelay()
{
	DestroyDelayStartTime = -1.0f;
	DestroyDelayDuration = 0.0f;
}

bool FHitReactionTickState::IsDestroyDelaySet() const
{
	return DestroyDelayStartTime >= 0.0f && DestroyDelayDuration > 0.0f;
}

#pragma endregion
// ========== FHitReactionTickState 方法实现 ========== End

#pragma region CompDefault
// Sets default values for this component's properties
UHitReactionComponent::UHitReactionComponent()
	:IsFirstCreate(true)
	,IsInitialized(false)
	, BodyPartNetInfoList(this)
{
	// Set this component to be initialized when the game starts, and to be ticked every frame.  You can turn these features
	// off to improve performance if you don't need them.
	PrimaryComponentTick.bCanEverTick = true;

	SpecialDeathEffectExecuted = false;
	ApplyDeathExecuted = false;
	SetIsReplicatedByDefault(true);
}


// Called when the game starts
void UHitReactionComponent::BeginPlay()
{
	Super::BeginPlay();

#if HIT_WITH_NEW_PLAN == 1
	Initialize();
#else
	InitNeonHitComp();
#endif // HIT_WITH_NEW_PLAN
}

void UHitReactionComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	// 从尸体管理子系统中取消注册
	if (UWorld* World = GetWorld())
	{
		if (UNeonAICorpseManagerSubsystem* CorpseManager = UNeonAICorpseManagerSubsystem::Get(World))
		{
			CorpseManager->UnregisterCorpse(this);
		}
	}

	Super::EndPlay(EndPlayReason);
}

// Called every frame
void UHitReactionComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	// 调用 DeathRagdollRuntimeInfo 的 Tick，处理所有定时器逻辑
	if (DeathRagdollRuntimeInfo)
	{
		DeathRagdollRuntimeInfo->Tick(DeltaTime);
	}

	// ========== 处理延迟任务（基于时间的延迟）==========
	if (UWorld* World = GetWorld())
	{
		float CurrentTime = World->GetTimeSeconds();

		// 处理销毁延迟
		if (TickState.IsDestroyDelaySet())
		{
			float ElapsedTime = CurrentTime - TickState.DestroyDelayStartTime;
			if (ElapsedTime >= TickState.DestroyDelayDuration)
			{
				// 延迟时间到，清理延迟状态并调用 KillSelf
				TickState.ClearDestroyDelay();
				KillSelf();
				return; // 销毁后不再执行后续逻辑
			}
		}
	}
}

#pragma endregion

#pragma region PublicFunction
// 部位是否可以穿透
bool UHitReactionComponent::IsBodyPartCanBePenetrate(int32 HitLevel, const FName& BoneName)
{
	if (!IsInitialized || HitReactionData == nullptr)
	{// 还未初始化正常，或者没有部位配置，无法进行相关计算
		return true;
	}
	int32* pIndex = CacheSocketNameIndexs.Find(BoneName);
	if (pIndex != nullptr && BodyPartRuntimeInfos.Num() > *pIndex)
	{
		const FBodyPartRuntimeInfo& BodyPartRuntimeInfo = BodyPartRuntimeInfos[*pIndex];
		return HitLevel >= BodyPartRuntimeInfo.ArmorLevel;
	}

	return HitLevel >= HitReactionData->GlobalDefaultInfo.DefaultArmorLevel;
}

// 是否是弱点部位
bool UHitReactionComponent::IsWeakPoint(const FName& BoneName)
{
	if (!IsInitialized || HitReactionData == nullptr)
	{
		return false;
	}

	int32* pIndex = CacheSocketNameIndexs.Find(BoneName);
	if (pIndex && BodyPartRuntimeInfos.Num() > *pIndex)
	{
		const FBodyPartRuntimeInfo& BodyPartRuntimeInfo = BodyPartRuntimeInfos[*pIndex];
		const FBodyPartHitInfo* pBodyPartHitInfo = BodyPartRuntimeInfo.GetBodyPartHitInfo(HitReactionData);

		if (pBodyPartHitInfo)
		{
			return pBodyPartHitInfo->bWeakPoint;
		}
	}
	return false;
}

bool UHitReactionComponent::IsWeakPointByPartRuntimeInfo(const FBodyPartRuntimeInfo& BodyPartRuntimeInfo)
{
	if (!IsInitialized || HitReactionData == nullptr)
	{
		return false;
	}
	if (const FBodyPartHitInfo* pBodyPartHitInfo = BodyPartRuntimeInfo.GetBodyPartHitInfo(HitReactionData))
	{
		return pBodyPartHitInfo->bWeakPoint;
	}
	return false;
}

TArray<FName> UHitReactionComponent::GetAssociatedSocketNamesByPartInfo(const FBodyPartRuntimeInfo& BodyPartRuntimeInfo)
{
	return BodyPartRuntimeInfo.GetAssociatedSocketNames(HitReactionData);
}

// 是否是可破坏隐藏或者断肢部位
bool UHitReactionComponent::IsDismemberOrDestructiblePart(const FName& BoneName)
{
	if (!IsInitialized || HitReactionData == nullptr)
	{// 还未初始化正常，或者没有部位配置，无法进行相关计算
		return false;
	}

	int32* pIndex = CacheSocketNameIndexs.Find(BoneName);
	if (pIndex != nullptr && BodyPartRuntimeInfos.Num() > *pIndex)
	{
		const FBodyPartRuntimeInfo& BodyPartRuntimeInfo = BodyPartRuntimeInfos[*pIndex];
		const FBodyPartHitInfo* pBodyPartHitInfo = BodyPartRuntimeInfo.GetBodyPartHitInfo(HitReactionData);

		if (pBodyPartHitInfo)
		{
			return pBodyPartHitInfo->bCanBeDismembered || (pBodyPartHitInfo->bCanBeDestroyed && pBodyPartHitInfo->DestoriedPartInfo.bHideBoneWhenDestroyed);
		}
	}
	return false;
}

float UHitReactionComponent::GetLevelModifierHealthMultiplier()
{
	if (ANeonAICharacter* AICharacter = Cast<ANeonAICharacter>(NeonCharacterOwner))
	{
		return AICharacter->GetLevelModifierHealthMultiplier();		
	}
	return 1.f;
}

int UHitReactionComponent::BodyPartHeal(const FName& BodyPartName, float HealAmount)
{
	if (!IsInitialized || HitReactionData == nullptr)
	{// 还未初始化正常，或者没有部位配置，无法进行相关计算
		return 0.0f;
	}
#if HIT_WITH_NEW_PLAN == 1
	if (FBodyPartRuntimeInfo* BodyPartRuntimeInfo = BodyPartRuntimeInfos.FindByKey(BodyPartName))
	{
		float MaxBodyPartHealth = BodyPartRuntimeInfo->MaxHealth;
		float HealthBefore = BodyPartRuntimeInfo->CurrentHealth;
		BodyPartRuntimeInfo->CurrentHealth += HealAmount;
		BodyPartRuntimeInfo->CurrentHealth = FMath::Clamp(BodyPartRuntimeInfo->CurrentHealth, 0.0f, MaxBodyPartHealth);

		if (BodyPartRuntimeInfo->IsDestoried)
		{// 如果部位之前已经处于破坏状态，这里发一个部位破坏状态恢复的委托
			OnPartDestroyStateChangeDelegate.Broadcast(BodyPartName, true);
			BodyPartRuntimeInfo->IsDestoried = false;

			if (ANeonAICharacter* AICharacter = Cast<ANeonAICharacter>(NeonCharacterOwner))
			{
				if (const FBodyPartHitInfo* BodyPartHitInfo = BodyPartRuntimeInfo->GetBodyPartHitInfo(HitReactionData))
				{
					const FDestoriedPartInfo& DestoryeydPartInfo = BodyPartHitInfo->DestoriedPartInfo;
					if (DestoryeydPartInfo.DestroyedEventTag.IsValid())
					{
						AICharacter->RemoveDestoriedBodyPartTag(DestoryeydPartInfo.DestroyedEventTag);
					}
				}
			}
		}
		if (HealthBefore != BodyPartRuntimeInfo->CurrentHealth)
		{
			UpdateBodyPartNetInfo(*BodyPartRuntimeInfo, true);
			OnBodyPartHealthChanged.Broadcast(BodyPartRuntimeInfo->BodyPartName, HealthBefore, BodyPartRuntimeInfo->CurrentHealth);
		}
		
		return BodyPartRuntimeInfo->CurrentHealth;
	}

#else
	for (FBodyPartRuntimeInfo& BodyPartRuntimeInfo : BodyPartRuntimeInfos)
	{
		if (BodyPartRuntimeInfo.BodyPartName == BodyPartName)
		{
			float MaxBodyPartHealth = BodyPartRuntimeInfo.MaxHealth;
			BodyPartRuntimeInfo.CurrentHealth += HealAmount;
			BodyPartRuntimeInfo.CurrentHealth = FMath::Clamp(BodyPartRuntimeInfo.CurrentHealth, 0.0f, MaxBodyPartHealth);

			if (BodyPartRuntimeInfo.AlreadyDestoried)
			{// 如果部位之前已经处于破坏状态，这里发一个部位破坏状态恢复的委托
				OnPartDestroyStateChangeDelegate.Broadcast(BodyPartName, true);
				BodyPartRuntimeInfo.AlreadyDestoried = false;

				if (ANeonAICharacter* AICharacter = Cast<ANeonAICharacter>(NeonCharacterOwner))
				{
					if (const FBodyPartHitInfo* BodyPartHitInfo = BodyPartRuntimeInfo.GetBodyPartHitInfo(HitReactionData))
					{
						const FDestoriedPartInfo& DestoriedPartInfo = BodyPartHitInfo->DestoriedPartInfo;
						if (DestoriedPartInfo.DestroiedEventTag.IsValid())
						{
							AICharacter->RemoveDestoriedBodyPartTag(DestoriedPartInfo.DestroiedEventTag);
						}
					}
				}
			}

			//return BodyPartRuntimeInfo.CurrentHealth;
		}
	}
#endif
	return 0.0f;
}

void UHitReactionComponent::SetBodyPartArmolLevel(const FName& BodyPartName, int NewArmolLevel)
{
	if (!IsInitialized || HitReactionData == nullptr)
	{// 还未初始化正常，或者没有部位配置，无法进行相关计算
		return;
	}

	int UseArmolLevel = NewArmolLevel;
	if (UseArmolLevel < 0)
	{
		UseArmolLevel = HitReactionData->GlobalDefaultInfo.DefaultArmorLevel;
	}
#if HIT_WITH_NEW_PLAN == 1
	if (FBodyPartRuntimeInfo* BodyPartRuntimeInfo = BodyPartRuntimeInfos.FindByKey(BodyPartName))
	{
		if (BodyPartRuntimeInfo->ArmorLevel != UseArmolLevel)
		{
			BodyPartRuntimeInfo->ArmorLevel = UseArmolLevel;
			UpdateBodyPartNetInfo(*BodyPartRuntimeInfo, true);
		}
	}
#else
	if (FBodyPartRuntimeInfo* BodyPartRuntimeInfo = BodyPartRuntimeInfos.FindByKey(BodyPartName))
	{
		BodyPartRuntimeInfo->ArmorLevel = UseArmolLevel;
	}
#endif
}

int UHitReactionComponent::GetMaxBodyPartHealth(const FName& BodyPartName)
{
	if (!IsInitialized || HitReactionData == nullptr)
	{// 还未初始化正常，或者没有部位配置，无法进行相关计算
		return 0.0f;
	}
#if HIT_WITH_NEW_PLAN == 1
	if (FBodyPartRuntimeInfo* BodyPartRuntimeInfo = BodyPartRuntimeInfos.FindByKey(BodyPartName))
	{
		return BodyPartRuntimeInfo->MaxHealth;
	}
#else
	for (FBodyPartRuntimeInfo& BodyPartRuntimeInfo : BodyPartRuntimeInfos)
	{
		if (BodyPartRuntimeInfo.BodyPartName == BodyPartName)
		{
			return BodyPartRuntimeInfo.MaxHealth;
		}
	}
#endif
	return 0.0f;
}

int UHitReactionComponent::GetCurrentBodyPartHealth(const FName& BodyPartName)
{
	if (!IsInitialized || HitReactionData == nullptr)
	{// 还未初始化正常，或者没有部位配置，无法进行相关计算
		return 0.0f;
	}
#if HIT_WITH_NEW_PLAN == 1
	if (FBodyPartRuntimeInfo* BodyPartRuntimeInfo = BodyPartRuntimeInfos.FindByKey(BodyPartName))
	{
		return BodyPartRuntimeInfo->CurrentHealth;
	}
#else
	for (FBodyPartRuntimeInfo& BodyPartRuntimeInfo : BodyPartRuntimeInfos)
	{
		if (BodyPartRuntimeInfo.BodyPartName == BodyPartName)
		{
			return BodyPartRuntimeInfo.CurrentHealth;
		}
	}
#endif
	return 0.0f;
}
#pragma endregion

#pragma region PublicEvent
void UHitReactionComponent::ResetPublicEvent()
{
	OnHitAnimPlayed.Clear();
	OnBodyPartDismember.Clear();
	PostHitEvent.Clear();
	OnDamageEventReceived.Clear();
	OnBodyPartHealthDepleted.Clear();
	OnPartDestroyStateChangeDelegate.Clear();
}
#pragma endregion

#pragma region KeyData
bool UHitReactionComponent::InitKeyCacheData()
{
	// 缓存Owner
	NeonCharacterOwner = Cast<ANeonCharacterBase>(GetOwner());
	if (NeonCharacterOwner == nullptr)
	{
		NEON_UE_LOG(GetOwner(), LogNeonHitReaction, Error, TEXT("[HitReaction-Init] InitKeyCacheData Error, NeonCharacterOwner is null!"));
		return false;
	}
	CharacterOwnerName = NeonCharacterOwner->GetName();
	if (HitReactionData == nullptr)
	{// 跟初始化的时序有关，这里主动获取一下配置
		if (ANeonAICharacter* NeonAICharacter = Cast<ANeonAICharacter>(NeonCharacterOwner))
		{
			if (const UNeonAIConfigAsset* NeonAIConfigAsset = NeonAICharacter->GetAIConfigAsset())
			{
				HitReactionData = NeonAIConfigAsset->HitReactionConfig;
			}
		}
	}

	if (HitReactionData == nullptr)
	{
		NEON_UE_LOG(GetOwner(), LogNeonHitReaction, Error, TEXT("[HitReaction-Init] %s InitKeyCacheData Error, HitReactionData is null!"), *CharacterOwnerName);
		return false;
	}

	// 缓存Mesh组件
	RootMeshComponent = NeonCharacterOwner->GetMesh();
	if (RootMeshComponent == nullptr)
	{
		NEON_UE_LOG(GetOwner(), LogNeonHitReaction, Error, TEXT("[HitReaction-Init] %s InitKeyCacheData Error, MeshRoot is null!"), *CharacterOwnerName);
		return false;
	}
	// 获取Mesh资源
	SkeletalMesh = RootMeshComponent->GetSkeletalMeshAsset();
	if (SkeletalMesh == nullptr)
	{
		NEON_UE_LOG(GetOwner(), LogNeonHitReaction, Error, TEXT("[HitReaction-Init] %s InitKeyCacheData Error, SkeletalMesh is null!"), *CharacterOwnerName);
		return false;
	}

	if (IsFirstCreate)
	{
		// 缓存角色类型
		if (INeonDamageHandlerInterface* NeonDamageTarget = Cast<INeonDamageHandlerInterface>(GetOwner()))
		{
			RoleType = NeonDamageTarget->GetRoleType();
		}
		// 缓存Mesh相关配置
		MeshDefaultCollisionProfileName = RootMeshComponent->GetCollisionProfileName();
		CachedMeshRelativeTransform = RootMeshComponent->GetRelativeTransform();
		CachedMeshCollisionEnabled = RootMeshComponent->GetCollisionEnabled();
	}

	return true;
}

#pragma endregion

#pragma region InnerCommonFunction


bool UHitReactionComponent::IsBoneTraceable(const FNeonDamageContext& DamageContext, const FBodyPartRuntimeInfo& BodyPartRuntimeInfo)
{
#if HIT_WITH_NEW_PLAN == 0
	if (HitReactionData && RootMeshComponent && RootMeshComponent->DoesSocketExist(BodyPartRuntimeInfo.SocketName))
	{
		TArray<FName> TmpBoneSockets;

		if (BodyPartRuntimeInfo.CombinationBodyPartIndex > 0 && HitReactionData->CombinationBodyParts.Num() > BodyPartRuntimeInfo.CombinationBodyPartIndex)
		{
			TmpBoneSockets = HitReactionData->CombinationBodyParts[BodyPartRuntimeInfo.CombinationBodyPartIndex].CombinedSocketNames;
		}
		else
		{
			TmpBoneSockets.Add(BodyPartRuntimeInfo.SocketName);
		}

		const FVector& TraceEnd = RootMeshComponent->GetSocketLocation(BodyPartRuntimeInfo.SocketName);
		const FVector& TraceDirection = (TraceEnd - DamageContext.DamageCauserExtendInfo.CauserOrigin).GetSafeNormal(0.1f);
		float TraceDistance = FVector::Distance(DamageContext.DamageCauserExtendInfo.CauserOrigin, TraceEnd);

		FHitResult HitResult;
		FCollisionQueryParams QueryParams;
		QueryParams.bTraceComplex = true;
		QueryParams.AddIgnoredActor(DamageContext.DamageCauser.Get());

		// 执行射线检测
		if (GetWorld()->LineTraceSingleByChannel(
			HitResult,
			DamageContext.DamageCauserExtendInfo.CauserOrigin,
			DamageContext.DamageCauserExtendInfo.CauserOrigin + TraceDirection * TraceDistance,
			Lyra_TraceChannel_Weapon,
			QueryParams))
		{
			// 检查命中的组件是否是骨骼网格体
			USkeletalMeshComponent* HitSkeletalMesh = Cast<USkeletalMeshComponent>(HitResult.GetComponent());
			if (HitSkeletalMesh == RootMeshComponent && TmpBoneSockets.Contains(HitResult.BoneName))
			{// 命中的SkeletalMeshComp和SocketName是对应的
				return true;
			}
		}
		else
		{// 射线检测没有碰到对象，说明没遮挡
			return true;
		}
	}
#endif
	return false;
}

FBodyPartRuntimeInfo* UHitReactionComponent::GetBodyPartRuntimeInfo(const FName& SocketName)
{
	if (!IsInitialized || HitReactionData == nullptr)
	{// 还未初始化正常，或者没有部位配置，无法进行相关计算
		return nullptr;
	}

	int32* pIndex = CacheSocketNameIndexs.Find(SocketName);
	if (pIndex != nullptr && BodyPartRuntimeInfos.Num() > *pIndex)
	{
		return &BodyPartRuntimeInfos[*pIndex];
	}

	return nullptr;
}

FBodyPartRuntimeInfo UHitReactionComponent::GetBodyPartRuntimeInfoBySocketName(const FName& SocketName)
{
	if (!IsInitialized || HitReactionData == nullptr)
	{// 还未初始化正常，或者没有部位配置，无法进行相关计算
		return {};
	}

	int32* pIndex = CacheSocketNameIndexs.Find(SocketName);
	if (pIndex != nullptr && BodyPartRuntimeInfos.Num() > *pIndex)
	{
		return BodyPartRuntimeInfos[*pIndex];
	}
	return {};
}

bool UHitReactionComponent::IsPartInDamageType(const FBodyPartRuntimeInfo& BodyPartRuntimeInfo, const FDamageTypeWithReaction* DamageTypeWithReaction)
{
	if (HitReactionData == nullptr || DamageTypeWithReaction == nullptr)
		return false;

	const FBodyPartHitInfo* pBodyPartHitInfo = BodyPartRuntimeInfo.GetBodyPartHitInfo(HitReactionData);
	if (pBodyPartHitInfo == nullptr)
		return false;

	if (DamageTypeWithReaction->SupportedBodyPartTypesInRadialDamage.Num() == 0)
		return true;

	int32 SupportedBodyPartType = 0;
	for (const ENeonBodyPartType& BodyPartType : DamageTypeWithReaction->SupportedBodyPartTypesInRadialDamage)
	{
		SupportedBodyPartType |= (1 << static_cast<uint32>(BodyPartType));
	}

	return (BodyPartRuntimeInfo.TotalBodyPartType & ~SupportedBodyPartType) == 0;
}

bool UHitReactionComponent::IsPartInDamageDis(const FBodyPartRuntimeInfo& BodyPartRuntimeInfo, const FVector& OriginPosition, float DamageDis, FBodyPartDistanceInfo& OutBodyPartDistanceInfo)
{
	if(RootMeshComponent == nullptr)
		return false;

#if HIT_WITH_NEW_PLAN == 1
	if (HitReactionData && BodyPartRuntimeInfo.BodyPartIndex >= 0 && BodyPartRuntimeInfo.BodyPartIndex < HitReactionData->CombinationBodyParts.Num())
	{
		const TArray<FName>& SocketNames = HitReactionData->CombinationBodyParts[BodyPartRuntimeInfo.BodyPartIndex].CombinedSocketNames;
		for (const FName& SocketName : SocketNames)
		{//判断是否整个部位包含的骨骼都是被隐藏的
			if (!CacheBrokenBones.Contains(SocketName))
			{
				const FVector& SocketPosition = RootMeshComponent->GetSocketLocation(SocketName);
				float DistanceSqr = FVector::DistSquared(SocketPosition, OriginPosition);
				if (DistanceSqr <= DamageDis * DamageDis)
				{// 部位在范围内
					OutBodyPartDistanceInfo.DistanceSqr = DistanceSqr;
					OutBodyPartDistanceInfo.OriginalIndex = BodyPartRuntimeInfo.BodyPartIndex;
					OutBodyPartDistanceInfo.SocketName = SocketName;
					OutBodyPartDistanceInfo.SocketPosition = SocketPosition;

					return true;
				}
			}
		}
		return false;
	}
#else
	const FName& SocketName = BodyPartRuntimeInfo.SocketName;
	if (CacheBrokenBones.Contains(SocketName))
	{// 此骨骼已经处于断肢隐藏状态，不用再次参与伤害计算
		return false;
	}
	const FVector& SocketPosition = RootMeshComponent->GetSocketLocation(SocketName);
	float DistanceSqr = FVector::DistSquared(SocketPosition, OriginPosition);
	if (DistanceSqr <= DamageDis * DamageDis)
	{// 部位在范围内
		OutBodyPartDistanceInfo.DistanceSqr = DistanceSqr;
		//OutBodyPartDistanceInfo.OriginalIndex = BodyPartRuntimeInfo.BodyPartIndex;
		OutBodyPartDistanceInfo.SocketName = SocketName;
		OutBodyPartDistanceInfo.SocketPosition = SocketPosition;
		return true;
	}
#endif
	return false;
}

float UHitReactionComponent::CalculateDamageMultiplier(const FNeonDamageContext& DamageContext, const FDamageTypeWithReaction* DamageTypeWithReaction)
{
	float TeamDamageMultiplier = 1.0f;
	AActor* Owner = GetOwner();
	if (!IsValid(Owner))
	{
		NEON_UE_LOG(Owner, LogNeonDamage, Error, TEXT("[DamageMultiplier] CalculateDamageMultiplier Owner is null!"));
		return 0.0f;
	}

	// 判断阵营和体型参数
	if (!DamageTypeWithReaction->IgnoreTeamOrSizeLimit)
	{// 是否忽略体型和阵营限制
		// 考虑施加伤害的主体已死亡的情况, 这会导致Instigator指针为空, 此时可尝试获取DamageCauser(Causer需派生自ANeonTeamAgentBase)
		TWeakObjectPtr<AActor> CauserObject = DamageContext.Instigator.IsValid() ? DamageContext.Instigator : DamageContext.DamageCauser;
		TeamDamageMultiplier = GetTeamDamageMultiplier(CauserObject.Get(), GetOwner(), DamageContext.CommonDamageInfo.OverrideSameTeamDamageMultiplier, DamageContext.TeamID);
		if (TeamDamageMultiplier <= 0.f)
		{
			NEON_UE_LOG(Owner, LogNeonDamage, Log, TEXT("[DamageMultiplier] %s CalculateDamageMultiplier TeamDamageMultiplier is Zero"), *(Owner->GetName()));
			return 0.0f;
		}
	}
	// 抗爆炸伤害相关系数因子
	//float StateExplosionDamageFactor = 1.f;

	float VictimDamageMultiplier = 1.0f;
	if (NeonCharacterOwner)
	{ // 受击者buf叠加伤害
		VictimDamageMultiplier = NeonCharacterOwner->GetCurrentDamageMultiplier();
	}
	
	float InstigatorDamageMultiplier = 1.0f;
	if (ANeonCharacterBase* NeonCharacterInstigator = Cast<ANeonCharacterBase>(DamageContext.Instigator))
	{// 施加者的增伤buf
		InstigatorDamageMultiplier = NeonCharacterInstigator->GetCurrentDealtDamageMultiplier();
	}

	float StateExplosionDamageFactor = 1.f;
	const FNeonCommonDamageConfig& CommonDamageInfo = DamageContext.CommonDamageInfo;
	if (CommonDamageInfo.DamageCauserType == ENeonDamageCauserType::Grenade)
	{
		// 状态爆炸系数
		if (DamageContext.Instigator.IsValid() && DamageContext.Instigator->IsA(ANeonCharacterBase::StaticClass()))
		{
			if (ANeonCharacterBase* NeonCharacterBase = Cast<ANeonCharacterBase>(DamageContext.Instigator.Get()))
			{
				if (UAbilitySystemComponent* AbilitySystemComponent = NeonCharacterBase->GetAbilitySystemComponent())
				{
					for (const auto& StateExplosionResistanceFactor : HitReactionData->StateExplosionResistanceFactors)
					{
						if (AbilitySystemComponent->HasMatchingGameplayTag(StateExplosionResistanceFactor.Key))
						{
							if (StateExplosionResistanceFactor.Value <= 0.000001f)
							{
								NEON_UE_LOG(Owner, LogNeonDamage, Warning, TEXT("[DamageMultiplier] %s StateExplosionResistanceFactor[%s, %f]"), *(Owner->GetName()), *StateExplosionResistanceFactor.Key.ToString(), StateExplosionResistanceFactor.Value);
							}
							else
							{
								StateExplosionDamageFactor *= StateExplosionResistanceFactor.Value;
							}
						}
					}
				}
			}
		}
	}
	
	float DamageMultiplier = TeamDamageMultiplier * VictimDamageMultiplier * InstigatorDamageMultiplier * StateExplosionDamageFactor;

	NEON_UE_LOG(Owner, LogNeonDamage, Log, TEXT("[DamageMultiplier] %s TeamDamageMultiplier:%.2f, VictimDamageMultiplier:%.2f, InstigatorDamageMultiplier:%.2f, StateExplosionDamageFactor:%.2f, MainDamageMultiplier:%.2f"),
	*(Owner->GetName()), TeamDamageMultiplier, VictimDamageMultiplier, InstigatorDamageMultiplier, StateExplosionDamageFactor, DamageMultiplier);

	return DamageMultiplier;
}

#pragma endregion

#pragma region Init
#if HIT_WITH_NEW_PLAN == 0
// 初始化受击反馈组件
void UHitReactionComponent::InitNeonHitComp()
{
	if (!InitKeyCacheData())
	{
		return;
	}

	if (HitReactionData != nullptr)
	{
		// 获取骨骼引用
		const FReferenceSkeleton& RefSkeleton = SkeletalMesh->GetRefSkeleton();
		TArray<FName> AllBoneNames = RefSkeleton.GetRawRefBoneNames();

		UNeonHitCommon::InitBodyPartRuntimeInfo(HitReactionData, AllBoneNames, BodyPartRuntimeInfos);
		AfterInitBodyPartRuntimeInfo();
		UNeonHitCommon::InitBodyPartMaterial(HitReactionData, RootMeshComponent, BodyPartRuntimeInfos);
		// 缓存Socket和RuntimeInfo Index
		TArray<FName> TmpConfigSocketNames;
		bHasMainMarkedRegion = false;
		MaxBodyArmolLevel = 0;
		for (int Index = 0; Index < BodyPartRuntimeInfos.Num(); ++Index)
		{
			CacheSocketNameIndexs.Add(BodyPartRuntimeInfos[Index].SocketName, Index);
			TmpConfigSocketNames.Add(BodyPartRuntimeInfos[Index].SocketName);
			const FBodyPartHitInfo* pBodyPartHitInfo = BodyPartRuntimeInfos[Index].GetBodyPartHitInfo(HitReactionData);
			if (pBodyPartHitInfo)
			{
				if (pBodyPartHitInfo->bWeakPoint)
				{
					BodyPartRuntimeInfos[Index].TotalBodyPartType |= 1 << static_cast<uint32>(ENeonBodyPartType::WeakPoint);
				}
				if (pBodyPartHitInfo->bCanBeDismembered)
				{
					BodyPartRuntimeInfos[Index].TotalBodyPartType |= 1 << static_cast<uint32>(ENeonBodyPartType::Dismember);
				}
				if (pBodyPartHitInfo->bCanBeDestroyed)
				{
					if (pBodyPartHitInfo->DestoriedPartInfo.bHideBoneWhenDestroyed)
					{
						BodyPartRuntimeInfos[Index].TotalBodyPartType |= 1 << static_cast<uint32>(ENeonBodyPartType::Destroy);
					}
					if (pBodyPartHitInfo->DestoriedPartInfo.bArmorBrokenWhenDestroyed)
					{
						BodyPartRuntimeInfos[Index].TotalBodyPartType |= 1 << static_cast<uint32>(ENeonBodyPartType::ArmorBroken);
					}
				}
				if (!pBodyPartHitInfo->bWeakPoint && !pBodyPartHitInfo->bCanBeDismembered && !pBodyPartHitInfo->bCanBeDestroyed)
				{// 没有特殊效果，则只是一个普通骨骼
					BodyPartRuntimeInfos[Index].TotalBodyPartType |= 1 << static_cast<uint32>(ENeonBodyPartType::Normal);
				}

				if (!bHasMainMarkedRegion && pBodyPartHitInfo->bMainPart)
				{// 遍历查看是否有部位被标记为主体部位
					bHasMainMarkedRegion = true;
				}

				if (pBodyPartHitInfo->ArmorLevel > MaxBodyArmolLevel)
					MaxBodyArmolLevel = pBodyPartHitInfo->ArmorLevel;
			}
		}

		if (RoleType == ERoleType::Monster)
		{// 目前只有怪物需要做受击、冲量等反馈
		//读取受击反馈配置, 设置最大时间窗口
			if (HitReactionData->HitFeedbackConfigs.Num() == 0)
			{
				UE_LOG(LogNeonHitReaction, Warning, TEXT("[DamageCalculation] %s HitReactionData.HitFeedbackConfigs.Num is 0"), *(NeonCharacterOwner->GetName()));
			}
			else
			{
				for (int Index = 0; Index < HitReactionData->HitFeedbackConfigs.Num(); ++Index)
				{
					const FHitFeedbackInfo& HitFeedbackInfo = HitReactionData->HitFeedbackConfigs[Index];
					MaxHitWindowTime = FMath::Max(MaxHitWindowTime, HitFeedbackInfo.HitTimeThreshold);
					FHitLevelRecord& HitLevelRecord = HitLevelRecords.AddDefaulted_GetRef();
					HitLevelRecord.HitLevel = HitFeedbackInfo.HitLevel;
					HitLevelRecord.HitFeedbackIndex = Index;
					HitLevelRecord.BehaviorTagContainer = HitFeedbackInfo.CharacterBehaviorTags;
				}
				//受击反馈阈值条件, 按照受击等级降序
				HitLevelRecords.Sort(FHitLevelRecord::CompareByHitRecord);
			}

			//初始化冲量反馈全局参数
			if (HitReactionData->ImpulseFeedbackConfigs.Num() == 0)
			{
				UE_LOG(LogNeonHitReaction, Warning, TEXT("[DamageCalculation] %s HitReactionData.ImpulseFeedbackConfigs.Num is 0"), *(NeonCharacterOwner->GetName()));
			}
			else
			{
				for (int Index = 0; Index < HitReactionData->ImpulseFeedbackConfigs.Num(); ++Index)
				{
					if (HitReactionData->ImpulseFeedbackConfigs[Index].SocketName == HitReactionData->GlobalImpulseSocketName)
					{
						GlobalImpulseFeedbackInfoIndex = Index;
					}
				}
				if (GlobalImpulseFeedbackInfoIndex < 0)
				{
					UE_LOG(LogNeonHitReaction, Error, TEXT("[DamageCalculation] %s No Global ImpulseFeedbackInfo!"), *(NeonCharacterOwner->GetName()));
					GlobalImpulseFeedbackInfoIndex = 0;
				}
			}

			// 初始化爆炸受击反馈相关运行时参数
			const FExplosiveDamageFeedback& ExplosiveDamageFeedback = HitReactionData->ExplosiveDamageFeedback;
			InitExplosiveFeedbackRuntimeInfo(RootMeshComponent, ExplosiveDamageFeedback);
		}

		HitSoundEffectRuntimeInfo.Init(HitReactionData->HitSoundEffectInfo);
	}
	else
	{
		UE_LOG(LogNeonHitReaction, Warning, TEXT("[DamageCalculation] %s InitNeonHitComp Error, HitReactionData is null!"), *(NeonCharacterOwner->GetName()));
	}
	UE_LOG(LogNeonHitReaction, Log, TEXT("[DamageCalculation] %s InitNeonHitComp Success!"), *(NeonCharacterOwner->GetName()));
	CacheDismemberBonesEveryDamage.Reset();
	DeathRagdollRuntimeInfo = NewObject<UDeathRagdollRuntimeInfo>(GetOwner());
	IsInitialized = true;
}
#endif

void UHitReactionComponent::Initialize()
{
	if (!IsInitialized)
	{
		if (InitKeyCacheData())
		{
			InitRuntimeInfoData();
			if (RoleType == ERoleType::Monster || RoleType == ERoleType::FriendlyAI)
			{
				InitNormalHitData();
				InitImpulseFeedbackData();
				InitBoneDismemberData();
				InitBoneDestoryData();
				InitSpecialDeathData();
				InitDeathData();
				InitHitFeedbackData();
			}

			IsInitialized = true;

			if(IsFirstCreate)
				IsFirstCreate = false;
		}
	}
}

#pragma endregion

void UHitReactionComponent::ResetHitReactionData(UHitReactionDataAsset* InHitReactionData /*= nullptr*/)
{
	// 可选覆盖新的受击配置资产
	if (InHitReactionData)
	{
		HitReactionData = InHitReactionData;
	}

#if HIT_WITH_NEW_PLAN == 1
	IsFirstCreate = false;
	IsInitialized = false;
	ResetDeathData();
	Initialize(); // 直接调用初始化函数即可
#else
	// 确保拥有者引用有效，后续 InitNeonHitComp 依赖
	if (NeonCharacterOwner == nullptr)
	{
		NeonCharacterOwner = Cast<ANeonCharacterBase>(GetOwner());
	}

	// 停止受击/死亡相关的委托绑定，避免旧状态回调
	MontageEndedDelegate.Unbind();
	DeathMontageEndedDelegate.Unbind();
	DeathMontageBlendingOutDelegate.Unbind();

	// 清空运行时缓存的部位数据与索引
	BodyPartRuntimeInfos.Reset();
	CacheSocketNameIndexs.Reset();
	bHasMainMarkedRegion = false;
	MaxBodyArmolLevel = 0;

	// 清空受击动画/反馈的运行时记录
	HitLevelRecords.Reset();
	HitValRecords.Reset();
	HitFeedbackHistory.Reset();
	CurrentHitAnimRecord = FHitAnimRecord();
	LastHitTime = 0.0;
	MaxHitWindowTime = 0.0f;

	// 清空断肢、部位破坏等缓存
	CacheBrokenBones.Reset();
	CacheDismemberBonesEveryDamage.Reset();

	// 还原冲量/爆炸/音效等反馈缓存
	GlobalImpulseFeedbackInfoIndex = -1;
	ExplosiveFeedbackRuntimeInfo = FExplosiveFeedbackRuntimeInfo();
	HitSoundEffectRuntimeInfo = FHitSoundEffectRuntimeInfo();

	// 重置死亡表现相关标志与状态
	SpecialDeathEffectExecuted = false;
	ApplyDeathExecuted = false;
	if (DeathRagdollRuntimeInfo)
	{
		DeathRagdollRuntimeInfo->UnapplyDeath();
	}

	// 重置初始化标记并重新初始化核心缓存
	IsInitialized = false;
	InitNeonHitComp();
#endif
}

#pragma region Damage
FNeonDamageResult UHitReactionComponent::ReceiveDamage(const FNeonDamageContext& DamageContext)
{
	FNeonDamageResult DamageResult;

	if (GetWorld() == nullptr)
		return DamageResult;

	// 判断是否有正常初始化
	if (!IsInitialized)
	{// 还未初始化正常，无法进行相关计算
		NEON_UE_LOG(NeonCharacterOwner, LogNeonDamage, Error, TEXT("[DamageCalculation] ReceiveDamage Error, IsInitialized is false!"));
		return DamageResult;
	}
	// 先根据伤害类型Tag获取对应的伤害表现配置
	const FGameplayTag& DamageTypeTag = DamageContext.DamageTypeTag;

	// if (!DamageTypeTag.IsValid())
	// {
	// 	UE_LOG(LogNeonHitReaction, Error, TEXT("%s UHitReactionComponent::ReceiveDamage Error, DamageTypeTag is Invalid!"), *(NeonCharacterOwner->GetName()));
	// 	return DamageResult;
	// }
	if (NeonCharacterOwner == nullptr)
		NeonCharacterOwner = Cast<ANeonCharacterBase>(GetOwner());
	if (NeonCharacterOwner == nullptr)
	{
		NEON_UE_LOG(NeonCharacterOwner, LogNeonDamage, Error, TEXT("[DamageCalculation] ReceiveDamage Error, NeonCharacterOwner is null!"));
		return DamageResult;
	}

	// 获取NeonHit全局受击配置
	const UNeonHitSettings* HitSettings = UNeonHitSettings::Get();
	if (HitSettings == nullptr)
	{
		NEON_UE_LOG(NeonCharacterOwner, LogNeonDamage, Error, TEXT("[DamageCalculation] %s ReceiveDamage Error, HitSettings is null!"), *CharacterOwnerName);
		return DamageResult;
	}
	// 获取对应的伤害表现配置
	const FDamageTypeWithReaction* DamageTypeWithReaction = HitSettings->GetDamageTypeWithReaction(DamageTypeTag);
	if (DamageTypeWithReaction == nullptr)
	{
		NEON_UE_LOG(NeonCharacterOwner, LogNeonDamage, Error, TEXT("[DamageCalculation] %s ReceiveDamage Error, DamageTypeWithReaction is null!"), *CharacterOwnerName);
		return DamageResult;
	}
	
	float CumulativeDamageFactor = CalculateDamageMultiplier(DamageContext, DamageTypeWithReaction);
	if (CumulativeDamageFactor <= 0.0f)
	{
		NEON_UE_LOG(NeonCharacterOwner, LogNeonDamage, Error, TEXT("[DamageCalculation] %s ReceiveDamage invalid, CumulativeDamageFactor is zero!"), *CharacterOwnerName);
		return DamageResult;
	}

	float OwnerHealth = NeonCharacterOwner->GetHealth();
	FRepDamageInfo RepDamageInfo;
	RepDamageInfo.SetAlreadyDead(OwnerHealth <= 0.f);
	bool OwnerIsAlive = NeonCharacterOwner->IsAlive();
	if (!OwnerIsAlive)
		RepDamageInfo.SetAlreadyDead(true);
	RepDamageInfo.SetDamageCauserType(DamageContext.CommonDamageInfo.DamageCauserType);
	RepDamageInfo.SetDamageInstigator(DamageContext.Instigator.Get());
	RepDamageInfo.SetDamageCauser(DamageContext.DamageCauser.Get());

	RepDamageInfo.SetAttackLevel(DamageContext.CommonDamageInfo.AttackLevel);
	NEON_UE_LOG(NeonCharacterOwner, LogNeonDamage, Log, TEXT("[Damage-TypeReaction] %s DamageTypeWithReaction:%s"), *CharacterOwnerName, *DamageTypeWithReaction->ToString());

	if (HitReactionData == nullptr)
	{
		DamageResult = OverallDamageWithoutReactionData(OwnerHealth, DamageTypeWithReaction, DamageContext, CumulativeDamageFactor, RepDamageInfo);
		RepDamageInfo.SetFatalDamage(DamageResult.bWasFatal);
	}
	else
	{
		if (HitReactionData->bEnableBodypartDamage)
		{
			// 根据伤害计算配置类型进行进一步计算
			switch (DamageTypeWithReaction->DamageCalculationMethod)
			{
			case EDamageCalculationMethod::BodyPartBased:
			{
				TArray<FBodypartDamageResult> OutBodypartDamageResults;
				FBodypartDamageResult BodypartDamageResult = BodyPartDamageImpl(OwnerHealth, DamageTypeWithReaction, DamageContext, CumulativeDamageFactor, RepDamageInfo, OutBodypartDamageResults);
				DamageResult.ActualDamage = BodypartDamageResult.MainBodyDamage;
				DamageResult.bWasFatal = BodypartDamageResult.bWasFatal;
				DamageResult.bDamageBlocked = BodypartDamageResult.bDamageBlocked;
				RepDamageInfo.SetFatalDamage(BodypartDamageResult.bWasFatal);

				if (DamageResult.ActualDamage >= OwnerHealth)
				{// 判断是否触发特殊死亡
					if (DamageTypeWithReaction->bEnableSpecialDeathEffects && HitReactionData->GlobalDefaultInfo.bEnableSpecialDeathEffect)
					{
						RepDamageInfo.SetSpecialDeathEffectType(DamageTypeWithReaction->SpecialDeathEffectType);
						RepDamageInfo.SetTriggerSpecialDeathEffect(true);
					}
				}
				DamageResult.BodypartDamageResults = MoveTemp(OutBodypartDamageResults);
			}
			break;
			case EDamageCalculationMethod::Overall:
			{
				DamageResult = OverallDamageImpl(OwnerHealth, DamageTypeWithReaction, DamageContext, CumulativeDamageFactor, RepDamageInfo);
				RepDamageInfo.SetFatalDamage(DamageResult.bWasFatal);
				if (DamageResult.ActualDamage >= OwnerHealth)
				{// 判断是否触发特殊死亡
					if (DamageTypeWithReaction->bEnableSpecialDeathEffects && HitReactionData->GlobalDefaultInfo.bEnableSpecialDeathEffect)
					{
						RepDamageInfo.SetSpecialDeathEffectType(DamageTypeWithReaction->SpecialDeathEffectType);
						RepDamageInfo.SetTriggerSpecialDeathEffect(true);
					}
				}
			}
			break;
			case EDamageCalculationMethod::OverallThenBodyPart:
			{
				DamageResult = OverallDamageImpl(OwnerHealth, DamageTypeWithReaction, DamageContext, CumulativeDamageFactor, RepDamageInfo);
				RepDamageInfo.SetFatalDamage(DamageResult.bWasFatal);
				if (DamageResult.ActualDamage >= OwnerHealth && DamageTypeWithReaction->bEnableSpecialDeathEffects && HitReactionData->GlobalDefaultInfo.bEnableSpecialDeathEffect)
				{// 判断是否触发特殊死亡
					RepDamageInfo.SetSpecialDeathEffectType(DamageTypeWithReaction->SpecialDeathEffectType);
					RepDamageInfo.SetTriggerSpecialDeathEffect(true);
				}
				else
				{
					TArray<FBodypartDamageResult> OutBodypartDamageResults;
					FBodypartDamageResult BodypartDamageResult = BodyPartDamageImpl(OwnerHealth, DamageTypeWithReaction, DamageContext, CumulativeDamageFactor, RepDamageInfo, OutBodypartDamageResults);
					if (BodypartDamageResult.bWasFatal)
					{//策划需求：如果击中弱点部位，血量为0时会继续作用回主体部位
						DamageResult.ActualDamage = OwnerHealth;
						DamageResult.bWasFatal = true;
						RepDamageInfo.SetFatalDamage(DamageResult.bWasFatal);
						if (DamageTypeWithReaction->bEnableSpecialDeathEffects && HitReactionData->GlobalDefaultInfo.bEnableSpecialDeathEffect)
						{// 判断是否触发特殊死亡
							RepDamageInfo.SetSpecialDeathEffectType(DamageTypeWithReaction->SpecialDeathEffectType);
							RepDamageInfo.SetTriggerSpecialDeathEffect(true);
						}
					}
					if (!BodypartDamageResult.bDamageBlocked)
					{
						DamageResult.bDamageBlocked = false;
					}
					DamageResult.BodypartDamageResults = MoveTemp(OutBodypartDamageResults);
				}
			}
			break;
			default:
				break;
			}
		}
		else
		{
			DamageResult = OverallDamageImpl(OwnerHealth, DamageTypeWithReaction, DamageContext, CumulativeDamageFactor, RepDamageInfo);
			RepDamageInfo.SetFatalDamage(DamageResult.bWasFatal);
		}
	}
	
	if (OwnerIsAlive && !RepDamageInfo.IsAlreadyDead() && !DamageResult.bWasFatal && OwnerHealth > 0.f)
	{// 处理断肢状态的影响，比如直接导致死亡
		HandleLimbDismembermentDamage(OwnerHealth, DamageResult);
		HandleBodyPartDestoriedDamage(OwnerHealth, DamageResult);
		RepDamageInfo.SetFatalDamage(DamageResult.bWasFatal);
	}

	//自定义受击方向
	if (DamageContext.CommonDamageInfo.bUseCustomHitDirection)
	{
		if (DamageContext.Instigator.Get())
		{
			FRotator ReferenceDirection = DamageContext.Instigator->GetActorRotation();
			FRotator CustomDirection = (ReferenceDirection + FRotator(0, DamageContext.CommonDamageInfo.CustomHitDirection, 0)).GetNormalized();
			FVector CustomHitLocation = NeonCharacterOwner->GetActorLocation() - CustomDirection.Vector() * 100.0f;
			RepDamageInfo.SetHitLocation(CustomHitLocation);
		}
	}
	
	RepDamageInfo.SetDamage(DamageResult.ActualDamage);
	RepDamageInfo.SetHitVal(DamageContext.CommonDamageInfo.HitVal);
	RepDamageInfo.SetDamageTypeTag(DamageContext.DamageTypeTag);

	if (!DamageResult.bDamageBlocked)
	{// 有实际造成伤害才会给客户端发RPC
		if (OwnerHealth <= 0.0f && OwnerIsAlive && !RepDamageInfo.IsFatalDamage())
		{// 这里是修正逻辑，一般不会走到这，除非有某个GE单独修改了怪的血量，导致血量和Alive状态不对应
			RepDamageInfo.SetAlreadyDead(false);
			RepDamageInfo.SetFatalDamage(true);
			NEON_UE_LOG(NeonCharacterOwner, LogNeonDamage, Warning, TEXT("[DamageReaction] %s ReceiveDamage Correction, Health <=0 but IsAlive."), *CharacterOwnerName);
		}

		//判断通用死亡表现流程是否被阻止
		if (UAbilitySystemComponent* AbilitySystemComponent = NeonCharacterOwner->GetAbilitySystemComponent(); AbilitySystemComponent && RepDamageInfo.IsFatalDamage())
		{
			if (UNeonHitSettings::Get() && UNeonHitSettings::Get()->BlockGeneralDeathTag.IsValid())
			{
				if (AbilitySystemComponent->HasMatchingGameplayTag(UNeonHitSettings::Get()->BlockGeneralDeathTag))
				{
					RepDamageInfo.SetBlockGeneralDeathAppearance(true);
				}
			}
		}
		NEON_UE_LOG(NeonCharacterOwner, LogNeonDamage, Log, TEXT("[DamageCalculation-Net] %s RepDamageInfo: %s"), *CharacterOwnerName, *RepDamageInfo.ToString());
		MulticastDamageEvent(RepDamageInfo);
	}

	AGameStateBase* GameState = GetWorld()->GetGameState();
	
#if HIT_WITH_NEW_PLAN == 0
	if (RepDamageInfo.IsFatalDamage() && GameState != nullptr && !ReplicatedDeadInfo.IsDead)
	{// 同步服务器时间
		float CurrentServerTime = GameState->GetServerWorldTimeSeconds();
		ReplicatedDeadInfo.IsDead = true;
		ReplicatedDeadInfo.ServerTime = CurrentServerTime;
		MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, ReplicatedDeadInfo, this);
	}
#else
	// 更新部位状态
	if (!RepDamageInfo.IsTriggerSpecialDeathEffect())
	{// 如果触发特殊死亡没必要进这里，减少同步数据
		//bool BodyPartMarkDirty = false;
		for (FBodyPartRuntimeInfo& BodyPartRuntimeInfo : BodyPartRuntimeInfos)
		{
			if (BodyPartRuntimeInfo.HasNewNetData)
			{
				UpdateBodyPartNetInfo(BodyPartRuntimeInfo, true);
				BodyPartRuntimeInfo.HasNewNetData = false;
				//BodyPartMarkDirty = true;
				NEON_UE_LOG(NeonCharacterOwner, LogNeonDamage, Log, TEXT("[DamageCalculation-Net] %s UpdateBodyPartNetInfo BodyPartName:%s, BodyPartHealth:%.2f, IsDestoried:%d, IsDismembered:%d, IsInExplosionDamageState:%d"),
					*CharacterOwnerName, *BodyPartRuntimeInfo.BodyPartName.ToString(), BodyPartRuntimeInfo.CurrentHealth, BodyPartRuntimeInfo.IsDestoried,
					BodyPartRuntimeInfo.IsDismembered, BodyPartRuntimeInfo.IsInExplosionDamageState);
			}
		}
	}

	// 更新整体状态
	if (RepDamageInfo.IsFatalDamage() && GameState != nullptr && !MainPartNetInfo.IsDead)
	{// 联网模式下，靠属性回调事件触发死亡表现
		float CurrentServerTime = GameState->GetServerWorldTimeSeconds();
		MainPartNetInfo.IsDead = true;
		MainPartNetInfo.DamageInstigator = DamageContext.Instigator.Get();
		MainPartNetInfo.FatalDamageTag = DamageContext.DamageTypeTag;
		MainPartNetInfo.FatalDamageImpulse = RepDamageInfo.GetHitImpulse();
		if (RepDamageInfo.GetDamageType() == ENeonDamageType::PointDamage)
		{
			MainPartNetInfo.FatalDamageHitDirection = RepDamageInfo.GetHitLocation() - RepDamageInfo.GetDamageOrigin();
			MainPartNetInfo.FatalDamageHitBone = RepDamageInfo.GetHitSocketName();
		}
		else if (RepDamageInfo.GetDamageType() == ENeonDamageType::RadialDamage)
		{
			MainPartNetInfo.FatalDamageHitDirection = NeonCharacterOwner->GetActorLocation() - RepDamageInfo.GetDamageOrigin();
		}
		MainPartNetInfo.FatalDamageServerTime = CurrentServerTime;
		MainPartNetInfo.IsTriggerSpecialDeath = RepDamageInfo.IsTriggerSpecialDeathEffect();
		MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, MainPartNetInfo, this);

		NEON_UE_LOG(NeonCharacterOwner, LogNeonDamage, Log, TEXT("[DamageCalculation-Dead] %s Receive Fatal Damage Cause Dead, MainPartNetInfo %s"),
			*CharacterOwnerName, *MainPartNetInfo.ToString());
	}
#endif
	PostHitEvent.Broadcast(DamageContext, DamageResult);
	return DamageResult;
}

float UHitReactionComponent::GetTeamDamageMultiplier(const UObject* CauserObject, const UObject* HitObject, float OverrideTeamDamageMultiplier, int32 OverrideTeamId) const
{
	float DamageInteractionAllowedMultiplier = 0.f;
	UWorld* World = GetWorld();
	if (World)
	{
		if (ULyraTeamSubsystem* TeamSubsystem = World->GetSubsystem<ULyraTeamSubsystem>())
		{
			int32 CauserTeamId = OverrideTeamId >= 0 ? OverrideTeamId : (UNeonBlueprintFunctionLibrary::GetTeamIDFromObject(CauserObject));
			int32 HitTeamId = UNeonBlueprintFunctionLibrary::GetTeamIDFromObject(HitObject);

			ELyraTeamComparison Relationship = ELyraTeamComparison::DifferentTeams;
			if ((CauserTeamId == INDEX_NONE) || (HitTeamId == INDEX_NONE))
			{
				Relationship = ELyraTeamComparison::InvalidArgument;
			}
			else
			{
				Relationship = ((CauserTeamId == HitTeamId) ? ELyraTeamComparison::OnSameTeam : ELyraTeamComparison::DifferentTeams);
			}

			if (Relationship == ELyraTeamComparison::OnSameTeam)
			{
				if (OverrideTeamDamageMultiplier >= 0.f)
				{// 未重载
					DamageInteractionAllowedMultiplier = OverrideTeamDamageMultiplier;
				}
				else
				{// 获取全局阵营参数
					DamageInteractionAllowedMultiplier = TeamSubsystem->GetTeamDamageMulti(HitObject);
				}

				//如果是怪物之间的攻击，同阵营里面需要判断体型
				const ANeonAICharacter* AICauser = Cast<ANeonAICharacter>(CauserObject);
				const ANeonAICharacter* AIHit = Cast<ANeonAICharacter>(HitObject);

				if (AICauser && AIHit && AICauser->IsMonsterSizSmaller(AIHit))
				{// 攻击者没有受击者体型大
					DamageInteractionAllowedMultiplier = 0.0f;
				}
			}
			else
			{
				DamageInteractionAllowedMultiplier = 1.0f;
			}
		}
	}
	return DamageInteractionAllowedMultiplier;
}


FBodypartDamageResult UHitReactionComponent::BodyPartDamageImpl(float RemainingHP, const FDamageTypeWithReaction* DamageTypeWithReaction, const FNeonDamageContext& DamageContext, float DamageMultiplier, FRepDamageInfo& OutRepDamageInfo, TArray<FBodypartDamageResult>& OutBodypartDamageResults)
{
	FBodypartDamageResult DamageResult;
	if (DamageTypeWithReaction == nullptr || NeonCharacterOwner == nullptr || HitReactionData == nullptr)
	{
		NEON_UE_LOG(NeonCharacterOwner, LogNeonDamage, Error, TEXT("[DamageCalculation] BodyPartDamageImpl1 Error! DamageTypeWithReaction or NeonCharacterOwner or HitReactionData is null"));
		return DamageResult;
	}

	const FDamageCauserExtendInfo& DamageCauserExtendInfo = DamageContext.DamageCauserExtendInfo;
	const FNeonCommonDamageConfig& CommonDamageInfo = DamageContext.CommonDamageInfo;
	OutRepDamageInfo.SetDamageType(DamageTypeWithReaction->DamageType);
	OutRepDamageInfo.SetHitImpulse(CommonDamageInfo.AttackImpulse);

	int DamagedPartInRadialDamageCount = 0; // 实际造成了多少个骨骼的伤害
	int MatchSocketNum = 0; // 匹配的骨骼数目
	bool IsHitMainBodyPart = false; // 是否有击中主体部位
	//FString HitBodyPartLogStr;

	if (DamageTypeWithReaction->DamageType == ENeonDamageType::PointDamage)
	{// 只需要计算一个骨骼部位的伤害
		const FVector& HitDirection = (DamageContext.DamageHitResult.TraceEnd - DamageContext.DamageHitResult.TraceStart).GetSafeNormal();
		const FName& ImpactBoneName = DamageContext.DamageHitResult.BoneName;

		OutRepDamageInfo.SetHitLocation(DamageContext.DamageHitResult.Location);
		OutRepDamageInfo.SetImpactNormal(DamageContext.DamageHitResult.ImpactNormal);
		OutRepDamageInfo.SetDamageOrigin(DamageContext.DamageHitResult.TraceStart);
		OutRepDamageInfo.SetHitSocketName(DamageContext.DamageHitResult.BoneName);

		DamageResult = BodyPartDamageImpl(RemainingHP, DamageTypeWithReaction, DamageContext, ImpactBoneName, HitDirection, DamageMultiplier, OutRepDamageInfo);
		OutBodypartDamageResults.Add(DamageResult);
		MatchSocketNum = 1;
		//HitBodyPartLogStr.Append(ImpactBoneName.ToString());
	}
	else if (DamageTypeWithReaction->DamageType == ENeonDamageType::RadialDamage)
	{// 需要计算多个部位的伤害

		//OutRepDamageInfo.SetDamageOrigin(DamageContext.DamageHitResult.TraceStart);
		OutRepDamageInfo.SetDamageOrigin(DamageContext.DamageCauserExtendInfo.CauserOrigin);

		TArray<int32> CacheCombinationBodyPartIndexs; // 缓存已经处理过的组合部位，这样避免组合部位中的每一个骨骼都被重复处理
		TArray<FBodyPartDistanceInfo> BodyPartDistanceInfos; // 获取满足条件的非主体骨骼部位
		TArray<FBodyPartDistanceInfo> MainBodyPartDistanceInfos; // 获取满足条件的主体骨骼部位

		for (int Index = 0; Index < BodyPartRuntimeInfos.Num(); ++Index)
		{
			const FBodyPartRuntimeInfo& BodyPartRuntimeInfo = BodyPartRuntimeInfos[Index];
			if (BodyPartRuntimeInfo.ArmorLevel > CommonDamageInfo.AttackLevel)
			{// 等级不足以穿甲
				continue;
			}
			if (!IsPartInDamageType(BodyPartRuntimeInfo, DamageTypeWithReaction))
			{// 不在范围伤害支持的部位类型中
				continue;
			}
			//if (DamagedPartInRadialDamageCount >= HitReactionData->GlobalDefaultInfo.MaxDamagedPartsInRadialDamage)
			//{// 限制最多造成多少个骨骼部位造成伤害
			//	continue;
			//}
			FBodyPartDistanceInfo BodyPartDistanceInfo;
			if (!IsPartInDamageDis(BodyPartRuntimeInfo, DamageCauserExtendInfo.CauserOrigin, DamageCauserExtendInfo.DamageRadius, BodyPartDistanceInfo))
			{
				continue;
			}
#if HIT_WITH_NEW_PLAN == 0
			BodyPartDistanceInfo.OriginalIndex = Index;
#endif
			//const FName& SocketName = BodyPartRuntimeInfo.SocketName;
			//if (CacheBrokenBones.Contains(SocketName))
			//{// 此骨骼已经处于断肢隐藏状态，不用再次参与伤害计算
			//	continue;
			//}
			//const FVector& SocketPosition = RootMeshComponent->GetSocketLocation(SocketName);
			//float DistanceSqr = FVector::DistSquared(SocketPosition, DamageCauserExtendInfo.CauserOrigin);
			//if (DistanceSqr > DamageCauserExtendInfo.DamageRadius * DamageCauserExtendInfo.DamageRadius)
			//{// 部位不在范围内
			//	continue;
			//}
			//if (BodyPartRuntimeInfo.CombinationBodyPartIndex > 0 && CacheCombinationBodyPartIndexs.Contains(BodyPartRuntimeInfo.CombinationBodyPartIndex))
			//{// 组合部位只计算一次
			//	continue;
			//}
			//if (!IsBoneTraceable(DamageContext, BodyPartRuntimeInfo))
			//{// 部位被遮挡
			//	continue;
			//}
			bool TmpMainPart = false;
			if (const FBodyPartHitInfo* pBodyPartHitInfo = BodyPartRuntimeInfo.GetBodyPartHitInfo(HitReactionData))
			{
				TmpMainPart = pBodyPartHitInfo->bMainPart;
			}
			if (TmpMainPart)
			{
				MainBodyPartDistanceInfos.Add(BodyPartDistanceInfo);
				//FBodyPartDistanceInfo& MainBodyPartDistanceInfo = MainBodyPartDistanceInfos.AddDefaulted_GetRef();
				//MainBodyPartDistanceInfo.DistanceSqr = BodyPartDistanceInfo.DistanceSqr;
				//MainBodyPartDistanceInfo.OriginalIndex = Index;
			}
			else
			{
				BodyPartDistanceInfos.Add(BodyPartDistanceInfo);
				//FBodyPartDistanceInfo& BodyPartDistanceInfo = BodyPartDistanceInfos.AddDefaulted_GetRef();
				//BodyPartDistanceInfo.Distance = DistanceSqr;
				//BodyPartDistanceInfo.OriginalIndex = Index;
			}

			//if (BodyPartRuntimeInfo.CombinationBodyPartIndex > 0)
			//	CacheCombinationBodyPartIndexs.Add(BodyPartRuntimeInfo.CombinationBodyPartIndex);

			//++DamagedPartInRadialDamageCount;
		}
		// 对辅助数组进行排序
		BodyPartDistanceInfos.Sort([](const FBodyPartDistanceInfo& A, const FBodyPartDistanceInfo& B) {
			return A.DistanceSqr < B.DistanceSqr;
			});
		MatchSocketNum = BodyPartDistanceInfos.Num() + MainBodyPartDistanceInfos.Num();
		// 按策划最新需求，主体部位如果在范围内，必须先优先处理主体部位，且只处理1个
		for (const FBodyPartDistanceInfo& BodyPartDistanceInfo : MainBodyPartDistanceInfos)
		{// 处理主体部位
			if (BodyPartDistanceInfo.OriginalIndex < 0 || BodyPartDistanceInfo.OriginalIndex >= BodyPartRuntimeInfos.Num())
			{
				continue;
			}
			const FBodyPartRuntimeInfo& BodyPartRuntimeInfo = BodyPartRuntimeInfos[BodyPartDistanceInfo.OriginalIndex];
#if HIT_WITH_NEW_PLAN == 0
			if (BodyPartRuntimeInfo.CombinationBodyPartIndex > 0 && CacheCombinationBodyPartIndexs.Contains(BodyPartRuntimeInfo.CombinationBodyPartIndex))
			{// 组合部位只计算一次
				continue;
			}
#endif
			//const FName& SocketName = BodyPartRuntimeInfo.SocketName;
			const FName& SocketName = BodyPartDistanceInfo.SocketName;
			//const FVector& SocketPosition = RootMeshComponent->GetSocketLocation(SocketName);
			const FVector& SocketPosition = BodyPartDistanceInfo.SocketPosition;
			const FVector& HitDirection = (SocketPosition - DamageCauserExtendInfo.CauserOrigin).GetSafeNormal();
			FBodypartDamageResult TmpDamageResult = BodyPartDamageImpl(RemainingHP, DamageTypeWithReaction, DamageContext, SocketName, HitDirection, DamageMultiplier, OutRepDamageInfo);
			if ((DamageTypeWithReaction->DamageCalculationMethod == EDamageCalculationMethod::BodyPartBased) || (IsWeakPoint(SocketName) && TmpDamageResult.bWasFatal))
			{// 如果是范围伤害，但先按部位伤害计算，则累积各个部位的伤害值
				// 如果是弱点部位伤害，并且导致部位血量为0，则会导致本体直接死亡
				RemainingHP -= TmpDamageResult.MainBodyDamage;
				DamageResult.MainBodyDamage += TmpDamageResult.MainBodyDamage;
				DamageResult.bWasFatal |= TmpDamageResult.bWasFatal;

				if (!TmpDamageResult.bDamageBlocked)
				{// 只要有一个部位能穿透，则说明没法完全Block
					DamageResult.bDamageBlocked = false;
				}
			}
			else
			{// 伤害不会作用回本体，RemainingHP保持不变

			}
#if HIT_WITH_NEW_PLAN == 0
			if (BodyPartRuntimeInfo.CombinationBodyPartIndex > 0)
				CacheCombinationBodyPartIndexs.Add(BodyPartRuntimeInfo.CombinationBodyPartIndex);
#endif
			++DamagedPartInRadialDamageCount;
			IsHitMainBodyPart = true;
			//HitBodyPartLogStr.Append(FString::Printf(TEXT("BodyPartName: %s, SocketName: %s "), *BodyPartRuntimeInfo.BodyPartName.ToString(), *SocketName.ToString()));
			//HitBodyPartLogStr.Append(" ");
			break;
		}

		for (const FBodyPartDistanceInfo& BodyPartDistanceInfo : BodyPartDistanceInfos)
		{// 处理非主体部位、之所以把类似的代码写两遍，是因为后续这块大概率还会不断修改
			if (BodyPartDistanceInfo.OriginalIndex < 0 || BodyPartDistanceInfo.OriginalIndex >= BodyPartRuntimeInfos.Num())
			{
				continue;
			}
			const FBodyPartRuntimeInfo& BodyPartRuntimeInfo = BodyPartRuntimeInfos[BodyPartDistanceInfo.OriginalIndex];
#if HIT_WITH_NEW_PLAN == 0
			if (BodyPartRuntimeInfo.CombinationBodyPartIndex > 0 && CacheCombinationBodyPartIndexs.Contains(BodyPartRuntimeInfo.CombinationBodyPartIndex))
			{// 组合部位只计算一次
				continue;
			}
#endif
			if (DamagedPartInRadialDamageCount >= HitReactionData->GlobalDefaultInfo.MaxDamagedPartsInRadialDamage)
			{// 限制最多造成多少个部位造成伤害
				break;
			}

			//const FName& SocketName = BodyPartRuntimeInfo.SocketName;
			const FName& SocketName = BodyPartDistanceInfo.SocketName;
			//const FVector& SocketPosition = RootMeshComponent->GetSocketLocation(SocketName);
			const FVector& SocketPosition = BodyPartDistanceInfo.SocketPosition;
			const FVector& HitDirection = (SocketPosition - DamageCauserExtendInfo.CauserOrigin).GetSafeNormal();
			FBodypartDamageResult TmpDamageResult = BodyPartDamageImpl(RemainingHP, DamageTypeWithReaction, DamageContext, SocketName, HitDirection, DamageMultiplier, OutRepDamageInfo);
			OutBodypartDamageResults.Add(TmpDamageResult);
			if ((DamageTypeWithReaction->DamageCalculationMethod == EDamageCalculationMethod::BodyPartBased) || (IsWeakPoint(SocketName) && TmpDamageResult.bWasFatal))
			{// 如果是范围伤害，但先按部位伤害计算，则累积各个部位的伤害值
				// 如果是弱点部位伤害，并且导致部位血量为0，则会导致本体直接死亡
				RemainingHP -= TmpDamageResult.MainBodyDamage;
				DamageResult.MainBodyDamage += TmpDamageResult.MainBodyDamage;
				DamageResult.bWasFatal |= TmpDamageResult.bWasFatal;

				if (!TmpDamageResult.bDamageBlocked)
				{// 只要有一个部位能穿透，则说明没法完全Block
					DamageResult.bDamageBlocked = false;
				}
			}
			else
			{// 伤害不会作用回本体，RemainingHP保持不变

			}
#if HIT_WITH_NEW_PLAN == 0
			if (BodyPartRuntimeInfo.CombinationBodyPartIndex > 0)
				CacheCombinationBodyPartIndexs.Add(BodyPartRuntimeInfo.CombinationBodyPartIndex);
#endif
			++DamagedPartInRadialDamageCount;
			//HitBodyPartLogStr.Append(FString::Printf(TEXT("BodyPartName: %s, SocketName: %s "), *BodyPartRuntimeInfo.BodyPartName.ToString(), *SocketName.ToString()));
			//HitBodyPartLogStr.Append(" ");
		}
	}

	NEON_UE_LOG(NeonCharacterOwner, LogNeonDamage, Log, TEXT("[Damage-Bodypart-Sum] %s MainRemainingHP:%.2f MatchSocketNum:%d"), *CharacterOwnerName, RemainingHP, MatchSocketNum);

	return DamageResult;
}

FBodypartDamageResult UHitReactionComponent::BodyPartDamageImpl(float RemainingHP, const FDamageTypeWithReaction* DamageTypeWithReaction, const FNeonDamageContext& DamageContext, const FName& SocketName, const FVector& HitDirection, float DamageMultiplier, FRepDamageInfo& OutRepDamageInfo)
{
	FBodypartDamageResult DamageResult;
	const FDamageCauserExtendInfo& DamageCauserExtendInfo = DamageContext.DamageCauserExtendInfo;
	const FNeonCommonDamageConfig& CommonDamageInfo = DamageContext.CommonDamageInfo;
	FString TmpTriggerHitLevelWhenDismembered;
	bool WeaponBlock = false;

	if (DamageTypeWithReaction == nullptr || NeonCharacterOwner == nullptr || HitReactionData == nullptr)
	{
		NEON_UE_LOG(NeonCharacterOwner, LogNeonDamage, Log, TEXT("[DamageCalculation] BodyPartDamageImp2 Error! DamageTypeWithReaction or NeonCharacterOwner or HitReactionData is null"));
		return DamageResult;
	}

	float ExplosionDamageFactor = 1.0f; // 爆炸物伤害因子
	DamageResult.SocketName = SocketName;
	
	float BodyPartHealthBefore = 0.0f;
	int32* pIndex = CacheSocketNameIndexs.Find(SocketName);
	if (pIndex != nullptr && BodyPartRuntimeInfos.Num() > *pIndex)
	{// 能找到对应骨骼数据
		FBodyPartRuntimeInfo& BodyPartRuntimeInfo = BodyPartRuntimeInfos[*pIndex];
		DamageResult.BodypartName = BodyPartRuntimeInfo.BodyPartName.ToString();
		if (CommonDamageInfo.AttackLevel >= BodyPartRuntimeInfo.ArmorLevel)
		{// 武器等级>=部位等级，部位血量和总体血量都会被影响
			if (const FBodyPartHitInfo* pBodyPartHitInfo = BodyPartRuntimeInfo.GetBodyPartHitInfo(HitReactionData))
			{
				DamageResult.IsMainPart = pBodyPartHitInfo->bMainPart;
				DamageResult.IsWeakPart = pBodyPartHitInfo->bWeakPoint;

				if (CommonDamageInfo.DamageCauserType == ENeonDamageCauserType::Grenade)
				{
					ExplosionDamageFactor = 1.f - BodyPartRuntimeInfo.GetExplosionResistanceFactor(HitReactionData);
				}
				OutRepDamageInfo.SetBoneIndex(ENeonDamageBoneType::HitBone, *pIndex);

				float CumulativeDamageFactor = DamageMultiplier * ExplosionDamageFactor;
				DamageResult.BodypartDamage = FMath::RoundToFloat(DamageContext.Damage * CumulativeDamageFactor * BodyPartRuntimeInfo.GetPartDamageMultip(HitReactionData)); //计算部位伤害

				// 新的伤害计算模式：如果没有主体部位，则每个部位的伤害会传导给总的血量值；如果有主体部位，则只有击中主体部位，才会影响总的血量值
				if (!bHasMainMarkedRegion || (bHasMainMarkedRegion && pBodyPartHitInfo->bMainPart))
				{
					DamageResult.MainBodyDamage = FMath::RoundToFloat(DamageContext.Damage * CumulativeDamageFactor * BodyPartRuntimeInfo.GetMainDamageMultip(HitReactionData)); //计算主体伤害
				}
				//if (RoleType != ERoleType::Monster || CommonDamageInfo.AttackLevel > BodyPartRuntimeInfo.ArmorLevel || BodyPartRuntimeInfo.CurrentHealth <= 0.f)
				//{// 攻击等级>护甲等级 的情况下，对本体造成伤害; 如果攻击等级==护甲等级，伤害溢出，对本体直接造成伤害。
				//	DamageResult.MainBodyDamage = DamageResult.BodypartDamage;
				//}

				// 部位伤害
				BodyPartHealthBefore = BodyPartRuntimeInfo.CurrentHealth;
				BodyPartRuntimeInfo.CurrentHealth -= DamageResult.BodypartDamage;
				if (BodyPartRuntimeInfo.CurrentHealth < 0.f)
					BodyPartRuntimeInfo.CurrentHealth = 0.f;
				DamageResult.BodyPartRemainHealth = BodyPartRuntimeInfo.CurrentHealth;
				if(DamageResult.BodypartDamage > BodyPartHealthBefore)
					DamageResult.BodypartDamage = BodyPartHealthBefore; // 实际最多只能对部位造成部位血量的伤害
				
				if (BodyPartHealthBefore != BodyPartRuntimeInfo.CurrentHealth)
				{// 抛出某个部位血量发生变化事件
					OnBodyPartHealthChanged.Broadcast(BodyPartRuntimeInfo.BodyPartName, BodyPartHealthBefore, BodyPartRuntimeInfo.CurrentHealth);
					BodyPartRuntimeInfo.HasNewNetData = true;
				}
				
				// 判断破甲
				if (DamageTypeWithReaction->bEnableBodypartDestroyed && pBodyPartHitInfo->bCanBeDestroyed && !BodyPartRuntimeInfo.IsDestoried)
				{
					bool bIsArmorBreak = false;
					if (pBodyPartHitInfo->ArmorHealth >0.f)
					{
						float ArmorBreakThreshold = BodyPartRuntimeInfo.MaxHealth - pBodyPartHitInfo->ArmorHealth;
						bIsArmorBreak = BodyPartRuntimeInfo.CurrentHealth <= ArmorBreakThreshold;
					}
					else
					{
						bIsArmorBreak = BodyPartRuntimeInfo.CurrentHealth <= 0.f;
					}
					if (bIsArmorBreak)
					{
						//触发破甲
						OutRepDamageInfo.SetBoneIndex(ENeonDamageBoneType::DestoriedBone, *pIndex);
						if (pBodyPartHitInfo->DestoriedPartInfo.DestroyedEventTag.IsValid())
						{
							CacheDestoriedBodyPartEveryDamage.FindOrAdd(BodyPartRuntimeInfo.BodyPartName) = pBodyPartHitInfo->DestoriedPartInfo.DestroyedEventTag;
						}
						OnPartDestroyStateChangeDelegate.Broadcast(BodyPartRuntimeInfo.BodyPartName, false);
						BodyPartRuntimeInfo.IsDestoried = true;
						BodyPartRuntimeInfo.HasNewNetData = true;

						// 立即应用破甲材质替换（服务器端/单机模式）
						//UNeonHitCommon::ApplyMaterialMaskIDChange(pBodyPartHitInfo->DestoriedPartInfo.MaterialMaskConfigInfos, MaterialMaskMap, BodyPartRuntimeInfo.IsDestoried);
					}
				}
				
				//判断断肢
				if (DamageTypeWithReaction->bEnableBodypartDismembered && pBodyPartHitInfo->bCanBeDismembered && !BodyPartRuntimeInfo.IsDismembered
					&&HitReactionData->DismemberPartClass != nullptr && pBodyPartHitInfo->DismemberPartInfo.DismemberPartMesh != nullptr)
				{
					bool bIsDismembered = false; 
					if (pBodyPartHitInfo->DismemberHealthThreshold > 0.f)
					{
						bIsDismembered = BodyPartRuntimeInfo.CurrentHealth <= pBodyPartHitInfo->DismemberHealthThreshold;
					}
					else
					{
						bIsDismembered = BodyPartRuntimeInfo.CurrentHealth <= 0.f;
					}
					if (bIsDismembered)
					{
						OutRepDamageInfo.SetBoneIndex(ENeonDamageBoneType::DismemberedBone, *pIndex);
						if (!pBodyPartHitInfo->DismemberPartInfo.TriggerHitLevelWhenDismembered.IsEmpty() && RemainingHP > 0.f)
						{
							TmpTriggerHitLevelWhenDismembered = pBodyPartHitInfo->DismemberPartInfo.TriggerHitLevelWhenDismembered;
						}
						if (pBodyPartHitInfo->DismemberPartInfo.DismemberedEventTag.IsValid())
						{
							CacheDismemberBonesEveryDamage.FindOrAdd(SocketName) = pBodyPartHitInfo->DismemberPartInfo.DismemberedEventTag;
						}
						BodyPartRuntimeInfo.IsDismembered = true;                                                                                                                                                                                                          
						BodyPartRuntimeInfo.HasNewNetData = true; 
					}
				}
				
				// 弱点判断
				if (pBodyPartHitInfo && BodyPartRuntimeInfo.CurrentHealth <= 0.0f)
				{
					if (BodyPartHealthBefore > 0)
					{// 抛出某个部位血量已经消耗完的事件
						OnBodyPartHealthDepleted.Broadcast(BodyPartRuntimeInfo.BodyPartName);
					}

					if (!DamageResult.bWasFatal && pBodyPartHitInfo->bWeakPoint)
					{// 打中弱点部位
						DamageResult.MainBodyDamage = FMath::Max(RemainingHP, DamageResult.MainBodyDamage);
					}
				}
			}
		}
		else
		{// 武器等级 < 部位等级，无影响
			WeaponBlock = true;
			DamageResult.bDamageBlocked = true;
			if (const FBodyPartHitInfo* pBodyPartHitInfo = BodyPartRuntimeInfo.GetBodyPartHitInfo(HitReactionData))
			{
				DamageResult.IsMainPart = pBodyPartHitInfo->bMainPart;
				DamageResult.IsWeakPart = pBodyPartHitInfo->bWeakPoint;
			}
		}
	}
	else
	{// 未找到骨骼数据，按默认护甲等级计算总体伤害
		const FBodyPartGlobalDefaultInfo& GlobalDefaultInfo = HitReactionData->GlobalDefaultInfo;
		if (CommonDamageInfo.AttackLevel >= GlobalDefaultInfo.DefaultArmorLevel)
		{
			ExplosionDamageFactor = CommonDamageInfo.DamageCauserType == ENeonDamageCauserType::Grenade ?
				1.f - HitReactionData->GlobalDefaultInfo.DefaultExplosionResistanceFactor : 1.0f;
			float CumulativeDamageFactor = DamageMultiplier * ExplosionDamageFactor;
			DamageResult.MainBodyDamage = FMath::RoundToFloat(DamageContext.Damage * CumulativeDamageFactor * HitReactionData->GlobalDefaultInfo.DefaultMainDamageMultip);
		}
		else
		{// 攻击等级小于护甲等级，没法造成任何影响
			DamageResult.bDamageBlocked = true;
		}
	}

	if (DamageResult.MainBodyDamage >= RemainingHP)
	{
		DamageResult.MainBodyDamage = RemainingHP;
		if (RemainingHP > 0.f)
		{
			DamageResult.bWasFatal = true;
		}
	}

	if (RemainingHP > 0 && !WeaponBlock && !DamageResult.bWasFatal && HitReactionData->bEnableHitFeedback && DamageTypeWithReaction->bEnableHitAnimReaction)
	{// 未死亡才考虑受击动画反馈
		// 受击动画反馈处理
		bool HasHitAnim = false;
		if (!TmpTriggerHitLevelWhenDismembered.IsEmpty() && (DamageTypeWithReaction->EnableHitAnimReactionLevels.Num() == 0 ||
			DamageTypeWithReaction->EnableHitAnimReactionLevels.Contains(TmpTriggerHitLevelWhenDismembered)))
		{// 处理断肢反馈动画
			HasHitAnim = TriggerHitAnimEvent(GetWorld()->GetTimeSeconds(), TmpTriggerHitLevelWhenDismembered, SocketName, HitDirection, false);
		}
		else
		{// 处理正常受击反馈动画
			HasHitAnim = CalculateHitAnimEvent(DamageTypeWithReaction, CommonDamageInfo.HitVal * HitReactionData->GlobalDefaultInfo.DefaultHitMultiplier, SocketName, HitDirection);
		}
		if (HasHitAnim)
		{
			//OutRepDamageInfo.MakeHitAnimPack(CurrentHitAnimRecord.RandomHitAnimIndex, CurrentHitAnimRecord.HitAnimDirection, CurrentHitAnimRecord.ReactionAnimBoneIndex, CurrentHitAnimRecord.HitFeedbackIndex);
			OutRepDamageInfo.SetHitAnimPack(CurrentHitAnimRecord.CurrentHitAnimPack);

			if (CurrentHitAnimRecord.CHTSelectedMontage != nullptr)
			{
				// Sync CHT result index (learned from VMM_Locomotion)
				OutRepDamageInfo.SetCHTData(
					HitReactionData,
					CurrentHitAnimRecord.CHTResultIndex,  // CHT result index
					CurrentHitAnimRecord.HitAnimPlaybackInfo.PlayRate,
					CurrentHitAnimRecord.HitAnimPlaybackInfo.IsServerInclude);
			}
		}
	}
	
	NEON_UE_LOG(this, LogNeonDamage, Log, TEXT("[Damage-Bodypart] %s %s, BodyPartExplosionDamageFactor:%.2f"), *CharacterOwnerName, *DamageResult.ToString(), ExplosionDamageFactor);

	return DamageResult;
}

FNeonDamageResult UHitReactionComponent::OverallDamageImpl(float RemainingHP, const FDamageTypeWithReaction* DamageTypeWithReaction, const FNeonDamageContext& DamageContext, float DamageMultiplier, FRepDamageInfo& OutRepDamageInfo)
{
	FNeonDamageResult DamageResult;
	if (DamageTypeWithReaction == nullptr || NeonCharacterOwner == nullptr || HitReactionData == nullptr)
	{
		NEON_UE_LOG(NeonCharacterOwner, LogNeonDamage, Log, TEXT("[Damage-Overall] OverallDamageImpl Error! DamageTypeWithReaction or NeonCharacterOwner or HitReactionData is null"));
		return DamageResult;
	}

	const FDamageCauserExtendInfo& DamageCauserExtendInfo = DamageContext.DamageCauserExtendInfo;
	const FNeonCommonDamageConfig& CommonDamageInfo = DamageContext.CommonDamageInfo;
	OutRepDamageInfo.SetDamageType(DamageTypeWithReaction->DamageType);
	OutRepDamageInfo.SetHitImpulse(CommonDamageInfo.AttackImpulse);

	const FVector& HitDirection = (DamageContext.DamageHitResult.TraceEnd - DamageContext.DamageHitResult.TraceStart).GetSafeNormal();
	const FName& ImpactBoneName = DamageContext.DamageHitResult.BoneName;

	OutRepDamageInfo.SetHitLocation(DamageContext.DamageHitResult.Location);
	OutRepDamageInfo.SetImpactNormal(DamageContext.DamageHitResult.ImpactNormal);

	if (DamageTypeWithReaction->DamageType == ENeonDamageType::PointDamage)
	{// 只需要计算一个骨骼部位的伤害
		OutRepDamageInfo.SetDamageOrigin(DamageContext.DamageHitResult.TraceStart);
	}
	else if (DamageTypeWithReaction->DamageType == ENeonDamageType::RadialDamage)
	{// 需要计算多个部位的伤害
		OutRepDamageInfo.SetDamageOrigin(DamageCauserExtendInfo.CauserOrigin);
	}

	float ExplosionDamageFactor = 1.0f;
	const FBodyPartGlobalDefaultInfo& GlobalDefaultInfo = HitReactionData->GlobalDefaultInfo;
	if (CommonDamageInfo.AttackLevel >= GlobalDefaultInfo.DefaultArmorLevel)
	{
		if (CommonDamageInfo.DamageCauserType == ENeonDamageCauserType::Grenade)
		{
			ExplosionDamageFactor = 1.f - HitReactionData->GlobalDefaultInfo.DefaultExplosionResistanceFactor;
		}
		float CumulativeDamageFactor = DamageMultiplier * ExplosionDamageFactor;
		DamageResult.ActualDamage = FMath::RoundToFloat(DamageContext.Damage * CumulativeDamageFactor * HitReactionData->GlobalDefaultInfo.DefaultMainDamageMultip);
	}
	else
	{// 小于默认护甲等级
		DamageResult.bDamageBlocked = true;
	}

	if (DamageResult.ActualDamage >= RemainingHP)
	{
		if (RemainingHP > 0.f)
		{
			DamageResult.bWasFatal = true;
		}
		DamageResult.ActualDamage = RemainingHP;
	}

	if (RemainingHP > 0.f && !DamageResult.bDamageBlocked && !DamageResult.bWasFatal && HitReactionData->bEnableHitFeedback && DamageTypeWithReaction->bEnableHitAnimReaction)
	{
		bool HasHitAnim = CalculateHitAnimEvent(DamageTypeWithReaction, CommonDamageInfo.HitVal * HitReactionData->GlobalDefaultInfo.DefaultHitMultiplier, ImpactBoneName, HitDirection);
		if (HasHitAnim)
		{
			//OutRepDamageInfo.MakeHitAnimPack(CurrentHitAnimRecord.RandomHitAnimIndex, CurrentHitAnimRecord.HitAnimDirection, CurrentHitAnimRecord.ReactionAnimBoneIndex, CurrentHitAnimRecord.HitFeedbackIndex);
			OutRepDamageInfo.SetHitAnimPack(CurrentHitAnimRecord.CurrentHitAnimPack);

			if (CurrentHitAnimRecord.CHTSelectedMontage != nullptr)
			{
				// Sync CHT result index (learned from VMM_Locomotion)
				OutRepDamageInfo.SetCHTData(
					HitReactionData,
					CurrentHitAnimRecord.CHTResultIndex,  // CHT result index
					CurrentHitAnimRecord.HitAnimPlaybackInfo.PlayRate,
					CurrentHitAnimRecord.HitAnimPlaybackInfo.IsServerInclude);
			}

		}
	}
	NEON_UE_LOG(NeonCharacterOwner, LogNeonDamage, Log, TEXT("[Damage-Overall] %s RemainingHP:%.2f DamageResult:%s ExplosionDamageFactor:%.2f"),
		*CharacterOwnerName, RemainingHP, *DamageResult.ToString(), ExplosionDamageFactor);
	return DamageResult;
}

FNeonDamageResult UHitReactionComponent::OverallDamageWithoutReactionData(float RemainingHP, const FDamageTypeWithReaction* DamageTypeWithReaction, const FNeonDamageContext& DamageContext, float DamageMultiplier, FRepDamageInfo& OutRepDamageInfo)
{
	FNeonDamageResult DamageResult;

	const FDamageCauserExtendInfo& DamageCauserExtendInfo = DamageContext.DamageCauserExtendInfo;
	const FNeonCommonDamageConfig& CommonDamageInfo = DamageContext.CommonDamageInfo;
	OutRepDamageInfo.SetDamageType(DamageTypeWithReaction->DamageType);
	OutRepDamageInfo.SetHitImpulse(CommonDamageInfo.AttackImpulse);

	const FVector& HitDirection = (DamageContext.DamageHitResult.TraceEnd - DamageContext.DamageHitResult.TraceStart).GetSafeNormal();
	const FName& ImpactBoneName = DamageContext.DamageHitResult.BoneName;

	OutRepDamageInfo.SetHitLocation(DamageContext.DamageHitResult.Location);
	OutRepDamageInfo.SetImpactNormal(DamageContext.DamageHitResult.ImpactNormal);

	if (DamageTypeWithReaction->DamageType == ENeonDamageType::PointDamage)
	{// 只需要计算一个骨骼部位的伤害
		OutRepDamageInfo.SetDamageOrigin(DamageContext.DamageHitResult.TraceStart);
	}
	else if (DamageTypeWithReaction->DamageType == ENeonDamageType::RadialDamage)
	{// 需要计算多个部位的伤害
		OutRepDamageInfo.SetDamageOrigin(DamageCauserExtendInfo.CauserOrigin);
	}

	DamageResult.ActualDamage = FMath::RoundToFloat(DamageContext.Damage * DamageMultiplier);
	if (DamageResult.ActualDamage >= RemainingHP)
	{
		DamageResult.ActualDamage = RemainingHP;
		if (RemainingHP > 0.f)
		{
			DamageResult.bWasFatal = true;
		}
	}
	NEON_UE_LOG(GetOwner(), LogNeonHitReaction, Log, TEXT("[Damage-NoReactionData] %s RemainingHP:%.2f DamageResult:%s"), *CharacterOwnerName, RemainingHP, *DamageResult.ToString());
	return DamageResult;
}

void UHitReactionComponent::MulticastDamageEvent_Implementation(FRepDamageInfo RepDamageInfo)
{
	if (NeonCharacterOwner == nullptr)
		NeonCharacterOwner = Cast<ANeonCharacterBase>(GetOwner());
	if (NeonCharacterOwner == nullptr)
	{
		NEON_UE_LOG(GetOwner(), LogNeonHitReaction, Error, TEXT("[DamageReaction] MulticastDamageEvent_Implementation Error! NeonCharacterOwner is null"));
		return;
	}

	if (!IsInitialized)
	{
		NEON_UE_LOG(GetOwner(), LogNeonHitReaction, Error, TEXT("[DamageReaction] %s MulticastDamageEvent_Implementation Error! IsInitialized is false, Role: %d"), *CharacterOwnerName, GetOwnerRole());
		return;
	}

	// CHT client reconstruction (Use index to get result directly)
	if (RepDamageInfo.IsCHTMode() && GetOwnerRole() != ROLE_Authority)
	{
		UHitReactionDataAsset* HitReactionDataRef = RepDamageInfo.GetHitReactionDataRef();
		if (HitReactionDataRef && HitReactionDataRef->HitAnimationChooser)
		{
			// Get CHT result index from replicated data
			int32 ResultIndex = RepDamageInfo.GetCHTResultIndex();
			
			// Get result directly from CHT using index (no need to re-evaluate)
			FHitAnimPlaybackParams PlaybackParams;
			UAnimMontage* RebuiltMontage = UNeonHitCommon::GetHitAnimByIndex(
				HitReactionDataRef->HitAnimationChooser,
				ResultIndex,
				PlaybackParams);
			
			if (RebuiltMontage)
			{
				// Set rebuilt montage to RepDamageInfo for playback
				RepDamageInfo.SetCHTMontageForClient(RebuiltMontage);
				
				NEON_UE_LOG(NeonCharacterOwner, LogNeonHitReaction, Verbose, TEXT("[DamageReaction-CHT] %s Reconstructed montage using index %d: %s"),
					*CharacterOwnerName, ResultIndex, *RebuiltMontage->GetName());
			}
			else
			{
				NEON_UE_LOG(NeonCharacterOwner, LogNeonHitReaction, Warning, TEXT("[DamageReaction-CHT] %s Failed to get montage at index %d"),
					*CharacterOwnerName, ResultIndex);
			}
		}
		else if (RepDamageInfo.IsCHTMode())
		{
			// HitReactionDataRef is null or no Chooser configured
			NEON_UE_LOG(NeonCharacterOwner, LogNeonHitReaction, Warning, TEXT("[DamageReaction-CHT] %s Cannot reconstruct: HitReactionDataRef=%s, HasChooser=%d"),
				*CharacterOwnerName,
				HitReactionDataRef ? TEXT("Valid") : TEXT("Null"),
				(HitReactionDataRef && HitReactionDataRef->HitAnimationChooser) ? 1 : 0);
		}
	}

	// 广播全端事件
	OnDamageEventReceived.Broadcast(RepDamageInfo);
	float Health = NeonCharacterOwner->GetHealth();
	bool OwnerIsAlive = NeonCharacterOwner->IsAlive();
	NEON_UE_LOG(NeonCharacterOwner, LogNeonHitReaction, Log, TEXT("[DamageReaction-Net] %s(Loc:%s Rot:%s Role:%d) RepDamageInfo:%s, Health:%.2f, OwnerIsAlive:%d"),
		*CharacterOwnerName,
		*NeonCharacterOwner->GetActorLocation().ToString(), 
		*NeonCharacterOwner->GetActorRotation().ToString(), 
		GetOwnerRole(), 
		*RepDamageInfo.ToString(),
		Health, 
		OwnerIsAlive);

	if (!HitReactionData)
	{// 没有配置受击相关数据，无法进行后续相关表现
		NEON_UE_LOG(NeonCharacterOwner, LogNeonHitReaction, Error, TEXT("[DamageReaction] %s no HitReactionData"), *CharacterOwnerName);
		return;
	}

	if (HitReactionData->GlobalDefaultInfo.GameplayMessageTagForHit.IsValid())
	{ // 发送受击事件，服务器客户端均会执行
		FLyraVerbMessage Message;
		Message.Verb = HitReactionData->GlobalDefaultInfo.GameplayMessageTagForHit;
		Message.Instigator = RepDamageInfo.GetDamageInstigator();
		Message.AvatarTarget = GetOwner();
		Message.Target = GetOwner();
		UGameplayMessageSubsystem& MessageSystem = UGameplayMessageSubsystem::Get(GetWorld());
		MessageSystem.BroadcastMessage(Message.Verb, Message);
	}

	ApplyCameraPostProcess(RepDamageInfo);

	if (ANeonAICharacter* AICharacter = Cast<ANeonAICharacter>(NeonCharacterOwner))
	{// 下面的受击相关反馈只对AI生效

		if (RepDamageInfo.IsBlockGeneralDeathAppearance())
		{
			//阻止通用死亡表现流程 (目前可能会被GA那边的特殊死亡表现接管)
			BlockDeathAppearance();
			return;
		}
		
		if (RepDamageInfo.IsTriggerSpecialDeathEffect())
		{// 是否触发特殊死亡，目前需求是直接播放一个大的破碎特效，并让本体消失，不再处理后续的相关逻辑(如断肢，部位破坏，受击特效等)
			ApplySpecialDeathEffect(RepDamageInfo.GetSpecialDeathEffectType());
			return;
		}

		if (HitReactionData->bEnableHitFeedback && OwnerIsAlive && !RepDamageInfo.IsAlreadyDead() && !RepDamageInfo.IsFatalDamage() && RepDamageInfo.IsHitAnimPackValid())
		{// 还活着才会执行受击动画反馈
			ApplyHitFeedback(RepDamageInfo);
		}

		TArray<int32> TmpHitBones = RepDamageInfo.GetBoneIndexes(ENeonDamageBoneType::HitBone); // 受击部位
		TArray<int32> TmpDismemberedBones = RepDamageInfo.GetBoneIndexes(ENeonDamageBoneType::DismemberedBone); // 断肢部位
		TArray<int32> TmpDestoriedBones = RepDamageInfo.GetBoneIndexes(ENeonDamageBoneType::DestoriedBone); // 破坏部位
		if (TmpDismemberedBones.Num() > 0)
		{// 处理断肢事件
			ApplyBodyPartDismembered(RepDamageInfo, TmpDismemberedBones);

			if (GetNetMode() == ENetMode::NM_Client && !RepDamageInfo.IsAlreadyDead() && !RepDamageInfo.IsFatalDamage())
			{
				FNeonDamageResult TmpDamageResult;
				HandleLimbDismembermentDamage(Health, TmpDamageResult);
			}
		}

		if (TmpDestoriedBones.Num() > 0)
		{// 处理部位破坏事件
			ApplyBodyPartDestoried(RepDamageInfo, TmpDestoriedBones);
		}

		if (RepDamageInfo.GetDamageType() == ENeonDamageType::PointDamage && TmpDismemberedBones.Num() == 0 && TmpDestoriedBones.Num() == 0 && TmpHitBones.Num() > 0)
		{// 触发普通受击特效
			ApplyBodyPartNormallyHit(RepDamageInfo, TmpHitBones);
		}
		else if (RepDamageInfo.GetDamageType() == ENeonDamageType::RadialDamage)
		{// 新增，范围伤害有一套自定义贴花规则
			ApplyBodyPartNormallyHit(RepDamageInfo, TmpHitBones);
		}

		// 触发GC效果
		//ApplyExtraGameplayCues(RepDamageInfo);
		if (!RepDamageInfo.IsAlreadyDead() && RepDamageInfo.IsFatalDamage() && !ApplyDeathExecuted)
		{// 当前这一击直接触发死亡
			FVector HitDirection = FVector::ZeroVector;
			FName HitBoneName = NAME_None;
			if (RepDamageInfo.GetDamageType() == ENeonDamageType::PointDamage)
			{
				HitDirection = RepDamageInfo.GetHitLocation() - RepDamageInfo.GetDamageOrigin();
#if HIT_WITH_NEW_PLAN == 0
				TArray<int32> TmpHitBones = RepDamageInfo.GetBoneIndexes(ENeonDamageBoneType::HitBone);
				if (TmpHitBones.Num() > 0 && BodyPartRuntimeInfos.Num() > TmpHitBones[0])
				{

					HitBoneName = BodyPartRuntimeInfos[TmpHitBones[0]].SocketName;
				}
#else
				HitBoneName = RepDamageInfo.GetHitSocketName();
#endif
			}
			else if (RepDamageInfo.GetDamageType() == ENeonDamageType::RadialDamage)
			{
				HitDirection = NeonCharacterOwner->GetActorLocation() - RepDamageInfo.GetDamageOrigin();
			}

			ApplyDeathReaction(RepDamageInfo.GetDamageTypeTag(), RepDamageInfo.GetDamageInstigator(), HitDirection, RepDamageInfo.GetHitImpulse(), HitBoneName);
			//ApplyDeathProcess(RepDamageInfo);
		}

		if (RepDamageInfo.IsAlreadyDead() && !OwnerIsAlive && GetNetMode() != ENetMode::NM_DedicatedServer)
		{// 已经处于死亡状态，冲量表现
			// 如果物理响应已关闭，重新启用物理响应
			// 但如果溶解已完成，则不再恢复物理响应
			if (DeathRagdollRuntimeInfo && DeathRagdollRuntimeInfo->bPhysicsDisabled && !DeathRagdollRuntimeInfo->IsDissolveFinished())
			{
				DeathRagdollRuntimeInfo->EnableRagdollPhysics();
			}

			FName SocketName = NAME_None;
			if (RepDamageInfo.GetDamageType() == ENeonDamageType::PointDamage && TmpHitBones.Num() > 0)
			{
#if HIT_WITH_NEW_PLAN == 1
				SocketName = RepDamageInfo.GetHitSocketName();
#else
				SocketName = BodyPartRuntimeInfos[TmpHitBones[0]].SocketName;
#endif
			}
				
			FVector TmpHitLocation = RepDamageInfo.GetHitLocation();
			const FVector& TmpDamageOrigin = RepDamageInfo.GetDamageOrigin();
			FVector TmpImpactNormal = RepDamageInfo.GetImpactNormal();
			if (RepDamageInfo.GetDamageType() == ENeonDamageType::RadialDamage)
			{
				TmpHitLocation = RootMeshComponent->GetComponentLocation();
				TmpImpactNormal = FVector::ZeroVector;
			}

			if (UNeonHitCommon::IsDeathRagdollEnable() && DeathRagdollRuntimeInfo && DeathRagdollRuntimeInfo->DeathRagdollExecuted)
			{
				// 传递DeathRagdollInfo，其他信息在RepDamageInfo中可能不可用，传递nullptr
				UNeonHitCommon::ApplyDeathImpulse(GetWorld(), HitReactionData->MainBodyDeathHitResponse, RootMeshComponent, 
					RepDamageInfo.GetDamageType(), TmpHitLocation, TmpDamageOrigin, RepDamageInfo.GetHitImpulse(), 
					TmpImpactNormal, SocketName, &HitReactionData->DeathRagdollInfo, nullptr, nullptr, 0.0f);
			}
		}
	}
}

#pragma endregion

#pragma region Network

void UHitReactionComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	FDoRepLifetimeParams Params;
	Params.bIsPushBased = true;
	DOREPLIFETIME_WITH_PARAMS_FAST(UHitReactionComponent, ReplicatedDeadInfo, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(UHitReactionComponent, MainPartNetInfo, Params);

	DOREPLIFETIME_WITH_PARAMS_FAST(UHitReactionComponent, BodyPartNetInfoList, Params);
}

void UHitReactionComponent::PreReplicatedRemove(const TArrayView<int32> RemovedIndices, int32 FinalSize)
{// 除非销毁，一般不会执行到
	if (!IsInitialized)
	{// 同步比BeginPlay更早，这里强制初始化一下
		Initialize();
	}
}

void UHitReactionComponent::PostReplicatedAdd(const TArrayView<int32> AddedIndices, int32 FinalSize)
{
	if (!IsInitialized)
	{// 同步比BeginPlay更早，这里强制初始化一下
		Initialize();
	}
	for (int32 Index : AddedIndices)
	{// 发生数据变化的索引
		if (Index >= 0 && BodyPartNetInfoList.BodyPartNetInfos.Num() > Index && BodyPartRuntimeInfos.Num() > Index)
		{
			const FBodyPartNetInfoEntry& BodyPartNetInfoEntry = BodyPartNetInfoList.BodyPartNetInfos[Index];
			FBodyPartRuntimeInfo& BodyPartRuntimeInfo = BodyPartRuntimeInfos[Index];
			UpdateBodyPartRuntimeInfoFromNet(BodyPartNetInfoEntry, BodyPartRuntimeInfo);
		}
	}
}

void UHitReactionComponent::PostReplicatedChange(const TArrayView<int32> ChangedIndices, int32 FinalSize)
{
	if (!IsInitialized)
	{// 同步比BeginPlay更早，这里强制初始化一下
		Initialize();
	}
	for (int32 Index : ChangedIndices)
	{// 发生数据变化的索引
		if (Index >= 0 && BodyPartNetInfoList.BodyPartNetInfos.Num() > Index && BodyPartRuntimeInfos.Num() > Index)
		{
			const FBodyPartNetInfoEntry& BodyPartNetInfoEntry = BodyPartNetInfoList.BodyPartNetInfos[Index];
			FBodyPartRuntimeInfo& BodyPartRuntimeInfo = BodyPartRuntimeInfos[Index];
			UpdateBodyPartRuntimeInfoFromNet(BodyPartNetInfoEntry, BodyPartRuntimeInfo);
		}
	}
}

void UHitReactionComponent::UpdateBodyPartNetInfo(const FBodyPartRuntimeInfo& BodyPartRuntimeInfo, bool MarkDirty)
{
	if (GetNetMode() == NM_DedicatedServer || GetNetMode() == NM_ListenServer)
	{// 确保只在服务器端更新网络数据
		if (BodyPartNetInfoList.BodyPartNetInfos.Num() > BodyPartRuntimeInfo.BodyPartIndex)
		{
			FBodyPartNetInfoEntry& BodyPartNetInfoEntry = BodyPartNetInfoList.BodyPartNetInfos[BodyPartRuntimeInfo.BodyPartIndex];
			BodyPartNetInfoEntry.CurrentHealth = BodyPartRuntimeInfo.CurrentHealth;
			BodyPartNetInfoEntry.IsDestoried = BodyPartRuntimeInfo.IsDestoried;
			BodyPartNetInfoEntry.IsDismembered = BodyPartRuntimeInfo.IsDismembered;
			BodyPartNetInfoEntry.IsInExplosionDamageState = BodyPartRuntimeInfo.IsInExplosionDamageState;
			BodyPartNetInfoEntry.ArmorLevel = BodyPartRuntimeInfo.ArmorLevel;

			if (MarkDirty)
			{
				BodyPartNetInfoList.MarkItemDirty(BodyPartNetInfoEntry);
			}
		}
	}
}

void UHitReactionComponent::UpdateBodyPartRuntimeInfoFromNet(const FBodyPartNetInfoEntry& BodyPartNetInfoEntry, FBodyPartRuntimeInfo& BodyPartRuntimeInfo)
{
	if (BodyPartRuntimeInfo.CurrentHealth != BodyPartNetInfoEntry.CurrentHealth)
	{// 血量是否发生变化，触发部位血量变化回调事件
		OnBodyPartHealthChanged.Broadcast(BodyPartRuntimeInfo.BodyPartName, BodyPartRuntimeInfo.CurrentHealth, BodyPartNetInfoEntry.CurrentHealth);
		BodyPartRuntimeInfo.CurrentHealth = BodyPartNetInfoEntry.CurrentHealth;
	}
	if (BodyPartRuntimeInfo.ArmorLevel != BodyPartNetInfoEntry.ArmorLevel)
	{// 后续可以添加护甲等级变化事件
		BodyPartRuntimeInfo.ArmorLevel = BodyPartNetInfoEntry.ArmorLevel;
	}
	
	if(!IsValid(HitReactionData) || !IsValid(RootMeshComponent))
		return;

	if (BodyPartRuntimeInfo.IsInExplosionDamageState != BodyPartNetInfoEntry.IsInExplosionDamageState)
	{// RPC端没处理爆炸受击状态，这里单独处理一遍
		BodyPartRuntimeInfo.IsInExplosionDamageState = BodyPartNetInfoEntry.IsInExplosionDamageState;
		if (const FBodyPartHitInfo* BodyPartHitInfo = BodyPartRuntimeInfo.GetBodyPartHitInfo(HitReactionData))
		{
			UNeonHitCommon::ApplyMaterialMaskIDChange(BodyPartHitInfo->ExplosionHitFeedbacks, MaterialMaskMap, !BodyPartRuntimeInfo.IsInExplosionDamageState);
		}
	}

	if (BodyPartRuntimeInfo.IsDismembered != BodyPartNetInfoEntry.IsDismembered)
	{// RPC端没有处理断肢状态，这里单独处理一下，只管状态
		BodyPartRuntimeInfo.IsDismembered = BodyPartNetInfoEntry.IsDismembered;
		const FName& BoneName = BodyPartRuntimeInfo.GetActualDismemberBone(HitReactionData);
		if (BodyPartRuntimeInfo.IsDismembered)
		{// 这里先只考虑断肢逻辑
			RootMeshComponent->HideBoneByName(BoneName, EPhysBodyOp::PBO_Term);
			RootMeshComponent->BreakConstraint(FVector(0), FVector(0), BoneName);
			if (!CacheBrokenBones.Contains(BoneName))
				CacheBrokenBones.Add(BoneName);
			if (const FBodyPartHitInfo* BodyPartHitInfo = BodyPartRuntimeInfo.GetBodyPartHitInfo(HitReactionData))
			{
				UNeonHitCommon::ApplyMaterialMaskIDChange(BodyPartHitInfo->DismemberPartInfo.MaterialMaskConfigInfos, MaterialMaskMap, !BodyPartRuntimeInfo.IsDismembered);
			}
		}
		else
		{//todo 如果要恢复不能直接删除物理约束，得使用关闭碰撞的形式
// 			CacheBrokenBones.Remove(BoneName);
// 			if (const FBodyPartHitInfo* BodyPartHitInfo = BodyPartRuntimeInfo.GetBodyPartHitInfo(HitReactionData))
// 			{
// 				UNeonHitCommon::ApplyMaterialMaskIDChange(BodyPartHitInfo->DismemberPartInfo.MaterialMaskConfigInfos, MaterialMaskMap, BodyPartRuntimeInfo.IsDismembered);
// 			}
		}
	}

	if (BodyPartRuntimeInfo.IsDestoried != BodyPartNetInfoEntry.IsDestoried)
	{// RPC端没有处理部位破坏状态，这里单独处理一下，只管状态变化
		BodyPartRuntimeInfo.IsDestoried = BodyPartNetInfoEntry.IsDestoried;
		if(BodyPartRuntimeInfo.IsDestoried)
		{
			if (const FBodyPartHitInfo* pBodyPartHitInfo = BodyPartRuntimeInfo.GetBodyPartHitInfo(HitReactionData))
			{
				const FDestoriedPartInfo& DestoriedPartInfo = pBodyPartHitInfo->DestoriedPartInfo;
				if (pBodyPartHitInfo->bCanBeDestroyed && DestoriedPartInfo.bEnableDestructionEffects)
				{
					if(DestoriedPartInfo.bHideBoneWhenDestroyed)
					{// 破坏破坏时隐藏骨骼
						const TArray<FName>& HiddenBones = BodyPartRuntimeInfo.GetActuralHiddenBonesFromDestory(HitReactionData);
						for (const FName& HideBone : HiddenBones)
						{
							RootMeshComponent->HideBoneByName(HideBone, EPhysBodyOp::PBO_Term);
							RootMeshComponent->BreakConstraint(FVector(0), FVector(0), HideBone);

							if (!CacheBrokenBones.Contains(HideBone))
								CacheBrokenBones.Add(HideBone);
						}
					}
					else if (DestoriedPartInfo.bArmorBrokenWhenDestroyed)
					{// 破甲效果替换
						const FReplaceDestoriedBodyPartInfo& ReplaceBodyPartHitInfo = DestoriedPartInfo.ReplaceBodyPartHitInfo;
						const TArray<FName>& AssociatedSockets = BodyPartRuntimeInfo.GetAssociatedSocketNames(HitReactionData);

						if (ReplaceBodyPartHitInfo.ReplacePhysicalMaterial && RootMeshComponent->GetPhysicsAsset())
						{// 如果是组合部位，相关骨骼都需要更改物理材质
							for (const FName& TmpSocketName : AssociatedSockets)
							{
								// 获取物理形体
								FBodyInstance* BodyInst = RootMeshComponent->GetBodyInstance(TmpSocketName);
								if (BodyInst)
								{
									// 设置物理材质
									BodyInst->SetPhysMaterialOverride(ReplaceBodyPartHitInfo.ReplacePhysicalMaterial);
								}
							}
						}
					}		
				}
				UNeonHitCommon::ApplyMaterialMaskIDChange(DestoriedPartInfo.MaterialMaskConfigInfos, MaterialMaskMap, !BodyPartRuntimeInfo.IsDestoried);
			}
		}
		else
		{//todo，目前暂时没有部位破坏后的恢复逻辑，后续可以做；如果要恢复不能直接删除物理约束，得使用关闭碰撞的形式

		}
	}
}

void UHitReactionComponent::OnRep_MainPartNetInfo()
{
	if (!IsInitialized)
	{// 同步比BeginPlay更早，这里强制初始化一下
		Initialize();
	}
	if (MainPartNetInfo.IsTriggerSpecialDeath)
	{// todo，这里不用执行什么操作，后续有什么问题再看

	}
	else if(MainPartNetInfo.IsDead && !ApplyDeathExecuted)
	{
		float CurrentServerTime = 0.0f;
		if(UWorld* World = GetWorld())
		{
			if(AGameStateBase* GameState = World->GetGameState())
			{
				CurrentServerTime = GameState->GetServerWorldTimeSeconds();
			}
		}
		if (CurrentServerTime - MainPartNetInfo.FatalDamageServerTime > 1.0f)
		{// 回收池或者NetCull出来，处理怪物死亡
			// todo 这里最好直接跳转到最后一个动画姿态比较好，无需再进行物理模拟
			ApplyDeathReaction(MainPartNetInfo.FatalDamageTag, MainPartNetInfo.DamageInstigator, FVector::ZeroVector, 0.0f, FName("None"));
		}
		else
		{
			ApplyDeathReaction(MainPartNetInfo.FatalDamageTag, MainPartNetInfo.DamageInstigator, MainPartNetInfo.FatalDamageHitDirection, MainPartNetInfo.FatalDamageImpulse, MainPartNetInfo.FatalDamageHitBone);
		}
	}
}

#pragma endregion

#pragma region Runtime

void UHitReactionComponent::FillBodyPartType(const FBodyPartHitInfo& BodyPartHitInfo, FBodyPartRuntimeInfo& OutBodyPartRuntimeInfo)
{
	if (BodyPartHitInfo.bWeakPoint)
	{
		OutBodyPartRuntimeInfo.TotalBodyPartType |= 1 << static_cast<uint32>(ENeonBodyPartType::WeakPoint);
	}
// 	if (BodyPartHitInfo.bFatalPart)
// 	{
// 		OutBodyPartRuntimeInfo.TotalBodyPartType |= 1 << static_cast<uint32>(ENeonBodyPartType::FatalPoint);
// 	}
	if (BodyPartHitInfo.bCanBeDismembered)
	{
		OutBodyPartRuntimeInfo.TotalBodyPartType |= 1 << static_cast<uint32>(ENeonBodyPartType::Dismember);
	}
	if (BodyPartHitInfo.bCanBeDestroyed)
	{
		if (BodyPartHitInfo.DestoriedPartInfo.bHideBoneWhenDestroyed)
		{
			OutBodyPartRuntimeInfo.TotalBodyPartType |= 1 << static_cast<uint32>(ENeonBodyPartType::Destroy);
		}
		if (BodyPartHitInfo.DestoriedPartInfo.bArmorBrokenWhenDestroyed)
		{
			OutBodyPartRuntimeInfo.TotalBodyPartType |= 1 << static_cast<uint32>(ENeonBodyPartType::ArmorBroken);
		}
	}
	if (!BodyPartHitInfo.bWeakPoint/* && !BodyPartHitInfo.bFatalPart*/ && !BodyPartHitInfo.bCanBeDismembered && !BodyPartHitInfo.bCanBeDestroyed)
	{// 没有特殊效果，则只是一个普通骨骼
		OutBodyPartRuntimeInfo.TotalBodyPartType |= 1 << static_cast<uint32>(ENeonBodyPartType::Normal);
	}
}

void UHitReactionComponent::InitMaterialMaskMap()
{
	if (RootMeshComponent == nullptr || HitReactionData == nullptr)
		return;
	MaterialMaskMap.Reset();
	// 先搜集一下材质实例
	int32 MaterialCount = RootMeshComponent->GetNumMaterials();
	for (int32 MaterialIndex = 0; MaterialIndex < MaterialCount; MaterialIndex++)
	{
		UMaterialInterface* Material = RootMeshComponent->GetMaterial(MaterialIndex);
		if (!Material)
		{
			NEON_UE_LOG(GetOwner(), LogNeonHitReaction, Warning, TEXT("[DamageReaction] %s InitMaterialMaskMap Invalid Material at index %d"), *CharacterOwnerName, MaterialIndex);
			continue;
		}
		bool bCreateMID = false;
		UMaterialInstanceDynamic* MID = Cast<UMaterialInstanceDynamic>(Material);
		if (!MID)
		{
			// Create and set the dynamic material instance.
			MID = UMaterialInstanceDynamic::Create(Material, this);
			bCreateMID = true;
		}
		if (!MID)
		{
			NEON_UE_LOG(GetOwner(), LogNeonHitReaction, Warning, TEXT("[DamageReaction] %s InitMaterialMaskMap Failed to create Dynamic Material for index %d"), *CharacterOwnerName, MaterialIndex);
			continue;
		}
		// 检查动态材质实例是否有EnableExplosionWound参数
		bool bEnableExplosionWound = false;
		float MaterialParameterValue = 0.0f;
		if (MID->GetScalarParameterValue(HitReactionData->GlobalDefaultInfo.MaterialMaskParameterIdentification, MaterialParameterValue))
		{// 能获取到特殊的标志参数
			bEnableExplosionWound = true;
		}

		if (!bEnableExplosionWound)
		{
			// 如果EnableExplosionWound不为true，跳过处理这个材质
			continue;
		}
		if (bCreateMID)
		{
			RootMeshComponent->SetMaterial(MaterialIndex, MID);
		}
		MaterialMaskMap.Add(Material->GetName(), MID);
	}
}

bool UHitReactionComponent::InitRuntimeInfoData()
{
	if (HitReactionData)
	{
		const FBodyPartGlobalDefaultInfo& GlobalDefaultInfo = HitReactionData->GlobalDefaultInfo;
		const TArray<FCombinedBodyPartInfo>& CombinationParts = HitReactionData->CombinationBodyParts;
		float LevelModifierHealthMultiplier = GetLevelModifierHealthMultiplier();
		MaxBodyArmolLevel = 0;
		ENetMode CurrentNetMode = GetNetMode();
		if (IsFirstCreate)
		{// 如果配置改变，则会重新完全初始化
			bHasMainMarkedRegion = false;
			CacheSocketNameIndexs.Reset();
			if(BodyPartRuntimeInfos.Num() != 0)
				BodyPartRuntimeInfos.Reset();
			if(GetOwnerRole() == ENetRole::ROLE_Authority && BodyPartNetInfoList.BodyPartNetInfos.Num() != 0)
				BodyPartNetInfoList.BodyPartNetInfos.Reset();
			if(!MaterialMaskMap.IsEmpty())
				MaterialMaskMap.Reset();
		}

		for (int Index = 0; Index < CombinationParts.Num(); ++Index)
		{// 组合部位初始化，只需存放部位索引和血量
			const FBodyPartHitInfo& BodyPartHitInfo = CombinationParts[Index].HitInfo;
			if (IsFirstCreate)
			{//添加新的元素
				FBodyPartRuntimeInfo& BodyPartRuntimeInfo = BodyPartRuntimeInfos.AddDefaulted_GetRef();
				// 只存储必要的动态元素以及一些标记信息
				BodyPartRuntimeInfo.BodyPartName = CombinationParts[Index].CustomBodyPartName;
				BodyPartRuntimeInfo.BodyPartIndex = Index;
				BodyPartRuntimeInfo.CurrentHealth = FMath::RoundToFloat(CombinationParts[Index].HitInfo.MaxHealth* LevelModifierHealthMultiplier);
				BodyPartRuntimeInfo.MaxHealth = BodyPartRuntimeInfo.CurrentHealth;
				BodyPartRuntimeInfo.ArmorLevel = BodyPartHitInfo.ArmorLevel;
				BodyPartRuntimeInfo.IsDestoried = false;
				BodyPartRuntimeInfo.IsDismembered = false;
				BodyPartRuntimeInfo.IsInExplosionDamageState = false;
				BodyPartRuntimeInfo.HasNewNetData = false;

				FillBodyPartType(BodyPartHitInfo, BodyPartRuntimeInfo);

				if (!bHasMainMarkedRegion && BodyPartHitInfo.bMainPart)
				{// 遍历查看是否有部位被标记为主体部位
					bHasMainMarkedRegion = true;
				}

				for (const FName& BoneName : CombinationParts[Index].CombinedSocketNames)
				{
					CacheSocketNameIndexs.Add(BoneName, Index);
				}

				//MainPartRuntimeInfo.Reset();
				
				if(CurrentNetMode == ENetMode::NM_DedicatedServer || CurrentNetMode == ENetMode::NM_ListenServer)
				{
					FBodyPartNetInfoEntry& BodyPartNetInfoEntry = BodyPartNetInfoList.BodyPartNetInfos.AddDefaulted_GetRef();
					UpdateBodyPartNetInfo(BodyPartRuntimeInfo, false);
				}
			}
			else
			{// 直接修改值
				if (Index >= BodyPartRuntimeInfos.Num())
				{// 不会进入到这，如果进入则报错
					NEON_UE_LOG(GetOwner(), LogNeonHitReaction, Error, TEXT("[DamageReaction] %s InitRuntimeInfoData Error! Index %d > BodyPartRuntimeInfos.Num %d"), *CharacterOwnerName, Index, BodyPartRuntimeInfos.Num());
					continue;
				}

				FBodyPartRuntimeInfo& BodyPartRuntimeInfo = BodyPartRuntimeInfos[Index];
				BodyPartRuntimeInfo.BodyPartIndex = Index;
				BodyPartRuntimeInfo.CurrentHealth = FMath::RoundToFloat(CombinationParts[Index].HitInfo.MaxHealth * LevelModifierHealthMultiplier);
				BodyPartRuntimeInfo.MaxHealth = BodyPartRuntimeInfo.CurrentHealth;
				BodyPartRuntimeInfo.ArmorLevel = BodyPartHitInfo.ArmorLevel;
				BodyPartRuntimeInfo.IsDestoried = false;
				BodyPartRuntimeInfo.IsDismembered = false;
				BodyPartRuntimeInfo.IsInExplosionDamageState = false;
				BodyPartRuntimeInfo.HasNewNetData = false;

				//MainPartRuntimeInfo.Reset();

				if (CurrentNetMode == ENetMode::NM_DedicatedServer || CurrentNetMode == ENetMode::NM_ListenServer)
				{
					FBodyPartNetInfoEntry& BodyPartNetInfoEntry = BodyPartNetInfoList.BodyPartNetInfos[Index];
					UpdateBodyPartNetInfo(BodyPartRuntimeInfo, false);
				}
			}
			if (BodyPartHitInfo.ArmorLevel > MaxBodyArmolLevel)
				MaxBodyArmolLevel = BodyPartHitInfo.ArmorLevel;

			if (CurrentNetMode == ENetMode::NM_DedicatedServer || CurrentNetMode == ENetMode::NM_ListenServer)
			{
				MainPartNetInfo.Reset();
				MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, MainPartNetInfo, this);

				BodyPartNetInfoList.MarkArrayDirty();
			}

			if (CurrentNetMode == ENetMode::NM_ListenServer || CurrentNetMode == NM_Standalone || CurrentNetMode == NM_Client)
			{
				if(RoleType == ERoleType::Monster)
					InitMaterialMaskMap();
			}
		}
	}
	return true;
}

#pragma endregion

#pragma region NormalHit

void UHitReactionComponent::InitExplosiveFeedbackRuntimeInfo(USkeletalMeshComponent* MeshComp, const FExplosiveDamageFeedback& ExplosiveDamageFeedback)
{
	if (RootMeshComponent == nullptr)
		return;

	{// 使用Morph方案
		// 先搜集一下材质实例
		int32 MaterialCount = RootMeshComponent->GetNumMaterials();
		ExplosiveFeedbackRuntimeInfo.ExplosiveMaterials.Empty();
		for (int32 MaterialIndex = 0; MaterialIndex < MaterialCount; MaterialIndex++)
		{
			UMaterialInterface* Material = RootMeshComponent->GetMaterial(MaterialIndex);
			if (!Material)
			{
				NEON_UE_LOG(GetOwner(), LogNeonHitReaction, Warning, TEXT("[DamageReaction] Invalid Material at index %d"), MaterialIndex);
				continue;
			}
			bool bCreateMID = false;
			UMaterialInstanceDynamic* MID = Cast<UMaterialInstanceDynamic>(Material);
			if (!MID)
			{
				// Create and set the dynamic material instance.
				MID = UMaterialInstanceDynamic::Create(Material, this);
				bCreateMID = true;
			}
			if (!MID)
			{
				NEON_UE_LOG(GetOwner(), LogNeonHitReaction, Warning, TEXT("[DamageReaction] Failed to create Dynamic Material for index %d"), MaterialIndex);
				continue;
			}
			// 检查动态材质实例是否有EnableExplosionWound参数
			bool bEnableExplosionWound = false;
			float MaterialParameterValue = 0.0f;
			if (MID->GetScalarParameterValue(ExplosiveDamageFeedback.ExplosionParameterIdentification, MaterialParameterValue))
			{// 能获取到特殊的标志参数
				bEnableExplosionWound = true;
			}

			if (!bEnableExplosionWound)
			{
				// 如果EnableExplosionWound不为true，跳过处理这个材质
				continue;
			}

			// 创建动态材质实例
// 			UMaterialInstanceDynamic* DynamicMaterial = MeshComp->CreateAndSetMaterialInstanceDynamic(MaterialIndex);
			if (bCreateMID)
			{
				RootMeshComponent->SetMaterial(MaterialIndex, MID);
			}
			ExplosiveFeedbackRuntimeInfo.ExplosiveMaterials.Add(MID);

			MaterialMaskMap.Add(Material->GetName(), MID);
		}

		// 清空现有数据
		ExplosiveFeedbackRuntimeInfo.ExplosiveMorphInfos.Empty();

		if (SkeletalMesh)
		{
			// 处理 ExplosiveMorphInfos
			for (int Index = 0; Index < ExplosiveDamageFeedback.MorphFeedbackInfos.Num(); ++Index)
			{
				const FMorphFeedbackInfo& MorphFeedbackInfo = ExplosiveDamageFeedback.MorphFeedbackInfos[Index];
				bool HasValidMorphTarget = false;
				for (const FMorphSimpleInfo& MorphSimpleInfo : MorphFeedbackInfo.MorphSimpleInfos)
				{
					if (SkeletalMesh->FindMorphTarget(MorphSimpleInfo.TargetMorphName) != nullptr)
					{
						HasValidMorphTarget = true;
						break;
					}
				}
				if (HasValidMorphTarget)
				{
					FExplosiveMorphRuntimeInfo MorphRuntimeInfo;
					MorphRuntimeInfo.MorphFeedbackInfoIndex = Index;
					MorphRuntimeInfo.IsWeightChanged = false;
					//MorphRuntimeInfo.WeightValue = 0.0f; // 初始权重设为0
					int32 InfoIndex = ExplosiveFeedbackRuntimeInfo.ExplosiveMorphInfos.Add(MorphRuntimeInfo);
				}
			}
		}
	}
}

void UHitReactionComponent::ApplyExplosiveDamageFeedback(int AttackLevel, const TArray<FName>& HitBoneNames)
{
	if (HitReactionData == nullptr || RootMeshComponent == nullptr)
		return;
	const FExplosiveDamageFeedback& ExplosiveDamageFeedback = HitReactionData->ExplosiveDamageFeedback;
	
	if(ExplosiveFeedbackRuntimeInfo.ExplosiveMorphInfos.Num() > 0)
	{// 美术提的Morph方案
		int ExplosiveMorphCount = ExplosiveFeedbackRuntimeInfo.ExplosiveMorphInfos.Num();
		int RandStartIndex = FMath::RandRange(0, ExplosiveMorphCount - 1);
		int RayTraceCount = 0;
		int MorphChangeCount = 0;
		// 从随机的StartIndex开始遍历
		for (int Index = RandStartIndex; ExplosiveMorphCount > 0; --ExplosiveMorphCount, Index = (Index + 1) % ExplosiveFeedbackRuntimeInfo.ExplosiveMorphInfos.Num())
		{
			if (MorphChangeCount >= ExplosiveDamageFeedback.MorphTargetNumLimit)
			{
				break;
			}
			FExplosiveMorphRuntimeInfo& ExplosiveMorphRuntimeInfo = ExplosiveFeedbackRuntimeInfo.ExplosiveMorphInfos[Index];
			if (ExplosiveMorphRuntimeInfo.IsWeightChanged)
			{
				continue;
			}
			FString TmpDebugMorphStr;
			int MorphFeedbackIndex = ExplosiveMorphRuntimeInfo.MorphFeedbackInfoIndex;
			if (ExplosiveDamageFeedback.MorphFeedbackInfos.Num() > MorphFeedbackIndex)
			{
				const FMorphFeedbackInfo& MorphFeedbackInfo = ExplosiveDamageFeedback.MorphFeedbackInfos[MorphFeedbackIndex];
				for (const FName& SocketName : MorphFeedbackInfo.TargetSocketNames)
				{
					if (CacheBrokenBones.Contains(SocketName))
					{// 处于断肢隐藏
						continue;
					}
					if (!HitBoneNames.Contains(SocketName))
					{// 是否处于被击中的骨骼范围内，由于服务器已经做过射线检测和等级判断了，下面就不用再进行相关检测判断了
						continue;
					}

					FBodyPartRuntimeInfo* pBodyPartRuntimeInfo = BodyPartRuntimeInfos.FindByKey(SocketName);
					if ((pBodyPartRuntimeInfo && AttackLevel >= pBodyPartRuntimeInfo->ArmorLevel) ||
						(pBodyPartRuntimeInfo == nullptr && AttackLevel >= HitReactionData->GlobalDefaultInfo.DefaultArmorLevel))
					{//攻击等级>=护甲等级
						{
							// Morph改变
							// 设置Morph Target
							for (const FMorphSimpleInfo& MorphSimpleInfo : MorphFeedbackInfo.MorphSimpleInfos)
							{
								RootMeshComponent->SetMorphTarget(MorphSimpleInfo.TargetMorphName, MorphSimpleInfo.TargetMorphWeight);
							}
							ExplosiveMorphRuntimeInfo.IsWeightChanged = true;
							//RootMeshComponent->MarkRenderStateDirty();
							++MorphChangeCount;
							// 材质MaskID改变
							for (UMaterialInstanceDynamic* MaterialInstanceDynamic : ExplosiveFeedbackRuntimeInfo.ExplosiveMaterials)
							{
								if (MaterialInstanceDynamic)
								{
									// 设置材质标量参数
									for (const FMaterialMaskSimpleInfo& MaterialMaskSimpleInfo : MorphFeedbackInfo.MaterialMaskSimpleInfos)
									{
										MaterialInstanceDynamic->SetScalarParameterValue(MaterialMaskSimpleInfo.TargetMaterialMaskIDName, MaterialMaskSimpleInfo.TargetMaterialMaskIDWeight);
									}
								}
							}
							break;
						}
					}
				}
			}

		}
	}
	else if(ExplosiveFeedbackRuntimeInfo.ExplosiveMaterials.Num() > 0)
	{// Morph未配置，试试新的仅用材质 MaskID方案
		for (const FName& HitBoneName : HitBoneNames)
		{// 找到受击的骨骼
			FBodyPartRuntimeInfo* pBodyPartRuntimeInfo = BodyPartRuntimeInfos.FindByKey(HitBoneName);
			if ((pBodyPartRuntimeInfo && AttackLevel >= pBodyPartRuntimeInfo->ArmorLevel))
			{//攻击等级>=护甲等级
				if (const FBodyPartHitInfo* BodyPartHitInfo = pBodyPartRuntimeInfo->GetBodyPartHitInfo(HitReactionData))
				{
					UNeonHitCommon::ApplyMaterialMaskIDChange(BodyPartHitInfo->ExplosionHitFeedbacks, MaterialMaskMap);
// 					for (const FMaterialMaskConfigInfo& MaterialMaskConfigInfo : BodyPartHitInfo->ExplosionHitFeedbacks)
// 					{
// 						if (MaterialMaskMap.Contains(MaterialMaskConfigInfo.TargetMaterialName))
// 						{
// 							if (UMaterialInstanceDynamic* MaterialInstanceDynamic = MaterialMaskMap[MaterialMaskConfigInfo.TargetMaterialName])
// 							{
// 								// 设置材质标量参数
// 								for (const FMaterialMaskSimpleInfo& MaterialMaskSimpleInfo : MaterialMaskConfigInfo.MaterialMaskIDInfos)
// 								{
// 									MaterialInstanceDynamic->SetScalarParameterValue(MaterialMaskSimpleInfo.TargetMaterialMaskIDName, MaterialMaskSimpleInfo.TargetMaterialMaskIDWeight);
// 								}
// 							}
// 						}
// 					}
				}
			}
		}
	}
}

bool UHitReactionComponent::InitNormalHitData()
{
	if(HitReactionData)
		HitSoundEffectRuntimeInfo.Init(HitReactionData->HitSoundEffectInfo);
	return true;
}

void UHitReactionComponent::SetMorphTargetFromBoneName(const FName& TargetBoneName)
{
	if (HitReactionData == nullptr || RootMeshComponent == nullptr)
		return;
	const FExplosiveDamageFeedback& ExplosiveDamageFeedback = HitReactionData->ExplosiveDamageFeedback;
	for (FExplosiveMorphRuntimeInfo& ExplosiveMorphRuntimeInfo : ExplosiveFeedbackRuntimeInfo.ExplosiveMorphInfos)
	{
		if (ExplosiveMorphRuntimeInfo.IsWeightChanged)
		{
			continue;
		}
		int MorphFeedbackIndex = ExplosiveMorphRuntimeInfo.MorphFeedbackInfoIndex;
		if (ExplosiveDamageFeedback.MorphFeedbackInfos.Num() > MorphFeedbackIndex)
		{
			const FMorphFeedbackInfo& MorphFeedbackInfo = ExplosiveDamageFeedback.MorphFeedbackInfos[MorphFeedbackIndex];
			if (MorphFeedbackInfo.TargetSocketNames.Contains(TargetBoneName))
			{
				for (const FMorphSimpleInfo& MorphSimpleInfo : MorphFeedbackInfo.MorphSimpleInfos)
				{
					RootMeshComponent->SetMorphTarget(MorphSimpleInfo.TargetMorphName, MorphSimpleInfo.TargetMorphWeight);
				}
				ExplosiveMorphRuntimeInfo.IsWeightChanged = true;
				// 材质MaskID改变
				for (UMaterialInstanceDynamic* MaterialInstanceDynamic : ExplosiveFeedbackRuntimeInfo.ExplosiveMaterials)
				{
					if (MaterialInstanceDynamic)
					{
						// 设置材质标量参数
						for (const FMaterialMaskSimpleInfo& MaterialMaskSimpleInfo : MorphFeedbackInfo.MaterialMaskSimpleInfos)
						{
							MaterialInstanceDynamic->SetScalarParameterValue(MaterialMaskSimpleInfo.TargetMaterialMaskIDName, MaterialMaskSimpleInfo.TargetMaterialMaskIDWeight);
						}
					}
				}
				break;
			}
		}
	}
}

void UHitReactionComponent::ApplyHitSoundEffect(float CurrentHealthPercent, float CurrentTime, AActor* Owner)
{
	if (HitReactionData == nullptr)
		return;

	HitSoundEffectRuntimeInfo.CheckAndPlayHitSound(HitReactionData->HitSoundEffectInfo, CurrentHealthPercent, CurrentTime, Owner);
}

void UHitReactionComponent::ApplyBodyPartNormallyHit(const FRepDamageInfo& RepDamageInfo, const TArray<int32>& TmpHitBones)
{
	// 如果溶解效果已完成，不再播放任何受击特效
	if (DeathRagdollRuntimeInfo && DeathRagdollRuntimeInfo->IsDissolveFinished())
	{
		return;
	}

	if (GetNetMode() != ENetMode::NM_DedicatedServer)
	{
		if (RepDamageInfo.GetDamageType() == ENeonDamageType::PointDamage)
		{// 这里先只考虑点伤害，范围伤害做新需求案时再加上去
			for (int32 HitBoneIndex : TmpHitBones)
			{
				if (BodyPartRuntimeInfos.Num() > HitBoneIndex && RootMeshComponent)
				{
					//const FName& BoneName = BodyPartRuntimeInfos[HitBoneIndex].SocketName;
					const FName& BoneName = RepDamageInfo.GetHitSocketName();
					FVector TmpHitLocation = RepDamageInfo.GetHitLocation();
					if (TmpHitLocation.IsNearlyZero(0.01f))
					{
						TmpHitLocation = RootMeshComponent->GetSocketLocation(BoneName);
					}
					BodyPartRuntimeInfos[HitBoneIndex].PlayTargetTypeEffect(GetWorld(), HitReactionData, EHitReactionEffectType::NormallyHit, TmpHitLocation, FRotator(FMath::RandRange(-180.0f, 180.0f), FMath::RandRange(-180.0f, 180.0f), FMath::RandRange(-180.0f, 180.0f)));
					const FRotator& TmpRotation = (RepDamageInfo.GetImpactNormal() * -1).Rotation();
					BodyPartRuntimeInfos[HitBoneIndex].PlayTargetTypeDecal(GetWorld(), HitReactionData, EHitReactionDecalType::NormallyHit, RootMeshComponent, BoneName, EAttachLocation::KeepWorldPosition, TmpHitLocation, TmpRotation);
				}
			}
		}
		else if (RepDamageInfo.GetDamageType() == ENeonDamageType::RadialDamage)
		{// 范围伤害
			if (HitReactionData->bEnableExplosiveDamageFeedback && HitReactionData->ExplosiveDamageFeedback.SupportedDamageCauserTypes.Contains(RepDamageInfo.GetDamageCauserType()))
			{
#if HIT_WITH_NEW_PLAN == 1
				for (int32 HitBoneIndex : TmpHitBones)
				{// 这里传的是BodyPartRuntimeInfo的Index
					if (BodyPartRuntimeInfos.Num() > HitBoneIndex)
					{
						if (const FBodyPartHitInfo* BodyPartHitInfo = BodyPartRuntimeInfos[HitBoneIndex].GetBodyPartHitInfo(HitReactionData))
						{
							UNeonHitCommon::ApplyMaterialMaskIDChange(BodyPartHitInfo->ExplosionHitFeedbacks, MaterialMaskMap);
						}
					}
				}
#else
				TArray<FName> HitBoneNames; // 存储击中的多个骨骼
				for (int32 HitBoneIndex : TmpHitBones)
				{
					if (BodyPartRuntimeInfos.Num() > HitBoneIndex && RootMeshComponent)
					{
						if (BodyPartRuntimeInfos[HitBoneIndex].CombinationBodyPartIndex >= 0 && HitReactionData->CombinationBodyParts.Num() > BodyPartRuntimeInfos[HitBoneIndex].CombinationBodyPartIndex)
						{// 如果是组合部位，将对应的骨骼都传递过去
							for (const FName& RelatedBoneName : HitReactionData->CombinationBodyParts[BodyPartRuntimeInfos[HitBoneIndex].CombinationBodyPartIndex].CombinedSocketNames)
								HitBoneNames.Add(RelatedBoneName);
						}
						else
							HitBoneNames.Add(BodyPartRuntimeInfos[HitBoneIndex].SocketName);
					}
				}
				ApplyExplosiveDamageFeedback(RepDamageInfo.GetAttackLevel(), HitBoneNames);
#endif
			}
		}
	}
}



#pragma endregion

#pragma region ImpulseFeedback

bool UHitReactionComponent::InitImpulseFeedbackData()
{
	if(HitReactionData == nullptr)
		return true;

	if(IsFirstCreate)
	{
		for (int Index = 0; Index < HitReactionData->ImpulseFeedbackConfigs.Num(); ++Index)
		{
			if (HitReactionData->ImpulseFeedbackConfigs[Index].SocketName == HitReactionData->GlobalImpulseSocketName)
			{
				GlobalImpulseFeedbackInfoIndex = Index;
			}
		}
		if (GlobalImpulseFeedbackInfoIndex < 0 && IsValid(NeonCharacterOwner))
		{
			NEON_UE_LOG(NeonCharacterOwner, LogNeonHitReaction, Verbose, TEXT("[DamageReaction] %s No Global ImpulseFeedbackInfo!"), *CharacterOwnerName);
			GlobalImpulseFeedbackInfoIndex = 0;
		}
	}
	else
	{
		if (GlobalImpulseFeedbackInfoIndex < 0)
		{
			GlobalImpulseFeedbackInfoIndex = 0;
		}
	}
	return true;
}

void UHitReactionComponent::ApplyImpulseFeedback(float HitImpulse, const FVector& HitDirection, const FName& ImpactBoneName/* = NAME_None*/)
{
	if(!IsValid(NeonCharacterOwner))
		return;
	
	// Lambda 函数：施加冲量效果
	auto ApplyImpulse = [HitDirection, this, ImpactBoneName](float ImpulseForce)
		{
			if (ACharacter* Character = Cast<ACharacter>(GetOwner()))
			{
				FVector HitImpulse = HitDirection * ImpulseForce;
				Character->LaunchCharacter(HitImpulse, true, true);
				NEON_UE_LOG(NeonCharacterOwner, LogNeonHitReaction, Log, TEXT("[DamageReaction-ImpulseFeedback] %s HitImpulse: %s, ImpactBoneName %s"), *CharacterOwnerName, *HitImpulse.ToString(), *ImpactBoneName.ToString());
			}
		};

	if (HitReactionData && HitReactionData->ImpulseFeedbackConfigs.Num() > GlobalImpulseFeedbackInfoIndex)
	{
		const FImpulseFeedbackInfo& GlobalImpulseFeedbackInfo = HitReactionData->ImpulseFeedbackConfigs[GlobalImpulseFeedbackInfoIndex];
		if (HitImpulse >= GlobalImpulseFeedbackInfo.ImpulseToleranceLimit)
		{//攻击冲量超过全身冲量耐受值
			// 根据当前攻击冲量获取冲量反馈响应值
			float ImpulseForce = GlobalImpulseFeedbackInfo.GetFeedbackImpulse(HitImpulse);
			ApplyImpulse(ImpulseForce);
		}
		else if (FImpulseFeedbackInfo* ImpulseFeedbackParams = HitReactionData->ImpulseFeedbackConfigs.FindByKey(ImpactBoneName))
		{//再查找是否存在部位冲量配置
			if (HitImpulse >= ImpulseFeedbackParams->ImpulseToleranceLimit)
			{//攻击冲量超过肢体部位冲量耐受值
				float ImpulseForce = ImpulseFeedbackParams->GetFeedbackImpulse(HitImpulse);
				ApplyImpulse(ImpulseForce);
			}
		}
		else
		{//找不到部位配置,使用全局参数
			float ImpulseForce = GlobalImpulseFeedbackInfo.GetFeedbackImpulse(HitImpulse);
			ApplyImpulse(ImpulseForce);
		}
	}
}

#pragma endregion

#pragma region HitFeedback

bool UHitReactionComponent::InitHitFeedbackData()
{
	HitValRecords.Reset();
	HitFeedbackHistory.Reset();
	LastHitTime = 0.0f;
	CurrentHitAnimRecord.Clear();

	if(IsFirstCreate)
	{
		if (HitReactionData->HitFeedbackConfigs.Num() == 0)
		{
			NEON_UE_LOG(NeonCharacterOwner, LogNeonHitReaction, Warning, TEXT("[DamageReaction] %s HitReactionData.HitFeedbackConfigs.Num is 0"), *CharacterOwnerName);
		}
		else
		{
			for (int Index = 0; Index < HitReactionData->HitFeedbackConfigs.Num(); ++Index)
			{
				const FHitFeedbackInfo& HitFeedbackInfo = HitReactionData->HitFeedbackConfigs[Index];
				MaxHitWindowTime = FMath::Max(MaxHitWindowTime, HitFeedbackInfo.HitTimeThreshold);
				FHitLevelRecord& HitLevelRecord = HitLevelRecords.AddDefaulted_GetRef();
				HitLevelRecord.HitLevel = HitFeedbackInfo.HitLevel;
				HitLevelRecord.HitFeedbackIndex = Index;
				HitLevelRecord.BehaviorTagContainer = HitFeedbackInfo.CharacterBehaviorTags;
			}
			//受击反馈阈值条件, 按照受击等级降序
			HitLevelRecords.Sort(FHitLevelRecord::CompareByHitRecord);
		}
	}
	return true;
}

void UHitReactionComponent::ResetHitFeedbackData()
{
	HitValRecords.Reset();
	HitFeedbackHistory.Reset();
	LastHitTime = 0.0f;
	CurrentHitAnimRecord.Clear();
	MontageEndedDelegate.Unbind();
}

bool UHitReactionComponent::CalculateHitAnimEvent(const FDamageTypeWithReaction* DamageTypeWithReaction, float InHitVal, const FName& HitBoneName, const FVector& HitDirection)
{
	if (DamageTypeWithReaction == nullptr || HitReactionData == nullptr || NeonCharacterOwner == nullptr)
		return false;

	bool TriggerSuccess = false;
	float CurrTime = GetWorld()->GetTimeSeconds();
	FHitValRecord NewHitValRecord(InHitVal, CurrTime);
	HitValRecords.Add(NewHitValRecord);

	// 获取角色的当前行为Tag
	FGameplayTag CurrentBehaviorTag = FGameplayTag::EmptyTag;
	if (ANeonAICharacter* AICharacter = Cast<ANeonAICharacter>(NeonCharacterOwner))
	{
		CurrentBehaviorTag = AICharacter->GetCurrentBehaviorStateTag();
	}

	bool HasTargetConfig = false;
	if (CurrentBehaviorTag.IsValid())
	{
		for (const FHitLevelRecord& HitLevelRecord : HitLevelRecords)
		{
			if (HitLevelRecord.BehaviorTagContainer.HasTag(CurrentBehaviorTag))
			{
				HasTargetConfig = true;
				break;
			}
		}
	}

	NEON_UE_LOG(NeonCharacterOwner, LogNeonHitReaction, Verbose, TEXT("[DamageReaction-HitFeedback] %s CalculateHitAnimEvent CurrentBehaviorTag:%s HasTargetConfig:%d HitBoneName:%s InHitVal:%.2f"),
		*CharacterOwnerName, *CurrentBehaviorTag.ToString(), HasTargetConfig, *HitBoneName.ToString(), InHitVal);

	for (FHitLevelRecord& HitLevelRecord : HitLevelRecords)
	{// 从高等级受击反馈 往低等级受击反馈遍历
		// 是否在全局设置的指定列表中
		if (DamageTypeWithReaction->EnableHitAnimReactionLevels.Num() > 0 && !DamageTypeWithReaction->EnableHitAnimReactionLevels.Contains(HitLevelRecord.HitLevel))
			continue;

		// 是否满足对应的行为Tag配置
		if (HasTargetConfig && !HitLevelRecord.BehaviorTagContainer.HasTag(CurrentBehaviorTag))
			continue;

		// 如果没有对应的行为Tag配置，则走到默认配置
		if (!HasTargetConfig && HitLevelRecord.BehaviorTagContainer.Num() > 0)
			continue;

		if (HitReactionData->HitFeedbackConfigs.Num() <= HitLevelRecord.HitFeedbackIndex)
			continue;

		// 预先检查阈值条件，避免CHT收到错误的HitLevel标签
		const FHitFeedbackInfo& HitFeedbackInfo = HitReactionData->HitFeedbackConfigs[HitLevelRecord.HitFeedbackIndex];
		double LastFeedbackTime = HitFeedbackHistory.Contains(HitFeedbackInfo.HitLevel) ? HitFeedbackHistory[HitFeedbackInfo.HitLevel] : -1;
		float CumulativeHitVal = HitFeedbackInfo.HitTimeThreshold == 0 ? InHitVal : CalcCumulativeVal(CurrTime, HitFeedbackInfo.HitTimeThreshold, HitFeedbackInfo.CDTime, LastFeedbackTime);
		float DecayValue = HitFeedbackInfo.HitTimeThreshold == 0 ? 0.0f : CalcDecayValue(CurrTime, HitFeedbackInfo.DecayCurve.GetRichCurveConst());

		NEON_UE_LOG(NeonCharacterOwner, LogNeonHitReaction, Warning, TEXT("[DamageReaction-HitFeedback] %s Threshold Check Level:%s Cumulative:%.2f+Decay:%.2f=%.2f vs Threshold:%.2f"),
			*CharacterOwnerName, *HitFeedbackInfo.HitLevel, CumulativeHitVal, DecayValue, CumulativeHitVal + DecayValue, HitFeedbackInfo.HitValueThreshold);

		// 只有满足阈值条件才调用TriggerHitAnimEventInner
		if (CumulativeHitVal + DecayValue >= HitFeedbackInfo.HitValueThreshold)
		{
			NEON_UE_LOG(NeonCharacterOwner, LogNeonHitReaction, Warning, TEXT("[DamageReaction-HitFeedback] %s [Threshold PASSED] Triggering Level:%s with Index:%d"),
				*CharacterOwnerName, *HitFeedbackInfo.HitLevel, HitLevelRecord.HitFeedbackIndex);

			// 保持原有逻辑，传递true让内部再次验证（虽然重复但更安全）
			// 这样可以确保CD时间等逻辑正常工作
			if (TriggerHitAnimEventInner(CurrTime, HitLevelRecord.HitFeedbackIndex, HitBoneName, HitDirection, true, InHitVal))
			{// 触发成功
				TriggerSuccess = true;
				break;
			}
		}
	}
	// 清理最大时间窗口之前的失效受击事件
	ClearExpiredHitEvent(CurrTime, MaxHitWindowTime);

	// 记录最近一次受击时间
	LastHitTime = CurrTime;
	return TriggerSuccess;
}

bool UHitReactionComponent::TriggerHitAnimEvent(float CurrentTime, const FString& SpecifyHitLevel, const FName& HitBoneName, const FVector& HitDirection, bool UseHitCumulative, float InHitVal)
{
	if (HitReactionData == nullptr || NeonCharacterOwner == nullptr)
		return false;

	// 获取角色的当前行为Tag
	FGameplayTag CurrentBehaviorTag = FGameplayTag::EmptyTag;
	if (ANeonAICharacter* AICharacter = Cast<ANeonAICharacter>(NeonCharacterOwner))
	{
		CurrentBehaviorTag = AICharacter->GetCurrentBehaviorStateTag();
	}
	bool HasTargetConfig = false;
	if (CurrentBehaviorTag.IsValid())
	{
		for (const FHitLevelRecord& HitLevelRecord : HitLevelRecords)
		{
			if (HitLevelRecord.BehaviorTagContainer.HasTag(CurrentBehaviorTag))
			{
				HasTargetConfig = true;
				break;
			}
		}
	}
	int32 HitFeedbackIndex = -1;
	for (FHitLevelRecord& HitLevelRecord : HitLevelRecords)
	{
		if (HasTargetConfig && HitLevelRecord.HitLevel == SpecifyHitLevel && HitLevelRecord.BehaviorTagContainer.HasTag(CurrentBehaviorTag)
			&& HitReactionData->HitFeedbackConfigs.Num() > HitLevelRecord.HitFeedbackIndex)
		{
			HitFeedbackIndex = HitLevelRecord.HitFeedbackIndex;
		}
		if (!HasTargetConfig && HitLevelRecord.HitLevel == SpecifyHitLevel && HitLevelRecord.BehaviorTagContainer.IsEmpty() &&
			HitReactionData->HitFeedbackConfigs.Num() > HitLevelRecord.HitFeedbackIndex)
		{
			HitFeedbackIndex = HitLevelRecord.HitFeedbackIndex;
		}
	}

	NEON_UE_LOG(NeonCharacterOwner, LogNeonHitReaction, Verbose, TEXT("[DamageReaction-HitFeedback] %s TriggerHitAnimEvent CurrentBehaviorTag:%s HasTargetConfig:%d HitFeedbackIndex:%d SpecifyHitLevel:%s HitBoneName:%s UseHitCumulative:%d InHitVal:%.2f"),
		*CharacterOwnerName, *CurrentBehaviorTag.ToString(), HasTargetConfig, HitFeedbackIndex, *SpecifyHitLevel, *HitBoneName.ToString(), UseHitCumulative, InHitVal);

	if (HitFeedbackIndex == -1)
		return false;

	// 添加阈值检查，避免断肢等特殊情况直接触发高等级动画
	// 只在UseHitCumulative=false时才需要额外检查（因为true时内部会检查）
	if (!UseHitCumulative && HitReactionData->HitFeedbackConfigs.Num() > HitFeedbackIndex)
	{
		const FHitFeedbackInfo& HitFeedbackInfo = HitReactionData->HitFeedbackConfigs[HitFeedbackIndex];
		NEON_UE_LOG(NeonCharacterOwner, LogNeonHitReaction, Warning, TEXT("[DamageReaction-HitFeedback][TriggerHitAnimEvent] %s Special case check for Level:%s (Index:%d) with threshold:%.2f"),
			*CharacterOwnerName, *SpecifyHitLevel, HitFeedbackIndex, HitFeedbackInfo.HitValueThreshold);

		// 对于有阈值要求的等级，需要检查当前累积值
		if (HitFeedbackInfo.HitValueThreshold > 0)
		{
			double LastFeedbackTime = HitFeedbackHistory.Contains(HitFeedbackInfo.HitLevel) ? HitFeedbackHistory[HitFeedbackInfo.HitLevel] : -1;
			float CumulativeHitVal = HitFeedbackInfo.HitTimeThreshold == 0 ? InHitVal : CalcCumulativeVal(CurrentTime, HitFeedbackInfo.HitTimeThreshold, HitFeedbackInfo.CDTime, LastFeedbackTime);
			float DecayValue = HitFeedbackInfo.HitTimeThreshold == 0 ? 0.0f : CalcDecayValue(CurrentTime, HitFeedbackInfo.DecayCurve.GetRichCurveConst());

			NEON_UE_LOG(NeonCharacterOwner, LogNeonHitReaction, Warning, TEXT("[DamageReaction-HitFeedback][TriggerHitAnimEvent] %s Level:%s Cumulative:%.2f+Decay:%.2f=%.2f vs Threshold:%.2f"),
				*CharacterOwnerName, *SpecifyHitLevel, CumulativeHitVal, DecayValue, CumulativeHitVal + DecayValue, HitFeedbackInfo.HitValueThreshold);

			if (CumulativeHitVal + DecayValue < HitFeedbackInfo.HitValueThreshold)
			{
				NEON_UE_LOG(NeonCharacterOwner, LogNeonHitReaction, Warning, TEXT("[DamageReaction-HitFeedback][TriggerHitAnimEvent] %s Level:%s threshold NOT met, skipping"),
					*CharacterOwnerName, *SpecifyHitLevel);
				return false;
			}
		}
	}

	return TriggerHitAnimEventInner(CurrentTime, HitFeedbackIndex, HitBoneName, HitDirection, UseHitCumulative, InHitVal);
}

bool UHitReactionComponent::TriggerHitAnimEventInner(float CurrentTime, int32 HitFeedbackIndex, const FName& HitBoneName, const FVector& HitDirection, bool UseHitCumulative, float InHitVal)
{
	if (HitReactionData == nullptr || NeonCharacterOwner == nullptr)
		return false;
	FHitFeedbackInfo* pHitFeedbackInfo = nullptr;
	if (HitReactionData->HitFeedbackConfigs.Num() > HitFeedbackIndex)
	{
		pHitFeedbackInfo = &HitReactionData->HitFeedbackConfigs[HitFeedbackIndex];

		// Log current hit level information (HitLevel is a string, used directly for table selection)
		NEON_UE_LOG(NeonCharacterOwner, LogNeonHitReaction, Warning, TEXT("[DamageReaction-HitFeedback] TriggerHitAnimEventInner %s HitLevel:%s, HitFeedbackIndex:%d"),
			*CharacterOwnerName, *pHitFeedbackInfo->HitLevel, HitFeedbackIndex);
	}
	if (pHitFeedbackInfo == nullptr)
	{
		return false;
	}

	NEON_UE_LOG(NeonCharacterOwner, LogNeonHitReaction, Verbose, TEXT("[DamageReaction-HitFeedback] %s TriggerHitAnimEventInner Start! CurrentTime:%.2f HitFeedbackIndex:%d HitBoneName:%s UseHitCumulative:%d InHitVal:%.2f"),
		*CharacterOwnerName, CurrentTime, HitFeedbackIndex, *HitBoneName.ToString(), UseHitCumulative, InHitVal);
	const FString& SpecifyHitLevel = pHitFeedbackInfo->HitLevel;
	CurrentHitAnimRecord.Update(CurrentTime);
	if (!CurrentHitAnimRecord.HitAnimLevelName.IsEmpty())
	{
		// 如果新受击等级大于等于当前播放的受击等级，允许打断
		if (FHitFeedbackInfo::CompareByHitLevel(SpecifyHitLevel, CurrentHitAnimRecord.HitAnimLevelName) || SpecifyHitLevel == CurrentHitAnimRecord.HitAnimLevelName)
		{
			// UE_LOG(LogNeonHitReaction, Warning, TEXT("[DamageCalculation] %s Hit interruption! New Level:%s interrupting Current Level:%s"),
			// 	*NeonCharacterOwner->GetName(), *SpecifyHitLevel, *(CurrentHitAnimRecord.HitAnimLevelName));
			CurrentHitAnimRecord.Clear(); // 清除当前动画记录，允许新受击播放
		}
		else
		{
			// 只有低于当前等级的受击才被跳过
			// UE_LOG(LogNeonHitReaction, Verbose, TEXT("[DamageCalculation] %s TriggerHitAnimEvent Failed! New Level:%s is lower than Current Level:%s"),
			// 	*NeonCharacterOwner->GetName(), *SpecifyHitLevel, *(CurrentHitAnimRecord.HitAnimLevelName));
			return false;
		}
	}

	//判断当前受击等级是否处于CD状态
	double LastFeedbackTime = HitFeedbackHistory.Contains(SpecifyHitLevel) ? HitFeedbackHistory[SpecifyHitLevel] : -1;
	if (LastFeedbackTime > 0.f && pHitFeedbackInfo->CDTime > 0 && CurrentTime - LastFeedbackTime < pHitFeedbackInfo->CDTime)
	{//该受击等级仍处于冷却状态, 跳过该等级
		NEON_UE_LOG(NeonCharacterOwner, LogNeonHitReaction, Verbose, TEXT("[DamageReaction-HitFeedback] %s TriggerHitAnimEvent Failed! HitLevel:%s still cooling down!"), *CharacterOwnerName, *SpecifyHitLevel);
		return false;
	}

	// 判断一下过滤条件
	if (ANeonAICharacter* Character = Cast<ANeonAICharacter>(GetOwner()))
	{
		// 判断一下当前移动模式是否满足触发要求
		if (UCharacterMovementComponent* CharMove = Cast<UCharacterMovementComponent>(Character->GetMovementComponent()))
		{
			if (pHitFeedbackInfo->IsBlockedMovementMode(CharMove->MovementMode))
			{
				NEON_UE_LOG(NeonCharacterOwner, LogNeonHitReaction, Verbose, TEXT("[DamageReaction-HitFeedback] %s TriggerHitAnimEvent Failed! MoveMode %d is block!"), *CharacterOwnerName, CharMove->MovementMode);
				return false;
			}
		}
		// 判断当前受击状态是否满足触发需求
		if (pHitFeedbackInfo->IsBlockedInjuredAnimState(Character->GetInjuredAnimState()))
		{
			NEON_UE_LOG(NeonCharacterOwner, LogNeonHitReaction, Verbose, TEXT("[DamageReaction-HitFeedback] %s TriggerHitAnimEvent Failed! InjuredAnimState %d is block!"), *CharacterOwnerName, Character->GetInjuredAnimState());
			return false;
		}
	}

	// 判断累积值是否满足要求
	if (UseHitCumulative)
	{
		//计算指定时间窗口的受击累积值. 若时间窗口为0, 则直接取本次攻击值
		float CumulativeHitVal = pHitFeedbackInfo->HitTimeThreshold == 0 ? InHitVal : CalcCumulativeVal(CurrentTime, pHitFeedbackInfo->HitTimeThreshold, pHitFeedbackInfo->CDTime, LastFeedbackTime);

		//计算衰减值. 若时间窗口为0, 衰减值则取0
		float DecayValue = pHitFeedbackInfo->HitTimeThreshold == 0 ? 0.0f : CalcDecayValue(CurrentTime, pHitFeedbackInfo->DecayCurve.GetRichCurveConst());

		//判断是否满足受击阈值
		if (CumulativeHitVal + DecayValue < pHitFeedbackInfo->HitValueThreshold)
		{
			return false;
		}
	}

	CurrentHitAnimRecord.HitFeedbackIndex = HitFeedbackIndex;
	if (!CalculateDireReactionAnim(HitDirection, HitBoneName, *pHitFeedbackInfo))
	{
		NEON_UE_LOG(NeonCharacterOwner, LogNeonHitReaction, Verbose, TEXT("[DamageReaction-HitFeedback] %s TriggerHitAnimEvent Failed! cannot find HitFeedbackIndex:%d ReactionAnimBoneIndex:%d HitAnimDirection:%d RandomHitAnimIndex:%d"),
			*CharacterOwnerName, CurrentHitAnimRecord.HitFeedbackIndex, CurrentHitAnimRecord.ReactionAnimBoneIndex, CurrentHitAnimRecord.HitAnimDirection, CurrentHitAnimRecord.RandomHitAnimIndex);
		// 找不到合适的受击动画
		return false;
	}

	NEON_UE_LOG(NeonCharacterOwner, LogNeonHitReaction, Log, TEXT("[DamageReaction-HitFeedback] %s TriggerHitAnimEventInner successs!, HitFeedbackIndex:%d HitLevel:%s, HitThreshold:%f, UseHitCumulative:%d HitBoneName:%s InHitVal:%.2f"),
		*CharacterOwnerName, HitFeedbackIndex, *(pHitFeedbackInfo->HitLevel), pHitFeedbackInfo->HitValueThreshold, UseHitCumulative, *HitBoneName.ToString(), InHitVal);

	// 记录本次受击反馈的时间戳, 用于CD冷却判断
	HitFeedbackHistory.Add(pHitFeedbackInfo->HitLevel, CurrentTime);
	// 记录当前需要播放的动画信息
	CurrentHitAnimRecord.HitAnimLevelName = SpecifyHitLevel;
	CurrentHitAnimRecord.HitAnimStartTime = CurrentTime;

	// 更新记录数据，便于做一些数据索引的同步
// 	if (CurrentHitAnimRecord.ReactionAnimBoneIndex >= 0)
// 	{
// 		if (pHitFeedbackInfo->HitReactionAnims[CurrentHitAnimRecord.ReactionAnimBoneIndex].DirectionAnims.Contains(CurrentHitAnimRecord.HitAnimDirection))
// 		{
// 			const FHitReactionAnimInfo& HitReactionAnimInfo = pHitFeedbackInfo->HitReactionAnims[CurrentHitAnimRecord.ReactionAnimBoneIndex].DirectionAnims[CurrentHitAnimRecord.HitAnimDirection];
// 			if (HitReactionAnimInfo.HitAnim && HitReactionAnimInfo.PlayRate > 0.f)
// 			{
// 				// 记录当前需要播放的动画信息
// 				CurrentHitAnimRecord.HitAnimLevelName = SpecifyHitLevel;
// 				CurrentHitAnimRecord.HitAnimStartTime = CurrentTime;
// 				CurrentHitAnimRecord.HitAnimLength = HitReactionAnimInfo.HitAnim->GetPlayLength() * HitReactionAnimInfo.PlayRate;
// 				return true;
// 			}
// 		}
// 	}

	return true;
}

EHitAnimDirection UHitReactionComponent::CalculateHitDirectionEnum(const FVector& HitDirection, float Threshold)
{
	AActor* Owner = GetOwner();
	if (!Owner)
	{
		return EHitAnimDirection::Default;
	}
	// 归一化受击向量
	FVector HitNormal = HitDirection.GetSafeNormal();
	// 向量点乘 Tips:取反之前计算所得的方向指向受击源, 取反之后才是反馈的方向
	float ForwardDot = FVector::DotProduct(-HitNormal, Owner->GetActorForwardVector());
	float RightDot = FVector::DotProduct(-HitNormal, Owner->GetActorRightVector());
	if (ForwardDot > Threshold)
	{
		return EHitAnimDirection::Front;
	}
	else if (ForwardDot < -Threshold)
	{
		return EHitAnimDirection::Back;
	}
	if (RightDot > Threshold)
	{
		return EHitAnimDirection::Right;
	}
	else if (RightDot < -Threshold)
	{
		return EHitAnimDirection::Left;
	}
	return EHitAnimDirection::Default;
}

void UHitReactionComponent::ClearExpiredHitEvent(float CurrentTime, float MaxTime)
{
	HitValRecords.RemoveAll([CurrentTime, MaxTime](const FHitValRecord& hit) {
		return (CurrentTime - hit.Timestamp) > MaxTime;
		});
}

float UHitReactionComponent::CalcCumulativeVal(float CurrentTime, float TimeWindow, float CDTime, double LastFeedbackTime)
{
	float TotalValue = 0.0f;

	// 遍历 HitValRecords，计算在指定时间窗口内的累积值
	for (const FHitValRecord& Hit : HitValRecords)
	{
		if (Hit.Timestamp >= LastFeedbackTime && Hit.Timestamp <= LastFeedbackTime + CDTime)
		{
			//CD冷却期间的受击不统计
			continue;
		}
		if (Hit.Timestamp >= CurrentTime - TimeWindow)
		{
			TotalValue += Hit.HitVal;
		}
	}
	return TotalValue;
}

// 计算衰减值,默认步长为0.5s
float UHitReactionComponent::CalcDecayValue(float CurrentTime, const FRichCurve* RichCurve, float StepSize)
{
	// 获取曲线的关键帧数量
	if (RichCurve->Keys.Num() == 0)
	{
		//若无关键帧,返回0
		return 0.0f;
	}

	// 计算采样点数量
	float EndX = CurrentTime - LastHitTime;
	int32 SampleCount = FMath::CeilToInt(EndX / StepSize); // 向上取整以确保覆盖EndX

	// 使用梯形法则进行积分
	float Area = 0.0f;
	for (int32 i = 0; i < SampleCount; ++i)
	{
		float X0 = i * StepSize;
		float X1 = FMath::Min((i + 1) * StepSize, EndX); // 确保不超过EndX

		// 获取曲线在X0和X1的值
		float Y0 = RichCurve->Eval(X0);
		float Y1 = RichCurve->Eval(X1);

		// 计算梯形的面积并累加
		Area += (Y0 + Y1) * (X1 - X0) * 0.5f; // 使用(X1-X0)作为步长
	}
	return Area;
}

bool UHitReactionComponent::CalculateDireReactionAnim(const FVector& HitDirection, const FName& HitBoneName, const FHitFeedbackInfo& HitFeedbackInfo, float Threshold/* = 0.2f*/)
{
	// 辅助函数：获取受击方向枚举的显示名称
	auto GetHitDirectionDisplayName = [](EHitAnimDirection Direction) -> FString
	{
		// 尝试使用 StaticEnum 获取枚举（更可靠的方式）
		if (const UEnum* EnumPtr = StaticEnum<EHitAnimDirection>())
		{
			int32 EnumValue = static_cast<int32>(Direction);
			return EnumPtr->GetDisplayNameTextByValue(EnumValue).ToString();
		}
		// 备用方案：如果 StaticEnum 失败，使用 FindObject
		const UEnum* EnumPtr = FindObject<UEnum>(nullptr, TEXT("/Script/NeonGame.EHitAnimDirection"), EFindObjectFlags::ExactClass);
		if (EnumPtr)
		{
			int32 EnumValue = static_cast<int32>(Direction);
			return EnumPtr->GetDisplayNameTextByValue(EnumValue).ToString();
		}
		// 最后备用方案：直接使用枚举值字符串
		return UEnum::GetValueAsString(Direction);
	};

	// Try ChooserTable-based animation selection first
	if (HitReactionData->HitAnimationChooser != nullptr)
	{
		// Validate HitLevel before processing
		if (HitFeedbackInfo.HitLevel.IsEmpty())
		{
			NEON_UE_LOG(GetOwner(), LogNeonHitReaction, Warning, TEXT("[DamageReaction-HitFeedback][CHT] %s Invalid HitLevel (empty), cannot evaluate CHT"), *CharacterOwnerName);
			return false;
		}

		// Build CHT filter parameters
		FHitAnimChooserFilterParameters FilterParams;

		// Setup owner and rotation mode
		if (ANeonAICharacter* NeonAICharacter = Cast<ANeonAICharacter>(GetOwner()))
		{
			FilterParams.Owner = NeonAICharacter;
			FilterParams.CharacterRotationMode = NeonAICharacter->IsPivotalRotationMode4GameplayTag() ? ECharacterRotationMode::Pivotal : ECharacterRotationMode::Targeted;
		}

		// 1. Get HitLevelTags First ensures the tag is validated and exists in GameplayTag registry
		FilterParams.HitLevelTags.Reset();
		if (!HitFeedbackInfo.HitLevel.IsEmpty())
		{
			FString HitLevelTagString = FString::Printf(TEXT("Hit.Level.%s"), *HitFeedbackInfo.HitLevel);
			FGameplayTag HitLevelTag = FGameplayTag::RequestGameplayTag(FName(*HitLevelTagString), false);
			if (HitLevelTag.IsValid())
			{
				FilterParams.HitLevelTags.AddTag(HitLevelTag);
			}
			else
			{
				NEON_UE_LOG(GetOwner(), LogNeonHitReaction, Error, TEXT("[DamageReaction-HitFeedback][CHT] %s Invalid HitLevel '%s'! Tag 'Hit.Level.%s' not found in GameplayTags registry. Please register it first!"),
					*CharacterOwnerName, *HitFeedbackInfo.HitLevel, *HitFeedbackInfo.HitLevel);
			}
		}
		
		// 2. HitBodyPartName
		FName HitBodyPartName = NAME_None;

		// Search in CombinationBodyParts first
		for (const FCombinedBodyPartInfo& CombinedPart : HitReactionData->CombinationBodyParts)
		{
			if (CombinedPart.CombinedSocketNames.Contains(HitBoneName))
			{
				HitBodyPartName = CombinedPart.CustomBodyPartName;
				break;
			}
		}

		// If not found in combined parts, search in separate parts
		if (HitBodyPartName == NAME_None)
		{
			for (const FBodyPartInfo& BodyPart : HitReactionData->SeparateBodyParts)
			{
				if (BodyPart.SocketName == HitBoneName)
				{
					HitBodyPartName = BodyPart.CustomBodyPartName;
					break;
				}
			}
		}

		FilterParams.HitBodyPartName = HitBodyPartName;

		// 3. DismemberedBodyPartTags (包含断肢和破坏事件的Tag)
		/*TODO: 下个版本需要改变 然后这个版本CHT里面的变量名DismemberedBodyPartTags (包含断肢和破坏事件的Tag) 不改了 因为改了之后要全部重刷一下  风险太大  
		下个版本开始的时候我改下命名 重新刷一遍*/ 
		FilterParams.DismemberedBodyPartTags.Reset();

		// 添加断肢Tag
		if (CacheDismemberBonesEveryDamage.Contains(HitBoneName))
		{
			FGameplayTag DismemberedEventTag = CacheDismemberBonesEveryDamage[HitBoneName];
			if (DismemberedEventTag.IsValid())
			{
				FilterParams.DismemberedBodyPartTags.AddTag(DismemberedEventTag);
			}
		}

		// 添加破坏Tag
		if (CacheDestoriedBodyPartEveryDamage.Contains(HitBodyPartName))
		{
			FGameplayTag DestroyedEventTag = CacheDestoriedBodyPartEveryDamage[HitBodyPartName];
			if (DestroyedEventTag.IsValid())
			{
				FilterParams.DismemberedBodyPartTags.AddTag(DestroyedEventTag);
			}
		}

		// 4. Hit direction
		FilterParams.HitDirection = CalculateHitDirectionEnum(HitDirection, Threshold);

		// 5. is character  in air
		if (UCharacterMovementComponent* CharacterMovementComp = NeonCharacterOwner->GetCharacterMovement())
		{
			FilterParams.bIsInAir = !CharacterMovementComp->IsMovingOnGround();
		}

		// 6. Injured flags
		if (ANeonAICharacter* NeonAICharacter = Cast<ANeonAICharacter>(NeonCharacterOwner))
		{
			FilterParams.InjuredFlags = NeonAICharacter->GetInjuredFlags();
		}
		
		// Evaluate CHT to get AnimMontage and playback parameters
		FHitAnimPlaybackParams PlaybackParams;
		UAnimMontage* SelectedMontage = UNeonHitCommon::EvaluateHitAnimationChooser(HitReactionData->HitAnimationChooser, FilterParams, PlaybackParams);
		if (SelectedMontage)
		{
			// CHT succeeded: store selected animation and parameters
			// Learned from VMM_Locomotion: Store result index for network replication
			CurrentHitAnimRecord.HitAnimPlaybackInfo = PlaybackParams;
			CurrentHitAnimRecord.CHTSelectedMontage = SelectedMontage;
			CurrentHitAnimRecord.CHTResultIndex = PlaybackParams.Index;  // Store CHT result index
			CurrentHitAnimRecord.HitAnimLength = SelectedMontage->GetPlayLength() / PlaybackParams.PlayRate;
			CurrentHitAnimRecord.CurrentHitAnimPack = 1;  // Mark as CHT mode
			// UE_LOG(LogNeonHitReaction, Log, TEXT("[CHT] %s Hit animation selected: Montage=%s, PlayRate=%.2f, Section=%s, ServerInclude=%d"),
			// 	*GetOwner()->GetName(), *SelectedMontage->GetName(), PlaybackParams.PlayRate,
			// 	*PlaybackParams.StartSectionName.ToString(), PlaybackParams.IsServerInclude);

#if WITH_EDITOR
			// 屏幕调试信息输出（仅在编辑器运行时，受CVAR控制）
			if (IConsoleVariable* CVar = IConsoleManager::Get().FindConsoleVariable(TEXT("Neon.HitReaction.AnimDebug")))
			{
				if (CVar->GetBool() && GEngine)
				{
					FString DirectionStr = GetHitDirectionDisplayName(FilterParams.HitDirection);
					FString DebugMsg = FString::Printf(TEXT("[受击动画调试] 怪物: %s | 受击方向: %s | 动画名称: %s | 模式: CHT | 骨骼: %s | HitLevel: %s"),
						*GetOwner()->GetName(),
						*DirectionStr,
						*SelectedMontage->GetName(),
						*HitBoneName.ToString(),
						*HitFeedbackInfo.HitLevel);
					GEngine->AddOnScreenDebugMessage(-1, 5.0f, FColor::Cyan, DebugMsg);
				}
			}
#endif
			return true;
		}
	}

	// Legacy system: fallback if CHT is not configured or failed
	auto CalculateHitDirection = [this](FVector HitDirection, float Threshold) -> EHitAnimDirection
		{
			AActor* Owner = GetOwner();
			if (!Owner)
			{
				return EHitAnimDirection::Default;
			}
			// 归一化受击向量
			FVector HitNormal = HitDirection.GetSafeNormal();
			// 向量点乘 Tips:取反之前计算所得的方向指向受击源, 取反之后才是反馈的方向
			float ForwardDot = FVector::DotProduct(-HitNormal, Owner->GetActorForwardVector());
			float RightDot = FVector::DotProduct(-HitNormal, Owner->GetActorRightVector());
			if (ForwardDot > Threshold)
			{
				return EHitAnimDirection::Front;
			}
			else if (ForwardDot < -Threshold)
			{
				return EHitAnimDirection::Back;
			}
			if (RightDot > Threshold)
			{
				return EHitAnimDirection::Right;
			}
			else if (RightDot < -Threshold)
			{
				return EHitAnimDirection::Left;
			}
			return EHitAnimDirection::Default;
		};

	// 计算受击方向
	EHitAnimDirection HitAnimDirection = CalculateHitDirection(HitDirection, Threshold);

	// 获取对应的动画索引
	CurrentHitAnimRecord.ReactionAnimBoneIndex = HitFeedbackInfo.GetProperAnimBoneIndex(HitBoneName);
	if (CurrentHitAnimRecord.ReactionAnimBoneIndex >= 0 && CurrentHitAnimRecord.ReactionAnimBoneIndex < HitFeedbackInfo.HitReactionAnims.Num())
	{
		// 获取能正常匹配的方向
		CurrentHitAnimRecord.HitAnimDirection = HitFeedbackInfo.HitReactionAnims[CurrentHitAnimRecord.ReactionAnimBoneIndex].GetProperHitDirection(HitAnimDirection);

		const FHitReactionAnim& HitReactionAnim = HitFeedbackInfo.HitReactionAnims[CurrentHitAnimRecord.ReactionAnimBoneIndex];
		// 在方向动画列表中进行随机动画播放，按策划需求，这里有一些特殊随机逻辑【随机规则：第一次随机，第二次在上一次没播的受击动作中随机】
		if (!HitReactionAnim.DirectionAnims.Contains(CurrentHitAnimRecord.HitAnimDirection))
		{
			return false;
		}
		const FHitReactionAnimInfo& HitReactionAnimInfo = HitReactionAnim.DirectionAnims[CurrentHitAnimRecord.HitAnimDirection];
		if (HitReactionAnimInfo.HitAnims.Num() == 0)
		{// 未配置当前方向和Default对应的动画资源
			return false;
		}
		else if (HitReactionAnimInfo.HitAnims.Num() == 1)
		{// 就一个动画资源，不需要随机
			CurrentHitAnimRecord.RandomHitAnimIndex = 0;
			CurrentHitAnimRecord.CurrentHitAnimPack = FRepDamageInfo::MakeHitAnimPackImpl(CurrentHitAnimRecord.RandomHitAnimIndex, CurrentHitAnimRecord.HitAnimDirection,
				CurrentHitAnimRecord.ReactionAnimBoneIndex, CurrentHitAnimRecord.HitFeedbackIndex);
		}
		else
		{
			// 取前缀索引到对应的方向配置层
			int32 TmpHitAnimPack = FRepDamageInfo::MakeHitAnimPackImpl(0, CurrentHitAnimRecord.HitAnimDirection,
				CurrentHitAnimRecord.ReactionAnimBoneIndex, CurrentHitAnimRecord.HitFeedbackIndex);

			int32* RandAnimIndexPtr = CurrentHitAnimRecord.CacheHitAnimPacks.Find(TmpHitAnimPack);
			if (RandAnimIndexPtr != nullptr)
			{// 已经有对应的动画播放过，直接取下一个值吧
				*RandAnimIndexPtr = (*RandAnimIndexPtr + 1) % HitReactionAnimInfo.HitAnims.Num();
				CurrentHitAnimRecord.RandomHitAnimIndex = *RandAnimIndexPtr;
			}
			else
			{
				int32 TmpRandAnimIndex = FMath::RandRange(0, HitReactionAnimInfo.HitAnims.Num() - 1);
				CurrentHitAnimRecord.CacheHitAnimPacks.Add(TmpHitAnimPack, TmpRandAnimIndex);
				CurrentHitAnimRecord.RandomHitAnimIndex = TmpRandAnimIndex;
			}
			CurrentHitAnimRecord.CurrentHitAnimPack = FRepDamageInfo::MakeHitAnimPackImpl(CurrentHitAnimRecord.RandomHitAnimIndex, CurrentHitAnimRecord.HitAnimDirection,
				CurrentHitAnimRecord.ReactionAnimBoneIndex, CurrentHitAnimRecord.HitFeedbackIndex);
		}
		UAnimMontage* HitAnimMontage = HitReactionAnimInfo.HitAnims[CurrentHitAnimRecord.RandomHitAnimIndex];
		if (HitAnimMontage)
		{// 确保动画有数据，如果为空没必要同步
			CurrentHitAnimRecord.HitAnimLength = HitAnimMontage->GetPlayLength() * HitReactionAnimInfo.PlayRate;

#if WITH_EDITOR
			// 屏幕调试信息输出（仅在编辑器运行时，受CVAR控制）
			if (IConsoleVariable* CVar = IConsoleManager::Get().FindConsoleVariable(TEXT("Neon.HitReaction.AnimDebug")))
			{
				if (CVar->GetBool() && GEngine)
				{
					FString DirectionStr = GetHitDirectionDisplayName(CurrentHitAnimRecord.HitAnimDirection);
					FString DebugMsg = FString::Printf(TEXT("[受击动画调试] 怪物: %s | 受击方向: %s | 动画名称: %s | 模式: 传统系统 | 骨骼: %s | HitLevel: %s | 随机索引: %d"),
						*GetOwner()->GetName(),
						*DirectionStr,
						*HitAnimMontage->GetName(),
						*HitBoneName.ToString(),
						*HitFeedbackInfo.HitLevel,
						CurrentHitAnimRecord.RandomHitAnimIndex);
					GEngine->AddOnScreenDebugMessage(-1, 5.0f, FColor::Yellow, DebugMsg);
				}
			}
#endif
			return true;
		}
		//return HitFeedbackInfo.HitReactionAnims[CurrentHitAnimRecord.ReactionAnimBoneIndex].IsAnimValid(CurrentHitAnimRecord.HitAnimDirection);
	}

	return false;
}

void UHitReactionComponent::ApplyHitFeedback(const FRepDamageInfo& RepDamageInfo)
{// 处理受击反馈表现
	if (NeonCharacterOwner == nullptr)
		return;

	bool bAnimPlay = false;
	UAnimMontage* HitAnimMontage = nullptr;
	float PlayRate = 1.0f;
	FName StartSectionName = NAME_None;
	bool bServerInclude = false;

	// Try CHT-selected animation first (local calculation)
	if (CurrentHitAnimRecord.CHTSelectedMontage != nullptr)
	{
		HitAnimMontage = CurrentHitAnimRecord.CHTSelectedMontage;
		PlayRate = CurrentHitAnimRecord.HitAnimPlaybackInfo.PlayRate;
		StartSectionName = CurrentHitAnimRecord.HitAnimPlaybackInfo.StartSectionName;
		bServerInclude = CurrentHitAnimRecord.HitAnimPlaybackInfo.IsServerInclude;

		NEON_UE_LOG(GetOwner(), LogNeonHitReaction, Log, TEXT("[DamageReaction-HitFeedback][CHT] %s Playing CHT animation: %s (Rate=%.2f, Section=%s, Server=%d)"),
			*CharacterOwnerName, *HitAnimMontage->GetName(), PlayRate, *StartSectionName.ToString(), bServerInclude);
	}
	// Try CHT data from replicated damage info (network replication)
	else if (RepDamageInfo.IsCHTMode())
	{
		HitAnimMontage = RepDamageInfo.GetCHTMontage();
		PlayRate = RepDamageInfo.GetCHTPlayRate();
		StartSectionName = NAME_None; // StartSectionName不再同步，使用默认值
		bServerInclude = RepDamageInfo.IsCHTServerInclude();
	}
	// Fallback to legacy system
	else
	{
		int32 RandHitAnimIndex = RepDamageInfo.GetRandomAnimIndexFromAnimPack();
		EHitAnimDirection HitAnimDirection = RepDamageInfo.GetHitDirectionFromAnimPack();
		int32 HitReactionAnimBoneIndex = RepDamageInfo.GetAnimBoneIndexFromAnimPack();
		int32 HitLevel = RepDamageInfo.GetHitLevelFromAnimPack();

		// Validate indices before accessing arrays
		if (HitReactionData->HitFeedbackConfigs.Num() > HitLevel)
		{
			const FHitFeedbackInfo& HitFeedbackInfo = HitReactionData->HitFeedbackConfigs[HitLevel];
			if (HitFeedbackInfo.HitReactionAnims.Num() > HitReactionAnimBoneIndex)
			{
				const FHitReactionAnim& HitReactionAnim = HitFeedbackInfo.HitReactionAnims[HitReactionAnimBoneIndex];
				if (HitReactionAnim.DirectionAnims.Contains(HitAnimDirection))
				{
					const FHitReactionAnimInfo& HitReactionAnimInfo = HitReactionAnim.DirectionAnims[HitAnimDirection];
					if (HitReactionAnimInfo.HitAnims.Num() > RandHitAnimIndex && HitReactionAnimInfo.PlayRate > 0.f)
					{
						HitAnimMontage = HitReactionAnimInfo.HitAnims[RandHitAnimIndex];
						PlayRate = HitReactionAnimInfo.PlayRate;
						StartSectionName = HitReactionAnimInfo.StartSectionName;
						bServerInclude = HitReactionAnimInfo.IsServerInclude;

						NEON_UE_LOG(GetOwner(), LogNeonHitReaction, Log, TEXT("[DamageReaction-HitFeedback][Legacy] %s Playing legacy animation: %s (Rate=%.2f, Section=%s, Server=%d)"),
							*CharacterOwnerName, *HitAnimMontage->GetName(), PlayRate, *StartSectionName.ToString(), bServerInclude);
					}
				}
			}
		}
	}

	// 播放动画蒙太奇
	if (HitAnimMontage != nullptr)
	{
		if ((bServerInclude && GetNetMode() == ENetMode::NM_DedicatedServer) || GetNetMode() != ENetMode::NM_DedicatedServer)
		{
			float PlayResult = NeonCharacterOwner->PlayAnimMontage(HitAnimMontage, PlayRate, StartSectionName);
			// 播放委托，此时触发受击动画
			OnHitAnimPlayed.Broadcast(FHitAnimPlayedInfo(RepDamageInfo.GetHitLevelFromAnimPack()));
			bAnimPlay = true;
			if (PlayResult > 0.f && GetOwnerRole() == ENetRole::ROLE_Authority && RootMeshComponent)
			{// 前面已经有时长判断了，这里不需要再监听动画结束事件
				if (UAnimInstance* AnimInstance = RootMeshComponent->GetAnimInstance())
				{
					// TODO: 等待VMM蒙太奇互斥表完成后，移除该逻辑
					if (ANeonAICharacter* NeonAICharacter = Cast<ANeonAICharacter>(NeonCharacterOwner))
					{
						// 提取受击等级配置
						const int32 HitLevel = RepDamageInfo.GetHitLevelFromAnimPack();
						FString HitLevelStr;
						if (HitReactionData->HitFeedbackConfigs.IsValidIndex(HitLevel))
						{
							const FHitFeedbackInfo& HitFeedbackInfo = HitReactionData->HitFeedbackConfigs[HitLevel];
							HitLevelStr = HitFeedbackInfo.HitLevel;
						}
						NeonAICharacter->OnHitAnimStart(HitLevelStr);

						// 临时逻辑，处理AI受击与转身动画播放之间的互斥关系
						MontageEndedDelegate.BindLambda([this](UAnimMontage* Montage, bool bInterrupted)
							{
								if (ANeonAICharacter* NeonAICharacter = Cast<ANeonAICharacter>(NeonCharacterOwner))
								{
									NeonAICharacter->OnHitAnimEnd();
								}
							});
						AnimInstance->Montage_SetEndDelegate(MontageEndedDelegate, HitAnimMontage);
					}
				}
			}
		}
	}

	NEON_UE_LOG(GetOwner(), LogNeonHitReaction, Log, TEXT("[DamageReaction-HitFeedback] %s ApplyHitFeedback bAnimPlay:%d RandHitAnimIndex:%d HitAnimDirection:%d HitReactionAnimBoneIndex:%d HitLevel:%d"),
		*CharacterOwnerName, bAnimPlay, RepDamageInfo.GetRandomAnimIndexFromAnimPack(), RepDamageInfo.GetHitDirectionFromAnimPack(), RepDamageInfo.GetAnimBoneIndexFromAnimPack(), RepDamageInfo.GetHitLevelFromAnimPack());
}
#pragma endregion

#pragma region BoneDismember
bool UHitReactionComponent::InitBoneDismemberData()
{
	CacheBrokenBones.Reset();
	CacheDismemberBonesEveryDamage.Reset();
	return true;
}

void UHitReactionComponent::ResetBoneDismemberData()
{
	CacheBrokenBones.Reset();
	CacheDismemberBonesEveryDamage.Reset();
}

void UHitReactionComponent::HideBoneFromAnimNotify(const FName& HideBoneName, const TArray<FMaterialMaskConfigInfo>& MaterialMaskConfigInfos)
{
	CacheBrokenBones.Add(HideBoneName);
	OnBodyPartDismember.Broadcast(HideBoneName, FGameplayTag());

	UNeonHitCommon::ApplyMaterialMaskIDChange(MaterialMaskConfigInfos, MaterialMaskMap);
#if HIT_WITH_NEW_PLAN == 0
	if(FBodyPartRuntimeInfo* pBodyPartRuntimeInfo = BodyPartRuntimeInfos.FindByKey(HideBoneName))
	{
		pBodyPartRuntimeInfo->AlreadyDestoried = true;
	}
#endif
}

void UHitReactionComponent::UnHideBoneFromAnimNotify(const FName& HideBoneName)
{
	CacheBrokenBones.Remove(HideBoneName);
}

void UHitReactionComponent::ApplyBodyPartDismembered(const FRepDamageInfo& RepDamageInfo, const TArray<int32>& TmpDismemberedBones)
{// 处理断肢表现逻辑
	if (RootMeshComponent == nullptr || NeonCharacterOwner == nullptr || HitReactionData == nullptr)
	{
		return;
	}
	FString TmpDismemberedBonesStr;
	for (int32 DismemberedBoneIndex : TmpDismemberedBones)
	{
		// 这里检验一下是否有预置断肢模型，确保有再执行断肢表现效果
		if (BodyPartRuntimeInfos.Num() > DismemberedBoneIndex)
		{
			//const FName& BoneName = BodyPartRuntimeInfos[DismemberedBoneIndex].SocketName;
			const FName& BoneName = BodyPartRuntimeInfos[DismemberedBoneIndex].GetActualDismemberBone(HitReactionData);
			const FBodyPartHitInfo* pBodyPartHitInfo = BodyPartRuntimeInfos[DismemberedBoneIndex].GetBodyPartHitInfo(HitReactionData);

			if (pBodyPartHitInfo == nullptr || CacheBrokenBones.Contains(BoneName))
				continue;

			//if (pBodyPartHitInfo->DismemberPartInfo.DismemberedEventTag.IsValid())
			{
				OnBodyPartDismember.Broadcast(BoneName, pBodyPartHitInfo->DismemberPartInfo.DismemberedEventTag);
			}
			TmpDismemberedBonesStr += FString::Printf(TEXT("%s "), *BoneName.ToString());
			if (GetNetMode() == ENetMode::NM_DedicatedServer)
			{// 服务器端隐藏对应骨骼
				RootMeshComponent->HideBoneByName(BoneName, EPhysBodyOp::PBO_Term);
				RootMeshComponent->BreakConstraint(FVector(0), FVector(0), BoneName);
				CacheBrokenBones.Add(BoneName);
			}
			else
			{// 在客户端生成断肢Actor并播放断肢特效
				const FVector& SocketLocation = RootMeshComponent->GetSocketLocation(BoneName);
				const FVector& HitDirection = (SocketLocation - RepDamageInfo.GetDamageOrigin()).GetSafeNormal(0.01f);
				UNeonHitCommon::BodyPartDismemberImpl(GetWorld(), RootMeshComponent, HitReactionData, BoneName, HitDirection, RepDamageInfo.GetHitImpulse(), CacheBrokenBones);
				const FName& ParenrBoneName = RootMeshComponent->GetParentBone(BoneName);
				if (pBodyPartHitInfo->DismemberPartInfo.bShouldReplaceSeveredLimbMaterial)
				{
					//UNeonHitCommon::ApplyMaterialReplaceForLimb(HitReactionData, RootMeshComponent, RootMeshComponent->GetParentBone(BoneName), BodyPartRuntimeInfos);

					for (const auto& [MaterialSlotName, ReplaceMeshMaterial] : pBodyPartHitInfo->DismemberPartInfo.ReplaceMeshMaterials)
					{// 根据材质插槽名替换材质
						RootMeshComponent->SetMaterialByName(MaterialSlotName, ReplaceMeshMaterial);
					}

					if (pBodyPartHitInfo->DismemberPartInfo.bPlayBloodDripping)
					{
						const FVector& BloodDrippingLocation = RootMeshComponent->GetSocketLocation(BoneName);
						const FVector& BloodDirection = UKismetMathLibrary::GetDirectionUnitVector(RootMeshComponent->GetSocketLocation(RootMeshComponent->GetParentBone(ParenrBoneName)), RootMeshComponent->GetSocketLocation(BoneName));
						BodyPartRuntimeInfos[DismemberedBoneIndex].PlayTargetTypeEffect(GetOwner(), HitReactionData, EHitReactionEffectType::BloodDrippingAfterBodyDismember, RootMeshComponent, ParenrBoneName, EAttachLocation::KeepWorldPosition, BloodDrippingLocation, BloodDirection.Rotation());
					}
				}
				else
				{
					BodyPartRuntimeInfos[DismemberedBoneIndex].PlayTargetTypeEffect(GetOwner(), HitReactionData, EHitReactionEffectType::BodyDismember, SocketLocation, FRotator(FMath::RandRange(-180.0f, 180.0f), FMath::RandRange(-180.0f, 180.0f), FMath::RandRange(-180.0f, 180.0f)));
					BodyPartRuntimeInfos[DismemberedBoneIndex].PlayTargetTypeSound(GetOwner(), HitReactionData, GetOwner(), EHitReactionSoundType::BodyDismember);
				}

				if (pBodyPartHitInfo->DismemberPartInfo.DismemberedEventTag.IsValid())
				{// 服务器端已经在ReceiveDamage里面单独处理过了，这里只在客户端处理
					CacheDismemberBonesEveryDamage.FindOrAdd(BoneName) = pBodyPartHitInfo->DismemberPartInfo.DismemberedEventTag;
				}
				// 美术新方案接入，处理材质MaskID相关替换
				UNeonHitCommon::ApplyMaterialMaskIDChange(pBodyPartHitInfo->DismemberPartInfo.MaterialMaskConfigInfos, MaterialMaskMap);
			}
		}
	}
	if (!TmpDismemberedBonesStr.IsEmpty())
	{
		NEON_UE_LOG(GetOwner(), LogNeonHitReaction, Log, TEXT("[DamageReaction-Dismember] %s Role %d, ApplyBodyPartDismembered TmpDismemberedBonesStr:%s"),
			*CharacterOwnerName, GetOwnerRole(), *TmpDismemberedBonesStr);
	}
}

void UHitReactionComponent::HandleLimbDismembermentDamage(float RemainingHP, FNeonDamageResult& DamageResult)
{
	if (ANeonAICharacter* AICharacter = Cast<ANeonAICharacter>(NeonCharacterOwner))
	{
		for (const auto& Pair : CacheDismemberBonesEveryDamage)
		{
			const FName& BoneName = Pair.Key;           // 获取骨骼名称（FName）
			const FGameplayTag& DamageTag = Pair.Value; // 获取对应的伤害标签（FGameplayTag）

			if (DamageTag.IsValid() && AICharacter->ReceiveInjuredTag(DamageTag))
			{
				DamageResult.ActualDamage = FMath::Max(RemainingHP, DamageResult.ActualDamage);
				DamageResult.bWasFatal = true;

				NEON_UE_LOG(GetOwner(), LogNeonHitReaction, Log, TEXT("[DamageCalculation-Dismember] %s HandleLimbDismembermentDamage Enter"), *CharacterOwnerName);
				break;
			}
		}
		CacheDismemberBonesEveryDamage.Reset();
	}
}

#pragma endregion

#pragma region BoneDestory

bool UHitReactionComponent::InitBoneDestoryData()
{
	CacheDestoriedBodyPartEveryDamage.Reset();
	return true;
}

void UHitReactionComponent::ResetBoneDestoryData()
{
	CacheDestoriedBodyPartEveryDamage.Reset();
}

void UHitReactionComponent::ApplyBodyPartDestoried(const FRepDamageInfo& RepDamageInfo, const TArray<int32>& TmpDestorieBones)
{
	if (RootMeshComponent == nullptr || HitReactionData == nullptr)
		return;

	for (int32 DestoriedBoneIndex : TmpDestorieBones)
	{
		UNeonHitCommon::BodyPartDestoriedImpl(GetWorld(), RootMeshComponent, HitReactionData, BodyPartRuntimeInfos, DestoriedBoneIndex, RepDamageInfo.GetHitLocation(), CacheBrokenBones, MaterialMaskMap);
	}
}

void UHitReactionComponent::HandleBodyPartDestoriedDamage(float RemainingHP, FNeonDamageResult& DamageResult)
{
	if (ANeonAICharacter* AICharacter = Cast<ANeonAICharacter>(NeonCharacterOwner))
	{
		for (const auto& Pair : CacheDestoriedBodyPartEveryDamage)
		{
			const FName& BodyPartName = Pair.Key;                  // 获取部位名称（FName）
			const FGameplayTag& BodyPartDestoriedTag = Pair.Value; // 获取对应的伤害标签（FGameplayTag）

			if (BodyPartDestoriedTag.IsValid() && AICharacter->ReceiveDestoriedBodyPartTag(BodyPartDestoriedTag))
			{
				DamageResult.ActualDamage = FMath::Max(RemainingHP, DamageResult.ActualDamage);
				DamageResult.bWasFatal = true;

				NEON_UE_LOG(GetOwner(), LogNeonHitReaction, Log, TEXT("[DamageCalculation-Destoried] %s HandleBodyPartDestoriedDamage Enter"), *CharacterOwnerName);
				break;
			}
		}
		CacheDestoriedBodyPartEveryDamage.Reset();
	}
}

#pragma endregion

#pragma region SpecialDeath
bool UHitReactionComponent::InitSpecialDeathData()
{
	SpecialDeathEffectExecuted = false;
	return true;
}

void UHitReactionComponent::BlockDeathAppearance()
{
	if (ANeonAICharacter* AICharacter = Cast<ANeonAICharacter>(NeonCharacterOwner))
	{
		AICharacter->OnDeathStarted(GetOwner());
		AICharacter->OnDeathFinished(GetOwner());
	}
}

void UHitReactionComponent::ApplySpecialDeathEffect(EHitReactionEffectType InSpecialDeathEffectType)
{// 处理特殊死亡表现
	if (HitReactionData == nullptr || NeonCharacterOwner == nullptr)
	{
		NEON_UE_LOG(NeonCharacterOwner, LogNeonHitReaction, Error, TEXT("[DamageReaction-SpecialDeath] ApplySpecialDeathEffect Error, HitReactionData or NeonCharacterOwner is null!"));
		return;
	}
	if (SpecialDeathEffectExecuted)
	{
		NEON_UE_LOG(NeonCharacterOwner, LogNeonHitReaction, Error, TEXT("[DamageReaction-SpecialDeath] %s ApplySpecialDeathEffect Error, SpecialDeathEffectExecuted is true!"), *CharacterOwnerName);
		return;
	}

	if (HitReactionData->GlobalDefaultInfo.bEnableSpecialDeathEffect)
	{
		if (ANeonAICharacter* AICharacter = Cast<ANeonAICharacter>(NeonCharacterOwner))
		{// AI调用对应的接口去消失
			AICharacter->OnDeathStarted(GetOwner());
			AICharacter->OnDeathFinished(GetOwner());
		}
		else
		{
			NeonCharacterOwner->SetHidden(true);
			if (GetOwnerRole() == ENetRole::ROLE_Authority)
			{
				NeonCharacterOwner->SetLifeSpan(0.2f);
			}
		}
		if (UNeonBlueprintFunctionLibrary::IsClientOrStandalone(GetWorld()) && InSpecialDeathEffectType != EHitReactionEffectType::Max)
		{
			if (FHitReactionEffectInfo* pHitReactionEffectInfo = HitReactionData->GlobalDefaultInfo.DefaultHitEffects.HitReactionEffectInfos.FindByKey(InSpecialDeathEffectType))
			{
				// 这里需要使用Mesh的位置，以免误差相差太大
				const FVector& TmpLocation = RootMeshComponent ? RootMeshComponent->GetComponentLocation() : NeonCharacterOwner->GetActorLocation();
				UNeonHitCommon::PlayEffectAtLocation(GetWorld(), *pHitReactionEffectInfo, TmpLocation, FRotator::ZeroRotator);
			}
			else if (FHitReactionEffectInfo* DefaultEffectInfo = HitReactionData->GlobalDefaultInfo.DefaultHitEffects.HitReactionEffectInfos.FindByKey(EHitReactionEffectType::DeathExplode))
			{
				// 这里需要使用Mesh的位置，以免误差相差太大
				const FVector& MeshLocation = RootMeshComponent ? RootMeshComponent->GetComponentLocation() : NeonCharacterOwner->GetActorLocation();
				UNeonHitCommon::PlayEffectAtLocation(GetWorld(), *DefaultEffectInfo, MeshLocation, FRotator::ZeroRotator);
			}
		}
		NEON_UE_LOG(NeonCharacterOwner, LogNeonHitReaction, Log, TEXT("[DamageReaction-SpecialDeath] %s ApplySpecialDeathEffect Executed, SpecialDeathEffectType: %s"), *CharacterOwnerName, *UEnum::GetValueAsString(InSpecialDeathEffectType));
		SpecialDeathEffectExecuted = true;
	}
	else
	{
		NEON_UE_LOG(NeonCharacterOwner, LogNeonHitReaction, Log, TEXT("[DamageReaction-SpecialDeath] %s ApplySpecialDeathEffect Enter but not Executed, GlobalDefaultInfo.bEnableSpecialDeathEffect is false"), *CharacterOwnerName);
	}
}

#pragma endregion 

#pragma region Death

bool UHitReactionComponent::InitDeathData()
{
	ApplyDeathExecuted = false;
	if(DeathRagdollRuntimeInfo == nullptr)
		DeathRagdollRuntimeInfo = NewObject<UDeathRagdollRuntimeInfo>(GetOwner());
	if(DeathRagdollRuntimeInfo)
	{
		DeathRagdollRuntimeInfo->Initialize();
	}
	return true;
}

void UHitReactionComponent::ResetDeathData()
{
	if(DeathRagdollRuntimeInfo)
	{
		DeathRagdollRuntimeInfo->Reset();
	}
	DeathMontageEndedDelegate.Unbind();
	DeathMontageBlendingOutDelegate.Unbind();
	// 清理Tick状态
	TickState.Reset();
	SpawnedDoppelgangerPart = nullptr;
}

void UHitReactionComponent::OnRep_ReplicatedDeadInfo()
{// todo 临时兜底逻辑，避免NetCull之后，怪物无法正常死亡
#if HIT_WITH_NEW_PLAN == 0
	if (NeonCharacterOwner == nullptr)
		NeonCharacterOwner = Cast<ANeonCharacterBase>(GetOwner());
	ANeonAICharacter* NeonAICharacter = Cast<ANeonAICharacter>(NeonCharacterOwner);
	if (NeonAICharacter == nullptr || GetWorld() == nullptr)
		return;
	if (!NeonCharacterOwner->IsAlive())
		return;
	AGameStateBase* GameState = GetWorld()->GetGameState();
	if (GameState == nullptr)
		return;
	if (ReplicatedDeadInfo.IsDead && ReplicatedDeadInfo.ServerTime > 0.f)
	{
		float CurrentServerTime = GameState->GetServerWorldTimeSeconds();
		if (CurrentServerTime - ReplicatedDeadInfo.ServerTime > 1.0f)
		{// 处理怪物死亡
			if (HitReactionData == nullptr)
			{
				const UNeonAIConfigAsset* NeonAIConfigAsset = NeonAICharacter->GetAIConfigAsset();
				if (NeonAIConfigAsset)
				{
					HitReactionData = NeonAIConfigAsset->HitReactionConfig;
				}
			}
			if (!IsInitialized)
				InitNeonHitComp();
			UE_LOG(LogNeonHitReaction, Log, TEXT("[DamageCalculation] OnRep_ReplicatedDeadInfo ApplyDeathReaction CurrentServerTime:%.2f, ReplicatedServerTime:%.2f"), CurrentServerTime, ReplicatedDeadInfo.ServerTime);
			FRepDamageInfo RepDamageInfo;
			ApplyDeathReaction();
		}
	}
#endif
}

void UHitReactionComponent::ApplyDeathReaction(const FGameplayTag& GameplayTag/* = FGameplayTag::EmptyTag*/, AActor* DamageInstigator/* = nullptr*/,
	const FVector& HitDirection/*= FVector::ZeroVector*/, float HitImpulse /*= 0.0f*/, const FName& HitBoneName/* = FName("None")*/)
{
	if (HitReactionData == nullptr || RootMeshComponent == nullptr || NeonCharacterOwner == nullptr || DeathRagdollRuntimeInfo == nullptr)
	{
		NEON_UE_LOG(NeonCharacterOwner, LogNeonHitReaction, Error, TEXT("[DamageReaction-Death] ApplyDeathReaction Error, HitReactionData or RootMeshComponent or NeonCharacterOwner or DeathRagdollRuntimeInfo is null!"));
		return;
	}
	if (ApplyDeathExecuted)
	{
		NEON_UE_LOG(NeonCharacterOwner, LogNeonHitReaction, Error, TEXT("[DamageReaction-Death] ApplyDeathReaction Error, ApplyDeathExecuted is true!"));
		return;
	}

	// 先初始化相关必要参数
	const FDeathRagdollInfo& DeathRagdollInfo = HitReactionData->DeathRagdollInfo;
	DeathRagdollRuntimeInfo->HitBoneName = HitBoneName;
	DeathRagdollRuntimeInfo->DamageInstigator = DamageInstigator;
	DeathRagdollRuntimeInfo->Owner = GetOwner();
	DeathRagdollRuntimeInfo->OwnerName = GetOwner() ? GetOwner()->GetName() : TEXT("None");
	DeathRagdollRuntimeInfo->HitReactionData = HitReactionData;
	DeathRagdollRuntimeInfo->HitReactionComponent = this;
	DeathRagdollRuntimeInfo->InputHitDirection = HitDirection;
	DeathRagdollRuntimeInfo->InputImpulseValue = HitImpulse;
	DeathRagdollRuntimeInfo->RootMeshComponent = RootMeshComponent;
	if (UCharacterMovementComponent* CharacterMovement = Cast<UCharacterMovementComponent>(NeonCharacterOwner->GetCharacterMovement()))
	{
		DeathRagdollRuntimeInfo->VelocityWhenDead = CharacterMovement->GetLastUpdateVelocity();
	}
	else
	{
		DeathRagdollRuntimeInfo->VelocityWhenDead = FVector::ZeroVector;
	}
	// 存储缓存信息
	DeathRagdollRuntimeInfo->MeshDefaultCollisionProfileName = MeshDefaultCollisionProfileName;
	DeathRagdollRuntimeInfo->CachedMeshCollisionEnabled = CachedMeshCollisionEnabled;
	DeathRagdollRuntimeInfo->CachedMeshRelativeTransform = CachedMeshRelativeTransform;

	
	// 选择死亡动画（在需要时直接从 DeathRagdollRuntimeInfo 获取，不再使用网络复制）
	UAnimMontage* SelectedDeathAnim = DeathRagdollRuntimeInfo ? DeathRagdollRuntimeInfo->SelectDeathAnimation() : nullptr;

	NEON_UE_LOG(NeonCharacterOwner, LogNeonHitReaction, Log, TEXT("[DamageReaction-Death] %s DamageTag:%s, DamageInstigator:%s, HitDirection:%s HitImpulse:%.3f, HitBoneName:%s, bShouldSpawnDoppelganger:%d, SelectedDeathAnim:%s"),
		*CharacterOwnerName, *GameplayTag.ToString(), IsValid(DamageInstigator) ? *DamageInstigator->GetName() : TEXT("None"),
		*HitDirection.ToCompactString(), HitImpulse, *HitBoneName.ToString(), DeathRagdollInfo.bShouldSpawnDoppelganger,
		SelectedDeathAnim ? *SelectedDeathAnim->GetName() : TEXT("None"));

	if (DeathRagdollInfo.bShouldSpawnDoppelganger)
	{// 用替身方案做代替
		SpawnDoppelgangerDeath();
	}
	else
	{// 用之前的主体死亡暂停方案
		ApplyMainBodyDeath();

	}
	ApplyDeathExecuted = true;

	// 注册到尸体管理子系统（仅AI角色）
	if (ANeonAICharacter* AICharacter = Cast<ANeonAICharacter>(NeonCharacterOwner))
	{
		if (UWorld* World = GetWorld())
		{
			if (UNeonAICorpseManagerSubsystem* CorpseManager = UNeonAICorpseManagerSubsystem::Get(World))
			{
				CorpseManager->RegisterCorpse(NeonCharacterOwner, this);
			}
		}
	}
}

void UHitReactionComponent::ApplyMainBodyDeath()
{
	if (HitReactionData == nullptr || NeonCharacterOwner == nullptr)
	{
		NEON_UE_LOG(NeonCharacterOwner, LogNeonHitReaction, Error, TEXT("[DamageReaction-Death] ApplyMainBodyDeath failed! HitReactionData or NeonCharacterOwner is null!"));
		return;
	}
	if (DeathRagdollRuntimeInfo == nullptr)
	{
		NEON_UE_LOG(NeonCharacterOwner, LogNeonHitReaction, Error, TEXT("[DamageReaction-Death] %s ApplyMainBodyDeath failed! DeathRagdollRuntimeInfo is null!"), *CharacterOwnerName);
		return;
	}

	ANeonAICharacter* AICharacter = Cast<ANeonAICharacter>(NeonCharacterOwner);
	if (AICharacter == nullptr)
	{// 暂时只考虑AI，角色的死亡逻辑在其他地方有处理，后续如果需要整合再放进来
		NEON_UE_LOG(NeonCharacterOwner, LogNeonHitReaction, Error, TEXT("[DamageReaction-Death] %s ApplyMainBodyDeath failed! is not ANeonAICharacter!"), *CharacterOwnerName);
		return;
	}
	const FDeathRagdollInfo& DeathRagdollInfo = HitReactionData->DeathRagdollInfo;
	NEON_UE_LOG(NeonCharacterOwner, LogNeonHitReaction, Verbose, TEXT("[DamageReaction-Death] %s ApplyMainBodyDeath Enter"), *CharacterOwnerName);
	
	// 根据溶解配置动态计算死亡倒计时时长（使用已保存的动画）
	const float CalculatedDeathCountdownDuration = CalculateDeathCountdownDuration(DeathRagdollInfo);
	AICharacter->OnDeathStarted(GetOwner(), CalculatedDeathCountdownDuration);
	
#if WITH_EDITOR
	// 屏幕调试信息输出（仅在编辑器运行时）
	if (IConsoleVariable* CVar = IConsoleManager::Get().FindConsoleVariable(TEXT("Neo.CorpseDebug.Dissolve")))
	{
		if (CVar->GetBool() && GEngine)
		{
			const FString ConfigTableName = HitReactionData ? HitReactionData->GetName() : TEXT("None");
			const FDeathDissolveInfo& DissolveInfo = DeathRagdollInfo.DissolveInfo;
			const FString DissolveStatus = DissolveInfo.bEnableDissolveEffect ? TEXT("Enabled") : TEXT("Disabled");
			const FString AnimTiming = DissolveInfo.bDissolveOnAnimationEnd ? TEXT("After Anim") : TEXT("Before Anim");
			// 使用计算出的溶解时长
			float DissolveDuration = DeathRagdollRuntimeInfo ? DeathRagdollRuntimeInfo->GetCalculatedDissolveDuration() : 0.0f;
			const FString DebugMsg = FString::Printf(TEXT("[MainBody Death] Object: %s | Config: %s | Dissolve: %s | Timing: %s | Duration: %.2fs | Countdown: %.2fs"),
				*NeonCharacterOwner->GetName(), *ConfigTableName, *DissolveStatus, *AnimTiming, DissolveDuration, CalculatedDeathCountdownDuration);
			GEngine->AddOnScreenDebugMessage(-1, 10.0f, FColor::Cyan, DebugMsg);
		}
	}
#endif
	
	//if (GetNetMode() != ENetMode::NM_Client)
	//{// 死亡控制，一定时间后销毁自己
	//	AICharacter->GetWorldTimerManager().SetTimer(TimerHandle_DestroyActor, this, &UHitReactionComponent::KillSelf, DeathRagdollInfo.MainBodyDelayDestoryTime, false);
	//}

	if (GetNetMode() != ENetMode::NM_DedicatedServer)
	{// 进行死亡表现
		DeathRagdollRuntimeInfo->ApplyDeath();
	}
	else
	{// 服务器端关闭mesh碰撞
		RootMeshComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		RootMeshComponent->SetCollisionResponseToAllChannels(ECR_Ignore);
	}
}

void UHitReactionComponent::SpawnDoppelgangerDeath()
{
	UWorld* World = GetWorld();
	if (World == nullptr || HitReactionData == nullptr || NeonCharacterOwner == nullptr || RootMeshComponent == nullptr)
	{
		NEON_UE_LOG(NeonCharacterOwner, LogNeonHitReaction, Error, TEXT("[DamageReaction-Death] ApplyMainBodyDeath failed! World or HitReactionData or NeonCharacterOwner or RootMeshComponent is null!"));
		return;
	}
	ANeonAICharacter* AICharacter = Cast<ANeonAICharacter>(NeonCharacterOwner);
	if (AICharacter == nullptr)
	{// 暂时只考虑AI，角色的死亡逻辑在其他地方有处理，后续如果需要整合再放进来
		NEON_UE_LOG(NeonCharacterOwner, LogNeonHitReaction, Error, TEXT("[DamageReaction-Death] ApplyMainBodyDeath failed! %s is not ANeonAICharacter!"), *CharacterOwnerName);
		return;
	}
	if (HitReactionData->DismemberPartClass == nullptr)
	{
		ApplyMainBodyDeath(); // 用主体死亡模式做一个兜底保护
		NEON_UE_LOG(NeonCharacterOwner, LogNeonHitReaction, Error, TEXT("[DamageReaction-Death] %s SpawnDoppelgangerDeath failed! HitReactionData->DismemberPartClass is null"), *CharacterOwnerName);
	}
	const FDeathRagdollInfo& DeathRagdollInfo = HitReactionData->DeathRagdollInfo;
	
	// 根据溶解配置动态计算死亡倒计时时长（使用已保存的动画）
	const float CalculatedDeathCountdownDuration = CalculateDeathCountdownDuration(DeathRagdollInfo);
	const float DeathStartTime = World->GetTimeSeconds();
	AICharacter->OnDeathStarted(GetOwner(), CalculatedDeathCountdownDuration);

	// OnDeathStarted 内可能已调用 SetDeathCountdownDurationOverride，在此取最终有效时长供替身使用
	float EffectiveDeathCountdownDuration = CalculatedDeathCountdownDuration;
	if (AICharacter->GetDeathCountdownOverride() > 0.0f)
	{
		if (AICharacter->GetDeathCountdownFullOverride())
		{
			EffectiveDeathCountdownDuration = AICharacter->GetDeathCountdownOverride();
		}
		else
		{
			EffectiveDeathCountdownDuration = FMath::Max(AICharacter->GetDeathCountdownOverride(), CalculatedDeathCountdownDuration);
		}
	}
	
	if (GetNetMode() != ENetMode::NM_Client)
	{// 死亡控制，一定时间后销毁自己
		// 使用 Tick 替代定时器
		if (World && DeathRagdollInfo.ServerDelayDestoryTime > 0.0f)
		{
			TickState.SetDestroyDelay(World->GetTimeSeconds(), DeathRagdollInfo.ServerDelayDestoryTime);
		}
	}
	if (GetNetMode() != ENetMode::NM_DedicatedServer)
	{// 生成替身
		AICharacter->SetHiddenByPriority(ENeonAIVisibilityPriority::Dead);
		const FTransform& ActorSpawnTransfrom = RootMeshComponent->GetComponentTransform();
		FActorSpawnParameters SpawnParameters;
		ANeonDismemberPart* NeonDismemberPart = World->SpawnActorDeferred<ANeonDismemberPart>(HitReactionData->DismemberPartClass, ActorSpawnTransfrom, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
		if (NeonDismemberPart)
		{
			TArray<FName> IncludedBones = RootMeshComponent->GetAllSocketNames();
			NeonDismemberPart->ApplyMainBodyDismember(HitReactionData, RootMeshComponent, BodyPartRuntimeInfos, CacheBrokenBones, DeathRagdollRuntimeInfo, DeathStartTime, EffectiveDeathCountdownDuration);
			NeonDismemberPart->FinishSpawning(ActorSpawnTransfrom);

			// 若 OnDeathStarted 回调中设置了覆盖，EffectiveDeathCountdownDuration 已含覆盖值；此处再按 AI 当前覆盖补一次，确保替身与 AI 一致
			if (AICharacter->GetDeathCountdownOverride() > 0.0f)
			{
				NeonDismemberPart->ApplyOwnerDeathCountdownOverride(AICharacter->GetDeathCountdownOverride(), AICharacter->GetDeathCountdownFullOverride());
			}

			// 记录生成的替身对象（使用弱引用防止内存泄漏）
			SpawnedDoppelgangerPart = NeonDismemberPart;
		}
	}
	NEON_UE_LOG(NeonCharacterOwner, LogNeonHitReaction, Verbose, TEXT("[DamageReaction-Death] %s SpawnDoppelgangerDeath Enter"), *CharacterOwnerName);
}

void UHitReactionComponent::HandleDeathAnimNotify()
{
	if (HitReactionData == nullptr || NeonCharacterOwner == nullptr)
	{
		NEON_UE_LOG(GetOwner(), LogNeonHitReaction, Error, TEXT("[DamageReaction-Death] HandleDeathAnimNotify failed! HitReactionData or NeonCharacterOwner is null!"));
		return;
	}

	if (UNeonHitCommon::IsDeathRagdollEnable())
	{
		//EnterRagdoll();
		if (GetNetMode() != ENetMode::NM_DedicatedServer && DeathRagdollRuntimeInfo)
		{// 进行死亡表现
			DeathRagdollRuntimeInfo->EnterRagdoll(false);

			NEON_UE_LOG(GetOwner(), LogNeonHitReaction, Log, TEXT("[DamageReaction-Death] %s HandleDeathAnimNotify Enter Anim->Ragdoll"), *CharacterOwnerName);
		}
	}
}

void UHitReactionComponent::KillSelf()
{
	if (NeonCharacterOwner == nullptr)
		return;
	if (ANeonAICharacter* AICharacter = Cast<ANeonAICharacter>(NeonCharacterOwner))
	{
		AICharacter->OnDeathFinished(GetOwner());
	}
	else
	{// 一般不会走到这里
		NeonCharacterOwner->SetLifeSpan(0.1f);
	}
	NEON_UE_LOG(GetOwner(), LogNeonHitReaction, Log, TEXT("[DamageCalculation] %s KillSelf Executed"), *CharacterOwnerName);
}

#pragma endregion 

#pragma region [ActorPool]

void UHitReactionComponent::ResetHitRuntimeStateForPooling()
{
#if HIT_WITH_NEW_PLAN == 0
	// 清理受击动画/反馈计时与记录，防止旧数据影响下一次出池
	HitLevelRecords.Reset();
	HitValRecords.Reset();
	HitFeedbackHistory.Reset();
	CurrentHitAnimRecord = FHitAnimRecord();
	LastHitTime = 0.0;
	MaxHitWindowTime = 0.0f;

	// 清理断肢/部位破坏缓存，避免残留骨骼状态
	CacheBrokenBones.Reset();
	CacheDismemberBonesEveryDamage.Reset();

	// 清空死亡标志，确保不会继承死亡表现状态
	ApplyDeathExecuted = false;
	SpecialDeathEffectExecuted = false;

	// 清理替身对象引用（使用弱引用，这里只需要清空即可，不会影响GC）
	SpawnedDoppelgangerPart.Reset();
#else
	ResetPublicEvent();
	ResetHitFeedbackData();
	ResetBoneDismemberData();
	ResetBoneDestoryData();
	ResetDeathData();
	IsInitialized = false;
#endif
}

void UHitReactionComponent::AfterInitBodyPartRuntimeInfo()
{
	float LevelModifierHealthMultiplier = GetLevelModifierHealthMultiplier();
	for (int Index = 0; Index < BodyPartRuntimeInfos.Num(); ++Index)
	{
		BodyPartRuntimeInfos[Index].CurrentHealth *= LevelModifierHealthMultiplier;
		BodyPartRuntimeInfos[Index].MaxHealth = BodyPartRuntimeInfos[Index].CurrentHealth;
	}
}

void UHitReactionComponent::PrepareForGame(const ENeonPoolingRequestType PoolingRequestType)
{
	SetComponentTickEnabled(true);
	if (PoolingRequestType == ENeonPoolingRequestType::Authority)
	{
#if HIT_WITH_NEW_PLAN == 0
		// 统一清理运行时缓存，保证重新出池后状态干净
		ResetHitRuntimeStateForPooling();
		// 更新部位血量与材质
		const FReferenceSkeleton& RefSkeleton = SkeletalMesh->GetRefSkeleton();
		TArray<FName> AllBoneNames = RefSkeleton.GetRawRefBoneNames();

		UNeonHitCommon::InitBodyPartRuntimeInfo(HitReactionData, AllBoneNames, BodyPartRuntimeInfos);
		AfterInitBodyPartRuntimeInfo();
		UNeonHitCommon::InitBodyPartMaterial(HitReactionData, RootMeshComponent, BodyPartRuntimeInfos);
#else
		Initialize();
#endif
	}
}

void UHitReactionComponent::PrepareForPooling(const ENeonPoolingRequestType PoolingRequestType)
{
	if (PoolingRequestType == ENeonPoolingRequestType::Authority)
	{
		if (RootMeshComponent)
		{
			// 清理贴花
			TArray<USceneComponent*> AttachedComponents = RootMeshComponent->GetAttachChildren();
    
			for (USceneComponent* AttachedComp : AttachedComponents)
			{
				// 检查每个子组件是否是贴花组件
				if (UDecalComponent* DecalComp = Cast<UDecalComponent>(AttachedComp))
				{
					// 如果是，就销毁它
					DecalComp->DestroyComponent();
					//NEON_UE_LOG(GetOwner(), LogNeonHitReaction, Log, TEXT("[DamageReaction-pool] Destroyed attached decal: %s"), *DecalComp->GetName());
				}
			}
			
			//ExitRagdoll();
			if (DeathRagdollRuntimeInfo)
			{
				DeathRagdollRuntimeInfo->UnapplyDeath();
			}

			// 刷新Mesh
			if (RootMeshComponent && SkeletalMesh)
			{
				RootMeshComponent->SetSkeletalMesh(nullptr);
				RootMeshComponent->SetSkeletalMesh(SkeletalMesh, true);
			}
		}

		// 统一清理运行时缓存与状态
		ResetHitRuntimeStateForPooling();

		// 清理Tick状态，避免回池后触发延迟销毁
		TickState.Reset();
	}
	SetComponentTickEnabled(false);
}

#pragma endregion

#pragma region Camera

void UHitReactionComponent::ApplyCameraPostProcess(const FRepDamageInfo& RepDamageInfo)
{
	if (HitReactionData == nullptr)
		return;

	auto IsAutonomousPlayer = [](const AActor* Actor) -> bool
		{
			if (Actor == nullptr)
				return false;
			if (Actor->GetNetMode() == ENetMode::NM_ListenServer || Actor->GetNetMode() == ENetMode::NM_Standalone)
				return true; // 兼容单机和ListenServer
			if (Actor->GetNetMode() == ENetMode::NM_Client && Actor->GetLocalRole() == ROLE_AutonomousProxy)
				return true;
			return false;
		};

	if (RoleType == ERoleType::Player && IsAutonomousPlayer(GetOwner()) && HitReactionData->CameraPostProcessHitInfo.CameraPostProcessTagForPlayerBeHit.IsValid())
	{
		// 玩家被受击
		if (RepDamageInfo.GetDamage() > 0) //伤害大于0才播放这个后处理
		{
			if (UNeonCameraPostProcessMgrComponent* CameraPostProcessMgr = UNeonCameraPostProcessMgrComponent::FindNeonCameraPostProcessMgrComponent(GetOwner()))
			{
				FVector BeHitDir = RepDamageInfo.GetDamageOrigin() - RepDamageInfo.GetHitLocation();
				const UNeonGameplayGlobalGameSetting* GlobalSettings = GetDefault<UNeonGameplayGlobalGameSetting>();
				if (IsValid(GlobalSettings) && RepDamageInfo.GetDamageTypeTag() == GlobalSettings->Damage_Falling)
				{
					//如果是掉落伤害
					CameraPostProcessMgr->StartCameraPostProcessByTag(HitReactionData->CameraPostProcessHitInfo.CameraPostProcessTagForPlayerFallD);
				}
				else
				{
					// 已移到HeroUIComponent
					// CameraPostProcessMgr->StartCameraPostProcessByTagWithArgs(HitReactionData->CameraPostProcessHitInfo.CameraPostProcessTagForPlayerBeHit, TArray<FString>{BeHitDir.ToString()});
				}
			}
		}
	}

	if (RoleType == ERoleType::Monster)
	{
		// 角色攻击怪物溅血特效，todo 后续加一个角色攻击反馈函数，然后转到角色那边去比较合适
		auto DamageInstigator = RepDamageInfo.GetDamageInstigator();
		ANeonCharacterBase* NeonCharacterInstigator = Cast<ANeonCharacterBase>(DamageInstigator);
		if (NeonCharacterInstigator && NeonCharacterInstigator->GetRoleType() == ERoleType::Player && IsAutonomousPlayer(NeonCharacterInstigator))
		{
			// 玩家攻击
			float DistanceSqr = FVector::DistSquared(NeonCharacterInstigator->GetActorLocation(), GetOwner()->GetActorLocation());
			if (DistanceSqr <= HitReactionData->CameraPostProcessHitInfo.MonsterBeHitDistance * HitReactionData->CameraPostProcessHitInfo.MonsterBeHitDistance)
			{
				if (UHitReactionComponent* InstigatorHitReactionComp = NeonCharacterInstigator->GetHitReactionComponent())
				{
					if (const UHitReactionDataAsset* InstigatorHitReaction = InstigatorHitReactionComp->GetHitReactionData())
					{
						if (UNeonCameraPostProcessMgrComponent* CameraPostProcessMgr = UNeonCameraPostProcessMgrComponent::FindNeonCameraPostProcessMgrComponent(NeonCharacterInstigator))
						{
							CameraPostProcessMgr->StartCameraPostProcessByTag(InstigatorHitReaction->CameraPostProcessHitInfo.CameraPostProcessTagForMonsterBeHit);
						}
					}
				}
			}
		}
	}
}

float UHitReactionComponent::CalculateDeathCountdownDuration(const FDeathRagdollInfo& DeathRagdollInfo) const
{
	const FDeathDissolveInfo& DissolveInfo = DeathRagdollInfo.DissolveInfo;
	float BaseDuration = 0.0f;

	// 如果溶解功能未启用，使用原有的逻辑时长
	if (!DissolveInfo.bEnableDissolveEffect)
	{
		BaseDuration = DeathRagdollInfo.MainBodyDelayDestoryTime;
	}
	else
	{
		// 计算溶解时长
		float CalculatedDissolveDuration = 0.0f;
		if (DeathRagdollRuntimeInfo)
		{
			// 先计算溶解距离
			float CalculatedDissolveDistance = DeathRagdollRuntimeInfo->CalculateDissolveDistance(DissolveInfo);
			// 再计算溶解时长
			CalculatedDissolveDuration = DeathRagdollRuntimeInfo->CalculateDissolveDuration(CalculatedDissolveDistance);
		}
		else
		{
			// 如果 DeathRagdollRuntimeInfo 不存在，直接计算
			const UNeonHitSettings* HitSettings = UNeonHitSettings::Get();
			if (HitSettings && HitSettings->DissolveSpeed > 0.0f)
			{
				// 计算溶解距离
				float CalculatedDissolveDistance = DissolveInfo.DissolveDistance;
				if (CalculatedDissolveDistance <= 0.0f)
				{
					// 需要获取 Owner 来计算 Bounds，但这里无法获取，使用默认值
					CalculatedDissolveDistance = 100.0f;
				}
				// 计算溶解时长
				CalculatedDissolveDuration = CalculatedDissolveDistance / HitSettings->DissolveSpeed;
				CalculatedDissolveDuration = FMath::Clamp(CalculatedDissolveDuration, 0.1f, 30.0f);
			}
		}

		// 如果溶解功能启用，根据配置动态计算倒计时时长
		if (DissolveInfo.bDissolveOnAnimationEnd)
		{
			// 需要等待动画结束后再经过溶解时长，最后再加上 MainBodyDelayDestoryTime 作为额外延迟
			// 直接从 DeathRagdollRuntimeInfo 选择动画（不再使用网络复制的 SelectedDeathAnimMontage）
			float DeathAnimDuration = 0.0f;
			
			UAnimMontage* DeathAnimMontage = nullptr;
			if (DeathRagdollRuntimeInfo)
			{
				DeathAnimMontage = DeathRagdollRuntimeInfo->SelectDeathAnimation();
			}
			
			if (DeathAnimMontage)
			{
				// 使用选择的动画计算时长（考虑播放速率）
				DeathAnimDuration = DeathAnimMontage->GetPlayLength() / DeathRagdollInfo.PlayRate;
			}
			else
			{
				// 如果没有找到死亡动画，使用配置的延迟时间
				DeathAnimDuration = DissolveInfo.DissolveDelayWhenNoAnim;
			}
			
			// 总时长 = 动画时长 + 计算出的溶解时长 + MainBodyDelayDestoryTime（额外延迟）
			BaseDuration = DeathAnimDuration + CalculatedDissolveDuration + DeathRagdollInfo.MainBodyDelayDestoryTime;
		}
		else
		{
			// 不在动画结束后播放，直接使用计算出的溶解时长 + MainBodyDelayDestoryTime（额外延迟）
			// 确保溶解效果有足够时间完成，避免角色在溶解过程中被提前销毁
			BaseDuration = CalculatedDissolveDuration + DeathRagdollInfo.MainBodyDelayDestoryTime;
		}
	}

	// 从主体 ANeonAICharacter 读取覆盖值并应用
	if (const ANeonAICharacter* AIChar = Cast<ANeonAICharacter>(NeonCharacterOwner))
	{
		const float Override = AIChar->GetDeathCountdownOverride();
		if (Override > 0.0f)
		{
			if (AIChar->GetDeathCountdownFullOverride())
			{
				return Override;
			}
			// 非完全覆盖时，不允许短于基础最小时长
			return FMath::Max(Override, BaseDuration);
		}
	}

	return BaseDuration;
}

void UHitReactionComponent::FinishDissolveEffect()
{
	if (DeathRagdollRuntimeInfo)
	{
		DeathRagdollRuntimeInfo->FinishDissolveEffect();
	}
}

void UHitReactionComponent::SetDeathCountdownDurationOverride(float NewDuration, bool bFullOverride)
{
	// 覆盖值已由 ANeonAICharacter 存储；此处仅同步给已生成的替身
	if (SpawnedDoppelgangerPart.IsValid())
	{
		SpawnedDoppelgangerPart->ApplyOwnerDeathCountdownOverride(NewDuration, bFullOverride);
	}
}

#pragma endregion 

#pragma region CharacterCompHook
void UHitReactionComponent::OnCharacterRespawn()
{// 处理玩家死亡复活的情况
	IsInitialized = false;
	Initialize();
}
#pragma endregion