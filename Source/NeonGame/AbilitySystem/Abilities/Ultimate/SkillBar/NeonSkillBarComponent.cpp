// Copyright Epic Games, Inc. All Rights Reserved.

#include "NeonSkillBarComponent.h"
#include "NativeGameplayTags.h"
#include "Net/UnrealNetwork.h"
#include "AbilitySystem/LyraAbilitySystemComponent.h"
#include "Equipment/LyraEquipmentDefinition.h"
#include "Equipment/LyraEquipmentManagerComponent.h"
#include "Equipment/LyraQuickBarComponent.h"
#include "GameFramework/GameplayMessageSubsystem.h"
#include "GameFramework/Pawn.h"
#include "Inventory/InventoryFragment_EquippableItem.h"
#include "Inventory/InventoryFragment_SkillItem.h"
#include "Item/ItemData.h"
#include "LyraLogChannels.h"
#include "Player/LyraPlayerController.h"
#include "UIExtensionSystem.h"
#include "TimerManager.h"
#include "AbilitySystem/NeonAbilitySystemBlueprintLibrary.h"
#include "AbilitySystem/Abilities/NeonSkillGameplayAbilityBase.h"
#include "Interaction/LyraInteractionDurationMessage.h"
#include "Player/NeonHeroSkillDefine.h"
#include "Tools/NeonGameplayGlobalGameSetting.h"
#include "ScriptSystem/NeonClientScriptSystemMgr.h"
#include "CppCallAsFunc/ClientCppCallAs.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(NeonSkillBarComponent)

class FLifetimeProperty;
class ULyraEquipmentDefinition;

UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_Neon_SkillBar_Message_SlotsChanged, "Neon.SkillBar.Message.SlotsChanged");
UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_Neon_SkillBar_Message_ActiveIndexChanged, "Neon.SkillBar.Message.ActiveIndexChanged");
UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_Neon_SkillBar_Message_UltChargesChanged, "Neon.SkillBar.Message.UltChargesChanged");
UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_Neon_SkillBar_Message_UltChargesRechargeDuration, "Neon.SkillBar.Message.UltChargesRechargeDuration");


UNeonSkillBarComponent::UNeonSkillBarComponent(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	SetIsReplicatedByDefault(true);	
}

void UNeonSkillBarComponent::LocalHandleActiveSlotIndex(int32 NewIndex, bool bIsPressed)
{
	if (Slots.IsEmpty() || !Slots.IsValidIndex(NewIndex))
	{
		return;
	}

	const ULyraInventoryItemInstance* ItemInstance = Slots[NewIndex];
	if (!ItemInstance)
	{
		return;
	}

	const UInventoryFragment_SkillItem* SkillItem = ItemInstance->FindFragmentByClass<UInventoryFragment_SkillItem>();
	if (!SkillItem)
	{
		return;
	}

	if (SkillItem->bIsLocalPredictionSkill && !SkillItem->AbilitySetsToGrant.IsEmpty() && GetAbilitySystemComponent())
	{// 本地预测技能 && 技能道具拥有GA   替换技能与核心技能会进入该分支
		if (const ULyraAbilitySet* AbilitySet = SkillItem->AbilitySetsToGrant[0].Get())
		{//默认读取首个AbilitySet
			FGameplayTag PredictInputTag = AbilitySet->GetFirstInputTag();
			if (PredictInputTag.IsValid())
			{
				if (bIsPressed)
				{
					// 按键按下
					GetAbilitySystemComponent()->AbilityInputTagPressed(PredictInputTag);
					UE_LOG(LogNeonSkill, Log, TEXT("LocalHandleActiveSlotIndex InputTagPressed SlotIndex: %d"), NewIndex);
				}
				else
				{
					// 按键释放
					GetAbilitySystemComponent()->AbilityInputTagReleased(PredictInputTag);
				}
			}
		}
	}
	else if(static_cast<ENeonHeroSkillType>(NewIndex) == ENeonHeroSkillType::HST_Ultimate)
	{// 战略大招技能会进入此分支
		// 战略大招没有剩余次数
		if (!HasUltCharges())
		{
			return;
		}
		
		// 仅监听按下事件
		if (bIsPressed)
		{
			if (ActiveSlotIndex != static_cast<int32>(ENeonHeroSkillType::HST_Ultimate))
			{
				// 装载技能武器实例, 后续技能的激活与该技能道具关联
				TryActivateEquipAbility(NewIndex);
			}
			else
			{
				// 再次按下时, 卸载技能武器实例, ActiveSlotIndex会被设为-1
				RemoveActiveSkillInst();
			}
		}
	}
}

