#include "Player/NeonPlayerRespawnComponent.h"

#include "AbilitySystemComponent.h"
#include "AkGameplayStatics.h"
#include "AbilitySystem/Abilities/LyraGameplayAbility.h"
#include "Character/LyraCharacter.h"
#include "Character/LyraHealthComponent.h"
#include "Camera/CameraManager/NeonPlayerCameraManager.h"
#include "DataRegistrySubsystem.h"
#include "Engine/World.h"
#include "Equipment/LyraQuickBarComponent.h"
#include "Equipment/NeonProjectileBarComponent.h"
#include "Equipment/Projectile/NeonProjectileComponent.h"

#include "GameplayTagContainer.h"
#include "GameModes/LyraGameMode.h"
#include "GameModes/LyraGameState.h"
#include "GameFramework/PlayerController.h"
#include "Inventory/LyraInventoryManagerComponent.h"
#include "Inventory/LyraInventoryItemDefinition.h"
#include "LyraLogChannels.h"
#include "Messages/LyraVerbMessage.h"
#include "Net/UnrealNetwork.h"
#include "NeonDsLogic/NeonDsLogicSubsystem.h"
#include "Player/NeonItemMountInfo.h"
#include "Player/LyraPlayerState.h"
#include "Player/NeonHeroSkillDefine.h"
#include "Player/LyraPlayerSpawningManagerComponent.h"
#include "AbilitySystem/Abilities/Ultimate/SkillBar/NeonSkillBarComponent.h"
#include "AbilitySystem/Abilities/Ultimate/UltimateTrain/NeonTrainBase.h"
#include "TimerManager.h"
#include "AbilitySystem/Abilities/Hero/Hero1004/NeonCommandCenterSubsystem.h"
#include "Character/CharacterComponent/SkeletalMesh/NeonCharacterSkeletalMeshComponent.h"
#include "Interaction/LyraInteractionDurationMessage.h"
#include "Tools/NeonGameplayGlobalGameSetting.h"
#include "Tools/NeonBlueprintFunctionLibrary.h"
#include "Teams/LyraTeamCreationComponent.h"
#include "Weapons/NeonWeaponGlobalGameSetting.h"
#include "Tools/NeonLogSetting.h"
#include "AI/Volume/NeonRestartSpawnVolume.h"
#include "OtherActors/WPStreamingSourceActor.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/PlayerStart.h"
#include "AbilitySystem/Abilities/Hero/Hero1004/NeonCommandCenter.h" 

class UNeonCharacterSkeletalMeshComponent;

UNeonPlayerRespawnComponent::UNeonPlayerRespawnComponent(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	SetIsReplicatedByDefault(true);

	bAutoRegister = true;
	bAutoActivate = true;
	bWantsInitializeComponent = true;

	PrimaryComponentTick.bStartWithTickEnabled = false;
	PrimaryComponentTick.bCanEverTick = false;
}

void UNeonPlayerRespawnComponent::BeginPlay()
{
	Super::BeginPlay();
}

void UNeonPlayerRespawnComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	RemoveAllInventoryItemsAndEquipItems();
	Super::EndPlay(EndPlayReason);
}


void UNeonPlayerRespawnComponent::InitializeComponent()
{
	// PlayerController -> PlayerState -> PlayerCharacter
	if (ALyraPlayerController* LyraPC = GetController<ALyraPlayerController>())
	{
		LyraPC->OnPossessedPawnChanged.AddDynamic(this, &ThisClass::OnPossessedPawnChanged);
		if (HasAuthority())
		{
			LyraPC->ServerReLoginFinishedDelegate.AddDynamic(this, &ThisClass::OnServerReLoginFinished);
		}
		else
		{
			LyraPC->ClientReLoginFinishedDelegate.AddDynamic(this, &ThisClass::OnClientReLoginFinished);
		}
	}

	// 缓存运行时副本
	if (IsValid(ItemMountInfo))
	{
		CacheItemMountInfo = DuplicateObject<UNeonPlayerItemConfigData>(ItemMountInfo, GetTransientPackage());
	}
}

void UNeonPlayerRespawnComponent::TickComponent(float DeltaTime, enum ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
}

void UNeonPlayerRespawnComponent::OnPossessedPawnChanged(APawn* OldPawn, APawn* NewPawn)
{
	NEON_UE_LOG(this, LogNeonSkill, Log, TEXT("PlayerRespawnComponent %hs"), __FUNCTION__);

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
			// 复活后允许摄像机震动
			EnableCameraModifier(true);
		}
		else
		{
			// 玩家处于死亡或濒死状态, 直接执行
			OnDeathStartedEvent(NewCharacter);
		}
	}
}

void UNeonPlayerRespawnComponent::OnServerReLoginFinished(AActor* InPlayerController)
{
	ALyraPlayerController* LyraPC = Cast<ALyraPlayerController>(InPlayerController);
	if (IsValid(LyraPC))
	{
		if (ALyraCharacter* NewCharacter = LyraPC->GetPawn<ALyraCharacter>())
		{
			auto HealthComp = NewCharacter->GetHealthComponent();
			if (IsValid(HealthComp) && !HealthComp->IsDeadOrDying())
			{
				HealthComp->OnDeathStarted.AddDynamic(this, &ThisClass::OnDeathStartedEvent);
				HealthComp->OnDeathFinished.AddDynamic(this, &ThisClass::OnDeathFinishedEvent);
				// 复活后允许摄像机震动
				EnableCameraModifier(true);
			}
			else
			{
				// 玩家处于死亡或濒死状态, 直接执行
				OnDeathStartedEvent(NewCharacter);
			}
		}
	}
}

void UNeonPlayerRespawnComponent::OnClientReLoginFinished(AActor* InPlayerController)
{
	ALyraPlayerController* LyraPC = Cast<ALyraPlayerController>(InPlayerController);
	if (IsValid(LyraPC))
	{
		if (ALyraCharacter* NewCharacter = LyraPC->GetPawn<ALyraCharacter>())
		{
			auto HealthComp = NewCharacter->GetHealthComponent();
			if (IsValid(HealthComp) && !HealthComp->IsDeadOrDying())
			{
				HealthComp->OnDeathStarted.AddDynamic(this, &ThisClass::OnDeathStartedEvent);
				HealthComp->OnDeathFinished.AddDynamic(this, &ThisClass::OnDeathFinishedEvent);
				// 复活后允许摄像机震动
				EnableCameraModifier(true);
			}
			else
			{
				// 玩家处于死亡或濒死状态, 直接执行
				OnDeathStartedEvent(NewCharacter);
			}
		}
	}
}

void UNeonPlayerRespawnComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(UNeonPlayerRespawnComponent, NeonRespawnSkill);
	DOREPLIFETIME(UNeonPlayerRespawnComponent, RespawnData);
}

void UNeonPlayerRespawnComponent::OnDeathStartedEvent(AActor* OwningActor)
{
	// 死亡流程开始
	NEON_UE_LOG(this, LogNeonSkill, Log, TEXT("PlayerRespawnComponent %hs"), __FUNCTION__);
	
	// 仅在权威端设置死亡清理定时器
	if (GetWorld() && HasAuthority())
	{
		GetWorldTimerManager().SetTimer(CleanupHandle, this, &ThisClass::OnDeathCleanup, CleanupDelayDuration, false);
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

	// 死亡后不允许摄像机震动
	EnableCameraModifier(false);
}

void UNeonPlayerRespawnComponent::OnDeathFinishedEvent(AActor* OwningActor)
{
	// 收集死亡的玩家
	CollectDeathPlayerUID();
	if (GetWorld())
	{
		ClearTimerHandle();
		// 仅在权威端设置等待老的character销毁后生成新的
		if (GetWorld() && HasAuthority())
		{
			GetWorldTimerManager().SetTimer(RespawnHandle, this, &ThisClass::OnPreRespawn, RespawnCDTime, false);
		}
	}
}

void UNeonPlayerRespawnComponent::OnDeathCleanup()
{
	NEON_UE_LOG(this, LogNeonSkill, Log, TEXT("PlayerRespawnComponent %hs"), __FUNCTION__);
	//Todo: 是否有必要在每次死亡重生时清理并重新挂载装备

	// 移除装备道具
	RemoveAllInventoryItemsAndEquipItems();

	// 销毁玩家Character及其ASC
	EndDeathAbilities();
	
	//// 复活前判断逻辑-移动到OnDeathFinished后
	//OnPreRespawn();
}

void UNeonPlayerRespawnComponent::RemoveAllInventoryItemsAndEquipItems(bool bDeepClean)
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

	// 投掷物快捷栏
	if (UNeonProjectileBarComponent* ProjectileBarComponent = GetProjectileBarComp())
	{
		const int32 SlotsNum = ProjectileBarComponent->GetSlots().Num();
		for (int32 SlotIndex = 0; SlotIndex < SlotsNum; ++SlotIndex)
		{
			ProjectileBarComponent->RemoveItemFromSlot(SlotIndex);
		}
	}

	if (UNeonBackpackComponent* BackpackComponent = GetBackpackComp())
	{
		BackpackComponent->DoDeathDrop();
	}
	
	// 切换角色时, 移除所有记录的技能ID
	if (bDeepClean)
	{
		// 重置记录
		NeonRespawnSkill.ResetRecord();
	}
}

