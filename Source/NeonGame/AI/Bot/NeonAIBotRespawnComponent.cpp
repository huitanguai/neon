#include "NeonAIBotRespawnComponent.h"

#include "AbilitySystemComponent.h"
#include "DataRegistrySubsystem.h"
#include "NeonAIBotCharacterBase.h"
#include "NeonAIBotControllerBase.h"
#include "TimerManager.h"
#include "AbilitySystem/Abilities/LyraGameplayAbility.h"
#include "AI/NeonAILog.h"
#include "Character/LyraCharacter.h"
#include "Character/LyraHealthComponent.h"
#include "Equipment/LyraQuickBarComponent.h"
#include "AbilitySystem/Abilities/Ultimate/SkillBar/NeonSkillBarComponent.h"
#include "AbilitySystem/Abilities/Ultimate/UltimateTrain/NeonTrainBase.h"
#include "GameFramework/GameplayMessageSubsystem.h"
#include "GameModes/LyraGameMode.h"
#include "GameModes/LyraGameState.h"
#include "Inventory/LyraInventoryItemDefinition.h"
#include "Inventory/LyraInventoryItemInstance.h"
#include "Inventory/LyraInventoryManagerComponent.h"
#include "Messages/LyraVerbMessage.h"
#include "Player/LyraPlayerState.h"
#include "Player/NeonHeroSkillDefine.h"
#include "Player/NeonItemMountInfo.h"
#include "Tools/NeonBlueprintFunctionLibrary.h"
#include "Tools/NeonGameplayGlobalGameSetting.h"
#include "Weapons/NeonWeaponGlobalGameSetting.h"
#include "Tools/NeonLogSetting.h"

FName UNeonAIBotRespawnComponent::HeroSkillRegistryType = FName("HeroSkillData");
FName UNeonAIBotRespawnComponent::UltimateSkillRegistryType = FName("UltimateSkillData");

UNeonAIBotRespawnComponent::UNeonAIBotRespawnComponent()
{
	SetIsReplicatedByDefault(false);

	bAutoRegister = true;
	bAutoActivate = true;
	bWantsInitializeComponent = true;

	PrimaryComponentTick.bStartWithTickEnabled = false;
	PrimaryComponentTick.bCanEverTick = false;
}

void UNeonAIBotRespawnComponent::InitializeComponent()
{
	Super::InitializeComponent();
	BotController = Cast<ANeonAIBotControllerBase>(GetOwner());
	if (ensure(BotController))
	{
		BotController->OnPossessedPawnChanged.AddDynamic(this, &ThisClass::OnPossessedPawnChanged);
		BotCharacter = Cast<ANeonAIBotCharacterBase>(BotController->GetPawn());
	}


	// 缓存运行时副本
	if (IsValid(ItemMountInfo))
	{
		CacheItemMountInfo = DuplicateObject<UNeonPlayerItemConfigData>(ItemMountInfo, GetTransientPackage());
	}
}

void UNeonAIBotRespawnComponent::TickComponent(float DeltaTime, enum ELevelTick TickType,
	FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
}

void UNeonAIBotRespawnComponent::BeginPlay()
{
	Super::BeginPlay();
}

void UNeonAIBotRespawnComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	RemoveAllInventoryItemsAndEquipItems();
	Super::EndPlay(EndPlayReason);
}

void UNeonAIBotRespawnComponent::OnPossessedPawnChanged(APawn* OldPawn, APawn* NewPawn)
{
	if (ALyraCharacter* OldCharacter = Cast<ALyraCharacter>(OldPawn))
	{
		if (OldCharacter->GetHealthComponent())
		{
			OldCharacter->GetHealthComponent()->OnDeathStarted.RemoveDynamic(this, &ThisClass::OnDeathStartedEvent);
			OldCharacter->GetHealthComponent()->OnDeathFinished.RemoveDynamic(this, &ThisClass::OnDeathFinishedEvent);
		}
	}
	
	if (ALyraCharacter* NewCharacter = Cast<ALyraCharacter>(NewPawn))
	{
		if (NewCharacter->GetHealthComponent() && !NewCharacter->GetHealthComponent()->IsDeadOrDying())
		{
			NewCharacter->GetHealthComponent()->OnDeathStarted.AddDynamic(this, &ThisClass::OnDeathStartedEvent);
			NewCharacter->GetHealthComponent()->OnDeathFinished.AddDynamic(this, &ThisClass::OnDeathFinishedEvent);
		}
		else
		{
			// 玩家处于死亡或濒死状态, 直接执行
			OnDeathStartedEvent(NewCharacter);
		}
	}
	BotCharacter = Cast<ANeonAIBotCharacterBase>(NewPawn);
}

