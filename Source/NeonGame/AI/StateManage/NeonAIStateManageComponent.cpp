#include "NeonAIStateManageComponent.h"

#include "DisplayDebugHelpers.h"
#include "NeonAIStateManageSchema.h"
#include "StateTreeExecutionContext.h"
#include "AI/NeonAILog.h"
#include "AI/Behavior/NeonAIBehaviorSettings.h"
#include "AI/Character/NeonAICharacter.h"
#include "AI/Data/DataAsset/NeonAIBehaviorStateDataAsset.h"
#include "Components/StateTreeComponentSchema.h"
#include "Net/UnrealNetwork.h"
#include "Net/Core/PushModel/PushModel.h"
#include "VisualLogger/VisualLogger.h"
#include "Engine/Canvas.h"
#include "Tools/NeonLogSetting.h"

namespace UE::NeonAI
{
	template<class T>
	static FString EnumToString(T EnumValue)
	{
		if (const UEnum* Enum = StaticEnum<T>())
		{
			return Enum->GetNameStringByIndex(static_cast<int32>(EnumValue));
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
}

void FNeonAIStateManageComponentExecutionExtension::ScheduleNextTick(const FContextParameters& Context, const FNextTickArguments& Args)
{
	if (ensure(Component))
	{
		Component->ConditionalEnableStateTreeTick();
	}
}

const ENeonAIAbnormalState UNeonAIStateManageComponent::AllHitLevelStates = ENeonAIAbnormalState::HitLevel1 | ENeonAIAbnormalState::HitLevel2 | ENeonAIAbnormalState::HitLevel3;

UNeonAIStateManageComponent::UNeonAIStateManageComponent(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
	bWantsInitializeComponent = true;
	SetIsReplicatedByDefault(true);
}

FDelegateHandle UNeonAIStateManageComponent::RegisterOnBehaviorStateGroupChanged(const FNeonAIBehaviorStateGroupChangedNativeSignature::FDelegate& Delegate)
{
	return BehaviorStateGroupChangedNative.Add(Delegate);
}

void UNeonAIStateManageComponent::UnregisterOnBehaviorStateGroupChanged(FDelegateHandle Handle)
{
	BehaviorStateGroupChangedNative.Remove(Handle);
}

FDelegateHandle UNeonAIStateManageComponent::RegisterOnBehaviorStateChanged(const FNeonAIBehaviorStateChangedNativeSignature::FDelegate& Delegate)
{
	return BehaviorStateChangedNative.Add(Delegate);
}

void UNeonAIStateManageComponent::UnregisterOnBehaviorStateChanged(FDelegateHandle Handle)
{
	BehaviorStateChangedNative.Remove(Handle);
}

void UNeonAIStateManageComponent::BroadcastBehaviorStateGroupChanged(ENeonAIBehaviorStateGroup OldState, ENeonAIBehaviorStateGroup NewState)
{
	OnBehaviorStateGroupChanged.Broadcast(NewState, OldState);
	BehaviorStateGroupChangedNative.Broadcast(NewState, OldState);
}

void UNeonAIStateManageComponent::BroadcastBehaviorStateChanged(ENeonAIBehaviorState OldState, ENeonAIBehaviorState NewState)
{
	OnBehaviorStateChanged.Broadcast(NewState, OldState);
	BehaviorStateChangedNative.Broadcast(NewState, OldState);
}

void UNeonAIStateManageComponent::SwitchToBehaviorStateGroup(ENeonAIBehaviorStateGroup NewGroup)
{
	// if (HasAuthority() && StateCollection.BehaviorStateGroup != NewGroup)
	// {
	// 	StateCollection.BehaviorStateGroup = NewGroup;
	// 	MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, StateCollection, this);
	// }
	if (HasAuthority() && BehaviorStateGroup != NewGroup)
	{
		const ENeonAIBehaviorStateGroup OldBehaviorStateGroup = BehaviorStateGroup;
		// 越界保护
		if (static_cast<uint32>(NewGroup) >= static_cast<uint32>(ENeonAIBehaviorState::Max))
		{
			NEON_UE_LOG(this, LogNeonAIState, Error, TEXT("Invalid BehaviorStateGroup: %d"), NewGroup);
			NewGroup = ENeonAIBehaviorStateGroup::Relax;
		}
		NEON_UE_LOG(this, LogNeonAIState, Log, TEXT("%s SwitchToBehaviorStateGroup: %s -> %s"), *GetNameSafe(GetOwner()), *UE::NeonAI::EnumToString(BehaviorStateGroup), *UE::NeonAI::EnumToString(NewGroup));
		BehaviorStateGroup = NewGroup;
		MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, BehaviorStateGroup, this);
		BroadcastBehaviorStateGroupChanged(OldBehaviorStateGroup, BehaviorStateGroup);
	}
}

void UNeonAIStateManageComponent::SwitchToBehaviorState(ENeonAIBehaviorState NewState)
{
	if (HasAuthority() && BehaviorState != NewState)
	{
		const ENeonAIBehaviorState OldBehaviorState = BehaviorState;
		// 越界保护（参考 FNeonAIStateCollection::SwitchToBehaviorState）
		if (static_cast<uint32>(NewState) >= static_cast<uint32>(ENeonAIBehaviorState::Max))
		{
			NEON_UE_LOG(this, LogNeonAIState, Error, TEXT("Invalid BehaviorState: %d"), NewState);
			NewState = ENeonAIBehaviorState::Idle;
		}
		NEON_UE_LOG(this, LogNeonAIState, Log, TEXT("%s SwitchToBehaviorState: %s -> %s"), *GetNameSafe(GetOwner()), *UE::NeonAI::EnumToString(BehaviorState), *UE::NeonAI::EnumToString(NewState));
		BehaviorState = NewState;
		MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, BehaviorState, this);
		BroadcastBehaviorStateChanged(OldBehaviorState, BehaviorState);
	}
}

