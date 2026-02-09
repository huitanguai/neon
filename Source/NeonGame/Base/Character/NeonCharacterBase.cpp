// Fill out your copyright notice in the Description page of Project Settings.

#include "Base/Character/NeonCharacterBase.h"
#include "Character/LyraHealthComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "LyraLogChannels.h"
#include "Equipment/Projectile/NeonProjectileComponent.h"
#include "Net/UnrealNetwork.h"
#include "Net/Core/PushModel/PushModel.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "RootMotion/VMM_Library.h"
#include "MotionWarpingComponent.h"
#include "AbilitySystem/LyraAbilitySystemComponent.h"
#include "AI/Character/NeonAICharacter.h"
#include "AI/Component/NeonAIHatredComponent.h"
#include "Character/CharacterComponent/Appearance/SkillMaterialMappingComponent.h"
#include "Components/CapsuleComponent.h"
#include "RootMotion/VMM_AnimInstance.h"
#include "Base/Hit/HitReactionComponent.h"
#include "Buff/NeonBuffManagerSubsystem.h"
#include "Buff/BuffItem/NeonBuffBase.h"
#include "Tools/NeonBlueprintFunctionLibrary.h"
#include "Tools/NeonCustomGameplayCueManager.h"
#include "Tools/NeonGameplayGlobalGameSetting.h"
#include "AbilitySystem/Attributes/LyraHealthSet.h"
#include "AbilitySystem/Attributes/LyraCombatSet.h"
#include "AI/Component/NeonAIPerceptionComponent.h"
#include "Engine/BlueprintGeneratedClass.h"
#include "Base/Components/NeonCharacterMovementComponentBase.h"
#include "Kismet/KismetMathLibrary.h"
#include "AI/Component/NeonAIPerceptionStimuliSourceComponent.h"
#include "VisualLogger/VisualLogger.h"
#include "System/NeonTickSubsystem.h"
#include "System/NeonDownedGlobalSettings.h"
#include "System/NeonDownedSettings.h"
#include "HAL/IConsoleManager.h"
#include "Tools/NeonLogSetting.h"

FName ANeonCharacterBase::AbilitySystemComponentName(TEXT("AbilitySystemComponent"));

ANeonCharacterBase::ANeonCharacterBase(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	MotionWarpingComponent = CreateDefaultSubobject<UMotionWarpingComponent>(TEXT("Motion Warping"));
	MotionWarpingComponent->bSearchForWindowsInAnimsWithinMontages = true;
	HealthComponent = CreateDefaultSubobject<ULyraHealthComponent>(TEXT("HealthComponent"));
	//HitComponent = CreateDefaultSubobject<UNeonHitComponent>(TEXT("HitComponent"));
	HitReactionComponent = CreateDefaultSubobject<UHitReactionComponent>(TEXT("HitReactionComponent"));

	AbilitySystemComponent = ObjectInitializer.CreateDefaultSubobject<ULyraAbilitySystemComponent>(this, AbilitySystemComponentName);
	AbilitySystemComponent->SetIsReplicated(true);
	AbilitySystemComponent->SetReplicationMode(EGameplayEffectReplicationMode::Mixed);

	// These attribute sets will be detected by AbilitySystemComponent::InitializeComponent. Keeping a reference so that the sets don't get garbage collected before that.
	HealthSet = CreateDefaultSubobject<ULyraHealthSet>(TEXT("HealthSet"));
	CombatSet = CreateDefaultSubobject<ULyraCombatSet>(TEXT("CombatSet"));

	bIsAlive = true;
	DefaultSightCollisionChannel = ECollisionChannel::ECC_Visibility;

	// ProneCapsuleCollisionComponent
	ProneCapsule = CreateDefaultSubobject<UCapsuleComponent>(TEXT("ProneCapsule"));
	if (ProneCapsule)
	{
		ProneCapsule->AttachToComponent(GetRootComponent(), FAttachmentTransformRules::KeepRelativeTransform);
		ProneCapsule->SetRelativeRotation(FRotator(90.f, 0.f, 0.f));
		ProneCapsule->InitCapsuleSize(30.f, 95.f);
		ProneCapsule->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		ProneCapsule->bReceivesDecals = false;
		ProneCapsule->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
		ProneCapsule->SetShouldUpdatePhysicsVolume(true);
		// ProneCapsuleCollisionComponent->bShouldUpdatePhysicsVolume = true;
		// ProneCapsuleCollisionComponent->bCheckAsyncSceneOnMove = false;
		ProneCapsule->SetCanEverAffectNavigation(false);
		ProneCapsule->bDynamicObstacle = true;
		ProneCapsule->Deactivate();

		UNeonCharacterMovementComponentBase* NeonCharacterMovementComponentBase = Cast<UNeonCharacterMovementComponentBase>(GetCharacterMovement());
		if (NeonCharacterMovementComponentBase != nullptr)
		{
			ProneCapsule->SetRelativeLocation(FVector(0, 0, -NeonCharacterMovementComponentBase->ProneHalfHeight), false);
		}
	}

	CharacterDiveStepEvent.AddUniqueDynamic(this, &ThisClass::OnCharacterDiveStepEvent);
	PathRequestBlockedTags.AddTag(UGameplayTagsManager::Get().RequestGameplayTag(FName("AnimTag.Block.Input")));
	StopRequestBlockedTags.AddTag(UGameplayTagsManager::Get().RequestGameplayTag(FName("AnimTag.Block.Stop")));
}

void ANeonCharacterBase::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	// If we are not using root motion locomotion, we don't need to perform the copy here
	DOREPLIFETIME_CONDITION(ANeonCharacterBase, CharacterRotationMode, COND_SimulatedOnly);
	DOREPLIFETIME_CONDITION(ANeonCharacterBase, ControlRotationPack, COND_SimulatedOnly);

	DOREPLIFETIME_CONDITION(ANeonCharacterBase, NeonCharacterState, COND_SimulatedOnly);

	FDoRepLifetimeParams SharedParams;
	SharedParams.bIsPushBased = true;
	SharedParams.Condition = COND_None;
	DOREPLIFETIME_WITH_PARAMS_FAST(ANeonCharacterBase, CurrentOwnedBuffs, SharedParams);
	DOREPLIFETIME_WITH_PARAMS_FAST(ANeonCharacterBase, CurrentDamageTakenMultiplier, SharedParams);
	DOREPLIFETIME_WITH_PARAMS_FAST(ANeonCharacterBase, CurrentDamageDealtMultiplier, SharedParams);

	SharedParams.Condition = COND_SimulatedOnly;
	DOREPLIFETIME_WITH_PARAMS_FAST(ANeonCharacterBase, DiveCollisionHorizontaMeshOffset, SharedParams);
}

void ANeonCharacterBase::PostInitializeComponents()
{
	Super::PostInitializeComponents();
}

void ANeonCharacterBase::BeginPlay()
{
	Super::BeginPlay();

	// @TODO: support listen server
	if (GetMesh() && GetNetMode() == NM_ListenServer)
	{
		GetMesh()->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
	}

	if (bUseDefaultGaitGameplayTag)
	{
		SetGait4GameplayTag(DefaultGaitGameplayTag);
	}
	if (bUseDefaultRotationModeGameplayTag)
	{
		SetRotationMode4GameplayTagEx(DefaultPivotalGameplayTag);
	}
	if (bUseDefaultStanceGameplayTag)
	{
		SetStance4GameplayTag(DefaultStanceGameplayTag);
	}

	// if (GetLocalRole() == ROLE_SimulatedProxy)
	{
		// 注册1P/3P的Tag的委托事件
		RegisterAnimationTagCallback();
	}

	/*
	FTimerManagerTimerParameters TimerManagerTimerParameters;
	TimerManagerTimerParameters.bLoop = true;
	TimerManagerTimerParameters.bMaxOncePerFrame = true;
	TimerManagerTimerParameters.FirstDelay = -1.f;
	GetWorld()->GetTimerManager().SetTimer(TimerHandle0_001, this, &ANeonCharacterBase::OnTimer0_001, 0.001, TimerManagerTimerParameters);
	*/

	UNeonTickSubsystem* NeonTickSubsystem = UNeonTickSubsystem::Get(this);
	if (nullptr != NeonTickSubsystem)
	{
		NeonTickSubsystem->RegisterNeonCharacter(this);
	}

	if (SightPerceptionSockets.Num() > 0)
	{
		// 检查是否有命名对不上的socket名，如果有则提前剔除
		USkeletalMeshComponent* SKMesh = GetMesh();
		if (SKMesh)
		{
			// 遍历并过滤无效的 Socket
			for (int32 i = SightPerceptionSockets.Num() - 1; i >= 0; --i)
			{
				const FName& SocketName = SightPerceptionSockets[i];
				if (!SKMesh->DoesSocketExist(SocketName))
				{
					// 如果 Socket 不存在，移除该元素
					SightPerceptionSockets.RemoveAt(i);
					NEON_UE_LOG(this, LogNeonBase, Warning, TEXT("Socket %s in SightPerceptionSockets is not valid (%s)"), *SocketName.ToString(), *GetPathNameSafe(this));
				}
			}
		}
	}
}

void ANeonCharacterBase::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	// if (GetLocalRole() == ROLE_SimulatedProxy)
	{
		// 注册1P/3P的Tag的委托事件
		UnRegisterAnimationTagCallback();
	}

	UNeonTickSubsystem* NeonTickSubsystem = UNeonTickSubsystem::Get(this);
	if (nullptr != NeonTickSubsystem)
	{
		NeonTickSubsystem->UnRegisterNeonCharacter(this);
	}

	// GetWorld()->GetTimerManager().ClearTimer(TimerHandle0_001);

	ClearBuffWhenActorDestroy();
	Super::EndPlay(EndPlayReason);
}