void UNeonAIBotRespawnComponent::OnDeathStartedEvent(AActor* OwningActor)
{
	NEON_UE_LOG(this, LogNeonAIBot, Log, TEXT("%hs"), __FUNCTION__);

	if (GetWorld())
	{
		GetWorld()->GetTimerManager().SetTimer(CleanupHandle, this, &ThisClass::OnDeathCleanup, CleanupDelayDuration, false);
	}

	if (const UNeonGameplayGlobalGameSetting* GlobalTags = GetDefault<UNeonGameplayGlobalGameSetting>())
	{
		// 发送死亡流程开始事件 Event.Respawn.DeathStart, DS+Client
		FLyraVerbMessage Message;
		Message.Verb = GlobalTags->EventTag_Respawn_DeathStart;
		// PlayerController
		Message.Instigator = GetOwner();
		UGameplayMessageSubsystem::Get(this).BroadcastMessage(Message.Verb, Message);
	}
}

void UNeonAIBotRespawnComponent::OnDeathFinishedEvent(AActor* OwningActor)
{
	if (GetWorld())
	{
		ClearTimerHandle();
	}
}

void UNeonAIBotRespawnComponent::OnDeathCleanup()
{
	//Todo: 是否有必要在每次死亡重生时清理并重新挂载装备
	// 移除装备道具
	RemoveAllInventoryItemsAndEquipItems();

	// 销毁玩家Character及其ASC
	EndDeathAbilities();
	
	// 复活前判断逻辑
	OnPreRespawn();
}

void UNeonAIBotRespawnComponent::OnPreRespawn()
{
	if (ULyraInventoryManagerComponent* InventorMgrComp = GetInventorMgrComp())
	{
		// 尝试消耗复活道具
		if (InventorMgrComp->ConsumeItemsByConfigID(RespawnItemID, 1))
		{
			if (const UNeonGameplayGlobalGameSetting* GlobalTags = GetDefault<UNeonGameplayGlobalGameSetting>())
			{
				// 发送复活CD事件 Event.Respawn.Duration
				FLyraVerbMessage Message;
				Message.Verb = GlobalTags->EventTag_Respawn_Duration;
				Message.Instigator = GetOwner();
				Message.Magnitude = RespawnCDTime;
				TryMulticastMessage(Message);
			}

			if (GetWorld())
			{
				GetWorld()->GetTimerManager().SetTimer(RespawnHandle, this, &ThisClass::OnRespawnCDTimeArrive, RespawnCDTime, false);
			}
		}
		else
		{// ToDo: 此处应当增加队友是否全部阵亡逻辑判断
			// 根据难度级别获取复活次数归零补偿时间
			float ZeroResumeTime = 5.0f;
			EGameDifficultyLevel DiffLevel = UNeonBlueprintFunctionLibrary::GetGameDifficultyLevel(GetWorld());
			if (CacheItemMountInfo)
			{
				ZeroResumeTime = CacheItemMountInfo->GetZeroResumeTime(DiffLevel);
			}

			// 复活道具数量不足, 执行归零补偿逻辑
			if (const UNeonGameplayGlobalGameSetting* GlobalTags = GetDefault<UNeonGameplayGlobalGameSetting>())
			{
				// 发送归零补偿开始事件 Event.Respawn.ZeroResume
				FLyraVerbMessage Message;
				Message.Verb = GlobalTags->EventTag_Respawn_ZeroResume;
				Message.Instigator = GetOwner();
				Message.Magnitude = ZeroResumeTime;
				TryMulticastMessage(Message);
			}
			// 归零补偿不直接增加道具, 而是直接复活
			if (GetWorld())
			{
				GetWorld()->GetTimerManager().SetTimer(ZeroResumeHandle, this, &ThisClass::OnZeroResume, ZeroResumeTime, false);
			}
		}
	}
}

void UNeonAIBotRespawnComponent::OnRespawn()
{
	if (IsRespawning)
	{
		return;
	}
	IsRespawning = true;
	// 调用 RequestPlayerRestartNextFrame
	if (ALyraGameMode* LyraGameMode = Cast<ALyraGameMode>(GetWorld()->GetAuthGameMode()))
	{
		LyraGameMode->RequestPlayerRestartNextFrame(BotController, true);
	}
}

void UNeonAIBotRespawnComponent::InitInventoryOnPossessed()
{
	//Todo: 是否有必要在每次死亡重生时清理并重新挂载装备?
	// 初始化武器道具
	InitWeaponItems();

	// 初始化常规道具
	InitNormalItems();

	// 初始化技能道具
	InitSkillItems();

	// 0号槽位武器的激活, 逻辑在ULyraEquipmentManagerComponent::OnRep_SlotActor()
	NEON_UE_LOG(this, LogNeonAIBot, Log, TEXT("UNeonPlayerRespawnComponent::InitInventoryOnPossessed"));
	// 延迟执行
	if (GetWorld())
	{
		GetWorld()->GetTimerManager().SetTimer(AfterPossessedHandle, this, &ThisClass::AfterPossessed, AfterPossessedTime, false);
	}
}