void UNeonAIStateManageComponent::SwitchToLifeCycleState(ENeonAILifeCycleState NewState)
{
	if (HasAuthority() && LifeCycleState != NewState)
	{
		ensureAlways(NewState != ENeonAILifeCycleState::None || NewState != ENeonAILifeCycleState::Max);
		// 越界保护（参考 FNeonAIStateCollection::SwitchToLifeCycleState）
		if (static_cast<uint32>(NewState) >= static_cast<uint32>(ENeonAILifeCycleState::Max))
		{
			NEON_UE_LOG(this, LogNeonAIState, Error, TEXT("Invalid LifeCycleState: %d"), NewState);
			NewState = ENeonAILifeCycleState::Alive;
		}
		NEON_UE_LOG(this, LogNeonAIState, Log, TEXT("%s SwitchToLifeCycleState: %s -> %s"), *GetNameSafe(GetOwner()), *UE::NeonAI::EnumToString(LifeCycleState), *UE::NeonAI::EnumToString(NewState));
		LifeCycleState = NewState;
		MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, LifeCycleState, this);
	}
}

bool UNeonAIStateManageComponent::IsInAbnormalState(ENeonAIAbnormalState StateMask,
	ENeonAIStateBitwiseOperation Operation) const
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

void UNeonAIStateManageComponent::AddAbnormalState(ENeonAIAbnormalState StateMask)
{
	if (HasAuthority() && StateMask != ENeonAIAbnormalState::None && !EnumHasAllFlags(AbnormalState, StateMask))
	{
		NEON_UE_LOG(this, LogNeonAIState, Log, TEXT("%s AddAbnormalState: 0x%08x + 0x%08x"), *GetNameSafe(GetOwner()), static_cast<uint32>(AbnormalState), static_cast<uint32>(StateMask));
		EnumAddFlags(AbnormalState, StateMask);
		MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, AbnormalState, this);
	}
}

void UNeonAIStateManageComponent::RemoveAbnormalState(ENeonAIAbnormalState StateMask)
{
	if (HasAuthority() && StateMask != ENeonAIAbnormalState::None && EnumHasAnyFlags(AbnormalState, StateMask))
	{
		NEON_UE_LOG(this, LogNeonAIState, Log, TEXT("%s RemoveAbnormalState: 0x%08x - 0x%08x"), *GetNameSafe(GetOwner()), static_cast<uint32>(AbnormalState), static_cast<uint32>(StateMask));
		EnumRemoveFlags(AbnormalState, StateMask);
		MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, AbnormalState, this);
	}
}

void UNeonAIStateManageComponent::ClearAbnormalState()
{
	if (HasAuthority() && AbnormalState != ENeonAIAbnormalState::None)
	{
		NEON_UE_LOG(this, LogNeonAIState, Log, TEXT("%s ClearAbnormalState: 0x%08x -> 0x%08x"), *GetNameSafe(GetOwner()), static_cast<uint32>(AbnormalState), static_cast<uint32>(ENeonAIAbnormalState::None));
		AbnormalState = ENeonAIAbnormalState::None;
		MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, AbnormalState, this);
	}
}

void UNeonAIStateManageComponent::AddHitLevelState(ENeonAIAbnormalState StateMask)
{
	if (HasAuthority() && ensureAlwaysMsgf(StateMask & AllHitLevelStates, TEXT("AddHitLevelState Invalid StateMask: 0x%08x"), static_cast<uint32>(StateMask)))
	{
		// 受击状态内部为互斥
		RemoveHitLevelState();
		AddAbnormalState(StateMask);
	}
}

void UNeonAIStateManageComponent::RemoveHitLevelState()
{
	if (HasAuthority())
	{
		RemoveAbnormalState(AllHitLevelStates);
	}
}

ENeonAIAbnormalState UNeonAIStateManageComponent::GetAbnormalStateFromHitLevel(const FString& HitLevelStr)
{
	ENeonAIAbnormalState HitLevelState = ENeonAIAbnormalState::None;
	if (!HitLevelStr.IsEmpty())
	{
		// TODO: 优化解析机制
		TArray<FString> HitLevelStates;
		HitLevelStr.ParseIntoArray(HitLevelStates, TEXT("-"));
		if (HitLevelStates.Num() > 0)
		{
			int HitLevel = FCString::Atoi(*HitLevelStates[0]);
			if (HitLevel >= 1)
			{
				if (HitLevel == 1)
				{
					HitLevelState = ENeonAIAbnormalState::HitLevel1;
				}
				else if (HitLevel == 2)
				{
					HitLevelState = ENeonAIAbnormalState::HitLevel2;
				}
				else
				{
					HitLevelState = ENeonAIAbnormalState::HitLevel3;
				}
			}
		}
	}
	return HitLevelState;
}

