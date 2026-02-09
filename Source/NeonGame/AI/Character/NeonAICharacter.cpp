// Copyright Epic Games, Inc. All Rights Reserved.

#include "NeonAICharacter.h"
#include "AbilitySystemGlobals.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Net/UnrealNetwork.h"
#include "TimerManager.h"
#include "AIController.h"
#include "BehaviorTree/BehaviorTreeComponent.h"
#include "Chooser/Public/IObjectChooser.h"
#include "Chooser/Public/ChooserFunctionLibrary.h"

#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "AbilitySystem/LyraAbilitySystemComponent.h"
#include "Character/LyraHealthComponent.h"
#include "AI/NeonAILog.h"
#include "AbilitySystem/Attributes/LyraCombatSet.h"
#include "AbilitySystem/Attributes/LyraHealthSet.h"
#include "AbilitySystem/LyraAbilitySet.h"
#include "Abilities/GameplayAbility.h"
#include "AI/NeonAIBlueprintLibrary.h"
#include "AI/NeonAISettings.h"
#include "AI/Component/NeonAICharacterMovementComponent.h"
#include "AI/Component/NeonAIPathFollowingComponent.h"
#include "AI/Condition/NeonAIInjuredCondition.h"
#include "Navigation/PathFollowingComponent.h"
#include "RootMotion/VMM_CharacterMovementComponent.h"
#include "VisualLogger/VisualLogger.h"
#include "Kismet/GameplayStatics.h"
#include "NeonAIController.h"
#include "AI/Component/NeonAIHatredComponent.h"
#include "AI/Component/NeonAIPerceptionComponent.h"
#include "AI/Subsystem/NeonAIManager.h"
#include "Base/Hit/HitReactionComponent.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "BlackboardKeyType_GameplayTag.h"
#include "BehaviorTree/BTNode.h"
#include "Character/LyraCharacter.h"
#include "RootMotion/VMM_AnimInstance.h"
#include "RootMotion/VMM_GameplayAbility_Locomotion.h"
#include "RootMotion/VMM_MontageLibrary.h"
#include "Animation/AnimInstance.h"
#include "GameFramework/GameplayMessageSubsystem.h"
#include "Base/Components/NeonMeleeTraceComponent.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "DisplayDebugHelpers.h"
#include "GameplayBehaviorsBlueprintFunctionLibrary.h"
#include "MassActorSubsystem.h"
#include "MassRepresentationTypes.h"
#include "MassSignalSubsystem.h"
#include "ActorPooling/NeonActorPoolSubsystem.h"
#include "AI/Anim/NeonAIAnimSettings.h"
#include "AI/Behavior/NeonAIBehaviorSettings.h"
#include "AI/Component/NeonAIAbilitySystemComponent.h"
#include "AI/Component/NeonAIInteractionTargetComponent.h"
#include "AI/StateManage/NeonAIStateManageComponent.h"
#include "AI/NeonAIConfigAsset.h"
#include "Perception/AISense_Damage.h"
#include "Performance/Significance/NeonSignificanceComponent.h"
#include "Base/Hit/NeonHitCommon.h"
#include "PhysicsEngine/PhysicsAsset.h"
#include "PhysicsEngine/SkeletalBodySetup.h"
#include "AI/Component/NeonAIPerceptionStimuliSourceComponent.h"
#include "AI/Data/NeonAIAbilityConfigDataAsset.h"
#include "AI/Data/NeonAIPawnDataAsset.h"
#include "AI/Mass/NeonMassAgentComponent.h"
#include "AI/Mass/NeonMassAICommon.h"
#include "AI/Subsystem/NeonAIManager.h"
#include "Perception/AIPerceptionStimuliSourceComponent.h"
#include "MassSignalSubsystem.h"
#include "AI/OverloadCapability/NeonAIOverloadCapabilityDataAsset.h"
#include "AI/OverloadCapability/NeonAIOverloadCapabilityInstance.h"
#include "AI/OverloadCapability/NeonAIOverloadCapabilityLibrary.h"
#include "AI/Spawn/NeonAISpawnSubsystem.h"
#include "AI/Squad/NeonSquadTypes.h"
#include "AI/Territory/NeonAITerritorySubsystem.h"
#include "Animation/AnimSequence.h"
#include "Base/Hit/HitReactionComponent.h"
#include "Equipment/Projectile/NeonProjectileBase.h"
#include "Weapons/NeonShootWeaponInstance.h"
#include "Net/Core/PushModel/PushModel.h"
#include "Tools/NeonLogSetting.h"

static TAutoConsoleVariable<bool> CVarAICollisionDebug(TEXT("NeonAICollision.Debug"), false, TEXT("When set to true or 1 will print collision of character."));
static TAutoConsoleVariable<bool> CVarNeonAIHitReactionResetOnConfig(TEXT("NeonAI.HitReaction.ResetOnConfig"), false, TEXT("When true, runtime config changes will reset HitReactionComponent with new data (experimental)."));
static TAutoConsoleVariable<bool> CVarNeonAIUseConfigSyncData(TEXT("NeonAI.Config.UseSyncData"), false, TEXT("Enable replicated child-config list instead of full AIConfigAsset (experimental)."));
static TAutoConsoleVariable<bool> CVarNeonAIDebugLocation(TEXT("NeonAI.DebugLocation"), false, TEXT("When set to true or 1 will draw debug box and text showing AI character location."));
static TAutoConsoleVariable<bool> CVarNeonAIMonsterVisibleSpeed(TEXT("NeonAI.Debug.VisibleSpeed"), false, TEXT("Show.ig AI Character Movement Visible Speed."));
static TAutoConsoleVariable<bool> CVarNeonAIMonsterDebugLog(TEXT("NeonAI.Debug.MonsterLog"), true, TEXT("Enable periodic AI monster debug logging."));
static TAutoConsoleVariable<float> CVarNeonAIMonsterDebugLogInterval(TEXT("NeonAI.Debug.MonsterLogInterval"), 5.0f, TEXT("Seconds between AI monster debug logs."));
static TAutoConsoleVariable<float> CVarNeonAIMonsterDebugLogRandomOffset(TEXT("NeonAI.Debug.MonsterLogRandomOffset"), 1.0f, TEXT("Random offset added to AI monster debug log interval."));
static TAutoConsoleVariable<float> CVarNeonAIMonsterStuckLogInterval(TEXT("NeonAI.Debug.MonsterStuckLogInterval"), 1.0f, TEXT("Seconds between AI monster debug logs while stuck."));

ANeonAICharacter::ANeonAICharacter(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer.SetDefaultSubobjectClass<UNeonAICharacterMovementComponent>(ACharacter::CharacterMovementComponentName).
		SetDefaultSubobjectClass<UNeonAIAbilitySystemComponent>(AbilitySystemComponentName))
{
	bAbilitiesInitialized = false;
	bInitialized = false;
	AICharacterConfig.SetOwner(*this);

	SetNetUpdateFrequency(50.0f);

	if(HealthSet)//客戶端也需要用到血量變化
		HealthSet->OnHealthChanged.AddUObject(this, &ThisClass::HandleHealthChanged);

	bBehaviorEnable = true;
	bEnableProgramFollowControllerRotation = true;
#pragma region [Exception Handling]
	FallBelowGroundCheckTime = 0.0f;
	EnableFallBelowGroundCheck = false;
#pragma endregion
#pragma region [SceneDestroy]
	SceneDestroyVolumeComp = CreateDefaultSubobject<UNeonAISceneDestroyVolumeComponent>(TEXT("NeonAISceneDestroyVolumeComponent"));
#pragma endregion
	MeleeTraceComp = CreateDefaultSubobject<UNeonMeleeTraceComponent>(TEXT("NeonMeleeTraceComponent"));
	
	DefaultStanceGameplayTag = UNeonAIAnimSettings::GetStanceTagRelax1();
	DefaultPivotalGameplayTag = UNeonAIAnimSettings::GetRotationModeTagPivotal();
	DefaultGaitGameplayTag = UNeonAIAnimSettings::GetGaitTagWalk();

	// 默认Tag配置在双端都会调用用于初始化，AI角色不需要该机制
	bUseDefaultGaitGameplayTag = false; // 使用移动模式控制
	bUseDefaultStanceGameplayTag = false; // 使用移动模式控制
	// 客户端，OnRep先行于BeginPlay，如果OnRep复制聚焦目标修改靶向，后续BeginPlay使用默认值再次覆盖会导致双端不一致
	bUseDefaultRotationModeGameplayTag = false; 
	
	// 部分出生动画在地下，为了防止Mesh闪回，AIActor默认以 Anim 优先级隐藏，后续出生动画结束时成对清理
	SetHidden(true);
}

void ANeonAICharacter::PostRegisterAllComponents()
{
	Super::PostRegisterAllComponents();
}

// UAbilitySystemComponent* ANeonAICharacter::GetAbilitySystemComponent() const
// {
// 	return AbilitySystem;
// }

void ANeonAICharacter::PossessedBy(AController* NewController)
{
	Super::PossessedBy(NewController);

	// Initialize our abilities
	if (AbilitySystemComponent)
	{
		AbilitySystemComponent->InitAbilityActorInfo(this, this);

		if (HealthSet == nullptr)
		{
			HealthSet = NewObject<ULyraHealthSet>(this, ULyraHealthSet::StaticClass());
			AbilitySystemComponent->InitStats(ULyraHealthSet::StaticClass(), nullptr);
		}
		if (CombatSet == nullptr)
		{
			CombatSet = NewObject<ULyraCombatSet>(this, ULyraCombatSet::StaticClass());
			AbilitySystemComponent->InitStats(ULyraCombatSet::StaticClass(), nullptr);
		}

		float HealthMultiplier = GetLevelModifierHealthMultiplier();
		UNeonAIManager* AIManager = GetWorld()->GetSubsystem<UNeonAIManager>();
		if (IsValid(AIManager))
		{
			if (const FNeonAICharacterConfigTableRow* ConfigRow = AIManager->TryGetCharacterConfigTableRow(AITag))
			{
				for (UAttributeSet* Set : AbilitySystemComponent->GetSpawnedAttributes())
				{
					if (!Set) continue;
					InitAttributeSetFromConfigRow<FNeonAICharacterConfigTableRow>(Set, ConfigRow, HealthMultiplier);
				}
			}
		}

		AddStartupGameplayAbilities();
	}
}

void ANeonAICharacter::UnPossessed()
{
	Super::UnPossessed();
}

void ANeonAICharacter::BeginPlay()
{
	NeonSignificanceComponent = GetComponentByClass<UNeonSignificanceComponent>();
	// 在ComponentBeginPlay之前加载配置项
	if (IsValid(AIConfigAsset))
	{
		SetAICharacterConfig(AIConfigAsset->GetConfig());
	}
	// 统一在BeginPlay这个时机，应用配置项
	ProcessAICharacterConfig();

	// 初始化可见性同步（默认使用当前隐藏状态作为服务器数据）
	InitializeVisibilityStateIfNeeded();
	RefreshVisibilityByPriority();
	
	Super::BeginPlay();
	
	Initialize();

	// 这里打印一下网络ID，便于在DS-Client日志上对应
	CacheNetGUID = UNeonHitCommon::GetActorNetGUID(this);
	NEON_UE_LOG(this, LogNeonAICharacter, Log, TEXT("[DamageCalculation] %s BeginPlay NetGUID:%s Role:%d RoleType:%d MonsterSize:%d"), *GetName(), *CacheNetGUID.ToString(), GetLocalRole(), GetRoleType(), GetMonsterSizeType());
}

void ANeonAICharacter::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	MarkPendingInvalidation(ENeonAICharacterInvalidationReason::EndPlay);
	Super::EndPlay(EndPlayReason);
	Deinitialize();
}

void ANeonAICharacter::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	FDoRepLifetimeParams SharedParams;
	SharedParams.bIsPushBased = true;

	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, MyTeamID, SharedParams);
	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, FocusGameplayActor, SharedParams);
	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, FocalGameplayPoint, SharedParams);
	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, SmoothYawDiff, SharedParams);
	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, CustomSmoothYawDiff, SharedParams);
	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, bOverrideSmoothDiff, SharedParams);
	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, AITag, SharedParams);
	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, TypeID, SharedParams);
	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, AIConfigAsset, SharedParams);
	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, bReplicatedIsManagedByPool, SharedParams);
	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, PoolingReplicatedInfo, SharedParams);
	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, SpawnType, SharedParams);
	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, bSpawnedFromMass, SharedParams);
	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, ReplicatedConfigSyncData, SharedParams);
	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, AILevel, SharedParams);
	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, SquadID, SharedParams);
	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, DestoriedBodyPartTags, SharedParams);
	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, CachedAttackLocation, SharedParams);
	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, VisibilityRepData, SharedParams);
	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, InjuredState, SharedParams);
	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, AIHandle, SharedParams);
	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, ReplicatedMonsterScaleMultiplier, SharedParams);
}

void ANeonAICharacter::Initialize()
{
	if (bInitialized)
	{
		return;
	}
	
	ForceSetToNavigationLocation();
	
	UNeonAIManager* AIManager = GetWorld()->GetSubsystem<UNeonAIManager>();
	if (IsValid(AIManager))
	{
		AIManager->RegisterToAIManager(this);
	}
	bInitialized = true;
	ResetInvalidationState();
	InitializeRuntimeData();

	float ScaleMin = 1.0f;
	float ScaleMax = 1.0f;
	if (UNeonAIManager* ScaleAIManager = GetWorld()->GetSubsystem<UNeonAIManager>())
	{
		if (const FNeonAICharacterConfigTableRow* ConfigRow = ScaleAIManager->TryGetCharacterConfigTableRow(AITag))
		{
			ScaleMin = ConfigRow->ScaleMultiplierMin;
			ScaleMax = ConfigRow->ScaleMultiplierMax;
		}
	}

	if (HasAuthority())
	{
		const float ClampedMin = FMath::Max(0.0f, ScaleMin);
		const float ClampedMax = FMath::Max(ClampedMin, ScaleMax);
		ReplicatedMonsterScaleMultiplier = FMath::RandRange(ClampedMin, ClampedMax);
		MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, ReplicatedMonsterScaleMultiplier, this);
	}
	ApplyMonsterScaleMultiplier();
	
	if(HealthSet)//客戶端也需要用到血量變化
	{
		HealthSet->OnHealthChanged.AddUObject(this, &ThisClass::HandleHealthChanged);
	}
	if (HitReactionComponent)
	{
		HitReactionComponent->OnBodyPartDismember.AddUniqueDynamic(this, &ThisClass::HandleBodyPartDismember);
		HitReactionComponent->OnDamageEventReceived.AddUniqueDynamic(this, &ThisClass::OnDamageEventReceived);
	}
	if (MeleeTraceComp)
	{
		MeleeTraceComp->OnMeleeTraceHit.AddUniqueDynamic(this, &ThisClass::HandleMeleeTraceHit);
	}
	
	AddStartupGameplayAbilities();
	UpdateRotationModeTag();

	if (Controller)
	{
		// 避免生成与进出池过程种，多次添加IgnoreMoveInput标志
		Controller->ResetIgnoreMoveInput();
	}

	// 模拟端或者非对象池对象，可以确保初始化时配置已完成
	if (!HasAuthority() || !IsManagedByPool())
	{
		PostInitialize();
	}
	else
	// Authority + 对象池对象需要延迟一帧执行：
	// 出池后 SpawnSubsystem 会在本帧继续设置 Config/Override/Behavior 等信息，
	// 若立刻 PostInitialize 可能导致 OnBornStart/BehaviorTree 在旧配置上启动。
	// 延迟一帧可确保 OnPostSpawnAI 的配置已经完成。
	{
		GetWorldTimerManager().SetTimerForNextTick(this, &ThisClass::PostInitialize);
	}

	if (UAIPerceptionStimuliSourceComponent* StimuliSourceComponent = FindComponentByClass<UAIPerceptionStimuliSourceComponent>())
	{
		bool bShouldAutoRegisterAsSource = true;
		if (UNeonAIPerceptionStimuliSourceComponent* NeonStimuliSourceComponent = Cast<UNeonAIPerceptionStimuliSourceComponent>(StimuliSourceComponent))
		{
			bShouldAutoRegisterAsSource = NeonStimuliSourceComponent->ShouldAutoRegisterAsSource();
		}

		if (bShouldAutoRegisterAsSource)
		{
			StimuliSourceComponent->RegisterWithPerceptionSystem();
		}
	}
}

void ANeonAICharacter::CacheBaseScaleIfNeeded()
{
	if (!bHasCachedBaseScale)
	{
		if (const ANeonAICharacter* DefaultCharacter = GetClass()->GetDefaultObject<ANeonAICharacter>())
		{
			BaseActorScale3D = DefaultCharacter->GetActorScale3D();
		}
		else
		{
			BaseActorScale3D = GetActorScale3D();
		}
		bHasCachedBaseScale = true;
		NEON_UE_LOG(this, LogNeonAICharacter, Log, TEXT("[Scale] CacheBaseScaleIfNeeded after cache: Base=%s bHasCachedBaseScale=%d"), *BaseActorScale3D.ToString(), bHasCachedBaseScale ? 1 : 0);
	}
}

void ANeonAICharacter::ApplyMonsterScaleMultiplier()
{
	const FVector PreScale = GetActorScale3D();
	CacheBaseScaleIfNeeded();
	const float ScaleMultiplier = ReplicatedMonsterScaleMultiplier > 0.0f ? ReplicatedMonsterScaleMultiplier : 1.0f;
	SetActorScale3D(BaseActorScale3D * ScaleMultiplier);
	NEON_UE_LOG(this, LogNeonAICharacter, Log, TEXT("[Scale] ApplyMonsterScaleMultiplier Pre=%s Base=%s Mult=%.3f Post=%s"), *PreScale.ToString(), *BaseActorScale3D.ToString(), ScaleMultiplier, *GetActorScale3D().ToString());
}

void ANeonAICharacter::OnRep_MonsterScaleMultiplier()
{
	ApplyMonsterScaleMultiplier();
}

void ANeonAICharacter::PostInitialize()
{
	if (!bInitialized)
	{
		return;
	}
	
	// 对象池对象会晚一帧执行PostInitialize，可能会在这一帧内死亡？
	if (!IsAlive())
	{
		return;
	}
	OnBornStart();

	if (AIStateManageComponent)
	{
		AIStateManageComponent->StartBehaviorStateTree();
	}

	// AAIController::SetPawn(APawn* InPawn)过程中会实现相关逻辑，但是调用相关逻辑时，可能还没有创建BBComponent
	// 额外的保底逻辑，AI自身黑板键值写入，确保Controller默认构建了BBComponent可以避免
	if (AAIController* AIController = Cast<AAIController>(Controller))
	{
		if (UBlackboardComponent* BlackboardComponent = AIController->GetBlackboardComponent())
		{
			BlackboardComponent->SetValueAsObject(FBlackboard::KeySelf, this);
		}
	}
}

void ANeonAICharacter::Deinitialize()
{
	if (!bInitialized)
	{
		BroadcastInvalidationIfNeeded();
		return;
	}

	if (!bHasPendingInvalidation)
	{
		MarkPendingInvalidation(ENeonAICharacterInvalidationReason::ManualDeinitialize);
	}

	BroadcastInvalidationIfNeeded();
	
	UNeonAIManager* AIManager = GetWorld()->GetSubsystem<UNeonAIManager>();
	if (IsValid(AIManager))
	{
		AIManager->UnregisterFromAIManager(this);
	}
	bInitialized = false;
	ResetRuntimeData();
	if(HealthSet)//客戶端也需要用到血量變化
	{
		HealthSet->OnHealthChanged.RemoveAll(this);
	}
	if (HitReactionComponent)
	{
		HitReactionComponent->OnBodyPartDismember.RemoveDynamic(this, &ThisClass::HandleBodyPartDismember);
		HitReactionComponent->OnDamageEventReceived.RemoveAll(this);
	}
	if (MeleeTraceComp)
	{
		MeleeTraceComp->OnMeleeTraceHit.RemoveDynamic(this, &ThisClass::HandleMeleeTraceHit);
	}
	RemoveStartupGameplayAbilities();

	if (UAIPerceptionStimuliSourceComponent* StimuliSourceComponent = FindComponentByClass<UAIPerceptionStimuliSourceComponent>())
	{
		StimuliSourceComponent->UnregisterFromPerceptionSystem();
	}
	
	if (UNeonAITerritorySubsystem* AITerritorySubsystem = UNeonAITerritorySubsystem::Get(this))
	{
		AITerritorySubsystem->UnRegisterTerritoryAffiliatedActorToSubsystem(TerritoryID, this);
	}
	
	if (const UNeonAIOverloadCapabilityInstance* CapabilityInstance = UNeonAIOverloadCapabilityLibrary::GetOverloadCapability(this))
	{
		// 禁用重载能力
		CapabilityInstance->DisableOverloadCapability(this);
	}
	
	TerritoryID = FGameplayTag::EmptyTag;
}

void ANeonAICharacter::InitializeRuntimeData()
{
	bIsAlive = true;
	InjuredAnimState = ENeonAILimbInjuredAnimState::Default;
	InjuredSeveredLimbTags.Reset();
	Execute_SetSquadID(this, InvalidSquadID);
	DestoriedBodyPartTags.Reset();

	AIDebugLogNextTime = 0.f;
	AIDebugLogTimeSinceMove = 0.f;
	AIDebugLogRandomOffset = -1.f;
	AIDebugLogLastMoveLocation = GetActorLocation();
}

