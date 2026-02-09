// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonAISpawnSubsystem.h"

#include "AbilitySystemComponent.h"
#include "GameFramework/Pawn.h"
#include "BehaviorTree/BehaviorTree.h"
#include "AIController.h"
#include "Components/CapsuleComponent.h"
#include "Engine/AssetManager.h"
#include "Engine/StreamableManager.h"
#include "AI/Data/NeonAICharacterConfigDataTable.h"
#include "AI/NeonAILog.h"
#include "DataRegistrySubsystem.h"
#include "AI/NeonAICommon.h"
#include "NavigationSystem.h"
#include "Partol/PatrolParty/NeonAISpawnPatrolPartyActor.h"
#include "NeonAISpawnSettings.h"
#include "ActorPooling/NeonActorPoolSubsystem.h"
#include "AI/NeonAISettings.h"
#include "AI/Behavior/NeonAIBehaviorSettings.h"
#include "GameModes/LyraWorldSettings.h"
#include "AI/Character/NeonAIController.h"
#include "AI/Character/NeonAICharacter.h"
#include "AI/Data/DataAsset/NeonAIPerceptionConfigDataAsset.h"
#include "AI/StateManage/NeonAIStateManageComponent.h"
#include "Performance/Significance/NeonAISignificanceComponent.h"
#include "Teams/LyraTeamSubsystem.h"
#include "Player/LyraCheatManager.h"
#include "VisualLogger/VisualLogger.h"
#include "AI/Data/DataTable/NeonAILevelModifierDataTable.h"
#include "AI/Subsystem/NeonAIManager.h"
#include "GameModes/LyraGameState.h"
#include "Tools/NeonLogSetting.h"
 
static int32 GNeonEnableSpawnAI = 1;
static FAutoConsoleVariableRef CVarNeonEnableSpawnAI(
	TEXT("Neon.AI.Spawn.EnableSpawnAI"),
	GNeonEnableSpawnAI,
	TEXT("if 0, will not generate ai character."),
	ECVF_Scalability);

static int32 GNeonAIPerformanceModifyType = 1;
static FAutoConsoleVariableRef CVarNeonAIPerformanceModifyType(
	TEXT("Neon.AI.Spawn.PerformanceModifyType"),
	GNeonAIPerformanceModifyType,
	TEXT("if >= 0, will modify new spawn ai performance."),
	ECVF_Scalability);

static int32 GNeonAISpawnMaxNum = 500;
static FAutoConsoleVariableRef CVarNeonAISpawnMaxNum(
	TEXT("Neon.AI.Spawn.MaxSpawnNum"),
	GNeonAISpawnMaxNum,
	TEXT("if >= 0, will limit ai spawn num."),
	ECVF_Scalability);


static TAutoConsoleVariable<bool> CVarNeonAISpawnUseActorPooling(TEXT("Neon.AI.Spawn.UseActorPooling"), true, TEXT("if true, will try use actor pooling to spawn ai character."));
static TAutoConsoleVariable<bool> CVarNeonAISpawnBlockInvalidMassEntityHandle(TEXT("Neon.AI.Spawn.BlockInvalidMassEntityHandle"), true, TEXT("if true, will block spawn with invalid MassEntityHandle."));


static void BreakAllMonster(UWorld* World)
{
	NEON_UE_LOG(nullptr, LogNeonAISpawn, Warning, TEXT("BreakAllMonster World: %d!"), World);
	APlayerController* PC = UGameplayStatics::GetPlayerController(World, 0);
	if (PC)
	{
		GNeonEnableSpawnAI = 0;
		PC->ConsoleCommand(TEXT("ClearAllMonster"));
	}
}

static FAutoConsoleCommandWithWorld CFuncNeonBreakAllMonster(
	TEXT("neon.BreakAllMonster"),
	TEXT("Clear and Close All monster poi"),
	FConsoleCommandWithWorldDelegate::CreateStatic(&BreakAllMonster)
);


UNeonAISpawnSubsystem::UNeonAISpawnSubsystem()
{
}

void UNeonAISpawnSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	Collection.InitializeDependency(UNeonAIManager::StaticClass());
}

void UNeonAISpawnSubsystem::Deinitialize()
{
	Super::Deinitialize();
}

void UNeonAISpawnSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);

	RefreshSpawnDifficultyConfig();
	if (ALyraGameState* LyraGameState = Cast<ALyraGameState>(InWorld.GetGameState()))
	{
		LyraGameState->GetGameplayDifficultyChangeDelegate().AddUniqueDynamic(this, &UNeonAISpawnSubsystem::OnGameplayDifficultyChanged);
	}
}

bool UNeonAISpawnSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	if (!Super::ShouldCreateSubsystem(Outer))
	{
		return false;
	}
	if (UWorld* World = Cast<UWorld>(Outer))
	{
		return World->GetNetMode() != NM_Client;
	}
	return false;
}

TStatId UNeonAISpawnSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UNeonAISpawnSubsystem, STATGROUP_Tickables);
}

void UNeonAISpawnSubsystem::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	// 更新AI生成请求
	TickAISpawnRequests(DeltaTime);
}

bool UNeonAISpawnSubsystem::ShouldSpawnAI(const FNeonAISpawnParameters& NeonAISpawnParams) const
{
	if (!GNeonEnableSpawnAI)
	{
		return false;
	}

	if (GNeonAISpawnMaxNum >= 0 && (int32)TotalValidAINum >= GNeonAISpawnMaxNum)
	{
		NEON_UE_LOG(this, LogNeonAISpawn, Log, TEXT("UNeonAISpawnSubsystem::ShouldSpawnAI, max num reached, total num: %d, max num: %d"), TotalValidAINum, GNeonAISpawnMaxNum);
		return false;
	}

	// TODO:添加类型检测

	// TODO:添加数量限制

	// 检查MassEntityHandle是否有效
	if (!NeonAISpawnParams.RuntimeParameters.MassEntityHandle.IsValid() &&
		 CVarNeonAISpawnBlockInvalidMassEntityHandle.GetValueOnGameThread())
	{
		if (const UNeonAISpawnSettings* SpawnSettings = UNeonAISpawnSettings::Get())
		{
			if (SpawnSettings->MassBlockSpawnTypes.Contains(NeonAISpawnParams.RuntimeParameters.SpawnType))
			{
				NEON_UE_LOG(this, LogNeonAISpawn, Error, TEXT("spawn blocked, MassEntityHandle is invalid for %s in %s with %s\n Please use new spawn API: SpawnEntity"),
					*NeonAISpawnParams.AIType.ToString(), *NeonAISpawnParams.RuntimeParameters.SpawnTransform.GetLocation().ToString(), *UEnum::GetValueAsString(NeonAISpawnParams.RuntimeParameters.SpawnType));
				return false;
			}
		}
	}
	return true;
}