bool UNeonAIStateManageComponent::IsInOutOfLogicControlState(ENeonAIOutOfLogicControlState State,
                                                             ENeonAIStateBitwiseOperation Operation) const
{
	switch (Operation)
	{
	case ENeonAIStateBitwiseOperation::And:
		return EnumHasAllFlags(OutOfLogicControlState, State);
	case ENeonAIStateBitwiseOperation::Or:
		// 与 FNeonAIStateCollection 对齐
		return EnumHasAllFlags(OutOfLogicControlState, State);
	case ENeonAIStateBitwiseOperation::Xor:
		return !EnumHasAllFlags(OutOfLogicControlState, State);
	case ENeonAIStateBitwiseOperation::Not:
		return !EnumHasAllFlags(OutOfLogicControlState, State);
	default:
		return false;
	}
}

void UNeonAIStateManageComponent::AddOutOfLogicControlState(ENeonAIOutOfLogicControlState StateMask)
{
	if (HasAuthority() && StateMask != ENeonAIOutOfLogicControlState::None && !EnumHasAllFlags(OutOfLogicControlState, StateMask))
	{
		NEON_UE_LOG(this, LogNeonAIState, Log, TEXT("%s AddOutOfLogicControlState: 0x%08x + 0x%08x"), *GetNameSafe(GetOwner()), static_cast<uint32>(OutOfLogicControlState), static_cast<uint32>(StateMask));
		EnumAddFlags(OutOfLogicControlState, StateMask);
		MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, OutOfLogicControlState, this);
	}
}

void UNeonAIStateManageComponent::RemoveOutOfLogicControlState(ENeonAIOutOfLogicControlState StateMask)
{
	if (HasAuthority() && StateMask != ENeonAIOutOfLogicControlState::None && EnumHasAnyFlags(OutOfLogicControlState, StateMask))
	{
		NEON_UE_LOG(this, LogNeonAIState, Log, TEXT("%s RemoveOutOfLogicControlState: 0x%08x - 0x%08x"), *GetNameSafe(GetOwner()), static_cast<uint32>(OutOfLogicControlState), static_cast<uint32>(StateMask));
		EnumRemoveFlags(OutOfLogicControlState, StateMask);
		MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, OutOfLogicControlState, this);
	}
}

void UNeonAIStateManageComponent::ClearOutOfLogicControlState()
{
	if (HasAuthority() && OutOfLogicControlState != ENeonAIOutOfLogicControlState::None)
	{
		NEON_UE_LOG(this, LogNeonAIState, Log, TEXT("%s ClearOutOfLogicControlState: 0x%08x -> 0x%08x"), *GetNameSafe(GetOwner()), static_cast<uint32>(OutOfLogicControlState), static_cast<uint32>(ENeonAIOutOfLogicControlState::None));
		OutOfLogicControlState = ENeonAIOutOfLogicControlState::None;
		MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, OutOfLogicControlState, this);
	}
}

FString UNeonAIStateManageComponent::GetStateDebugString() const
{
	FString S;
	S.Reserve(128);
	S += TEXT("BehaviorGroup=");
	S += UE::NeonAI::EnumToString(BehaviorStateGroup);
	S += TEXT(" | Behavior=");
	S += UE::NeonAI::EnumToString(BehaviorState);
	S += TEXT(" | LifeCycle=");
	S += UE::NeonAI::EnumToString(LifeCycleState);
	S += TEXT(" | ");

	// Abnormal flags
	{
		TArray<TPair<uint64, const TCHAR*>> Table;
		Table.Emplace(static_cast<uint64>(ENeonAIAbnormalState::HitLevel1), TEXT("HitLevel1"));
		Table.Emplace(static_cast<uint64>(ENeonAIAbnormalState::HitLevel2), TEXT("HitLevel2"));
		Table.Emplace(static_cast<uint64>(ENeonAIAbnormalState::HitLevel3), TEXT("HitLevel3"));
		Table.Emplace(static_cast<uint64>(ENeonAIAbnormalState::Stun), TEXT("Stun"));
		Table.Emplace(static_cast<uint64>(ENeonAIAbnormalState::Poison), TEXT("Poison"));
		UE::NeonAI::AppendFlags(S, TEXT("Abnormal="), static_cast<uint32>(AbnormalState), Table);
	}

	S += TEXT(" | ");

	// OutOfLogicControl flags
	{
		TArray<TPair<uint64, const TCHAR*>> Table;
		Table.Emplace(static_cast<uint64>(ENeonAIOutOfLogicControlState::OutOfNav), TEXT("OutOfNav"));
		UE::NeonAI::AppendFlags(S, TEXT("OutOfLogic="), static_cast<uint8>(OutOfLogicControlState), Table);
	}

	return S;
}