void ANeonAICharacter::OnRep_AIHandle()
{
	if (!bInitialized)
	{
		return;
	}
	if (UWorld* World = GetWorld())
	{
		if (UNeonAIManager* AIManager = World->GetSubsystem<UNeonAIManager>())
		{
			AIManager->RefreshHandleMappingFromCharacter(this);
		}
	}
}

void ANeonAICharacter::ResetRuntimeData()
{
	// 非同步属性的刷新
	bHasPausedBrain = false;
	HitAnimStackCount = 0;
	CachedControllerRotation = FAISystem::InvalidRotation;

	bBehaviorEnable = false;
	bEnableProgramFollowControllerRotation = true;
	
	FallBelowGroundCheckTime = 0.0f;
	EnableFallBelowGroundCheck = false;

	HideSelfEndTimerHandle.Invalidate();
	IsClientOnlyObject = false;

	bDerivedFromMassEntity = false;
	EnabledStatus = 1;

	VisibilityRequests.Empty();
	bHasInitializedVisibilityState = false;
	bPendingVisibilityRefresh = false;

	AIDebugLogNextTime = 0.f;
	AIDebugLogTimeSinceMove = 0.f;
	AIDebugLogRandomOffset = -1.f;
	AIDebugLogLastMoveLocation = FVector::ZeroVector;

	StartDeathCountdown = false;
	DeathCountdownDuration = 0.1f;
	MinimumDeathCountdownDuration = 0.1f;
	DeathCountdownCount = 0.0f;

	// 同步属性的刷新
	SetGameplayFocalPoint(FAISystem::InvalidLocation);
	SetGameplayFocusActor(nullptr);
	SetSpawnType(ENeonAISpawnType::Default);
	SetSpawnedFromMass(false);
	SetSmoothYawDiff(0.f);
	SetCustomSmoothYawDiff(0.f);
	SetAIHandle(FNeonAIHandle::InvalidHandle);
	if (HasAuthority())
	{
		InjuredState = 0;
		MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, InjuredState, this)
		VisibilityRepData.HighestHiddenPriority = ENeonAIVisibilityPriority::Max;
		MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, VisibilityRepData, this);
		CachedAttackLocation = FAISystem::InvalidLocation;
		MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, CachedAttackLocation, this);
	}
}

#pragma region [Visibility]

void ANeonAICharacter::SetHiddenByPriority(ENeonAIVisibilityPriority Priority)
{
	InitializeVisibilityStateIfNeeded();

	if (HasAuthority())
	{
		SetVisibilityRequest(Priority, true);
		UpdateReplicatedHiddenPriority();
	}
	else
	{
		SetVisibilityRequest(Priority, true);
	}

	RefreshVisibilityByPriority();
}

void ANeonAICharacter::ClearHiddenByPriority(ENeonAIVisibilityPriority Priority)
{
	InitializeVisibilityStateIfNeeded();

	if (HasAuthority())
	{
		ClearVisibilityRequest(Priority);
		UpdateReplicatedHiddenPriority();
	}
	else
	{
		ClearVisibilityRequest(Priority);
	}

	RefreshVisibilityByPriority();
}

void ANeonAICharacter::InitializeVisibilityStateIfNeeded()
{
	if (bHasInitializedVisibilityState)
	{
		return;
	}

	VisibilityRequests.SetNumZeroed(static_cast<int32>(ENeonAIVisibilityPriority::Max));
	// 默认出生动画隐藏：如果当前已隐藏，则将 Anim 视为隐藏请求，避免初始化顺序导致遗漏
	if (IsHidden() && VisibilityRequests.IsValidIndex(static_cast<int32>(ENeonAIVisibilityPriority::Anim)))
	{
		VisibilityRequests[static_cast<int32>(ENeonAIVisibilityPriority::Anim)] = true;
		NEON_UE_LOG(this, LogNeonAICharacter, Log, TEXT("%s Visibility init: carry hidden -> Anim priority (hidden:%d)"), *GetName(), IsHidden());
	}
	if (HasAuthority())
	{
		VisibilityRepData.HighestHiddenPriority = FindHighestHiddenPriority();
		MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, VisibilityRepData, this);
	}

	bHasInitializedVisibilityState = true;
}

void ANeonAICharacter::SetVisibilityRequest(ENeonAIVisibilityPriority Priority, bool bInHidden)
{
	if (Priority == ENeonAIVisibilityPriority::Max)
	{
		return;
	}

	const int32 Index = static_cast<int32>(Priority);
	if (!VisibilityRequests.IsValidIndex(Index))
	{
		NEON_UE_LOG(this, LogNeonAICharacter, Warning, TEXT("%s SetVisibilityRequest invalid priority %d"), *GetName(), Index);
		return;
	}

	VisibilityRequests[Index] = bInHidden;
	NEON_UE_LOG(this, LogNeonAICharacter, Log, TEXT("%s SetVisibilityRequest Priority:%d Hidden:%d Authority:%d"), *GetName(), Index, bInHidden, HasAuthority());
}

void ANeonAICharacter::ClearVisibilityRequest(ENeonAIVisibilityPriority Priority)
{
	if (Priority == ENeonAIVisibilityPriority::Max)
	{
		return;
	}

	const int32 Index = static_cast<int32>(Priority);
	if (!VisibilityRequests.IsValidIndex(Index))
	{
		NEON_UE_LOG(this, LogNeonAICharacter, Warning, TEXT("%s ClearVisibilityRequest invalid priority %d"), *GetName(), Index);
		return;
	}

	VisibilityRequests[Index] = false;
	NEON_UE_LOG(this, LogNeonAICharacter, Log, TEXT("%s ClearVisibilityRequest Priority:%d Authority:%d"), *GetName(), Index, HasAuthority());
}

ENeonAIVisibilityPriority ANeonAICharacter::FindHighestHiddenPriority() const
{
	for (int32 Index = static_cast<int32>(ENeonAIVisibilityPriority::Max) - 1; Index >= 0; --Index)
	{
		if (VisibilityRequests.IsValidIndex(Index) && VisibilityRequests[Index])
		{
			return static_cast<ENeonAIVisibilityPriority>(Index);
		}
	}

	return ENeonAIVisibilityPriority::Max;
}

void ANeonAICharacter::UpdateReplicatedHiddenPriority()
{
	if (!HasAuthority())
	{
		return;
	}

	const ENeonAIVisibilityPriority Highest = FindHighestHiddenPriority();
	if (VisibilityRepData.HighestHiddenPriority != Highest)
	{
		VisibilityRepData.HighestHiddenPriority = Highest;
		MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, VisibilityRepData, this);
		NEON_UE_LOG(this, LogNeonAICharacter, Log, TEXT("%s UpdateReplicatedHiddenPriority -> %d"), *GetName(), static_cast<int32>(Highest));
	}
}

void ANeonAICharacter::SetActorHiddenInGame(bool bNewHidden)
{
	if (HasAuthority())
	{
		// 权威端不允许直接设置隐藏状态
		NEON_UE_LOG(this, LogNeonAICharacter, Error, TEXT("%s SetActorHiddenInGame -> %d, not allow set hidden state directly, please use SetHiddenByPriority/ClearHiddenByPriority instead"), *GetName(), bNewHidden);
		return;
	}
	NEON_UE_LOG(this, LogNeonAICharacter, Log, TEXT("%s SetActorHiddenInGame -> %d, if not-engine call, please use SetHiddenByPriority/ClearHiddenByPriority instead"), *GetName(), bNewHidden);
	Super::SetActorHiddenInGame(bNewHidden);
}

void ANeonAICharacter::RefreshVisibilityByPriority()
{
	InitializeVisibilityStateIfNeeded();

	const bool bServerWantsHide = VisibilityRepData.HighestHiddenPriority != ENeonAIVisibilityPriority::Max;
	const bool bLocalWantsHide = FindHighestHiddenPriority() != ENeonAIVisibilityPriority::Max;

	const bool bShouldHide = bServerWantsHide || bLocalWantsHide;
	if (IsHidden() != bShouldHide)
	{
		NEON_UE_LOG(this, LogNeonAICharacter, Log, TEXT("%s RefreshVisibilityByPriority -> %s (ServerHide:%d LocalHide:%d ServerPriority:%d) Location(%s)"),
			*GetName(), bShouldHide ? TEXT("Hidden") : TEXT("Shown"), bServerWantsHide, bLocalWantsHide, static_cast<int32>(VisibilityRepData.HighestHiddenPriority), *GetActorLocation().ToCompactString());
		Super::SetActorHiddenInGame(bShouldHide);
	}
}

void ANeonAICharacter::OnRep_VisibilityRepData(const FNeonAIVisibilityRepData& PreviousData)
{
	NEON_UE_LOG(this, LogNeonAICharacter, Log, TEXT("%s OnRep_VisibilityRepData Prev:%d New:%d"), *GetName(),
		static_cast<int32>(PreviousData.HighestHiddenPriority), static_cast<int32>(VisibilityRepData.HighestHiddenPriority));

	if (!bPendingVisibilityRefresh)
	{
		bPendingVisibilityRefresh = true;
		ScheduleVisibilityRefresh();
	}
}

void ANeonAICharacter::ScheduleVisibilityRefresh()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimerForNextTick([this]()
		{
			bPendingVisibilityRefresh = false;
			RefreshVisibilityByPriority();
		});
	}
}

#pragma endregion

void ANeonAICharacter::SpawnDefaultController()
{
	if (GetController() != nullptr || GetNetMode() == NM_Client)
	{
		return;
	}
	
	// 配置对应标志项后，默认生成对应的控制器
	// 修改控制器生成策略为延迟方式，趁机读取设置AI控制器配置项
	if (AIControllerClass != nullptr)
	{
		FActorSpawnParameters SpawnInfo;
		SpawnInfo.Instigator = GetInstigator();
		SpawnInfo.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		SpawnInfo.OverrideLevel = GetLevel();
		SpawnInfo.ObjectFlags |= RF_Transient;	// We never want to save AI controllers into a map
		SpawnInfo.bDeferConstruction = true;
		AController* NewController = GetWorld()->SpawnActor<AController>(AIControllerClass, GetActorLocation(), GetActorRotation(), SpawnInfo);

		// 应用配置项
		if (AIConfigAsset)
		{
			if (ANeonAIController* NewNeonAIController = Cast<ANeonAIController>(NewController))
			{
				NewNeonAIController->SetAIControllerConfig(AIConfigAsset->ControllerConfig);
			}
		}
		
		NewController->FinishSpawning(GetActorTransform());
		if (NewController != nullptr)
		{
			// if successful will result in setting this->Controller 
			// as part of possession mechanics
			NewController->Possess(this);
		}
	}
}

void ANeonAICharacter::PostInitializeComponents()
{
	// 此时默认的Controller未生成
	// 尝试读取默认ControllerClass配置
	if (IsValid(AIConfigAsset))
	{
		if (IsValid(AIConfigAsset->ControllerClass))
		{
			AIControllerClass = AIConfigAsset->ControllerClass;
		}
	}
	
	Super::PostInitializeComponents();

	// 如果配置了ControllerClass及对应的标志项，此时Controller已经生成完成
}

void ANeonAICharacter::RefreshStartupGameplayAbilities()
{
	NEON_UE_LOG(this, LogNeonAICharacter, Log, TEXT("%s RefreshStartupGameplayAbilities"), *GetName());
	RemoveStartupGameplayAbilities();
	AddStartupGameplayAbilities();
}

bool ANeonAICharacter::IsAlive() const
{
	return Super::IsAlive() && !IsPoolObject();
}


UNeonAICharacterMovementComponent* ANeonAICharacter::GetAIMovementComponent() const
{
	return GetCharacterMovement<UNeonAICharacterMovementComponent>();
}

void ANeonAICharacter::AddStartupGameplayAbilities()
{
	if (GetLocalRole() == ROLE_Authority && !bAbilitiesInitialized)
	{
		bAbilitiesInitialized = true;
		if (AIAbilityConfig)
		{
			AIAbilityConfig->GiveToAbilitySystem(AbilitySystemComponent, &GrantedAbilityHandles);
		}

		if (HealthComponent)
			HealthComponent->InitializeWithAbilitySystem(AbilitySystemComponent);
	}
}

void ANeonAICharacter::RemoveStartupGameplayAbilities()
{
	if (GetLocalRole() == ROLE_Authority && bAbilitiesInitialized)
	{
		bAbilitiesInitialized = false;
		if (AIAbilityConfig)
		{
			AIAbilityConfig->RemoveFromAbilitySystem(AbilitySystemComponent, &GrantedAbilityHandles);
		}

		if (HealthComponent)
			HealthComponent->UninitializeFromAbilitySystem();
	}
}

void ANeonAICharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
#if ENABLE_VISUAL_LOG
	auto CapsuleComp = GetCapsuleComponent();
	auto MeshComp = GetMesh();
	if (CapsuleComp && MeshComp)
	{
		FColor Color = GetLocalRole() == ENetRole::ROLE_Authority ? FColor::Red : FColor::Green;
		FString Name = GetLocalRole() == ENetRole::ROLE_Authority ? FString("Server") : FString("Client");
		const FVector& CapPos = CapsuleComp->GetComponentLocation();
		const FRotator& CapRot = CapsuleComp->GetComponentRotation();
		float HalfHeight = CapsuleComp->GetScaledCapsuleHalfHeight();
		const FVector& Base = CapPos - HalfHeight * FVector::UpVector;
		const FVector PawnViewLocation = GetPawnViewLocation();

		UE_VLOG_CAPSULE(this, LogNeonAI, Log, Base, HalfHeight, CapsuleComp->GetScaledCapsuleRadius(), FQuat(CapRot), Color, TEXT("%s Capsule"), *Name);
		UE_VLOG_ARROW(this, LogNeonAI, Log, CapPos, CapPos + CapRot.Vector() * 200.0f, Color, TEXT("%s Capsule Rot"), *Name);
		UE_VLOG_ARROW(this, LogNeonAI, Log, MeshComp->GetComponentLocation() + FVector(0.0f, 0.0f, 50.0f), MeshComp->GetComponentLocation() + FVector(0.0f, 0.0f, 50.0f) + MeshComp->GetComponentRotation().Vector() * 200.0f, Color, TEXT("%s Mesh Rot"), *Name);
		UE_VLOG_SPHERE(this, LogNeonAI, Log, PawnViewLocation, 10.0f, FColor::Blue, TEXT("%s Pawn View Location"), *Name);
		if (AAIController* AIController = Cast<AAIController>(GetController()))
		{
			const FRotator& ControlRot = Controller->GetControlRotation();
			UE_VLOG_ARROW(this, LogNeonAI, Log, CapPos, CapPos + ControlRot.Vector() * 200.0f, FColor::Purple, TEXT("%s Control Rot"), *Name);
			const FVector FocalPoint = AIController->GetFocalPoint();
			if (FAISystem::IsValidLocation(FocalPoint))
			{
				UE_VLOG_ARROW(this, LogNeonAI, Log, PawnViewLocation, FocalPoint, FColor::Blue, TEXT("FocalPoint"));
			}
		}

		// 定义 lambda 函数
		auto PrintCollisionSettings = [this](UPrimitiveComponent* Component)
			{
				if (!Component) return;
				FString ComponentName = Component->GetName();

				// 获取碰撞响应设置
				FCollisionResponseContainer ResponseContainer =
					Component->GetCollisionResponseToChannels();

				NEON_UE_LOG(this, LogNeonAICharacter, Log, TEXT("---%s Role:%d, Comp %s Collision Object Type: %s"), 
					*GetName(), GetLocalRole(), *ComponentName, *UEnum::GetValueAsString(Component->GetCollisionObjectType()));

				// 打印对每个通道的响应
				for (int32 i = 0; i < (int32)ECollisionChannel::ECC_MAX; i++)
				{
					ECollisionChannel Channel = (ECollisionChannel)i;
					ECollisionResponse Response = ResponseContainer.GetResponse(Channel);
					NEON_UE_LOG(this, LogNeonAICharacter, Log, TEXT("Channel %s: Response %s"), *UEnum::GetValueAsString(Channel), *UEnum::GetValueAsString(Response));
				}
			};

		const bool bShouldDebug = CVarAICollisionDebug.GetValueOnGameThread();
		if (bShouldDebug)
		{
			PrintCollisionSettings(CapsuleComp);
			PrintCollisionSettings(MeshComp);

			// 获取物理资产
			UPhysicsAsset* PhysicsAsset = MeshComp->GetPhysicsAsset();
			if (PhysicsAsset)
			{
				// 打印物理体数量
				NEON_UE_LOG(this, LogNeonAICharacter, Log, TEXT("Number of Bodies: %d"), PhysicsAsset->SkeletalBodySetups.Num());

				// 遍历所有物理体
				for (USkeletalBodySetup* BodySetup : PhysicsAsset->SkeletalBodySetups)
				{
					if (BodySetup)
					{
						// 打印物理体名称
						NEON_UE_LOG(this, LogNeonAICharacter, Log, TEXT("Body Name: %s"), *BodySetup->BoneName.ToString());
						// 打印物理体的原始碰撞体数量
						NEON_UE_LOG(this, LogNeonAICharacter, Log, TEXT("Number of Convex Elements: %d"), BodySetup->AggGeom.ConvexElems.Num());
					}
				}
			}
		}
	}
	if (const auto CMC = Cast<UNeonAICharacterMovementComponent>(GetCharacterMovement()))
	{
		if (CMC->bUseVirtualRootMotion)
		{
			const FString InputDirString = StaticEnum<EInputDirection>()->GetNameStringByIndex(static_cast<int32>(CMC->InputDirection));
			UE_VLOG(this, LogNeonAI, Log, TEXT("NetMode: %d VMM InputDir: %s, VMM RotationModeTag: %s, Stance Tag: %s, Gait Tag: %s"), GetNetMode(), *InputDirString, *GetCurrentRotationModeGameplayTag().ToString(), *GetCurrentStanceGameplayTag().ToString(), *GetCurrentGaitGameplayTag().ToString());
		}
	}
#endif
	
	if (HasAuthority())
	{
		TickAIDebugLogging(DeltaTime);
		AbnormalStatusDetection(DeltaTime);
		DeathRecyclingCheck(DeltaTime);
	}
	
	// 调试位置绘制
	DrawDebugLocation();
	// 调试速度绘制
	DrawDebugVelocity();
	
	if (!CacheNetGUID.IsValid())
	{
		CacheNetGUID = UNeonHitCommon::GetActorNetGUID(this);
		if (CacheNetGUID.IsValid())
		{
			NEON_UE_LOG(this, LogNeonAICharacter, Log, TEXT("[DamageCalculation] %s GetNetworkGUID NetGUID:%s Role:%d"), *GetName(), *CacheNetGUID.ToString(), GetLocalRole());
		}
	}
}

bool ANeonAICharacter::IsClientOnlyTarget()
{
	//return !IsAlive();
	return IsClientOnlyObject;
}

void ANeonAICharacter::FaceRotation(FRotator NewControlRotation, float DeltaTime)
{
	if (UNeonAICharacterMovementComponent* VMMMovementComponent = GetAIMovementComponent())
	{
		// Lerp to the new rotation
		if (!VMMMovementComponent->bUseVirtualRootMotion && Controller)
		{
			// TODO: 移除该机制，禁用bUseControllerRotationYaw，使用CMC中的bUseControllerDesiredRotation作为替代
			if (bEnableProgramFollowControllerRotation)
			{
				FRotator DesiredRotation = Controller->GetDesiredRotation();
				FRotator CurrentRotation = GetActorRotation();
				if (!bUseControllerRotationRoll) DesiredRotation.Roll = CurrentRotation.Roll;
				if (!bUseControllerRotationPitch) DesiredRotation.Pitch = CurrentRotation.Pitch;
				if (!bUseControllerRotationYaw) DesiredRotation.Yaw = CurrentRotation.Yaw;
				FRotator RotationRate = VMMMovementComponent->RotationRate;
				FRotator NewRotation = FMath::RInterpTo(CurrentRotation, DesiredRotation, DeltaTime, RotationRate.Yaw);
				SetActorRotation(NewRotation);
			}
			return;
		}
	}

	Super::FaceRotation(NewControlRotation, DeltaTime);
}

void ANeonAICharacter::OnMovementModeChanged(EMovementMode PrevMovementMode, uint8 PreviousCustomMode)
{
	Super::OnMovementModeChanged(PrevMovementMode, PreviousCustomMode);

	if (GetCharacterMovement() && GetCharacterMovement()->IsFalling())
	{
		if (!EnableFallBelowGroundCheck)
		{
			LastFallingStartPosition = GetActorLocation();
			EnableFallBelowGroundCheck = true;
		}
	}
	else
	{
		EnableFallBelowGroundCheck = false;
	}
}

void ANeonAICharacter::SetGenericTeamId(const FGenericTeamId& NewTeamID)
{
	if (HasAuthority())
	{
		const FGenericTeamId OldTeamID = MyTeamID;

		MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, MyTeamID, this);
		MyTeamID = NewTeamID;
		ConditionalBroadcastTeamChanged(this, OldTeamID, NewTeamID);
	}
	else
	{
		NEON_UE_LOG(this, LogNeonAICharacter, Error, TEXT("Cannot set team for %s on non-authority"), *GetPathName(this));
	}
}

FGenericTeamId ANeonAICharacter::GetGenericTeamId() const
{
	return MyTeamID;
}

FOnLyraTeamIndexChangedDelegate* ANeonAICharacter::GetOnTeamIndexChangedDelegate()
{
	return &OnTeamChangedDelegate;
}

void ANeonAICharacter::OnRep_MyTeamID(FGenericTeamId OldTeamID)
{
	ConditionalBroadcastTeamChanged(this, OldTeamID, MyTeamID);
}

#pragma region [Death]