void UNeonAIBotRespawnComponent::InitWeaponItems()
{
	if (!IsValid(CacheItemMountInfo))
	{
		NEON_UE_LOG(this, LogNeonAIBot, Error, TEXT("%hs, ItemMountInfo is nullptr"), __FUNCTION__);
		return;
	}

	ULyraInventoryManagerComponent* InventorMgrComp = GetInventorMgrComp();
	ULyraQuickBarComponent* QuickBarComp = GetQuickBarComp();

	if (!InventorMgrComp || !QuickBarComp)
	{
		NEON_UE_LOG(this, LogNeonAIBot, Error, TEXT("%hs, InventorMgrComp or QuickBarComp is nullptr"), __FUNCTION__);
		return;
	}

	// 获取难度等级
	EGameDifficultyLevel DiffLevel = UNeonBlueprintFunctionLibrary::GetGameDifficultyLevel(GetWorld());

	// 获取武器道具ID列表
	TArray<int32> WeaponItemIDs = CacheItemMountInfo->GetWeaponItemIDs(DiffLevel);

	// 目前只能给2个武器
	if(WeaponItemIDs.Num() > 2)
	{
		WeaponItemIDs.SetNum(2);
	}

	//3号槽插入空手位
	if (const UNeonWeaponGlobalGameSetting* GlobalSettings = GetDefault<UNeonWeaponGlobalGameSetting>())
	{
		WeaponItemIDs.Add(GlobalSettings -> EmptyHandID);
	}
	
	for (int32 Index=0; Index<WeaponItemIDs.Num(); Index++)
	{
		// 异步回调函数
		TWeakObjectPtr<UNeonAIBotRespawnComponent> WeakThis = MakeWeakObjectPtr(this);
		auto AddItemToQuickSlot = [WeakThis, Index](ULyraInventoryItemInstance* ItemInstance)
		{
			if (!WeakThis.IsValid() || !ItemInstance)
			{
				return;
			}
			if (ULyraQuickBarComponent* QuickBarComp = WeakThis->GetQuickBarComp())
			{
				int32 SlotIndex = Index;
				
				// 添加武器实例到快捷栏
				if (TSubclassOf<ULyraInventoryItemDefinition> ItemSub = ItemInstance->GetItemDef())
				{
					if (const ULyraInventoryItemDefinition* ItemDefinitionCDO = GetDefault<ULyraInventoryItemDefinition>(ItemSub))
					{
						SlotIndex = ItemDefinitionCDO -> QuickBarSlotIndex;
					}
				}
				
				QuickBarComp->AddItemToSlot(SlotIndex, ItemInstance);
				NEON_UE_LOG(nullptr, LogNeonAIBot, Log, TEXT("Asyn function AddItemToSlot, Index:%d,SlotIndex:%d ItemInst:%s"),
					Index,SlotIndex, *GetNameSafe(ItemInstance));
			}
		};

		// 添加武器道具到仓库
		InventorMgrComp->GiveItemByItemIDWithFunc(WeaponItemIDs[Index], 1, AddItemToQuickSlot);
	}
}

void UNeonAIBotRespawnComponent::InitNormalItems()
{
	// 是否为首次出生
	auto IsFirstSpawn = [this]() -> ENeonRespawnType
	{
		if (BotController)
		{
			if (ALyraPlayerState* PS = BotController->GetPlayerState<ALyraPlayerState>())
			{
				if (!PS->IsFirstSpawn())
				{
					return ENeonRespawnType::Respawn;
				}
			}
		}
		else
		{
			check(0);
		}
		return ENeonRespawnType::InitSpawn;
	};

	if (!IsValid(CacheItemMountInfo))
	{
		NEON_UE_LOG(this, LogNeonAIBot, Error, TEXT("%hs, ItemMountInfo is nullptr"), __FUNCTION__);
		return;
	}

	ULyraInventoryManagerComponent* InventorMgrComp = GetInventorMgrComp();
	if (!InventorMgrComp)
	{
		NEON_UE_LOG(this, LogNeonAIBot, Error, TEXT("%hs, InventorMgrComp is nullptr"), __FUNCTION__);
		return;
	}

	// 获取难度等级
	EGameDifficultyLevel DiffLevel = UNeonBlueprintFunctionLibrary::GetGameDifficultyLevel(GetWorld());

	// 获取常规道具ItemID与数量列表
	TMap<int32, int32> NormalItemIDs = CacheItemMountInfo->GetNormalItemIDs(DiffLevel, IsFirstSpawn());
	for (const auto& Pair : NormalItemIDs)
	{
		// 不需要使用返回值
		InventorMgrComp->GiveItemByItemID(Pair.Key, Pair.Value);
	}
}