void ANeonCharacterBase::PreReplication(IRepChangedPropertyTracker& ChangedPropertyTracker)
{
	Super::PreReplication(ChangedPropertyTracker);

	// We should use the montage created by the simulator itself, because onrep_ RootMotion cannot inherit, so it cannot continue...
	// 	if (RepRootMotion.Animation != nullptr)
	// 	{
	// 		if (ULyraAbilitySystemComponent* ASC = Cast<ULyraAbilitySystemComponent>(GetAbilitySystemComponent()))
	// 		{
	// 			if (ASC->GetSkillMontage() == Cast<UAnimMontage>(RepRootMotion.Animation))
	// 			{
	// 				RepRootMotion.Animation = nullptr;
	// 			}
	// 		}
	// 	}
}

void ANeonCharacterBase::OnRep_ReplicatedMovement()
{
	Super::OnRep_ReplicatedMovement();

	// 	if (IsPlayingNetworkedRootMotionMontage())
	// 	{
	// 		// Temporary solution: Perform parallel basic movement synchronization to avoid pulling and tugging (this is mainly aimed at synchronizing custom rotations and should currently be applied only to AI).
	// 		AActor::OnRep_ReplicatedMovement();
	// 	}
	// 	else if (!GetCharacterMovement() || !GetCharacterMovement()->CurrentRootMotion.HasActiveRootMotionSources()) // root motion sources
	// 	{
	// 		Super::OnRep_ReplicatedMovement();
	// 	}
}

UAbilitySystemComponent* ANeonCharacterBase::GetAbilitySystemComponent() const
{
	return AbilitySystemComponent;
}

void ANeonCharacterBase::PostInitProperties()
{
	Super::PostInitProperties();
}

#pragma region Damage

float ANeonCharacterBase::GetHealth()
{
	if (!HealthComponent)
	{
		return 0.f;
	}

	if (HealthComponent->IsDowned())
	{
		return HealthComponent->GetDownedHealth();
	}
	else
	{
		return HealthComponent->GetHealth();
	}
}

void ANeonCharacterBase::NotifyCharacterBuffStatusChange_Implementation(FBuffStatusNotify StatusNotify)
{
	if (UNeonBuffManagerSubsystem* BuffManagerSubsystem = UNeonBuffManagerSubsystem::Get(this))
	{
		if (UNeonBlueprintFunctionLibrary::GetPlayerIsStandaloneOrAutonomousProxy(this))
		{
			BuffManagerSubsystem->OnAutonomousCharacterBuffStatusChange.Broadcast(this, StatusNotify);
		}

		if (GetLocalRole() == ROLE_Authority)
		{
			BuffManagerSubsystem->OnServerCharacterBuffStatusChange.Broadcast(this, StatusNotify);
		}
	}
}

void ANeonCharacterBase::SetCurrentDealtDamageMultiplier(float InDamageMultiplier)
{
	if (HasAuthority())
	{
		if (!FMath::IsNearlyEqual(CurrentDamageDealtMultiplier, InDamageMultiplier))
		{
			CurrentDamageDealtMultiplier = InDamageMultiplier;
			MARK_PROPERTY_DIRTY_FROM_NAME(ANeonCharacterBase, CurrentDamageDealtMultiplier, this);
		}
	}
}

bool ANeonCharacterBase::GetCurrentPlayerIsEmptyHand()
{
	return GetNeonCharacterState().HasState(ENeonCharacterState::EmptyHand);
}

void ANeonCharacterBase::CharacterDead()
{
	bIsAlive = false;
	OnCharacterDeath.Broadcast(this);

	// 死亡时，注销所有感知源
	if (UAIPerceptionStimuliSourceComponent* StimuliSourceComponent = FindComponentByClass<UAIPerceptionStimuliSourceComponent>())
	{
		StimuliSourceComponent->UnregisterFromPerceptionSystem();
	}
}

void ANeonCharacterBase::CharacterResurrect()
{
	bIsAlive = true;
	OnCharacterResurrect.Broadcast(this);

	// 复活时，注册所有感知源
	if (UAIPerceptionStimuliSourceComponent* StimuliSourceComponent = FindComponentByClass<UAIPerceptionStimuliSourceComponent>())
	{
		StimuliSourceComponent->RegisterWithPerceptionSystem();
	}
}

bool ANeonCharacterBase::IsAlive() const
{
	return bIsAlive;
}

ULyraHealthComponent* ANeonCharacterBase::GetHealthComponent() const
{
	return HealthComponent;
}

// UNeonHitComponent* ANeonCharacterBase::GetHitComponent() const
// {
// 	return HitComponent;
// }

UHitReactionComponent* ANeonCharacterBase::GetHitReactionComponent()
{
	return HitReactionComponent;
}

void ANeonCharacterBase::SetHealth(float NewValue)
{
	if (AbilitySystemComponent && HealthSet)
	{
		HealthSet->SetHealth(NewValue);
	}
}

bool ANeonCharacterBase::IsBodyPartCanBePenetrate(int32 HitLevel, const FName& BoneName)
{
	if (HitReactionComponent)
	{
		return HitReactionComponent->IsBodyPartCanBePenetrate(HitLevel, BoneName);
	}
	return true;
}

bool ANeonCharacterBase::CanApplyBurningBuff(const FName& BoneName)
{
	if (HitReactionComponent)
	{
		return !HitReactionComponent->IsDismemberOrDestructiblePart(BoneName);
	}
	return true;
}

bool ANeonCharacterBase::IsDowned() const
{
	if (HealthComponent)
	{
		return HealthComponent->IsDowned();
	}
	return false;
}

void ANeonCharacterBase::AddBuff(UNeonBuffBase* Buff)
{
	if (IsValid(Buff))
	{
		FBuffReplicationData BuffData = UNeonBuffBase::ToReplicationData(Buff);

		int32 ExistingIndex = CurrentOwnedBuffs.IndexOfByPredicate(
			[&](const FBuffReplicationData& ExistingBuff)
			{
				return ExistingBuff.BuffType == Buff->BuffType;
			});

		if (ExistingIndex != INDEX_NONE)
		{
			// 找到了，更新数据
			CurrentOwnedBuffs[ExistingIndex] = BuffData;
		}
		else
		{
			// 没找到，添加新的
			CurrentOwnedBuffs.Add(BuffData);
			UpdateDamageMultiplier();
		}

		MARK_PROPERTY_DIRTY_FROM_NAME(ANeonCharacterBase, CurrentOwnedBuffs, this)
	}
}

void ANeonCharacterBase::RemoveBuff(UNeonBuffBase* Buff)
{
	if (UNeonBlueprintFunctionLibrary::GetPlayerIsPureDSNotAListenServer(this) && IsValid(Buff))
	{
		CurrentOwnedBuffs.RemoveAll([Buff](const FBuffReplicationData& BuffData)
		{
			return BuffData.BuffType == Buff->BuffType;
		});
		UpdateDamageMultiplier();
		MARK_PROPERTY_DIRTY_FROM_NAME(ANeonCharacterBase, CurrentOwnedBuffs, this)
	}
}

void ANeonCharacterBase::OnRep_CurrentOwnedBuffs()
{
	if (GetLocalRole() != ROLE_Authority)
	{
		// 找出需要移除的Buff
		TArray<ENeonBuffType> BuffsToRemove;
		for (auto& Pair : ClientCurrentOwnedBuffsMap)
		{
			bool Found = false;
			for (const FBuffReplicationData& BuffData : CurrentOwnedBuffs)
			{
				if (BuffData.BuffType == Pair.Key)
				{
					Found = true;
					break;
				}
			}
			if (!Found)
			{
				BuffsToRemove.Add(Pair.Key);
			}
		}

		// 移除不存在的Buff
		for (ENeonBuffType BuffType : BuffsToRemove)
		{
			if (UNeonBuffBase* Buff = ClientCurrentOwnedBuffsMap[BuffType])
			{
				Buff->OnBuffRemoved(&Buff->CurrentBuffContext);
				Buff->ConditionalBeginDestroy();
			}
			ClientCurrentOwnedBuffsMap.Remove(BuffType);
		}

		// 添加或更新Buff
		for (FBuffReplicationData& BuffData : CurrentOwnedBuffs)
		{
			if (!ClientCurrentOwnedBuffsMap.Contains(BuffData.BuffType))
			{
				// 添加新Buff
				if (BuffData.BuffClass)
				{
					if (UNeonBuffBase* NewBuff = NewObject<UNeonBuffBase>(this, BuffData.BuffClass))
					{
						UNeonBuffBase::FromReplicationData(NewBuff, BuffData);
						NewBuff->OnBuffApplied(&BuffData.BuffContext);
						ClientCurrentOwnedBuffsMap.Add(BuffData.BuffType, NewBuff);
					}
				}
			}
			else
			{
				// 更新现有Buff
				if (UNeonBuffBase* ExistingBuff = ClientCurrentOwnedBuffsMap[BuffData.BuffType])
				{
					if (ExistingBuff->AddID != BuffData.AddID)
					{
						ExistingBuff->OnBuffApplied(&BuffData.BuffContext);
					}
					UNeonBuffBase::FromReplicationData(ExistingBuff, BuffData);
				}
			}
		}
	}
}

void ANeonCharacterBase::ClearBuffWhenActorDestroy()
{
	if (UNeonBuffManagerSubsystem* BuffManager = UNeonBuffManagerSubsystem::Get(this))
	{
		FBuffContext NewBuffContext;
		BuffManager->RemoveAllBuffs(this, &NewBuffContext);
	}

	for (auto& Pair : ClientCurrentOwnedBuffsMap)
	{
		if (IsValid(Pair.Value))
		{
			Pair.Value->OnBuffRemoved(&Pair.Value->CurrentBuffContext);
			Pair.Value->ConditionalBeginDestroy();
		}
	}
}

void ANeonCharacterBase::OnRep_CurrentDamageTakenMultiplier()
{
}

void ANeonCharacterBase::OnRep_CurrentDamageDealtMultiplier()
{
}