void UNeonSkillBarComponent::BeginPlay()
{
	Super::BeginPlay();

	GrantedAbilitySets.Empty();

	NumSlots = 4;

	if (IsLocalController())
	{
		// 设置定时器, 检查UI是否挂载完毕
		CooldownUIHandlers.AddDefaulted(NumSlots);
		GetWorldTimerManager().SetTimer(WidgetBindTimerHandle, this, &ThisClass::CheckWidgetBind, 0.5, true);
	}
}

void UNeonSkillBarComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (IsLocalController())
	{
		UnregisterHUDExtension();
		
		// 清理定时器
		if (WidgetBindTimerHandle.IsValid())
		{
			GetWorldTimerManager().ClearTimer(WidgetBindTimerHandle);
		}
	}
	
	GrantedAbilitySets.Empty();

	// 清理定时器
	if (UnequipItemTimerHandle.IsValid())
	{
		GetWorldTimerManager().ClearTimer(UnequipItemTimerHandle);
	}

	// 事件监听解注册
	UGameplayMessageSubsystem& MessageSubsystem = UGameplayMessageSubsystem::Get(this);
	MessageSubsystem.UnregisterListener(CooldownReductionEventHandle);

	Super::EndPlay(EndPlayReason);
}

void UNeonSkillBarComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ThisClass, TotalUltChargesRemaining);
	DOREPLIFETIME(ThisClass, MaxUltCharges);
	DOREPLIFETIME(ThisClass, bUltiSkillInCharging);
}

void UNeonSkillBarComponent::SetActiveSlotIndexForEquipInner(int32 Index,bool bForceChangeOldToBack)
{
	if (Slots.IsValidIndex(Index))
	{
		// 判断技能道具是否占手
		if (GetSkillItemIsbOccupyHand(Slots[Index]))
		{
			if (ULyraEquipmentManagerComponent* EquipmentManager = FindEquipmentManager())
			{
				ULyraEquipmentInstance* EquipInstance = EquipmentManager->GetBarEquipmentIntance(this, Index);
				if (EquipInstance)
				{
					// 将技能道具压入武器堆栈
					EquipmentManager->Client_PushEquipment(
						ENeonEquipmentStackID::MainHand,
						ENeonEquipmentStackSource::SkillBar,
						this, Index, Slots[Index],
						EquipInstance,bForceChangeOldToBack);
				}
			}
		}
	}

	Super::SetActiveSlotIndexForEquipInner(Index,bForceChangeOldToBack);
}

ULyraEquipmentManagerComponent* UNeonSkillBarComponent::FindEquipmentManager() const
{
	if (APawn* Pawn = GetPawn<APawn>())
	{
		return Pawn->FindComponentByClass<ULyraEquipmentManagerComponent>();
	}
	
	return nullptr;
}

bool UNeonSkillBarComponent::GetSkillItemIsbOccupyHand(ULyraInventoryItemInstance* SkillItem)
{
	if (!SkillItem)
	{
		UE_LOG(LogNeonSkill, Warning, TEXT("SkillItem is nullptr"));
		return false;
	}

	//判断技能道具是否占手
	const UInventoryFragment_SkillItem* SkillInfo = SkillItem->FindFragmentByClass<UInventoryFragment_SkillItem>();
	if (SkillInfo && !SkillInfo->bOccupyHand)
	{
		UE_LOG(LogNeonSkill, Log, TEXT("SkillItem %s not Occupy Hand, return"), *GetNameSafe(SkillItem));
		return false;
	}

	return true;
}

void UNeonSkillBarComponent::AddItemToSlot(int32 SlotIndex, ULyraInventoryItemInstance* Item)
{
	// 常规添加流程
	Super::AddItemToSlot(SlotIndex, Item);

	// 初始化技能道具
	if (Slots.IsValidIndex(SlotIndex) && IsValid(Item))
	{
		if (IsValid(Slots[SlotIndex]))
		{
			InitSkillItem(SlotIndex, Item);
		}
	}
}

