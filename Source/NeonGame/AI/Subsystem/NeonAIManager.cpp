#include "NeonAIManager.h"

#include "DataRegistrySubsystem.h"
#include "imgui.h"
#include "AI/NeonAISettings.h"
#include "AI/Behavior/NeonAIBehaviorSettings.h"
#include "AI/Hatred/NeonAIHatredTargetFilter.h"
#include "AI/Spawn/NeonAISpawnSettings.h"
#include "AI/NeonAICommon.h"
#include "AI/StateManage/NeonAIStateManageComponent.h"
#include "Buff/NeonBuffManagerSubsystem.h"
#include "Subsystems/SubsystemCollection.h"
#include "System/Asset/NeonAssetManager.h"
#include "Tools/NeonBlueprintFunctionLibrary.h"
#include "GameModes/LyraGameState.h"
#include "Tools/NeonLogSetting.h"

static TAutoConsoleVariable<int32> CVarForceBlockAllHatredTargetSelected(
	TEXT("Neon.AI.Hatred.ForceBlockAllHatredTargetSelection"),
	0,
	TEXT("强制阻塞所有仇恨目标\n")
	TEXT("0: 关闭, 1: 开启"),
	ECVF_Cheat);

void UNeonAIManager::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	// 初始化行为状态描述映射
	InitializeBehaviorDescriptionMap();
	// 初始化配置资产
	InitializeConfigAsset();
}

void UNeonAIManager::Deinitialize()
{
	Super::Deinitialize();
	GlobalHatredTargetFilters.Empty();
	BehaviorDescriptionMap.Empty();
	CachedAICharacterEnabledStatusMap.Empty();
	AIHandleMap.Empty();
	AIHandleToCharacterMap.Empty();
	AIHandleGridEntries.Empty();
}

void UNeonAIManager::Tick(float DeltaTime)
{
	const bool bAuthority = GetWorld()->GetNetMode() != NM_Client;

	if (bAuthority)
	{
		TickHatredTargetFilters(DeltaTime);
	}
}

TStatId UNeonAIManager::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UNeonAIManager, STATGROUP_Tickables);
}

void UNeonAIManager::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	UNeonBuffManagerSubsystem* BuffManager = GetWorld()->GetSubsystem<UNeonBuffManagerSubsystem>();
	if (BuffManager)
	{
		BuffManager->OnServerCharacterBuffStatusChange.AddUniqueDynamic(this, &UNeonAIManager::OnCharacterBuffStatusChange);
	}
}

bool UNeonAIManager::ShouldCreateSubsystem(UObject* Outer) const
{
	return Super::ShouldCreateSubsystem(Outer);
}

const UNeonAIManager* UNeonAIManager::Get(const UObject* WorldContextObject)
{
	if (UWorld* World = GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::LogAndReturnNull))
	{
		return World->GetSubsystem<UNeonAIManager>();
	}
	return nullptr;
}

UNeonAIManager* UNeonAIManager::GetMutable(UObject* WorldContextObject)
{
	if (UWorld* World = GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::LogAndReturnNull))
	{
		return World->GetSubsystem<UNeonAIManager>();
	}
	return nullptr;
}

#pragma region Config

bool UNeonAIManager::GetCharacterConfigTableRow(const FGameplayTag& AssetTag,
	FNeonAICharacterConfigTableRow& OutConfigRow) const
{
	if (const FNeonAICharacterConfigTableRow* CharacterConfigRow = TryGetCharacterConfigTableRow(AssetTag))
	{
		OutConfigRow = *CharacterConfigRow;
		return true;
	}
	return false;
}

const FNeonAICharacterConfigTableRow* UNeonAIManager::TryGetCharacterConfigTableRow(const FGameplayTag& AssetTag) const
{
	const UNeonAISettings* AISettings = UNeonAISettings::GetPtr();
	if (!AISettings)
	{
		return nullptr;
	}
	// 自动加载，通过Directories to Scan指定扫描目录。在项目设置下的Game/DataRegistry里
	// 同时在DR的配置中设置PrecacheTable为True
	const FDataRegistryId RegistryId(AISettings->RegistryType_Character, AssetTag.GetTagName());
	const FNeonAICharacterConfigTableRow* CharacterConfigRow = UDataRegistrySubsystem::Get()->GetCachedItem<FNeonAICharacterConfigTableRow>(RegistryId);
	return CharacterConfigRow;
}