void ANeonCharacterBase::UpdateDamageMultiplier()
{
	if (GetLocalRole() != ROLE_Authority) return;

	float NewMultiplier = 1.0f;

	// 遍历所有buff计算总增伤
	if (UNeonBuffManagerSubsystem* BuffManager = UNeonBuffManagerSubsystem::Get(this))
	{
		if (const FNeonBuffContainer* BuffContainer = BuffManager->GetBuffContainer(this))
		{
			for (const auto& BuffPair : BuffContainer->BuffMap)
			{
				if (UNeonBuffBase* Buff = BuffPair.Value)
				{
					NewMultiplier *= Buff->DamageMultiplier;
				}
			}
		}
	}

	if (!FMath::IsNearlyEqual(CurrentDamageTakenMultiplier, NewMultiplier))
	{
		CurrentDamageTakenMultiplier = NewMultiplier;
		MARK_PROPERTY_DIRTY_FROM_NAME(ANeonCharacterBase, CurrentDamageTakenMultiplier, this);
	}
}


void ANeonCharacterBase::OnCharacterRotationYawChanged(uint16 InRotationYaw)
{
}

UAISense_Sight::EVisibilityResult ANeonCharacterBase::CanBeSeenFrom(const FCanBeSeenFromContext& Context, FVector& OutSeenLocation, int32& OutNumberOfLoSChecksPerformed,
                                                                    int32& OutNumberOfAsyncLosCheckRequested, float& OutSightStrength, int32* UserData/* = nullptr*/,
                                                                    const FOnPendingVisibilityQueryProcessedDelegate* Delegate/* = nullptr*/)
{
	do
	{
		const ANeonAICharacter* SightSourceAICharacter = Cast<ANeonAICharacter>(Context.IgnoreActor);
		if (!SightSourceAICharacter)
		{
			break;
		}
		AAIController* AIController = Cast<AAIController>(SightSourceAICharacter->GetController());
		if (!AIController)
		{
			break;
		}
		UNeonAIPerceptionComponent* PerceptionComponent = Cast<UNeonAIPerceptionComponent>(AIController->GetPerceptionComponent());
		if (!PerceptionComponent)
		{
			break;
		}

		// 判断天眼逻辑
		const FVector MyCharacterLocation = GetPawnViewLocation();
		if (PerceptionComponent->IsTargetLocationInSkyEyeRange(MyCharacterLocation))
		{
			return UAISense_Sight::EVisibilityResult::Visible;
		}
	}
	while (0);
	
	static const FName NAME_AILineOfSight = FName(TEXT("AILineOfSight"));
	//FHitResult HitResult;
	TArray<FHitResult> OutHitResults;
	USkeletalMeshComponent* SKMesh = GetMesh();
	UWorld* World = GetWorld();
	const FCollisionQueryParams QueryParams = FCollisionQueryParams(SCENE_QUERY_STAT(NAME_AILineOfSight), true, Context.IgnoreActor);
	if (SightPerceptionSockets.Num() > 0 && SKMesh && World)
	{
		// 按Socket去计算是否看到
		for (const FName& SocketName : SightPerceptionSockets)
		{
			const FVector& SocketLocation = GetMesh()->GetSocketLocation(SocketName);

			const bool bHitSocket = World->LineTraceMultiByChannel(OutHitResults, Context.ObserverLocation, SocketLocation, DefaultSightCollisionChannel, QueryParams,
			                                                       FCollisionResponseParams::DefaultResponseParam);

			//const bool bHitSocket = World->LineTraceSingleByChannel(HitResult, Context.ObserverLocation, SocketLocation
			//	, DefaultSightCollisionChannel, FCollisionQueryParams(SCENE_QUERY_STAT(NAME_AILineOfSight), true, Context.IgnoreActor));
			OutNumberOfLoSChecksPerformed++;
			//if (bHitSocket)
			{
				for (FHitResult& HitResult : OutHitResults)
				{
					if (HitResult.GetActor() && HitResult.GetActor()->IsOwnedBy(this))
					{
						OutSeenLocation = GetActorLocation();
						OutSightStrength = 1;

						return UAISense_Sight::EVisibilityResult::Visible;
					}
				}
			}
		}
	}
	else
	{
		// 按Actor位置去计算是否看到
		const bool bHit = World->LineTraceMultiByChannel(OutHitResults, Context.ObserverLocation, GetActorLocation(), DefaultSightCollisionChannel, QueryParams,
		                                                 FCollisionResponseParams::DefaultResponseParam);
		//const bool bHitSocket = World->LineTraceSingleByChannel(HitResult, Context.ObserverLocation, GetActorLocation()
		//	, DefaultSightCollisionChannel, FCollisionQueryParams(SCENE_QUERY_STAT(NAME_AILineOfSight), true, Context.IgnoreActor));
		OutNumberOfLoSChecksPerformed++;
		//if (bHit)
		{
			for (FHitResult& HitResult : OutHitResults)
			{
				if (HitResult.GetActor() && HitResult.GetActor()->IsOwnedBy(this))
				{
					OutSeenLocation = GetActorLocation();
					OutSightStrength = 1;

					return UAISense_Sight::EVisibilityResult::Visible;
				}
			}
		}
	}

	OutSightStrength = 0;
	return UAISense_Sight::EVisibilityResult::NotVisible;
}

void ANeonCharacterBase::MulticastExecuteGameplayCue_Implementation(const FGameplayTag& GameplayCueTag,
                                                                    const FGameplayCueParameters& Parameters)
{
	// 在所有客户端执行效果
	if (UNeonCustomGameplayCueManager* GCManager =
		UNeonCustomGameplayCueManager::Get(GetWorld()))
	{
		GCManager->ExecuteGameplayCueForActor(this,
		                                      GameplayCueTag, Parameters);
	}
}

void ANeonCharacterBase::MulticastAddGameplayCue_Implementation(const FGameplayTag& GameplayCueTag,
                                                                const FGameplayCueParameters& Parameters)
{
	if (UNeonCustomGameplayCueManager* GCManager =
		UNeonCustomGameplayCueManager::Get(GetWorld()))
	{
		GCManager->AddGameplayCueToActor(this,
		                                 GameplayCueTag, Parameters);
	}
}

void ANeonCharacterBase::MulticastRemoveGameplayCue_Implementation(const FGameplayTag& GameplayCueTag)
{
	if (UNeonCustomGameplayCueManager* GCManager =
		UNeonCustomGameplayCueManager::Get(GetWorld()))
	{
		GCManager->RemoveGameplayCueFromActor(this, GameplayCueTag);
	}
}

FNeonDamageResult ANeonCharacterBase::ReceiveDamage(const FNeonDamageContext& DamageContext)
{
	if (nullptr != AbilitySystemComponent)
	{
		// 飞扑无敌帧
		if (AbilitySystemComponent->HasMatchingGameplayTag(UNeonGameplayGlobalGameSetting::GetStatusTagMovementDiveGod()))
		{
			return FNeonDamageResult();
		}
	}
	ULyraHealthComponent* HC = GetHealthComponent();
	const bool bIsDowned = HC && HC->IsDowned();

	FNeonDamageContext LocalDamageContext = DamageContext;
	float TmpCurrentHealth = GetHealth();
	NEON_UE_LOG(this, LogNeonDamage, Log, TEXT("[Damage-Start] %s(Role:%d,Loc:%s,Rot:%s) DamageContext: %s, Health:%.2f, IsAlive:%d"),
		*GetNameSafe(this), GetLocalRole(), *GetActorLocation().ToString(), *GetActorRotation().ToString(), *DamageContext.ToString(), TmpCurrentHealth, bIsAlive);
	if (HitReactionComponent)
	{
		if (bIsDowned)
		{
			// 不能修改const，复制了一个DamageContext来改
			const UNeonDownedSettings* DownedSettings = UNeonDownedGlobalSettings::Get()->DownedSettingsAsset.LoadSynchronous();
			const float DownedMultiplier = DownedSettings ? DownedSettings->DownedDamageMultiplier : 2.f;
			LocalDamageContext.Damage *= DownedMultiplier;
		}
		FNeonDamageResult DamageResult = HitReactionComponent->ReceiveDamage(LocalDamageContext);

		// 临时先用GE，后面逐步改回取消GE的模式
		if (DamageResult.ActualDamage > TmpCurrentHealth)
			DamageResult.ActualDamage = TmpCurrentHealth + 0.1f;

		if (DamageResult.ActualDamage > 0.f)
		{
			if (!bIsDowned)
			{
				// 判断当前是否能触发一次免死
				if (CanTriggerCheatDeath())
				{
					DamageResult.ActualDamage = TmpCurrentHealth - 1.f; // 留1点血
				}
				ApplyDamageToSelf(LocalDamageContext, DamageResult.ActualDamage);
			}
			else
			{
				// 倒地期间改为扣除倒地生命值
				ApplyDownedDamageToSelf(LocalDamageContext, DamageResult.ActualDamage);
			}
		}
		NEON_UE_LOG(this, LogNeonDamage, Log, TEXT("[Damage-End] %s(Role:%d) DamageResult: %s, IsAlive:%d"), *GetNameSafe(this), GetLocalRole(), *DamageResult.ToString(), bIsAlive);

		//增加武器需要上报的伤害
		if (DamageContext.DamageCauser.Get())
		{
			if (ALyraCharacter* CharacterCauser = Cast<ALyraCharacter>(DamageContext.DamageCauser.Get()))
			{
				if (UNeonShootWeaponInstance* ShootWeaponInstance = Cast<UNeonShootWeaponInstance>(
					CharacterCauser->GetMainHandActiveEquipmentInstance()))
				{
					ShootWeaponInstance->RefreshHitDamageDetail(DamageResult,this,CharacterCauser);
					
				}
			}
		}

		return DamageResult;
	}
	else
	{
		NEON_UE_LOG(this, LogNeonDamage, Error, TEXT("[DamageReaction] %s ReceiveDamage error, HitReactionComponent is null!"), *GetNameSafe(this));
		return FNeonDamageResult();
	}
}