ULyraInventoryItemInstance* UNeonSkillBarComponent::RemoveItemFromSlot(int32 SlotIndex)
{
	// 移除技能道具相关逻辑
	RemoveSkillItem(SlotIndex);

	ULyraInventoryItemInstance* Result = Super::RemoveItemFromSlot(SlotIndex);

	if (Result != nullptr)
	{
		// RPC: DS to Client
		RemoveItemCooldownUI(SlotIndex);
	}

	return Result;
}

ULyraAbilitySystemComponent* UNeonSkillBarComponent::GetAbilitySystemComponent() const
{
	if (ALyraPlayerController* OwnerController = Cast<ALyraPlayerController>(GetOwner()))
	{
		return OwnerController->GetLyraAbilitySystemComponent();
	}

	return nullptr;
}

void UNeonSkillBarComponent::InitSkillItem(int32 SlotIndex, ULyraInventoryItemInstance* SkillItem)
{
	// DS侧逻辑
	if (!GetOwner() || !GetOwner()->HasAuthority() || SkillItem == nullptr)
	{
		return;
	}

	const UInventoryFragment_SkillItem* SkillInfo = SkillItem->FindFragmentByClass<UInventoryFragment_SkillItem>();
	if (!SkillInfo)
	{
		return;
	}
	
	// 战略大招为非本地预测技能
	if (SkillInfo->bIsUltimateSkill)
	{
		// 初始化战略大招使用次数
		InitUltCharges(SlotIndex, SkillInfo);
		return;
	}

	if (ULyraAbilitySystemComponent* ASC = GetAbilitySystemComponent())
	{
		for (const TObjectPtr<const ULyraAbilitySet>& AbilitySet : SkillInfo->AbilitySetsToGrant)
		{
			if (AbilitySet)
			{
				FLyraAbilitySet_GrantedHandles& GrantedHandles = GrantedAbilitySets.Add(AbilitySet);
				// 挂载普通技能道具GA, 后续该GA的触发由Q或E按键触发 
				AbilitySet->GiveToAbilitySystem(ASC, &GrantedHandles, GetOwner());
				UE_LOG(LogNeonSkill, Log, TEXT("Give SkillItem ablity to ASC, %s"), *GetPathNameSafe(AbilitySet));
			}
		}
	}
}

void UNeonSkillBarComponent::RemoveSkillItem(int32 SlotIndex)
{
	if (Slots.IsValidIndex(SlotIndex))
	{
		if (auto SkillItem = Slots[SlotIndex])
		{
			const UInventoryFragment_SkillItem* SkillInfo = SkillItem->FindFragmentByClass<UInventoryFragment_SkillItem>();
			if (!SkillInfo || SkillInfo->bIsUltimateSkill)
			{
				// 仅处理普通技能: 核心、替换、被动
				return;
			}

			if (ULyraAbilitySystemComponent* ASC = GetAbilitySystemComponent())
			{
				for (const TObjectPtr<const ULyraAbilitySet>& AbilitySet : SkillInfo->AbilitySetsToGrant)
				{
					if (AbilitySet)
					{
						FLyraAbilitySet_GrantedHandles* GrantedHandles = GrantedAbilitySets.Find(AbilitySet);
						if (GrantedHandles)
						{
							// 卸载普通技能道具GA 
							AbilitySet->RemoveFromAbilitySystem(ASC, GrantedHandles);
							UE_LOG(LogNeonSkill, Log, TEXT("Remove SkillItem ablity from ASC, %s"), *GetPathNameSafe(AbilitySet));
						}
						GrantedAbilitySets.Remove(AbilitySet);
					}
				}
			}
		}
	}
}

void UNeonSkillBarComponent::RegisterHUDExtension(int32 SlotIndex, ULyraInventoryItemInstance* SkillItem)
{
	if (!IsLocalController() || !GetWorld())
	{
		return;
	}

	if (!CooldownUIHandlers.IsValidIndex(SlotIndex) || CooldownUIHandlers[SlotIndex].IsValid())
	{
		return;
	}

	const UInventoryFragment_SkillItem* SkillInfo = SkillItem->FindFragmentByClass<UInventoryFragment_SkillItem>();
	if (!SkillInfo || SkillInfo->CDWidgetClass==nullptr || !SkillInfo->CDSlotID.IsValid())
	{
		return;
	}
	
	if (UUIExtensionSubsystem* UIExtensionSubsystem = GetWorld()->GetSubsystem<UUIExtensionSubsystem>())
	{
		CooldownUIHandlers[SlotIndex] = UIExtensionSubsystem->RegisterExtensionAsWidgetForContext(SkillInfo->CDSlotID, GetPlayer<ULocalPlayer>(), SkillInfo->CDWidgetClass, -1);
	}
}