ENeonMonsterSizeType UNeonAIManager::GetMonsterSizeByTag(const FGameplayTag& Tag) const
{
	if (const FNeonAICharacterConfigTableRow* CharacterConfigRow = TryGetCharacterConfigTableRow(Tag))
	{
		return CharacterConfigRow->Size;
	}
	return ENeonMonsterSizeType::Max;
}

bool UNeonAIManager::GetDifficultyConfigTableRow(FNeonAIDifficultyConfigTableRow& OutConfigRow) const
{
	const EGameDifficultyLevel DifficultyLevel = UNeonBlueprintFunctionLibrary::GetGameDifficultyLevel(GetWorld());
	if (DifficultyLevel == EGameDifficultyLevel::None)
	{
		NEON_UE_LOG(this, LogNeonAIData, Warning, TEXT(" use %s as world context object got DifficultyLevel is invalid"), *GetNameSafe(GetWorld()));
		return false;
	}

	// TODO: 引入更多判断条件
	return GetDifficultyConfigTableRowByDifficultyLevel(DifficultyLevel, OutConfigRow);
}

bool UNeonAIManager::GetDifficultyConfigTableRowByName(const FName DifficultyName,
                                                       FNeonAIDifficultyConfigTableRow& OutConfigRow) const
{
	if (DifficultyName.IsNone())
	{
		return false;
	}
	// 自动加载，通过Directories to Scan指定扫描目录。在项目设置下的Game/DataRegistry里
	// 同时在DR的配置中设置PrecacheTable为True
	const FDataRegistryId RegistryId(UNeonAISettings::Get().RegistryType_Difficulty, DifficultyName);
	const FNeonAIDifficultyConfigTableRow* DifficultyConfigRow = UDataRegistrySubsystem::Get()->GetCachedItem<FNeonAIDifficultyConfigTableRow>(RegistryId);
	if (!DifficultyConfigRow)
	{
		NEON_UE_LOG(this, LogNeonAIData, Warning, TEXT("DifficultyConfigDataTable not found for %s"), *DifficultyName.ToString());
		return false;
	}
	OutConfigRow = *DifficultyConfigRow;
	NEON_UE_LOG(this, LogNeonAIData, Log, TEXT(" succeed to get DifficultyConfigTableRow for %s"), *DifficultyName.ToString());
	return true;
}

bool UNeonAIManager::GetDifficultyConfigTableRowByDifficultyLevel(const EGameDifficultyLevel DifficultyName,
	FNeonAIDifficultyConfigTableRow& OutConfigRow) const
{
	FString EnumNameAsString = UEnum::GetValueAsString(DifficultyName);
	FString RightSide;
	EnumNameAsString.Split(TEXT("::"), nullptr, &RightSide);
	
	return GetDifficultyConfigTableRowByName(FName(RightSide), OutConfigRow);
}

bool UNeonAIManager::GetLevelConfigTableRow(FNeonAILevelConfigTableRow& OutConfigRow) const
{
	static FName DefaultLevelID = TEXT("Default");
	const FDataRegistryId RegistryId(UNeonAISettings::Get().RegistryType_Level, DefaultLevelID);
	const FNeonAILevelConfigTableRow* LevelConfigRow = UDataRegistrySubsystem::Get()->GetCachedItem<FNeonAILevelConfigTableRow>(RegistryId);
	if (!LevelConfigRow)
	{
		NEON_UE_LOG(this, LogNeonAIData, Warning, TEXT("LevelConfigDataTable not found for %s"), *DefaultLevelID.ToString());
		return false;
	}
	OutConfigRow = *LevelConfigRow;
	NEON_UE_LOG(this, LogNeonAIData, Log, TEXT(" succeed to get LevelConfigTableRow for %s"), *DefaultLevelID.ToString());
	return true;
}