void UNeonAIStateManageComponent::DisplayDebug(class UCanvas* Canvas, const class FDebugDisplayInfo& DebugDisplay, float& YL, float& YPos)
{
	if (!DebugDisplay.IsDisplayOn(TEXT("NeonAI")))
	{
		return;
	}
	
	FDisplayDebugManager& DisplayDebugManager = Canvas->DisplayDebugManager;
	DisplayDebugManager.SetDrawColor(FColor(255, 255, 0));
	DisplayDebugManager.DrawString(FString(TEXT("<<<< NeonAI State Manage >>>>")));
	
	ANeonAICharacter* AIChar = GetAICharacter();
	if (!AIChar)
	{
		DisplayDebugManager.SetDrawColor(FColor::Red);
		DisplayDebugManager.DrawString(TEXT("No AI Character"));
		return;
	}

	// 基础状态组信息
	DisplayDebugManager.SetDrawColor(FColor(255, 255, 0));
	DisplayDebugManager.DrawString(FString::Printf(TEXT("AI Name: %s"), *AIChar->GetName()));
	
	// 行为状态组
	DisplayDebugManager.DrawString(FString::Printf(TEXT("Behavior State Group: %s"),
		*UE::NeonAI::EnumToString(BehaviorStateGroup)));
	
	// 行为状态
	DisplayDebugManager.DrawString(FString::Printf(TEXT("Behavior State: %s"),
		*UE::NeonAI::EnumToString(BehaviorState)));
	
	// 生命周期状态
	DisplayDebugManager.DrawString(FString::Printf(TEXT("Life Cycle State: %s"),
		*UE::NeonAI::EnumToString(LifeCycleState)));
	
	// 异常状态（标志位）
	{
		TArray<FString> AbnormalStateLabels;
		if (EnumHasAnyFlags(AbnormalState, ENeonAIAbnormalState::HitLevel1))
		{
			AbnormalStateLabels.Add(TEXT("HitLevel1"));
		}
		if (EnumHasAnyFlags(AbnormalState, ENeonAIAbnormalState::HitLevel2))
		{
			AbnormalStateLabels.Add(TEXT("HitLevel2"));
		}
		if (EnumHasAnyFlags(AbnormalState, ENeonAIAbnormalState::HitLevel3))
		{
			AbnormalStateLabels.Add(TEXT("HitLevel3"));
		}
		if (EnumHasAnyFlags(AbnormalState, ENeonAIAbnormalState::Stun))
		{
			AbnormalStateLabels.Add(TEXT("Stun"));
		}
		if (EnumHasAnyFlags(AbnormalState, ENeonAIAbnormalState::Poison))
		{
			AbnormalStateLabels.Add(TEXT("Poison"));
		}
		
		FString AbnormalStateStr = TEXT("Abnormal States: ");
		if (AbnormalStateLabels.Num() > 0)
		{
			AbnormalStateStr += FString::Join(AbnormalStateLabels, TEXT(", "));
		}
		else
		{
			AbnormalStateStr += TEXT("None");
		}
		DisplayDebugManager.DrawString(AbnormalStateStr);
	}
	
	// 逻辑失控状态
	{
		FString OutOfLogicStr = TEXT("Out Of Logic Control: ");
		if (EnumHasAnyFlags(OutOfLogicControlState, ENeonAIOutOfLogicControlState::OutOfNav))
		{
			OutOfLogicStr += TEXT("OutOfNav");
		}
		else
		{
			OutOfLogicStr += TEXT("None");
		}
		DisplayDebugManager.DrawString(OutOfLogicStr);
	}
	
	// 行为状态策略
	DisplayDebugManager.DrawString(FString::Printf(TEXT("Patrol Behavior Strategy: %s"),
		*UE::NeonAI::EnumToString(PatrolBehaviorStrategy)));
	DisplayDebugManager.DrawString(FString::Printf(TEXT("Combat Behavior Strategy: %s"),
		*UE::NeonAI::EnumToString(CombatBehaviorStrategy)));
	
	// State Tree 状态
	DisplayDebugManager.DrawString(FString::Printf(TEXT("Behavior State Tree Running: %s"),
		bIsRunningBehaviorStateTree ? TEXT("True") : TEXT("False")));
	DisplayDebugManager.DrawString(FString::Printf(TEXT("Behavior State Tree Paused: %s"),
		bIsPausedBehaviorStateTree ? TEXT("True") : TEXT("False")));
	
	// 完整状态字符串
	DisplayDebugManager.DrawString(FString::Printf(TEXT("State Debug String: %s"), *GetStateDebugString()));
}

void UNeonAIStateManageComponent::BeginPlay()
{
	Super::BeginPlay();
	if (bStartBehaviorStateTreeAutomatically && HasAuthority())
	{
		StartBehaviorStateTree();
	}
}

void UNeonAIStateManageComponent::InitializeComponent()
{
	Super::InitializeComponent();
	ValidateStateTreeReference();
	InitializeAllStateTrees();
}

void UNeonAIStateManageComponent::TickComponent(float DeltaTime, enum ELevelTick TickType,
                                                FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (HasAuthority())
	{
		TickBehaviorStateTree(DeltaTime);
	}
}

void UNeonAIStateManageComponent::GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	FDoRepLifetimeParams SharedParams;
	SharedParams.bIsPushBased = true;
	//DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, StateCollection, SharedParams);
	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, BehaviorStateGroup, SharedParams);
	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, BehaviorState, SharedParams);
	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, LifeCycleState, SharedParams);
	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, AbnormalState, SharedParams);
	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, OutOfLogicControlState, SharedParams);
}

void UNeonAIStateManageComponent::OnRegister()
{
	Super::OnRegister();
	AICharacter = Cast<ANeonAICharacter>(GetOwner());
	if (AICharacter && AICharacter->GetAIStateManageComponent() == nullptr)
	{
		AICharacter->SetAIStateManageComponent(this);
	}
}

void UNeonAIStateManageComponent::OnUnregister()
{
	if (AICharacter && AICharacter->GetAIStateManageComponent() == this)
	{
		AICharacter->SetAIStateManageComponent(nullptr);
	}
	AICharacter = nullptr;
	Super::OnUnregister();
}

void UNeonAIStateManageComponent::PrepareForGame(const ENeonPoolingRequestType PoolingRequestType)
{
	NeonPool_ResetTickFromCDO(this, false);
	SetComponentTickEnabled(true);
	NEON_UE_LOG(this, LogNeonAIState, Log, TEXT("%s PrepareForGame: PoolingRequestType=%s"), *GetNameSafe(GetOwner()), *UE::NeonAI::EnumToString(PoolingRequestType));
}