void UNeonSkillBarComponent::UnregisterHUDExtension(int32 SlotIndex)
{
	if (!IsLocalController())
	{
		return;
	}

	if (SlotIndex != INDEX_NONE && CooldownUIHandlers.IsValidIndex(SlotIndex))
	{
		FUIExtensionHandle& Handler = CooldownUIHandlers[SlotIndex];
		if (Handler.IsValid())
		{
			Handler.Unregister();
			CooldownUIHandlers[SlotIndex] = FUIExtensionHandle();
		}
	}
	else
	{
		for (FUIExtensionHandle& Handler : CooldownUIHandlers)
		{
			if (Handler.IsValid())
			{
				Handler.Unregister();
			}
		}
		CooldownUIHandlers.Empty();
	}
}

void UNeonSkillBarComponent::OnRep_TotalUltChargesRemaining(int32 LastUltChargesRemaining)
{
	if (UGameplayMessageSubsystem::HasInstance(GetOwner()))
	{
		UGameplayMessageSubsystem& MessageSubsystem = UGameplayMessageSubsystem::Get(GetOwner());
		
		// SkillCDWidget消费, 扣减大招次数
		FNeonSkillBarUltChargesChangedMessage DurationMessage;
		DurationMessage.Owner = GetOwner();
		DurationMessage.CurUltChargesRemaining = TotalUltChargesRemaining;
		DurationMessage.bIsUltChargeRecharged = TotalUltChargesRemaining > LastUltChargesRemaining;
		MessageSubsystem.BroadcastMessage(TAG_Neon_SkillBar_Message_UltChargesChanged, DurationMessage);
	}
}

void UNeonSkillBarComponent::OnRepSlotsInner()
{
	Super::OnRepSlotsInner();

	RefreshSkillInfo();

	// 重置激活插槽ID
	ActiveSlotIndex = -1;
	
	
}

void UNeonSkillBarComponent::RefreshSkillInfo()
{
	bool bHasValidData = false;
	
	for (int32 Index = 0; Index < Slots.Num(); Index++)
	{
		if (Slots[Index])
		{
			// 注册冷却UI
			RegisterHUDExtension(Index, Slots[Index]);

			bHasValidData = true;
		}

		// 新的ui机制。服务器同步数据后，客户端再显示技能CD ui
		ENetMode NM = GetNetMode();
		if (bHasValidData && NM != ENetMode::NM_DedicatedServer)
		{
			UE_LOG(LogLyra, Warning, TEXT("UNeonSkillBarComponent::RefreshSkillInfo"));
			if (UNeonClientScriptSystemMgr* ClientSysMgr = UNeonClientScriptSystemMgr::Get(this))
			{
				if (UClientCppCallAs* Cpp2AsProxy = ClientSysMgr->GetCppCallAsProxy())
				{
					Cpp2AsProxy->OnRepPlayerSkillDataFromServer();
				}
			}
		}
	}
	

}

void UNeonSkillBarComponent::RemoveItemCooldownUI_Implementation(int32 SlotIndex)
{
	// 移除UI句柄
	UnregisterHUDExtension(SlotIndex);
}

void UNeonSkillBarComponent::RemoveActiveSkillInst()
{
	// 本地主控客户端卸枪
	if (ULyraEquipmentManagerComponent* EquipmentManagerComp = FindEquipmentManager())
	{
		EquipmentManagerComp->Client_PopEquipment(ENeonEquipmentStackID::MainHand, ENeonEquipmentStackSource::SkillBar);
	}
}

void UNeonSkillBarComponent::CheckWidgetBind()
{
	bool bIsReady = false;
	for (auto Handler : CooldownUIHandlers)
	{
		if (Handler.IsValid())
		{
			if (WidgetBindTimerHandle.IsValid())
			{
				GetWorldTimerManager().ClearTimer(WidgetBindTimerHandle);
			}
			bIsReady = true;
			break;
		}
	}
	// 未就绪, 执行刷新逻辑
	if (!bIsReady)
	{
		RefreshSkillInfo();
	}
}