ENeonHeroSkillType UNeonPlayerRespawnComponent::GetSkillType(int32 SkillID, bool& bFind) const
{
	if (NeonRespawnSkill.ReplaceableSkillID == SkillID)
	{
		bFind = true;
		return ENeonHeroSkillType::HST_Replaceable;
	}
	else if (NeonRespawnSkill.CoreSkillID == SkillID)
	{
		bFind = true;
		return ENeonHeroSkillType::HST_Core;
	}
	else if (NeonRespawnSkill.UltimateSkillID == SkillID)
	{
		bFind = true;
		return ENeonHeroSkillType::HST_Ultimate;
	}
	else
	{
		if (NeonRespawnSkill.PassiveSkillIDs.Contains(SkillID))
		{
			bFind = true;
			return ENeonHeroSkillType::HST_Passive;
		}
	}

	bFind = false;
	return ENeonHeroSkillType::HST_Core;
}

int32 UNeonPlayerRespawnComponent::GetSkillID(ENeonHeroSkillType InSkillType) const
{
	switch (InSkillType)
	{
	case ENeonHeroSkillType::HST_Replaceable:
		return NeonRespawnSkill.ReplaceableSkillID;
	case ENeonHeroSkillType::HST_Core:
		return NeonRespawnSkill.CoreSkillID;
	case ENeonHeroSkillType::HST_Ultimate:
		return NeonRespawnSkill.UltimateSkillID;
	}

	return INDEX_NONE;
}

void UNeonPlayerRespawnComponent::ChangeHeroSkill(ENeonHeroSkillType SkillType, int32 NewSkillID)
{
	if(NewSkillID <= 0) return;
	
	if (SkillType == ENeonHeroSkillType::HST_Ultimate)
	{
		LoadUltimateSkillData(NewSkillID, ENeonHeroSkillType::HST_Ultimate, true);
	}
	else
	{
		LoadHeroSkillData(NewSkillID, SkillType);
	}
}

void UNeonPlayerRespawnComponent::SwitchReplaceableSkill(int32 NewIndex)
{
	check(HasAuthority());

	ALyraPlayerState* PS = GetPlayerState<ALyraPlayerState>();
	if (!PS)
	{
		return;
	}

	// 数组下标校正为从0开始
	NewIndex-=1;

	FDataRegistryId RegistryId(HeroConfigType, PS->GetHeroID());
	const FNeonHeroConfig* HeroConfig = UDataRegistrySubsystem::Get()->GetCachedItem<FNeonHeroConfig>(RegistryId);
	if (!HeroConfig)
	{
		// 注册表未就绪, 强制异步加载
		TWeakObjectPtr<UNeonPlayerRespawnComponent> WeakThis = MakeWeakObjectPtr(this);
		UDataRegistrySubsystem::Get()->AcquireItem(RegistryId, FDataRegistryItemAcquiredCallback::CreateLambda([WeakThis, NewIndex](const FDataRegistryAcquireResult& ItemHandle)
			{
				// 异步回调函数
				if (!WeakThis.IsValid())
				{
					return;
				}
				if (const FNeonHeroConfig* HeroConfig = ItemHandle.GetItem<FNeonHeroConfig>())
				{
					if (HeroConfig->ReplaceableSkillIDs.IsValidIndex(NewIndex))
					{
						// 切换角色替换技能
						WeakThis->LoadHeroSkillData(HeroConfig->ReplaceableSkillIDs[NewIndex], ENeonHeroSkillType::HST_Replaceable);
					}
				}
			}));
	}
	else
	{
		if (HeroConfig->ReplaceableSkillIDs.IsValidIndex(NewIndex))
		{
			// 切换角色替换技能
			LoadHeroSkillData(HeroConfig->ReplaceableSkillIDs[NewIndex], ENeonHeroSkillType::HST_Replaceable);
		}
	}
}

void UNeonPlayerRespawnComponent::TogglePassiveSkill(bool bEnable)
{
	check(HasAuthority());

	ALyraPlayerState* PS = GetPlayerState<ALyraPlayerState>();
	if (!PS)
	{
		return;
	}

	// 查找被动技能
	FDataRegistryId RegistryId(HeroConfigType, PS->GetHeroID());
	const FNeonHeroConfig* HeroConfig = UDataRegistrySubsystem::Get()->GetCachedItem<FNeonHeroConfig>(RegistryId);
	TArray<int32> PassiveSkillIDs = HeroConfig->PassiveSkillIDs;
	if (PassiveSkillIDs.IsEmpty())
	{
		return;
	}

	if (bEnable)
	{
		for (int32 PassiveSkillID : PassiveSkillIDs)
		{
			// 挂载被动技能
			LoadHeroSkillData(PassiveSkillID, ENeonHeroSkillType::HST_Passive);
		}
	}
	else
	{
		if (auto SkillBarComp = GetSkillBarComp())
		{
			// 移除被动技能
			SkillBarComp->RemoveItemFromSlot(static_cast<int32>(ENeonHeroSkillType::HST_Passive));
		}
	}
}

void UNeonPlayerRespawnComponent::OnRep_RespawnData(FNeonRespawnData OldState)
{
	switch (RespawnData.RespawnState)
	{
	case ERespawnState::NotInRespawn:
		break;
	case ERespawnState::RespawnSelectTeamMateCD:

	case ERespawnState::RespawnZeroResumeCD:

	case ERespawnState::RespawnStreaming:
	{
		UGameplayMessageSubsystem::Get(this).BroadcastMessage(RespawnData.VerbMessage.Verb, RespawnData.VerbMessage);
	}
	}
}