void UNeonAIStateManageComponent::PrepareForPooling(const ENeonPoolingRequestType PoolingRequestType)
{
	bool bAuthority = PoolingRequestType == ENeonPoolingRequestType::Authority;
	if (bAuthority)
	{
		ResetStateCollection();
		ResetAllStateTrees();
		SetOverrideBehaviorStateInfo(FNeonAIBehaviorStateRuntimeOverrideInfo());
	}
	SetComponentTickEnabled(false);
	NEON_UE_LOG(this, LogNeonAIState, Log, TEXT("%s PrepareForPooling: PoolingRequestType=%s"), *GetNameSafe(GetOwner()), *UE::NeonAI::EnumToString(PoolingRequestType));
}

// void UNeonAIStateManageComponent::OnRep_StateCollection(const FNeonAIStateCollection& LastStateCollection)
// {
// 	NEON_UE_LOG(this, LogNeonAIState, Log, TEXT("%s OnRep_StateCollection: \n %s"), *StateCollection.ToDebugString());
// 	
// }

void UNeonAIStateManageComponent::ResetStateCollection()
{
	if (!HasAuthority())
	{
		return;
	}
	// StateCollection.ResetStateCollection();
	const ENeonAIBehaviorStateGroup OldBehaviorStateGroup = BehaviorStateGroup;
	BehaviorStateGroup = ENeonAIBehaviorStateGroup::Relax;
	MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, BehaviorStateGroup, this);
	if (OldBehaviorStateGroup != BehaviorStateGroup)
	{
		BroadcastBehaviorStateGroupChanged(OldBehaviorStateGroup, BehaviorStateGroup);
	}

	const ENeonAIBehaviorState OldBehaviorState = BehaviorState;
	BehaviorState = ENeonAIBehaviorState::Idle;
	MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, BehaviorState, this);
	if (OldBehaviorState != BehaviorState)
	{
		BroadcastBehaviorStateChanged(OldBehaviorState, BehaviorState);
	}

	LifeCycleState = ENeonAILifeCycleState::None;
	MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, LifeCycleState, this);
	AbnormalState = ENeonAIAbnormalState::None;
	MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, AbnormalState, this);
	OutOfLogicControlState = ENeonAIOutOfLogicControlState::None;
	MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, OutOfLogicControlState, this);
	
	NEON_UE_LOG(this, LogNeonAIState, Log, TEXT("%s ResetStateCollection"), *GetDebugName());
}

void UNeonAIStateManageComponent::OnRep_BehaviorStateGroup(const ENeonAIBehaviorStateGroup OldBehaviorStateGroup)
{
	NEON_UE_LOG(this, LogNeonAIState, Log, TEXT("%s OnRep_BehaviorStateGroup: %s -> %s"), *GetDebugName(), *UE::NeonAI::EnumToString(OldBehaviorStateGroup), *UE::NeonAI::EnumToString(BehaviorStateGroup));
	BroadcastBehaviorStateGroupChanged(OldBehaviorStateGroup, BehaviorStateGroup);
}

void UNeonAIStateManageComponent::OnRep_BehaviorState(const ENeonAIBehaviorState OldBehaviorState)
{
	NEON_UE_LOG(this, LogNeonAIState, Log, TEXT("%s OnRep_BehaviorState: %s -> %s"), *GetDebugName(), *UE::NeonAI::EnumToString(OldBehaviorState), *UE::NeonAI::EnumToString(BehaviorState));
	BroadcastBehaviorStateChanged(OldBehaviorState, BehaviorState);
}

void UNeonAIStateManageComponent::OnRep_LifeCycleState(const ENeonAILifeCycleState OldLifeCycleState)
{
	NEON_UE_LOG(this, LogNeonAIState, Log, TEXT("%s OnRep_LifeCycleState: %s -> %s"), *GetDebugName(), *UE::NeonAI::EnumToString(OldLifeCycleState), *UE::NeonAI::EnumToString(LifeCycleState));
}

void UNeonAIStateManageComponent::OnRep_AbnormalState(const ENeonAIAbnormalState OldAbnormalState)
{
	// 标志枚举组合，打印掩码值更直观
	NEON_UE_LOG(this, LogNeonAIState, Log, TEXT("%s OnRep_AbnormalState: 0x%08x -> 0x%08x"), *GetDebugName(), static_cast<uint32>(OldAbnormalState), static_cast<uint32>(AbnormalState));
}

void UNeonAIStateManageComponent::OnRep_OutOfLogicControlState(const ENeonAIOutOfLogicControlState OldOutOfLogicControlState)
{
	// 标志枚举组合，打印掩码值
	NEON_UE_LOG(this, LogNeonAIState, Log, TEXT("%s OnRep_OutOfLogicControlState: 0x%02x -> 0x%02x"), *GetDebugName(), static_cast<uint8>(OldOutOfLogicControlState), static_cast<uint8>(OutOfLogicControlState));
}

#pragma region Behavior State Detail

void UNeonAIStateManageComponent::SetPatrolBehaviorStrategy(ENeonAIPatrolBehaviorStrategy NewStrategy)
{
	if (HasAuthority() && PatrolBehaviorStrategy != NewStrategy)
	{
		NEON_UE_LOG(this, LogNeonAIState, Log, TEXT("%s SetPatrolBehaviorStrategy: %s -> %s"), *GetNameSafe(GetOwner()), *UE::NeonAI::EnumToString(PatrolBehaviorStrategy), *UE::NeonAI::EnumToString(NewStrategy));
		PatrolBehaviorStrategy = NewStrategy;
	}
}