void UNeonSkillBarComponent::ConsumeUltChargeAndStartAutoRecovery()
{
	if (!HasAuthority())
	{
		return;
	}
		
	// 无限CD不扣除战略大招次数
	const ULyraAbilitySystemComponent* LyraASC = GetAbilitySystemComponent();
	if (UNeonAbilitySystemBlueprintLibrary::IsInfiniteCooldownAndChargesEnabled(LyraASC))
	{
		return;
	}
	
	// 扣除战略大招次数
	if (TotalUltChargesRemaining > 0)
	{
		--TotalUltChargesRemaining;
	}

	if (RechargeUltChargesRemaining > 0)
	{
		// 优先消耗充能恢复的次数
		--RechargeUltChargesRemaining;
	}
	else if (PickupUltChargesRemaining > 0)
	{
		// 扣除拾取所得的次数
		--PickupUltChargesRemaining;
	}

	if (IsNetMode(NM_Standalone))
	{
		OnRep_TotalUltChargesRemaining(TotalUltChargesRemaining + 1);
	}
	
	// 尝试自动恢复使用次数 不要重复启动定时器
	if (bEnableUltAutoChargeRecovery && RechargeUltChargesRemaining<MaxRechargeUltCharges && TotalUltChargesRemaining<MaxUltCharges && !UltChargesRecoveryTimerHandle.IsValid())
	{
		// 自动充能
		BroadcastStartRechargeUltChargeDuration(UltChargeAutoRechargeTime);

		// 开始恢复战略大招使用次数的定时器
		GetWorldTimerManager().SetTimer(UltChargesRecoveryTimerHandle, this, &ThisClass::AutoRechargeUltChargesAndHandleTimer, UltChargeAutoRechargeTime, true);
		bUltiSkillInCharging = true;
	}
}

bool UNeonSkillBarComponent::IsUnequipItemAtOnce(int32 SlotIndex)
{
	if (const ULyraInventoryItemInstance* ItemInstance = Slots[SlotIndex])
	{
		if (const UInventoryFragment_SkillItem* SkillItem = ItemInstance->FindFragmentByClass<UInventoryFragment_SkillItem>())
		{
			// 不要重复启动定时器
			return SkillItem->bUnequipItemAtOnce;
		}
	}

	return false;
}

void UNeonSkillBarComponent::BroadcastStartRechargeUltChargeDuration_Implementation(float RechargeDuration, float ElapsedTime)
{
	// 广播CD时间
	if (UGameplayMessageSubsystem::HasInstance(GetOwner()))
	{
		UltChargeAutoRechargeTime = RechargeDuration;
		UGameplayMessageSubsystem& MessageSubsystem = UGameplayMessageSubsystem::Get(GetOwner());
		
		// SkillCDWidget使用, 在AS中, HandleSkillCooldownEvent消费该事件
		FLyraInteractionDurationMessage DurationMessage;
		DurationMessage.Instigator = GetOwner();
		DurationMessage.Duration = RechargeDuration;
		DurationMessage.ElapsedTime = ElapsedTime;
		MessageSubsystem.BroadcastMessage(TAG_Neon_SkillBar_Message_UltChargesRechargeDuration, DurationMessage);
	}
}