bool ANeonCharacterBase::CanTriggerCheatDeath()
{
	// 当前是否有免死状态
	bool bCanTriggerCheatDeath = AbilitySystemComponent && AbilitySystemComponent->HasMatchingGameplayTag(UNeonGameplayGlobalGameSetting::GetStatusTagCheatDeath());
	// 通知GA CheatDeath免死已经触发
	if (bCanTriggerCheatDeath)
	{
		if (UGameplayMessageSubsystem::HasInstance(this))
		{
			FLyraVerbMessage LyraVerbMessage;
			LyraVerbMessage.Instigator = this;
			UGameplayMessageSubsystem& MessageSubsystem = UGameplayMessageSubsystem::Get(this);
			MessageSubsystem.BroadcastMessage(UNeonGameplayGlobalGameSetting::GetTriggerTagCheatDeath(), LyraVerbMessage);
		}
	}
	return bCanTriggerCheatDeath;
}

void ANeonCharacterBase::ApplyDamageToSelf(const FNeonDamageContext& DamageContext, float Damage)
{
	if (!AbilitySystemComponent)
		return;

	UGameplayEffect* DamageEffect = NewObject<UGameplayEffect>();
	DamageEffect->DurationPolicy = EGameplayEffectDurationType::Instant;

	FGameplayModifierInfo DamageInfo;
	DamageInfo.Attribute = ULyraHealthSet::GetDamageAttribute();
	DamageInfo.ModifierOp = EGameplayModOp::Additive;
	DamageInfo.ModifierMagnitude = FScalableFloat(Damage);
	DamageEffect->Modifiers.Add(DamageInfo);

	FGameplayEffectContextHandle EffectContext = AbilitySystemComponent->MakeEffectContext();
	EffectContext.AddInstigator(DamageContext.Instigator.Get(), DamageContext.DamageCauser.Get());

	if (DamageContext.DamageHitResult.bBlockingHit)
	{
		EffectContext.AddHitResult(DamageContext.DamageHitResult);
	}

	FGameplayEffectSpec DamageSpec(DamageEffect, EffectContext, 1.0f);
	AbilitySystemComponent->ApplyGameplayEffectSpecToSelf(DamageSpec);
}

// 倒地生命值扣减
void ANeonCharacterBase::ApplyDownedDamageToSelf(const FNeonDamageContext& DamageContext, float Damage)
{
	if (!AbilitySystemComponent)
		return;

	UGameplayEffect* DownedDamageEffect = NewObject<UGameplayEffect>();
	DownedDamageEffect->DurationPolicy = EGameplayEffectDurationType::Instant;

	FGameplayModifierInfo ModInfo;
	ModInfo.Attribute = ULyraHealthSet::GetDownedHealthAttribute();
	ModInfo.ModifierOp = EGameplayModOp::Additive;
	ModInfo.ModifierMagnitude = FScalableFloat(-Damage); // 直接扣减倒地生命值
	DownedDamageEffect->Modifiers.Add(ModInfo);

	FGameplayEffectContextHandle EffectContext = AbilitySystemComponent->MakeEffectContext();
	EffectContext.AddInstigator(DamageContext.Instigator.Get(), DamageContext.DamageCauser.Get());
	if (DamageContext.DamageHitResult.bBlockingHit)
	{
		EffectContext.AddHitResult(DamageContext.DamageHitResult);
	}

	FGameplayEffectSpec Spec(DownedDamageEffect, EffectContext, 1.0f);
	AbilitySystemComponent->ApplyGameplayEffectSpecToSelf(Spec);
}

void ANeonCharacterBase::Jump()
{
	// 在起跳时记录位置
	if (UNeonCharacterMovementComponentBase* NeonMovement = Cast<UNeonCharacterMovementComponentBase>(GetCharacterMovement()))
	{
		NeonMovement->RecordJumpStartLocation();
	}
	
	OnJumped_Implementation();
}

#pragma endregion

#pragma region Rotation
void ANeonCharacterBase::OnRep_CharacterRotationMode()
{
	OnCharacterRotationModeChanged(CharacterRotationMode);
}

void ANeonCharacterBase::OnRep_ControlRotation()
{
	// View components
	const uint16 theViewPitch = (ControlRotationPack & 65535);
	const uint16 theViewYaw = (ControlRotationPack >> 16);

	// Convert to rotator
	SimulateControlRotation.Pitch = FRotator::DecompressAxisFromShort(theViewPitch);
	SimulateControlRotation.Yaw = FRotator::DecompressAxisFromShort(theViewYaw);
}

bool ANeonCharacterBase::OnCharacterRotationModeChanged(const ECharacterRotationMode InCharacterRotationMode, bool bNotify)
{
	UpdateCharacterRotationModeFrame = GFrameCounter;

	// Cache current rotation mode
	LastCharacterRotationMode = CharacterRotationMode;

	// Cache new rotation mode
	CharacterRotationMode = InCharacterRotationMode;

	// 	UE_LOG(LogVirtualMotionMatching, Warning, TEXT("%d, %hs, Last Rot: %s, NewRot: %s"), GFrameCounter, __FUNCTION__
	// 	, *UEnum::GetValueAsString(LastCharacterRotationMode)
	// 	, *UEnum::GetValueAsString(CharacterRotationMode));

	// If is bound delegate, we should notify it.
	if (bNotify && CharacterRotationModeDelegate.IsBound())
	{
		CharacterRotationModeDelegate.Broadcast(CharacterRotationMode, LastCharacterRotationMode);
	}
	// 	else if (GetLocalRole() == ROLE_SimulatedProxy)
	// 	{
	// 		if (UVMM_AnimInstance* AnimInstance = Cast<UVMM_AnimInstance>(GetMesh()->GetAnimInstance()))
	// 		{
	// 			AnimInstance->UpdateLocomotionData();
	// 		}
	// 	}

	// Success
	return true;
}


void ANeonCharacterBase::FaceRotation(FRotator InControlRotation, float InDeltaTime)
{
	Super::FaceRotation(InControlRotation, InDeltaTime);

	// If is server face, we will replicated rotation to simulate
	if (GetNetMode() != NM_Standalone && HasAuthority())
	{
		// Compress rotation down to 2 - 4 bytes
		ControlRotationPack = UCharacterMovementComponent::PackYawAndPitchTo32(InControlRotation.Yaw, InControlRotation.Pitch);
		MARK_PROPERTY_DIRTY_FROM_NAME(ANeonCharacterBase, ControlRotationPack, this);
	}

	// Call face rotation delegate
	if (FaceRotationDelegate.IsBound())
	{
		FaceRotationDelegate.Broadcast(InDeltaTime, InControlRotation);
	}
}

bool ANeonCharacterBase::SetRotationMode4GameplayTagEx(const FGameplayTag& RotationModeGameplayTag, bool bForce)
{
	bool bResult = false;

	ECharacterRotationMode OldCharacterRotationMode = CharacterRotationMode;

	if (bForce)
	{
		bResult = SetRotationMode4GameplayTag(RotationModeGameplayTag);
	}
	else
	{
		if (RotationModeGameplayTag == DefaultPivotalGameplayTag)
		{
			if (!(NeonCharacterState.bHoldGun || NeonCharacterState.bDive || NeonCharacterState.bThrowingGrenade || NeonCharacterState.bSkillADS))
			{
				bResult = SetRotationMode4GameplayTag(RotationModeGameplayTag);
			}
		}
		else
		{
			bResult = SetRotationMode4GameplayTag(RotationModeGameplayTag);
		}
	}
	return bResult;
}

bool ANeonCharacterBase::SetRotationMode4GameplayTag(const FGameplayTag& RotationModeGameplayTag)
{
	// Check the new rotation mode is valid

	/*
	if (CurrentRotationModeGameplayTag == RotationModeGameplayTag)
	{
		return false;
	}
	*/

	if (!RotationModeGameplayTag.IsValid())
	{
		return false;
	}

	const uint64 DeltaFrame = GFrameCounter - UpdateCharacterRotationModeFrame;
	if (DeltaFrame <= 1)
	{
		return false;
	}

	bRotationModeGameplayTagDirty = true;
	DesiredRotationModeGameplayTag = RotationModeGameplayTag;

#if ENABLE_VISUAL_LOG
	UE_VLOG(this, LogNeonBase, Log,
	        TEXT("VMM->SetRotationMode4GameplayTag->GFrameCounter:%lld, RotationMode-->LastRotationModeGameplayTag:%s, CurrentRotationModeGameplayTag:%s, DesiredRotationModeGameplayTag:%s"),
	        GFrameCounter, *LastRotationModeGameplayTag.ToString(), *CurrentRotationModeGameplayTag.ToString(), *DesiredRotationModeGameplayTag.ToString());
#endif

	if (bLocomotionLogDebug)
	{
		NEON_UE_LOG(this, LogNeonBase, Log,
		       TEXT("VMM->SetRotationMode4GameplayTag->GFrameCounter:%lld, RotationMode-->LastRotationModeGameplayTag:%s, CurrentRotationModeGameplayTag:%s, DesiredRotationModeGameplayTag:%s"),
		       GFrameCounter, *LastRotationModeGameplayTag.ToString(), *CurrentRotationModeGameplayTag.ToString(), *DesiredRotationModeGameplayTag.ToString());
	}

	return true;
}