int32 UNeonAIManager::GetDifficultConfigDefaultMonsterLevel() const
{
	FNeonAIDifficultyConfigTableRow DifficultyConfig;
	if (GetDifficultyConfigTableRow(DifficultyConfig))
	{
		return DifficultyConfig.DefaultMonsterLevel;
	}
	return 1;
}

bool UNeonAIManager::GetInitialDeployEntryByTag(const FGameplayTag& Tag, FNeonAIInitialDeployEntry& OutConfigRow)
{
	if (bInitialDeployConfigCached)
	{
		if (CachedInitialDeployEntries.Contains(Tag))
		{
			OutConfigRow = CachedInitialDeployEntries[Tag];
			return true;
		}
		else
		{
			NEON_UE_LOG(this, LogNeonAIData, Warning, TEXT(" initial deploy config not cached"));
		}
	}
	return false;
}

FGameplayTag UNeonAIManager::GetBehaviorDescriptionTag(const FNeonAIBehaviorStateDescription& BehaviorDescription) const
{
	// 从行为描述映射中获取标签
	if (BehaviorDescriptionMap.Contains(BehaviorDescription))
	{
		return BehaviorDescriptionMap[BehaviorDescription];
	}
	return FGameplayTag();
}

FNeonAIBehaviorStateDescription UNeonAIManager::GetBehaviorStateDescription(const FGameplayTag& Tag) const
{
	// 从行为状态信息映射中获取行为状态描述
	const UNeonAIBehaviorSettings* BehaviorSettings = UNeonAIBehaviorSettings::Get();
	if (BehaviorSettings && BehaviorSettings->BehaviorStateInformationMap.Contains(Tag))
	{
		return BehaviorSettings->BehaviorStateInformationMap[Tag];
	}
	return FNeonAIBehaviorStateDescription();
}

void UNeonAIManager::InitializeConfigAsset()
{
	// TODO: 调用时机的把握
	FNeonAILevelConfigTableRow ConfigRow;
	if (!GetLevelConfigTableRow(ConfigRow))
	{
		NEON_UE_LOG(this, LogNeonAIData, Warning, TEXT("LevelConfigDataTable not found"));
		return;
	}

	// TODO: 开启异步记载机制
	LoadLevelConfigAsset(ConfigRow, false);
}

void UNeonAIManager::LoadLevelConfigAsset(const FNeonAILevelConfigTableRow& ConfigRow, bool bAsync)
{
	NEON_UE_LOG(this, LogNeonAIData, Log, TEXT("load LevelConfigAsset async: %d, Description: %s"), bAsync, *ConfigRow.Description);
	FStreamableManager& StreamableManager = UNeonAssetManager::Get().GetStreamableManager();
	if (bAsync)
	{
		TArray<FSoftObjectPath> SoftObjectPaths;
		SoftObjectPaths.Add(ConfigRow.InitialDeployConfig.ToSoftObjectPath());
		SoftObjectPaths.Add(ConfigRow.DeliveryConfig.ToSoftObjectPath());
		SoftObjectPaths.Add(ConfigRow.InvasionEventConfig.ToSoftObjectPath());
		StreamableManager.RequestAsyncLoad(SoftObjectPaths, FStreamableDelegate::CreateUObject(this, &UNeonAIManager::OnLevelConfigAssetLoaded, ConfigRow));
	}
	else
	{
		StreamableManager.LoadSynchronous(ConfigRow.InvasionEventConfig);
		StreamableManager.LoadSynchronous(ConfigRow.DeliveryConfig);
		StreamableManager.LoadSynchronous(ConfigRow.InitialDeployConfig);
		OnLevelConfigAssetLoaded(ConfigRow);
	}
}