void ANeonAICharacter::OnDeathStarted(AActor*, float TimeLeft/* = 0.1f*/)
{
	if (bIsAlive)
	{
		CharacterPreDead();
		CharacterDead();
		DisableMovementAndCollision();
		
		// TODO: Controller也纳入ActorPooling管理
		{
			// 死亡时直接解绑角色与控制器之间的关系并销毁
			DetachFromControllerPendingDestroy();
		}
		
		StartDeathCountdown = true;
		DeathCountdownDuration = TimeLeft;
		MinimumDeathCountdownDuration = TimeLeft;
		DeathCountdownCount = 0.0f;

		if (GetLocalRole() == ROLE_SimulatedProxy)
		{// 客户端死亡时立即进入到ClientOnly对象
			IsClientOnlyObject = true;
		}

		if (IsDerivedFromMassEntity())
		{
			UMassSignalSubsystem* SignalSubsystem = GetWorld()->GetSubsystem<UMassSignalSubsystem>();
			check(SignalSubsystem);
			FMassEntityHandle MassEntity;
			if (GetMassEntity(MassEntity))
			{
				SignalSubsystem->SignalEntity(UE::NeonMassAI::CharacterDeadStartSignal, MassEntity);
			}
		}
		// 死亡时，客户端尝试清理掉创建的Entity，避免尸体占据Entity LOD名额
		else if (!HasAuthority())
		{
			if (MassAgentComponent)
			{
				MassAgentComponent->DestroyOwnedEntity();
			}
		}

#if ENABLE_VISUAL_LOG
		UE_VLOG(this, LogNeonAI, Log, TEXT("Character Dead start"));
#endif
		NEON_UE_LOG(this, LogNeonAICharacter, Log, TEXT("[DamageCalculation] %s OnDeathStarted Enter, StartDeathCountdown:%d, DeathCountdownDuration:%.2f"), *GetName(), StartDeathCountdown, DeathCountdownDuration);
	}
}

void ANeonAICharacter::OnDeathFinished(AActor*)
{
	// 清理溶解效果（如果存在）
	if (UHitReactionComponent* HitReactionComp = GetHitReactionComponent())
	{
		HitReactionComp->FinishDissolveEffect();
	}

	GetWorld()->GetTimerManager().SetTimerForNextTick(this, &ThisClass::DestroyDueToDeath);
#if ENABLE_VISUAL_LOG
	UE_VLOG(this, LogNeonAI, Log, TEXT("Character Dead end"));
#endif
	StartDeathCountdown = false;
	NEON_UE_LOG(this, LogNeonAICharacter, Log, TEXT("[DamageCalculation] %s OnDeathFinished Enter, StartDeathCountdown:%d"), *GetName(), StartDeathCountdown);
}

void ANeonAICharacter::DisableMovementAndCollision()
{
	if (UCapsuleComponent* CapsuleComp = GetCapsuleComponent())
	{
		CapsuleComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		CapsuleComp->SetCollisionResponseToAllChannels(ECR_Ignore);
	}

	if(UCharacterMovementComponent* MoveComp = CastChecked<UCharacterMovementComponent>(GetCharacterMovement()))
	{
		MoveComp->AvoidanceConsiderationRadius = 0;
		MoveComp->StopMovementImmediately();
		MoveComp->DisableMovement();
		MoveComp->SetAvoidanceEnabled(false);
		MoveComp->SetAvoidanceGroup(0); // 移出所有避障组
		MoveComp->SetComponentTickEnabled(false);
	}

	AAIController* AIController = Cast<AAIController>(Controller);
	if (AIController)
	{
		bBehaviorEnable = false;
		AIController->StopMovement();
		// UBehaviorTreeComponent stores the current behavior tree
		UBehaviorTreeComponent* BTComp = Cast<UBehaviorTreeComponent>(AIController->BrainComponent);
		if (BTComp)
		{
			BTComp->StopTree();
			BTComp->SetComponentTickEnabled(false);
		}
	}
}

void ANeonAICharacter::DestroyDueToDeath()
{
	K2_OnDeathFinished();
	UninitAndDestroy();
}

void ANeonAICharacter::UninitAndDestroy()
{
	if (IsDerivedFromMassEntity())
	{
		UMassSignalSubsystem* SignalSubsystem = GetWorld()->GetSubsystem<UMassSignalSubsystem>();
		check(SignalSubsystem);
		FMassEntityHandle MassEntity;
		if (GetMassEntity(MassEntity))
		{
			SignalSubsystem->SignalEntity(UE::NeonMassAI::CharacterDeadFinishSignal, MassEntity);
			return;
		}
	}
	
	if (IsManagedByPool())
	{
		if (HasAuthority())
		{
			if (UNeonActorPoolSubsystem::Get(this)->ReturnToPool(this))
			{
				return;
			}
			ensure(false);
		}
	}

	if (GetLocalRole() == ROLE_Authority)
	{
		//DetachFromControllerPendingDestroy();
		SetLifeSpan(0.1f);
	}

	SetHiddenByPriority(ENeonAIVisibilityPriority::Dead);
}

#pragma endregion

bool ANeonAICharacter::IsBehaviorEnable() const 
{
	return bBehaviorEnable;
}

void ANeonAICharacter::SetBehaviorEnable(bool Enable)
{
	NEON_UE_LOG(this, LogNeonAICharacter, Log, TEXT("[DamageCalculation] %s SetBehaviorEnable:%d IsAlive:%d"), *GetName(), Enable, bIsAlive);
	if (IsAlive())
	{
		bBehaviorEnable = Enable;
	}
}

void ANeonAICharacter::SetTerritoryID(const FGameplayTag& InTerritoryID)
{
	if (!InTerritoryID.IsValid())
	{
		return;
	}
	
	TerritoryID = InTerritoryID;
	
	if (UNeonAITerritorySubsystem* AITerritorySubsystem = UNeonAITerritorySubsystem::Get(this))
	{
		AITerritorySubsystem->RegisterTerritoryAffiliatedActorToSubsystem(TerritoryID, this);
	}
}

void ANeonAICharacter::InitOverloadCapability(const FGameplayTagContainer& InAffiliationTags)
{
	if (GetAbilitySystemComponent())
	{
		// 添加归属分类状态Tag
		GetAbilitySystemComponent()->AddLooseGameplayTags(InAffiliationTags);
		SetUseAffiliationTag(UNeonAIOverloadCapabilityLibrary::GetOverloadCapabilityConfigOfHighestPriority(this).AffiliationTag);
		
		if (const UNeonAIOverloadCapabilityInstance* CapabilityInstance = UNeonAIOverloadCapabilityLibrary::GetOverloadCapability(this))
		{
			// 启用重载能力
			CapabilityInstance->EnableOverloadCapability(this);
		}
	}
}

void ANeonAICharacter::SetUseAffiliationTag(const FGameplayTag& InAffiliationTag)
{
	if (!InAffiliationTag.IsValid())
	{
		return;
	}
	
	CurrentUseAffiliationTag = InAffiliationTag;
}

void ANeonAICharacter::CharacterPreDead()
{
	OnCharacterPreDeath.Broadcast(this);
}

void ANeonAICharacter::CharacterDead()
{
	if (AIStateManageComponent)
	{
		AIStateManageComponent->SwitchToLifeCycleState(ENeonAILifeCycleState::Dead);
	}
	Super::CharacterDead();
}

#pragma region [Dev临时逻辑，供策划开发原型使用]



#pragma endregion

#pragma region [Born]

void ANeonAICharacter::SetAIHandle(const FNeonAIHandle& InAIHandle)
{
	if (HasAuthority() && AIHandle != InAIHandle)
	{
		AIHandle = InAIHandle.IsValid() ? InAIHandle : FNeonAIHandle();
		MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, AIHandle, this);
	}
}

void ANeonAICharacter::SetSpawnType(ENeonAISpawnType InSpawnType)
{
	if (HasAuthority() && InSpawnType != SpawnType)
	{
		SpawnType = InSpawnType;
		MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, SpawnType, this);
	}
}

void ANeonAICharacter::SetSpawnedFromMass(bool bInSpawnedFromMass)
{
	if (HasAuthority() && bInSpawnedFromMass != bSpawnedFromMass)
	{
		bSpawnedFromMass = bInSpawnedFromMass;
		MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, bSpawnedFromMass, this);
	}
}

void ANeonAICharacter::OnBornStart()
{
	if (HasAuthority())
	{
		if (Controller)
		{
			Controller->SetIgnoreMoveInput(true);
		}

		if (AIStateManageComponent)
		{
			AIStateManageComponent->SwitchToLifeCycleState(ENeonAILifeCycleState::Born);
		}
		
		UAnimMontage* BornMontage = nullptr;
		FSpawnAnimPlaybackParams PlaybackParams;
		bHasChangeAnimTickOptionOnBorn = false;
		
		// ChooserTable-based spawn animation selection implementation (Priority 1)
		if (LoadedSpawnAnimationChooser != nullptr)
		{
			// 初始化PlaybackParams为默认值，CHT将负责填充所有参数
			PlaybackParams.Reset();
			
			// Build CHT filter parameters
			FSpawnAnimChooserFilterParameters FilterParams;
			FilterParams.Owner = this;
			// 1. Spawn Type 
			FilterParams.SpawnType = SpawnType;
			
			// Use ChooserTable for spawn animation selection with priority
			BornMontage = UNeonHitCommon::EvaluateSpawnAnimationChooser(LoadedSpawnAnimationChooser, FilterParams, PlaybackParams);
			
			// Evaluate 结束后返回PlayRate
			BornMontagePlayRate = PlaybackParams.PlayRate;
		}
		else
		{
			// Legacy mode - use existing BornMontageConfigs logic (Priority 2)
			
			int32 BornMontageIndex = INDEX_NONE;
			const int32 RandomStartIndex = FMath::RandRange(0, BornMontageConfigs.Num() - 1);
			for (int32 i = RandomStartIndex; i < BornMontageConfigs.Num() + RandomStartIndex; ++i)
			{
				const int32 RealIndex = i % BornMontageConfigs.Num();
				const auto& BornMontageConfig = BornMontageConfigs[RealIndex];
				const bool bGeneralMontage = BornMontageConfig.SupportedSpawnType.Contains(ENeonAISpawnType::Default);
				const bool bMatchSpawnType = BornMontageConfig.SupportedSpawnType.Contains(SpawnType);
				
				if (BornMontageConfig.Montage && (bGeneralMontage || bMatchSpawnType))
				{
					BornMontageIndex = RealIndex;
					break;
				}
			}
			
			if (BornMontageIndex != INDEX_NONE)
			{
				// Apply legacy configuration
				BornMontage = BornMontageConfigs[BornMontageIndex].Montage;
				PlaybackParams.PlayRate = BornMontagePlayRate;
				PlaybackParams.StartSectionName = NAME_None;
				PlaybackParams.bShouldRunOnServer = BornMontageConfigs[BornMontageIndex].bShouldRunOnServer;
				PlaybackParams.bTickPoseAndRefreshBones = BornMontageConfigs[BornMontageIndex].bTickPoseAndRefreshBones;
			}
		}
		
		// Validate animation selection result
		if (!BornMontage)
		{
			FString ErrorMsg = FString::Printf(TEXT("Character %s has no valid spawn animation, SpawnType: %s, HasChooser: %d"), 
				*GetName(),
				*StaticEnum<ENeonAISpawnType>()->GetNameStringByIndex(static_cast<int32>(SpawnType)),
				LoadedSpawnAnimationChooser != nullptr);
			NEON_UE_LOG(this, LogNeonAICharacter, Error, TEXT("ANeonAICharacter::OnBornStart, %s"), *ErrorMsg);
			GetWorld()->GetTimerManager().SetTimerForNextTick(FTimerDelegate::CreateUObject(this, &ANeonAICharacter::OnBornEnd));
		}
		else
		{
			// Play selected spawn animation with CHT or Legacy parameters
			BroadcastPlayAnimMontage(false, BornMontage, PlaybackParams.PlayRate, PlaybackParams.StartSectionName, PlaybackParams.bShouldRunOnServer);
			
			// Apply bone tick optimization if needed
			USkeletalMeshComponent* CurrentMeshComp = GetMesh();
			if (PlaybackParams.bShouldRunOnServer && PlaybackParams.bTickPoseAndRefreshBones && CurrentMeshComp != nullptr)
			{
				bHasChangeAnimTickOptionOnBorn = true;
				CachedVisibilityBasedAnimTickOption = CurrentMeshComp->VisibilityBasedAnimTickOption;
				CurrentMeshComp->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
			}
			
			// Set up animation end callback
			UAnimInstance* AnimInstance = CurrentMeshComp ? CurrentMeshComp->GetAnimInstance() : nullptr;
			if (AnimInstance != nullptr && AnimInstance->Montage_IsPlaying(BornMontage))
			{
				OnBornMontageEndDelegate.BindUObject(this, &ANeonAICharacter::OnBornMontageEnd);
				AnimInstance->Montage_SetEndDelegate(OnBornMontageEndDelegate, BornMontage);
			}
			else
			{
				float MontageLength = BornMontage->CalculateSequenceLength();
				float MontageRateScale = BornMontage->RateScale;
				float MontageBlendOutTime = BornMontage->BlendOut.GetBlendTime();
				float MontageEffectiveLength = FMath::Clamp(MontageLength - MontageBlendOutTime, 0.0f, MontageLength);
				MontageEffectiveLength = MontageRateScale > 0.f ? MontageEffectiveLength / MontageRateScale : MontageEffectiveLength;
				
				FTimerHandle BornMontageTimerHandle;
				GetWorld()->GetTimerManager().SetTimer(BornMontageTimerHandle, this, &ANeonAICharacter::OnBornEnd, MontageEffectiveLength, false);
				NEON_UE_LOG(this, LogNeonAICharacter, Log, TEXT("Character %s has no AnimInstance or Montage %s not playing, Length %f, RateScale %f, BlendOutTime %f, EffectiveLength %f"), *GetName(), *BornMontage->GetName(), MontageLength, MontageRateScale, MontageBlendOutTime, MontageEffectiveLength);
			}
		}
	}
	HideSelfForUnderGroundBornMontageBegin();
}

void ANeonAICharacter::OnBornMontageEnd(UAnimMontage* Montage, bool bInterrupted)
{
	OnBornEnd();
}

void ANeonAICharacter::OnBornEnd()
{
	// 出生结束前已经死亡，跳过逻辑
	if (!IsAlive() || !HasAuthority())
	{
		return;
	}
	
	if (AIStateManageComponent)
	{
		AIStateManageComponent->SwitchToLifeCycleState(ENeonAILifeCycleState::Alive);
	}
	
	SetBehaviorEnable(true);
	if (AAIController* AIController = Cast<AAIController>(GetController()))
	{
		if (UBlackboardComponent* BBComponent = AIController->GetBlackboardComponent())
		{
			BBComponent->SetValueAsVector(TEXT("StartLocation"), GetActorLocation());
		}
		AIController->SetIgnoreMoveInput(false);
	}
	USkeletalMeshComponent* CurrentMeshComp = GetMesh();
	if (bHasChangeAnimTickOptionOnBorn && CurrentMeshComp != nullptr)
	{
		CurrentMeshComp->VisibilityBasedAnimTickOption = CachedVisibilityBasedAnimTickOption;
	}
}

UAnimMontage* ANeonAICharacter::GetSuitableJumpMontage()
{
	return JumpMontage.LoadSynchronous();
}

bool ANeonAICharacter::HasShowSelfTimer() const
{
	if (UWorld* World = GetWorld())
	{
		return HideSelfEndTimerHandle.IsValid() && World->GetTimerManager().IsTimerActive(HideSelfEndTimerHandle);
	}
	return false;
}

void ANeonAICharacter::HideSelfForUnderGroundBornMontageBegin()
{
	if (UWorld* World = GetWorld())
	{
		SetHiddenByPriority(ENeonAIVisibilityPriority::Anim);
		World->GetTimerManager().SetTimer(HideSelfEndTimerHandle, this, &ANeonAICharacter::HideSelfForUnderGroundBornMontageEnd, HiddenDelayToDisplayTime, false);
		// World->GetTimerManager().SetTimerForNextTick(this, &ANeonAICharacter::HideSelfForUnderGroundBornMontageEnd);
	}
}

void ANeonAICharacter::HideSelfForUnderGroundBornMontageEnd()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}
	
	if (HideSelfEndTimerHandle.IsValid())
	{
		World->GetTimerManager().ClearTimer(HideSelfEndTimerHandle);
		HideSelfEndTimerHandle.Invalidate();
	}
	
	// 强制刷新骨骼位置
	if (USkeletalMeshComponent* SkeletalMeshComponent = GetMesh())
	{
		SkeletalMeshComponent->TickPose(0.f, false);
		SkeletalMeshComponent->RefreshBoneTransforms();
	}
	ClearHiddenByPriority(ENeonAIVisibilityPriority::Anim);
}

#pragma endregion

void ANeonAICharacter::BroadcastPlayAnimMontage_Reliable_Implementation(bool bStop, UAnimMontage* Montage,
                                                                        float InPlayRate, FName StartSectionName, bool bServerInclude)
{
	if (Montage)
	{
		NEON_UE_LOG(this, LogNeonAICharacter, Log, TEXT("%s BroadcastPlayAnimMontage_Reliable, Montage: %s, bStop: %d"), *GetName(), *Montage->GetName(), bStop);
		if (GetNetMode() == NM_DedicatedServer && !bServerInclude)
		{
			return;
		}
		if (bStop)
		{
			StopAnimMontage(Montage);
		}
		else
		{
			PlayAnimMontage(Montage, InPlayRate, StartSectionName);
		}
	}
}

void ANeonAICharacter::BroadcastPlayAnimMontage_Implementation(bool bStop, UAnimMontage* Montage, float InPlayRate,
                                                               FName StartSectionName, bool bServerInclude)
{
	if (Montage)
	{
		NEON_UE_LOG(this, LogNeonAICharacter, Log, TEXT("%s BroadcastPlayAnimMontage, Montage: %s, bStop: %d"), *GetName(), *Montage->GetName(), bStop);
		if (GetNetMode() == NM_DedicatedServer && !bServerInclude)
		{
			return;
		}
		if (bStop)
		{
			StopAnimMontage(Montage);
		}
		else
		{
			PlayAnimMontage(Montage, InPlayRate, StartSectionName);
		}
	}
}

#pragma region [Config]

void ANeonAICharacter::SetAIConfigAsset(const UNeonAIConfigAsset* InAIConfigAsset)
{
	// 生成后初始化设置配置资产
	if (HasAuthority() && InAIConfigAsset)
	{
		// 资产替换
		if (InAIConfigAsset != AIConfigAsset)
		{
			NEON_UE_LOG(this, LogNeonAICharacter, Log, TEXT("%hs, %s SetAIConfigAsset, new: %s, old: %s"), __FUNCTION__, *GetDebugName(this), *GetNameSafe(InAIConfigAsset), *GetNameSafe(AIConfigAsset));
			if (IsValid(InAIConfigAsset->CharacterClass) && !GetClass()->IsChildOf(InAIConfigAsset->CharacterClass))
			{
				NEON_UE_LOG(this, LogNeonAICharacter, Error, TEXT("%s, ConfigAsset CharacterClass %s does not match PawnClass %s"), *GetDebugName(this), *GetNameSafe(InAIConfigAsset->CharacterClass), *GetClass()->GetName());
				ensureAlwaysMsgf(false, TEXT("SetAIConfigAsset failed: CharacterClass mismatch"));
				return;
			}
			
			AIConfigAsset = InAIConfigAsset;
			if (!CVarNeonAIUseConfigSyncData.GetValueOnGameThread())
			{
				MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, AIConfigAsset, this);
			}

			ProcessAIConfigAsset();
		}
		
		// 判断是否要手动创建Controller
		if (!GetController())
		{
			// 已经初始化完成，不再会经过Pawn初始化时的SpawnDefaultController判断
			if (IsActorInitialized() &&
				// 判断是否设置为自动获取控制器
				AutoPossessPlayer == EAutoReceiveInput::Disabled &&
				AutoPossessAI >= EAutoPossessAI::Spawned)
			{
				SpawnDefaultController();
			}
			else
			{
				// Controller无效，等待默认Controller创建时机
			}
		}
	}
}

void ANeonAICharacter::ProcessAIConfigAsset(bool bForce)
{
	if (AIConfigAsset)
	{
		NEON_UE_LOG(this, LogNeonAICharacter, Log, TEXT("%hs, %s ProcessAIConfigAsset, config: %s, bForce: %d"), __FUNCTION__, *GetDebugName(this), *AIConfigAsset->GetConfig().GetDebugString(), bForce);
		if (IsValid(AIConfigAsset->CharacterClass) && !GetClass()->IsChildOf(AIConfigAsset->CharacterClass))
		{
			NEON_UE_LOG(this, LogNeonAICharacter, Error, TEXT("%s, ConfigAsset CharacterClass %s does not match PawnClass %s"), *GetDebugName(this), *GetNameSafe(AIConfigAsset->CharacterClass), *GetClass()->GetName());
			ensureAlwaysMsgf(false, TEXT("SetAIConfigAsset failed: CharacterClass mismatch"));
			return;
		}
		
		SetAICharacterConfig(AIConfigAsset->GetConfig(), bForce);

		if (IsValid(AIConfigAsset->ControllerClass))
		{
			// 设置控制器类型
			AIControllerClass = AIConfigAsset->ControllerClass;
					
			// Controller可能存在，判断有效性
			if (Controller && !Controller->IsA(AIConfigAsset->ControllerClass))
			{
				NEON_UE_LOG(this, LogNeonAICharacter, Log, TEXT("%s, Recycle Old Controller: %s, SpawnDefaultController, ControllerClass: %s"), *GetDebugName(this), *GetNameSafe(Controller), *GetNameSafe(AIControllerClass));
				DetachFromControllerPendingDestroy();
				SpawnDefaultController();
			}
		}

		// 保底再次设置控制器配置资产
		if (ANeonAIController* AIController = Cast<ANeonAIController>(Controller))
		{
			FNeonAIConfig ControllerConfigWithOverrides = AIConfigAsset->ControllerConfig;
			for (TObjectPtr<UNeonAIPrimaryDataAsset> OverrideConfigAsset : RuntimeOverrideControllerConfigs)
			{
				if (OverrideConfigAsset)
				{
					ControllerConfigWithOverrides.AddConfigDataAsset(OverrideConfigAsset, true, true);
				}
			}
			AIController->SetAIControllerConfig(ControllerConfigWithOverrides, bForce);
		}
	}
}