void UNeonAIStateManageComponent::SetCombatBehaviorStrategy(ENeonAICombatBehaviorStrategy NewStrategy)
{
	if (HasAuthority() && CombatBehaviorStrategy != NewStrategy)
	{
		NEON_UE_LOG(this, LogNeonAIState, Log, TEXT("%s SetCombatBehaviorStrategy: %s -> %s"), *GetNameSafe(GetOwner()), *UE::NeonAI::EnumToString(CombatBehaviorStrategy), *UE::NeonAI::EnumToString(NewStrategy));
		CombatBehaviorStrategy = NewStrategy;
	}
}

#pragma endregion

#pragma region State Tree

void UNeonAIStateManageComponent::DisableStateTreeTick()
{
	if (IsComponentTickEnabled())
	{
		SetComponentTickEnabled(false);
	}
}

void UNeonAIStateManageComponent::ScheduleStateTreeTickFrame(const FStateTreeScheduledTick& NextTick)
{
	const bool bIsRunning = bIsRunningBehaviorStateTree;
	const bool bIsPaused = bIsPausedBehaviorStateTree;
	if (bIsRunning && !bIsPaused)
	{
		// if (!UE::GameplayStateTree::Private::bScheduledTickAllowed)
		// {
		// 	// Make sure the component tick is enabled. It ticks every frames.
		// 	if (!IsComponentTickEnabled())
		// 	{
		// 		SetComponentTickEnabled(true);
		// 	}
		// 	return;
		// }

		if (NextTick.ShouldSleep())
		{
			if (IsComponentTickEnabled())
			{
				SetComponentTickEnabled(false);
			}
		}
		else
		{
			if (!IsComponentTickEnabled())
			{
				SetComponentTickEnabled(true);
			}

			if (NextTick.ShouldTickEveryFrames())
			{
				SetComponentTickIntervalAndCooldown(0.0f);
			}
			else
			{
				// We need to force a small dt to tell the TickTaskManager we might not want to be tick every frame.
				const float FORCE_TICK_INTERVAL_DT = UE_KINDA_SMALL_NUMBER;
				const float NextTickDeltaTime = !NextTick.ShouldTickOnceNextFrame() ? NextTick.GetTickRate() : FORCE_TICK_INTERVAL_DT;
				if (!FMath::IsNearlyEqual(GetComponentTickInterval(), NextTickDeltaTime))
				{
					SetComponentTickIntervalAndCooldown(NextTickDeltaTime);
				}
			}
		}
	}
	else
	{
		if (IsComponentTickEnabled())
		{
			SetComponentTickEnabled(false);
		}
	}
}

void UNeonAIStateManageComponent::ConditionalEnableStateTreeTick()
{
	NEON_UE_LOG(this, LogNeonAIState, Log, TEXT("%hs: EnabledTick manually."), __FUNCTION__);
	ScheduleStateTreeTickFrame(FStateTreeScheduledTick::MakeNextFrame());
}

void UNeonAIStateManageComponent::ApplyBehaviorStateConfig(UNeonAIBehaviorStateData* BehaviorStateConfig)
{
	if (BehaviorStateConfig)
	{
		if (BehaviorStateConfig->BehaviorStateTreeReference.IsValid())
		{
			SetBehaviorStateTreeReference(BehaviorStateConfig->BehaviorStateTreeReference);
			NEON_UE_LOG(this, LogNeonAIState, Log, TEXT("%hs, SetBehaviorStateTreeReference: %s"), __FUNCTION__,
				*GetNameSafe(BehaviorStateConfig->BehaviorStateTreeReference.GetStateTree()));
		}
	}
}

void UNeonAIStateManageComponent::InitializeAllStateTrees()
{
	StateTreeEnableStatusArray.Empty();
	StateTreeEnableStatusArray.AddZeroed(int32(ENeonAIStateManageTreeType::Max));
}

void UNeonAIStateManageComponent::EnableStateTreeTick()
{
	if (!IsComponentTickEnabled())
	{
		SetComponentTickEnabled(true);
	}
}


void UNeonAIStateManageComponent::ResetAllStateTrees()
{
	if (!HasAuthority())
	{
		return;
	}
	ResetBehaviorStateTree();
	for (int32 i = 0; i < StateTreeEnableStatusArray.Num(); i++)
	{
		StateTreeEnableStatusArray[i] = 0;
	}
}

// TODO: 后续多个状态控制树并行时使用
void UNeonAIStateManageComponent::TickAllStateTrees(const float DeltaTime)
{
	// bool bHasTickState = false;
	// int32 BehaviorStateTreeIndex = int32(ENeonAIStateManageTreeType::BehaviorTree);
	// if (StateTreeEnableStatusArray.IsValidIndex(BehaviorStateTreeIndex) && StateTreeEnableStatusArray[BehaviorStateTreeIndex])
	// {
	// 	TickBehaviorStateTree(DeltaTime);
	// 	bHasTickState = false;
	// }
	// if (!bHasTickState)
	// {
	// 	DisableStateTreeTick(ENeonAIStateManageTreeType::Max);
	// }
}

#pragma endregion

#pragma region Behavior State