void UNeonAIManager::OnLevelConfigAssetLoaded(FNeonAILevelConfigTableRow ConfigRow)
{
	NEON_UE_LOG(this, LogNeonAIData, Log, TEXT("load LevelConfigAsset finished, Description: %s"), *ConfigRow.Description);
	
	InvasionEventConfigAsset = ConfigRow.InvasionEventConfig.Get();
	if (IsValid(InvasionEventConfigAsset))
	{
		NEON_UE_LOG(this, LogNeonAIData, Log, TEXT(" invasion event config loaded: %s"), *GetNameSafe(InvasionEventConfigAsset));
	}
	
	InitialDeployConfig = ConfigRow.InitialDeployConfig.Get();
	if (IsValid(InitialDeployConfig))
	{
		// for (const auto& Entry : InitialDeployConfig->DeployEntries)
		// {
		// 	NEON_UE_LOG(this, LogNeonAIData, Log, TEXT(" initial deploy entry: %s, bEnable: %d"), *Entry.Name.ToString(), Entry.bEnable);
		// 	if (Entry.bEnable)
		// 	{
		// 		for (const FGameplayTag& SpawnTag : Entry.SpawnPointTags)
		// 		{
		// 			if (SpawnTag.IsValid())
		// 			{
		// 				if (!CachedInitialDeployEntries.Contains(SpawnTag))
		// 				{
		// 					CachedInitialDeployEntries.Add(SpawnTag, Entry);
		// 					NEON_UE_LOG(this, LogNeonAIData, Log, TEXT(" initial deploy entry spawn point tag: %s"), *SpawnTag.ToString());
		// 				}
		// 				else
		// 				{
		// 					NEON_UE_LOG(this, LogNeonAIData, Warning, TEXT(" initial deploy entry %s spawn point tag: %s is already registered"), *Entry.Name.ToString(), *SpawnTag.ToString());
		// 				}
		// 			}
		// 		}
		// 	}
		// }

		for (const auto& Entry : InitialDeployConfig->DeployEntries)
		{
			NEON_UE_LOG(this, LogNeonAIData, Log, TEXT(" initial deploy entry: %s, bEnable: %d"), *Entry.Name.ToString(), Entry.bEnable);
			if (!Entry.bEnable)
			{
				continue;
			}
			
			// 注册模板中的生成点Tag
			for (const FNeonAIInitialDeployEntryTemplateConfig& TemplateConfig : Entry.TemplateConfigs)
			{
				for (const FGameplayTag& SpawnTag : TemplateConfig.SpawnPointTags)
				{
					if (!SpawnTag.IsValid())
					{
						continue;
					}
					
					if (!CachedInitialDeployEntries.Contains(SpawnTag))
					{
						CachedInitialDeployEntries.Add(SpawnTag, Entry);
						NEON_UE_LOG(this, LogNeonAIData, Log, TEXT(" initial deploy entry spawn point tag: %s"), *SpawnTag.ToString());
					}
					else
					{
						NEON_UE_LOG(this, LogNeonAIData, Warning, TEXT(" initial deploy entry %s spawn point tag: %s is already registered"), *Entry.Name.ToString(), *SpawnTag.ToString());
					}
				}
			}
		}
		
		bInitialDeployConfigCached = true;
	}
	NEON_UE_LOG(this, LogNeonAIData, Log, TEXT(" initial deploy config loaded: %s"), *GetNameSafe(InitialDeployConfig));
}

void UNeonAIManager::InitializeBehaviorDescriptionMap()
{
	const UNeonAIBehaviorSettings* BehaviorSettings = UNeonAIBehaviorSettings::Get();
	if (IsValid(BehaviorSettings))
	{
		for (const auto& [Tag, BehaviorDescription] : BehaviorSettings->BehaviorStateInformationMap)
		{
			BehaviorDescriptionMap.Add(BehaviorDescription, Tag);
		}
	}
}

#pragma endregion

#pragma region AI Character Manage