void ANeonAICharacter::ProcessAICharacterConfig()
{
	NEON_UE_LOG(this, LogNeonAICharacter, Log, TEXT("%s ProcessAICharacterConfig, config: %s"), *GetDebugName(this), *AICharacterConfig.GetDebugString());
	const bool bUseSyncDataCVar = CVarNeonAIUseConfigSyncData.GetValueOnGameThread();
	bool bHasSyncedData = !LocalConfigSyncData.ConfigDataAssets.IsEmpty() || !LocalConfigSyncData.OverrideConfigDataAssets.IsEmpty();

	// 如果存在运行时覆盖，强制构建同步数据，确保客户端可见
	if (HasAuthority() && (bUseSyncDataCVar || !RuntimeOverrideCharacterConfigs.IsEmpty()))
	{
		// 服务器展开配置后同步到客户端
		BuildConfigSyncData(ReplicatedConfigSyncData);
		LocalConfigSyncData = ReplicatedConfigSyncData;
		MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, ReplicatedConfigSyncData, this);
		bHasSyncedData = true;
	}

	if (bUseSyncDataCVar || bHasSyncedData)
	{
		if (!LocalConfigSyncData.ConfigDataAssets.IsEmpty())
		{
			ApplyConfigList(LocalConfigSyncData.ConfigDataAssets);
		}
		// 覆盖列表在基底之后应用
		if (!LocalConfigSyncData.OverrideConfigDataAssets.IsEmpty())
		{
			ApplyConfigList(LocalConfigSyncData.OverrideConfigDataAssets);
		}
	}
	else
	{
		TArray<UNeonAIPrimaryDataAsset*> CombinedDataAssets;
		AICharacterConfig.GetCombinedConfigs(CombinedDataAssets);
		CombinedDataAssets.Append(RuntimeOverrideCharacterConfigs);
		ApplyConfigList(CombinedDataAssets);
	}
	
	// 初始化替换受击配置
	if (AIConfigAsset && HitReactionComponent)
	{
		const bool bUseRuntimeReset = CVarNeonAIHitReactionResetOnConfig.GetValueOnGameThread();
		if (!HasActorBegunPlay())
		{
			// 初始化阶段直接设置受击配置
			HitReactionComponent->SetHitReactionData(AIConfigAsset->HitReactionConfig);
		}
		else if (bUseRuntimeReset && AIConfigAsset->HitReactionConfig)
		{
			// 仅在控制台显式开启时，运行时重置受击配置（实验功能）
			HitReactionComponent->ResetHitReactionData(AIConfigAsset->HitReactionConfig);
		}
	}
}

void ANeonAICharacter::SetAILevel(int32 InLevel)
{
	if (HasAuthority())
	{
		AILevel = InLevel;
		MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, AILevel, this);
	}
}

float ANeonAICharacter::GetLevelModifierHealthMultiplier()
{
	if (UNeonAISpawnSubsystem* SpawnSubsystem = GetWorld()->GetSubsystem<UNeonAISpawnSubsystem>())
	{
		return SpawnSubsystem->GetLevelModifierHealthMultiplier(AILevel);
	}
	return 1.f;
}

void ANeonAICharacter::ApplyAIAbilityConfig(const UNeonAIAbilityConfigAsset* InAIAbilityConfig)
{
	// 仅DS端应用
	if (HasAuthority() && InAIAbilityConfig && InAIAbilityConfig != AIAbilityConfig)
	{
		AIAbilityConfig = InAIAbilityConfig;
		
		RefreshStartupGameplayAbilities();
	}
}

void ANeonAICharacter::ApplyAIPawnData(UNeonAIPawnData* InPawnData)
{
	// 双端应用
	if (InPawnData)
	{
		PawnData = InPawnData;
		BornMontageConfigs = InPawnData->BornMontages;
		BornMontagePlayRate = InPawnData->BornMontagePlayRate;
		LoadedSpawnAnimationChooser = InPawnData->SpawnAnimationChooser;  // 加载出生动画选择表
		
		if (HasAuthority() && MyTeamID != InPawnData->TeamID)
		{
			SetGenericTeamId(InPawnData->TeamID);
		}
		InjuredToDeathCondition = InPawnData->InjuredToDeathCondition;
		if (!InPawnData->InjuredAnimTransitions.IsEmpty())
		{
			InjuredAnimFlags = InPawnData->InjuredAnimTransitions;
		}
		MonsterSizeType = InPawnData->MonsterSizeType;
		// 按体型区分权限优先级
		Execute_SetSquadMemberAuthorityPriority(this, static_cast<int32>(MonsterSizeType));
		JumpMontage = InPawnData->JumpMontageAsset;

		// View
		BaseEyeHeight = InPawnData->BaseEyeHeight;
	}
}

void ANeonAICharacter::SetRuntimeOverrideConfigAssets(
	const TArray<TObjectPtr<UNeonAIPrimaryDataAsset>>& InOverrideConfigAssets)
{
	if (HasAuthority())
	{
		// 配置项根据角色与控制器分组应用
		const UNeonAISettings& AISettings = UNeonAISettings::Get();
		
		RuntimeOverrideCharacterConfigs.Empty();
		RuntimeOverrideControllerConfigs.Empty();

		for (TObjectPtr<UNeonAIPrimaryDataAsset> OverrideConfigAsset : InOverrideConfigAssets)
		{
			if (!IsValid(OverrideConfigAsset))
			{
				continue;
			}

			if (AISettings.EditorCharacterSupportConfigClasses.Contains(OverrideConfigAsset->GetClass()))
			{
				RuntimeOverrideCharacterConfigs.Add(OverrideConfigAsset);
			}
			else if (AISettings.EditorControllerSupportConfigClasses.Contains(OverrideConfigAsset->GetClass()))
			{
				RuntimeOverrideControllerConfigs.Add(OverrideConfigAsset);
			}
		}
		
		for (const TObjectPtr<UNeonAIPrimaryDataAsset>& OverrideConfigAsset : RuntimeOverrideCharacterConfigs)
		{
			NEON_UE_LOG(this, LogNeonAICharacter, Log, TEXT("%s, runtime override character asset: %s"), *GetDebugName(this), *GetNameSafe(OverrideConfigAsset));
		}

		for (const TObjectPtr<UNeonAIPrimaryDataAsset>& OverrideConfigAsset : RuntimeOverrideControllerConfigs)
		{
			NEON_UE_LOG(this, LogNeonAICharacter, Log, TEXT("%s, runtime override controller asset: %s"), *GetDebugName(this), *GetNameSafe(OverrideConfigAsset));
		}

		if (!RuntimeOverrideControllerConfigs.IsEmpty() || !RuntimeOverrideCharacterConfigs.IsEmpty())
		{
			ProcessAIConfigAsset(true);
		}
	}
}

#if WITH_EDITOR

void ANeonAICharacter::LinkAIConfigAsset(const UNeonAIConfigAsset* InAIConfigAsset)
{
	if (IsTemplate())
	{
		AIConfigAsset = InAIConfigAsset;
		NEON_UE_LOG(this, LogNeonAICharacter, Log, TEXT("%s, LinkAIConfigAsset, new asset: %s"), *GetDebugName(this), *GetNameSafe(AIConfigAsset));
	}
}

#endif

void ANeonAICharacter::SetAICharacterConfig(const FNeonAIConfig& InAIConfig, bool bForce)
{
	if (InAIConfig != AICharacterConfig || bForce)
	{
		NEON_UE_LOG(this, LogNeonAICharacter, Log, TEXT("%s, SetAICharacterConfig, new config: %s, net mode: %d, bForce: %d"), *GetNameSafe(this), *AICharacterConfig.GetDebugString(), GetNetMode(), bForce);
		AICharacterConfig = InAIConfig;
		// 设置配置项，如果AI已经运行，需要手动刷新一次配置信息
		if (HasActorBegunPlay())
		{
			ProcessAICharacterConfig();
		}
	}
}

void ANeonAICharacter::OnRep_AICharacterConfigAsset(const UNeonAIConfigAsset* OldAsset)
{
	NEON_UE_LOG(this, LogNeonAICharacter, Log, TEXT("%s, OnRep_AICharacterConfigAsset, new asset: %s, old asset: %s"), *GetNameSafe(this), *GetNameSafe(AIConfigAsset), *GetNameSafe(OldAsset));
	if (IsValid(AIConfigAsset))
	{
		SetAICharacterConfig(AIConfigAsset->GetConfig());
	}
}

void ANeonAICharacter::OnRep_AIConfigSyncData()
{
	// 客户端收到同步子配置列表后应用
	LocalConfigSyncData = ReplicatedConfigSyncData;
	ProcessAICharacterConfig();
}

const UNeonAIPrimaryDataAsset* ANeonAICharacter::GetAIPrimaryDataAssetByClass(
	TSubclassOf<UNeonAIPrimaryDataAsset> InPrimaryDataAssetClass) const
{
	return AICharacterConfig.GetPrimaryDataAssetByClass(InPrimaryDataAssetClass);
}

void ANeonAICharacter::SetAITag(const FGameplayTag& InAITag)
{
	if (HasAuthority())
	{
		AITag = InAITag;
		MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, AITag, this);
	}
}

void ANeonAICharacter::SetTypeID(int32 InTypeID)
{
	if (HasAuthority() && TypeID != InTypeID)
	{
		TypeID = InTypeID;
		MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, TypeID, this);
	}
}

void ANeonAICharacter::ApplyConfigList(const TArray<UNeonAIPrimaryDataAsset*>& ConfigList)
{
	for (UNeonAIPrimaryDataAsset* DataAsset : ConfigList)
	{
		if (DataAsset)
		{
			DataAsset->ApplyConfig(this);
		}
	}
}

void ANeonAICharacter::BuildConfigSyncData(FNeonAIConfigSyncData& OutSyncData) const
{
	OutSyncData.Reset();
	TArray<UNeonAIPrimaryDataAsset*> CombinedDataAssets;
	AICharacterConfig.GetCombinedConfigs(CombinedDataAssets);
	for (UNeonAIPrimaryDataAsset* DataAsset : CombinedDataAssets)
	{
		OutSyncData.ConfigDataAssets.Add(DataAsset);
	}

	// 动态覆盖列表（由角色运行时设置）
	OutSyncData.OverrideConfigDataAssets = RuntimeOverrideCharacterConfigs;

	OutSyncData.SyncedAITag = AITag;
	OutSyncData.SyncedTypeID = TypeID;
}

#pragma endregion 

#pragma region [Movement]

FVector ANeonAICharacter::GetPawnViewLocation() const
{
	//@FZJ:因为control rotation会根据这个方法计算旋转，影响移动和转身，建议大怪的视觉感知定制化一个新的方法。
	/*const FVector CharacterViewLocation = GetAICharacterViewLocation();
	if (FAISystem::IsValidLocation(CharacterViewLocation))
	{
		return CharacterViewLocation;
	}*/
	return Super::GetPawnViewLocation();
}

void ANeonAICharacter::RecalculateBaseEyeHeight()
{
	if (IsValid(PawnData))
	{
		BaseEyeHeight = PawnData->BaseEyeHeight;
	}
	else
	{
		Super::RecalculateBaseEyeHeight();
	}
}

void ANeonAICharacter::LaunchCharacter(FVector LaunchVelocity, bool bXYOverride, bool bZOverride)
{
	if (UNeonAICharacterMovementComponent* VMMMovementComponent = GetAIMovementComponent())
	{
		if (VMMMovementComponent->bUseVirtualRootMotion)
		{
			VMMMovementComponent->StopMovement();
			OnJumped_Implementation();
		}
	}
	Super::LaunchCharacter(LaunchVelocity, bXYOverride, bZOverride);
}

FVector ANeonAICharacter::GetCurrentPathDestination() const
{
	if (AAIController* AIController = Cast<AAIController>(GetController()))
	{
		if (AIController->GetPathFollowingComponent())
		{
			return AIController->GetPathFollowingComponent()->GetPathDestination();
		}
	}
	return FVector::ZeroVector;
}

FVector ANeonAICharacter::GetCurrentPathTargetLocation() const
{
	if (AAIController* AIController = Cast<AAIController>(GetController()))
	{
		if (AIController->GetPathFollowingComponent())
		{
			return AIController->GetPathFollowingComponent()->GetCurrentTargetLocation();
		}
	}
	return FVector::ZeroVector;
}
void ANeonAICharacter::SetGameplayFocalPoint(const FVector& NewGameplayFocalPoint)
{
	if (HasAuthority())
	{
		if (FocalGameplayPoint != NewGameplayFocalPoint)
		{
			FocalGameplayPoint = NewGameplayFocalPoint;
			MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, FocalGameplayPoint, this);

			UpdateRotationModeTag();
		}
	}
}

void ANeonAICharacter::SetSmoothYawDiff(const float NewSmoothYawDiff)
{
	if (HasAuthority())
	{
		SmoothYawDiff = NewSmoothYawDiff;
		MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, SmoothYawDiff, this);
	}
}

float ANeonAICharacter::GetSmoothYawDiff() const
{
	return bOverrideSmoothDiff ? CustomSmoothYawDiff : SmoothYawDiff;
}

void ANeonAICharacter::SetCustomSmoothYawDiff(const float NewCustomSmoothYawDiff)
{
	if (HasAuthority())
	{
		CustomSmoothYawDiff = NewCustomSmoothYawDiff;
		MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, CustomSmoothYawDiff, this);
		bOverrideSmoothDiff = CustomSmoothYawDiff != 0.f;
		MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, bOverrideSmoothDiff, this);
	}
}

void ANeonAICharacter::SetLookAtTag(const FGameplayTag& InLookAtTag)
{
	if (InLookAtTag.IsValid())
	{
		LookAtTag = InLookAtTag;
		NEON_UE_LOG(this, LogNeonAICharacter, Verbose, TEXT("%s, SetLookAtTag - %s"), *GetName(), *LookAtTag.ToString());
	}
}

void ANeonAICharacter::SetLookAtTagEnable(bool EnableLookAt)
{
	FGameplayTag LookAtGameplayTag;
	if (EnableLookAt)
	{
		LookAtGameplayTag = FGameplayTag::RequestGameplayTag(TEXT("AnimTag.Ability.EnableLookAt"), false);
	}
	else
	{
		LookAtGameplayTag = FGameplayTag::RequestGameplayTag(TEXT("AnimTag.Ability.DisableLookAt"), false);
	}
	if (LookAtGameplayTag.IsValid())
	{
		this->SetLookAtTag(LookAtGameplayTag);
	}
	else
	{
		UE_VLOG_UELOG(this, LogNeonAI, Verbose, TEXT("LookAtGameplayTag 无效"));
	}
}

void ANeonAICharacter::SetGameplayFocusActor(AActor* NewFocusActor)
{
	if (HasAuthority())
	{
		if (FocusGameplayActor != NewFocusActor)
		{
			FocusGameplayActor = NewFocusActor;
			MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, FocusGameplayActor, this);
			
			UpdateRotationModeTag();
		}
	}
}

void ANeonAICharacter::OnRep_ReplicateMovement()
{
	Super::OnRep_ReplicateMovement();

	// TODO: VMM下停止移动同步后，尝试在客户端立即调用类似StopMovement的接口，非VMM等待摩擦力作用自然停止
	// AI移动被停止后，清空移动组件中的速度，避免动画表现异常
	if (UCharacterMovementComponent* MovementComponent = GetCharacterMovement())
	{
		if (!IsReplicatingMovement())
		{
			MovementComponent->Velocity = FVector::ZeroVector;
		}
	}
}

void ANeonAICharacter::OnRep_FocusGameplayActor(TWeakObjectPtr<AActor> LastFocusActor)
{
	//UpdateGameplayFocusRotationMode();
}

void ANeonAICharacter::OnRep_FocalGameplayPoint(const FVector& LastFocusPoint)
{
	//UpdateGameplayFocusRotationMode();
}

#pragma endregion

#pragma region [Anim]

FNeonAIAnimMontageChooserFilterParams ANeonAICharacter::MakeAnimMontageChooserFilterParams()
{
	FNeonAIAnimMontageChooserFilterParams FilterParams;
	FilterParams.Owner = this;
	FilterParams.CharacterRotationMode = GetCurrentRotationModeGameplayTag();
	FilterParams.CharacterGait = GetCurrentGaitGameplayTag();
	FilterParams.CharacterStance = GetCurrentStanceGameplayTag();
	FilterParams.SpawnType = GetSpawnType();
	FilterParams.CharacterLimbInjuredFlags = GetInjuredFlags();
	return FilterParams;
}

#pragma endregion

#pragma region [VMM]


void ANeonAICharacter::SetDefaultGaitGameplayTag(const FGameplayTag& GaitGameplayTag)
{
	if (GaitGameplayTag.IsValid())
	{
		DefaultGaitGameplayTag = GaitGameplayTag;
		NEON_UE_LOG(this, LogNeonAICharacter, Verbose, TEXT("%s, SetDefaultGaitGameplayTag - %s"), *GetName(), *GaitGameplayTag.ToString());
	}
}

void ANeonAICharacter::SetDefaultStanceGameplayTag(const FGameplayTag& StanceGameplayTag)
{
	if (StanceGameplayTag.IsValid())
	{
		DefaultStanceGameplayTag = StanceGameplayTag;
		NEON_UE_LOG(this, LogNeonAICharacter, Verbose, TEXT("%s, SetDefaultStanceGameplayTag - %s"), *GetName(), *StanceGameplayTag.ToString());
	}
}

bool ANeonAICharacter::SetRotationMode4GameplayTag(const FGameplayTag& RotationModeGameplayTag)
{
	bool bHasChanged = Super::SetRotationMode4GameplayTag(RotationModeGameplayTag);
	if (!bHasChanged)
	{
		return false;
	}
	const AAIController* AIController = Cast<AAIController>(Controller);
	UNeonAICharacterMovementComponent* VMMCMC = GetAIMovementComponent();
	if (!AIController || !VMMCMC)
	{
		return bHasChanged;
	}

	const bool bHasValidFocalPoint = FAISystem::IsValidLocation(AIController->GetFocalPoint());
	static const FGameplayTag PivotalTag = UNeonAIAnimSettings::GetRotationModeTagPivotal();

	/*if (RotationModeGameplayTag.IsValid() && RotationModeGameplayTag == PivotalTag && bHasValidFocalPoint)
	{
		if (VMMCMC->HasPlayerInput()) VMMCMC->StartMovement(EInputDirection::Forward);
	}*/
	
	return bHasChanged;
}

void ANeonAICharacter::OnTimer0_001()
{
	// ZLF10003-begin:
	
	bGaitGameplayTagChanged = false;
	bRotationModeGameplayTagChanged = false;
	bStanceGameplayTagChanged = false;

	{
		// 在同一帧内多次调用,
		// 比如步态由Run->Sprint->Run, 这个时候bGaitGameplayTagDirty = true;
		// 但是期望的步态和当前的步态是一致的, 步态并没有改变
		if (bGaitGameplayTagDirty && CurrentGaitGameplayTag != DesiredGaitGameplayTag)
		{
			bGaitGameplayTagChanged = true;
		}

		if (bRotationModeGameplayTagDirty && CurrentRotationModeGameplayTag != DesiredRotationModeGameplayTag)
		{
			bRotationModeGameplayTagChanged = true;
		}

		if (bStanceGameplayTagDirty && CurrentStanceGameplayTag != DesiredStanceGameplayTag)
		{
			bStanceGameplayTagChanged = true;
		}
	}
	
	{
		// 同帧改变多个状态, VMM只希望有对应的改变通知
		if (bGaitGameplayTagChanged && bRotationModeGameplayTagChanged)
		{
			bSkipVMMGaitChanged = true;
		}

		if (bGaitGameplayTagChanged && bStanceGameplayTagChanged)
		{
			bSkipVMMGaitChanged = true;
		}

		if (bRotationModeGameplayTagChanged && bStanceGameplayTagChanged)
		{
			bSkipVMMRotationModeChanged = true;
		}
	}
	

	if (bGaitGameplayTagChanged)
	{
		bGaitGameplayTagDirty = false;
		OnGaitGameplayTagChanged(DesiredGaitGameplayTag);
	}

	if (bRotationModeGameplayTagChanged)
	{
		bRotationModeGameplayTagDirty = false;
		OnRotationModeChanged(DesiredRotationModeGameplayTag);
	}

	if (bStanceGameplayTagChanged)
	{
		bStanceGameplayTagDirty = false;
		OnStanceGameplayTagChanged(DesiredStanceGameplayTag);
	}

	bRotationModeGameplayTagDirty = false;
	bGaitGameplayTagDirty = false;
	bStanceGameplayTagDirty = false;

	bSkipVMMGaitChanged = false;
	bSkipVMMRotationModeChanged = false;
	// ZLF10003-end

	if (bLocomotionLogDebug)
	{
		NEON_UE_LOG(this, LogNeonAICharacter, Log, TEXT("OnTimer0_001->2 GFrameCounter:%lld ->OnRotationModeChanged->GaitMode-->LastGaitGameplayTag:%s, CurrentGaitGameplayTag:%s, DesiredGaitGameplayTag:%s"
			"RotationMode-->LastRotationModeGameplayTag:%s, CurrentRotationModeGameplayTag:%s, DesiredRotationModeGameplayTag:%s"
			"Stance-->LastStanceGameplayTag:%s, CurrentStanceGameplayTag:%s, DesiredStanceGameplayTag:%s"
		),
			GFrameCounter,
			*LastGaitGameplayTag.ToString(), *CurrentGaitGameplayTag.ToString(), *DesiredGaitGameplayTag.ToString(),
			*LastRotationModeGameplayTag.ToString(), *CurrentRotationModeGameplayTag.ToString(), *DesiredRotationModeGameplayTag.ToString(),
			*LastStanceGameplayTag.ToString(), *CurrentStanceGameplayTag.ToString(), *DesiredStanceGameplayTag.ToString()
		);
	}
}

