#include "NeonAIStateDefine.h"
#include "CoreMinimal.h"

bool FNeonAIStateCollection::NetSerialize(FArchive& Ar, UPackageMap* Map, bool& bOutSuccess)
{
	bOutSuccess = true;

	// 互斥：行为状态组（当前两种，1 bit足够）
	{
		const uint32 NumValues = 2u; // Relax(0), Combat(1)
		const uint32 NumBits = FMath::CeilLogTwo(FMath::Max(1u, NumValues));
		uint32 PackedValue = 0u;
		if (Ar.IsSaving())
		{
			PackedValue = static_cast<uint32>(BehaviorStateGroup);
		}
		Ar.SerializeBits(&PackedValue, NumBits);
		if (Ar.IsLoading())
		{
			BehaviorStateGroup = static_cast<ENeonAIBehaviorStateGroup>(PackedValue);
		}
	}

	// 互斥：行为状态（使用 Max 计算最小位数）
	{
		const uint32 MaxExclusive = static_cast<uint32>(ENeonAIBehaviorState::Max);
		const uint32 NumBits = FMath::CeilLogTwo(FMath::Max(1u, MaxExclusive));
		uint32 PackedValue = 0u;
		if (Ar.IsSaving())
		{
			PackedValue = static_cast<uint32>(BehaviorState);
		}
		Ar.SerializeBits(&PackedValue, NumBits);
		if (Ar.IsLoading())
		{
			BehaviorState = static_cast<ENeonAIBehaviorState>(PackedValue);
		}
	}

	// 互斥：生命周期状态（使用 Max 计算最小位数）
	{
		const uint32 MaxExclusive = static_cast<uint32>(ENeonAILifeCycleState::Max);
		const uint32 NumBits = FMath::CeilLogTwo(FMath::Max(1u, MaxExclusive));
		uint32 PackedValue = 0u;
		if (Ar.IsSaving())
		{
			PackedValue = static_cast<uint32>(LifeCycleState);
		}
		Ar.SerializeBits(&PackedValue, NumBits);
		if (Ar.IsLoading())
		{
			LifeCycleState = static_cast<ENeonAILifeCycleState>(PackedValue);
		}
	}

	// 非互斥：异常状态（底层 32 位掩码）
	{
		uint32 RawMask = 0u;
		if (Ar.IsSaving())
		{
			RawMask = static_cast<uint32>(AbnormalState);
		}
		Ar.SerializeBits(&RawMask, 32);
		if (Ar.IsLoading())
		{
			AbnormalState = static_cast<ENeonAIAbnormalState>(RawMask);
		}
	}

	// 非互斥：逻辑失控状态（底层 8 位掩码）
	{
		uint32 RawMask8 = 0u;
		if (Ar.IsSaving())
		{
			RawMask8 = static_cast<uint8>(OutOfLogicControlState);
		}
		Ar.SerializeBits(&RawMask8, 8);
		if (Ar.IsLoading())
		{
			OutOfLogicControlState = static_cast<ENeonAIOutOfLogicControlState>(static_cast<uint8>(RawMask8));
		}
	}

	return true;
}

void FNeonAIStateCollection::ResetStateCollection()
{
	BehaviorStateGroup = ENeonAIBehaviorStateGroup::Relax;
	BehaviorState = ENeonAIBehaviorState::Idle;
	LifeCycleState = ENeonAILifeCycleState::None;
	AbnormalState = ENeonAIAbnormalState::None;
	OutOfLogicControlState = ENeonAIOutOfLogicControlState::None;
}

void FNeonAIStateCollection::SwitchToBehaviorStateGroup(ENeonAIBehaviorStateGroup NewGroup)
{
	BehaviorStateGroup = NewGroup;
}

void FNeonAIStateCollection::SwitchToBehaviorState(ENeonAIBehaviorState NewState)
{
	// 越界保护
	if (static_cast<uint32>(NewState) >= static_cast<uint32>(ENeonAIBehaviorState::Max))
	{
		NewState = ENeonAIBehaviorState::Idle;
	}
	BehaviorState = NewState;
}

void FNeonAIStateCollection::SwitchToLifeCycleState(ENeonAILifeCycleState NewState)
{
	if (static_cast<uint32>(NewState) >= static_cast<uint32>(ENeonAILifeCycleState::Max))
	{
		NewState = ENeonAILifeCycleState::Alive;
	}
	LifeCycleState = NewState;
}

bool FNeonAIStateCollection::IsInAbnormalState(ENeonAIAbnormalState StateMask, ENeonAIStateBitwiseOperation Operation) const
{
	switch (Operation)
	{
	case ENeonAIStateBitwiseOperation::And:
		return EnumHasAllFlags(AbnormalState, StateMask);
	case ENeonAIStateBitwiseOperation::Or:
		return EnumHasAnyFlags(AbnormalState, StateMask);
	case ENeonAIStateBitwiseOperation::Xor:
		return !EnumHasAnyFlags(AbnormalState, StateMask);
	case ENeonAIStateBitwiseOperation::Not:
		return !EnumHasAllFlags(AbnormalState, StateMask);
	default:
		return false;
	}
}

void FNeonAIStateCollection::AddAbnormalState(ENeonAIAbnormalState StateMask)
{
	EnumAddFlags(AbnormalState, StateMask);
}