bool UNeonAIManager::RegisterToAIManager(ANeonAICharacter* AICharacter)
{
	if (!IsValid(AICharacter))
	{
		return false;
	}
	
	const bool bAuthority = AICharacter->HasAuthority();
	if (bAuthority && AIHandleMap.Contains(TObjectKey<ANeonAICharacter>(AICharacter)))
	{
		NEON_UE_LOG(this, LogNeonAIData, Warning, TEXT("AICharacter %s is already registered to AIManager"), *GetNameSafe(AICharacter));
		return false;
	}
	FNeonAIHandle Handle = FNeonAIHandle::InvalidHandle;
	if (bAuthority)
	{
		Handle = AssignHandle(AICharacter);
		if (!Handle.IsValid())
		{
			NEON_UE_LOG(this, LogNeonAIData, Error, TEXT("AICharacter %s failed to allocate AIHandle"), *GetNameSafe(AICharacter));
			return false;
		}
	}
	else
	{
		RefreshHandleMappingFromCharacter(AICharacter);
		Handle = AICharacter->GetAIHandle();
	}
	NEON_UE_LOG(this, LogNeonAIData, Log, TEXT(" %s registered to AIManager AIHandle: %s"), *GetNameSafe(AICharacter), *Handle.ToString());
	
	if (OnCharacterRegisterToManager.IsBound())
	{
		OnCharacterRegisterToManager.Broadcast(AICharacter);
	}
	AICharacter->OnCharacterDeath.AddUniqueDynamic(this, &UNeonAIManager::OnCharacterDead);

	const int32 AICharacterEnabledStatus = AICharacter->GetEnabledStatus();
	bool bAICharacterDisabled = AICharacterEnabledStatus == 0;

	if (CachedAICharacterEnabledStatusMap.Contains(AICharacter))
	{
		NEON_UE_LOG(this, LogNeonAIData, Error, TEXT("AICharacter %s is already in CachedAICharacterEnabledStatusMap"), *GetNameSafe(AICharacter));
	}
	CachedAICharacterEnabledStatusMap.Add(AICharacter, AICharacterEnabledStatus);
	
	if (UWorld* CurrentWorld = GetWorld())
	{
		if (ALyraGameState* LyraGameState = Cast<ALyraGameState>(CurrentWorld->GetGameState()))
		{
			LyraGameState->AddMonsterAliveCount(1);
			if (bAICharacterDisabled)
			{
				LyraGameState->AddMonsterInactiveCount(1);
			}
		}
	}
	AICharacter->GetMutableEnabledStatusChangedDelegate().AddUObject(this, &UNeonAIManager::OnCharacterEnabledStatusChanged);

	return true;
}

bool UNeonAIManager::UnregisterFromAIManager(ANeonAICharacter* AICharacter)
{
	UWorld* CurrentWorld = GetWorld();
	if (!CurrentWorld)
	{
		return false;
	}

	if (!IsValid(AICharacter))
	{
		return false;
	}

	const bool bAuthority = AICharacter->HasAuthority();
	if (bAuthority && !AIHandleMap.Contains(TObjectKey<ANeonAICharacter>(AICharacter)))
	{
		NEON_UE_LOG(this, LogNeonAIData, Warning, TEXT("AICharacter %s is not registered to AIManager"), *GetNameSafe(AICharacter));
		return false;
	}
	
	NEON_UE_LOG(this, LogNeonAIData, Log, TEXT(" %s unregistered from AIManager AIHandle: %s"), *GetNameSafe(AICharacter), *AICharacter->GetAIHandle().ToString());
	ReleaseHandle(AICharacter);
	if (OnCharacterUnregisterFromManager.IsBound())
	{
		OnCharacterUnregisterFromManager.Broadcast(AICharacter);
	}
	
	AICharacter->OnCharacterDeath.RemoveDynamic(this, &UNeonAIManager::OnCharacterDead);
	AICharacter->GetMutableEnabledStatusChangedDelegate().RemoveAll(this);

	bool bAICharacterDisabled = false;
	if (CachedAICharacterEnabledStatusMap.Contains(AICharacter))
	{
		bAICharacterDisabled = CachedAICharacterEnabledStatusMap[AICharacter] == 0;
		CachedAICharacterEnabledStatusMap.Remove(AICharacter);
	}

	if (ALyraGameState* LyraGameState = Cast<ALyraGameState>(CurrentWorld->GetGameState()))
	{
		LyraGameState->AddMonsterAliveCount(-1);
		if (!AICharacter->IsAlive())
		{
			LyraGameState->AddMonsterDeadBodyCount(-1);
		}

		// 非激活角色解注册时
		if (bAICharacterDisabled)
		{
			LyraGameState->AddMonsterInactiveCount(-1);
		}
	}
	return true;
}