TArray<FGameplayTag> ANeonAICharacter::GetRotationModeGameplayTags()
{
	TArray<FGameplayTag> RotationModeTags;
	RotationModeTags.Add(UNeonAIAnimSettings::GetRotationModeTagPivotal());
	RotationModeTags.Add(UNeonAIAnimSettings::GetRotationModeTagTargeted());
	
	if (RotationModeTags.IsEmpty())
	{
		NEON_UE_LOG(this, LogNeonAICharacter, Warning, TEXT("ANeonAICharacter::GetRotationModeGameplayTags - 未获取到任何有效的旋转模式标签"));
	}
	
	return RotationModeTags;
}

TArray<FGameplayTag> ANeonAICharacter::GetGaitGameplayTags()
{
	TArray<FGameplayTag> RotationModeTags;
	RotationModeTags.Add(UNeonAIAnimSettings::GetGaitTagWalk());
	RotationModeTags.Add(UNeonAIAnimSettings::GetGaitTagRun());
	RotationModeTags.Add(UNeonAIAnimSettings::GetGaitTagSprint());
	
	if (RotationModeTags.IsEmpty())
	{
		NEON_UE_LOG(this, LogNeonAICharacter, Warning, TEXT("ANeonAICharacter::GetGaitGameplayTags - 未获取到任何有效的旋转模式标签"));
	}
	
	return RotationModeTags;
}

TArray<FGameplayTag> ANeonAICharacter::GetStanceGameplayTags()
{
	TArray<FGameplayTag> StanceTags;
	StanceTags.Add(UNeonAIAnimSettings::GetStanceTagRelax1());
	StanceTags.Add(UNeonAIAnimSettings::GetStanceTagRelax2());
	StanceTags.Add(UNeonAIAnimSettings::GetStanceTagRelax3());
	StanceTags.Add(UNeonAIAnimSettings::GetStanceTagCombat1());
	StanceTags.Add(UNeonAIAnimSettings::GetStanceTagCombat2());
	StanceTags.Add(UNeonAIAnimSettings::GetStanceTagCombat3());
	StanceTags.Add(UNeonAIAnimSettings::GetStanceTagInjured1());
	StanceTags.Add(UNeonAIAnimSettings::GetStanceTagInjured2());
	StanceTags.Add(UNeonAIAnimSettings::GetStanceTagInjured3());
	
	if (StanceTags.IsEmpty())
	{
		NEON_UE_LOG(this, LogNeonAICharacter, Warning, TEXT("ANeonAICharacter::GetStanceGameplayTags - 未获取到任何有效的姿态标签"));
	}
	
	return StanceTags;
}

const FGameplayTag& ANeonAICharacter::GetLocomotionGaitModeWalk()
{
	return UNeonAIAnimSettings::GetGaitTagWalk();
}

const FGameplayTag& ANeonAICharacter::GetLocomotionRotationModePivotal()
{
	return UNeonAIAnimSettings::GetRotationModeTagPivotal();
}

FGameplayTagContainer ANeonAICharacter::GetLocomotionTags_Implementation()
{
	// Initialize locomotion tag container
	FGameplayTagContainer LocomotionTags;
	
	// Get ability system component and collect all owned gameplay tags
	if (UAbilitySystemComponent* ASC = GetAbilitySystemComponent())
	{
		ASC->GetOwnedGameplayTags(LocomotionTags);
	}
	// Note: If ASC is null, will return container with only stance and rotation mode tags
    
	// Return combined locomotion tag container
	return LocomotionTags;
}

void ANeonAICharacter::UpdateRotationModeTag()
{
	if (HasAuthority())
	{
		bool bNewFocusingGameplayThing = IsFocusingGameplayThing();
		SetRotationMode4GameplayTag(bNewFocusingGameplayThing ? UNeonAIAnimSettings::GetRotationModeTagTargeted() : UNeonAIAnimSettings::GetRotationModeTagPivotal());
	}
}

#pragma endregion 

FGameplayTag ANeonAICharacter::GetCurrentBehaviorStateTag() const
{
	AAIController* AIController = Cast<AAIController>(Controller);
	if (!AIController)
	{
		return FGameplayTag::EmptyTag;
	}

	UBlackboardComponent* BlackboardComponent = AIController->GetBlackboardComponent();
	if (!BlackboardComponent)
	{
		return FGameplayTag::EmptyTag;
	}

	const UNeonAIBehaviorSettings* BehaviorSettings = UNeonAIBehaviorSettings::Get();
	if (!BehaviorSettings)
	{
		return FGameplayTag::EmptyTag;
	}

	FGameplayTagContainer BehaviorTags = UGameplayBehaviorsBlueprintFunctionLibrary::GetBlackboardValueAsGameplayTagFromBlackboardComp(BlackboardComponent, BehaviorSettings->BehaviorStateKeyName);
	return BehaviorTags.First();
}

bool ANeonAICharacter::IsInBattleState() const
{
	if (!AIStateManageComponent)
	{
		return false;
	}
	
	return AIStateManageComponent->GetBehaviorStateGroup() == ENeonAIBehaviorStateGroup::Combat;
}

#pragma region [Injured]

void ANeonAICharacter::KillSelf(FString Reason)
{
	if (HasAuthority() && IsAlive())
	{
		NEON_UE_LOG(this, LogNeonAICharacter, Log, TEXT("%s KillSelf %s"), *GetName(), *Reason);
		if (HealthComponent)
		{
			HealthComponent->DamageSelfDestruct(false);
		}
	}
}

ANeonAICharacter::FNeonAIInjuredAnimInfo ANeonAICharacter::CalculateInjuredAnimState()
{
	if (!bInjuredAnimFlagsSorted)
	{
		bInjuredAnimFlagsSorted = true;
		InjuredAnimFlags.StableSort([](auto& A, auto& B)
		{
			return A.Priority > B.Priority;
		});
	}
	ENeonAILimbInjuredFlags CachedInjuredFlags = static_cast<ENeonAILimbInjuredFlags>(InjuredState);
	for (auto& CheckFlags : InjuredAnimFlags)
	{
		if (UNeonAIBlueprintLibrary::CheckNeonAIInjuredCondition(this, CheckFlags.QueryDefinition))
		{
			return FNeonAIInjuredAnimInfo(CheckFlags.TargetState, CheckFlags.TargetAnimState);
		}
	}
	return FNeonAIInjuredAnimInfo(ENeonAILimbInjuredAnimState::Default, FNeonAIAnimLogicState());
}

ANeonAICharacter::FNeonAIInjuredAnimInfo ANeonAICharacter::RefreshInjuredStateDerivedData()
{
	InjuredSeveredLimbTags.Reset();

	const ENeonAILimbInjuredFlags CurrentFlags = static_cast<ENeonAILimbInjuredFlags>(InjuredState);

	const TMap<ENeonAILimbInjuredFlags, FGameplayTag>& FlagsToTagMap = UNeonAISettings::Get().InjuredFlagsToTag;
	for (const TPair<ENeonAILimbInjuredFlags, FGameplayTag>& FlagToTag : FlagsToTagMap)
	{
		if (EnumHasAnyFlags(CurrentFlags, FlagToTag.Key) && FlagToTag.Value.IsValid())
		{
			InjuredSeveredLimbTags.AddTag(FlagToTag.Value);
		}
	}

	const FNeonAIInjuredAnimInfo InjuredAnimInfo = CalculateInjuredAnimState();
	InjuredAnimState = InjuredAnimInfo.AnimStateEnum;

	return InjuredAnimInfo;
}

void ANeonAICharacter::OnRep_InjuredState(uint8 PreviousInjuredState)
{
	if (PreviousInjuredState == InjuredState)
	{
		return;
	}

	RefreshInjuredStateDerivedData();
}

bool ANeonAICharacter::ReceiveInjuredTag(FGameplayTag InjuredTag)
{
	// 仅在权威端执行
	if (!HasAuthority())
	{
		return false;
	}
	
	if (InjuredTag.IsValid())
	{
		if (UNeonAISettings::Get().InjuredTagToFlags.Contains(InjuredTag))
		{
			ENeonAILimbInjuredFlags LimbFlag = UNeonAISettings::Get().InjuredTagToFlags[InjuredTag];
			ENeonAILimbInjuredFlags NewInjuredState = static_cast<ENeonAILimbInjuredFlags>(InjuredState);
			EnumAddFlags(NewInjuredState, LimbFlag);
			uint8 NewInjuredState_uint8 = static_cast<uint8>(NewInjuredState);
			if (NewInjuredState_uint8 != InjuredState)
			{
				InjuredState = NewInjuredState_uint8;
				MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, InjuredState, this);
				const FNeonAIInjuredAnimInfo InjuredAnimInfo = RefreshInjuredStateDerivedData();
				
				if (UNeonAICharacterMovementComponent* CMC = Cast<UNeonAICharacterMovementComponent>(GetCharacterMovement()))
				{
					if (InjuredAnimInfo.AnimLogicState.IsValid())
					{
						if (InjuredAnimInfo.AnimLogicState.AnimPattern.IsNone())
						{
							FName MovementPatternPresetName = FName(*FString::Printf(TEXT("%s.%s"),
								*InjuredAnimInfo.AnimLogicState.StanceTag.GetTagLeafName().ToString(), *InjuredAnimInfo.AnimLogicState.GaitTag.GetTagLeafName().ToString()));
							CMC->UpdateMovementPatternPreset(MovementPatternPresetName);
						}
						else
						{
							CMC->UpdateMovementPatternPreset(InjuredAnimInfo.AnimLogicState.AnimPattern);
						}
					}
				}

				// 发事件到GAS
				FGameplayEventData NewEventData;
				NewEventData.EventTag = InjuredTag;
				GetAbilitySystemComponent()->HandleGameplayEvent(InjuredTag, &NewEventData);

				// 判断受伤状态是否会导致死亡
				if (auto SharedCondition = InjuredToDeathCondition.Condition.GetSharedDefinition())
				{
					if (SharedCondition->GetConditions().Num())
					{
						if (UNeonAIBlueprintLibrary::CheckNeonAIInjuredCondition(this, InjuredToDeathCondition))
						{
							//KillSelf(TEXT("InjuredToDeathCondition"));
							return true;
						}
					}
				}
			}
		}
		else
		{
			//以下是为了多部位破坏播放动画实现，MBboss001
			InjuredSeveredLimbTags.AddTag(InjuredTag);
			// 发事件到GAS
			FGameplayEventData NewEventData;
			NewEventData.EventTag = InjuredTag;
			GetAbilitySystemComponent()->HandleGameplayEvent(InjuredTag, &NewEventData);

			// 判断受伤状态是否会导致死亡
			if (auto SharedCondition = InjuredToDeathCondition.Condition.GetSharedDefinition())
			{
				if (SharedCondition->GetConditions().Num())
				{
					if (UNeonAIBlueprintLibrary::CheckNeonAIInjuredCondition(this, InjuredToDeathCondition))
					{
						//KillSelf(TEXT("InjuredToDeathCondition"));
						return true;
					}
				}
			}
		}
	}
	return false;
}

bool ANeonAICharacter::IsInjured() const
{
	return GetInjuredFlags() == ENeonAILimbInjuredFlags::None;
}

bool ANeonAICharacter::ReceiveDestoriedBodyPartTag(FGameplayTag DestoriedBodyPartTag)
{
	if (!HasAuthority())
	{
		return false;
	}
	
	if (!DestoriedBodyPartTags.HasTag(DestoriedBodyPartTag))
	{
		DestoriedBodyPartTags.AddTag(DestoriedBodyPartTag);
		MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, DestoriedBodyPartTags, this);
	}
	return false;
}

void ANeonAICharacter::RemoveDestoriedBodyPartTag(FGameplayTag DestoriedBodyPartTag)
{
	if (!HasAuthority())
	{
		return;
	}
	
	if (DestoriedBodyPartTags.RemoveTag(DestoriedBodyPartTag))
	{
		MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, DestoriedBodyPartTags, this);
	}
}

#pragma endregion 

#pragma region [Exception Handling]

int32 ANeonAICharacter::FallBelowGroundExceptionCount = 0;

void ANeonAICharacter::AbnormalStatusDetection(float DeltaTime)
{
	if(EnableFallBelowGroundCheck)
	{
		FallBelowGroundCheckTime += DeltaTime;
		const FVector& CurrentPosition = GetActorLocation();
		if (FallBelowGroundCheckTime > FallBelowGroundCheckTimeInterval && (LastFallingStartPosition.Z - CurrentPosition.Z) > FallBelowGroundDistanceThreshold)
		{
			++FallBelowGroundExceptionCount;
			// 出现异常，怪物一直在掉落
			NEON_UE_LOG(this, LogNeonAICharacter, Error, TEXT("%s AbnormalStatusDetection Appear Error, Current ExceptionCount %d"), *GetName(), FallBelowGroundExceptionCount);
			EnableFallBelowGroundCheck = false;
			OnDeathStarted(GetOwner());
			OnDeathFinished(GetOwner());
			//
			FallBelowGroundCheckTime = 0.0f;
		}
	}
	else
	{
		FallBelowGroundCheckTime = 0.0f;
	}
}

UNeonSignificanceComponent* ANeonAICharacter::GetSignificanceComponent()
{
	return NeonSignificanceComponent;
}
#pragma endregion

#pragma region [Death]
void ANeonAICharacter::SetDeathCountdownDurationOverride(float NewDuration, bool bFullOverride)
{
	const float Before = DeathCountdownDuration;

	// 未使用替身模式时，SetDeathCountdownDurationOverride 对替身无意义，报错并提示
	if (UHitReactionComponent* HitReactionComp = GetHitReactionComponent())
	{
		if (const UHitReactionDataAsset* HitReactionData = HitReactionComp->GetHitReactionData())
		{
			if (!HitReactionData->DeathRagdollInfo.bShouldSpawnDoppelganger)
			{
				NEON_UE_LOG(this, LogNeonAICharacter, Error, TEXT("%s SetDeathCountdownDurationOverride: 当前未使用替身模式(DeathRagdollInfo.bShouldSpawnDoppelganger=false)，覆盖死亡倒计时对替身无效。"), *GetName());
#if WITH_EDITOR
				if (GEngine)
				{
					GEngine->AddOnScreenDebugMessage(-1, 5.0f, FColor::Red, TEXT("SetDeathCountdownDurationOverride 出错：当前未使用替身模式(bShouldSpawnDoppelganger=false)，覆盖死亡倒计时对替身无效。"));
				}
#endif
				return;
			}
		}
	}

	// 覆盖值存在本类，HitReactionComponent::CalculateDeathCountdownDuration 从本类读取
	DeathCountdownOverride = NewDuration;
	bDeathCountdownFullOverride = bFullOverride;

	// 同步给 HitReactionComponent：仅用于同步已生成的替身
	if (UHitReactionComponent* HitReactionComp = GetHitReactionComponent())
	{
		HitReactionComp->SetDeathCountdownDurationOverride(NewDuration, bFullOverride);
	}

	if (bFullOverride)
	{
		DeathCountdownDuration = NewDuration;
		NEON_UE_LOG(this, LogNeonAICharacter, Log, TEXT("%s SetDeathCountdownDurationOverride NewDuration=%.3f bFullOverride=true DeathCountdownDuration Before: %.3f After: %.3f"), *GetName(), NewDuration, Before, DeathCountdownDuration);
	}
	else
	{
		// 仅在已进入死亡倒计时后允许非完全覆盖，否则 MinimumDeathCountdownDuration 尚未被 OnDeathStarted 设置
		if (!StartDeathCountdown)
		{
			NEON_UE_LOG(this, LogNeonAICharacter, Warning, TEXT("%s SetDeathCountdownDurationOverride called before death (bFullOverride=false), MinimumDeathCountdownDuration not set yet, override ignored. DeathCountdownDuration Before: %.3f After: %.3f (unchanged)"), *GetName(), Before, DeathCountdownDuration);
			return;
		}
		// 不允许短于原始计算的最小值（DeathAnimDuration + CalculatedDissolveDuration + MainBodyDelayDestoryTime）
		DeathCountdownDuration = FMath::Max(NewDuration, MinimumDeathCountdownDuration);
		NEON_UE_LOG(this, LogNeonAICharacter, Log, TEXT("%s SetDeathCountdownDurationOverride NewDuration=%.3f bFullOverride=false DeathCountdownDuration Before: %.3f After: %.3f"), *GetName(), NewDuration, Before, DeathCountdownDuration);
	}
}

void ANeonAICharacter::DeathRecyclingCheck(float DeltaTime)
{
	if (StartDeathCountdown)
	{
		DeathCountdownCount += DeltaTime;

		if (DeathCountdownCount >= TimeUntilClientOnlyAfterDeath)
		{// 服务器端延时进入此对象类型
			IsClientOnlyObject = true;
		}

		if (DeathCountdownCount >= DeathCountdownDuration)
		{
			OnDeathFinished(this);
			StartDeathCountdown = false;
			DeathCountdownCount = 0.0f;
		}
	}
}
#pragma endregion 

#pragma region [Attack & Hit]

bool ANeonAICharacter::IsMonsterSizSmaller(const ANeonAICharacter* TagetAI) const
{
	if (TagetAI)
		return MonsterSizeType < TagetAI->GetMonsterSizeType();
	return false;
}

bool ANeonAICharacter::IsMonsterSizeBigger(const ANeonAICharacter* TagetAI) const
{
	if(TagetAI)
		return MonsterSizeType > TagetAI->GetMonsterSizeType();
	return false;
}

void ANeonAICharacter::ShootWeaponHit(AActor* DamageInstigator, bool CanBeBlock)
{
	OnShootWeaponHit(DamageInstigator, CanBeBlock);
	//OnShootWeaponHitEvent.Broadcast(DamageInstigator, CanBeBlock);
	if (HasAuthority() && CanBeBlock)
	{
		AAIController* OwnerAIController = Cast<AAIController>(GetController());
		if (OwnerAIController != nullptr && DamageInstigator != nullptr)
		{
			FNeonAIDamageStimulusContext StimulusContext;
			StimulusContext.Instigator = DamageInstigator;
			StimulusContext.StimulatedActor = GetController();
			StimulusContext.StimulatedAvatar = this;
			StimulusContext.HitType = EBulletUploadHitType::Block;
			ReportDamagePerceptionEvent(StimulusContext);
		}
	}
}

void ANeonAICharacter::OnShootWeaponHit_Implementation(AActor* DamageInstigator, bool CanBeBlock)
{

}

FNeonDamageResult ANeonAICharacter::ReceiveDamage(const FNeonDamageContext& DamageContext)
{
	FNeonDamageResult DamageResult = Super::ReceiveDamage(DamageContext);

	FNeonAIDamageStimulusContext StimulusContext;
	StimulusContext.Instigator = DamageContext.Instigator;
	StimulusContext.StimulatedActor = GetController();
	StimulusContext.StimulatedAvatar = this;
	StimulusContext.DamageContext = DamageContext;
	StimulusContext.DamageResult = DamageResult;
	StimulusContext.HitType = EBulletUploadHitType::Normal;
	
	ReportDamagePerceptionEvent(StimulusContext);

	if (DamageResult.bWasFatal && DamageResult.ActualDamage > 0 )
	{
		UGameplayMessageSubsystem& MessageSubsystem = UGameplayMessageSubsystem::Get(this);
		FGameplayTag MyTag = FGameplayTag::RequestGameplayTag(FName("Event.Task.KillMonster"));
		FLyraLocationActorBaseParam Param;
		Param.ActorTarget = this;
		
		// 创建 DamageContext 副本以便修改
		FNeonDamageContext ModifiedDamageContext = DamageContext;
		
		// 如果 DamageCausersAdditional 为空，且 DamageCauser 是投射物，尝试从投射物获取武器
		if (!ModifiedDamageContext.DamageCausersAddtional.IsValid() && ModifiedDamageContext.DamageCauser.IsValid())
		{
			if (ANeonProjectileBase* Projectile = Cast<ANeonProjectileBase>(ModifiedDamageContext.DamageCauser.Get()))
			{
				// 从投射物获取武器实例
				if (Projectile->WeaponInstance.IsValid())
				{
					// 将 TWeakObjectPtr<UNeonShootWeaponInstance> 转换为 TWeakObjectPtr<UObject>
					// UNeonShootWeaponInstance 继承自 UObject，可以直接转换
					UObject* WeaponObject = Projectile->WeaponInstance.Get();
					ModifiedDamageContext.DamageCausersAddtional = WeaponObject;
				}
			}
		}
		Param.DamageContext = ModifiedDamageContext;
		MessageSubsystem.BroadcastMessage(MyTag, Param);
	}
	return DamageResult;
}