void UNeonAIBotRespawnComponent::InitSkillItems(bool bResetUltCharges)
{
	if (!BotController)
	{
		return;
	}
	ALyraPlayerState* PS = BotController->GetPlayerState<ALyraPlayerState>();
	if (!PS)
	{
		return;
	}

	FDataRegistryId RegistryId(FName("HeroConfig"), PS->GetHeroID());
	const FNeonHeroConfig* HeroConfig = UDataRegistrySubsystem::Get()->GetCachedItem<FNeonHeroConfig>(RegistryId);
	if (!HeroConfig)
	{
		// 注册表未就绪, 强制异步加载
		TWeakObjectPtr<UNeonAIBotRespawnComponent> WeakThis = MakeWeakObjectPtr(this);
		UDataRegistrySubsystem::Get()->AcquireItem(RegistryId, FDataRegistryItemAcquiredCallback::CreateLambda([WeakThis, bResetUltCharges](const FDataRegistryAcquireResult& ItemHandle)
		{
			// 异步回调函数
			if (!WeakThis.IsValid())
			{
				return;
			}
			if (const FNeonHeroConfig* HeroConfig = ItemHandle.GetItem<FNeonHeroConfig>())
			{
				WeakThis->InitSkillItemInner(HeroConfig, bResetUltCharges);
			}
		}));
	}
	else
	{
		InitSkillItemInner(HeroConfig, bResetUltCharges);
	}
}

void UNeonAIBotRespawnComponent::AfterPossessed()
{
	IsRespawning = false;
	SelectTeammatePlayerUID = -1;
	if (const UNeonGameplayGlobalGameSetting* GlobalTags = GetDefault<UNeonGameplayGlobalGameSetting>())
	{
		// 发送玩家复活就绪事件 Event.Respawn.Complete  DS+Client
		FLyraVerbMessage Message;
		Message.Verb = GlobalTags->EventTag_Respawn_Complete;
		Message.Instigator = GetOwner();
		TryMulticastMessage(Message);
	}
}

bool UNeonAIBotRespawnComponent::ChangeWeaponItemID(int32 ItemID, int32 SlotIndex)
{
	if (IsValid(CacheItemMountInfo))
	{
		// 获取难度等级
		EGameDifficultyLevel DiffLevel = UNeonBlueprintFunctionLibrary::GetGameDifficultyLevel(GetWorld());
		const FString DifficultyEnumTypeName = StaticEnum<EGameDifficultyLevel>()->GetNameStringByIndex(static_cast<int32>(DiffLevel));
		NEON_UE_LOG(this, LogNeonAIBot, Log, TEXT("ChangeWeaponItemID ItemID: %d, SlotIndex: %d, DiffLevel: %s"), ItemID, SlotIndex, *DifficultyEnumTypeName);
		
		return CacheItemMountInfo->ChangeWeaponItemID(ItemID, SlotIndex, DiffLevel);
	}

	return false;
}

void UNeonAIBotRespawnComponent::RemoveAllInventoryItemsAndEquipItems()
{
	const UNeonGameplayGlobalGameSetting* GlobalTags = GetDefault<UNeonGameplayGlobalGameSetting>(UNeonGameplayGlobalGameSetting::StaticClass());

	// 武器道具快捷栏
	if (ULyraQuickBarComponent* QuickBarComponent = GetQuickBarComp())
	{
		const int32 SlotsNum = QuickBarComponent->GetSlots().Num();
		for (int32 SlotIndex = 0; SlotIndex < SlotsNum; ++SlotIndex)
		{
			QuickBarComponent->RemoveItemFromSlot(SlotIndex);
		}
	}

	// 技能道具快捷栏
	if (UNeonSkillBarComponent* SkillBarComponent = GetSkillBarComp())
	{
		const int32 SlotsNum = SkillBarComponent->GetSlots().Num();
		for (int32 SlotIndex = 0; SlotIndex < SlotsNum; ++SlotIndex)
		{
			SkillBarComponent->RemoveItemFromSlot(SlotIndex);
		}
	}

	// 道具仓库, 道具实例的存储载体
	if (ULyraInventoryManagerComponent* InventoryManagerComponent = GetInventorMgrComp())
	{
		const TArray<ULyraInventoryItemInstance*> Items = InventoryManagerComponent->GetAllItems();
		for (ULyraInventoryItemInstance* Item : Items)
		{
			if (GlobalTags && Item->HasStatTag(GlobalTags->ItemTag_RetainOnDeath))
			{
				// 死亡重生时不重置该装备Item
				continue;
			}
			// 其余装备正常移除
			InventoryManagerComponent->RemoveItemInstance(Item);
		}
	}
}