int32 UNeonAIManager::GetRegisteredAICharacterCount() const
{
	return AIHandleMap.Num();
}

void UNeonAIManager::OnCharacterBuffStatusChange(ANeonCharacterBase* BuffReceiver, FBuffStatusNotify Notify)
{
	ANeonAICharacter* AICharacter = Cast<ANeonAICharacter>(BuffReceiver);
	if (!IsValid(AICharacter))
	{
		return;
	}
	
	FString BuffTypeString = StaticEnum<ENeonBuffType>()->GetNameStringByIndex(static_cast<int32>(Notify.BuffType));
	NEON_UE_LOG(this, LogNeonAIData, Log, TEXT("OnCharacterBuffStatusChange: %s, %s, %d"), *GetNameSafe(BuffReceiver), *BuffTypeString, Notify.bIsAdded);

	ENeonAIAbnormalState AbnormalState = ConvertBuffTypeToAbnormalState(Notify.BuffType);
	if (AbnormalState == ENeonAIAbnormalState::None)
	{
		return;
	}
	if (UNeonAIStateManageComponent* StateManageComponent = AICharacter->GetAIStateManageComponent())
	{
		if (Notify.bIsAdded)
		{
			StateManageComponent->AddAbnormalState(AbnormalState);
		}
		else
		{
			StateManageComponent->RemoveAbnormalState(AbnormalState);
		}
	}
}

void UNeonAIManager::OnCharacterDead(ACharacter* Character)
{
	if (IsValid(Character))
	{
		NEON_UE_LOG(this, LogNeonAIData, Log, TEXT(" %s dead"), *GetNameSafe(Character));

		if (ANeonAICharacter* AICharacter = Cast<ANeonAICharacter>(Character))
		{
			if (CharacterDeadDelegate.IsBound())
			{
				CharacterDeadDelegate.Broadcast(AICharacter, AICharacter->GetAITag(), AICharacter->GetTypeID());
			}
			if (UWorld* CurrentWorld = GetWorld())
			{
				if (ALyraGameState* LyraGameState = Cast<ALyraGameState>(CurrentWorld->GetGameState()))
				{
					LyraGameState->AddMonsterDeadBodyCount(1);
				}
			}
		}
	}
}

void UNeonAIManager::OnCharacterEnabledStatusChanged(ANeonAICharacter* AICharacter, int32 OldStatus, int32 NewStatus)
{
	if (NewStatus < 0 || OldStatus == NewStatus)
	{
		return;
	}
	
	if (!IsValid(AICharacter))
	{
		return;
	}
	
	UWorld* CurrentWorld = GetWorld();
	if (!CurrentWorld)
	{
		return;
	}
	
	ALyraGameState* LyraGameState = Cast<ALyraGameState>(CurrentWorld->GetGameState());
	if (!LyraGameState)
	{
		return;
	}

	if (!CachedAICharacterEnabledStatusMap.Contains(AICharacter))
	{
		return;
	}

	bool bEnabled = NewStatus != 0;
	bool bOldEnabled = CachedAICharacterEnabledStatusMap[AICharacter] != 0;
	if (bOldEnabled != bEnabled)
	{
		LyraGameState->AddMonsterInactiveCount(!bEnabled ? 1 : -1);
	}
	
	CachedAICharacterEnabledStatusMap[AICharacter] = NewStatus;
}

ENeonAIAbnormalState UNeonAIManager::ConvertBuffTypeToAbnormalState(ENeonBuffType BuffType)
{
	const UNeonAIBehaviorSettings* BehaviorSettings = UNeonAIBehaviorSettings::Get();
		if (IsValid(BehaviorSettings) && BehaviorSettings->BuffTypeToAbnormalStateMap.Contains(BuffType))
	{
		return BehaviorSettings->BuffTypeToAbnormalStateMap[BuffType];
	}
	return ENeonAIAbnormalState::None;
}

