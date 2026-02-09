// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonBuffManagerSubsystem.h"

#include "Base/Character/NeonCharacterBase.h"
#include "Engine/World.h"
#include "Tools/NeonBlueprintFunctionLibrary.h"


void UNeonBuffManagerSubsystem::Tick(float DeltaTime)
{
	CleanupTimer += DeltaTime;
	if (CleanupTimer >= 20.0f)
	{
		CleanupInvalidReferences();
		CleanupTimer = 0.f;
	}
	
	// 存储所有需要处理的信息
	struct FBuffUpdateInfo
	{
		TWeakObjectPtr<AActor> Actor;
		TArray<ENeonBuffType> BuffsToRemove;
		bool bShouldRemoveActor = false;
	};
	TArray<FBuffUpdateInfo> UpdateInfos;
    
	for (auto& ActorPair : ActorBuffs)
	{
		if (!ActorPair.Key.IsValid())
		{
			FBuffUpdateInfo UpdateInfo;
			UpdateInfo.Actor = ActorPair.Key;
			UpdateInfo.bShouldRemoveActor = true;
			UpdateInfos.Add(UpdateInfo);
			continue;
		}

		FBuffUpdateInfo UpdateInfo;
		UpdateInfo.Actor = ActorPair.Key;
		for (auto& BuffPair : ActorPair.Value.BuffMap)
		{
			UNeonBuffBase* Buff = BuffPair.Value;
			if (!IsValid(Buff))
			{
				UpdateInfo.BuffsToRemove.Add(BuffPair.Key);
				continue;
			}

			// 更新剩余时间
			Buff->RemainingTime -= DeltaTime;
            
			if (Buff->RemainingTime <= 0)
			{
				//清理角色复制信息
				if (ANeonCharacterBase* Character = Cast<ANeonCharacterBase>(Buff -> Owner.Get()))
				{
					Character->RemoveBuff(Buff);
				}
				Buff->OnBuffRemoved(nullptr);
				UpdateInfo.BuffsToRemove.Add(BuffPair.Key);
				continue;
			}

			// 处理Buff效果
			Buff->LastTickTime += DeltaTime;
			if (Buff->LastTickTime >= Buff->TickInterval)
			{
				Buff->LastTickTime = 0.f;
				Buff->ProcessBuffTick(DeltaTime);
			}
		}

		// 检查移除Buff后是否需要移除Actor
		if (ActorPair.Value.BuffMap.Num() == UpdateInfo.BuffsToRemove.Num())
		{
			UpdateInfo.bShouldRemoveActor = true;
		}

		if (UpdateInfo.BuffsToRemove.Num() > 0 || UpdateInfo.bShouldRemoveActor)
		{
			UpdateInfos.Add(UpdateInfo);
		}
	}

	for (const FBuffUpdateInfo& UpdateInfo : UpdateInfos)
	{
		if (UpdateInfo.bShouldRemoveActor)
		{
			ActorBuffs.Remove(UpdateInfo.Actor);
		}
		else if (FNeonBuffContainer* Container = ActorBuffs.Find(UpdateInfo.Actor))
		{
			for (ENeonBuffType BuffType : UpdateInfo.BuffsToRemove)
			{
				if (UNeonBuffBase* Buff = Container->BuffMap.FindRef(BuffType))
				{
					Buff->ConditionalBeginDestroy();
				}
				Container->BuffMap.Remove(BuffType);
			}

			// 再次检查移除后是否为空
			if (Container->BuffMap.Num() == 0)
			{
				ActorBuffs.Remove(UpdateInfo.Actor);
			}
		}
	}

	// 处理主动延迟的Buff操作，保持请求顺序
	for (const FPendingBuffOperation& Item : PendingBuffOperations)
	{
		if (AActor* Actor = Item.TargetActor.Get())
		{
			if (Item.bIsAdd)
			{
				AddBuffInner(Actor, Item.BuffConfig, const_cast<FBuffContext&>(Item.BuffContext), Item.InstigatorActor.Get(),Item.TeamID);
			}
			else
			{
				RemoveBuffInner(Actor, Item.BuffType, const_cast<FBuffContext&>(Item.BuffContext));
			}
		}
	}
	PendingBuffOperations.Empty();
}

TStatId UNeonBuffManagerSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UNeonBuffManagerSubsystem, STATGROUP_Tickables);
}

void UNeonBuffManagerSubsystem::Deinitialize()
{
	// 清理所有Buff
	for (auto& ActorPair : ActorBuffs)
	{
		for (auto& BuffPair : ActorPair.Value.BuffMap)
		{
			if (UNeonBuffBase* Buff = BuffPair.Value)
			{
				Buff->OnBuffRemoved(nullptr);
				Buff->ConditionalBeginDestroy();
			}
		}
	}
    
	ActorBuffs.Empty();
	Super::Deinitialize();
}

UNeonBuffManagerSubsystem* UNeonBuffManagerSubsystem::Get(const UObject* WorldContextObject)
{
	if (!WorldContextObject) return	nullptr;
	if (UWorld* World = WorldContextObject->GetWorld())
	{
		return World->GetSubsystem<UNeonBuffManagerSubsystem>();
	}
	return nullptr;
}