bool UNeonAISpawnSubsystem::ShouldSpawnActorByPooling() const
{
	return CVarNeonAISpawnUseActorPooling.GetValueOnGameThread();
}

FNeonAISpawnResult UNeonAISpawnSubsystem::SpawnAI(const FGameplayTag& AssetTag, const FTransform& Transform, ENeonAISpawnType AISpawnType, FGameplayTag OverrideBehavior, ENeonAISpawnPerformanceModifyFlag
                                                  PerformanceModifyFlag)
{
	FNeonAISpawnResult Result;

	FNeonAISpawnRuntimeParameters RuntimeParameters;
	RuntimeParameters.SpawnType = AISpawnType;
	RuntimeParameters.OverrideBehavior = OverrideBehavior;
	RuntimeParameters.PerformanceModifyFlag = PerformanceModifyFlag;
	RuntimeParameters.SpawnTransform = Transform;

	FNeonAISpawnParameters NeonAISpawnParams = MakeSpawnParametersSync(AssetTag, RuntimeParameters);
	if (NeonAISpawnParams.PawnClass.Get())
	{
		Result = SpawnAI(NeonAISpawnParams);
	}
	return Result;
}

FNeonAISpawnResult UNeonAISpawnSubsystem::SpawnAI(const FGameplayTag& AssetTag, const FTransform& Transform, FGameplayTag OverrideBehavior, ENeonAISpawnPerformanceModifyFlag
                                                  PerformanceEnableFlag)
{
	return SpawnAI(AssetTag, Transform, ENeonAISpawnType::POI, OverrideBehavior, PerformanceEnableFlag);
}

FNeonAISpawnResult UNeonAISpawnSubsystem::K2_SpawnAI(const FGameplayTag& AssetTag, const FTransform& Transform, FGameplayTag OverrideBehavior, ENeonAISpawnPerformanceModifyFlag PerformanceEnableFlag)
{
	return SpawnAI(AssetTag, Transform, OverrideBehavior, PerformanceEnableFlag);
}

FNeonAISpawnResult UNeonAISpawnSubsystem::K2_SpawnAISimple(const FGameplayTag& AssetTag, const FTransform& Transform)
{
	return K2_SpawnAI(AssetTag, Transform, FGameplayTag::EmptyTag, ENeonAISpawnPerformanceModifyFlag::Enable);
}

bool UNeonAISpawnSubsystem::SpawnAI_GM(const FGameplayTag& AssetTag, int32 Count, float RandomDistance, ENeonAISpawnPerformanceModifyFlag
                                    PerformanceModifyFlag)
{
	if (!AssetTag.IsValid())
	{
		return false;
	}

	if (Count < 1)
	{
		Count = 1;
		NEON_UE_LOG(this, LogNeonAISpawn, Warning, TEXT("UNeonAISpawnSubsystem::SpawnAI, count is less than 1, count: %d"), Count);
	}

	UWorld* World = GetWorld();
	if (World)
	{
		//UNavigationSystemV1* NavSystem = UNavigationSystemV1::GetCurrent(World);;
		APlayerController* PlayerController = World->GetFirstPlayerController();
		if (PlayerController)
		{
			APawn* Pawn = PlayerController->GetPawn();
			if (Pawn)
			{
				float CountRadius = FMath::Abs(RandomDistance);
				if (CountRadius < 50)
				{
					CountRadius = 50;
					CountRadius = Count * CountRadius;
				}
				FVector Origin, BoxExtent;
				int32 SpawnSuccessCount = 0;
				int32 CountNow = FMath::Max(0, Count);
				do
				{
					FVector LocalRandomLocation;
					if (UNavigationSystemV1::K2_GetRandomLocationInNavigableRadius(World, Pawn->GetActorLocation(), LocalRandomLocation, CountRadius))
					{
					}

					FTransform Transform = FTransform(FRotator(0.0f, FMath::FRandRange(0.0f, 360.0f), 0.0f), LocalRandomLocation);

					FNeonAISpawnRuntimeParameters RuntimeParameters;
					RuntimeParameters.SpawnTransform = Transform;
					RuntimeParameters.PerformanceModifyFlag = PerformanceModifyFlag;
					RuntimeParameters.SpawnType = ENeonAISpawnType::Dev;
					FNeonAISpawnParameters AISpawnParams = MakeSpawnParametersSync(AssetTag, RuntimeParameters);
					FNeonAISpawnResult Result = SpawnAI(AISpawnParams);
					if (Result.SpawnSuccess && Result.Pawn)
					{
						Result.Pawn->GetActorBounds(true, Origin, BoxExtent);
						SpawnSuccessCount++;
					}
				} while (--CountNow > 0);
				return SpawnSuccessCount > 0;
			}
		}
	}
	return false;
}

FNeonAISpawnParameters UNeonAISpawnSubsystem::MakeSpawnParametersSync(const FGameplayTag& AssetTag,
																	  const FNeonAISpawnRuntimeParameters& SpawnRuntimeParams)
{
	FNeonAISpawnParameters SpawnParameters;
	if (const UNeonAIManager* AIManager = UNeonAIManager::Get(GetWorld()))
	{
		if (const FNeonAICharacterConfigTableRow* CharacterConfigRow = AIManager->TryGetCharacterConfigTableRow(AssetTag))
		{
			ensure(AssetTag == FGameplayTag::RequestGameplayTag(CharacterConfigRow->Tag));
			if (!CharacterConfigRow->AIConfigAsset.IsNull())
			{
				if (const UNeonAIConfigAsset* AIConfigAsset = CharacterConfigRow->AIConfigAsset.LoadSynchronous())
				{
					SpawnParameters.AIType = AssetTag;
					SpawnParameters.PawnClass = AIConfigAsset->CharacterClass;
					SpawnParameters.ConfigAsset = AIConfigAsset;
					SpawnParameters.RuntimeParameters = SpawnRuntimeParams;
					SpawnParameters.TableConfigAssets = GetSpawnConfigAssetsOfTable(*AIConfigAsset, *CharacterConfigRow, SpawnRuntimeParams);
				}
				else
				{
					NEON_UE_LOG(this, LogNeonAISpawn, Error, TEXT("MakeSpawnParametersSync failed, AIConfigAsset load failed, AssetTag: %s"), *AssetTag.GetTagName().ToString());
				}
			}
			else
			{
				NEON_UE_LOG(this, LogNeonAISpawn, Error, TEXT("MakeSpawnParametersSync failed, AIConfigAsset is null, AssetTag: %s"), *AssetTag.GetTagName().ToString());
			}
			SpawnParameters.TypeID = CharacterConfigRow->ID;
			return SpawnParameters;
		}
	}
	return SpawnParameters;
}