void UNeonAIBotRespawnComponent::DeepCleanAllInventoryItemsAndEquipItems()
{
	const UNeonGameplayGlobalGameSetting* GlobalTags = GetDefault<UNeonGameplayGlobalGameSetting>(UNeonGameplayGlobalGameSetting::StaticClass());

	// 武器道具快捷栏
	if (ULyraQuickBarComponent* QuickBarComponent = GetQuickBarComp())
	{
		const int32 SlotsNum = QuickBarComponent->GetSlots().Num();
		for (int32 SlotIndex = 0; SlotIndex < SlotsNum; ++SlotIndex)
		{
			QuickBarComponent->RemoveItemFromSlot(SlotIndex);
		}
	}

	// 技能道具快捷栏
	if (UNeonSkillBarComponent* SkillBarComponent = GetSkillBarComp())
	{
		const int32 SlotsNum = SkillBarComponent->GetSlots().Num();
		for (int32 SlotIndex = 0; SlotIndex < SlotsNum; ++SlotIndex)
		{
			SkillBarComponent->RemoveItemFromSlot(SlotIndex);
		}
	}

	// 道具仓库, 道具实例的存储载体
	if (ULyraInventoryManagerComponent* InventoryManagerComponent = GetInventorMgrComp())
	{
		const TArray<ULyraInventoryItemInstance*> Items = InventoryManagerComponent->GetAllItems();
		for (ULyraInventoryItemInstance* Item : Items)
		{
			// 其余装备正常移除
			InventoryManagerComponent->RemoveItemInstance(Item);
		}
	}
}

bool UNeonAIBotRespawnComponent::GetSkillType(const int32 SkillID, ENeonHeroSkillType& SkillType) const
{
	bool bFind = false;
	if (NeonRespawnSkill.ReplaceableSkillID == SkillID)
	{
		SkillType = ENeonHeroSkillType::HST_Replaceable;
		bFind = true;
	}
	else if (NeonRespawnSkill.CoreSkillID == SkillID)
	{
		SkillType = ENeonHeroSkillType::HST_Core;
		bFind = true;
	}
	else if (NeonRespawnSkill.UltimateSkillID == SkillID)
	{
		SkillType = ENeonHeroSkillType::HST_Ultimate;
		bFind = true;
	}
	else
	{
		if (NeonRespawnSkill.PassiveSkillIDs.Contains(SkillID))
		{
			SkillType = ENeonHeroSkillType::HST_Passive;
			bFind = true;
		}
	}

	SkillType = ENeonHeroSkillType::HST_Core;
	return bFind;
}

void UNeonAIBotRespawnComponent::ChangeHeroSkill(ENeonHeroSkillType SkillType, int32 NewSkillID)
{
	if(NewSkillID <= 0) return;
	
	if (SkillType == ENeonHeroSkillType::HST_Ultimate)
	{
		LoadUltimateSkillData(UltimateSkillRegistryType, NewSkillID, ENeonHeroSkillType::HST_Ultimate, true);
	}
	else
	{
		LoadHeroSkillData(HeroSkillRegistryType, NewSkillID, SkillType);
	}
}

// 目前先不进行广播
void UNeonAIBotRespawnComponent::TryMulticastMessage(const FLyraVerbMessage& Message)
{
	UGameplayMessageSubsystem::Get(this).BroadcastMessage(Message.Verb, Message);
}

void UNeonAIBotRespawnComponent::OnZeroResume()
{
	// 发送复活CD事件 Event.Respawn.Duration
	if (const UNeonGameplayGlobalGameSetting* GlobalTags = GetDefault<UNeonGameplayGlobalGameSetting>())
	{
		// 发送复活CD事件 Event.Respawn.Duration
		FLyraVerbMessage Message;
		Message.Verb = GlobalTags->EventTag_Respawn_Duration;
		Message.Instigator = GetOwner();
		Message.Magnitude = RespawnCDTime;
		TryMulticastMessage(Message);
	}
	// 归零补偿不直接增加道具, 而是直接复活
	if (GetWorld())
	{
		GetWorld()->GetTimerManager().SetTimer(RespawnHandle, this, &ThisClass::OnRespawnCDTimeArrive, RespawnCDTime, false);
	}
}