void UNeonPlayerRespawnComponent::OnPreRespawn()
{
	// 仅在权威端执行
	check(HasAuthority());
	
	NEON_UE_LOG(this, LogNeonSkill, Log, TEXT("PlayerRespawnComponent %hs"), __FUNCTION__);
	ClearTimerHandle();
	if (ULyraInventoryManagerComponent* InventorMgrComp = GetInventorMgrComp())
	{
		// 复活券数量是否大于0
		int32 RespawnItemIDFreeCount = InventorMgrComp->GetTotalItemCountByConfigID(RespawnItemIDFree, EItemSourceType::None);
		const bool bHasFreeRespawnItem = RespawnItemIDFreeCount > 0;
		// 复活币数量是否大于0
		int32 RespawnItemIDCount = InventorMgrComp->GetTotalItemCountByConfigID(RespawnItemID, EItemSourceType::None);
		const bool bHasPaidRespawnItem = RespawnItemIDCount > 0;
		
		/*
		// 指挥中枢是否有效
		float _RemainTime;
		auto& CCSubsys = UNeonCommandCenterSubsystem::Get(this);
		const bool bHasValidCCRespawn = !IsCCSpawnCooldown(_RemainTime) && !CCSubsys.GetAllActiveCommandCenters().IsEmpty();*/

		// 判断是否具备复活币或复活券, 或者指挥中枢已经就绪
		if (bHasFreeRespawnItem || bHasPaidRespawnItem)
		{
			// 复活道具数量满足要求 or 指挥中枢就绪
			NEON_UE_LOG(this, LogNeonSkill, Log, TEXT("PlayerRespawnComponent %hs, RespawnItemIDFreeCount:%d, RespawnItemIDCount:%d"), __FUNCTION__, RespawnItemIDFreeCount, RespawnItemIDCount);
			OnRespawnCDTimeArrive();
		}
		else
		{
			// ToDo: 此处应当增加队友是否全部阵亡逻辑判断
			// 根据难度级别获取复活次数归零补偿时间
			float ZeroResumeTime = 5.0f;
			EGameDifficultyLevel DiffLevel = UNeonBlueprintFunctionLibrary::GetGameDifficultyLevel(GetWorld());
			if (CacheItemMountInfo)
			{
				ZeroResumeTime = CacheItemMountInfo->GetZeroResumeTime(DiffLevel);
			}
			NEON_UE_LOG(this, LogNeonSkill, Log, TEXT("PlayerRespawnComponent %hs, ZeroResumeTime:%f, DiffLevel:%hhd"), __FUNCTION__, ZeroResumeTime, DiffLevel);

			// 复活道具数量不足, 执行归零补偿逻辑
			if (const UNeonGameplayGlobalGameSetting* GlobalTags = GetDefault<UNeonGameplayGlobalGameSetting>())
			{
				// 发送归零补偿开始事件 Event.Respawn.ZeroResume
				FLyraVerbMessage Message;
				Message.Verb = GlobalTags->EventTag_Respawn_ZeroResume;
				Message.Instigator = GetOwner();
				Message.Magnitude = ZeroResumeTime;

				RespawnData.VerbMessage = Message;
				RespawnData.TimeStamp = FDateTime::UtcNow().GetSecond();
				RespawnData.RespawnState = ERespawnState::RespawnZeroResumeCD;
				if (IsNetMode(NM_Standalone))
				{
					OnRep_RespawnData(RespawnData);
				}
			}

			// 经历一段倒计时之后进行复活
			GetWorldTimerManager().SetTimer(ZeroResumeHandle, this, &ThisClass::OnZeroResume, ZeroResumeTime, false);
		}
	}
}