void UNeonBuffManagerSubsystem::AddBuff(AActor* Target, const FBuffConfig& BuffConfig, FBuffContext& BuffContext,AActor* Instigator,int32 TeamID)
{
	if (!IsValid(Target)) return;

	if (TeamID == -1)
	{
		TeamID = UNeonBlueprintFunctionLibrary::GetTeamIDFromObject(Instigator);
	}

	// 优化队列：清理同一目标同类型的旧操作，避免无效工作
	PendingBuffOperations.Emplace(Target, Instigator,BuffConfig, BuffContext,TeamID);
}

void UNeonBuffManagerSubsystem::RemoveBuff(AActor* Target, ENeonBuffType BuffType, FBuffContext& BuffContext)
{
	if (!IsValid(Target)) return;

	// 优化队列：移除冗余的旧Remove，或抵消未处理的Add
	for (int32 Index = PendingBuffOperations.Num() - 1; Index >= 0; --Index)
	{
		FPendingBuffOperation& Op = PendingBuffOperations[Index];
		if (Op.TargetActor == Target && Op.BuffType == BuffType)
		{
			// 旧的移除和添加由最新移除请求覆盖
			PendingBuffOperations.RemoveAt(Index);
		}
	}

	PendingBuffOperations.Emplace(Target, BuffContext, BuffType);
}

// --- 内部辅助函数：安全地根据原始指针查找 Key，避免隐式构造产生崩溃 ---
TWeakObjectPtr<AActor> UNeonBuffManagerSubsystem::FindKeyByActor(const AActor* Target) const
{
	if (!Target) return nullptr;
	for (const auto& Pair : ActorBuffs)
	{
		if (Pair.Key.Get() == Target)
		{
			return Pair.Key;
		}
	}
	return nullptr;
}

// --- 内部辅助函数：安全地获取 Container 指针 ---
const FNeonBuffContainer* UNeonBuffManagerSubsystem::GetContainerSafe(const AActor* Target) const
{
	if (!IsValid(Target) || !Target->IsValidLowLevel() || Target->IsUnreachable()) return nullptr;
    
	for (const auto& Pair : ActorBuffs)
	{
		if (Pair.Key.Get() == Target)
		{
			return &Pair.Value;
		}
	}
	return nullptr;
}

float UNeonBuffManagerSubsystem::GetBuffStacks(const AActor* Target, ENeonBuffType BuffType) const
{
	if (const FNeonBuffContainer* TargetBuffsContainer = GetContainerSafe(Target))
	{
		if (const UNeonBuffBase* Buff = TargetBuffsContainer->BuffMap.FindRef(BuffType))
		{
			return Buff->CurrentStacks;
		}
	}
	return 0.f;
}

const FNeonBuffContainer* UNeonBuffManagerSubsystem::GetBuffContainer(const AActor* Target) const
{
	return GetContainerSafe(Target);
}

void UNeonBuffManagerSubsystem::RemoveAllBuffs(AActor* Target, FBuffContext* BuffContext)
{
	if (!IsValid(Target))
	{
		return;
	}

	if (const FNeonBuffContainer* TargetBuffsContainer = GetContainerSafe(Target))
	{
		// 创建一个临时数组存储所有要移除的BuffType
		TArray<ENeonBuffType> BuffTypesToRemove;
		TargetBuffsContainer->BuffMap.GetKeys(BuffTypesToRemove);

		// 遍历并移除所有Buff
		for (const ENeonBuffType& BuffType : BuffTypesToRemove)
		{
			RemoveBuff(Target, BuffType, *BuffContext);
		}
	}
}

void UNeonBuffManagerSubsystem::CleanupInvalidReferences()
{
	struct FCleanupInfo
	{
		TWeakObjectPtr<AActor> Actor;
		TArray<ENeonBuffType> BuffsToRemove;
		bool bShouldRemoveActor = false;
	};
	TArray<FCleanupInfo> CleanupInfos;
	
	for (const auto& ActorPair : ActorBuffs)
	{
		FCleanupInfo CleanupInfo;
		CleanupInfo.Actor = ActorPair.Key;

		if (!ActorPair.Key.IsValid())
		{
			CleanupInfo.bShouldRemoveActor = true;
			CleanupInfos.Add(CleanupInfo);
			continue;
		}

		// 检查并收集已失效的Buff
		for (const auto& BuffPair : ActorPair.Value.BuffMap)
		{
			if (!BuffPair.Value || !IsValid(BuffPair.Value))
			{
				CleanupInfo.BuffsToRemove.Add(BuffPair.Key);
			}
		}

		// 检查是否需要移除整个Actor
		if (ActorPair.Value.BuffMap.Num() == CleanupInfo.BuffsToRemove.Num())
		{
			CleanupInfo.bShouldRemoveActor = true;
		}

		if (CleanupInfo.BuffsToRemove.Num() > 0 || CleanupInfo.bShouldRemoveActor)
		{
			CleanupInfos.Add(CleanupInfo);
		}
	}
	
	for (const auto& CleanupInfo : CleanupInfos)
	{
		if (CleanupInfo.bShouldRemoveActor)
		{
			ActorBuffs.Remove(CleanupInfo.Actor);
		}
		else if (FNeonBuffContainer* Container = ActorBuffs.Find(CleanupInfo.Actor))
		{
			for (ENeonBuffType BuffType : CleanupInfo.BuffsToRemove)
			{
				Container->BuffMap.Remove(BuffType);
			}

			// 再次检查是否为空
			if (Container->BuffMap.Num() == 0)
			{
				ActorBuffs.Remove(CleanupInfo.Actor);
			}
		}
	}
}

