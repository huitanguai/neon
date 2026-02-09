#include "NeonSkillElectricFence.h"
#include "NiagaraComponent.h"
#include "NiagaraSystem.h"
#include "Components/SkeletalMeshComponent.h"
#include "Net/UnrealNetwork.h"
#include "LyraLogChannels.h"
#include "AbilitySystem/Abilities/Ultimate/NeonStageMissileBase.h"
#include "AbilitySystem/Abilities/Ultimate/NeonStageMissileDataAsset.h"
#include "Engine/AssetManager.h"
#include "Engine/World.h"
#include "Character/LyraCharacter.h"


void FElecTowerStateArray::PostReplicatedAdd(const TArrayView<int32> AddedIndices, int32 FinalSize)
{
}

void FElecTowerStateArray::PreReplicatedRemove(const TArrayView<int32> RemovedIndices, int32 FinalSize)
{
}

void FElecTowerStateArray::PostReplicatedChange(const TArrayView<int32> ChangedIndices, int32 FinalSize)
{
	// 检查是否所有电柱已落地
	if (CheckAllTowerState(EElecTowerState::Landed))
	{	
	}
}

bool FElecTowerStateArray::CheckAllTowerState(EElecTowerState InState)
{
	for (auto TowerState : Items)
	{
		if (TowerState.State != InState)
		{
			return false;
		}
	}
	return true;
}


ANeonSkillElectricFence::ANeonSkillElectricFence()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	bAlwaysRelevant = true;
}

void ANeonSkillElectricFence::BeginPlay()
{
	Super::BeginPlay();

	if (HasAuthority())
	{
		// 初始化电塔指针数组
		ElecMissiles.AddDefaulted(3);

		// 在权威端初始化电塔状态
		ElecTowerStates.AddDefaulted(3);

		// 监听事件
		if (MissileConfig)
		{
			UGameplayMessageSubsystem& MessageSubsystem = UGameplayMessageSubsystem::Get(this);
			LaunchEventHandle = MessageSubsystem.RegisterListener(MissileConfig->LaunchEventTag, this, &ThisClass::OnLaunchEvent);
		}
	}

	// 设置阵营ID, 用于伤害计算
	if (ALyraCharacter* NeonPawn = Cast<ALyraCharacter>(GetInstigator()))
	{
		SetGenericTeamId(NeonPawn->GetGenericTeamId());
	}
}

void ANeonSkillElectricFence::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	UGameplayMessageSubsystem& MessageSubsystem = UGameplayMessageSubsystem::Get(this);
	MessageSubsystem.UnregisterListener(LaunchEventHandle);

	Super::EndPlay(EndPlayReason);
}

void ANeonSkillElectricFence::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
}

void ANeonSkillElectricFence::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ThisClass, ElecMissiles);
	DOREPLIFETIME(ThisClass, ElecTowerStates);
}

USkeletalMeshComponent* ANeonSkillElectricFence::GetMeshCompByIndex(int32 Index)
{
	if(!ElecMissiles.IsEmpty() && ElecMissiles.IsValidIndex(Index))
	{
		if (ANeonStageMissileBase* StageMissileBase = Cast<ANeonStageMissileBase>(ElecMissiles[Index].Get()))
		{
			return StageMissileBase->SkeleMeshComponent;
		}
	}

	return nullptr;
}

void ANeonSkillElectricFence::UpdateElecTower_Implementation(FTransform Location, int32 Index, bool bVisable)
{
}

void ANeonSkillElectricFence::SetTrailEffect(int32 Index, EElecTowerState InTowerStatus)
{
}

void ANeonSkillElectricFence::RefreshTowerShow(int32 Index, EElecTowerState InTowerStatus)
{
}

void ANeonSkillElectricFence::CacheMissileInst(AActor* MissileInst, int32 MissileIndex)
{
	if (HasAuthority())
	{
		if (ElecMissiles.IsValidIndex(MissileIndex))
		{
			ElecMissiles[MissileIndex] = MissileInst;
		}
	}
}

void ANeonSkillElectricFence::GetElecMissiles(TArray<AActor*>& OutMissiles) const
{
	OutMissiles.Reset();
	for (const TWeakObjectPtr<AActor>& Missile : ElecMissiles)
	{
		if (Missile.IsValid())
		{
			OutMissiles.Add(Missile.Get());
		}
	}
}

void ANeonSkillElectricFence::OnLaunchEvent(FGameplayTag Channel, const FMissileLaunchEvent& Payload)
{
	// 过滤无关电塔消息
	if (Payload.MissileType!=EEmitPayload::ElecTower || !ElecMissiles.Contains(Payload.MissilePtr))
	{
		if (IsValid(Payload.MissilePtr))
		{
			UE_LOG(LogNeonSkill, Warning, TEXT("%hs, OtherMissile: %s"), __FUNCTION__, *(Payload.MissilePtr.GetName()));
		}
		return;
	}

	if (Payload.MissileStage==ENeonMissileStage::Complete)
	{
		if (ElecTowerStates.IsValidIndex(Payload.MissileIndex))
		{
			ElecTowerStates[Payload.MissileIndex] = EElecTowerState::Landed;
		}

		// 判断所有电塔是否都已落地
		if (CheckAllTowerState(EElecTowerState::Landed))
		{
			// 初始化检测区域
			InitDeteCapsule();
		}
	}
}

bool ANeonSkillElectricFence::CheckAllTowerState(EElecTowerState InState)
{
	for (auto TowerState : ElecTowerStates)
	{
		if (TowerState != InState)
		{
			return false;
		}
	}
	return true;
}

void ANeonSkillElectricFence::OnRep_ElecTowerStates()
{
	// 判断所有电塔是否都已落地
	if (CheckAllTowerState(EElecTowerState::Landed))
	{
		// 初始化检测区域
		InitDeteCapsule();
	}
}

void ANeonSkillElectricFence::RecycleElecMissile()
{
	for (TWeakObjectPtr<AActor> ElecMissile : ElecMissiles)
	{
		if (ANeonStageMissileBase* StageMissileBase = Cast<ANeonStageMissileBase>(ElecMissile.Get()))
		{
			StageMissileBase->StartRecycleMissile();
		}
	}
}