void UNeonPlayerRespawnComponent::EndDeathAbilities()
{
	// 仅在权威端处理
	check(HasAuthority());

	NEON_UE_LOG(this, LogNeonSkill, Log, TEXT("PlayerRespawnComponent %hs"), __FUNCTION__);

	ALyraCharacter* Pawn = GetPawn<ALyraCharacter>();
	if (!Pawn)
	{
		return;
	}

	UAbilitySystemComponent* ASC = Pawn->GetAbilitySystemComponent();
	if (!ASC)
	{
		return;
	}

	FGameplayTagContainer DeathAbilityTags;
	DeathAbilityTags.AddTag(FGameplayTag::RequestGameplayTag(TEXT("AbilityTag.Hero.StatusChange.Death")));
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

void UNeonPlayerRespawnComponent::ClearTimerHandle()
{
	if (CleanupHandle.IsValid())
	{
		GetWorldTimerManager().ClearTimer(CleanupHandle);
	}

	if (RespawnHandle.IsValid())
	{
		GetWorldTimerManager().ClearTimer(RespawnHandle);
	}

	if (ZeroResumeHandle.IsValid())
	{
		GetWorldTimerManager().ClearTimer(ZeroResumeHandle);
	}

	if (AfterPossessedHandle.IsValid())
	{
		GetWorldTimerManager().ClearTimer(AfterPossessedHandle);
	}
}

void UNeonPlayerRespawnComponent::ClientNotifyCommandCenterSpawnReady_Implementation()
{
	UGameplayMessageSubsystem& MessageSubsystem = UGameplayMessageSubsystem::Get(this);
	// 冷却事件(UI监听)
	FLyraInteractionDurationMessage DurationMessage;
	DurationMessage.Instigator = GetOwner();
	DurationMessage.Duration = CCSpawnTimerDuration;
	MessageSubsystem.BroadcastMessage(UNeonGameplayGlobalGameSetting::GetMessageTagAbilityCommandCenterRespawn(), DurationMessage);

	// Mirror cooldown locally for UI queries
	if (GetWorld())
	{
		GetWorldTimerManager().ClearTimer(CCSpawnTimer);
		GetWorldTimerManager().SetTimer(CCSpawnTimer, CCSpawnTimerDuration, false);
	}

	// 1004 respawn voice
	if (IsValid(VoiceLine_CCRespawn))
	{
		UAkGameplayStatics::PostEvent(VoiceLine_CCRespawn, nullptr, 0, FOnAkPostEventCallback());
	}
}

bool UNeonPlayerRespawnComponent::IsCCSpawnCooldown(float& RemainingTime) const
{
	if (!GetWorld())
	{
		return false;
	}

	RemainingTime = GetWorld()->GetTimerManager().GetTimerRemaining(CCSpawnTimer);

	return RemainingTime > 0.f;
}

ULyraInventoryManagerComponent* UNeonPlayerRespawnComponent::GetInventorMgrComp()
{
	if (ALyraPlayerState* PS = GetPlayerState<ALyraPlayerState>())
	{
		return PS->FindComponentByClass<ULyraInventoryManagerComponent>();
	}

	return nullptr;
}

ULyraQuickBarComponent* UNeonPlayerRespawnComponent::GetQuickBarComp()
{
	if (APlayerController* PC = GetController<APlayerController>())
	{
		return PC->FindComponentByClass<ULyraQuickBarComponent>();
	}

	return nullptr;
}

UNeonSkillBarComponent* UNeonPlayerRespawnComponent::GetSkillBarComp()
{
	if (APlayerController* PC = GetController<APlayerController>())
	{
		return PC->FindComponentByClass<UNeonSkillBarComponent>();
	}

	return nullptr;
}

UNeonProjectileBarComponent* UNeonPlayerRespawnComponent::GetProjectileBarComp()
{
	if (APlayerController* PC = GetController<APlayerController>())
	{
		return PC->FindComponentByClass<UNeonProjectileBarComponent>();
	}

	return nullptr;
}

UNeonBackpackComponent* UNeonPlayerRespawnComponent::GetBackpackComp()
{
	if (ALyraPlayerState* PS = GetPlayerState<ALyraPlayerState>())
	{
		return PS->FindComponentByClass<UNeonBackpackComponent>();
	}

	return nullptr;
}

void UNeonPlayerRespawnComponent::GetSkillIdFromPS(int32& ReplaceableSkillID, int32& UltimateSkillID) const
{
	if (ALyraPlayerState* PS = GetPlayerState<ALyraPlayerState>())
	{
		int64 TargetUUID = PS->GetPlayerUID();
		if (UNeonDsLogicSubsystem* DsLoginSub = UNeonDsLogicSubsystem::Get(this))
		{
			DsLoginSub->GetRoomMemberInfoSkillIdById(TargetUUID,ReplaceableSkillID,UltimateSkillID);
			NEON_UE_LOG(this, LogNeonDsLogic, Log, TEXT("UNeonPlayerRespawnComponent::GetSkillIdFromPS Data: PlayerUUID=%lld ReplaceableSkillID=%d UltimateSkillID=%d"), TargetUUID, ReplaceableSkillID, UltimateSkillID);
		}
	}
}

void UNeonPlayerRespawnComponent::GetWeaponIdFromPS(int32& SmallWeaponID, int32& HeavyWeaponID) const
{
	if (ALyraPlayerState* PS = GetPlayerState<ALyraPlayerState>())
	{
		int64 TargetUUID = PS->GetPlayerUID();
		if (UNeonDsLogicSubsystem* DsLoginSub = UNeonDsLogicSubsystem::Get(this))
		{
			DsLoginSub->GetRoomMemberInfoWeaponIDById(TargetUUID, SmallWeaponID, HeavyWeaponID);
			NEON_UE_LOG(this, LogNeonDsLogic, Log, TEXT("UNeonPlayerRespawnComponent::GetWeaponIdFromPS Data: PlayerUUID=%lld SmallWeaponID=%d HeavyWeaponID=%d"), TargetUUID, SmallWeaponID, HeavyWeaponID);
		}
	}
}

void UNeonPlayerRespawnComponent::GetItemIDsFromPS(TArray<FDsItemExportData>& ItemIDs) const
{
	if (ALyraPlayerState* PS = GetPlayerState<ALyraPlayerState>())
	{
		int64 TargetUUID = PS->GetPlayerUID();
		if (UNeonDsLogicSubsystem* DsLoginSub = UNeonDsLogicSubsystem::Get(this))
		{
			DsLoginSub->GetRoomMemberInfoItemIDsById(TargetUUID, ItemIDs);
			NEON_UE_LOG(this, LogNeonDsLogic, Log, TEXT("UNeonPlayerRespawnComponent::GetItemIDsFromPS Data: PlayerUUID=%lld ItemSize=%d "), TargetUUID, ItemIDs.Num());
		}
	}
}

void UNeonPlayerRespawnComponent::OnZeroResume()
{
	check(HasAuthority());

	NEON_UE_LOG(this, LogNeonSkill, Log, TEXT("PlayerRespawnComponent %hs"), __FUNCTION__);
	OnRespawnCDTimeArrive();
}

void UNeonPlayerRespawnComponent::OnRespawn()
{
	check(HasAuthority());

	NEON_UE_LOG(this, LogNeonSkill, Log, TEXT("PlayerRespawnComponent %hs"), __FUNCTION__);

	if (IsRespawning)
	{
		return;
	}
	IsRespawning = true;
	ClientStreamingLoadLevel();
	// 发送复活加载地块事件
	if (const UNeonGameplayGlobalGameSetting* GlobalTags = GetDefault<UNeonGameplayGlobalGameSetting>())
	{
		// 发送复活CD事件 Event.Respawn.Duration
		FLyraVerbMessage Message;
		Message.Verb = GlobalTags->EventTag_Respawn_Duration;//加载地块时间
		Message.Instigator = GetOwner();
		MulticastReliableMessage(Message);
		RespawnData.VerbMessage = Message;
		RespawnData.TimeStamp = FDateTime::UtcNow().GetSecond();
		RespawnData.RespawnState = ERespawnState::RespawnStreaming;
		if (IsNetMode(NM_Standalone))
		{
			OnRep_RespawnData(RespawnData);
		}
	}
}

void UNeonPlayerRespawnComponent::ClientStreamingLoadLevel()
{
	if (GetWorld())
	{
		ALyraGameMode* LyraGameMode = Cast<ALyraGameMode>(GetWorld()->GetAuthGameMode());
		if (!IsValid(LyraGameMode))
		{
			NEON_UE_LOG(this, LogNeonBase, Log, TEXT("RestartPlayer: Player start not found, using last start spot"));
			return;
		}
		AController* NewPlayer = Cast<AController>(GetOwner());
		if (!IsValid(NewPlayer))
		{
			NEON_UE_LOG(this, LogNeonBase, Log, TEXT("RestartPlayer: PlayerController is invalid"));
			return;
		}
		AActor* StartSpot = LyraGameMode->FindPlayerStart(NewPlayer);
		if(!IsValid(StartSpot))
		{
			NEON_UE_LOG(this, LogNeonBase, Log, TEXT("RestartPlayer: Player start not found, using last start spot"));
			return;
		}
		// 调用 RequestPlayerRestartNextFrame

		// 查找安全的出生点
		FTransform Trans;
		if (LyraGameMode->GetRespawnPoint(NewPlayer, StartSpot, Trans))
		{
			SpawnTransform = Trans;
			FActorSpawnParameters SpawnInfo;
			SpawnInfo.Owner = GetOwner();

			if (AWPStreamingSourceActor* StreamingSourceActor = GetWorld()->SpawnActor<AWPStreamingSourceActor>(SpawnTransform.GetLocation(), FRotator(), SpawnInfo))
			{
				StreamingSourceActor->OnWPStreamingComplete.AddDynamic(this, &UNeonPlayerRespawnComponent::OnStreamComplete);
			}
		}
		else
		{
			NEON_UE_LOG(this, LogNeonBase, Error, TEXT("RestartPlayer: FindRespawnPoint failed"));
		}
	}
}
void UNeonPlayerRespawnComponent::OnStreamComplete(const FVector& Location)
{
	// 调用 RequestPlayerRestartNextFrame
	if (ALyraGameMode* LyraGameMode = Cast<ALyraGameMode>(GetWorld()->GetAuthGameMode()))
	{
		if (CVarNeonCharacterDestroy.GetValueOnAnyThread())
		{
			LyraGameMode->RequestPlayerRestartNextFrame(GetController<APlayerController>(), true);
		}
		else
		{
			if (APlayerController* PC = Cast<APlayerController>(GetOwner()))
			{
				LyraGameMode->RestartPlayer(PC);
			}
		}
		
		NEON_UE_LOG(this, LogNeonSkill, Log, TEXT("PlayerRespawnComponent => LyraGameMode::RequestPlayerRestartNextFrame"));
	}
	RespawnData.TimeStamp = FDateTime::UtcNow().GetSecond();
	RespawnData.RespawnState = ERespawnState::NotInRespawn;
	if (IsNetMode(NM_Standalone))
	{
		OnRep_RespawnData(RespawnData);
	}
}

void UNeonPlayerRespawnComponent::MulticastReliableMessage_Implementation(const FLyraVerbMessage Message)
{
	UGameplayMessageSubsystem::Get(this).BroadcastMessage(Message.Verb, Message);
}

void UNeonPlayerRespawnComponent::ServerSetForcedSpawnActorAndRespawn_Implementation(AActor* InSpawnActor)
{
	if (!GetWorld())
	{
		return;
	}


	FTimerManager& TimerManager = GetWorldTimerManager();
	const float RemainingTime = TimerManager.GetTimerRemaining(CCSpawnTimer);

	if (TimerManager.IsTimerActive(CCSpawnTimer) && RemainingTime >= SpawnTimerRemainingThreshold)
	{
		NEON_UE_LOG(this, LogNeonSkill, Error, TEXT("Command Center spawn skipped; %.2f seconds remain on CCSpawnTimer"), RemainingTime);
		return;
	}
	ClientNotifyCommandCenterSpawnReady();
	TimerManager.SetTimer(CCSpawnTimer, CCSpawnTimerDuration, false);

	// 更近的位置复活
	SpecialRespawnLocationParams = GetRespawnLocationParams();
	SpecialRespawnLocationParams.InitialStep = 300.f;
	SpecialRespawnLocationParams.FurtherSteps = 300.f;

	SetForcedSpawnActor(InSpawnActor);
	OnRespawn();

	if (IsValid(InSpawnActor))
	{
		NEON_UE_LOG(this, LogNeonSkill, Log, TEXT("PlayerRespawnComponent, Select CommandCenter respawn, Position:%s"), *InSpawnActor->GetActorLocation().ToString());
	}
}

void UNeonPlayerRespawnComponent::ServerRequestRespawnWithRuntimeParams_Implementation(const FNeonRespawnRuntimeParams& InParams)
{
	if (!GetWorld())
	{
		return;
	}

	const bool bIsCommandCenterRequest = IsValid(InParams.ForcedSpawnActor.Get());
	if (bIsCommandCenterRequest)
	{
		FTimerManager& TimerManager = GetWorldTimerManager();
		const float RemainingTime = TimerManager.GetTimerRemaining(CCSpawnTimer);

		if (TimerManager.IsTimerActive(CCSpawnTimer) && RemainingTime >= SpawnTimerRemainingThreshold)
		{
			NEON_UE_LOG(this, LogNeonSkill, Error, TEXT("Command Center spawn skipped; %.2f seconds remain on CCSpawnTimer"), RemainingTime);
			return;
		}

		ClientNotifyCommandCenterSpawnReady();
		TimerManager.SetTimer(CCSpawnTimer, CCSpawnTimerDuration, false);
	}

	SetRespawnRuntimeParams(InParams);
	OnRespawn();
}

void UNeonPlayerRespawnComponent::SetForcedSpawnActor(AActor* InSpawnActor)
{
	FNeonRespawnRuntimeParams RuntimeParams = GetRespawnRuntimeParams();
	RuntimeParams.bUseSpecialSpawnLocationParams = true;
	if (IsValid(InSpawnActor))
	{
		RuntimeParams.ForcedSpawnActor = InSpawnActor;
	}
	else
	{
		RuntimeParams.ForcedSpawnActor.Reset();
	}
	SetRespawnRuntimeParams(RuntimeParams);
	
}

AActor* UNeonPlayerRespawnComponent::ConsumeForcedSpawnActor()
{
	FNeonRespawnRuntimeParams RuntimeParams = GetRespawnRuntimeParams();
	AActor* Result = RuntimeParams.ForcedSpawnActor.Get();
	RuntimeParams.ForcedSpawnActor.Reset();
	SetRespawnRuntimeParams(RuntimeParams);
	return Result;
}

void UNeonPlayerRespawnComponent::InitInventoryOnPossessed()
{
	//Todo: 是否有必要在每次死亡重生时清理并重新挂载装备?
	_InitPlayerInfo();
	
	// 初始化武器道具
	InitWeaponItems();

	// 初始化常规道具
	InitNormalItems();

	// 初始化技能道具
	InitSkillItems();

	// 0号槽位武器的激活, 逻辑在ULyraEquipmentManagerComponent::OnRep_SlotActor()
	//初始化投掷物道具
	//InitProjectileItems();
	
	// 清理收集的死亡玩家
	UnCollectDeathPlayerUID();

	// 0号槽位武器的激活, 逻辑在ULyraEquipmentManagerComponent::OnRep_SlotActor()
	NEON_UE_LOG(this, LogNeonSkill, Log, TEXT("UNeonPlayerRespawnComponent::InitInventoryOnPossessed"));
	// 延迟执行
	GetWorldTimerManager().SetTimer(AfterPossessedHandle, this, &ThisClass::AfterPossessed, AfterPossessedTime, false);
}

void UNeonPlayerRespawnComponent::AfterPossessed()
{
    ClearSelectTeammateData();
    // 重置倒地状态与次数
    if (ALyraCharacter* NewCharacter = GetPawn<ALyraCharacter>())
    {
        if (ULyraHealthComponent* HC = NewCharacter->GetHealthComponent())
        {
            HC->ResetDownedStateOnRespawn();
        }
    }
    if (const UNeonGameplayGlobalGameSetting* GlobalTags = GetDefault<UNeonGameplayGlobalGameSetting>())
    {
        // 发送玩家复活就绪事件 Event.Respawn.Complete  DS+Client
        FLyraVerbMessage Message;
		Message.Verb = GlobalTags->EventTag_Respawn_Complete;
		Message.Instigator = GetPawn<ALyraCharacter>();
		UGameplayMessageSubsystem::Get(this).BroadcastMessage(Message.Verb, Message);

		ALyraGameState* GameState = Cast<ALyraGameState>(GetWorld()->GetGameState());
		if (IsValid(GameState))
		{
			GameState->MulticastReliableMessageToClients(Message);
		}
	}
}

void UNeonPlayerRespawnComponent::_InitPlayerInfo()
{
	if (ALyraPlayerState* PS = GetPlayerState<ALyraPlayerState>())
	{
		int64 TargetUUID = PS->GetPlayerUID();
		if (UNeonDsLogicSubsystem* DsLogicSub = UNeonDsLogicSubsystem::Get(this))
		{
			auto MemberInfoObj = DsLogicSub->GetRoomMemberInfoById(TargetUUID);
			if (MemberInfoObj != nullptr)
			{
				auto PlayerName = MemberInfoObj->MutableRoleInfo()->GetPlayerName();
				PS->SetPlayerName(PlayerName);
			}
		}
	}

}

void UNeonPlayerRespawnComponent::InitWeaponItems()
{
	ULyraInventoryManagerComponent* InventorMgrComp = GetInventorMgrComp();
	ULyraQuickBarComponent* QuickBarComp = GetQuickBarComp();

	if (!InventorMgrComp || !QuickBarComp)
	{
		NEON_UE_LOG(this, LogNeonSkill, Error, TEXT("%hs, InventorMgrComp or QuickBarComp is nullptr"), __FUNCTION__);
		return;
	}

	// 获取武器道具ID列表
	TArray<int32> WeaponItemIDs;

	// 从局外服务读取轻武器与重武器ID
	int32 SmallWeaponID = 0;
	int32 HeavyWeaponID = 0;
	GetWeaponIdFromPS(SmallWeaponID, HeavyWeaponID);
	WeaponItemIDs.Add(SmallWeaponID);
	WeaponItemIDs.Add(HeavyWeaponID);

	//3号槽插入空手位
	if (const UNeonWeaponGlobalGameSetting* GlobalSettings = GetDefault<UNeonWeaponGlobalGameSetting>())
	{
		WeaponItemIDs.Add(GlobalSettings -> EmptyHandID);
	}
	
	for (int32 Index=0; Index<WeaponItemIDs.Num(); Index++)
	{
		// 异步回调函数
		TWeakObjectPtr<UNeonPlayerRespawnComponent> WeakThis = MakeWeakObjectPtr(this);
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
				NEON_UE_LOG(nullptr, LogNeonSkill, Log, TEXT("Asyn function AddItemToSlot, Index:%d,SlotIndex:%d ItemInst:%s"),
					Index,SlotIndex, *GetNameSafe(ItemInstance));
			}
		};

		//策划临时功能，通过配置默认给枪附属道具
		if (IsValid(CacheItemMountInfo))
		{
			if (ALyraPlayerState* PS = GetPlayerState<ALyraPlayerState>())
			{
				if (PS->IsFirstSpawn())
				{
					if (UNeonBackpackComponent* BackpackComp = GetBackpackComp())
					{
						for (auto& WeaponExtraAdditionalItemData : CacheItemMountInfo->WeaponExtraAdditionalItemData)
						{
							if (WeaponExtraAdditionalItemData.Key == WeaponItemIDs[Index])
							{
								for (auto& Pair : WeaponExtraAdditionalItemData.Value.ExtraAdditionalItemIDs)
								{
									BackpackComp->AddItemEntryByID(Pair.Key, Pair.Value,EInventoryChangeReason::Initial, EItemSourceType::None);
									NEON_UE_LOG(this, LogNeonSkill, Log, TEXT("WeaponExtraAdditionalItemData, WeaponItemID:%d,ItemID:%d Count:%d"),
										WeaponItemIDs[Index],Pair.Key, Pair.Value);
								}
							}
						}
					}
				}
			}
		}

		// 添加武器道具到仓库
		InventorMgrComp->GiveItemByItemIDWithFunc(WeaponItemIDs[Index], 1, AddItemToQuickSlot);
	}
}