TArray<UNeonAIPrimaryDataAsset*> UNeonAISpawnSubsystem::GetSpawnConfigAssetsOfTable(
	const UNeonAIConfigAsset& AIConfigAsset,
	const FNeonAICharacterConfigTableRow& CharacterConfigRow,
	const FNeonAISpawnRuntimeParameters& SpawnRuntimeParams) const
{
	UDataRegistrySubsystem* DRSubsystem = UDataRegistrySubsystem::Get();

	if (DRSubsystem == nullptr)
	{
		return TArray<UNeonAIPrimaryDataAsset*>();
	}
	
	// 验证是否存在重载DA，如果没有存在则使用表格配置DA
	auto NeedAddFunction = [this](const UNeonAIPrimaryDataAsset* ConfigDataAsset, const FNeonAISpawnRuntimeParameters& SpawnRuntimeParams)->bool
	{
		if (!IsValid(ConfigDataAsset))
		{
			return false;
		}
		
		bool bNeedAdd = true;
		for (const UNeonAIPrimaryDataAsset* DataAsset : SpawnRuntimeParams.OverrideConfigAssets)
		{
			if (!IsValid(DataAsset))
			{
				NEON_UE_LOG(this, LogNeonAISpawn, Warning, TEXT("NeedAddFunction SpawnRuntimeParams.OverrideConfigAssets DataAsset is invalid; this should not occur."));
				return false;
			}
						
			if (DataAsset->GetClass() == ConfigDataAsset->GetClass())
			{
				bNeedAdd = false;
				break;
			}
		}
		
		// if (bNeedAdd)
		// {
		// 	TArray<UNeonAIPrimaryDataAsset*> OutCombinedConfigs;
		// 	AIConfigAsset.ControllerConfig.GetCombinedConfigs(OutCombinedConfigs);
		// 	
		// 	for (const UNeonAIPrimaryDataAsset* DataAsset : OutCombinedConfigs)
		// 	{
		// 		if (!IsValid(DataAsset))
		// 		{
		// 			NEON_UE_LOG(this, LogNeonAISpawn, Warning, TEXT("NeedAddFunction ControllerConfig.GetCombinedConfigs DataAsset is invalid; this should not occur."));
		// 			return false;
		// 		}
		//
		// 		if (DataAsset->GetClass() == ConfigDataAsset->GetClass())
		// 		{
		// 			bNeedAdd = false;
		// 			break;
		// 		}
		// 	}
		// }
					
		return bNeedAdd;
	};

	TArray<UNeonAIPrimaryDataAsset*> OutArray;
	
	do
	{
		if (!CharacterConfigRow.HatredConfigID.IsValid())
		{
			break;
		}
		
		const FNeonAIHatredTableConfig* HatredTableConfig = DRSubsystem->GetCachedItem<FNeonAIHatredTableConfig>(CharacterConfigRow.HatredConfigID);

		if (HatredTableConfig == nullptr)
		{
			break;
		}

		if (HatredTableConfig->HatredConfig.IsNull())
		{
			break;
		}

		// 添加默认配置的仇恨DA配置
		if (UNeonAIHatredConfig* AIHatredConfig = HatredTableConfig->HatredConfig.LoadSynchronous())
		{
			if (NeedAddFunction(AIHatredConfig, SpawnRuntimeParams))
			{
				OutArray.Add(AIHatredConfig);
			}
		}
	}
	while (false);

	do
	{
		const FNeonAIPerceptionTableConfig* PerceptionTableConfig = DRSubsystem->GetCachedItem<FNeonAIPerceptionTableConfig>(CharacterConfigRow.PerceptionConfigID);

		if (PerceptionTableConfig == nullptr)
		{
			break;
		}

		if (PerceptionTableConfig->PerceptionConfig.IsNull())
		{
			break;
		}

		// 添加默认配置的感知DA配置
		if (UNeonAIPerceptionConfigDataAsset* AIPerceptionConfig = PerceptionTableConfig->PerceptionConfig.LoadSynchronous())
		{
			if (NeedAddFunction(AIPerceptionConfig, SpawnRuntimeParams))
			{
				OutArray.Add(AIPerceptionConfig);
			}
		}
	}
	while (false);
	
	return OutArray;
}

FNeonAISpawnResult UNeonAISpawnSubsystem::SpawnAIByTag(const FGameplayTag& AssetTag,
                                                       const FNeonAISpawnRuntimeParameters RuntimeParameters)
{
	FNeonAISpawnParameters SpawnParameters = MakeSpawnParametersSync(AssetTag, RuntimeParameters);
	return SpawnAI(SpawnParameters);
}

FNeonAISpawnResult UNeonAISpawnSubsystem::SpawnAI(const FNeonAISpawnParameters& NeonAISpawnParams)
{
	return SpawnAIInternal(NeonAISpawnParams);
}

float UNeonAISpawnSubsystem::GetLevelModifierHealthMultiplier(int32 Level)
{
	const FName RowName = FName(*FString::FromInt(Level));
	if (const UNeonAISettings* AISettings = UNeonAISettings::GetPtr())
	{
		const FDataRegistryId RegistryId(AISettings->RegistryType_LevelModifier, RowName);
		const FNeonAILevelModifierDataTable* RowData = UDataRegistrySubsystem::Get()->GetCachedItem<FNeonAILevelModifierDataTable>(RegistryId);
		if (RowData)
		{
			return RowData->HealthMultiplier;
		}
	}
	return 1.f;
}