void UNeonAIBotRespawnComponent::EndDeathAbilities()
{
	if (!BotCharacter.IsValid())
	{
		return;
	}
	UAbilitySystemComponent* ASC = BotCharacter->GetAbilitySystemComponent();
	if (!ASC)
	{
		return;
	}

	FGameplayTagContainer DeathAbilityTags;
	DeathAbilityTags.AddTag(FGameplayTag::RequestGameplayTag(TEXT("Ability.Type.StatusChange.Death")));
	TArray<FGameplayAbilitySpecHandle> OutAbilityHandles;
	ASC->FindAllAbilitiesWithTags(OutAbilityHandles, DeathAbilityTags);

	for (const FGameplayAbilitySpecHandle& AbilitySpecHandle : OutAbilityHandles)
	{
		if (FGameplayAbilitySpec* AbilitySpec = ASC->FindAbilitySpecFromHandle(AbilitySpecHandle))
		{
			// Note: 需注意GA_Hero_Death本身兜底的EndAbility延时为8s, 本延迟函数或执行失败
			if (ULyraGameplayAbility* AbilityInst = Cast<ULyraGameplayAbility>(AbilitySpec->GetPrimaryInstance()))
			{
				// 仅当GA处于激活时才EndAbility
				if (AbilityInst->IsActive())
				{
					AbilityInst->K2_EndAbility();
				}
			}
		}
	}
}

void UNeonAIBotRespawnComponent::ClearTimerHandle()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}
	
	if (CleanupHandle.IsValid())
	{
		World->GetTimerManager().ClearTimer(CleanupHandle);
	}

	if (RespawnHandle.IsValid())
	{
		World->GetTimerManager().ClearTimer(RespawnHandle);
	}

	if (ZeroResumeHandle.IsValid())
	{
		World->GetTimerManager().ClearTimer(ZeroResumeHandle);
	}

	if (AfterPossessedHandle.IsValid())
	{
		World->GetTimerManager().ClearTimer(AfterPossessedHandle);
	}
}

ULyraInventoryManagerComponent* UNeonAIBotRespawnComponent::GetInventorMgrComp()
{
	if (BotController)
	{
		if (ALyraPlayerState* PS = BotController->GetPlayerState<ALyraPlayerState>())
		{
			return PS->FindComponentByClass<ULyraInventoryManagerComponent>();
		}
	}
	return nullptr;
}

ULyraQuickBarComponent* UNeonAIBotRespawnComponent::GetQuickBarComp()
{
	if (BotController)
	{
		return BotController->FindComponentByClass<ULyraQuickBarComponent>();
	}
	return nullptr;
}

UNeonSkillBarComponent* UNeonAIBotRespawnComponent::GetSkillBarComp()
{
	if (BotController)
	{
		return BotController->FindComponentByClass<UNeonSkillBarComponent>();
	}
	return nullptr;
}

void UNeonAIBotRespawnComponent::InitSkillItemInner(const FNeonHeroConfig* HeroConfig, bool bResetUltCharges)
{
	if (!HeroConfig)
	{
		NEON_UE_LOG(this, LogNeonAIBot, Error, TEXT("%hs, HeroConfig is nullptr"), __FUNCTION__);
		return;
	}
	
	// Todo: 替换技能需要3选1, 目前默认首个
	if (!HeroConfig->ReplaceableSkillIDs.IsEmpty())
	{
		// 加载替换技能
		LoadHeroSkillData(HeroSkillRegistryType, HeroConfig->ReplaceableSkillIDs[0], ENeonHeroSkillType::HST_Replaceable);
	}

	// 加载核心技能
	LoadHeroSkillData(HeroSkillRegistryType, HeroConfig->CoreSkillID, ENeonHeroSkillType::HST_Core);

	// 加载大招技能
	LoadUltimateSkillData(UltimateSkillRegistryType, HeroConfig->UltimateSkillID, ENeonHeroSkillType::HST_Ultimate, bResetUltCharges);

	// 加载被动技能
	for (const int32 PassiveSkillID : HeroConfig->PassiveSkillIDs)
	{
		LoadHeroSkillData(HeroSkillRegistryType, PassiveSkillID, ENeonHeroSkillType::HST_Passive);
	}

	//初始化性别
	if (BotController)
	{
		if (ALyraPlayerState* PS = BotController->GetPlayerState<ALyraPlayerState>())
		{
			PS -> SetSex(HeroConfig -> bHeroSexIsMale);
		}
	}
}