bool ANeonCharacterBase::OnRotationModeChanged(const FGameplayTag& RotationModeGameplayTag, bool bNotify)
{
	UAbilitySystemComponent* ASC = GetAbilitySystemComponent();
	if (nullptr == ASC)
	{
		return false;
	}

	if (ASC->HasMatchingGameplayTag(RotationModeGameplayTag))
	{
		// @muchen：保底设置当前的旋转模式标签，就算ASC已经包含步态标签，也要确保CurrentRotationModeGameplayTag与之同步
		if (CurrentRotationModeGameplayTag != RotationModeGameplayTag)
		{
			CurrentRotationModeGameplayTag = RotationModeGameplayTag;
		}
		return false;
	}

	if (ASC->HasMatchingGameplayTag(CurrentRotationModeGameplayTag))
	{
		ASC->SetLooseGameplayTagCount(CurrentRotationModeGameplayTag, 0);

		// 网络复制, 删除Tag
		FGameplayTagContainer CurrentRotationModeGameplayTagContainer;
		CurrentRotationModeGameplayTagContainer.AddTag(CurrentRotationModeGameplayTag);
		ASC->RemoveMinimalReplicationGameplayTags(CurrentRotationModeGameplayTagContainer);
	}

	UpdateCharacterRotationModeFrame = GFrameCounter;

	// Cache current rotation mode
	LastRotationModeGameplayTag = CurrentRotationModeGameplayTag;

	// Cache new rotation mode
	CurrentRotationModeGameplayTag = RotationModeGameplayTag;

	ASC->AddLooseGameplayTag(CurrentRotationModeGameplayTag);
	// 网络复制, 添加Tag
	FGameplayTagContainer CurrentRotationModeGameplayTagContainer;
	CurrentRotationModeGameplayTagContainer.AddTag(CurrentRotationModeGameplayTag);
	ASC->AddMinimalReplicationGameplayTags(CurrentRotationModeGameplayTagContainer);

#if ENABLE_VISUAL_LOG
	UE_VLOG(this, LogNeonBase, Log, TEXT("OnRotationModeChanged->GFrameCounter:%lld, bHoldGun:%d,\n"
		        "Gait-->Current:%s, Last:%s,\n"
		        "Rotation-->Current:%s, Last:%s,\n"
		        "Stance-->Current:%s, Last:%s\n"
	        ),
	        GFrameCounter, GetNeonCharacterState().bHoldGun,
	        *CurrentGaitGameplayTag.ToString(), *LastGaitGameplayTag.ToString(),
	        *CurrentRotationModeGameplayTag.ToString(), *LastRotationModeGameplayTag.ToString(),
	        *CurrentStanceGameplayTag.ToString(), *LastStanceGameplayTag.ToString()
	);
#endif

	if (bLocomotionLogDebug)
	{
		NEON_UE_LOG(this, LogNeonBase, Log, TEXT("OnRotationModeChanged->GFrameCounter:%lld, bHoldGun:%d,\n"
			       "Gait-->Current:%s, Last:%s,"
			       "Rotation-->Current:%s, Last:%s,\n"
			       "Stance-->Current:%s, Last:%s\n"
		       ),
		       GFrameCounter, GetNeonCharacterState().bHoldGun,
		       *CurrentGaitGameplayTag.ToString(), *LastGaitGameplayTag.ToString(),
		       *CurrentRotationModeGameplayTag.ToString(), *LastRotationModeGameplayTag.ToString(),
		       *CurrentStanceGameplayTag.ToString(), *LastStanceGameplayTag.ToString()
		);
	}

	// UE_LOG(LogVirtualMotionMatching, Warning, TEXT("%d, %hs, Last Rot: %s, NewRot: %s"), GFrameCounter, __FUNCTION__
	//	, *LastRotationModeGameplayTag.ToString()
	// 	, *RotationModeGameplayTag.ToString());
	// Success
	return true;
}

bool ANeonCharacterBase::IsPivotalRotationMode4GameplayTag()
{
	UAbilitySystemComponent* ASC = GetAbilitySystemComponent();
	if (nullptr == ASC)
	{
		return false;
	}

	if (ASC->HasMatchingGameplayTag(DefaultPivotalGameplayTag))
	{
		return true;
	}
	return false;
}

bool ANeonCharacterBase::IsTargetedRotationMode4GameplayTag()
{
	UAbilitySystemComponent* ASC = GetAbilitySystemComponent();
	if (nullptr == ASC)
	{
		return false;
	}

	if (ASC->HasMatchingGameplayTag(DefaultPivotalGameplayTag))
	{
		return false;
	}
	return true;
}

TArray<FGameplayTag> ANeonCharacterBase::GetRotationModeGameplayTags()
{
	NEON_UE_LOG(this, LogNeonBase, Log, TEXT("ANeonCharacterBase::GetRotationModeGameplayTags - 未重写，返回空数组"));
	return TArray<FGameplayTag>();
}

FRotator ANeonCharacterBase::GetLookingRotation()
{
	// If is simulate proxy, we should convert rotation pack
	if (GetLocalRole() == ROLE_SimulatedProxy)
	{
		return SimulateControlRotation;
	}

	// Return the result
	return GetControlRotation();
}

const FRotator ANeonCharacterBase::GetCharacterRotation() const
{
	return GetActorRotation();
}
#pragma endregion


#pragma region Stance
bool ANeonCharacterBase::CanCrouch() const
{
	// Check the parent condition
	if (Super::CanCrouch() == false)
	{
		return false;
	}

	// Check the movement state
	if (GetCharacterMovement() && !GetCharacterMovement()->IsMovingOnGround())
	{
		return false;
	}

	// Return the result
	return true;
}

TArray<FGameplayTag> ANeonCharacterBase::GetStanceGameplayTags()
{
	NEON_UE_LOG(this, LogNeonBase, Log, TEXT("ANeonCharacterBase::GetStanceGameplayTags - 未重写，返回空数组"));
	return TArray<FGameplayTag>();
}

bool ANeonCharacterBase::SetStance4GameplayTag(FGameplayTag NewStance)
{
	if (NewStance.IsValid()/* && CurrentStanceGameplayTag != NewStance*/)
	{
		UAbilitySystemComponent* ASC = GetAbilitySystemComponent();
		if (nullptr == ASC)
		{
			return false;
		}

		DesiredStanceGameplayTag = NewStance;

		bStanceGameplayTagDirty = true;

#if ENABLE_VISUAL_LOG
		UE_VLOG(this, LogNeonBase, Log, TEXT("VMM->SetStance4GameplayTag->GFrameCounter:%lld, Stance-->LastStanceGameplayTag:%s, CurrentStanceGameplayTag:%s, DesiredStanceGameplayTag:%s"),
		        GFrameCounter, *LastStanceGameplayTag.ToString(), *CurrentStanceGameplayTag.ToString(), *DesiredStanceGameplayTag.ToString());
#endif
		if (bLocomotionLogDebug)
		{
			NEON_UE_LOG(this, LogNeonBase, Log, TEXT("VMM->SetStance4GameplayTag->GFrameCounter:%lld, Stance-->LastStanceGameplayTag:%s, CurrentStanceGameplayTag:%s, DesiredStanceGameplayTag:%s"),
			       GFrameCounter, *LastStanceGameplayTag.ToString(), *CurrentStanceGameplayTag.ToString(), *DesiredStanceGameplayTag.ToString());
		}
	}

	return true;
}

void ANeonCharacterBase::OnStanceGameplayTagChanged(FGameplayTag NewStance)
{
	UAbilitySystemComponent* ASC = GetAbilitySystemComponent();
	if (nullptr == ASC)
	{
		return;
	}

	if (ASC->HasMatchingGameplayTag(NewStance))
	{
		// @muchen：保底设置当前的姿态标签，就算ASC已经包含姿态标签，也要确保CurrentStanceGameplayTag与之同步
		if (CurrentStanceGameplayTag != NewStance)
		{
			CurrentStanceGameplayTag = NewStance;
		}
		return;
	}

	if (ASC->HasMatchingGameplayTag(CurrentStanceGameplayTag))
	{
		ASC->SetLooseGameplayTagCount(CurrentStanceGameplayTag, 0);

		// 网络复制, 删除Tag
		FGameplayTagContainer CurrentStanceGameplayTagContainer;
		CurrentStanceGameplayTagContainer.AddTag(CurrentStanceGameplayTag);
		ASC->RemoveMinimalReplicationGameplayTags(CurrentStanceGameplayTagContainer);
	}

	LastStanceGameplayTag = CurrentStanceGameplayTag;
	CurrentStanceGameplayTag = NewStance;

	ASC->AddLooseGameplayTag(CurrentStanceGameplayTag);
	// 添加复制Tag
	FGameplayTagContainer CurrentStanceGameplayTagContainer;
	CurrentStanceGameplayTagContainer.AddTag(CurrentStanceGameplayTag);
	ASC->AddMinimalReplicationGameplayTags(CurrentStanceGameplayTagContainer);

#if ENABLE_VISUAL_LOG
	UE_VLOG(this, LogNeonBase, Log, TEXT("OnStanceGameplayTagChanged->GFrameCounter:%lld, bHoldGun:%d,\n"
		        "Gait-->Current:%s, Last:%s,\n"
		        "Rotation-->Current:%s, Last:%s,\n"
		        "Stance-->Current:%s, Last:%s\n"
	        ),
	        GFrameCounter, GetNeonCharacterState().bHoldGun,
	        *CurrentGaitGameplayTag.ToString(), *LastGaitGameplayTag.ToString(),
	        *CurrentRotationModeGameplayTag.ToString(), *LastRotationModeGameplayTag.ToString(),
	        *CurrentStanceGameplayTag.ToString(), *LastStanceGameplayTag.ToString()
	);
#endif
	if (bLocomotionLogDebug)
	{
		NEON_UE_LOG(this, LogNeonBase, Log, TEXT("OnStanceGameplayTagChanged->GFrameCounter:%lld, bHoldGun:%d,\n"
			       "Gait-->Current:%s, Last:%s,\n"
			       "Rotation-->Current:%s, Last:%s,\n"
			       "Stance-->Current:%s, Last:%s\n"
		       ),
		       GFrameCounter, GetNeonCharacterState().bHoldGun,
		       *CurrentGaitGameplayTag.ToString(), *LastGaitGameplayTag.ToString(),
		       *CurrentRotationModeGameplayTag.ToString(), *LastRotationModeGameplayTag.ToString(),
		       *CurrentStanceGameplayTag.ToString(), *LastStanceGameplayTag.ToString()
		);
	}

	if (CharacterStanceDelegate.IsBound())
	{
		CharacterStanceDelegate.Broadcast(this);
	}
	if (OnStanceChangedDelegate.IsBound())
	{
		OnStanceChangedDelegate.Broadcast(LastStanceGameplayTag, CurrentStanceGameplayTag);
	}
}