void FNeonAIStateCollection::RemoveAbnormalState(ENeonAIAbnormalState StateMask)
{
	EnumRemoveFlags(AbnormalState, StateMask);
}

void FNeonAIStateCollection::ClearAbnormalState()
{
	AbnormalState = ENeonAIAbnormalState::None;
}

bool FNeonAIStateCollection::IsInOutOfLogicControlState(ENeonAIOutOfLogicControlState State,
	ENeonAIStateBitwiseOperation Operation) const
{
	switch (Operation)
	{
	case ENeonAIStateBitwiseOperation::And:
		return EnumHasAllFlags(OutOfLogicControlState, State);
	case ENeonAIStateBitwiseOperation::Or:
		return EnumHasAllFlags(OutOfLogicControlState, State);
	case ENeonAIStateBitwiseOperation::Xor:
		return !EnumHasAllFlags(OutOfLogicControlState, State);
	case ENeonAIStateBitwiseOperation::Not:
		return !EnumHasAllFlags(OutOfLogicControlState, State);
	default:
		return false;
	}
}

void FNeonAIStateCollection::AddOutOfLogicControlState(ENeonAIOutOfLogicControlState StateMask)
{
	EnumAddFlags(OutOfLogicControlState, StateMask);
	//OutOfLogicControlState = static_cast<ENeonAIOutOfLogicControlState>(static_cast<uint8>(OutOfLogicControlState) | static_cast<uint8>(StateMask));
}

void FNeonAIStateCollection::RemoveOutOfLogicControlState(ENeonAIOutOfLogicControlState StateMask)
{
	EnumRemoveFlags(OutOfLogicControlState, StateMask);
	//OutOfLogicControlState = static_cast<ENeonAIOutOfLogicControlState>(static_cast<uint8>(OutOfLogicControlState) & ~static_cast<uint8>(StateMask));
}

void FNeonAIStateCollection::ClearOutOfLogicControlState()
{
	OutOfLogicControlState = ENeonAIOutOfLogicControlState::None;
}

static FString EnumToString(ENeonAIBehaviorStateGroup V)
{
	if (const UEnum* Enum = StaticEnum<ENeonAIBehaviorStateGroup>())
	{
		return Enum->GetNameStringByIndex(static_cast<int32>(V));
	}
	return TEXT("Unknown");
}

static FString EnumToString(ENeonAIBehaviorState V)
{
	if (const UEnum* Enum = StaticEnum<ENeonAIBehaviorState>())
	{
		return Enum->GetNameStringByIndex(static_cast<int32>(V));
	}
	return TEXT("Unknown");
}

static FString EnumToString(ENeonAILifeCycleState V)
{
	if (const UEnum* Enum = StaticEnum<ENeonAILifeCycleState>())
	{
		return Enum->GetNameStringByIndex(static_cast<int32>(V));
	}
	return TEXT("Unknown");
}

static void AppendFlags(FString& Out, const TCHAR* Label, uint64 RawValue, const TArray<TPair<uint64, const TCHAR*>>& Table)
{
	Out += FString::Printf(TEXT("%s{"), Label);
	bool bFirst = true;
	for (const TPair<uint64, const TCHAR*>& Item : Table)
	{
		if ((RawValue & Item.Key) != 0)
		{
			if (!bFirst) { Out += TEXT(", "); }
			Out += Item.Value;
			bFirst = false;
		}
	}
	if (bFirst)
	{
		Out += TEXT("None");
	}
	Out += TEXT("}");
}

FString FNeonAIStateCollection::ToDebugString() const
{
	FString S;
	S.Reserve(128);
	S += TEXT("BehaviorGroup=");
	S += EnumToString(BehaviorStateGroup);
	S += TEXT(" | Behavior=");
	S += EnumToString(BehaviorState);
	S += TEXT(" | LifeCycle=");
	S += EnumToString(LifeCycleState);
	S += TEXT(" | ");

	// Abnormal flags
	{
		TArray<TPair<uint64, const TCHAR*>> Table;
		Table.Emplace(static_cast<uint64>(ENeonAIAbnormalState::HitLevel1), TEXT("HitLevel1"));
		Table.Emplace(static_cast<uint64>(ENeonAIAbnormalState::HitLevel2), TEXT("HitLevel2"));
		Table.Emplace(static_cast<uint64>(ENeonAIAbnormalState::HitLevel3), TEXT("HitLevel3"));
		Table.Emplace(static_cast<uint64>(ENeonAIAbnormalState::Stun), TEXT("Stun"));
		Table.Emplace(static_cast<uint64>(ENeonAIAbnormalState::Poison), TEXT("Poison"));
		AppendFlags(S, TEXT("Abnormal="), static_cast<uint32>(AbnormalState), Table);
	}

	S += TEXT(" | ");

	// OutOfLogicControl flags
	{
		TArray<TPair<uint64, const TCHAR*>> Table;
		Table.Emplace(static_cast<uint64>(ENeonAIOutOfLogicControlState::OutOfNav), TEXT("OutOfNav"));
		AppendFlags(S, TEXT("OutOfLogic="), static_cast<uint8>(OutOfLogicControlState), Table);
	}

	return S;
}