void UNeonPlayerRespawnComponent::InitProjectileItems()
{
	if (!IsValid(CacheItemMountInfo))
	{
		NEON_UE_LOG(this, LogNeonSkill, Error, TEXT("%hs, ItemMountInfo is nullptr"), __FUNCTION__);
		return;
	}

	ULyraInventoryManagerComponent* InventorMgrComp = GetInventorMgrComp();
	UNeonProjectileBarComponent* ProjectileBarComp = GetProjectileBarComp();

	if (!InventorMgrComp || !ProjectileBarComp)
	{
		NEON_UE_LOG(this, LogNeonSkill, Error, TEXT("%hs, InventorMgrComp or ProjectileBarComp is nullptr"), __FUNCTION__);
		return;
	}

	// 异步回调函数
	TWeakObjectPtr<UNeonPlayerRespawnComponent> WeakThis = MakeWeakObjectPtr(this);
	auto AddItemToProjectileSlot = [WeakThis](ULyraInventoryItemInstance* ItemInstance)
	{
		if (!WeakThis.IsValid() || !ItemInstance)
		{
			return;
		}
		if (UNeonProjectileBarComponent* ProjectileBarComp = WeakThis->GetProjectileBarComp())
		{
			ProjectileBarComp->AddItemToSlot(0, ItemInstance);
			NEON_UE_LOG(nullptr, LogNeonSkill, Log, TEXT("Asyn function AddProjectileItemToSlot SlotIndex:%d ItemInst:%s"),0, *GetNameSafe(ItemInstance));
		}
	};

	// 添加投掷道具到仓库
	InventorMgrComp->GiveItemByItemIDWithFunc(CacheItemMountInfo->TempHandProjectileID, CacheItemMountInfo->TempHandProjectileCount, AddItemToProjectileSlot);
}