FNeonAISpawnResult UNeonAISpawnSubsystem::SpawnAIInternal(const FNeonAISpawnParameters& SpawnParams)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		NEON_UE_LOG(this, LogNeonAISpawn, Error, TEXT("SpawnAIInternal: GetWorld() failed"));
		return FNeonAISpawnResult();
	}

	FNeonAISpawnResult Result;
	if (!ShouldSpawnAI(SpawnParams))
	{
		Result.SpawnSuccess = false;
		NEON_UE_LOG(this, LogNeonAISpawn, Log, TEXT("SpawnAIInternal failed, AssetTag: %s, TypeID: %d, PawnClass: %s"), *SpawnParams.AIType.GetTagName().ToString(), SpawnParams.TypeID, *GetNameSafe(SpawnParams.PawnClass));
		return Result;
	}
	NEON_UE_LOG(this, LogNeonAISpawn, Display, TEXT("SpawnAIInternal, %s"), *SpawnParams.ToString());
	
	if (World && SpawnParams.PawnClass.Get())
	{
		FActorSpawnParameters ActorSpawnParams;
		ActorSpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

		FTransform SpawnTransform = SpawnParams.RuntimeParameters.SpawnTransform;
		if (SpawnParams.RuntimeParameters.bAdjustSpawnLocationZOffset)
		{
			// 调整Z轴高度
			if (auto* CharacterCDO = Cast<ACharacter>(SpawnParams.PawnClass.GetDefaultObject()))
			{
				if (auto* CDOCapsule = CharacterCDO->GetCapsuleComponent())
				{
					FVector ModifiedLocation = SpawnParams.RuntimeParameters.SpawnTransform.GetLocation();
					ModifiedLocation.Z += CDOCapsule->GetScaledCapsuleHalfHeight();
					SpawnTransform.SetLocation(ModifiedLocation);
				}
			}
		}
		
		APawn* NewAI = nullptr;
		if (ShouldSpawnActorByPooling())
		{
			NewAI = Cast<APawn>(UNeonActorPoolSubsystem::Get(GetWorld())->PickActorFromPool(SpawnParams.PawnClass, SpawnTransform, &ActorSpawnParams));
		}
		
		if (!NewAI)
		{
			ActorSpawnParams.bDeferConstruction = true;
			NewAI = Cast<APawn>(World->SpawnActor(SpawnParams.PawnClass, &SpawnTransform, ActorSpawnParams));
		}
		
		if (NewAI)
		{
			NewAI->OnDestroyed.AddUniqueDynamic(this, &UNeonAISpawnSubsystem::OnSpawnedActorDestroyed);
			if (ANeonAICharacter* AICharacter = Cast<ANeonAICharacter>(NewAI))
			{
				AICharacter->SetAITag(SpawnParams.AIType);
				AICharacter->SetTypeID(SpawnParams.TypeID);
				AICharacter->SetAILevel(SpawnParams.RuntimeParameters.Level);
				AICharacter->SetSpawnType(SpawnParams.RuntimeParameters.SpawnType);
				AICharacter->SetSpawnedFromMass(SpawnParams.RuntimeParameters.MassEntityHandle.IsValid());
				AICharacter->OnCharacterDeath.AddUniqueDynamic(this, &UNeonAISpawnSubsystem::OnSpawnedCharacterDead);
			}

			const bool bNewAIHasBegunplay = NewAI->HasActorBegunPlay();

			if (!bNewAIHasBegunplay)
			{
				NewAI->FinishSpawning(SpawnTransform);
			}

			// 修改性能优化策略
			ENeonAISpawnPerformanceModifyFlag PerformanceModifyFlag;
			if (ShouldModifyPerformance(SpawnParams, PerformanceModifyFlag))
			{
				ModifyNeonAISignificanceComponent(NewAI, PerformanceModifyFlag);
			}

			Result.Pawn = NewAI;
			Result.SpawnSuccess = true;
			
			OnPostSpawnAI(SpawnParams, Result);
		}
	}
	return Result;
}

void UNeonAISpawnSubsystem::OnPostSpawnAI(const FNeonAISpawnParameters& SpawnParameters,
	const FNeonAISpawnResult& SpawnResult)
{
	NEON_UE_LOG(this, LogNeonAISpawn, Log, TEXT("SpawnAI Success=%d Pawn=%s Params=%s"), SpawnResult.SpawnSuccess, *GetNameSafe(SpawnResult.Pawn), *SpawnParameters.ToString());
	
	if (ANeonAICharacter* AICharacter = Cast<ANeonAICharacter>(SpawnResult.Pawn))
	{
		if (IsValid(SpawnParameters.ConfigAsset))
		{
			AICharacter->SetAIConfigAsset(SpawnParameters.ConfigAsset);
		}

		TArray<TObjectPtr<UNeonAIPrimaryDataAsset>> OverrideConfigAssets = SpawnParameters.RuntimeParameters.OverrideConfigAssets;
		OverrideConfigAssets.Append(SpawnParameters.TableConfigAssets);
		
		AICharacter->SetTerritoryID(SpawnParameters.RuntimeParameters.TerritoryID);
		AICharacter->SetRuntimeOverrideConfigAssets(OverrideConfigAssets);
		AICharacter->InitOverloadCapability(SpawnParameters.RuntimeParameters.AffiliationTags);
	}

	if (SpawnParameters.RuntimeParameters.OverrideBehavior.IsValid())
	{
		if (const UNeonAIBehaviorSettings* NeonAIBehaviorSettings = UNeonAIBehaviorSettings::Get())
		{
			if (UNeonAIStateManageComponent* StateManageComponent = UE::NeonAI::GetStateManageComponent(SpawnResult.Pawn))
			{
				if (NeonAIBehaviorSettings->BehaviorStateInformationMap.Contains(SpawnParameters.RuntimeParameters.OverrideBehavior))
				{
					// TODO 改为从配置表中获取 
					FNeonAIBehaviorStateRuntimeOverrideInfo OverrideInfo;
					OverrideInfo.BehaviorStateDesc = NeonAIBehaviorSettings->BehaviorStateInformationMap[SpawnParameters.RuntimeParameters.OverrideBehavior];
					OverrideInfo.bOverride = true;
					StateManageComponent->SetOverrideBehaviorStateInfo(OverrideInfo);
				}
				else
				{
					NEON_UE_LOG(this, LogNeonAISpawn, Warning, TEXT("SpawnAI Failed to find BehaviorStateDesc for OverrideBehavior=%s"), *SpawnParameters.RuntimeParameters.OverrideBehavior.ToString());
				}
			}
		}
	}

	// TODO: 迁移到状态树中
	if (ANeonAIController* NeonAICtrl = Cast<ANeonAIController>(SpawnResult.Pawn->GetController()))
	{
		NeonAICtrl->SetAISpawnSubsystem(this);
		NeonAIControllers.Add(NeonAICtrl);

		if (const UNeonAIBehaviorSettings* NeonAIBehaviorSettings = UNeonAIBehaviorSettings::Get())
		{
			if (SpawnParameters.RuntimeParameters.OverrideBehavior.IsValid() && NeonAIBehaviorSettings->ForceCombatBehaviorTags.HasTagExact(SpawnParameters.RuntimeParameters.OverrideBehavior))
			{
				NeonAICtrl->TryAddClosestPlayerCharacterToHatred(NeonAIBehaviorSettings->ForceCombatSearchDistance);
			}
		}
	}

	if (SpawnResult.SpawnSuccess)
	{
		RegisterSpawnedAIActor(SpawnResult.Pawn);
	}
}