void UNeonAIStateManageComponent::SetBehaviorStateTreeReference(FStateTreeReference NewBehaviorStateTreeReference)
{
	if (!HasAuthority())
	{
		return;
	}

	if (BehaviorStateTreeRef.IsValid())
	{
		// Can't change the StateTreeRef on a running tree. It might change the instance data while running tasks.
		FStateTreeReadOnlyExecutionContext Context(GetOwner(), BehaviorStateTreeRef.GetStateTree(), BehaviorStateInstanceData);
		if (Context.GetStateTreeRunStatus() == EStateTreeRunStatus::Running)
		{
			NEON_UE_LOG(this, LogNeonAIState, Warning, TEXT("%hs : Trying to change the state tree on a running instance."), __FUNCTION__);
			return;
		}
	}

	BehaviorStateTreeRef = MoveTemp(NewBehaviorStateTreeReference);

	if (BehaviorStateTreeRef.GetStateTree() != nullptr)
	{
		TValueOrError<void, FString> ValidResult = HasValidStateTreeReference();
		if (ValidResult.HasError())
		{
			NEON_UE_LOG(this, LogNeonAIState, Warning, TEXT("%hs: %s."), __FUNCTION__, *ValidResult.GetError());
			BehaviorStateTreeRef = FStateTreeReference();
		}
	}
}

TSubclassOf<UStateTreeSchema> UNeonAIStateManageComponent::GetSchema() const
{
	return UNeonAIStateManageSchema::StaticClass();
}

void UNeonAIStateManageComponent::ValidateStateTreeReference()
{
	TValueOrError<void, FString> ValidResult = HasValidStateTreeReference();
	if (ValidResult.HasError())
	{
		NEON_UE_LOG(this, LogNeonAIState, Error, TEXT("%hs: %s. Cannot initialize."), __FUNCTION__, * ValidResult.GetError());
		return;
	}

	const FStateTreeExecutionContext Context(*GetOwner(), *BehaviorStateTreeRef.GetStateTree(), BehaviorStateInstanceData);
	if (!Context.IsValid())
	{
		NEON_UE_LOG(this, LogNeonAIState, Error, TEXT("%hs: Failed to init StateTreeContext."), __FUNCTION__);
		return;
	}
}

TValueOrError<void, FString> UNeonAIStateManageComponent::HasValidStateTreeReference() const
{
	if (!BehaviorStateTreeRef.IsValid())
	{
		return MakeError(TEXT("The State Tree asset is not set."));
	}

	if (BehaviorStateTreeRef.GetStateTree()->GetSchema() == nullptr
		|| !BehaviorStateTreeRef.GetStateTree()->GetSchema()->GetClass()->IsChildOf(UNeonAIStateManageSchema::StaticClass()))
	{
		return MakeError(TEXT("The State Tree schema is not compatible."));
	}

	return MakeValue();
}

void UNeonAIStateManageComponent::SendBehaviorStateTreeEvent(const FStateTreeEvent& Event)
{
	if (!HasAuthority())
	{
		return;
	}
	SendBehaviorStateTreeEvent(Event.Tag, Event.Payload, Event.Origin);
}

void UNeonAIStateManageComponent::SendBehaviorStateTreeEvent(const FGameplayTag Tag, const FConstStructView Payload,
	const FName Origin)
{
	if (!HasAuthority())
	{
		return;
	}

	if (!BehaviorStateTreeRef.IsValid())
	{
		NEON_UE_LOG(this, LogNeonAIState, Warning, TEXT("%hs: Trying to send event to State Tree component with invalid asset."), __FUNCTION__);
		return;
	}

	FStateTreeMinimalExecutionContext Context(GetOwner(), BehaviorStateTreeRef.GetStateTree(), BehaviorStateInstanceData);
	Context.SendEvent(Tag, Payload, Origin);
}

bool UNeonAIStateManageComponent::SetBehaviorStateContextRequirements(FStateTreeExecutionContext& Context,
	bool bLogErrors)
{
	Context.SetLinkedStateTreeOverrides(LinkedBehaviorStateTreeOverrides);
	Context.SetCollectExternalDataCallback(FOnCollectStateTreeExternalData::CreateUObject(this, &UNeonAIStateManageComponent::CollectBehaviorStateExternalData));
	return UNeonAIStateManageSchema::SetContextRequirements(*this, Context);
}

bool UNeonAIStateManageComponent::CollectBehaviorStateExternalData(const FStateTreeExecutionContext& Context,
	const UStateTree* StateTree, TArrayView<const FStateTreeExternalDataDesc> Descs,
	TArrayView<FStateTreeDataView> OutDataViews) const
{
	if (!HasAuthority())
	{
		return false;
	}
	return UNeonAIStateManageSchema::CollectExternalData(Context, StateTree, Descs, OutDataViews);
}

void UNeonAIStateManageComponent::StartBehaviorStateTree()
{
	if (!HasAuthority())
	{
		return;
	}

	bIsRunningBehaviorStateTree = false;

	if (HasValidStateTreeReference().HasError())
	{
		DisableStateTreeTick();
		return;
	}

	FStateTreeExecutionContext Context(*GetOwner(), *BehaviorStateTreeRef.GetStateTree(), BehaviorStateInstanceData);
	if (SetBehaviorStateContextRequirements(Context))
	{
		const EStateTreeRunStatus PreviousRunStatus = Context.GetStateTreeRunStatus();

		FNeonAIStateManageComponentExecutionExtension Extension;
		Extension.Component = this;
		const EStateTreeRunStatus CurrentRunStatus = Context.Start(FStateTreeExecutionContext::FStartParameters
			{
				.GlobalParameters = &BehaviorStateTreeRef.GetParameters(),
				.ExecutionExtension = TInstancedStruct<FNeonAIStateManageComponentExecutionExtension>::Make(MoveTemp(Extension))
			});

		bIsRunningBehaviorStateTree = CurrentRunStatus == EStateTreeRunStatus::Running;
		ScheduleStateTreeTickFrame(Context.GetNextScheduledTick());
		// ScheduleTickFrame(Context.GetNextScheduledTick());
		// if (CurrentRunStatus != PreviousRunStatus)
		// {
		// 	OnStateTreeRunStatusChanged.Broadcast(CurrentRunStatus);
		// }

		if (!bIsRunningBehaviorStateTree)
		{
			UE_VLOG(GetOwner(), LogNeonAI, Error, TEXT("%hs: %s. StateTree run failed."), __FUNCTION__, *GetNameSafe(GetOwner()));
		}
	}
	else
	{
		DisableStateTreeTick();
	}
}