void UNeonPlayerRespawnComponent::InitNormalItems()
{
	// 是否为首次出生
	auto IsFirstSpawn = [this]() -> ENeonRespawnType
	{
		if (ALyraPlayerState* PS = GetPlayerState<ALyraPlayerState>())
		{
			if (!PS->IsFirstSpawn())
			{
				NEON_UE_LOG(this, LogNeonDsLogic, Log, TEXT("InitNormalItems Respawn!"));
				return ENeonRespawnType::Respawn;
			}
		}

		NEON_UE_LOG(this, LogNeonDsLogic, Log, TEXT("InitNormalItems IsFirstSpawn!"));
		return ENeonRespawnType::InitSpawn;
	};
	
	if (ALyraPlayerState* PS = GetPlayerState<ALyraPlayerState>())
	{
		int32 ReLoginCount = PS->GetReLoginCount();
		NEON_UE_LOG(this, LogNeonDsLogic, Log, TEXT("InitNormalItems ReLoginCount:%d"), ReLoginCount);
		
		if (!PS->IsFirstSpawn())
		{
			NEON_UE_LOG(this, LogNeonDsLogic, Log, TEXT("InitNormalItems Respawn2!"));
			return;
		}
	}
	
	UNeonBackpackComponent* BackpackComp = GetBackpackComp();
	if (!BackpackComp)
	{
		NEON_UE_LOG(this, LogNeonSkill, Error, TEXT("%hs, UNeonBackpackComponent is nullptr"), __FUNCTION__);
		return;
	}

	ULyraInventoryManagerComponent* InventorMgrComp = GetInventorMgrComp();
	if (!InventorMgrComp)
	{
		NEON_UE_LOG(this, LogNeonSkill, Error, TEXT("%hs, InventorMgrComp is nullptr"), __FUNCTION__);
		return;
	}
	
	// ----------------------临时通过表给与复活币begin-----------------------------------
	// 获取难度等级
	EGameDifficultyLevel DiffLevel = UNeonBlueprintFunctionLibrary::GetGameDifficultyLevel(GetWorld());

	// 获取常规道具ItemID与数量列表,DA_ItemMountData_NeonHero
	TMap<int32, int32> TempNormalItemIDs = CacheItemMountInfo->GetNormalItemIDs(DiffLevel, IsFirstSpawn());
	for (const auto& Pair : TempNormalItemIDs)
	{
		BackpackComp->AddItemEntryByID(Pair.Key, Pair.Value,EInventoryChangeReason::Initial, EItemSourceType::None);
		// 不需要使用返回值
		// InventorMgrComp->GiveItemByItemID(Pair.Key, Pair.Value, EInventoryChangeReason::Initial);
	}
	// ----------------------临时通过表给与复活币End-----------------------------------

	// 统计初始武器道具,用于计算价值
	int32 SmallWeaponID = 0;
	int32 HeavyWeaponID = 0;
	GetWeaponIdFromPS(SmallWeaponID, HeavyWeaponID);
	BackpackComp->SetPrimaryBackpackList(SmallWeaponID, 1, 0);
	BackpackComp->SetPrimaryBackpackList(HeavyWeaponID, 1, 0);

	TMap<int32, int32> BulletBoxID = UNeonBlueprintFunctionLibrary::GetAllBulletBoxItemID(this);
	
	// 获取常规道具ItemID与数量列表
	TArray<FDsItemExportData> NormalItemIDs;
	GetItemIDsFromPS(NormalItemIDs);
	for (const auto& item : NormalItemIDs)
	{
		//值捕获
		auto AsyncFunc = [item](FLyraInventoryEntry& InventoryEntry, int32 ReplicationID)
		{
			ULyraInventoryItemInstance* ItemInstance = InventoryEntry.GetItemInstance();
			if (nullptr == ItemInstance)
			{
				return;
			}
			ItemInstance->SetDuraitity(item.CurDuraitity);
			NEON_UE_LOG(nullptr, LogNeonDsLogic, Log, TEXT("UNeonPlayerRespawnComponent::InitNormalItems, ItemID:%d, StackCount:%d, CurDuraitity:%d"), item.ItemCfgID, InventoryEntry.GetStackCount(), item.CurDuraitity);
		};
		BackpackComp->AddItemEntryByID(item.ItemCfgID, item.ItemNum,EInventoryChangeReason::Initial, AsyncFunc);

		BackpackComp->SetPrimaryBackpackList(item.ItemCfgID, item.ItemNum, item.CurDuraitity);
	}
}