const FNavAgentProperties& UNeonAISpawnSubsystem::GetNavAgentPropertiesRefBySpawnTag(const FGameplayTag& AssetTag)
{
	if (CachedNavAgentProperties.Contains(AssetTag))
	{
		return CachedNavAgentProperties[AssetTag];
	}
	
	const UClass* CharacterClass = nullptr;
	
	if (const UNeonAIManager* AIManager = UNeonAIManager::Get(GetWorld()))
	{
		if (const FNeonAICharacterConfigTableRow* CharacterConfigRow = AIManager->TryGetCharacterConfigTableRow(AssetTag))
		{
			// 优化获取配置的逻辑，优先从缓存中获取
			if (UClass* PawnClass = CharacterConfigRow->PawnClass.LoadSynchronous())
			{
				CharacterClass = PawnClass;
			}
			else if (const UNeonAIConfigAsset* AIConfigAsset = CharacterConfigRow->AIConfigAsset.LoadSynchronous())
			{
				CharacterClass = AIConfigAsset->CharacterClass;
			}
		}
	}
	
	if (CharacterClass)
	{
		if (ANeonAICharacter* CharacterCDO = CharacterClass->GetDefaultObject<ANeonAICharacter>())
		{
			FNavAgentProperties NavAgentProperties = CharacterCDO->GetNavAgentPropertiesRef();
			if (!NavAgentProperties.IsValid())
			{
				CharacterCDO->UpdateNavAgent();
				NavAgentProperties = CharacterCDO->GetNavAgentPropertiesRef();
			}
			if (!NavAgentProperties.IsValid())
			{
				NEON_UE_LOG(this, LogNeonAISpawn, Log, TEXT("failed to get NavAgentProperties for AssetTag=%s"), *AssetTag.ToString());
			}
			CachedNavAgentProperties.Add(AssetTag, NavAgentProperties);
			return CachedNavAgentProperties[AssetTag];
		}
	}
	return FNavAgentProperties::DefaultProperties;
}

const FNavAgentProperties& UNeonAISpawnSubsystem::GetNavAgentPropertiesRefByPawnClass(const TSubclassOf<ANeonAICharacter>& PawnClass)
{
	if (const UClass* CharacterClass = PawnClass.Get())
	{
		if (const ANeonAICharacter* CharacterCDO = CharacterClass->GetDefaultObject<ANeonAICharacter>())
		{
			return CharacterCDO->GetNavAgentPropertiesRef();
		}
	}
	return FNavAgentProperties::DefaultProperties;
}

#pragma region [Spawn Difficulty Config]

void UNeonAISpawnSubsystem::RefreshSpawnDifficultyConfig()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		NEON_UE_LOG(this, LogNeonAISpawn, Error, TEXT(" world is null"));
		return;
	}

	const UNeonAIManager* AIManager = UNeonAIManager::Get(World);
	if (!AIManager)
	{
		NEON_UE_LOG(this, LogNeonAISpawn, Error, TEXT("RefreshSpawnDifficultyConfig failed to get AIManager"));
		return;
	}

	FNeonAIDifficultyConfigTableRow DifficultyConfigRow;
	if (!AIManager->GetDifficultyConfigTableRow(DifficultyConfigRow))
	{
		NEON_UE_LOG(this, LogNeonAISpawn, Error, TEXT("RefreshSpawnDifficultyConfig failed to get DifficultyConfigTableRow"));
		return;
	}

	CachedDifficultyConfig.GeneralSpawnConfigs = DifficultyConfigRow.GeneralSpawnConfigs;
	CachedDifficultyConfig.HiveSpawnConfigs = DifficultyConfigRow.HiveConfigs;
	CachedDifficultyConfig.PatrolSpawnConfigs = DifficultyConfigRow.PatrolConfig;
}

void UNeonAISpawnSubsystem::OnGameplayDifficultyChanged(EGameDifficultyLevel OldDifficultyLevel,
	EGameDifficultyLevel NewDifficultyLevel)
{
	NEON_UE_LOG(this, LogNeonAISpawn, Display, TEXT("OnGameplayDifficultyChanged: OldDifficultyLevel: %d, NewDifficultyLevel: %d"), OldDifficultyLevel, NewDifficultyLevel);
	RefreshSpawnDifficultyConfig();
}

const FNeonAIDifficultyConfig_GeneralSpawn& UNeonAISpawnSubsystem::GetGeneralSpawnConfig(
	const ENeonMonsterSizeType& SizeType)
{
	return CachedDifficultyConfig.GeneralSpawnConfigs.FindOrAdd(SizeType);
}

const FNeonAIDifficultyConfig_Hive& UNeonAISpawnSubsystem::GetHiveSpawnConfig(const ENeonAIHiveType& HiveType)
{
	return CachedDifficultyConfig.HiveSpawnConfigs.FindOrAdd(HiveType);
}

const FNeonAIDifficultyConfig_Patrol& UNeonAISpawnSubsystem::GetPatrolSpawnConfig() const
{
	return CachedDifficultyConfig.PatrolSpawnConfigs;
}

#pragma endregion

#pragma region [Spawn Request & Queue]