void ANeonCharacterBase::OnStartCrouch(float InHalfHeightAdjust, float InScaledHalfHeightAdjust)
{
	Super::OnStartCrouch(InHalfHeightAdjust, InScaledHalfHeightAdjust);

	SetStance4GameplayTag(UNeonGameplayGlobalGameSetting::GetLocomotionStanceCrouch());
}

void ANeonCharacterBase::OnEndCrouch(float InHalfHeightAdjust, float InScaledHalfHeightAdjust)
{
	Super::OnEndCrouch(InHalfHeightAdjust, InScaledHalfHeightAdjust);

	SetStance4GameplayTag(UNeonGameplayGlobalGameSetting::GetLocomotionStanceStand());
}
#pragma endregion


#pragma region Gait
void ANeonCharacterBase::SetGait4GameplayTag(const FGameplayTag& GaitGameplayTag, bool bGaitDelegate)
{
	/*
	if (CurrentGaitGameplayTag == GaitGameplayTag)
	{
		return;
	}
	*/

	bGaitGameplayTagDirty = true;
	DesiredGaitGameplayTag = GaitGameplayTag;

	// OnGaitGameplayTagChanged(GaitGameplayTag, bGaitDelegate);

#if ENABLE_VISUAL_LOG
	UE_VLOG(this, LogNeonBase, Log, TEXT("VMM->SetGait4GameplayTag GFrameCounter:%lld, GaitMode-->CurrentGaitGameplayTag:%s, LastGaitGameplayTag:%s, DesiredGaitGameplayTag:%s"),
	        GFrameCounter, *CurrentGaitGameplayTag.ToString(), *LastGaitGameplayTag.ToString(), *DesiredGaitGameplayTag.ToString());
#endif

	if (bLocomotionLogDebug)
	{
		NEON_UE_LOG(this, LogNeonBase, Log, TEXT("VMM->SetGait4GameplayTag GFrameCounter:%lld, GaitMode-->CurrentGaitGameplayTag:%s, LastGaitGameplayTag:%s, DesiredGaitGameplayTag:%s"),
		       GFrameCounter, *CurrentGaitGameplayTag.ToString(), *LastGaitGameplayTag.ToString(), *DesiredGaitGameplayTag.ToString());
	}
}


void ANeonCharacterBase::OnGaitGameplayTagChanged(const FGameplayTag& GaitGameplayTag, bool bGaitDelegate)
{
	UAbilitySystemComponent* ASC = GetAbilitySystemComponent();
	if (nullptr == ASC)
	{
		return;
	}

	if (ASC->HasMatchingGameplayTag(GaitGameplayTag))
	{
		// @muchen：保底设置当前的步态标签，就算ASC已经包含步态标签，也要确保CurrentGaitGameplayTag与之同步
		if (CurrentGaitGameplayTag != GaitGameplayTag)
		{
			CurrentGaitGameplayTag = GaitGameplayTag;
		}
		
		return;
	}

	// ZLF TODO: CurrentGaitGameplayTag主要用于调试
	// 步态的设置应该是互斥的, Idle, Walk, Run, Sprint不能同时存在
	if (ASC->HasMatchingGameplayTag(CurrentGaitGameplayTag))
	{
		ASC->SetLooseGameplayTagCount(CurrentGaitGameplayTag, 0);
		// 网络复制, 删除Tag
		FGameplayTagContainer CurrentGaitGameplayTagContainer;
		CurrentGaitGameplayTagContainer.AddTag(CurrentGaitGameplayTag);
		ASC->RemoveMinimalReplicationGameplayTags(CurrentGaitGameplayTagContainer);
	}

	// ZLF TODO: 新版本使用Tag, 是使用Tag进行网络同步, 本地和远程触发会引起Tag的计数新增或者删除, 待修改实现
	// TODO: 修复Bug， OnRep 复制触发时，GaitAxis已被设置为新值，此时LasGaitAxis与GaitAxis相同
	LastGaitGameplayTag = CurrentGaitGameplayTag;
	CurrentGaitGameplayTag = GaitGameplayTag;

	ASC->AddLooseGameplayTag(CurrentGaitGameplayTag);
	// 网络复制, 删除Tag
	FGameplayTagContainer CurrentGaitGameplayTagContainer;
	CurrentGaitGameplayTagContainer.AddTag(CurrentGaitGameplayTag);
	ASC->AddMinimalReplicationGameplayTags(CurrentGaitGameplayTagContainer);

#if ENABLE_VISUAL_LOG
	UE_VLOG(this, LogNeonBase, Log, TEXT("OnGaitGameplayTagChanged->GFrameCounter:%lld, bHoldGun:%d,\n"
		        "Gait-->Current:%s, LastGait:%s,\n"
		        "Rotation-->Current:%s, Last:%s,\n"
		        "Stance-->Current:%s, Last:%s\n"
	        ),
	        GFrameCounter, GetNeonCharacterState().bHoldGun,
	        *CurrentGaitGameplayTag.ToString(), *LastGaitGameplayTag.ToString(),
	        *CurrentRotationModeGameplayTag.ToString(), *LastRotationModeGameplayTag.ToString(),
	        *CurrentStanceGameplayTag.ToString(), *LastStanceGameplayTag.ToString()
	);
#endif

	if (bLocomotionLogDebug)
	{
		NEON_UE_LOG(this, LogNeonBase, Log, TEXT("OnGaitGameplayTagChanged->GFrameCounter:%lld, bHoldGun:%d,\n"
			       "Gait-->Current:%s, Last:%s,\n"
			       "Rotation-->Current:%s, Last:%s,\n"
			       "Stance-->Current:%s, Last:%s\n"
		       ),
		       GFrameCounter, GetNeonCharacterState().bHoldGun,
		       *CurrentGaitGameplayTag.ToString(), *LastGaitGameplayTag.ToString(),
		       *CurrentRotationModeGameplayTag.ToString(), *LastRotationModeGameplayTag.ToString(),
		       *CurrentStanceGameplayTag.ToString(), *LastStanceGameplayTag.ToString()
		);
	}
}

TArray<FGameplayTag> ANeonCharacterBase::GetGaitGameplayTags()
{
	NEON_UE_LOG(this, LogNeonBase, Log, TEXT("ANeonCharacterBase::GetGaitGameplayTags - 未重写，返回空数组"));
	return TArray<FGameplayTag>();
}

#pragma endregion

#pragma region AnimationState
void ANeonCharacterBase::OnTimer0_001()
{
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
			// 这里之前是特殊逻辑, 收敛之后, 如果还有问题, 应该检查代码是否设置错误
			/*
			if (DesiredRotationModeGameplayTag == GetLocomotionRotationModePivotal())
			{

			}
			else
			{
				// 这个时候的旋转模式是靶向, 强切Walk
				DesiredGaitGameplayTag = GetLocomotionGaitModeWalk();
			}
			*/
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

#if ENABLE_VISUAL_LOG
	if (bLocomotionLogDebug)
	{
		UE_VLOG(this, LogNeonBase, Log, TEXT("LyraCharacter::OnTimer0_001_Start, GFrameCounter:%lld, bHoldGun:%d ->\n"
			"Gait-->Current:%s, Last:%s, Desired:%s\n"
			"Rotation-->Current:%s, Last:%s, Desired:%s\n"
			"Stance-->Current:%s, Last:%s, Desired:%s\n"
		),
			GFrameCounter, GetNeonCharacterState().bHoldGun,
			*CurrentGaitGameplayTag.ToString(), *LastGaitGameplayTag.ToString(), *DesiredGaitGameplayTag.ToString(),
			*CurrentRotationModeGameplayTag.ToString(), *LastRotationModeGameplayTag.ToString(), *DesiredRotationModeGameplayTag.ToString(),
			*CurrentStanceGameplayTag.ToString(), *LastStanceGameplayTag.ToString(), *DesiredStanceGameplayTag.ToString()
		);
	}
#endif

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


#if ENABLE_VISUAL_LOG
	if (bLocomotionLogDebug)
	{
		UE_VLOG(this, LogNeonBase, Log, TEXT("LyraCharacter::OnTimer0_001_End, GFrameCounter:%lld, bHoldGun:%d ->\n"
			"Gait-->Current:%s, Last:%s, Desired:%s\n"
			"Rotation-->Current:%s, Last:%s, Desired:%s\n"
			"Stance-->Current:%s, Last:%s, Desired:%s\n"
		),
			GFrameCounter, GetNeonCharacterState().bHoldGun,
			*CurrentGaitGameplayTag.ToString(), *LastGaitGameplayTag.ToString(), *DesiredGaitGameplayTag.ToString(),
			*CurrentRotationModeGameplayTag.ToString(), *LastRotationModeGameplayTag.ToString(), *DesiredRotationModeGameplayTag.ToString(),
			*CurrentStanceGameplayTag.ToString(), *LastStanceGameplayTag.ToString(), *DesiredStanceGameplayTag.ToString()
		);
	}
#endif

	if (bLocomotionLogDebug)
	{
		NEON_UE_LOG(this, LogNeonBase, Log, TEXT("LyraCharacter::OnTimer0_001_End, GFrameCounter:%lld, bHoldGun:%d ->\n"
			       "Gait-->Current:%s, Last:%s, Desired:%s\n"
			       "Rotation-->Current:%s, Last:%s, Desired:%s\n"
			       "Stance-->Current:%s, Last:%s, Desired:%s\n"
		       ),
		       GFrameCounter, GetNeonCharacterState().bHoldGun,
		       *CurrentGaitGameplayTag.ToString(), *LastGaitGameplayTag.ToString(), *DesiredGaitGameplayTag.ToString(),
		       *CurrentRotationModeGameplayTag.ToString(), *LastRotationModeGameplayTag.ToString(), *DesiredRotationModeGameplayTag.ToString(),
		       *CurrentStanceGameplayTag.ToString(), *LastStanceGameplayTag.ToString(), *DesiredStanceGameplayTag.ToString()
		);
	}

	UE_VLOG(GetCharacterMovement(), LogNeonCMC, Log, TEXT("%llu, %hs"), GFrameCounter, __FUNCTION__);
}