#pragma endregion

#pragma region Hatred

bool UNeonAIManager::IsActorPassHatredTargetFilter(const FNeonAIHatredTargetCandidateInfo& CandidateInfo) const
{
	if (CVarForceBlockAllHatredTargetSelected.GetValueOnGameThread() > 0)
	{
		return false;
	}
	
	if (HasHatredTargetFilters())
	{
		for (const auto& Filter : GlobalHatredTargetFilters)
		{
			if (!IsValid(Filter))
			{
				continue;
			}
			if (!Filter->IsActorPassFilter(CandidateInfo))
			{
				return false;
			}
		}
	}
	return true;
}

void UNeonAIManager::AddHatredTargetFilter(UNeonAIHatredTargetFilterBase* Filter)
{
	if (IsValid(Filter))
	{
		GlobalHatredTargetFilters.Add(Filter);
	}
}

void UNeonAIManager::RefreshHandleMappingFromCharacter(ANeonAICharacter* AICharacter)
{
	if (!IsValid(AICharacter) || AICharacter->HasAuthority())
	{
		return;
	}

	const TObjectKey<ANeonAICharacter> CharacterKey(AICharacter);
	const FNeonAIHandle NewHandle = AICharacter->GetAIHandle();
	if (!NewHandle.IsValid())
	{
		FNeonAIHandle OldHandle;
		if (AIHandleMap.RemoveAndCopyValue(CharacterKey, OldHandle))
		{
			AIHandleToCharacterMap.Remove(OldHandle);
			RemoveHandleGridEntry(OldHandle);
		}
		return;
	}

	if (FNeonAIHandle* ExistingHandle = AIHandleMap.Find(CharacterKey))
	{
		if (*ExistingHandle != NewHandle)
		{
			AIHandleToCharacterMap.Remove(*ExistingHandle);
			RemoveHandleGridEntry(*ExistingHandle);
			*ExistingHandle = NewHandle;
		}
	}
	else
	{
		AIHandleMap.Add(CharacterKey, NewHandle);
	}

	AIHandleToCharacterMap.Add(NewHandle, AICharacter);
}

#pragma region AI Handle Assign

FNeonAIHandle UNeonAIManager::AssignHandle(ANeonAICharacter* AICharacter)
{
	if (!IsValid(AICharacter) || !AICharacter->HasAuthority())
	{
		return FNeonAIHandle::InvalidHandle;
	}

	const TObjectKey<ANeonAICharacter> CharacterKey(AICharacter);
	if (AIHandleMap.Contains(CharacterKey))
	{
		return AIHandleMap[CharacterKey];
	}

	FNeonAIHandle NewHandle = AIHandleManager.GetNextHandle();
	if (AIHandleToCharacterMap.Contains(NewHandle))
	{
		NEON_UE_LOG(this, LogNeonAIData, Error, TEXT("AssignHandle failed, handle already in use %s"), *NewHandle.ToString());
		return FNeonAIHandle();
	}

	AIHandleMap.Add(CharacterKey, NewHandle);
	AIHandleToCharacterMap.Add(NewHandle, AICharacter);
	AICharacter->SetAIHandle(NewHandle);
	return NewHandle;
}

void UNeonAIManager::ReleaseHandle(ANeonAICharacter* AICharacter)
{
	if (!IsValid(AICharacter))
	{
		return;
	}

	const bool bAuthority = AICharacter->HasAuthority();
	const TObjectKey<ANeonAICharacter> CharacterKey(AICharacter);
	FNeonAIHandle Handle;
	if (!AIHandleMap.RemoveAndCopyValue(CharacterKey, Handle))
	{
		if (bAuthority)
		{
			AICharacter->SetAIHandle(FNeonAIHandle());
		}
		return;
	}

	AIHandleToCharacterMap.Remove(Handle);
	RemoveHandleGridEntry(Handle);
	if (bAuthority)
	{
		AIHandleManager.RemoveHandle(Handle);
		AICharacter->SetAIHandle(FNeonAIHandle());
	}
}