void UNeonSkillBarComponent::ReduceUltiSkillCooldown(float ReductionValue, const EGameplayCooldownReductionType& ReductionType)
{
	// 判断战略大招是否在充能
	if (!UltChargesRecoveryTimerHandle.IsValid())
	{
		return;
	}

	// 战略大招技能冷却总时间
	const float Duration = UltChargeAutoRechargeTime;

	// 定时器剩余时长
	const float TimeRemaining = GetWorld()->GetTimerManager().GetTimerRemaining(UltChargesRecoveryTimerHandle);

	// 按照削减模式, 计算要减少的时间
	float ReductionSeconds = 0.f;
	switch (ReductionType)
	{
	case EGameplayCooldownReductionType::AbsoluteSeconds:
		ReductionSeconds = ReductionValue;  // 削减指定值
		break;
	case EGameplayCooldownReductionType::PercentOfTotal:
		ReductionSeconds = Duration * ReductionValue;  // 总时长*削减比例
		break;
	case EGameplayCooldownReductionType::PercentOfRemaining:
		ReductionSeconds = TimeRemaining * ReductionValue; // 剩余时长*削减比例
		break;
	default:
		break;
	}

	// 计算新的剩余时间
	float NewTimeRemaining = FMath::Max(0.f, TimeRemaining - ReductionSeconds);

	// 在AS脚本的HandleSkillCooldownEvent函数中消费, 传递当前剩余CD时间, 用于刷新SkillWidgetCD进度
	BroadcastStartRechargeUltChargeDuration(Duration, Duration - NewTimeRemaining);

	// 在权威端修改充能定时器进度
	if (HasAuthority()) 
	{
		// 清理原有定时器
		GetWorldTimerManager().ClearTimer(UltChargesRecoveryTimerHandle);

		if (NewTimeRemaining > 0.f)
		{
			// 用新的剩余时间重启定时器
			GetWorldTimerManager().SetTimer(
				UltChargesRecoveryTimerHandle,
				this,
				&ThisClass::OnReduceTimerComplete,
				NewTimeRemaining,
				false
			);

			UE_LOG(LogNeonSkill, Log, TEXT("冷却时间减少: 原剩余 %.2f 秒, 新剩余 %.2f 秒"), TimeRemaining, NewTimeRemaining);
		}
		else
		{
			// 提前结束, 执行充能逻辑
			OnReduceTimerComplete();
			UE_LOG(LogNeonSkill, Log, TEXT("冷却时间减少: 原剩余 %.2f 秒, 已提前结束."), TimeRemaining);
		}
	}
}

void UNeonSkillBarComponent::OnReduceTimerComplete()
{
	if (UltChargesRecoveryTimerHandle.IsValid())
	{
		GetWorldTimerManager().ClearTimer(UltChargesRecoveryTimerHandle);
	}
	
	// 重新注册定时器:Loop模式, 定时器时长为原先的充能时长
	GetWorldTimerManager().SetTimer(UltChargesRecoveryTimerHandle, this, &ThisClass::AutoRechargeUltChargesAndHandleTimer, UltChargeAutoRechargeTime, true);

	// 充能完毕相关逻辑
	AutoRechargeUltChargesAndHandleTimer();
}

void UNeonSkillBarComponent::InitUltCharges(const int32 SlotIndex, const UInventoryFragment_SkillItem* SkillInfo)
{
	if (!Slots.IsValidIndex(SlotIndex) || SlotIndex != static_cast<int32>(ENeonHeroSkillType::HST_Ultimate) || bHasInitializedUltCharges)
	{
		return;
	}

	// 死亡复活时不重置大招次数与CD进度, 但切换角色时执行
	bHasInitializedUltCharges = true;

	// 初始化业务字段
	bEnableUltAutoChargeRecovery = SkillInfo->bEnableUltAutoChargeRecovery;
	UltChargeAutoRechargeTime = SkillInfo->UltChargeAutoRechargeTime;
	MaxUltCharges = SkillInfo->MaxUltCharges;
	MaxRechargeUltCharges = SkillInfo->MaxRechargeUltCharges;

	// 初始使用次数不能大于最大充能次数
	RechargeUltChargesRemaining = FMath::Min(SkillInfo->InitialUltCharges, SkillInfo->MaxRechargeUltCharges);
	PickupUltChargesRemaining = 0;

	// 可用总数 = 充能次数 + 拾取次数
	TotalUltChargesRemaining = RechargeUltChargesRemaining + PickupUltChargesRemaining;

	if (IsNetMode(NM_Standalone))
	{
		// 在Standalone模式下, 手动调用OnRep函数, 并传入前序数值
		OnRep_TotalUltChargesRemaining(0);
	}

	// 当前充能次数小于最大充能次数时, 开启战略大招自动恢复
	if (bEnableUltAutoChargeRecovery && RechargeUltChargesRemaining < MaxRechargeUltCharges && TotalUltChargesRemaining < MaxUltCharges)
	{
		BroadcastStartRechargeUltChargeDuration(UltChargeAutoRechargeTime);

		// 设置恢复战略大招使用次数的定时器
		GetWorldTimerManager().SetTimer(UltChargesRecoveryTimerHandle, this, &ThisClass::AutoRechargeUltChargesAndHandleTimer, UltChargeAutoRechargeTime, true);
		bUltiSkillInCharging = true;
	}
}