FNeonAISpawnRequestHandle UNeonAISpawnSubsystem::RequestAISpawn(const FGameplayTag& AITag,
                                                                const FNeonAISpawnRuntimeParameters& SpawnRuntimeParameters,
                                                                const FNeonAISpawnPostProcessDelegate& PostProcessDelegate,
                                                                const UObject* RequestInstigator)
{
	if (!AITag.IsValid())
	{
		return FNeonAISpawnRequestHandle();
	}

	bool bHasPendingLoadAsset = false;
	if (const UNeonAIManager* AIManager = UNeonAIManager::Get(GetWorld()))
	{
		if (const auto* CharacterConfigRow = AIManager->TryGetCharacterConfigTableRow(AITag))
		{
			if (!CharacterConfigRow->AIConfigAsset.IsNull() && CharacterConfigRow->AIConfigAsset.Get() == nullptr)
			{
				bHasPendingLoadAsset = true;
				if (!PendingLoadAITags.HasTagExact(AITag))
				{
					PendingLoadAITags.AddTag(AITag);
					FStreamableManager& StreamableManager = UAssetManager::GetStreamableManager();

					TArray<FSoftObjectPath> AsyncLoadPaths;
					AsyncLoadPaths.Add(CharacterConfigRow->AIConfigAsset.ToSoftObjectPath());
					AsyncLoadPaths.Append(GetSpawnConfigAssetsPathOfTable(*CharacterConfigRow));
					
					StreamableManager.RequestAsyncLoad(AsyncLoadPaths, FStreamableDelegate::CreateUObject(this, &ThisClass::OnAIConfigAssetLoaded, AITag));
				}
			}
		}
		else
		{
			NEON_UE_LOG(this, LogNeonAISpawn, Error, TEXT("RequestAISpawn failed to get CharacterConfigTableRow for AITag: %s"), *AITag.GetTagName().ToString());
			return FNeonAISpawnRequestHandle();
		}
	}
	else
	{
		NEON_UE_LOG(this, LogNeonAISpawn, Error, TEXT("failed to get AIManager"));
		return FNeonAISpawnRequestHandle();
	}
	
	FNeonAISpawnRequest SpawnRequest;
	SpawnRequest.Tag = AITag;
	SpawnRequest.SpawnParameters = SpawnRuntimeParameters;
	SpawnRequest.PostProcessDelegate = PostProcessDelegate;
	SpawnRequest.Instigator = RequestInstigator;
	SpawnRequest.bHasPendingLoadAsset = bHasPendingLoadAsset;
	NEON_UE_LOG(this, LogNeonAISpawn, Display, TEXT("RequestAISpawn AITag: %s Instigator: %s bHasPendingLoadAsset: %d"), *AITag.GetTagName().ToString(), *GetNameSafe(RequestInstigator), SpawnRequest.bHasPendingLoadAsset);
	return RequestAISpawnInternal(SpawnRequest);
}

FNeonAISpawnRequest UNeonAISpawnSubsystem::GetSpawnRequest(const FNeonAISpawnRequestHandle& SpawnRequestHandle)
{
	if (SpawnRequestHandle.IsValid() && SpawnRequestHandleManager.IsValidHandle(SpawnRequestHandle))
	{
		return SpawnRequests[SpawnRequestHandle.GetIndex()];
	}
	return FNeonAISpawnRequest();
}

TArray<FSoftObjectPath> UNeonAISpawnSubsystem::GetSpawnConfigAssetsPathOfTable(const FNeonAICharacterConfigTableRow& CharacterConfigRow) const
{
	TArray<FSoftObjectPath> ObjectPaths;
	
	UDataRegistrySubsystem* DRSubsystem = UDataRegistrySubsystem::Get();
	
	if (DRSubsystem == nullptr)
	{
		return ObjectPaths;
	}

	do
	{
		if (!CharacterConfigRow.HatredConfigID.IsValid())
		{
			break;
		}
		
		const FNeonAIHatredTableConfig* HatredTableConfig = DRSubsystem->GetCachedItem<FNeonAIHatredTableConfig>(CharacterConfigRow.HatredConfigID);

		if (HatredTableConfig == nullptr)
		{
			break;
		}

		if (HatredTableConfig->HatredConfig.IsNull())
		{
			break;
		}

		ObjectPaths.Add(HatredTableConfig->HatredConfig.ToSoftObjectPath());
	}
	while (false);

	do
	{
		const FNeonAIPerceptionTableConfig* PerceptionTableConfig = DRSubsystem->GetCachedItem<FNeonAIPerceptionTableConfig>(CharacterConfigRow.PerceptionConfigID);

		if (PerceptionTableConfig == nullptr)
		{
			break;
		}

		if (PerceptionTableConfig->PerceptionConfig.IsNull())
		{
			break;
		}

		ObjectPaths.Add(PerceptionTableConfig->PerceptionConfig.ToSoftObjectPath());
	}
	while (false);
	
	return ObjectPaths;
}

void UNeonAISpawnSubsystem::TickAISpawnRequests(const float DeltaTime)
{
	TRACE_CPUPROFILER_EVENT_SCOPE(UNeonAISpawnSubsystem::TickAISpawnRequests);
	SpawnRequestHandleManager.ShrinkHandles();

	const double TimeSliceEnd = FPlatformTime::Seconds() + 0.015f; // TODO: ->Config

	const int32 IterationsLimit = SpawnRequestHandleManager.CalcNumUsedHandles();
	int32 IterationsCount = 0;
	
	while (FPlatformTime::Seconds() < TimeSliceEnd && IterationsCount++ < IterationsLimit)
	{
		FNeonAISpawnRequestHandle SpawnRequestHandle = GetNextRequestToSpawn(StartingHandleIndex);

		// getting an invalid handle is fine - it indicates no more handles are there to be considered. 
		if (!SpawnRequestHandle.IsValid() 
			|| !SpawnRequestHandleManager.IsValidHandle(SpawnRequestHandle))
		{
			return;
		}

		FNeonAISpawnRequest& SpawnRequest = SpawnRequests[SpawnRequestHandle.GetIndex()];
		if (!ensureMsgf(SpawnRequest.SpawnStatus == ENeonAISpawnRequestStatus::Pending, TEXT("SpawnRequest.SpawnStatus is not Pending, it is %d"), SpawnRequest.SpawnStatus))
		{
			return;
		}

		ENeonAISpawnRequestStatus Result = ProcessSpawnRequest(SpawnRequestHandle, SpawnRequest);
		ensureMsgf(Result != ENeonAISpawnRequestStatus::None, TEXT("Getting ENeonAISpawnRequestStatus::None as a result in this context is unexpected. Needs to be investigated."));

		// If the request is finished, remove it from the queue.
		if (Result == ENeonAISpawnRequestStatus::Failed || Result == ENeonAISpawnRequestStatus::Succeeded)
		{
			ensureMsgf(RemoveAISpawnRequest(SpawnRequestHandle), TEXT("Unable to remove a valid spawn request"));
		}
	}
}