void ANeonAICharacter::ReportDamagePerceptionEvent(const FNeonAIDamageStimulusContext& Context)
{
	AActor* DamageInstigator = Context.Instigator.Get();
	if (!DamageInstigator)
	{
		NEON_UE_LOG(nullptr, LogNeonAICharacter, Warning, TEXT(" DamageInstigator is nullptr"));
		return;
	}

	float DamageMagnitude = Context.DamageResult.ActualDamage > 0.f ? Context.DamageResult.ActualDamage : 5.f; // 实际伤害大于0，取实际伤害，否则取默认值5
	if (DamageMagnitude <= 0.f)
	{
		NEON_UE_LOG(nullptr, LogNeonAICharacter, Warning, TEXT("DamageMagnitude <= 0.f, DamageInstigator %s, DamageMagnitude %f, ActualDamage %f"), *DamageInstigator->GetName(), DamageMagnitude, Context.DamageResult.ActualDamage);
		return;
	}
	
	AAIController* OwnerAIController = Cast<AAIController>(Context.StimulatedActor);
	if (!OwnerAIController)
	{
		NEON_UE_LOG(nullptr, LogNeonAICharacter, Warning, TEXT("OwnerAIController is nullptr, DamageInstigator %s, OwnerAIController is nullptr, StimulatedActor %s"), *DamageInstigator->GetName(), *GetNameSafe(Context.StimulatedActor.Get()));
		return;
	}

	APawn* Pawn = OwnerAIController->GetPawn();
	if (!Pawn)
	{
		NEON_UE_LOG(nullptr, LogNeonAICharacter, Warning, TEXT("Pawn is nullptr, DamageInstigator %s, OwnerAIController %s, StimulatedActor %s"), *DamageInstigator->GetName(), *GetNameSafe(OwnerAIController), *GetNameSafe(Context.StimulatedActor.Get()));
		return;
	}
	
	if (UNeonAIInteractionTargetComponent* AIInteractionTargetComponent = UE::NeonAI::GetInteractionTargetComponent(DamageInstigator))
	{
		bool bCanBeConsiderAsStimulusTarget = AIInteractionTargetComponent->CanBeConsideredAsDamageStimulusTarget(Context);
		if (!bCanBeConsiderAsStimulusTarget)
		{
			NEON_UE_LOG(nullptr, LogNeonAICharacter, Warning, TEXT("bCanBeConsiderAsStimulusTarget false, DamageInstigator %s, DamageMagnitude %f"), *DamageInstigator->GetName(), DamageMagnitude);
			return;
		}
	}
	
	FVector EventLocation = DamageInstigator->GetActorLocation();
	FVector HitLocation = OwnerAIController->GetPawn()->GetActorLocation();

	// TODO: 优化，改为传入ModifyTag
	FGameplayTag DamageStimulusTag;
	const UNeonAISettings* AISettings = UNeonAISettings::GetPtr();
	if (AISettings && AISettings->SuppressDamageBroadcastTags.HasAnyExact(Context.DamageContext.DamageCauserExtendInfo.AdditionalDamageTag))
	{
		DamageStimulusTag = AISettings->SuppressDamageBroadcastTags.First();
	}

	// TODO: 修改引擎传入接口参数
	UAISense_Damage::ReportDamageEvent(DamageInstigator, OwnerAIController, DamageInstigator, DamageMagnitude, EventLocation, HitLocation, DamageStimulusTag.GetTagName());
	NEON_UE_LOG(nullptr, LogNeonAICharacter, Verbose, TEXT("%s, ReportDamagePerceptionEvent, DamageInstigator %s, DamageMagnitude %f, DamageStimulusTag %s"), *GetNameSafe(OwnerAIController), *DamageInstigator->GetName(), DamageMagnitude, *DamageStimulusTag.GetTagName().ToString());
}

float ANeonAICharacter::GetMaxHealth()
{
	return (HealthSet ? HealthSet->GetMaxHealth() : 0.0f);
}

void ANeonAICharacter::SetCachedAttackLocation(const FVector& InAttackLocation)
{
	if (!HasAuthority())
	{
		return;
	}

	if (CachedAttackLocation.Equals(InAttackLocation))
	{
		return;
	}

	CachedAttackLocation = InAttackLocation;
	MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, CachedAttackLocation, this);
}

void ANeonAICharacter::ResetCachedAttackLocation()
{
	if (!HasAuthority())
	{
		return;
	}

	if (CachedAttackLocation == FAISystem::InvalidLocation)
	{
		return;
	}

	CachedAttackLocation = FAISystem::InvalidLocation;
	MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, CachedAttackLocation, this);
}

bool ANeonAICharacter::HasValidCachedAttackLocation() const
{
	return FAISystem::IsValidLocation(CachedAttackLocation);
}

void ANeonAICharacter::OnRep_CachedAttackLocation()
{
}

void ANeonAICharacter::OnHitAnimStart(const FString& HitLevelStr)
{
	if (HasAuthority())
	{
		HitAnimStackCount++;
		if (HitAnimStackCount == 1)
		{
			if (ANeonAIController* NeonAIController = Cast<ANeonAIController>(Controller))
			{
				if (UBrainComponent* BrainComponent = NeonAIController->GetBrainComponent())
				{
					if (BrainComponent->IsRunning())
					{
						BrainComponent->PauseLogic(TEXT("Hit Anim Start"));
						bHasPausedBrain = true;
					}
				}
				NeonAIController->SetEnableRotationUpdate(false);
				CachedControllerRotation = NeonAIController->GetControlRotation();
				NeonAIController->SetControlRotation(GetActorRotation());
			}
		}
	}

	if (AIStateManageComponent && !HitLevelStr.IsEmpty())
	{
		ENeonAIAbnormalState HitLevelState = AIStateManageComponent->GetAbnormalStateFromHitLevel(HitLevelStr);
		if (HitLevelState != ENeonAIAbnormalState::None)
		{
			AIStateManageComponent->AddHitLevelState(HitLevelState);
		}
		else
		{
			NEON_UE_LOG(this, LogNeonAICharacter, Error, TEXT("OnHitAnimStart GetAbnormalStateFromHitLevel Error, HitLevelStr %s"), *HitLevelStr);
		}
	}
}

void ANeonAICharacter::OnHitAnimEnd()
{
	if (HasAuthority())
	{
		HitAnimStackCount--;
		if (HitAnimStackCount == 0)
		{
			if (ANeonAIController* NeonAIController = Cast<ANeonAIController>(Controller))
			{
				NeonAIController->SetEnableRotationUpdate(true);
				NeonAIController->SetControlRotation(CachedControllerRotation);
				CachedControllerRotation = FAISystem::InvalidRotation;
				if (UBrainComponent* BrainComponent = NeonAIController->GetBrainComponent())
				{
					if (IsAlive() && bHasPausedBrain)
					{
						BrainComponent->ResumeLogic(TEXT("Hit Anim End"));
						bHasPausedBrain = false;
					}
				}
			}
		}
		if (AIStateManageComponent)
		{
			AIStateManageComponent->RemoveHitLevelState();
		}
		ensureAlways(HitAnimStackCount >= 0);
	}
}

void ANeonAICharacter::HandleHealthChanged(AActor* InDamageInstigator, AActor* InDamageCauser, const FGameplayEffectSpec* InDamageEffectSpec, float DamageMagnitude, float OldValue, float NewValue)
{// 可以处理一些血量显示，受击音效相关逻辑
	if (GetNetMode() != ENetMode::NM_DedicatedServer && NewValue > 0.f && HitReactionComponent != nullptr)
	{// 处于存活状态
		float MaxHealth = GetMaxHealth();
		if (MaxHealth > 0.f && OldValue > NewValue)
		{
			const float CurrentTime = GetWorld()->GetTimeSeconds();
			HitReactionComponent->ApplyHitSoundEffect(NewValue / MaxHealth, CurrentTime, this);
		}
	}
}

void ANeonAICharacter::HandleBodyPartDismember(const FName& BoneName, const FGameplayTag& BodyPartDismemberTag)
{
	// if (BodyPartDismemberTag.IsValid())
	// {
	// 	ReceiveInjuredTag(BodyPartDismemberTag);
	// }
}

void ANeonAICharacter::HandleMeleeTraceHit(const FHitResult& HitResult, const FGameplayTag& GameplayTag, FNeonMeleeTraceInstanceHandle TraceHandle)
{
	// 创建GameplayEventData
	FGameplayEventData EventData;

	// 填充事件数据
	EventData.EventTag = GameplayTag;
	EventData.Instigator = GetOwner();
	EventData.Target = HitResult.GetActor();
	EventData.TargetData = UAbilitySystemBlueprintLibrary::AbilityTargetDataFromHitResult(HitResult);

	UAbilitySystemBlueprintLibrary::SendGameplayEventToActor(this, GameplayTag, EventData);
}

void ANeonAICharacter::OnDamageEventReceived(const FRepDamageInfo& DamageInfo)
{
	if (ALyraCharacter* LyraCharacter = Cast<ALyraCharacter>(DamageInfo.GetDamageInstigator()))
	{
		if (UNeonAIInteractionTargetComponent* InteractionTargetComponent = LyraCharacter->GetAIInteractionTargetComponent())
		{
			InteractionTargetComponent->AddCauseDamageMemoryInfo(this, DamageInfo);
		}
	}
}

#pragma endregion

#pragma region [Exception Handling]

void ANeonAICharacter::ForceSetToNavigationLocation()
{
	if (!HasAuthority())
	{
		return;
	}
	const FNavAgentProperties& NavAgentProperties = GetNavAgentPropertiesRef();

	if (UNavigationSystemV1* NavSys = Cast<UNavigationSystemV1>(GetWorld()->GetNavigationSystem()))
	{
		FVector CurrentActorLocation = GetActorLocation();
		FNavLocation NavLocation;
		if (NavSys->ProjectPointToNavigation(CurrentActorLocation, NavLocation, FVector::ZeroVector, &NavAgentProperties))
		{
			float CapsuleHeight = 0.f;
			if (const UCapsuleComponent* CapsuleComp = GetCapsuleComponent())
			{
				CapsuleHeight = CapsuleComp->GetScaledCapsuleHalfHeight();
			}
			FVector NewLocation = NavLocation.Location + FVector(0.f, 0.f, CapsuleHeight);
			SetActorLocation(NewLocation, false, nullptr, ETeleportType::ResetPhysics);
			NEON_UE_LOG(this, LogNeonAICharacter, Log, TEXT("%s force to grounded, old loc: %s, new loc: %s"), *GetName(), *CurrentActorLocation.ToCompactString(), *NewLocation.ToCompactString())
		}
	}
}

#pragma endregion

#pragma region [Mass]

UNeonMassAgentComponent* ANeonAICharacter::GetMassAgentComponent() const
{
	return MassAgentComponent;
}

void ANeonAICharacter::SetMassAgentComponent(UNeonMassAgentComponent* InMassAgentComponent)
{
	MassAgentComponent = InMassAgentComponent;
}

bool ANeonAICharacter::HasMassLOD() const
{
	return MassAgentComponent != nullptr && MassAgentComponent->GetMassLOD() != -1;
}

int32 ANeonAICharacter::GetMassLOD() const
{
	return MassAgentComponent ? MassAgentComponent->GetMassLOD() : -1;
}

bool ANeonAICharacter::GetMassEntity(FMassEntityHandle& OutEntityHandle) const
{
	if (MassAgentComponent && MassAgentComponent->GetEntityHandle().IsValid())
	{
		OutEntityHandle = MassAgentComponent->GetEntityHandle();
		return true;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return false;
	}

	if (UMassActorSubsystem* MassActorSubsystem = World->GetSubsystem<UMassActorSubsystem>())
	{
		OutEntityHandle = MassActorSubsystem->GetEntityHandleFromActor(this);
		return true;
	}
	return false;
}

void ANeonAICharacter::OnSetActorEnabledByMass(const EMassActorEnabledType EnabledType)
{
	int32 OldEnableStatus = EnabledStatus;
	int32 NewEnableStatus = static_cast<int32>(EnabledType);
	EnabledStatus = NewEnableStatus;

	NEON_UE_LOG(this, LogNeonAICharacter, Log, TEXT("%s OnSetActorEnabledByMass: EnabledStatus: %d"), *GetName(), EnabledStatus);
	if (OnEnabledStatusChangedDelegate.IsBound())
	{
		OnEnabledStatusChangedDelegate.Broadcast(this, OldEnableStatus, NewEnableStatus);
	}

	if (OnEnabledStatusChangedDynamicDelegate.IsBound())
	{
		OnEnabledStatusChangedDynamicDelegate.Broadcast(this, OldEnableStatus, NewEnableStatus);
	}
}

#pragma endregion

#pragma region [ActorPooling]

bool ANeonAICharacter::ShouldClientDestroyWhenNotRelevant()
{
	// 对象池中的对象，在丢失相关性时，不应被销毁
	if (ShouldManagedByPool() && IsManagedByPool())
	{
		return false;
	}
	return true;
}

void ANeonAICharacter::OnLostRelevancy()
{
	IReplicatedObjectInterface::OnLostRelevancy();
	if (ShouldManagedByPool() && IsManagedByPool())
	{
		// 丢失相关性的时候检查当前是否未在池中
		if (!IsPoolObject())
		{
			NEON_UE_LOG(this, LogNeonAICharacter, Log, TEXT("%s, OnLostRelevancy, return to pool NetMode(%d)"), *GetName(), GetWorld()->GetNetMode())
			OnPreReturnToPool(ENeonPoolingRequestType::Simulate);
			bReturnToPoolByLostRelevancy = true;
		}
	}
}

void ANeonAICharacter::PostNetReceive()
{
	Super::PostNetReceive();
	// 判断自身是否因为NetCull被放入到对象池中
	if (bReturnToPoolByLostRelevancy)
	{
		NEON_UE_LOG(this, LogNeonAICharacter, Log, TEXT("%s, PostNetReceive, bReturnToPoolByLostRelevancy(true)"), *GetName())
		OnPickFromPool(ENeonPoolingRequestType::Simulate);
		bReturnToPoolByLostRelevancy = false;
	}
}

bool ANeonAICharacter::IsManagedByPool() const
{
	if (HasAuthority())
	{
		return INeonActorPoolInterface::IsManagedByPool();
	}
	else
	{
		return bReplicatedIsManagedByPool;
	}
}

void ANeonAICharacter::SetManagedByPool(bool bInIsManagedByPool)
{
	if (bInIsManagedByPool != bIsManagedByPool)
	{
		INeonActorPoolInterface::SetManagedByPool(bInIsManagedByPool);
		if (HasAuthority())
		{
			bReplicatedIsManagedByPool = bInIsManagedByPool;
			MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, bReplicatedIsManagedByPool, this);
		}
	}
}

void ANeonAICharacter::SetElementStatus(const ENeonActorPoolElementStatus InElementStatus)
{
	if (!HasAuthority())
	{
		return;
	}
	if (InElementStatus != ElementStatus)
	{
		INeonActorPoolInterface::SetElementStatus(InElementStatus);
	}
	PoolingReplicatedInfo.Status = ElementStatus;
	MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, PoolingReplicatedInfo, this);
}

void ANeonAICharacter::K2_RegisterOnActorPooled(UObject* Object, FName FunctionName, bool bRegister)
{
	// 注册/取消注册对象池入池事件
	if (bRegister)
	{
		BindOnActorPooled(Object, FunctionName);
	}
	else
	{
		UnbindOnActorPooled(Object, FunctionName);
	}
}

void ANeonAICharacter::K2_RegisterOnActorUnpooled(UObject* Object, FName FunctionName, bool bRegister)

{
	// 注册/取消注册对象池出池事件
	if (bRegister)
	{
		BindOnActorUnpooled(Object, FunctionName);
	}
	else
	{
		UnbindOnActorUnpooled(Object, FunctionName);
	}
}

void ANeonAICharacter::K2_RegisterOnCharacterInvalidated(UObject* Object, FName FunctionName, bool bRegister)
{
	if (!Object)
	{
		return;
	}

	if (bRegister)
	{
		FScriptDelegate Delegate;
		Delegate.BindUFunction(Object, FunctionName);
		OnCharacterInvalidated.AddUnique(Delegate);
	}
	else if (FunctionName == NAME_None)
	{
		OnCharacterInvalidated.RemoveAll(Object);
	}
	else
	{
		OnCharacterInvalidated.Remove(Object, FunctionName);
	}
}

void ANeonAICharacter::OnPickFromPool(const ENeonPoolingRequestType PoolingRequestType)
{
	const bool bAuthorityPooling = PoolingRequestType == ENeonPoolingRequestType::Authority;
	NEON_UE_LOG(this, LogNeonAICharacter, Log, TEXT("%s, OnPickFromPool, NetMode(%d), bAuthorityPooling(%d)"), *GetName(), GetWorld()->GetNetMode(), bAuthorityPooling)
	ResetInvalidationState();
	
	if (HasAuthority())
	{
		// 关闭网络休眠
		SetNetDormancy(ENetDormancy::DORM_Awake);
		// 更新池化信息
		INeonActorPoolInterface::OnPickFromPool(PoolingRequestType);
		ResetInvalidationState();
		// 设置池化同步信息
		PoolingReplicatedInfo.Version = BusyVersion;
		MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, PoolingReplicatedInfo, this);
		PoolingReplicatedInfo.SpawnLocation = GetActorLocation();
		PoolingReplicatedInfo.SpawnRotation = GetActorRotation();

		// 控制器出池
		if (Controller)
		{
			DO_PREPARE_FOR_GAME(Controller, PoolingRequestType)
		}
	}

	// 获取默认对象
	const ANeonAICharacter* CDO = GetClass()->GetDefaultObject<ANeonAICharacter>();
	check(CDO);
	Tags = CDO->Tags;

	const ENeonPoolingAffectProperty CastedEnum = static_cast<ENeonPoolingAffectProperty>(PoolingAffectProperty);
	const bool bAffectPhysics = EnumHasAllFlags(CastedEnum, ENeonPoolingAffectProperty::Physics);
	const bool bAffectTick = EnumHasAllFlags(CastedEnum, ENeonPoolingAffectProperty::Tick);
	const bool bAffectVisibility = EnumHasAllFlags(CastedEnum, ENeonPoolingAffectProperty::Visibility);
	const bool bAffectCollision = EnumHasAllFlags(CastedEnum, ENeonPoolingAffectProperty::Collision);

	if (bAffectTick) SetActorTickEnabled(true);
	// 出池时不默认显示角色，而是等待初始化过程中播放出生动画后显示对象
	// if (bAffectVisibility) SetActorHiddenInGame(false);
	if (bAffectVisibility)
	{
		ClearHiddenByPriority(ENeonAIVisibilityPriority::Dead);
		ClearHiddenByPriority(ENeonAIVisibilityPriority::Pool);
		SetHiddenByPriority(ENeonAIVisibilityPriority::Anim);
	}
	if (bAffectCollision) SetActorEnableCollision(true);

	// 先处理对象池接口组件
	TArray<UActorComponent*> DefaultHandledComponents;
	const auto AllComponents = GetComponents().Array();
	for (UActorComponent* InComp : AllComponents)
	{
		if (!IsValid(InComp) || InComp == GetSignificanceComponent())
		{
			continue;
		}

		if (INeonObjectPoolInterface* CastedComp = Cast<INeonObjectPoolInterface>(InComp))
		{
			DO_PREPARE_FOR_GAME(InComp, PoolingRequestType)
		}
		else
		{
			DefaultHandledComponents.Add(InComp);
		}
	}

	// 再处理其他默认组件
	for (UActorComponent* InComp : DefaultHandledComponents)
	{
		if (!IsValid(InComp))
		{
			continue;
		}

		const UActorComponent* DefaultComp = Cast<UActorComponent>(InComp->GetArchetype());
		if (bAffectTick)
		{
			bool bDefaultTickEnabled = false;
			if (DefaultComp)
			{
				bDefaultTickEnabled = DefaultComp->PrimaryComponentTick.bStartWithTickEnabled;
				InComp->SetComponentTickInterval(DefaultComp->PrimaryComponentTick.TickInterval);
				InComp->SetTickGroup(DefaultComp->PrimaryComponentTick.TickGroup);
			}
			else if (CacheTickableCompList.Contains(InComp))
			{
				bDefaultTickEnabled = true;
			}
			InComp->SetComponentTickEnabled(bDefaultTickEnabled);
		}
		
		if (UPrimitiveComponent* CastedComp = Cast<UPrimitiveComponent>(InComp))
		{
			const UPrimitiveComponent* DefaultPrimitive = DefaultComp ? Cast<UPrimitiveComponent>(DefaultComp) : nullptr;
			if (DefaultPrimitive)
			{
				if (bAffectPhysics)
				{
					CastedComp->SetSimulatePhysics(DefaultPrimitive->IsSimulatingPhysics());
				}
				
				if (bAffectCollision)
				{
					CastedComp->SetCollisionProfileName(DefaultPrimitive->GetCollisionProfileName());
					auto& Responses = DefaultPrimitive->GetCollisionResponseToChannels();
					CastedComp->SetCollisionResponseToChannels(Responses);
					CastedComp->SetCollisionEnabled(DefaultPrimitive->GetCollisionEnabled());
				}
			}
		}
	}

	// 后处理重要度系统组件，不然重要度系统解注册时，还会再尝试修改一次ActorComponent的Tick频率
	if (UNeonSignificanceComponent* SignificanceComponent = GetSignificanceComponent())
	{
		if (INeonObjectPoolInterface* CastedSignificanceComponent = Cast<INeonObjectPoolInterface>(SignificanceComponent))
		{
			DO_PREPARE_FOR_GAME(SignificanceComponent, PoolingRequestType)
		}
		else
		{
			SignificanceComponent->SetComponentTickEnabled(true);
		}
	}

	CacheTickableCompList.Empty();
	CachePhysicsCompList.Empty();

	if (USkeletalMeshComponent* MeshComp = GetMesh())
	{
		if (UAnimInstance* AnimInstance = MeshComp->GetAnimInstance())
		{
			AnimInstance->EnableUpdateAnimation(true);
		}
	}

	if (bAuthorityPooling)
	{
		Initialize();
	}

	// 待状态恢复完毕后设置Actor位置
	if (!HasAuthority() && bAuthorityPooling)
	{
		ensureAlways(FAISystem::IsValidLocation(PoolingReplicatedInfo.SpawnLocation));
		SetActorLocationAndRotation(PoolingReplicatedInfo.SpawnLocation, PoolingReplicatedInfo.SpawnRotation);
	}
	ReceiveOnPickFromPool(PoolingRequestType);

	OnActorUnpooled.Broadcast(this, PoolingRequestType);
}