void UNeonAIStateManageComponent::PauseBehaviorStateTree(const FString& Reason)
{
	if (!HasAuthority())
	{
		return;
	}
	NEON_UE_LOG(this, LogNeonAIState, Log, TEXT("%hs: Execution updates: PAUSED (%s)"), __FUNCTION__, *Reason);
	bIsPausedBehaviorStateTree = true;

	DisableStateTreeTick();
}

void UNeonAIStateManageComponent::ResumeBehaviorStateTree(const FString& Reason)
{
	if (!HasAuthority())
	{
		return;
	}
	NEON_UE_LOG(this, LogNeonAIState, Log, TEXT("%hs: Execution updates: RESUMED (%s)"), __FUNCTION__, *Reason);
	bIsPausedBehaviorStateTree = false;
	if (bIsRunningBehaviorStateTree)
	{
		FStateTreeMinimalExecutionContext Context(GetOwner(), BehaviorStateTreeRef.GetStateTree(), BehaviorStateInstanceData);
		ScheduleStateTreeTickFrame(Context.GetNextScheduledTick());
	}
	else
	{
		DisableStateTreeTick();
	}
}

void UNeonAIStateManageComponent::StopBehaviorStateTree()
{
	if (!bIsRunningBehaviorStateTree || !HasAuthority())
	{
		return;
	}
	bIsRunningBehaviorStateTree = false;
	DisableStateTreeTick();
	if (!BehaviorStateTreeRef.IsValid())
	{
		NEON_UE_LOG(this, LogNeonAIState, Warning, TEXT("%hs: Trying to stop State Tree component with invalid asset."), __FUNCTION__);
		return;
	}

	FStateTreeExecutionContext Context(*GetOwner(), *BehaviorStateTreeRef.GetStateTree(), BehaviorStateInstanceData);
	if (SetBehaviorStateContextRequirements(Context))
	{
		const EStateTreeRunStatus PreviousRunStatus = Context.GetStateTreeRunStatus();
		const EStateTreeRunStatus CurrentRunStatus = Context.Stop();

		bool bIsRunning = CurrentRunStatus == EStateTreeRunStatus::Running;
		// ScheduleTickFrame(Context.GetNextScheduledTick());
		// if (CurrentRunStatus != PreviousRunStatus)
		// {
		// 	OnStateTreeRunStatusChanged.Broadcast(CurrentRunStatus);
		// }

		if (bIsRunning)
		{
			UE_VLOG(GetOwner(), LogNeonAI, Error, TEXT("%hs: %s. StateTree stop failed."), __FUNCTION__, *GetNameSafe(GetOwner()));
		}
	}
}

void UNeonAIStateManageComponent::SetOverrideBehaviorStateInfo(
	const FNeonAIBehaviorStateRuntimeOverrideInfo& NewOverrideDesc)
{
	if (HasAuthority())
	{
		OverrideBehaviorStateInfo = NewOverrideDesc;
	}
}

void UNeonAIStateManageComponent::ResetBehaviorStateTree()
{
	StopBehaviorStateTree();
}

void UNeonAIStateManageComponent::TickBehaviorStateTree(const float DeltaTime)
{
	if (!bIsRunningBehaviorStateTree || bIsPausedBehaviorStateTree)
	{
		NEON_UE_LOG(this, LogNeonAIState, Warning, TEXT("%hs: Ticking a paused or a not running State Tree component."), __FUNCTION__);
		DisableStateTreeTick();
		return;
	}

	if (!BehaviorStateTreeRef.IsValid())
	{
		NEON_UE_LOG(this, LogNeonAIState, Warning, TEXT("%hs: Trying to tick State Tree component with invalid asset."), __FUNCTION__);
		DisableStateTreeTick();
		return;
	}
	
	FStateTreeExecutionContext Context(*GetOwner(), *BehaviorStateTreeRef.GetStateTree(), BehaviorStateInstanceData);
	const bool bValidContextRequirements = SetBehaviorStateContextRequirements(Context);
	ensureMsgf(bValidContextRequirements, TEXT("The tree started with a valid context and it's now invalid."));
	if (bValidContextRequirements)
	{
		const EStateTreeRunStatus PreviousRunStatus = Context.GetStateTreeRunStatus();
		const EStateTreeRunStatus CurrentRunStatus = Context.Tick(DeltaTime);
		// TODO: Tick频率的修改会与Significance冲突，后续考虑如何解决
		ScheduleStateTreeTickFrame(Context.GetNextScheduledTick());
		// if (CurrentRunStatus != PreviousRunStatus)
		// {
		// 	OnStateTreeRunStatusChanged.Broadcast(CurrentRunStatus);
		// }	
	}
	else
	{
		DisableStateTreeTick();
	}
}

FString UNeonAIStateManageComponent::GetDebugName() const
{
	return FString::Printf(TEXT("%s"), *GetNameSafe(GetOwner()));
}

#pragma endregion