#pragma region SkillItem
void UNeonPlayerRespawnComponent::InitSkillItems(bool bResetUltCharges)
{
	check(HasAuthority());

	ALyraPlayerState* PS = GetPlayerState<ALyraPlayerState>();
	if (!PS)
	{
		return;
	}

	FDataRegistryId RegistryId(HeroConfigType, PS->GetHeroID());
	const FNeonHeroConfig* HeroConfig = UDataRegistrySubsystem::Get()->GetCachedItem<FNeonHeroConfig>(RegistryId);
	if (!HeroConfig)
	{
		// 注册表未就绪, 强制异步加载
		TWeakObjectPtr<UNeonPlayerRespawnComponent> WeakThis = MakeWeakObjectPtr(this);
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

void UNeonPlayerRespawnComponent::InitSkillItemInner(const FNeonHeroConfig* HeroConfig, bool bResetUltCharges)
{
	if (!HeroConfig)
	{
		NEON_UE_LOG(this, LogNeonSkill, Error, TEXT("%hs, HeroConfig is nullptr"), __FUNCTION__);
		return;
	}

	// 从局外服务读取替换技能ID与战略大招ID
	int32 ReplaSkillIDFromGS = 0;
	int32 UltiSkillIDFromGS = 0;
	GetSkillIdFromPS(ReplaSkillIDFromGS, UltiSkillIDFromGS);
	
	// 替换技能初始化
	if (!HeroConfig->ReplaceableSkillIDs.IsEmpty())
	{
		// 用首个替换技能初始化
		int32 LoadReplaceableSkillID = HeroConfig->ReplaceableSkillIDs[0];
		if (NeonRespawnSkill.ReplaceableSkillID > 0)
		{
			// 先尝试从RespawnComp读取替换技能配置, 首次登录时该值为0
			LoadReplaceableSkillID = NeonRespawnSkill.ReplaceableSkillID;
		}
		else if(ReplaSkillIDFromGS > 0)
		{
			// 再尝试从局外服务获取替换技能配置
			LoadReplaceableSkillID = ReplaSkillIDFromGS;
		}
		
		// 加载替换技能
		LoadHeroSkillData(LoadReplaceableSkillID, ENeonHeroSkillType::HST_Replaceable);
	}

	// 加载核心技能
	LoadHeroSkillData(HeroConfig->CoreSkillID, ENeonHeroSkillType::HST_Core);

	// 加载大招技能
	int32 LoadUltiSkillID = UltiSkillIDFromGS >0 ? UltiSkillIDFromGS : HeroConfig->UltimateSkillID;
	LoadUltimateSkillData(LoadUltiSkillID, ENeonHeroSkillType::HST_Ultimate, bResetUltCharges);

	// 加载被动技能, 可能有多个
	for (const int32 PassiveSkillID : HeroConfig->PassiveSkillIDs)
	{
		LoadHeroSkillData(PassiveSkillID, ENeonHeroSkillType::HST_Passive);
	}

	//初始化性别
	if (ALyraPlayerState* PS = GetPlayerState<ALyraPlayerState>())
	{
		PS->SetSex(HeroConfig->bHeroSexIsMale);
	}
}

void UNeonPlayerRespawnComponent::LoadHeroSkillData(int32 SkillID, ENeonHeroSkillType SkillType)
{
	// 查找技英雄技能数据
	FDataRegistryId RegistryId(HeroSkillRegistryType, FName(FString::FromInt(SkillID)));
	const FNeonHeroSkillData* NeonHeroSkillData = UDataRegistrySubsystem::Get()->GetCachedItem<FNeonHeroSkillData>(RegistryId);
	if (!NeonHeroSkillData)
	{
		// 注册表未就绪, 强制异步加载
		TWeakObjectPtr<UNeonPlayerRespawnComponent> WeakThis = MakeWeakObjectPtr(this);
		UDataRegistrySubsystem::Get()->AcquireItem(RegistryId, FDataRegistryItemAcquiredCallback::CreateLambda([this, WeakThis, SkillID, SkillType](const FDataRegistryAcquireResult& ItemHandle)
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
		}));
	}
	else
	{
		OnHeroSkillDataLoaded(SkillID, NeonHeroSkillData, SkillType);
	}
}

void UNeonPlayerRespawnComponent::AttachReplaceableSkillMeshesToSlots(const FNeonHeroSkillData* NeonHeroSkillData, ENeonHeroSkillType SkillType)
{
	if (SkillType == ENeonHeroSkillType::HST_Replaceable)
	{
		if (ALyraPlayerController* OwnerController = Cast<ALyraPlayerController>(GetOwner()))
		{
			if (ALyraCharacter* OwnerHero = Cast<ALyraCharacter>(OwnerController->GetPawn()))
			{
				for (int i = 0; i < SkillAttachComponents.Num(); ++i)
				{
					if (SkillAttachComponents[i])
					{
						OwnerHero->RemoveOwnedComponent(SkillAttachComponents[i]);
						SkillAttachComponents[i]->DestroyComponent();
						SkillAttachComponents[i] = nullptr;
					}
				}
				SkillAttachComponents.Empty();
		
				if (!NeonHeroSkillData->ReplaceableSkillInfo.IsEmpty())
				{
					if (UNeonCharacterSkeletalMeshComponent* OwnerSKComponent = Cast<UNeonCharacterSkeletalMeshComponent>(OwnerHero->GetMesh()))
					{
						for (auto AttachedInfo : NeonHeroSkillData->ReplaceableSkillInfo)
						{
							// 生成模型
							if (!AttachedInfo.SkillMesh) continue;
							if (UMeshComponent* SkillComponent = NewObject<UMeshComponent>(OwnerHero, AttachedInfo.SkillMesh))
							{
								SkillComponent->SetIsReplicated(true);
								SkillComponent->RegisterComponent();
								SkillComponent->AttachToComponent(OwnerSKComponent, FAttachmentTransformRules(AttachedInfo.AttachmentRule, true), AttachedInfo.AttachedSocketName);
								SkillComponent->SetRelativeTransform(AttachedInfo.AttachedSocketTransform);
								OwnerHero->AddOwnedComponent(SkillComponent);
								SkillAttachComponents.AddUnique(SkillComponent);
							}
						}
					}
				}
			}
		}
	}
}

void UNeonPlayerRespawnComponent::OnHeroSkillDataLoaded(int32 SkillID, const FNeonHeroSkillData* NeonHeroSkillData, ENeonHeroSkillType SkillType)
{
	// attach 替换技能模型到插槽
	AttachReplaceableSkillMeshesToSlots(NeonHeroSkillData,SkillType);

	// 添加技能道具到槽位
	AddHeroSkillToSlot(NeonHeroSkillData, SkillType);
	
	// 记录技能道具数据
	RecordSKill(SkillID, SkillType);
}

void UNeonPlayerRespawnComponent::AddHeroSkillToSlot(const FNeonHeroSkillData* NeonHeroSkillData, ENeonHeroSkillType SkillType)
{
	ULyraInventoryManagerComponent* InventorMgrComp = GetInventorMgrComp();
	UNeonSkillBarComponent* SkillBarComp = GetSkillBarComp();
	if (!InventorMgrComp || !SkillBarComp)
	{
		NEON_UE_LOG(this, LogNeonSkill, Error, TEXT("%hs, InventorMgrComp or SkillBarComp is nullptr"), __FUNCTION__);
		return;
	}
	
	// 移除原槽位的技能道具
	SkillBarComp->RemoveItemFromSlot(static_cast<int32>(SkillType));

	// 添加技能道具实例
	AddSkillItemToSlot(InventorMgrComp, SkillBarComp, NeonHeroSkillData->SkillDefinition, SkillType);
}

void UNeonPlayerRespawnComponent::RecordSKill(int32 SkillID, ENeonHeroSkillType SkillType)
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

void UNeonPlayerRespawnComponent::LoadUltimateSkillData(int32 SkillID, ENeonHeroSkillType SkillType, bool bResetUltCharges)
{
	// 查找技能
	FDataRegistryId RegistryId(UltimateSkillRegistryType, FName(FString::FromInt(SkillID)));
	const FNeonUltimateSkillData* NeonUltimateSkillData = UDataRegistrySubsystem::Get()->GetCachedItem<FNeonUltimateSkillData>(RegistryId);
	if (!NeonUltimateSkillData)
	{
		// 注册表未就绪, 强制异步加载
		TWeakObjectPtr<UNeonPlayerRespawnComponent> WeakThis = MakeWeakObjectPtr(this);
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

void UNeonPlayerRespawnComponent::OnUltimateSkillDataLoaded(int32 SkillID, const FNeonUltimateSkillData* UltimateSkillData, ENeonHeroSkillType SkillType, bool bResetUltCharges)
{
	AddUltimateSkillToSlot(bResetUltCharges, UltimateSkillData, SkillType);
	SwitchTrainCarriage(SkillID);
	RecordSKill(SkillID, SkillType);
}

void UNeonPlayerRespawnComponent::AddUltimateSkillToSlot(bool bResetUltCharges, const FNeonUltimateSkillData* UltimateSkillData, ENeonHeroSkillType SkillType)
{
	ULyraInventoryManagerComponent* InventorMgrComp = GetInventorMgrComp();
	UNeonSkillBarComponent* SkillBarComp = GetSkillBarComp();
	if (!InventorMgrComp || !SkillBarComp)
	{
		NEON_UE_LOG(this, LogNeonSkill, Error, TEXT("%hs, InventorMgrComp or SkillBarComp is nullptr"), __FUNCTION__);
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

void UNeonPlayerRespawnComponent::AddSkillItemToSlot(ULyraInventoryManagerComponent* InventorMgrComp, UNeonSkillBarComponent* SkillBarComp, const TSubclassOf<ULyraInventoryItemDefinition>& SkillDefinition, ENeonHeroSkillType SkillType)
{
	if (!SkillDefinition)
	{
		return;
	}
	
	if (ULyraInventoryItemInstance* ItemInst = InventorMgrComp->AddItemDefinition(SkillDefinition))
	{
		SkillBarComp->AddItemToSlot(static_cast<int32>(SkillType), ItemInst);
		NEON_UE_LOG(this, LogNeonSkill, Log, TEXT("InitHeroSkills AddItemToSlot, SlotIndex: %d"), static_cast<int32>(SkillType));
	}
}

void UNeonPlayerRespawnComponent::SwitchTrainCarriage(int32 SkillID)
{
	ALyraCharacter* Pawn = GetPawn<ALyraCharacter>();
	ANeonTrainBase* TrainActor = UNeonBlueprintFunctionLibrary::GetTrainActor(Pawn);
	if (TrainActor && Pawn && SkillID > 0)
	{
		ALyraPlayerState* PlayerState = Pawn->GetLyraPlayerState();
		if (!PlayerState)
		{
			NEON_UE_LOG(this, LogNeonBase, Error, TEXT("%hs, PlayerState is nullptr"), __FUNCTION__);
			return;
		}

		const int64 PlayerUID = PlayerState->GetPlayerUID();
		// 同步客户端的列车车厢数据
		TrainActor->UpdateTrainCarriageFastArray(PlayerUID, SkillID);
		// 切换服务端的列车车厢
		TrainActor->SwitchTrainCarriage(PlayerUID, SkillID);
	}
}
#pragma endregion SkillItem

bool UNeonPlayerRespawnComponent::ChangeWeaponItemID(int32 ItemID, int32 SlotIndex)
{
	if (IsValid(CacheItemMountInfo))
	{
		// 获取难度等级
		EGameDifficultyLevel DiffLevel = UNeonBlueprintFunctionLibrary::GetGameDifficultyLevel(GetWorld());
		const FString DifficultyEnumTypeName = StaticEnum<EGameDifficultyLevel>()->GetNameStringByIndex(static_cast<int32>(DiffLevel));
		NEON_UE_LOG(this, LogNeonBase, Log, TEXT("ChangeWeaponItemID ItemID: %d, SlotIndex: %d, DiffLevel: %s"), ItemID, SlotIndex, *DifficultyEnumTypeName);
		
		return CacheItemMountInfo->ChangeWeaponItemID(ItemID, SlotIndex, DiffLevel);
	}

	return false;
}

void UNeonPlayerRespawnComponent::EnableCameraModifier(bool bEnable) const
{
	if (APlayerController* PC = GetController<APlayerController>())
	{
		if (ANeonPlayerCameraManager* CameraManager = UNeonBlueprintFunctionLibrary::GetNeonPlayerCameraManagerFromController(PC))
		{
			CameraManager->SetShouldApplyCameraModifiers(bEnable);
		}
	}
}

#pragma region 选择队友附近复活
void UNeonPlayerRespawnComponent::SetSelectTeammatePlayerUID_Implementation(int64 PlayerUID)
{
	FNeonRespawnRuntimeParams RuntimeParams = GetRespawnRuntimeParams();
	RuntimeParams.SelectTeammatePlayerUID = PlayerUID;
	
	// 消耗复活币 或 复活券, 消耗结果不影响复活
	if (ULyraInventoryManagerComponent* InventorMgrComp = GetInventorMgrComp())
	{
		if (!InventorMgrComp->ConsumeItemsByConfigID(RespawnItemIDFree, 1))
		{
			InventorMgrComp->ConsumeItemsByConfigID(RespawnItemID, 1);
		}
	}
	
	// 重置复活运行时参数, 确保不走 EDeathReason::Boundary 或 EDeathReason::WaterBoundary 逻辑
	SetRespawnRuntimeParams(RuntimeParams);

	// 选择队友复活
	if (RuntimeParams.SelectTeammatePlayerUID  > 0 && !GetWorldTimerManager().IsTimerActive(RespawnHandle))
	{
		OnRespawn();

		if (GetWorldTimerManager().IsTimerActive(RespawnSelectTeammateHandle))
		{
			GetWorldTimerManager().ClearTimer(RespawnSelectTeammateHandle);
		}
	}

	NEON_UE_LOG(this, LogNeonSkill, Log, TEXT("PlayerRespawnComponent %hs, %d"), __FUNCTION__, PlayerUID);
}

void UNeonPlayerRespawnComponent::OnRespawnCDTimeArrive()
{
	// 权威端逻辑
	check(HasAuthority());

	NEON_UE_LOG(this, LogNeonSkill, Log, TEXT("PlayerRespawnComponent %hs"), __FUNCTION__);

	RespawnHandle.Invalidate();

	if (!IsValid(GetWorld()))
	{
		return;
	}
	ALyraGameState* GameState = Cast<ALyraGameState>(GetWorld()->GetGameState());
	if (!IsValid(GameState))
	{
		return;
	}

	// 指挥中枢是否有效
	float _RemianTime;
	auto& CCSubsys = UNeonCommandCenterSubsystem::Get(this);
	bool bHasValidCCRespawn = !IsCCSpawnCooldown(_RemianTime)&& !CCSubsys.GetAllActiveCommandCenters().IsEmpty();
	
	// 只有一个玩家 and 指挥中枢不合法=>直接复活, 否则进入选点复活模式
	if (GameState->PlayerArray.Num()<=1 && !bHasValidCCRespawn)
	{
		// 消耗复活币 或 复活券, 消耗结果不影响复活(有复活币才能走到这里)
		if (ULyraInventoryManagerComponent* InventorMgrComp = GetInventorMgrComp())
		{
			if (!InventorMgrComp->ConsumeItemsByConfigID(RespawnItemIDFree, 1))
			{
				InventorMgrComp->ConsumeItemsByConfigID(RespawnItemID, 1);
			}
		}
		// 不用关心道具是否消耗成功, 直接调用复活逻辑
		OnRespawn();
	}
	else
	{
		// 发送选择队友进行复活事件, 这会打开复活选点地图Widget
		if (const UNeonGameplayGlobalGameSetting* GlobalTags = GetDefault<UNeonGameplayGlobalGameSetting>())
		{
			FLyraVerbMessage Message;
			Message.Verb = GlobalTags->EventTag_Respawn_SelectTeammatePoint;
			Message.Instigator = GetOwner();
			Message.Magnitude = SelectTeammateTime;

			RespawnData.VerbMessage = Message;
			RespawnData.TimeStamp = FDateTime::UtcNow().GetSecond();
			RespawnData.RespawnState = ERespawnState::RespawnSelectTeamMateCD;
			if (IsNetMode(NM_Standalone))
			{
				OnRep_RespawnData(RespawnData);
			}
		}
		// 选择队友复活界面的等待逻辑
		GetWorldTimerManager().SetTimer(RespawnSelectTeammateHandle, this, &ThisClass::OnRespawn, SelectTeammateTime + 1.f, false);
	}
}

void UNeonPlayerRespawnComponent::CollectDeathPlayerUID()
{
	ALyraGameState* GameState = Cast<ALyraGameState>(GetWorld()->GetGameState());
	if (!IsValid(GameState))  return;

	ULyraPlayerSpawningManagerComponent* PlayerSpawningComponent = GameState->FindComponentByClass<ULyraPlayerSpawningManagerComponent>();
	if (!IsValid(PlayerSpawningComponent))  return;

	ALyraPlayerController* LyraPC = GetController<ALyraPlayerController>();
	if (!IsValid(LyraPC)) return;

	ALyraPlayerState* LyraPS = LyraPC->GetLyraPlayerState();
	if (!IsValid(LyraPS)) return;

	PlayerSpawningComponent->AddToDeathPlayerUIDs(LyraPS->GetPlayerUID());
}

void UNeonPlayerRespawnComponent::UnCollectDeathPlayerUID()
{
	ALyraGameState* GameState = Cast<ALyraGameState>(GetWorld()->GetGameState());
	if (!IsValid(GameState))  return;

	ULyraPlayerSpawningManagerComponent* PlayerSpawningComponent = GameState->FindComponentByClass<ULyraPlayerSpawningManagerComponent>();
	if (!IsValid(PlayerSpawningComponent))  return;

	ALyraPlayerController* LyraPC = GetController<ALyraPlayerController>();
	if (!IsValid(LyraPC)) return;

	ALyraPlayerState* LyraPS = LyraPC->GetLyraPlayerState();
	if (!IsValid(LyraPS)) return;

	PlayerSpawningComponent->RemoveFromDeathPlayerUIDs(LyraPS->GetPlayerUID());
}

void UNeonPlayerRespawnComponent::ClearSelectTeammateData()
{
	IsRespawning = false;
	RuntimeRespawnParams.SelectTeammatePlayerUID = -1;
	GetWorld()->GetTimerManager().ClearTimer(RespawnSelectTeammateHandle);
	GetWorld()->GetTimerManager().ClearTimer(RespawnHandle);
	GetWorld()->GetTimerManager().ClearTimer(ZeroResumeHandle);
}

void UNeonPlayerRespawnComponent::ForcedResurrectionFirstPlayer()
{
	NEON_UE_LOG(this, LogNeonSkill, Log, TEXT("PlayerRespawnComponent %hs"), __FUNCTION__);

	GetWorld()->GetTimerManager().ClearTimer(RespawnSelectTeammateHandle);
	GetWorld()->GetTimerManager().ClearTimer(RespawnHandle);
	GetWorld()->GetTimerManager().ClearTimer(ZeroResumeHandle);
	OnRespawn();
}
#pragma endregion