const FGameplayTag& ANeonCharacterBase::GetLocomotionGaitModeWalk()
{
	return UNeonGameplayGlobalGameSetting::GetLocomotionGaitModeWalk();
}

const FGameplayTag& ANeonCharacterBase::GetLocomotionRotationModePivotal()
{
	return UNeonGameplayGlobalGameSetting::GetLocomotionRotationModePivotal();
}

bool ANeonCharacterBase::NeonFindFloor(FVector& OutLocation, float CheckHeight)
{
	UCharacterMovementComponent* CharacterMovementComponent = GetCharacterMovement();
	if (nullptr == CharacterMovementComponent)
	{
		return false;
	}

	UCapsuleComponent* CapsuleComponentPtr = GetCapsuleComponent();
	if (nullptr == CapsuleComponentPtr)
	{
		return false;
	}

	float CapsuleHalfHeight = CapsuleComponentPtr->GetScaledCapsuleHalfHeight();
	float CapsuleRadius = CapsuleComponentPtr->GetScaledCapsuleRadius();
	FVector ActorLocation = GetActorLocation();

	if (CheckHeight <= 0.0001f)
	{
		FFindFloorResult FloorResult;
		CharacterMovementComponent->FindFloor(ActorLocation, FloorResult, false);
		if (!FloorResult.IsWalkableFloor())
		{
			return false;
		}
		OutLocation = ActorLocation;
		OutLocation.Z = FloorResult.HitResult.ImpactPoint.Z + CapsuleHalfHeight;

		const FVector UpDir = FVector(0.f, 0.f, 1.f);
		const float AngCos = FVector::DotProduct(FloorResult.HitResult.ImpactNormal, UpDir);
		if (!FMath::IsNearlyZero(AngCos))
		{
			float DeltaZ = CapsuleRadius / AngCos - CapsuleRadius;
			OutLocation.Z += DeltaZ;
		}

		return true;
	}
	else
	{
		const FCollisionShape BoxShape = FCollisionShape::MakeBox(FVector(CapsuleRadius * 0.707f, CapsuleRadius * 0.707f, CapsuleHalfHeight));
		FHitResult OutHit;

		TArray<AActor*> ActorsToIgnore;
		ActorsToIgnore.Add(this);

		EDrawDebugTrace::Type TraceType = EDrawDebugTrace::None;
		FVector Start = ActorLocation;
		FVector End(ActorLocation.X, ActorLocation.Y, ActorLocation.Z - CheckHeight);

		ECollisionChannel TraceChannel = ECC_Visibility;
		if (UKismetSystemLibrary::CapsuleTraceSingle(this, Start, End, CapsuleRadius, CapsuleHalfHeight, UEngineTypes::ConvertToTraceType(TraceChannel),
		                                             false, ActorsToIgnore, TraceType, OutHit, true, FLinearColor::Green, FLinearColor::Red))
		{
			OutLocation = OutHit.Location;
			return true;
		}

		return false;
	}
}

bool ANeonCharacterBase::NeonFindFloor(FVector& OutLocation, float CheckHeight, FHitResult& OutHitResult)
{
	UCharacterMovementComponent* CharacterMovementComponent = GetCharacterMovement();
	if (nullptr == CharacterMovementComponent)
	{
		return false;
	}

	UCapsuleComponent* CapsuleComponentPtr = GetCapsuleComponent();
	if (nullptr == CapsuleComponentPtr)
	{
		return false;
	}

	float CapsuleHalfHeight = CapsuleComponentPtr->GetScaledCapsuleHalfHeight();
	float CapsuleRadius = CapsuleComponentPtr->GetScaledCapsuleRadius();
	FVector ActorLocation = GetActorLocation();

	if (CheckHeight <= 0.0001f)
	{
		FFindFloorResult FloorResult;
		CharacterMovementComponent->FindFloor(ActorLocation, FloorResult, false);
		if (!FloorResult.IsWalkableFloor())
		{
			OutHitResult = FloorResult.HitResult;
			return false;
		}
		OutLocation = ActorLocation;
		OutLocation.Z = FloorResult.HitResult.ImpactPoint.Z + CapsuleHalfHeight;

		const FVector UpDir = FVector(0.f, 0.f, 1.f);
		const float AngCos = FVector::DotProduct(FloorResult.HitResult.ImpactNormal, UpDir);
		if (!FMath::IsNearlyZero(AngCos))
		{
			float DeltaZ = CapsuleRadius / AngCos - CapsuleRadius;
			OutLocation.Z += DeltaZ;
		}

		OutHitResult = FloorResult.HitResult;

		return true;
	}
	else
	{
		const FCollisionShape BoxShape = FCollisionShape::MakeBox(FVector(CapsuleRadius * 0.707f, CapsuleRadius * 0.707f, CapsuleHalfHeight));
		FHitResult OutHit;

		TArray<AActor*> ActorsToIgnore;
		ActorsToIgnore.Add(this);

		EDrawDebugTrace::Type TraceType = EDrawDebugTrace::None;
		FVector Start = ActorLocation;
		FVector End(ActorLocation.X, ActorLocation.Y, ActorLocation.Z - CheckHeight);

		ECollisionChannel TraceChannel = ECC_Visibility;
		if (UKismetSystemLibrary::CapsuleTraceSingle(this, Start, End, CapsuleRadius, CapsuleHalfHeight, UEngineTypes::ConvertToTraceType(TraceChannel),
		                                             false, ActorsToIgnore, TraceType, OutHit, true, FLinearColor::Green, FLinearColor::Red))
		{
			OutLocation = OutHit.Location;
			return true;
		}

		OutHitResult = OutHit;
		return true;
	}
}

void ANeonCharacterBase::ChangeNeonCharacterState(bool bIsAddState, const ENeonCharacterState State)
{
	if (bIsAddState)
	{
		GetNeonCharacterState().AddState(State);
	}
	else
	{
		GetNeonCharacterState().RemoveState(State);
	}
}

#pragma endregion

#pragma region Montange
void ANeonCharacterBase::StopAllMontage(float InBlendOutTime)
{
	UAnimInstance* AnimInstance = (GetMesh()) ? GetMesh()->GetAnimInstance() : nullptr;
	if (nullptr == AnimInstance)
	{
		return;
	}

	TArray<struct FAnimMontageInstance*>& MontageInstances = AnimInstance->MontageInstances;
	for (int32 InstanceIndex = MontageInstances.Num() - 1; InstanceIndex >= 0; InstanceIndex--)
	{
		FAnimMontageInstance* AnimMontageInstance = MontageInstances[InstanceIndex];

		if (AnimMontageInstance->Montage)
		{
			//yangxianchen 飞扑会打断MC004的雷达动画，在此对雷达动画的Slot做一个剔除
			const FName SlotName = AnimMontageInstance->Montage->SlotAnimTracks[0].SlotName;
			if (SlotName == "Cloth")
			{
				continue;
			}

			InBlendOutTime = InBlendOutTime >= 0.0001f ? InBlendOutTime : AnimMontageInstance->Montage->BlendOut.GetBlendTime();
			AnimMontageInstance->Stop(FAlphaBlend(AnimMontageInstance->Montage->BlendOut, InBlendOutTime), true);
		}
	}
}

void ANeonCharacterBase::StopAllMontagesByGroupNameAndMontage(FName InGroupName, UAnimMontage* MontageToPlay)
{
	FMontageBlendSettings BlendOutSettings;
	if (MontageToPlay)
	{
		BlendOutSettings.Blend = MontageToPlay->BlendIn;
		BlendOutSettings.BlendMode = MontageToPlay->BlendModeIn;
		BlendOutSettings.BlendProfile = MontageToPlay->BlendProfileIn;
	}

	StopAllMontagesByGroupName(InGroupName, BlendOutSettings);
}

void ANeonCharacterBase::StopAllMontagesByGroupName(FName InGroupName, const FMontageBlendSettings& BlendOutSettings)
{
	UAnimInstance* AnimInstance = (GetMesh()) ? GetMesh()->GetAnimInstance() : nullptr;
	if (nullptr == AnimInstance)
	{
		return;
	}

	TArray<struct FAnimMontageInstance*>& MontageInstances = AnimInstance->MontageInstances;

	for (int32 InstanceIndex = MontageInstances.Num() - 1; InstanceIndex >= 0; InstanceIndex--)
	{
		FAnimMontageInstance* MontageInstance = MontageInstances[InstanceIndex];
		if (MontageInstance && MontageInstance->Montage && (MontageInstance->Montage->GetGroupName() == InGroupName))
		{
			MontageInstance->Stop(BlendOutSettings, true);
		}
	}
}