FNeonAISpawnRequestHandle UNeonAISpawnSubsystem::GetNextRequestToSpawn(int32& InOutHandleIndex)
{
	const TArray<FNeonAISpawnRequestHandle>& AllHandles = SpawnRequestHandleManager.GetHandles();
	if (AllHandles.Num() == 0)
	{
		InOutHandleIndex = INDEX_NONE;
		return FNeonAISpawnRequestHandle();
	}

	FNeonAISpawnRequestHandle BestSpawnRequestHandle;
	uint32 BestSerialNumber = MAX_uint32;
	int32 BestIndex = INDEX_NONE;
		
	int32 HandleIndex = InOutHandleIndex != INDEX_NONE ? ((InOutHandleIndex + 1) % AllHandles.Num()) : 0;
	const int32 IterationsLimit = (InOutHandleIndex == INDEX_NONE) ? AllHandles.Num() : (AllHandles.Num() - 1);
	
	for (int32 IterationIndex = 0; IterationIndex < IterationsLimit; ++IterationIndex, HandleIndex = (HandleIndex + 1) % AllHandles.Num())
	{
		const FNeonAISpawnRequestHandle SpawnRequestHandle = AllHandles[HandleIndex];
		if (!SpawnRequestHandle.IsValid())
		{
			continue;
		}

		const FNeonAISpawnRequest& SpawnRequest = SpawnRequests[SpawnRequestHandle.GetIndex()];
		if (SpawnRequest.bHasPendingLoadAsset)
		{
			continue;
		}
		
		if (SpawnRequest.SpawnStatus == ENeonAISpawnRequestStatus::Pending)
		{
			BestSpawnRequestHandle = SpawnRequestHandle;
			BestSerialNumber = SpawnRequest.SerialNumber;
			BestIndex = HandleIndex;
		}
	}
	
	InOutHandleIndex = BestIndex;
	return BestSpawnRequestHandle;
}

ENeonAISpawnRequestStatus UNeonAISpawnSubsystem::ProcessSpawnRequest(
	const FNeonAISpawnRequestHandle& SpawnRequestHandle, FNeonAISpawnRequest& SpawnRequest)
{
	if (!ensureMsgf(SpawnRequest.IsFinished() == false, TEXT("Finished spawn requests are not expected to be processed again. Bailing out.")))
	{
		// returning None rather than the actual SpawnRequest.SpawnStatus to indicate the issue has occurred. 
		return ENeonAISpawnRequestStatus::None;
	}

	SpawnRequest.SpawnStatus = ENeonAISpawnRequestStatus::Processing;
	// 获取生成参数，其中配置资产的异步加载提前在添加生成请求时处理
	FNeonAISpawnParameters SpawnParameters = MakeSpawnParametersSync(SpawnRequest.Tag, SpawnRequest.SpawnParameters);
	FNeonAISpawnResult SpawnResult;
	if (SpawnParameters.AIType.IsValid() && SpawnParameters.PawnClass.Get())
	{
		SpawnResult = SpawnAIInternal(SpawnParameters);
		if (SpawnResult.SpawnSuccess)
		{
			SpawnRequest.SpawnStatus = ENeonAISpawnRequestStatus::Succeeded;
		}
		else
		{
			NEON_UE_LOG(this, LogNeonAISpawn, Error, TEXT("ProcessSpawnRequest failed to spawn AI for AITag: %s"), *SpawnRequest.Tag.GetTagName().ToString());
			SpawnRequest.SpawnStatus = ENeonAISpawnRequestStatus::Failed;
		}
	}
	else
	{
		NEON_UE_LOG(this, LogNeonAISpawn, Error, TEXT("ProcessSpawnRequest failed to generate SpawnParameters for AITag: %s"), *SpawnRequest.Tag.GetTagName().ToString());
		SpawnResult.SpawnSuccess = false;
		SpawnRequest.SpawnStatus = ENeonAISpawnRequestStatus::Failed;
	}
	
	SpawnRequest.PostProcessDelegate.ExecuteIfBound(SpawnRequestHandle, SpawnResult);
	// remove the spawning request
	ensureMsgf(SpawnRequestHandleManager.RemoveHandle(SpawnRequestHandle), TEXT("When providing a delegate, the spawn request gets automatically removed, no need to remove it on your side"));

	return SpawnRequest.SpawnStatus;
}

FNeonAISpawnRequestHandle UNeonAISpawnSubsystem::RequestAISpawnInternal(const FNeonAISpawnRequest& SpawnRequest)
{
	const FNeonAISpawnRequestHandle SpawnRequestHandle = SpawnRequestHandleManager.GetNextHandle();
	const int32 Index = SpawnRequestHandle.GetIndex();
	if (!SpawnRequests.IsValidIndex(Index))
	{
		checkf(SpawnRequests.Num() == Index, TEXT("This case should only be when we need to grow the array of one element."));
		SpawnRequests.Emplace(SpawnRequest);
	}
	else
	{
		SpawnRequests[Index] = SpawnRequest;
	}
	UWorld* World = GetWorld();
	check(World);

	SpawnRequests[Index].SpawnStatus = ENeonAISpawnRequestStatus::Pending;
	SpawnRequests[Index].SerialNumber = RequestSerialNumberCounter.fetch_add(1);
	SpawnRequests[Index].RequestedTime = World->GetTimeSeconds();
	return SpawnRequestHandle;
}

bool UNeonAISpawnSubsystem::RemoveAISpawnRequest(FNeonAISpawnRequestHandle& SpawnRequestHandle)
{
	if (!ensureMsgf(SpawnRequestHandleManager.RemoveHandle(SpawnRequestHandle), TEXT("Invalid spawn request handle")))
	{
		return false;
	}

	check(SpawnRequests.IsValidIndex(SpawnRequestHandle.GetIndex()));
	FNeonAISpawnRequest& SpawnRequest = SpawnRequests[SpawnRequestHandle.GetIndex()];
	check(SpawnRequest.SpawnStatus != ENeonAISpawnRequestStatus::Processing);
	SpawnRequestHandle.Invalidate();
	SpawnRequest.Reset();
	return true;
}

void UNeonAISpawnSubsystem::OnAIConfigAssetLoaded( FGameplayTag AITag)
{
	NEON_UE_LOG(this, LogNeonAISpawn, Log, TEXT("%hs, AITag: %s"), __FUNCTION__, *AITag.GetTagName().ToString());
	const TArray<FNeonAISpawnRequestHandle>& AllHandles = SpawnRequestHandleManager.GetHandles();
	for (const FNeonAISpawnRequestHandle& Handle : AllHandles)
	{
		FNeonAISpawnRequest& SpawnRequest = SpawnRequests[Handle.GetIndex()];
		if (SpawnRequest.bHasPendingLoadAsset && SpawnRequest.Tag == AITag)
		{
			SpawnRequest.bHasPendingLoadAsset = false;
		}
	}
}

#pragma endregion

#pragma region [Dead]