void UNeonBuffManagerSubsystem::RemoveBuffInner(AActor* Target, ENeonBuffType BuffType, FBuffContext& BuffContext)
{
	if (!IsValid(Target))
	{
		return;
	}

	// 风险点已修复：使用 FindKeyByActor 获取现有的 WeakPtr Key
	TWeakObjectPtr<AActor> Key = FindKeyByActor(Target);
	if (!Key.IsValid()) return;

	if (FNeonBuffContainer* TargetBuffsContainer = ActorBuffs.Find(Key))
	{
		// 找到并移除指定的Buff
		if (UNeonBuffBase* Buff = TargetBuffsContainer->BuffMap.FindRef(BuffType))
		{
			// 调用Buff移除回调
			Buff->OnBuffRemoved(&BuffContext);

			//清理角色复制信息
			if (ANeonCharacterBase* Character = Cast<ANeonCharacterBase>(Buff -> Owner.Get()))
			{
				Character->RemoveBuff(Buff);
			}
            
			// 清理Buff对象
			Buff->ConditionalBeginDestroy();
            
			// 从Map中移除
			TargetBuffsContainer->BuffMap.Remove(BuffType);
		}

		// 如果该Actor没有任何Buff了，从ActorBuffs中移除
		if (TargetBuffsContainer->BuffMap.Num() == 0)
		{
			// 风险点已修复：使用已有的 Key 进行 Remove
			ActorBuffs.Remove(Key);
		}
	}
}

void UNeonBuffManagerSubsystem::AddBuffInner(AActor* Target, const FBuffConfig& BuffConfig, FBuffContext& BuffContext,
	AActor* Instigator,int32 TeamID)
{
	if (!IsValid(Target) || !Target->IsValidLowLevel() || Target-> IsUnreachable() || !BuffConfig.BuffClass)
	{
		return;
	}

	//先暂时只支持Character
	ANeonCharacterBase* TargetCharacter = Cast<ANeonCharacterBase>(Target);
	if (!TargetCharacter) 
	{
		return;
	}

	// 风险点修复：先尝试安全寻找 Key
	TWeakObjectPtr<AActor> Key = FindKeyByActor(Target);
	if (!Key.IsValid())
	{
		Key = Target;
	}
	
	FNeonBuffContainer& TargetBuffs = ActorBuffs.FindOrAdd(Key);
	
	// 创建或获取已存在的Buff实例
	UNeonBuffBase* Buff = nullptr;
	ENeonBuffType BuffType = BuffConfig.BuffType;
    
	if (TObjectPtr<UNeonBuffBase>* ExistingBuffPtr = TargetBuffs.BuffMap.Find(BuffType))
	{
		if (UNeonBuffBase* ExistingBuff = ExistingBuffPtr->Get())
		{
			//同type 不同class不产生效果目前
			if (BuffConfig.BuffClass != ExistingBuff->GetClass())
			{
				return;
			}
			
			Buff = ExistingBuff;
		}
	}
	else
	{
		Buff = NewObject<UNeonBuffBase>(this, BuffConfig.BuffClass);
		TargetBuffs.BuffMap.Add(BuffType, Buff);
	}

	if (Buff) 
	{
		// 如果是新buff或需要刷新
		if (Buff->RemainingTime <= 0)
		{
			Buff->CurrentStacks = BuffConfig.StacksPerAdd;
			Buff->RemainingTime = BuffConfig.Duration;
			Buff->ValuePerStack = BuffConfig.ValuePerStack;
			Buff->TickInterval = BuffConfig.TickInterval;
			Buff->LastTickTime = 0.f;
			Buff->Owner = Target;
			Buff->Instigator = Instigator;
			Buff->BuffType = BuffConfig.BuffType;
			Buff->OverrideSameTeamDamageMultiplier = BuffConfig.OverrideSameTeamDamageMultiplier;
			Buff->DamageMultiplier = BuffConfig.DamageMultiplier;
			Buff -> TeamID = TeamID;
			Buff->ResetAddID();
		}
		else
		{
			// 叠加层数
			Buff->CurrentStacks = FMath::Min(
				Buff->CurrentStacks + BuffConfig.StacksPerAdd,
				BuffConfig.MaxStacks
			);
			// 刷新持续时间
			Buff->RemainingTime = BuffConfig.Duration;
			Buff->PlusAddID();
		}

		Buff->OnBuffApplied(&BuffContext);
		if (ANeonCharacterBase* Character = Cast<ANeonCharacterBase>(Buff -> Owner.Get()))
		{
			Character->AddBuff(Buff);
		}
	}
}