void ANeonCharacterBase::StopMontagesBySlotName(FName InSlotName, const FMontageBlendSettings& BlendOutSettings)
{
	UAnimInstance* AnimInstance = (GetMesh()) ? GetMesh()->GetAnimInstance() : nullptr;
	if (nullptr == AnimInstance)
	{
		return;
	}

	TArray<struct FAnimMontageInstance*>& MontageInstances = AnimInstance->MontageInstances;

	for (int32 InstanceIndex = MontageInstances.Num() - 1; InstanceIndex >= 0; InstanceIndex--)
	{
		FAnimMontageInstance* MontageInstance = MontageInstances[InstanceIndex];
		if (MontageInstance && MontageInstance->Montage && MontageInstance->Montage->SlotAnimTracks.Num() > 0 && MontageInstance->Montage->SlotAnimTracks[0].SlotName == InSlotName)
		{
			MontageInstance->Stop(BlendOutSettings, true);
		}
	}
}

void ANeonCharacterBase::StopCurActiveMontage(float InBlendOutTime, bool bInterrupt)
{
	UAnimInstance* AnimInstance = (GetMesh()) ? GetMesh()->GetAnimInstance() : nullptr;
	if (nullptr == AnimInstance)
	{
		return;
	}

	FAnimMontageInstance* AnimMontageInstance = AnimInstance->GetActiveMontageInstance();
	if (nullptr == AnimMontageInstance || nullptr == AnimMontageInstance->Montage)
	{
		return;
	}

	InBlendOutTime = InBlendOutTime >= 0.f ? InBlendOutTime : AnimMontageInstance->Montage->BlendOut.GetBlendTime();
	AnimMontageInstance->Stop(FAlphaBlend(AnimMontageInstance->Montage->BlendOut, InBlendOutTime), bInterrupt);
}

void ANeonCharacterBase::StopDesiredActiveMontage(UAnimSequenceBase* InAnimSequence, float InBlendOutTime,
                                                  bool bInterrupt)
{
	UAnimInstance* AnimInstance = (GetMesh()) ? GetMesh()->GetAnimInstance() : nullptr;
	if (nullptr == AnimInstance)
	{
		return;
	}

	if (InAnimSequence == nullptr)
	{
		return;
	}

	// 在所有蒙太奇实例中查找包含指定动画序列的蒙太奇实例并停止它
	TArray<struct FAnimMontageInstance*>& MontageInstances = AnimInstance->MontageInstances;
	for (int32 InstanceIndex = MontageInstances.Num() - 1; InstanceIndex >= 0; --InstanceIndex)
	{
		FAnimMontageInstance* MontageInstance = MontageInstances[InstanceIndex];
		if (!MontageInstance || !MontageInstance->Montage || !MontageInstance->IsActive())
		{
			continue;
		}

		UAnimMontage* ActiveMontage = MontageInstance->Montage;

		// 遍历 SlotAnimTracks -> AnimTrack -> AnimSegments，匹配 AnimReference
		for (const FSlotAnimationTrack& SlotTrack : ActiveMontage->SlotAnimTracks)
		{
			const FAnimTrack& Track = SlotTrack.AnimTrack;
			for (const FAnimSegment& Segment : Track.AnimSegments)
			{
				if (Segment.GetAnimReference() == InAnimSequence)
				{
					InBlendOutTime = InBlendOutTime >= 0.f ? InBlendOutTime : ActiveMontage->BlendOut.GetBlendTime();
					MontageInstance->Stop(FAlphaBlend(ActiveMontage->BlendOut, InBlendOutTime), bInterrupt);
					return;
				}
			}
		}
	}
}

void ANeonCharacterBase::SetLastInputMove(FVector2D InLastInputMove)
{
	if (HasAuthority())
	{
		LastInputMove = InLastInputMove;
	}
	else if (IsLocallyControlled())
	{
		if (!LastInputMove.Equals(InLastInputMove))
		{
			LastInputMove = InLastInputMove;
		}
	}
}

#pragma endregion

#pragma region Prone
FRotator ANeonCharacterBase::GetPronePlaneRotator()
{
	return FRotator::ZeroRotator;
}

FRotator ANeonCharacterBase::GetCurrentPlaneRotator()
{
	if (GetWorld()->GetTimeSeconds() - LastCalcPlaneRotatorTime < 0.15f)
	{
		return CachedPlaneRotator;
	}

	LastCalcPlaneRotatorTime = GetWorld()->GetTimeSeconds();
	FRotator TargetRotation = GetActorRotation();

	TargetRotation = GetCurrentPlaneRotatorWithLookDir(GetActorRotation());
	CachedPlaneRotator = TargetRotation;
	return TargetRotation;
}

FRotator ANeonCharacterBase::GetCurrentPlaneRotatorWithLookDir(FRotator TargetRotation)
{
	TArray<AActor*> ActorsToIgnore;
	ActorsToIgnore.Add(this);
	FHitResult OutHit;
	bool bHitFloor = UKismetSystemLibrary::SphereTraceSingle(GetWorld(), GetActorLocation(), GetActorLocation() - FVector::UpVector * 120, 10.f,
	                                                         UEngineTypes::ConvertToTraceType(ECollisionChannel::ECC_Visibility), false, ActorsToIgnore, EDrawDebugTrace::None, OutHit, true);

	if (bHitFloor && OutHit.Normal != FVector::UpVector)
	{
		FVector PawnFwdDir = TargetRotation.Vector();
		FVector FloorNorm = OutHit.Normal.GetSafeNormal();
		CachedPlaneNormal = OutHit.Normal.GetSafeNormal();

		FVector FwdDir = (PawnFwdDir - FloorNorm * (PawnFwdDir | FloorNorm)).GetSafeNormal();

		float dotResult = FwdDir | FVector::UpVector;
		float CosAngle = FMath::Acos(dotResult) / PI * 180;

		float AngleToFloor = FMath::FastAsin(dotResult);
		TargetRotation.Pitch = AngleToFloor / PI * 180;

		FVector RightDir = (FwdDir ^ FloorNorm).GetSafeNormal();

		dotResult = RightDir | FVector::UpVector;
		AngleToFloor = FMath::FastAsin(dotResult);
		TargetRotation.Roll = AngleToFloor / PI * 180;
	}
	return TargetRotation;
}

FRotator ANeonCharacterBase::GetProneCollisionOffsetRotator(FRotator TargetRotation)
{
	FVector forward, right, up;
	UKismetMathLibrary::GetAxes(TargetRotation, forward, right, up);

	FRotator rforward = forward.Rotation(), rright = right.Rotation(), rup = up.Rotation();

	FRotator offset = UKismetMathLibrary::RotatorFromAxisAndAngle(right, 90.f);
	TargetRotation -= offset;

	// NEON_UE_LOG(this, LogNeonBase, Log, TEXT("%s,%s,%s,%s"), *rforward.ToString(), *rright.ToString(), *rup.ToString(), *offset.ToString())
	return offset;
}


#pragma endregion


#pragma region Dive
void ANeonCharacterBase::SetDiveCollisionHorizontaMeshOffset(FVector Offset)
{
	DiveCollisionHorizontaMeshOffset = Offset;
	MARK_PROPERTY_DIRTY_FROM_NAME(ANeonCharacterBase, DiveCollisionHorizontaMeshOffset, this);
}

void ANeonCharacterBase::OnRep_DiveCollisionHorizontaMeshOffset(FVector& OldDiveCollisionHorizontaMeshOffset)
{
	if (nullptr != GetMesh())
	{
		BaseTranslationOffset.X = DiveCollisionHorizontaMeshOffset.X;
		BaseTranslationOffset.Y = DiveCollisionHorizontaMeshOffset.Y;
	}
}
void ANeonCharacterBase::OnCharacterDiveStepEvent(AActor* Actor, ECharacterDiveStep DiveStep)
{
	if (true)
	{
		return;
	}

	// bool bResult = (GetWorld()->GetNetMode() == NM_DedicatedServer || GetLocalRole() == ROLE_SimulatedProxy);
	bool bResult = GetLocalRole() == ROLE_SimulatedProxy;
	if (bResult)
	{
		if (nullptr != this->GetMesh())
		{
			SetStance4GameplayTag(DefaultStanceGameplayTag);

			UVMM_AnimInstance* theCustomAnimInstance = Cast<UVMM_AnimInstance>(this->GetMesh()->GetAnimInstance());
			if (nullptr != theCustomAnimInstance)
			{
				theCustomAnimInstance->LerpAnimLayerWeight(1.f);
			}
		}
	}
}

#pragma endregion

#pragma region Locomotion
void ANeonCharacterBase::OnEnterLevelTrap(AActor* Actor, const FLevelTrapInfo& LevelTrapInfo)
{

}

void ANeonCharacterBase::OnLeaveLevelTrap(AActor* Actor, const FLevelTrapInfo& LevelTrapInfo)
{

}

FGameplayTagContainer ANeonCharacterBase::GetLocomotionTags_Implementation()
{
	NEON_UE_LOG(this, LogNeonBase, Log, TEXT("ANeonCharacterBase::GetLocomotionTagss - 未重写，返回空数组"));
	return FGameplayTagContainer();
}

bool ANeonCharacterBase::IsPathRequestBlocked() const
{
	UAbilitySystemComponent* ASC = GetAbilitySystemComponent();
	if (nullptr == ASC)
	{
		return false;
	}

	if (ASC->HasAnyMatchingGameplayTags(PathRequestBlockedTags))
	{
		return true;
	}

	return false;
}


bool ANeonCharacterBase::IsStopRequestBlocked() const
{
	UAbilitySystemComponent* ASC = GetAbilitySystemComponent();
	if (nullptr == ASC)
	{
		return false;
	}

	if (ASC->HasAnyMatchingGameplayTags(StopRequestBlockedTags))
	{
		return true;
	}

	return false;
}
#pragma endregion


#pragma region SpawnActorClientUnque
void ANeonCharacterBase::SpawnActorClient_Implementation(UClass* InClass, FVector Location, FRotator Rotation)
{
	if (GetWorld())
	{
		FActorSpawnParameters SpawnParameters = FActorSpawnParameters();
		GetWorld()->SpawnActor(InClass, &Location, &Rotation, SpawnParameters);
	}
}
#pragma endregion