void UNeonAISpawnSubsystem::OnSpawnedActorDestroyed(AActor* DestroyedActor)
{
	ACharacter* Character = Cast<ACharacter>(DestroyedActor);
	if (!Character)
	{
		return;
	}

	HandleSpawnedCharacterRemoved(Character, TEXT("Destroyed"));
}

void UNeonAISpawnSubsystem::OnSpawnedCharacterDead(ACharacter* DeadCharacter)
{
	HandleSpawnedCharacterRemoved(DeadCharacter, TEXT("Dead"));
}

void UNeonAISpawnSubsystem::OnSpawnedActorPooled(AActor* PooledActor, ENeonPoolingRequestType PoolingRequestType)
{
	if (PoolingRequestType != ENeonPoolingRequestType::Authority)
	{
		return;
	}

	UnregisterSpawnedAIActor(PooledActor, TEXT("Pooled"));
}

void UNeonAISpawnSubsystem::CharacterDead(ANeonAIController* AIController)
{
	if (AIController)
	{
		NeonAIControllers.Remove(AIController);
	}
}

#pragma endregion

#pragma region [Performance]

bool UNeonAISpawnSubsystem::ShouldModifyPerformance(const FNeonAISpawnParameters& NeonAISpawnParams,
	ENeonAISpawnPerformanceModifyFlag& OutPerformanceModifyFlag)
{
	if (GNeonAIPerformanceModifyType < 0)
	{
		return false;
	}
	if (GNeonAIPerformanceModifyType >= (int32)ENeonAISpawnPerformanceModifyFlag::Max)
	{
		OutPerformanceModifyFlag = NeonAISpawnParams.RuntimeParameters.PerformanceModifyFlag;
		return true;
	}
	OutPerformanceModifyFlag = (ENeonAISpawnPerformanceModifyFlag)GNeonAIPerformanceModifyType;
	return true;
}

void UNeonAISpawnSubsystem::ModifyNeonAISignificanceComponent(APawn* AIPawn, ENeonAISpawnPerformanceModifyFlag PerformanceModifyFlag)
{
	if (AIPawn)
	{
		if (UNeonAISignificanceComponent* SignificanceComponent = AIPawn->GetComponentByClass<UNeonAISignificanceComponent>())
		{
			if (PerformanceModifyFlag == ENeonAISpawnPerformanceModifyFlag::Enable)
			{
				SignificanceComponent->SetSignificanceActive(true);
			}
			else if (PerformanceModifyFlag == ENeonAISpawnPerformanceModifyFlag::EnableButNotStop)
			{
				SignificanceComponent->SetSignificanceActive(true);
				SignificanceComponent->SetStopTickOnHighIntervalEnabled(false);
			}
			else
			{
				SignificanceComponent->SetSignificanceActive(false);
			}
		}
	}
}

void UNeonAISpawnSubsystem::RegisterSpawnedAIActor(AActor* SpawnedActor)
{
	if (!SpawnedActor)
	{
		return;
	}

	CompactTrackedSpawnedAIActors();

	if (!TrackedSpawnedAIActors.Contains(SpawnedActor))
	{
		TrackedSpawnedAIActors.Add(SpawnedActor);
		TotalValidAINum = TrackedSpawnedAIActors.Num();
		NEON_UE_LOG(this, LogNeonAISpawn, Log, TEXT("Spawn AI tracked: %s TotalValidAINum: %d"), *GetNameSafe(SpawnedActor), TotalValidAINum);
	}

	if (ANeonAICharacter* AICharacter = Cast<ANeonAICharacter>(SpawnedActor))
	{
		AICharacter->BindOnActorPooled(this, GET_FUNCTION_NAME_CHECKED(UNeonAISpawnSubsystem, OnSpawnedActorPooled));
	}
}

void UNeonAISpawnSubsystem::UnregisterSpawnedAIActor(AActor* SpawnedActor, const TCHAR* Reason)
{
	if (!SpawnedActor)
	{
		return;
	}

	CompactTrackedSpawnedAIActors();

	if (TrackedSpawnedAIActors.Remove(SpawnedActor) > 0)
	{
		TotalValidAINum = TrackedSpawnedAIActors.Num();
		NEON_UE_LOG(this, LogNeonAISpawn, Log, TEXT("Spawn AI untracked (%s): %s TotalValidAINum: %d"), Reason, *GetNameSafe(SpawnedActor), TotalValidAINum);
	}
}

void UNeonAISpawnSubsystem::CompactTrackedSpawnedAIActors()
{
	for (auto It = TrackedSpawnedAIActors.CreateIterator(); It; ++It)
	{
		if (!It->IsValid())
		{
			It.RemoveCurrent();
		}
	}
}

void UNeonAISpawnSubsystem::HandleSpawnedCharacterRemoved(ACharacter* Character, const TCHAR* Reason)
{
	if (!Character)
	{
		return;
	}

	CharacterDead(Character->GetController<ANeonAIController>());

	if (ANeonAICharacter* NeonAICharacter = Cast<ANeonAICharacter>(Character))
	{
		NeonAICharacter->OnCharacterDeath.RemoveDynamic(this, &UNeonAISpawnSubsystem::OnSpawnedCharacterDead);
	}

	Character->OnDestroyed.RemoveDynamic(this, &UNeonAISpawnSubsystem::OnSpawnedActorDestroyed);
	UnregisterSpawnedAIActor(Character, Reason);
}

#pragma endregion 

#pragma region [Deprecated]

void UNeonAISpawnSubsystem::BroadcastPerceptedTarget(const AAIController* MsgOwner, AActor* TargetActor, float DistanceLimit)
{
	if(TargetActor == nullptr)
		return;
	const ANeonAIController* MsgOwnerController = Cast<ANeonAIController>(MsgOwner);
	if(MsgOwnerController == nullptr)
		return;
	for (ANeonAIController* AIController : NeonAIControllers)
	{
		if(!IsValid(AIController) || (MsgOwner == AIController) || FVector::DistSquared(MsgOwnerController->GetPawnLocation(), AIController->GetPawnLocation()) > DistanceLimit*DistanceLimit)
			continue;

		if (ULyraTeamSubsystem* TeamSubsystem = GetWorld()->GetSubsystem<ULyraTeamSubsystem>())
		{
			if (TeamSubsystem->CompareTeams(MsgOwnerController->GetPawn(), AIController->GetPawn()) == ELyraTeamComparison::DifferentTeams)
				continue; // 同阵营怪才需要互相通知消息
		}
		
		AIController->BroadcastPerceptedTarget(TargetActor, false, DistanceLimit);
	}
}

#pragma endregion 