void ANeonAICharacter::OnPreReturnToPool(const ENeonPoolingRequestType PoolingRequestType)
{
	const bool bAuthorityPooling = PoolingRequestType == ENeonPoolingRequestType::Authority;
	INeonActorPoolInterface::OnPreReturnToPool(PoolingRequestType);
	bReturnToPoolByLostRelevancy = false;
	
	NEON_UE_LOG(this, LogNeonAICharacter, Log, TEXT("%s, OnPreReturnToPool, NetMode(%d), bAuthorityPooling(%d)"), *GetName(), GetWorld()->GetNetMode(), bAuthorityPooling);
	ReceiveOnPreReturnToPool(PoolingRequestType);
	MarkPendingInvalidation(bAuthorityPooling
		? ENeonAICharacterInvalidationReason::PooledAuthority
		: ENeonAICharacterInvalidationReason::PooledSimulate);

	if (bHasCachedBaseScale)
	{
		SetActorScale3D(BaseActorScale3D);
	}
	if (HasAuthority())
	{
		ReplicatedMonsterScaleMultiplier = 1.0f;
		MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, ReplicatedMonsterScaleMultiplier, this);
	}

	// 先处理重要度系统组件，不然重要度系统解注册时，还会再尝试修改一次ActorComponent的Tick频率
	if (UNeonSignificanceComponent* SignificanceComponent = GetSignificanceComponent())
	{
		if (INeonObjectPoolInterface* CastedSignificanceComponent = Cast<INeonObjectPoolInterface>(SignificanceComponent))
		{
			DO_PREPARE_FOR_POOLING(SignificanceComponent, PoolingRequestType);
		}
		else
		{
			SignificanceComponent->SetComponentTickEnabled(false);
		}
	}

	// 权威端设置网络休眠＋处理Controller
	if (HasAuthority())
	{
		SetNetDormancy(ENetDormancy::DORM_DormantAll);
		if (Controller)
		{
			DO_PREPARE_FOR_POOLING(Controller, PoolingRequestType)
		}
	}

	// 获取对象池配置
	const ENeonPoolingAffectProperty CastedEnum = static_cast<ENeonPoolingAffectProperty>(PoolingAffectProperty);
	const bool bAffectPhysics = EnumHasAllFlags(CastedEnum, ENeonPoolingAffectProperty::Physics);
	const bool bAffectTick = EnumHasAllFlags(CastedEnum, ENeonPoolingAffectProperty::Tick);
	const bool bAffectVisibility = EnumHasAllFlags(CastedEnum, ENeonPoolingAffectProperty::Visibility);
	const bool bAffectCollision = EnumHasAllFlags(CastedEnum, ENeonPoolingAffectProperty::Collision);

	// 处理Actor
	if (bAffectTick) SetActorTickEnabled(false);
	if (bAffectVisibility) SetHiddenByPriority(ENeonAIVisibilityPriority::Pool);
	if (bAffectCollision) SetActorEnableCollision(false);

	// 先处理实现了对象池接口的组件
	TArray<UActorComponent*> DefaultHandledComponents;
	const auto AllComponents = GetComponents().Array();
	for (UActorComponent* InComp : AllComponents)
	{
		// 组件无效或者是重要度系统组件
		if (!IsValid(InComp) || InComp == GetSignificanceComponent())
		{
			continue;
		}

		if (bAuthorityPooling)
		{
			GetWorld()->GetTimerManager().ClearAllTimersForObject(InComp);
		}
		if (INeonObjectPoolInterface* CastedComp = Cast<INeonObjectPoolInterface>(InComp))
		{
			DO_PREPARE_FOR_POOLING(InComp, PoolingRequestType)
		}
		else 
		{
			DefaultHandledComponents.Add(InComp);
		}
	}

	// 再处理默认组件
	for (UActorComponent* InComp : DefaultHandledComponents)
	{
		if (!IsValid(InComp))
		{
			continue;
		}
		
		if (bAffectTick && InComp->IsComponentTickEnabled())
		{
			InComp->SetComponentTickEnabled(false);
			CacheTickableCompList.Add(InComp);
		}

		// 处理碰撞和物理
		if (UPrimitiveComponent* CastedComp = Cast<UPrimitiveComponent>(InComp))
		{
			if (bAffectPhysics && CastedComp->IsSimulatingPhysics())
			{
				// 物理模拟组件，设置为不模拟物理
				CastedComp->SetSimulatePhysics(false);
				// CachePhysicsCompList.Add(InComp);
			}

			if (bAffectCollision && CastedComp->IsCollisionEnabled())
			{
				CastedComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
				CastedComp->SetCollisionResponseToChannels(ECR_Ignore);
			}
		}
	}

	// 关闭动画更新
	if (USkeletalMeshComponent* SkeletalMesh = GetMesh())
	{
		if (UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance())
		{
			AnimInstance->EnableUpdateAnimation(false);
		}
	}

	if (bAuthorityPooling)
	{
		// 清理定时器
		GetWorld()->GetTimerManager().ClearAllTimersForObject(this);
		// 解初始化
		Deinitialize();
		
		// 清理动态添加的Components
		TArray<UActorComponent*> RuntimeComponentsToDestroy;
		for (auto It = BlueprintCreatedComponents.CreateIterator(); It; ++It)
		{
			UActorComponent* InComp = It->Get();
			if (IsValid(InComp) && InComp->CreationMethod == EComponentCreationMethod::UserConstructionScript)
			{
				RuntimeComponentsToDestroy.AddUnique(InComp);
				It.RemoveCurrent();
			}
		}
		TArray<UActorComponent*> ActorComponents;
		GetComponents(ActorComponents);
		for (UActorComponent* InComp : ActorComponents)
		{
			if (IsValid(InComp) && InComp->CreationMethod == EComponentCreationMethod::Instance)
			{
				RuntimeComponentsToDestroy.AddUnique(InComp);
			}
		}
		for (UActorComponent* ActorComponent : RuntimeComponentsToDestroy)
		{
			NEON_UE_LOG(this, LogNeonAICharacter, Log, TEXT("OnPreReturnToPool %s, DestroyComponent %s"), *GetName(), *ActorComponent->GetName());
			ActorComponent->DestroyComponent(true);
		}
		BlueprintCreatedComponents.Reset();

		// 清理核心委托
		OnCharacterDeath.Clear();
		OnDestroyed.Clear();
	}

	BroadcastInvalidationIfNeeded();
	OnActorPooled.Broadcast(this, PoolingRequestType);
}

void ANeonAICharacter::OnPostReturnToPool(const ENeonPoolingRequestType PoolingRequestType)
{
	if (HasAuthority())
	{
		INeonActorPoolInterface::OnPostReturnToPool(PoolingRequestType);
	}

	const bool bAuthorityPooling = PoolingRequestType == ENeonPoolingRequestType::Authority;
	if (bAuthorityPooling)
	{
		// 进池后重置无效委托
		OnCharacterInvalidated.Clear();
	}
}

FNeonAICharacterPtr ANeonAICharacter::GetNeonAICharacterPtr()
{
	FNeonAICharacterPtr ReturnValue;
	ReturnValue.Character = this;
	if (IsManagedByPool())
	{
		ReturnValue.Version = BusyVersion;
		ReturnValue.bManagedByPool = true;
	}
	else
	{
		ReturnValue.bManagedByPool = false;
		ReturnValue.Version = INeonActorPoolInterface::INVALID_VERSION;
	}
	return ReturnValue;
}

void ANeonAICharacter::ResetInvalidationState()
{
	bHasInvalidatedThisInit = false;
	bHasPendingInvalidation = false;
	PendingInvalidationReason = ENeonAICharacterInvalidationReason::Unknown;
	LastInvalidatedBusyVersion = INeonActorPoolInterface::INVALID_VERSION;
}

void ANeonAICharacter::MarkPendingInvalidation(const ENeonAICharacterInvalidationReason Reason)
{
	bHasPendingInvalidation = true;
	PendingInvalidationReason = Reason;
}

void ANeonAICharacter::BroadcastInvalidationIfNeeded()
{
	if (!bHasPendingInvalidation)
	{
		return;
	}

	if (IsManagedByPool())
	{
		const uint32 CurrentBusyVersion = GetBusyVersion();
		if (CurrentBusyVersion != INeonActorPoolInterface::INVALID_VERSION && LastInvalidatedBusyVersion == CurrentBusyVersion)
		{
			bHasPendingInvalidation = false;
			return;
		}
		LastInvalidatedBusyVersion = CurrentBusyVersion;
	}
	else if (bHasInvalidatedThisInit)
	{
		bHasPendingInvalidation = false;
		return;
	}
	else
	{
		bHasInvalidatedThisInit = true;
	}

	OnCharacterInvalidated.Broadcast(this, PendingInvalidationReason);
	bHasPendingInvalidation = false;
	PendingInvalidationReason = ENeonAICharacterInvalidationReason::Unknown;
}

void ANeonAICharacter::OnRep_IsManagedByPool()
{
	NEON_UE_LOG(this, LogNeonAICharacter, Log, TEXT("%s, OnRep_IsManagedByPool %s"), *GetName(), bReplicatedIsManagedByPool? TEXT("true") : TEXT("false"))
	bIsManagedByPool = bReplicatedIsManagedByPool;
}

void ANeonAICharacter::OnRep_PoolingReplicatedInfo(const FNeonActorPoolingReplicatedInfo& OldReplicatedInfo)
{
	FString StatusString = StaticEnum<ENeonActorPoolElementStatus>()->GetNameStringByIndex(static_cast<int32>(PoolingReplicatedInfo.Status));
	NEON_UE_LOG(this, LogNeonAICharacter, Log, TEXT("%s, OnRep_PoolingReplicatedInfo, Transform(%s, %s), Status(%s), Version(%d)"), *GetName(),
		*PoolingReplicatedInfo.SpawnLocation.ToCompactString(), *PoolingReplicatedInfo.SpawnRotation.ToCompactString(), *StatusString, PoolingReplicatedInfo.Version)
	
	bool bVersionMismatch = false;
	if (bHasRecRepPoolingOnce)
	{
		if (ElementStatus == PoolingReplicatedInfo.Status && BusyVersion != PoolingReplicatedInfo.Version)
		{
			bVersionMismatch = true;
			NEON_UE_LOG(this, LogNeonAICharacter, Warning, TEXT("%s, OnRep_PoolingReplicatedInfo, Status(%s) is same as New status(%s), but Version(%d) is different with old version(%d)"), *GetName(),
				*StatusString, *StaticEnum<ENeonActorPoolElementStatus>()->GetNameStringByIndex(static_cast<int32>(OldReplicatedInfo.Status)), PoolingReplicatedInfo.Version, OldReplicatedInfo.Version)
		}
	}
	
	BusyVersion = PoolingReplicatedInfo.Version;
	ElementStatus = PoolingReplicatedInfo.Status;

	if (ElementStatus != OldReplicatedInfo.Status)
	{
		if (ElementStatus == ENeonActorPoolElementStatus::Free)
		{
			OnPreReturnToPool(ENeonPoolingRequestType::Authority);
		}
		else if (bHasRecRepPoolingOnce)
		{
			OnPickFromPool(ENeonPoolingRequestType::Authority);
		}
	}
	else if (bVersionMismatch)
	{
		if (ElementStatus == ENeonActorPoolElementStatus::Free)
		{
			// OnPickFromPool();
			// OnPreReturnToPool();
			// 已经在池子中了就不再刷新了
		}
		else
		{
			OnPreReturnToPool(ENeonPoolingRequestType::Authority);
			OnPickFromPool(ENeonPoolingRequestType::Authority);
		}
	}

	bHasRecRepPoolingOnce = true;
}

#pragma endregion

#pragma region Debug

void ANeonAICharacter::DrawDebugLocation()
{
#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)	
	
	const bool bShouldDebugLocation = CVarNeonAIDebugLocation.GetValueOnGameThread();
	if (bShouldDebugLocation)
	{
		const FVector CurrentLocation = GetActorLocation();
		const UCapsuleComponent* CapsuleComp = GetCapsuleComponent();
		
		if (CapsuleComp)
		{
			// 获取胶囊体的尺寸
			const float CapsuleRadius = CapsuleComp->GetScaledCapsuleRadius();
			const float CapsuleHalfHeight = CapsuleComp->GetScaledCapsuleHalfHeight();
			const FVector BoxExtent = FVector(CapsuleRadius, CapsuleRadius, CapsuleHalfHeight);
			
		
			// 绘制调试盒子
			DrawDebugBox(
				GetWorld(),
				CurrentLocation,
				BoxExtent,
				GetActorRotation().Quaternion(),
				FColor::Green,
				false, // 不持久化
				0.0f,  // 生命周期（0表示每帧绘制）
				0,     // 深度优先级
				2.0f   // 线条粗细
			);

			// 计算位置变化（在更新 LastDebugLocation 之前）
			FVector LocationDelta = FVector::ZeroVector;
			float LocationDeltaSize = 0.0f;
			if (LastDebugLocation != FVector::ZeroVector)
			{
				LocationDelta = CurrentLocation - LastDebugLocation;
				LocationDeltaSize = LocationDelta.Size();
				
				// 如果位置发生变化，绘制从上次位置到当前位置的线条
				if (LocationDeltaSize > 1.0f) // 只在实际移动时绘制
				{
					DrawDebugLine(
						GetWorld(),
						LastDebugLocation,
						CurrentLocation,
						FColor::Yellow,
						false,
						0.0f,
						0,
						1.0f
					);
				}
			}
			
			// 更新上次位置
			LastDebugLocation = CurrentLocation;
			
			// 在角色位置上方绘制位置文本
			FString LocationString = FString::Printf(TEXT("Location: X=%.2f, Y=%.2f, Z=%.2f"), 
				CurrentLocation.X, CurrentLocation.Y, CurrentLocation.Z);
			
			// 如果有位置变化，也显示变化量
			if (LocationDeltaSize > 1.0f)
			{
				LocationString += FString::Printf(TEXT("\nDelta: X=%.2f, Y=%.2f, Z=%.2f (%.2f)"), 
					LocationDelta.X, LocationDelta.Y, LocationDelta.Z, LocationDeltaSize);
			}
			
			// 在角色位置上方绘制文本
			DrawDebugString(
				GetWorld(),
				CurrentLocation + FVector(0.0f, 0.0f, CapsuleHalfHeight + 50.0f), // 在角色上方50单位处
				LocationString,
				this,
				FColor::White,
				0.0f, // 生命周期（0表示每帧绘制）
				true, // 绘制阴影
				1.5f  // 字体缩放
			);
			
			const bool bShowVisibleSpeed = CVarNeonAIMonsterVisibleSpeed.GetValueOnGameThread();
			if (bShowVisibleSpeed)
			{
				UNeonAICharacterMovementComponent* MovementComponent = GetAIMovementComponent();
				if (IsValid(MovementComponent))
				{
					DrawDebugString(
						GetWorld(),
						FVector(0.0f, 0.0f, CapsuleHalfHeight + 70.0f),
						FString::Printf(TEXT("%s Speed: %f"), *GetName(), MovementComponent->Velocity.Size()),
						this,
						FColor::White,
						0.f,
						true
						);
				}
			}
		}
	}
	else
	{
		// 当调试关闭时，重置上次位置
		LastDebugLocation = FVector::ZeroVector;
	}
	
#endif
}

void ANeonAICharacter::DrawDebugVelocity()
{
#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
	
	const bool bShowVisibleSpeed = CVarNeonAIMonsterVisibleSpeed.GetValueOnGameThread();
	if (bShowVisibleSpeed)
	{
		UNeonAICharacterMovementComponent* MovementComponent = GetAIMovementComponent();
		if (IsValid(MovementComponent))
		{
			const UCapsuleComponent* CapsuleComp = GetCapsuleComponent();
			const float CapsuleHalfHeight = CapsuleComp->GetScaledCapsuleHalfHeight();
			DrawDebugString(
				GetWorld(),
				FVector(0.0f, 0.0f, CapsuleHalfHeight),
				FString::Printf(TEXT("%s Speed: %f"), *GetName(), MovementComponent->Velocity.Size()),
				this,
				FColor::White,
				0.f,
				true
				);
		}
	}
#endif
}

void ANeonAICharacter::DisplayDebug(class UCanvas* Canvas, const class FDebugDisplayInfo& DebugDisplay, float& YL,
	float& YPos)
{
	Super::DisplayDebug(Canvas, DebugDisplay, YL, YPos);

	if (!DebugDisplay.IsDisplayOn(TEXT("NeonAI")))
	{
		return;
	}

	TArray<UActorComponent*> DefaultHandledComponents;
	const auto AllComponents = GetComponents().Array();
	for (UActorComponent* InComp : AllComponents)
	{
		if (INeonAIDebugInterface* DebugInterface = Cast<INeonAIDebugInterface>(InComp))
		{
			DebugInterface->DisplayDebug(Canvas, DebugDisplay, YL, YPos);
		}
	}
}

#pragma endregion

// Squad Interface Implementation
#pragma region[Squad]

void ANeonAICharacter::SetSquadID_Implementation(int32 ID)
{
	if (HasAuthority())
	{
		SquadID = ID;
		MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, SquadID, this);
	}
}

int32 ANeonAICharacter::GetSquadID_Implementation() const
{
	return SquadID;
}

int32 ANeonAICharacter::GetSquadMemberAuthorityPriority_Implementation() const
{
	return SquadAuthorityPriority;
}

void ANeonAICharacter::SetSquadMemberAuthorityPriority_Implementation(int32 NewPriority)
{
	if (SquadAuthorityPriority == NewPriority)
	{
		return;
	}

	const int32 OldPriority = SquadAuthorityPriority;
	SquadAuthorityPriority = NewPriority;
	OnSquadMemberAuthorityPriorityChanged.Broadcast(this, OldPriority, NewPriority);
}

void ANeonAICharacter::RegisterSquadMemberAuthorityPriorityChanged_Implementation(UObject* Listener, FName FunctionName, bool bRegister)
{
	if (!Listener)
	{
		return;
	}

	if (bRegister)
	{
		OnSquadMemberAuthorityPriorityChanged.Remove(Listener, FunctionName);
		FScriptDelegate Delegate;
		Delegate.BindUFunction(Listener, FunctionName);
		OnSquadMemberAuthorityPriorityChanged.AddUnique(Delegate);
	}
	else
	{
		OnSquadMemberAuthorityPriorityChanged.Remove(Listener, FunctionName);
	}
}

void ANeonAICharacter::ReceiveSquadOrder_MoveTo_Implementation(FVector TargetLocation)
{
	if (AAIController* AICon = Cast<AAIController>(GetController()))
	{
		if (UBlackboardComponent* BB = AICon->GetBlackboardComponent())
		{
			const UNeonAIBehaviorSettings* NeonAIBehaviorSettings = UNeonAIBehaviorSettings::Get();
			BB->SetValueAsVector(NeonAIBehaviorSettings->MoveLocationKeyName, TargetLocation);
		}
	}
}

void ANeonAICharacter::ReceiveSquadOrder_Stop_Implementation()
{
	if (AAIController* AICon = Cast<AAIController>(GetController()))
	{
		AICon->StopMovement();
	}
}

void ANeonAICharacter::ReceiveSquadOrder_Attack_Implementation(AActor* TargetActor)
{
	if (AAIController* AICon = Cast<AAIController>(GetController()))
	{
		if (UBlackboardComponent* BB = AICon->GetBlackboardComponent())
		{
			const UNeonAIBehaviorSettings* NeonAIBehaviorSettings = UNeonAIBehaviorSettings::Get();
			BB->SetValueAsObject(NeonAIBehaviorSettings->TargetKeyName, TargetActor);
		}
	}
}

FVector ANeonAICharacter::GetSquadMemberLocation_Implementation() const
{
	return GetActorLocation();
}

float ANeonAICharacter::GetSquadMemberCurrentAnimationAverageSpeed_Implementation() const
{
	if (UNeonCharacterMovementComponentBase* NeonMoveComp = Cast<UNeonCharacterMovementComponentBase>(GetCharacterMovement()))
	{
		return NeonMoveComp->GetCurrentAnimationAverageSpeed();
	}
	return GetCharacterMovement()->GetMaxSpeed();
}

float ANeonAICharacter::GetSquadMemberCurrentAnimationSpeed_Implementation() const
{
	if (UNeonCharacterMovementComponentBase* NeonMoveComp = Cast<UNeonCharacterMovementComponentBase>(GetCharacterMovement()))
	{
		const float AnimationSpeed = NeonMoveComp->GetCurrentAnimationSpeed();
		if (AnimationSpeed > KINDA_SMALL_NUMBER)
		{
			return AnimationSpeed;
		}
	}
	return GetCharacterMovement()->GetMaxSpeed();
}