TWeakObjectPtr<ANeonAICharacter> UNeonAIManager::FindCharacterByHandle(const FNeonAIHandle& Handle) const
{
	if (const TWeakObjectPtr<ANeonAICharacter>* Found = AIHandleToCharacterMap.Find(Handle))
	{
		return *Found;
	}
	return nullptr;
}

ANeonAICharacter* UNeonAIManager::FindCharacterByHandle_AS(const FNeonAIHandle& Handle) const
{
	return FindCharacterByHandle(Handle).Get();
}

#pragma endregion

#pragma region AI Handle Grid

void UNeonAIManager::UpsertHandleGridEntry(const FNeonAIHandle& Handle, ENeonAISpawnType SpawnType, const FVector& Location, float Radius)
{
	if (!Handle.IsValid())
	{
		return;
	}

	const FBox NewBounds(Location - FVector(Radius, Radius, 0.f), Location + FVector(Radius, Radius, 0.f));
	if (FNeonAIHandleGridEntry* Entry = AIHandleGridEntries.Find(Handle))
	{
		Entry->SpawnType = SpawnType;
		Entry->Location = Location;
		Entry->Radius = Radius;
		Entry->CellLocation = AIHandleGrid.Move(Handle, Entry->CellLocation, NewBounds);
		return;
	}

	FNeonAIHandleGridEntry NewEntry;
	NewEntry.Handle = Handle;
	NewEntry.SpawnType = SpawnType;
	NewEntry.Location = Location;
	NewEntry.Radius = Radius;
	NewEntry.CellLocation = AIHandleGrid.Add(Handle, NewBounds);
	AIHandleGridEntries.Add(Handle, NewEntry);
}

void UNeonAIManager::RemoveHandleGridEntry(const FNeonAIHandle& Handle)
{
	FNeonAIHandleGridEntry Entry;
	if (AIHandleGridEntries.RemoveAndCopyValue(Handle, Entry))
	{
		AIHandleGrid.Remove(Handle, Entry.CellLocation);
	}
}

void UNeonAIManager::QueryHandlesInBounds(const FBox& Bounds, TArray<FNeonAIHandle>& OutHandles) const
{
	AIHandleGrid.Query(Bounds, OutHandles);
}

#pragma endregion

void UNeonAIManager::BlockAllHatredTargetSelection(float BlockTime)
{
	UNeonAIHatredTargetFilterBase* BlockAllFilter = NewObject<UNeonAIHatredTargetFilter_BlockAll>(GetTransientPackage(), UNeonAIHatredTargetFilter_BlockAll::StaticClass());
	BlockAllFilter->SetValidTime(BlockTime);
	AddHatredTargetFilter(BlockAllFilter);
}

void UNeonAIManager::UnblockAllHatredTargetSelection()
{
	for (auto It = GlobalHatredTargetFilters.CreateIterator(); It; ++It)
	{
		if (IsValid(It->Get()))
		{
			if (It->Get()->IsA(UNeonAIHatredTargetFilter_BlockAll::StaticClass()))
			{
				It.RemoveCurrentSwap();
			}
		}
	}
}

void UNeonAIManager::DrawImGui() const
{
	ImGui::Text("Entity Count: %d", GetRegisteredAICharacterCount());
}

void UNeonAIManager::TickHatredTargetFilters_Implementation(const float DeltaTime)
{
	TArray<int> InvalidFilterIndexes;
	for (int32 Index = 0; Index < GlobalHatredTargetFilters.Num(); Index++)
	{
		if (IsValid(GlobalHatredTargetFilters[Index]))
		{
			GlobalHatredTargetFilters[Index]->Tick(DeltaTime);
			if (!GlobalHatredTargetFilters[Index]->IsValidFilter())
			{
				InvalidFilterIndexes.Add(Index);
			}
		}
	}
	for (const auto& Filter : InvalidFilterIndexes)
	{
		GlobalHatredTargetFilters.RemoveAtSwap(Filter);
	}
}

#pragma endregion