void UNeonAIBotRespawnComponent::LoadHeroSkillData(const FName& InRegistryType, int32 SkillID, ENeonHeroSkillType SkillType)
{
	// 查找技英雄技能数据
	FDataRegistryId RegistryId(InRegistryType, FName(FString::FromInt(SkillID)));
	const FNeonHeroSkillData* NeonHeroSkillData = UDataRegistrySubsystem::Get()->GetCachedItem<FNeonHeroSkillData>(RegistryId);
	if (!NeonHeroSkillData)
	{
		// 当注册表未就绪, 强制异步加载, 并等待加载结果
		TWeakObjectPtr<UNeonAIBotRespawnComponent> WeakThis = MakeWeakObjectPtr(this);
		UDataRegistrySubsystem::Get()->AcquireItem(RegistryId, FDataRegistryItemAcquiredCallback::CreateLambda(
			[this, WeakThis, SkillID, SkillType](const FDataRegistryAcquireResult& ItemHandle)
			{
				// 异步回调函数
				if (!WeakThis.IsValid())
				{
					return;
				}
				if (const FNeonHeroSkillData* NeonHeroSkillData = ItemHandle.GetItem<FNeonHeroSkillData>())
				{
					OnHeroSkillDataLoaded(SkillID, NeonHeroSkillData, SkillType);
				}
			})
		);
	}
	else
	{
		OnHeroSkillDataLoaded(SkillID, NeonHeroSkillData, SkillType);
	}
}

void UNeonAIBotRespawnComponent::OnHeroSkillDataLoaded(int32 SkillID, const FNeonHeroSkillData* NeonHeroSkillData,
	ENeonHeroSkillType SkillType)
{
	AddHeroSkillToSlot(NeonHeroSkillData, SkillType);
	RecordSKill(SkillID, SkillType);
}

void UNeonAIBotRespawnComponent::AddHeroSkillToSlot(const FNeonHeroSkillData* NeonHeroSkillData,
	ENeonHeroSkillType SkillType)
{
	ULyraInventoryManagerComponent* InventorMgrComp = GetInventorMgrComp();
	UNeonSkillBarComponent* SkillBarComp = GetSkillBarComp();
	if (!InventorMgrComp || !SkillBarComp)
	{
		NEON_UE_LOG(this, LogNeonAIBot, Error, TEXT("%hs, InventorMgrComp or SkillBarComp is nullptr"), __FUNCTION__);
		return;
	}
	
	// 移除原有技能道具
	SkillBarComp->RemoveItemFromSlot(static_cast<int32>(SkillType));
	AddSkillItemToSlot(InventorMgrComp, SkillBarComp, NeonHeroSkillData->SkillDefinition, SkillType);
}

void UNeonAIBotRespawnComponent::RecordSKill(int32 SkillID, ENeonHeroSkillType SkillType)
{
	switch (SkillType)
	{
	case ENeonHeroSkillType::HST_Replaceable:
		NeonRespawnSkill.ReplaceableSkillID = SkillID;
		break;
	case ENeonHeroSkillType::HST_Core:
		NeonRespawnSkill.CoreSkillID = SkillID;
		break;
	case ENeonHeroSkillType::HST_Ultimate:
		NeonRespawnSkill.UltimateSkillID = SkillID;
		break;
	case ENeonHeroSkillType::HST_Passive:
		NeonRespawnSkill.PassiveSkillIDs.AddUnique(SkillID);
		break;
	}
}

void UNeonAIBotRespawnComponent::LoadUltimateSkillData(const FName& InRegistryType, int32 SkillID,
	ENeonHeroSkillType SkillType, bool bResetUltCharges)
{
	// 查找技能
	FDataRegistryId RegistryId(InRegistryType, FName(FString::FromInt(SkillID)));
	const FNeonUltimateSkillData* NeonUltimateSkillData = UDataRegistrySubsystem::Get()->GetCachedItem<FNeonUltimateSkillData>(RegistryId);
	if (!NeonUltimateSkillData)
	{
		// 注册表未就绪, 强制异步加载
		TWeakObjectPtr<UNeonAIBotRespawnComponent> WeakThis = MakeWeakObjectPtr(this);
		UDataRegistrySubsystem::Get()->AcquireItem(RegistryId, FDataRegistryItemAcquiredCallback::CreateLambda([this, WeakThis, SkillID, SkillType, bResetUltCharges](const FDataRegistryAcquireResult& ItemHandle)
		{
			// 异步回调函数
			if (!WeakThis.IsValid())
			{
				return;
			}
			if (const FNeonUltimateSkillData* NeonUltimateSkillData = ItemHandle.GetItem<FNeonUltimateSkillData>())
			{
				OnUltimateSkillDataLoaded(SkillID, NeonUltimateSkillData, SkillType, bResetUltCharges);
			}
		}));
	}
	else
	{
		OnUltimateSkillDataLoaded(SkillID, NeonUltimateSkillData, SkillType, bResetUltCharges);
	}
}

void UNeonAIBotRespawnComponent::OnUltimateSkillDataLoaded(int32 SkillID,
	const FNeonUltimateSkillData* UltimateSkillData, ENeonHeroSkillType SkillType, bool bResetUltCharges)
{
	AddUltimateSkillToSlot(bResetUltCharges, UltimateSkillData, SkillType);
	SwitchTrainCarriage(SkillID);
	RecordSKill(SkillID, SkillType);
}