// Get Absolute Speed Interface Depending on the current Montage's Animation Sequence
void ANeonAICharacter::SetSquadMemberTargetSpeed_Implementation(float NewSpeed)
{
	if (UNeonCharacterMovementComponentBase* MoveCompBase = Cast<UNeonCharacterMovementComponentBase>(GetCharacterMovement()))
	{
		MoveCompBase->SetTargetAbsoluteSpeed(NewSpeed);
	}
}

// Get Speed Scale (Cached Speed Scale Ratio is the Outcome Scale After Calculation)
float ANeonAICharacter::GetSquadMemberMoveSpeedScale_Implementation() const
{
	if (UNeonCharacterMovementComponentBase* MoveCompBase = Cast<UNeonCharacterMovementComponentBase>(GetCharacterMovement()))
	{
		return MoveCompBase->CachedSpeedScaleRatio;
	}

	return 1.f;
}

void ANeonAICharacter::SetSquadMemberMoveSpeedScale_Implementation(float NewSpeedScale)
{
	if (UNeonCharacterMovementComponentBase* MoveCompBase = Cast<UNeonCharacterMovementComponentBase>(GetCharacterMovement()))
	{
		MoveCompBase->SetSpeedScale(NewSpeedScale);
	}
}

ENeonAIBehaviorState ANeonAICharacter::GetSquadMemberBehaviorState_Implementation() const
{
	if (AIStateManageComponent)
	{
		return AIStateManageComponent->GetBehaviorState();
	}
	return ENeonAIBehaviorState::Idle;
}

ENeonAIBehaviorStateGroup ANeonAICharacter::GetSquadMemberBehaviorStateGroup_Implementation() const
{
	if (AIStateManageComponent)
	{
		return AIStateManageComponent->GetBehaviorStateGroup();
	}
	return ENeonAIBehaviorStateGroup::Relax;
}

void ANeonAICharacter::RegisterSquadMemberBehaviorStateChanged_Implementation(UObject* Listener, FName FunctionName, bool bRegister)
{
	if (!AIStateManageComponent || !Listener)
	{
		return;
	}

	if (bRegister)
	{
		AIStateManageComponent->OnBehaviorStateChanged.Remove(Listener, FunctionName);
		FScriptDelegate Delegate;
		Delegate.BindUFunction(Listener, FunctionName);
		AIStateManageComponent->OnBehaviorStateChanged.AddUnique(Delegate);
	}
	else
	{
		AIStateManageComponent->OnBehaviorStateChanged.Remove(Listener, FunctionName);
	}
}

#pragma endregion

#pragma region Debug

void ANeonAICharacter::TickAIDebugLogging(float DeltaTime)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	const FVector CurrentLocation = GetActorLocation();
	const float MoveDistanceSq = FVector::DistSquared(CurrentLocation, AIDebugLogLastMoveLocation);
	const float VelocitySq = GetVelocity().SizeSquared();
	constexpr float MoveDistanceThreshold = 10.f;
	constexpr float VelocityThreshold = 5.f;
	const float MoveDistanceThresholdSq = FMath::Square(MoveDistanceThreshold);
	const float VelocityThresholdSq = FMath::Square(VelocityThreshold);

	// Treat small jitters as stationary for stuck detection.
	if (MoveDistanceSq > MoveDistanceThresholdSq || VelocitySq > VelocityThresholdSq)
	{
		AIDebugLogLastMoveLocation = CurrentLocation;
		AIDebugLogTimeSinceMove = 0.f;
	}
	else
	{
		AIDebugLogTimeSinceMove += DeltaTime;
	}

	const bool bEnableLog = CVarNeonAIMonsterDebugLog.GetValueOnGameThread();
	if (!bEnableLog)
	{
		AIDebugLogNextTime = 0.f;
		AIDebugLogRandomOffset = -1.f;
		return;
	}

	const UNeonAISettings* AISettings = UNeonAISettings::GetPtr();
	const float StuckThreshold = AISettings ? AISettings->MonsterStuckLogTime : 0.f;
	const bool bIsStuck = StuckThreshold > 0.f && AIDebugLogTimeSinceMove >= StuckThreshold;

	const float LogInterval = bIsStuck ? CVarNeonAIMonsterStuckLogInterval.GetValueOnGameThread()
		: CVarNeonAIMonsterDebugLogInterval.GetValueOnGameThread();
	if (LogInterval <= 0.f)
	{
		return;
	}

	const float OffsetRange = FMath::Max(0.f, CVarNeonAIMonsterDebugLogRandomOffset.GetValueOnGameThread());
	const float Now = World->GetTimeSeconds();

	if (AIDebugLogRandomOffset < 0.f)
	{
		AIDebugLogRandomOffset = OffsetRange > 0.f ? FMath::FRandRange(0.f, OffsetRange) : 0.f;
		AIDebugLogNextTime = Now + AIDebugLogRandomOffset;
	}

	if (bIsStuck && AIDebugLogNextTime - Now > LogInterval)
	{
		AIDebugLogNextTime = Now + LogInterval;
	}

	if (Now < AIDebugLogNextTime)
	{
		return;
	}

	FString StateManageString = TEXT("None");
	if (UNeonAIStateManageComponent* StateManageComponent = GetAIStateManageComponent())
	{
		StateManageString = StateManageComponent->GetStateDebugString();
	}

	FString BehaviorTreeName = TEXT("None");
	FString BehaviorNodeName = TEXT("None");
	FString BehaviorNodeExecutionIndex = TEXT("None");

	AAIController* AIController = Cast<AAIController>(Controller);
	if (AIController)
	{
		if (UBehaviorTreeComponent* BehaviorTreeComponent = Cast<UBehaviorTreeComponent>(AIController->GetBrainComponent()))
		{
			if (UBehaviorTree* CurrentTree = BehaviorTreeComponent->GetCurrentTree())
			{
				BehaviorTreeName = CurrentTree->GetName();
			}

			if (const UBTNode* ActiveNode = BehaviorTreeComponent->GetActiveNode())
			{
				BehaviorNodeName = ActiveNode->GetName();
				BehaviorNodeExecutionIndex = FString::FromInt(ActiveNode->GetExecutionIndex());
			}
		}
	}

	FString HatredTargetString = TEXT("None");
	FString TargetLocationString = TEXT("Invalid");
	FString MoveLocationString = TEXT("Invalid");
	FString PathDestinationString = TEXT("Invalid");
	FString PathTargetString = TEXT("Invalid");
	FString DistanceToTargetString = TEXT("None");
	FString BehaviorTagString = TEXT("None");
	FString AnimMontageString = TEXT("None");
	FString TypeTagString = TEXT("None");
	FString SpawnTypeString = TEXT("None");
	FString VisibilityString = TEXT("None");
	FString NetGuidString = TEXT("Invalid");
	FString AIConfigAssetString = TEXT("None");
	FString AIConfigDebugString = TEXT("None");
	FString MassEntityString = TEXT("None");
	FString OverrideBehaviorString = TEXT("None");
	FString RuntimeOverrideCharacterString = TEXT("0 []");
	FString RuntimeOverrideControllerString = TEXT("0 []");
	FString ActiveAbilityStr = TEXT("None");
	FString ActiveAbilityTagStr = TEXT("None");
	FString GiveAbilityStr = TEXT("None");
	FString OwnedExplicitTagsString = TEXT("None");
	FString BlockedAbilityTagsString = TEXT("None");
	FString VMMInfoString = TEXT("None");

	if (AIController)
	{
		if (UBlackboardComponent* BlackboardComponent = AIController->GetBlackboardComponent())
		{
			if (const UNeonAIBehaviorSettings* BehaviorSettings = UNeonAIBehaviorSettings::Get())
			{
				UObject* TargetObject = BlackboardComponent->GetValueAsObject(BehaviorSettings->TargetKeyName);
				HatredTargetString = GetNameSafe(TargetObject);
				if (const AActor* TargetActor = Cast<AActor>(TargetObject))
				{
					TargetLocationString = TargetActor->GetActorLocation().ToString();
				}

				const FVector MoveLocation = BlackboardComponent->GetValueAsVector(BehaviorSettings->MoveLocationKeyName);
				if (FAISystem::IsValidLocation(MoveLocation))
				{
					MoveLocationString = MoveLocation.ToString();
				}

				const float DistanceToTarget = BlackboardComponent->GetValueAsFloat(BehaviorSettings->DistanceToTargetKeyName);
				if (DistanceToTarget >= 0.f)
				{
					DistanceToTargetString = FString::Printf(TEXT("%.2f"), DistanceToTarget);
				}

				const FGameplayTagContainer BehaviorTagContainer = UGameplayBehaviorsBlueprintFunctionLibrary::GetBlackboardValueAsGameplayTagFromBlackboardComp(BlackboardComponent, BehaviorSettings->BehaviorStateKeyName);
				BehaviorTagString = BehaviorTagContainer.ToString();
			}
		}
	}

	if (USkeletalMeshComponent* MeshComp = GetMesh())
	{
		if (UAnimInstance* AnimInstance = MeshComp->GetAnimInstance())
		{
			if (UAnimMontage* CurrentMontage = AnimInstance->GetCurrentActiveMontage())
			{
				AnimMontageString = CurrentMontage->GetName();
			}
		}
	}

	{
		const FVector PathDestination = GetCurrentPathDestination();
		if (FAISystem::IsValidLocation(PathDestination))
		{
			PathDestinationString = PathDestination.ToString();
		}

		const FVector PathTarget = GetCurrentPathTargetLocation();
		if (FAISystem::IsValidLocation(PathTarget))
		{
			PathTargetString = PathTarget.ToString();
		}
	}

	TypeTagString = GetAITag().ToString();
	SpawnTypeString = StaticEnum<ENeonAISpawnType>()->GetNameStringByValue((int64)SpawnType);
	NetGuidString = CacheNetGUID.IsValid() ? CacheNetGUID.ToString() : TEXT("Invalid");

	{
		const ENeonAIVisibilityPriority HighestPriority = FindHighestHiddenPriority();
		const FString HighestPriorityString = StaticEnum<ENeonAIVisibilityPriority>()->GetNameStringByValue((int64)HighestPriority);
		const FString ReplicatedPriorityString = StaticEnum<ENeonAIVisibilityPriority>()->GetNameStringByValue((int64)VisibilityRepData.HighestHiddenPriority);
		VisibilityString = FString::Printf(TEXT("HiddenInGame:%d HighestRequest:%s RepHighest:%s"),
			IsHidden() ? 1 : 0, *HighestPriorityString, *ReplicatedPriorityString);
	}
	
	AIConfigAssetString = GetNameSafe(AIConfigAsset);
	// 暂时先不打印详细配置信息
	// AIConfigDebugString = AICharacterConfig.GetDebugString();
	// if (!AIConfigDebugString.IsEmpty())
	// {
	// 	AIConfigDebugString.ReplaceInline(TEXT("\n"), TEXT("\n  "));
	// }

	{
		FMassEntityHandle MassEntityHandle;
		if (GetMassEntity(MassEntityHandle) && UNeonMassAIBlueprintLibrary::IsValidEntityHandle(MassEntityHandle))
		{
			MassEntityString = UNeonMassAIBlueprintLibrary::GetEntityHandleDebugString(MassEntityHandle);
		}
		else if (IsDerivedFromMassEntity())
		{
			MassEntityString = TEXT("Invalid");
		}
	}

	if (UNeonAIStateManageComponent* StateManageComponent = GetAIStateManageComponent())
	{
		const FNeonAIBehaviorStateRuntimeOverrideInfo OverrideInfo = StateManageComponent->GetOverrideBehaviorStateInfo();
		if (OverrideInfo.bOverride)
		{
			const FNeonAIBehaviorStateDescription& BehaviorDesc = OverrideInfo.BehaviorStateDesc;
			OverrideBehaviorString = FString::Printf(TEXT("Behavior:%s Patrol:%s Combat:%s"),
				*UEnum::GetValueAsString(BehaviorDesc.BehaviorState),
				*UEnum::GetValueAsString(BehaviorDesc.PatrolBehaviorStrategy),
				*UEnum::GetValueAsString(BehaviorDesc.CombatBehaviorStrategy));
		}
		else
		{
			OverrideBehaviorString = TEXT("Disabled");
		}
	}

	{
		FString List;
		for (const TObjectPtr<UNeonAIPrimaryDataAsset>& ConfigAsset : RuntimeOverrideCharacterConfigs)
		{
			if (List.IsEmpty())
			{
				List = GetNameSafe(ConfigAsset);
			}
			else
			{
				List += TEXT(",");
				List += GetNameSafe(ConfigAsset);
			}
		}
		RuntimeOverrideCharacterString = FString::Printf(TEXT("%d [%s]"), RuntimeOverrideCharacterConfigs.Num(), *List);
	}

	{
		FString List;
		for (const TObjectPtr<UNeonAIPrimaryDataAsset>& ConfigAsset : RuntimeOverrideControllerConfigs)
		{
			if (List.IsEmpty())
			{
				List = GetNameSafe(ConfigAsset);
			}
			else
			{
				List += TEXT(",");
				List += GetNameSafe(ConfigAsset);
			}
		}
		RuntimeOverrideControllerString = FString::Printf(TEXT("%d [%s]"), RuntimeOverrideControllerConfigs.Num(), *List);
	}

	if (ULyraAbilitySystemComponent* LyraAbilitySystemComponent = Cast<ULyraAbilitySystemComponent>(GetAbilitySystemComponent()))
	{
		const FGameplayTagContainer& OwnedExplicitTags = LyraAbilitySystemComponent->GetOwnedGameplayTags();
		const FGameplayTagContainer& BlockedAbilityTags = LyraAbilitySystemComponent->GetBlockedAbilityTags();
		const TArray<FGameplayAbilitySpec>& GameplayAbilitySpecs = LyraAbilitySystemComponent->GetActivatableAbilities();
		FString ActiveAbilityNameStr;
		FString ActiveAbilityTagsStr;
		FString GiveAbilityNameStr;
		for (const FGameplayAbilitySpec& Spec : GameplayAbilitySpecs)
		{
			if (Spec.IsActive() && Spec.Ability)
			{
				if (!ActiveAbilityNameStr.IsEmpty())
				{
					ActiveAbilityNameStr += TEXT(",");
				}
				if (!ActiveAbilityTagsStr.IsEmpty())
				{
					ActiveAbilityTagsStr += TEXT(",");
				}

				ActiveAbilityNameStr += Spec.Ability->GetName();
				ActiveAbilityTagsStr += Spec.Ability->GetAssetTags().ToStringSimple();
			}

			if (Spec.Ability)
			{
				if (!GiveAbilityNameStr.IsEmpty())
				{
					GiveAbilityNameStr += TEXT(",");
				}
				GiveAbilityNameStr += Spec.Ability->GetName();
			}
		}

		ActiveAbilityStr = ActiveAbilityNameStr.IsEmpty() ? TEXT("None") : ActiveAbilityNameStr;
		ActiveAbilityTagStr = ActiveAbilityTagsStr.IsEmpty() ? TEXT("None") : ActiveAbilityTagsStr;
		GiveAbilityStr = GiveAbilityNameStr.IsEmpty() ? TEXT("None") : GiveAbilityNameStr;
		OwnedExplicitTagsString = OwnedExplicitTags.ToStringSimple().IsEmpty() ? TEXT("None") : OwnedExplicitTags.ToStringSimple();
		BlockedAbilityTagsString = BlockedAbilityTags.ToStringSimple().IsEmpty() ? TEXT("None") : BlockedAbilityTags.ToStringSimple();

		UVMM_AnimInstance* VMMAnimInstance = GetMesh() ? Cast<UVMM_AnimInstance>(GetMesh()->GetAnimInstance()) : nullptr;
		FString VMMDetailString;
		for (const FGameplayAbilitySpec& Spec : GameplayAbilitySpecs)
		{
			TArray<UGameplayAbility*> Instances = Spec.GetAbilityInstances();
			for (UGameplayAbility* AbilityInstance : Instances)
			{
				if (!AbilityInstance)
				{
					continue;
				}

				UVMM_GameplayAbility_Locomotion* VMMAbility = Cast<UVMM_GameplayAbility_Locomotion>(AbilityInstance);
				if (!VMMAbility)
				{
					continue;
				}

				const ELocomotionStatus& LocStatus = VMMAbility->GetLocomotionStatus();
				const FString LocStatusStr = StaticEnum<ELocomotionStatus>()->GetNameStringByValue((int64)LocStatus);

				UAnimMontage* CurrentMontage = VMMAbility->GetLocomotionMontage();
				const FString MontageName = CurrentMontage ? CurrentMontage->GetName() : TEXT("None");
				const int32 MontageNetID = VMMAbility->GetLocomotionMontageNetworkID(LocStatus);

				FAnimMontageInstance* MontageInstance = UVMM_MontageLibrary::GetMontageInstance(VMMAnimInstance, CurrentMontage);
				const FName SlotName = CurrentMontage && CurrentMontage->SlotAnimTracks.Num() > 0 ? CurrentMontage->SlotAnimTracks[0].SlotName : FName(TEXT("None"));
				const float AnimWeight = MontageInstance ? MontageInstance->GetWeight() : -1.f;
				const float RootMotionSlotWeight = VMMAnimInstance ? VMMAnimInstance->GetSlotNodeGlobalWeight(SlotName) : -1.f;
				const float RootMotionInstanceWeight = MontageInstance ? (MontageInstance->IsEnableMotionWeightBlend() ? AnimWeight * RootMotionSlotWeight : 1.f) : -1.f;
				
				const FString VMMOverlayPoseName = VMMAnimInstance && VMMAnimInstance->GetOverlayPose() ? *VMMAnimInstance->GetOverlayPose()->GetName() : TEXT("None");

				VMMDetailString += FString::Printf(TEXT("[VMM] Ability:%s Status:%s Montage:%s NetID:%d OverlayWeight:%f OverlayPose:%s AnimWeight:%f SlotWeight:%f InstanceWeight:%f FootIK:Pinning:%s SlopeWarping:%s "),
					*GetNameSafe(Spec.Ability),
					*LocStatusStr,
					*MontageName,
					MontageNetID,
					VMMAnimInstance ? VMMAnimInstance->OverlayPoseWeight : -1.f,
					*VMMOverlayPoseName,
					AnimWeight,
					RootMotionSlotWeight,
					RootMotionInstanceWeight,
					VMMAnimInstance ? (VMMAnimInstance->bEnableFootPinning ? TEXT("Yes") : TEXT("No")) : TEXT("N/A"),
					VMMAnimInstance ? (VMMAnimInstance->bEnableFootSlopeWarping ? TEXT("Yes") : TEXT("No")) : TEXT("N/A"));
			}
		}

		if (!VMMDetailString.IsEmpty())
		{
			VMMInfoString = VMMDetailString;
		}
	}

	NEON_UE_LOG(this, LogNeonAICharacter, Log, TEXT("[MonsterDebugStart] Name:%s Role:%d"), *GetName(), GetLocalRole());
	NEON_UE_LOG(this, LogNeonAICharacter, Log, TEXT("[MonsterDebug]\n  Stuck:%d StuckTime:%.2f\n  Loc:%s\n  State:%s\n  BT:%s\n  Node:%s\n  ExecutionIndex:%s\n  AnimMontage:%s\n  HatredTarget:%s\n  TargetLocation:%s\n  MoveLocation:%s\n  PathDestination:%s\n  PathTarget:%s\n  DistanceToTarget:%s\n  BehaviorTag:%s"),
		bIsStuck ? 1 : 0, AIDebugLogTimeSinceMove, *CurrentLocation.ToString(),
		*StateManageString, *BehaviorTreeName, *BehaviorNodeName, *BehaviorNodeExecutionIndex,
		*AnimMontageString, *HatredTargetString, *TargetLocationString, *MoveLocationString, *PathDestinationString, *PathTargetString, *DistanceToTargetString, *BehaviorTagString);
	NEON_UE_LOG(this, LogNeonAICharacter, Log, TEXT("[MonsterDebugConfig]\n  TypeTag:%s\n  TypeID:%d\n  AILevel:%d\n  SpawnType:%s\n  NetGUID:%s\n  Visibility:%s\n  MassEntity:%s\n  OverrideBehavior:%s\n  RuntimeOverrideCharacterConfigs:%s\n  RuntimeOverrideControllerConfigs:%s\n  AIConfigAsset:%s\n  AIConfig:\n  %s"),
		*TypeTagString, TypeID, AILevel, *SpawnTypeString, *NetGuidString, *VisibilityString, *MassEntityString,
		*OverrideBehaviorString, *RuntimeOverrideCharacterString, *RuntimeOverrideControllerString, *AIConfigAssetString, *AIConfigDebugString);
	NEON_UE_LOG(this, LogNeonAICharacter, Log, TEXT("[MonsterDebug]\n  AbilityTags:%s\n  OwnedTags:%s\n  BlockedTags:%s\n  ActiveAbility:%s\n  GiveAbility:%s\n  VMM:%s"),
		*ActiveAbilityTagStr, *OwnedExplicitTagsString, *BlockedAbilityTagsString,
		*ActiveAbilityStr, *GiveAbilityStr, *VMMInfoString);
	NEON_UE_LOG(this, LogNeonAICharacter, Log, TEXT("[MonsterDebugEnd] Name:%s"), *GetName());

	const float Jitter = OffsetRange > 0.f ? FMath::FRandRange(0.f, OffsetRange) : 0.f;
	AIDebugLogNextTime = Now + LogInterval + Jitter;
}

#pragma endregion