void UNeonSkillBarComponent::AutoRechargeUltChargesAndHandleTimer()
{
	int32 LastUltChargesRemaining = TotalUltChargesRemaining;

	TotalUltChargesRemaining = FMath::Min(MaxUltCharges, TotalUltChargesRemaining + 1);
	RechargeUltChargesRemaining = FMath::Min(MaxRechargeUltCharges, RechargeUltChargesRemaining + 1);
	
	// 战略大招总次数或充能次数, 均不能超过最大上限
	if (TotalUltChargesRemaining>=MaxUltCharges || RechargeUltChargesRemaining>=MaxRechargeUltCharges)
	{
		if (UltChargesRecoveryTimerHandle.IsValid())
		{
			GetWorldTimerManager().ClearTimer(UltChargesRecoveryTimerHandle);
			bUltiSkillInCharging = false;
		}
	}
	else
	{
		BroadcastStartRechargeUltChargeDuration(UltChargeAutoRechargeTime);
	}

	// 兼容单机Standalone模式
	if (IsNetMode(NM_Standalone))
	{
		OnRep_TotalUltChargesRemaining(LastUltChargesRemaining);
	}
}

void UNeonSkillBarComponent::InternalPickupRecoverUltCharges(int32 PickupCharges)
{
	int32 LastUltChargesRemaining = TotalUltChargesRemaining;

	// 更新可用总数 与 拾取数量
	TotalUltChargesRemaining = FMath::Min(MaxUltCharges, TotalUltChargesRemaining+PickupCharges);
	PickupUltChargesRemaining = FMath::Min(MaxUltCharges, PickupUltChargesRemaining+PickupCharges);

	// 当前可用总数达到最大允许次数, 则不再自动恢复次数, 打断充能定时器
	if ((TotalUltChargesRemaining>=MaxUltCharges || RechargeUltChargesRemaining>=MaxRechargeUltCharges) && UltChargesRecoveryTimerHandle.IsValid())
	{
		// 清理大招充能定时器
		GetWorldTimerManager().ClearTimer(UltChargesRecoveryTimerHandle);
		bUltiSkillInCharging = false;

		// 打断定时器需要广播到UI
		BroadcastStartRechargeUltChargeDuration(0);
	}

	if (IsNetMode(NM_Standalone))
	{
		OnRep_TotalUltChargesRemaining(LastUltChargesRemaining);
	}
}

void UNeonSkillBarComponent::AddUltiSkillCharges(int32 Count)
{
	int32 LastUltChargesRemaining = TotalUltChargesRemaining;

	TotalUltChargesRemaining = FMath::Min(MaxUltCharges, TotalUltChargesRemaining+Count);
	RechargeUltChargesRemaining = FMath::Min(MaxRechargeUltCharges, RechargeUltChargesRemaining+Count);

	// 兼容Standalone模式
	if (IsNetMode(NM_Standalone))
	{
		OnRep_TotalUltChargesRemaining(LastUltChargesRemaining);
	}
}

bool UNeonSkillBarComponent::IsMaxUltCharges()
{
	return TotalUltChargesRemaining >= MaxUltCharges;
}

void UNeonSkillBarComponent::PickupRecoverUltCharges()
{
	if (!HasAuthority())
	{
		return;
	}

	constexpr int32 SlotIndex = static_cast<int32>(ENeonHeroSkillType::HST_Ultimate);
	if (!Slots.IsValidIndex(SlotIndex))
	{
		return;
	}
	
	const ULyraInventoryItemInstance* ItemInstance = Slots[SlotIndex];
	if (!ItemInstance)
	{
		return;
	}
		
	const UInventoryFragment_SkillItem* SkillItem = ItemInstance->FindFragmentByClass<UInventoryFragment_SkillItem>();
	if (!SkillItem || !SkillItem->bEnablePickupUltCharges)
	{
		// 判断是否允许通过拾取增加大招次数
		return;
	}

	// 读取每次拾取可增加的大招次数
	const int32 PickupUltCharges = SkillItem->PickupUltCharges;

	InternalPickupRecoverUltCharges(PickupUltCharges);
}

void UNeonSkillBarComponent::ResetUltCharges()
{ 
	TotalUltChargesRemaining = 0;
	RechargeUltChargesRemaining = 0;
	bHasInitializedUltCharges = false;
}

bool UNeonSkillBarComponent::IsUltInCharging() const
{
	return bUltiSkillInCharging;
}

bool UNeonSkillBarComponent::IsEquipUltiSkill() const
{
	return ActiveSlotIndex == static_cast<int32>(ENeonHeroSkillType::HST_Ultimate);
}