void UNeonAIBotRespawnComponent::AddUltimateSkillToSlot(bool bResetUltCharges,
	const FNeonUltimateSkillData* UltimateSkillData, ENeonHeroSkillType SkillType)
{
	ULyraInventoryManagerComponent* InventorMgrComp = GetInventorMgrComp();
	UNeonSkillBarComponent* SkillBarComp = GetSkillBarComp();
	if (!InventorMgrComp || !SkillBarComp)
	{
		NEON_UE_LOG(this, LogNeonAIBot,  Error, TEXT("%hs, InventorMgrComp or SkillBarComp is nullptr"), __FUNCTION__);
		return;
	}
	
	// 移除原有技能道具
	SkillBarComp->RemoveItemFromSlot(static_cast<int32>(SkillType));
		
	// 重置战略大招剩余使用次数
	if (bResetUltCharges && SkillType == ENeonHeroSkillType::HST_Ultimate)
	{
		SkillBarComp->ResetUltCharges();
	}

	AddSkillItemToSlot(InventorMgrComp, SkillBarComp, UltimateSkillData->SkillDefinition, SkillType);
}

void UNeonAIBotRespawnComponent::AddSkillItemToSlot(ULyraInventoryManagerComponent* InventorMgrComp,
	UNeonSkillBarComponent* SkillBarComp, const TSubclassOf<ULyraInventoryItemDefinition>& SkillDefinition,
	ENeonHeroSkillType SkillType)
{
	if (!SkillDefinition->IsValidLowLevel())
		return;
	
	if (ULyraInventoryItemInstance* ItemInst = InventorMgrComp->AddItemDefinition(SkillDefinition))
	{
		SkillBarComp->AddItemToSlot(static_cast<int32>(SkillType), ItemInst);
		NEON_UE_LOG(this, LogNeonAIBot, Log, TEXT("InitHeroSkills AddItemToSlot, SlotIndex: %d"), static_cast<int32>(SkillType));
	}
}

void UNeonAIBotRespawnComponent::SwitchTrainCarriage(int32 SkillID)
{
	ANeonTrainBase* TrainActor = UNeonBlueprintFunctionLibrary::GetTrainActor(BotCharacter.Get());
	if (TrainActor && BotCharacter.IsValid() && SkillID > 0)
	{
		ALyraPlayerState* PlayerState = BotCharacter.Get()->GetLyraPlayerState();
		if (!PlayerState || PlayerState->IsABot())
		{
			NEON_UE_LOG(this, LogNeonAIBot, Error, TEXT("%hs, AIBot PlayerState is nullptr or IsABot"), __FUNCTION__);
			return;
		}

		const int64 PlayerUID = PlayerState->GetPlayerUID();
		// 同步客户端的列车车厢数据
		TrainActor->UpdateTrainCarriageFastArray(PlayerUID, SkillID);
		// 切换服务端的列车车厢
		TrainActor->SwitchTrainCarriage(PlayerUID, SkillID);
	}
}

void UNeonAIBotRespawnComponent::SetSelectTeammatePlayerUID(int64 PlayerUID)
{
	SelectTeammatePlayerUID = PlayerUID;

	//如果复活CD已经过去了，这直复活
	if (SelectTeammatePlayerUID  > 0 && GetWorld() && !GetWorld()->GetTimerManager().IsTimerActive(RespawnHandle))
	{
		OnRespawn();
		if (GetWorld()->GetTimerManager().IsTimerActive(RespawnSelectTeammateHandle))
		{
			GetWorld()->GetTimerManager().ClearTimer(RespawnSelectTeammateHandle);
		}
	}
}

void UNeonAIBotRespawnComponent::OnRespawnCDTimeArrive()
{
	RespawnHandle.Invalidate();
	if (!IsValid(GetWorld())) return;
	ALyraGameState* GameState = Cast<ALyraGameState>(GetWorld()->GetGameState());
	if (!IsValid(GameState)) return;

	if (SelectTeammatePlayerUID > 0 || GameState->PlayerArray.Num() <= 1)
	{//已经选择了某个队友作为复活依据
		OnRespawn();
	}
	else
	{
		if (const UNeonGameplayGlobalGameSetting* GlobalTags = GetDefault<UNeonGameplayGlobalGameSetting>())
		{
			FLyraVerbMessage Message;
			Message.Verb = GlobalTags->EventTag_Respawn_SelectTeammatePoint;
			Message.Instigator = GetOwner();
			Message.Magnitude = SelectTeammateTime;
			TryMulticastMessage(Message);
		}
		//过了一定时间便强制复活
		GetWorld()->GetTimerManager().SetTimer(RespawnSelectTeammateHandle, this, &ThisClass::OnRespawn, SelectTeammateTime + 1.f, false);
	}
}
