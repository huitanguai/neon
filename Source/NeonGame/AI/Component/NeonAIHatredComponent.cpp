// Fill out your copyright notice in the Description page of Project Settings.

#include "NeonAIHatredComponent.h"

#include "GameFramework/Actor.h"
#include "Math/UnrealMathUtility.h"
#include "Perception/AISense_Sight.h"
#include "Perception/AISense_Damage.h"
#include "DrawDebugHelpers.h"
#include "NeonAIInteractionTargetComponent.h"
#include "AI/NeonAIBlueprintLibrary.h"
#include "AI/NeonAILog.h"
#include "AI/NeonAISettings.h"
#include "AI/Behavior/NeonAIBehaviorSettings.h"
#include "AI/Character/NeonAICharacter.h"

#include "AI/Character/NeonAIController.h"
#include "AI/Hatred/NeonAIHatredFactor.h"
#include "AI/Hatred/NeonAIHatredTargetFilter.h"
#include "AI/Hatred/NeonAISense_Bait.h"
#include "AI/OverloadCapability/NeonAIOverloadCapabilityInstance.h"
#include "AI/OverloadCapability/NeonAIOverloadCapabilityLibrary.h"
#include "AI/Subsystem/NeonAIManager.h"
#include "Base/Character/NeonCharacterBase.h"
#include "Perception/AISense_Hearing.h"
#include "Perception/AISense_Team.h"
#include "Performance/Significance/NeonSignificanceTypes.h"
#include "Teams/LyraTeamSubsystem.h"
#include "Tools/NeonLogSetting.h"

namespace UE::NeonAI
{
	bool bDebugHatredComponent = false;
	FAutoConsoleVariableRef CVarbDebugHatredComponent(TEXT("ai.debug.hatredcomponent"), bDebugHatredComponent, TEXT("debug hatredcomponent show hatred targets"), ECVF_Cheat);

	bool bDebugHatredComponentBucket = false;
	FAutoConsoleVariableRef CVarbDebugHatredComponentBucket(TEXT("ai.debug.hatredcomponent.bucket"), bDebugHatredComponentBucket, TEXT("debug hatredcomponent show hatred buckets"), ECVF_Cheat);

	// bool bEnableHatredComponentBucket = true;
	// FAutoConsoleVariableRef CVarbEnableHatredComponentBucket(TEXT("ai.hatredcomponent.enablebucket"), bEnableHatredComponentBucket, TEXT("enable hatredcomponent bucket"), ECVF_Cheat);
}

UNeonAIHatredComponent::UNeonAIHatredComponent(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	PrimaryComponentTick.bCanEverTick = true;
	SetIsReplicated(false);
	bWantsInitializeComponent = true;
}

// Called when the game starts
void UNeonAIHatredComponent::BeginPlay()
{
	Super::BeginPlay();

	ConfigVariableOverload();
	PerceptedEventRegister();
	InitLocalPawn();
	RegisterEnemyTypeAndDetectionRange(ENeonAIEnemyTargetType::Default, TargetSelectDistanceLimit);
	RegisterEnemyTypeAndDetectionRange(ENeonAIEnemyTargetType::Chase, TargetSelectDistanceLimit);
	DefaultTargetSelectDisSqr = TargetSelectDistanceLimit * TargetSelectDistanceLimit;
	InitializeHatredBuckets();
}

void UNeonAIHatredComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Super::EndPlay(EndPlayReason);
	CleanUp();
}

// Called every frame
void UNeonAIHatredComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (GetNetMode() != ENetMode::NM_Client)
	{
		InitLocalPawn();
		if (LocalPawn)
		{
			if (UNeonAISettings::Get().bEnableHatredBucket)
			{
				TickHatredBuckets(DeltaTime);
			}
			else
			{
				GatherPotentialTargets(DeltaTime);
				BroadcastTargetsOnTime(DeltaTime);
			}
		}
		if(UE::NeonAI::bDebugHatredComponent)
			DebugHaredTarget(DeltaTime);
		if (UE::NeonAI::bDebugHatredComponentBucket)
			DebugHatredBuckets();
	}
}

void UNeonAIHatredComponent::OnRegister()
{
	Super::OnRegister();

	// this should not be needed but aparently AAIController::PostRegisterAllComponents
	// gets called component's OnRegister
	NeonAIController = Cast<ANeonAIController>(GetOwner());
	if (NeonAIController && NeonAIController->GetAIHatredComponent() == nullptr)
	{
		NeonAIController->SetAIHatredComponent(this);
	}

	bCleanedUp = false;
}

void UNeonAIHatredComponent::OnUnregister()
{
	CleanUp();
	if (NeonAIController && NeonAIController->GetAIHatredComponent() == this)
	{
		NeonAIController->SetAIHatredComponent(nullptr);
	}
	Super::OnUnregister();
}

void UNeonAIHatredComponent::CleanUp()
{
	if (bCleanedUp == false)
	{
		CleanUpHatredBuckets();
		bCleanedUp = true;
	}
}

void UNeonAIHatredComponent::InitLocalPawn()
{
	// TODO: 处理LocalPawn变化事件
	if (LocalPawn == nullptr && Cast<AController>(GetOwner()) != nullptr)
	{
		LocalPawn = Cast<AController>(GetOwner())->GetPawn();
		if (LocalPawn != nullptr)
		{
			//这里可以处理相关事件注册
		}
	}
}

void UNeonAIHatredComponent::PerceptedEventRegister()
{
	// 从感知器中获取对象
	if (RecordPerceptionComp == nullptr)
	{
		RecordPerceptionComp = Cast<UAIPerceptionComponent>(GetOwner()->GetComponentByClass(UAIPerceptionComponent::StaticClass()));
	}
	if (RecordPerceptionComp)
	{
		RecordPerceptionComp->OnTargetPerceptionInfoUpdated.AddUniqueDynamic(this, &UNeonAIHatredComponent::OnPerceptionInfoUpdated);
		
	}
}

void UNeonAIHatredComponent::OnPerceptionInfoUpdated(const FActorPerceptionUpdateInfo& UpdateInfo)
{
	if (const UNeonAIOverloadCapabilityInstance* OCI = UNeonAIOverloadCapabilityLibrary::GetOverloadCapability(LocalPawn))
	{
		// 处理重载能力的同步感知，内部会处理防重复逻辑
		OCI->SyncPerception(LocalPawn, UpdateInfo);
	}
	
	if (UpdateInfo.Stimulus.WasSuccessfullySensed() && IsValid(UpdateInfo.Target.Get()))
	{
		if (UpdateInfo.Stimulus.Type == UAISense::GetSenseID(UAISense_Sight::StaticClass()))
		{
			CachePerceptedSightActors.Add(UpdateInfo.Target.Get(), FNeonAISightTargetInfo(UpdateInfo.Stimulus));
		}
		else if (UpdateInfo.Stimulus.Type == UAISense::GetSenseID(UAISense_Damage::StaticClass()))
		{
			UWorld* World = GetWorld();
			FNeonAIDamageTargetInfo* DamageTargetInfo = nullptr;
			if (CachePerceptedDamageActors.Contains(UpdateInfo.Target.Get()))
			{
				DamageTargetInfo = &CachePerceptedDamageActors[UpdateInfo.Target.Get()];
				
				if (World)
				{
					World->GetTimerManager().ClearTimer(DamageTargetInfo->ClearAccumDamage_TimerHandle);
				}
			}
			else
			{
				DamageTargetInfo = &CachePerceptedDamageActors.Add(UpdateInfo.Target.Get(), FNeonAIDamageTargetInfo(UpdateInfo.Stimulus, UpdateInfo.Stimulus.Strength));
			}
			
			check(DamageTargetInfo)
			
			// 记录累计伤害
			DamageTargetInfo->AccumDamage += UpdateInfo.Stimulus.Strength;
			
			const UNeonAIHatredConfig* AIHatredConfig = TryGetHatredConfig();
			if (World && AIHatredConfig)
			{
				FTimerDelegate TimerDelegate;
				TimerDelegate.BindUObject(this, &UNeonAIHatredComponent::OnClearAccumDamage, UpdateInfo.Target);
				// 添加定时清理累计伤害值
				World->GetTimerManager().SetTimer(DamageTargetInfo->ClearAccumDamage_TimerHandle, TimerDelegate, AIHatredConfig->DamageRecordingWindow, false);
			}
		}
		//BroadcastCurrentTarget(UpdateInfo.Target.Get());
	}
	if (!UpdateInfo.Stimulus.WasSuccessfullySensed())
	{
		if (UpdateInfo.Stimulus.Type == UAISense::GetSenseID(UAISense_Sight::StaticClass()))
		{
			CachePerceptedSightActors.Remove(UpdateInfo.Target.Get());
		}
		else if (UpdateInfo.Stimulus.Type == UAISense::GetSenseID(UAISense_Damage::StaticClass()))
		{
			if (CachePerceptedDamageActors.Contains(UpdateInfo.Target.Get()))
			{
				if (UWorld* World = GetWorld())
				{
					World->GetTimerManager().ClearTimer(CachePerceptedDamageActors[UpdateInfo.Target.Get()].ClearAccumDamage_TimerHandle);
				}
				
				CachePerceptedDamageActors.Remove(UpdateInfo.Target.Get());
			}
		}
	}

	// HatredBucket
	ProcessPerceptionUpdateInfo(UpdateInfo);
}

void UNeonAIHatredComponent::OnClearAccumDamage(TWeakObjectPtr<AActor> InTarget)
{
	if (CachePerceptedDamageActors.Contains(InTarget.Get()))
	{
		CachePerceptedDamageActors[InTarget.Get()].AccumDamage = 0;
	}
}

bool UNeonAIHatredComponent::ValidActorCheck(AActor* TargetActor)
{
	if (!IsValid(TargetActor) || !IsInWatchList(TargetActor))
	{
		return false;
	}
	if (ANeonCharacterBase* NeonCharacter = Cast<ANeonCharacterBase>(TargetActor))
	{
		if(!NeonCharacter->IsAlive())
			return false;

		if (ULyraTeamSubsystem* TeamSubsystem = GetWorld()->GetSubsystem<ULyraTeamSubsystem>())
		{
			const ELyraTeamComparison TeamComparison = TeamSubsystem->CompareTeams(LocalPawn, TargetActor);
			if (LocalPawn && TeamComparison == ELyraTeamComparison::OnSameTeam)
			{
				return false;
			}
		}
	}
	return true;
}

void UNeonAIHatredComponent::GatherPotentialTargets(float DeltaTime)
{
	// 感知 视觉、伤害
	ProcessSightTargets(CachePerceptedSightActors, DeltaTime);
	ProcessPerceptedTargets(CachePerceptedDamageActors, DeltaTime, ENeonAISenseType::Damage);
	// 通知消息目标
	ProcessBroadcastTargets(DeltaTime);
	// 清理过时目标
	PotentialTargetStateUpdate(DeltaTime);
}

void UNeonAIHatredComponent::ProcessSightTargets(TMap<TObjectPtr<AActor>, FNeonAISightTargetInfo>& CachePerceptedActors, float DeltaTime)
{
	for (auto It = CachePerceptedActors.CreateIterator(); It; ++It)
	{
		if (ValidActorCheck(It.Key()))
		{
			It.Value().EnterSightSenseTimeCount += DeltaTime;
			if (It.Value().EnterSightSenseTimeCount >= SightCountTimeDetectedToPerceive)
			{
				AddPotentialTarget(It.Key(), ENeonAISenseType::Sight);
			}
		}
		else
		{
			It.RemoveCurrent();
		}
	}
}

void UNeonAIHatredComponent::ProcessPerceptedTargets(TMap<TObjectPtr<AActor>, FNeonAIDamageTargetInfo>& CachePerceptedActors, float DeltaTime, ENeonAISenseType AISenseType)
{
	for (auto It = CachePerceptedActors.CreateIterator(); It; ++It)
	{
		if (ValidActorCheck(It.Key()))
		{
			AddPotentialTarget(It.Key(), AISenseType);
		}
		else
		{
			It.RemoveCurrent();
		}
	}
}

void UNeonAIHatredComponent::ProcessBroadcastTargets(float DeltaTime)
{
	for (auto It = CacheBroadcastActors.CreateIterator(); It; ++It)
	{
		if (ValidActorCheck(It.Key()))
		{
			AddPotentialTarget(It.Key(), ENeonAISenseType::Broadcast);
		}
		else
		{
			It.RemoveCurrent();
		}
	}
	CacheBroadcastActors.Empty(); // 接收完消息后清理接收缓存
}

void UNeonAIHatredComponent::PotentialTargetStateUpdate(float DeltaTime)
{
	for (auto It = PotentialTargets.CreateIterator(); It; ++It)
	{
		AActor* PerceivedActor = It.Key();
		FNeonAIHatredTargetInfo& AIHatredTargetInfo = It.Value();
		AIHatredTargetInfo.TargetDecayTime -= DeltaTime;
		ANeonCharacterBase* NeonCharacter = Cast<ANeonCharacterBase>(PerceivedActor);
;		if (!IsValid(PerceivedActor) || (AIHatredTargetInfo.TargetDecayTime <= 0.0f) || (NeonCharacter != nullptr && !NeonCharacter->IsAlive()))
		{
			It.RemoveCurrent();
		}
		else
		{// 更新视觉感知通道时间信息，用于感知到和识别到的切换处理 [策划临时需求，后续最好用某个单个数值]
			bool IsInSight = CachePerceptedSightActors.Contains(PerceivedActor); // 是否在视觉范围内
		
			if (AIHatredTargetInfo.EnemyDetectionMode == ENeonAIEnemyDetectionMode::Perceived)
			{
				if (IsInSight)
				{
					if (AIHatredTargetInfo.EnterSightSenseTimeCount < 0)
					{
						AIHatredTargetInfo.EnterSightSenseTimeCount = 0;
					}
					else
					{
						AIHatredTargetInfo.EnterSightSenseTimeCount += DeltaTime;
						if (AIHatredTargetInfo.EnterSightSenseTimeCount >= SightCountTimePerceiveToRecognize)
						{
							AIHatredTargetInfo.EnemyDetectionMode = ENeonAIEnemyDetectionMode::Recognized;
							AIHatredTargetInfo.BroadcastInfo.LastNotifyIntervalTime = -1.f;
						}
					}
					AIHatredTargetInfo.OutSightSenseTimeCount = -1;
				}
				else
				{// 已经出视野了
					AIHatredTargetInfo.EnterSightSenseTimeCount = -1;
				}
			}
			else if (AIHatredTargetInfo.EnemyDetectionMode == ENeonAIEnemyDetectionMode::Recognized)
			{
				if (IsInSight)
				{
					AIHatredTargetInfo.OutSightSenseTimeCount = -1;
				}
				else
				{
					if (AIHatredTargetInfo.OutSightSenseTimeCount < 0)
					{
						AIHatredTargetInfo.OutSightSenseTimeCount = 0;
					}
					else
					{
						AIHatredTargetInfo.OutSightSenseTimeCount += DeltaTime;
						if (AIHatredTargetInfo.OutSightSenseTimeCount >= SightCountTimeRecognizeToPerceive)
						{
							AIHatredTargetInfo.EnemyDetectionMode = ENeonAIEnemyDetectionMode::Perceived;
						}
					}
					AIHatredTargetInfo.EnterSightSenseTimeCount = -1;
				}
			}
		}
	}
}

void UNeonAIHatredComponent::AddPotentialTarget(AActor* TargetActor, ENeonAISenseType AISenseType, const bool bEnableBroadcast)
{
	if (IsValid(TargetActor))
	{
		FNeonAIHatredTargetInfo& AIHatredTargetInfo = PotentialTargets.FindOrAdd(TargetActor);
		// 刷新相关数据
		AIHatredTargetInfo.PerceivedTargetLocation = TargetActor->GetActorLocation();
		AIHatredTargetInfo.TargetDecayTime = MaxTrackTimeOfTarget;
		AIHatredTargetInfo.EnemyTargetType = ENeonAIEnemyTargetType::Default;
		if (AIHatredTargetInfo.EnemyDetectionMode == ENeonAIEnemyDetectionMode::None)
		{// 首次添加
			AIHatredTargetInfo.EnemyDetectionMode = ENeonAIEnemyDetectionMode::Perceived;
			if (bEnableBroadcast)
			{
				BroadcastCurrentTarget(TargetActor);
			}
		}
	}
}

bool UNeonAIHatredComponent::IsInWatchList(const AActor* TargetActor)
{
	if(FilterWatchList.Num() == 0)
		return true; // 没有配置则默认都属于关注类型

	for (UClass* Class : FilterWatchList)
	{
		if (TargetActor->IsA(Class))
		{
			return true;
		}
	}
	return false;
}

FNeonAIResultTargetInfo UNeonAIHatredComponent::GetHighestHatredScoreTarget() const
{
	float CurrentMinDistance = MAX_FLT;
	//AActor* HighestHatredScoreTarget = nullptr;
	FNeonAIResultTargetInfo ResultTargetInfo;

	if (UNeonAISettings::Get().bEnableHatredBucket)
	{
		const FNeonAIHatredTargetRuntimeData& HighestHatredRuntimeData = GetHighestHatredTargetRuntimeData();
		if (HighestHatredRuntimeData.IsValid())
		{
			ResultTargetInfo.EnemyTargetType = ENeonAIEnemyTargetType::Default;
			ResultTargetInfo.TargetActor = HighestHatredRuntimeData.TargetActor.Get();
			// 过滤TargetActor为Controller的情况
			if (AController* Controller = Cast<AController>(ResultTargetInfo.TargetActor))
			{
				if (APawn* Pawn = Controller->GetPawn())
				{
					ResultTargetInfo.TargetActor = Controller->GetPawn();
				}
				else
				{
					ResultTargetInfo.TargetActor = nullptr;
				}
			}
			ResultTargetInfo.EnemyDetectionMode = HighestHatredRuntimeData.EnemyDetectionMode;
			ResultTargetInfo.TargetLocation = HighestHatredRuntimeData.TargetLocation;
			if (!FAISystem::IsValidLocation(ResultTargetInfo.TargetLocation) && IsValid(ResultTargetInfo.TargetActor))
			{
				ResultTargetInfo.TargetLocation = ResultTargetInfo.TargetActor->GetActorLocation();
			}
		}
		return ResultTargetInfo;
	}
	for (auto It = PotentialTargets.CreateConstIterator(); It; ++It)
	{
		AActor* PerceivedActor = It.Key();
		const FNeonAIHatredTargetInfo& AIHatredTargetInfo = It.Value();

		if (IsValid(PerceivedActor))
		{
			float TmpTargetSelectDisSqr = EnemyTypeToDetectionDisSqrMap.Contains(AIHatredTargetInfo.EnemyTargetType) ? EnemyTypeToDetectionDisSqrMap[AIHatredTargetInfo.EnemyTargetType] : DefaultTargetSelectDisSqr;
			float DistSq = (PerceivedActor->GetActorLocation() - LocalPawn->GetActorLocation()).SizeSquared2D();
			if (DistSq > TmpTargetSelectDisSqr)
			{// 超过了索敌范围，不考虑作为目标
				continue;
			}
			float OverlayDistance = AIHatredTargetInfo.EnemyDetectionMode == ENeonAIEnemyDetectionMode::Recognized ? DistSq : DistSq + TmpTargetSelectDisSqr; // 优先选择Recognized的对象

			// 初版直接选择最近目标，后续再改进
			if (OverlayDistance < CurrentMinDistance)
			{
				CurrentMinDistance = DistSq;
				//HighestHatredScoreTarget = PerceivedActor;

				ResultTargetInfo.EnemyTargetType = ENeonAIEnemyTargetType::Default;
				ResultTargetInfo.EnemyDetectionMode = AIHatredTargetInfo.EnemyDetectionMode;
				ResultTargetInfo.TargetActor = PerceivedActor;
				ResultTargetInfo.TargetLocation = AIHatredTargetInfo.PerceivedTargetLocation;
			}
		}
	}

	return ResultTargetInfo;
}

bool UNeonAIHatredComponent::ForceAddPotentialTarget(AActor* TargetActor, bool bEnableBroadcast)
{
	if (IsValid(TargetActor))
	{
		if (UNeonAISettings::Get().bEnableHatredBucket)
		{
			if (AAIController* Controller = Cast<AAIController>(GetOwner()))
			{
				if (APawn* ControlledPawn = Controller->GetPawn())
				{
					if (UAIPerceptionComponent* PerceptionComponent = Controller->GetAIPerceptionComponent())
					{
						// TODO 更换为正式逻辑
						//UAISense_Damage::ReportDamageEvent(GetWorld(), ControlledPawn, nullptr, 1000.f, TargetActor->GetActorLocation(), FAISystem::InvalidLocation);
						
						UNeonAISense_Bait::ReportSpecifyBaitEvent(GetWorld(), TargetActor, ControlledPawn, 1.f, TargetActor->GetActorLocation(), FGameplayTag::EmptyTag);
					}
				}
			}
		}
		else
		{
			if (!PotentialTargets.Contains(TargetActor))
			{
				NEON_UE_LOG(this, LogNeonAIHatred, Log, TEXT("%s ForceAddPotentialTarget: %s"), *GetOwner()->GetName(), *TargetActor->GetName());
				AddPotentialTarget(TargetActor, ENeonAISenseType::Force, bEnableBroadcast);
				return true;
			}
		}
	}
	return false;
}

void UNeonAIHatredComponent::ClearTargetRecords(float DeltaTime)
{
	// 清空之前的所有感知
	if (RecordPerceptionComp != nullptr)
	{
		RecordPerceptionComp->ForgetAll();
	}
	PotentialTargets.Empty(0);
}

void UNeonAIHatredComponent::AddBroadcastTarget(AActor* TargetActor)
{
	if (IsValid(TargetActor) && IsValid(LocalPawn) && FVector::DistSquared(LocalPawn->GetActorLocation(), TargetActor->GetActorLocation()) < BroadcastTargetAcceptDistance * BroadcastTargetAcceptDistance)
	{
		FNeonAITargetBroadcastInfo& AITargetBroadcastInfo = CacheBroadcastActors.FindOrAdd(TargetActor);
		AITargetBroadcastInfo.LastNotifyLocation = TargetActor->GetActorLocation();
		// AITargetBroadcastInfo.LastNotifyTime = GetWorld()->GetTimeSeconds(); //todo，看后续有没有持续消息的需求
	}
}

void UNeonAIHatredComponent::BroadcastTargetsOnTime(float DeltaTime)
{
	for (auto It = PotentialTargets.CreateIterator(); It; ++It)
	{
		AActor* PerceivedActor = It.Key();
		FNeonAIHatredTargetInfo& AIHatredTargetInfo = It.Value();

		if (IsValid(PerceivedActor) && AIHatredTargetInfo.EnemyDetectionMode == ENeonAIEnemyDetectionMode::Recognized)
		{
			if (AIHatredTargetInfo.BroadcastInfo.LastNotifyIntervalTime < 0)
			{
				BroadcastCurrentTarget(PerceivedActor);
				AIHatredTargetInfo.BroadcastInfo.LastNotifyIntervalTime = 0;
			}
			else
			{
				AIHatredTargetInfo.BroadcastInfo.LastNotifyIntervalTime += DeltaTime;
				if (AIHatredTargetInfo.BroadcastInfo.LastNotifyIntervalTime >= TargetBroadcastTimeInterval)
				{
					BroadcastCurrentTarget(PerceivedActor);
					AIHatredTargetInfo.BroadcastInfo.LastNotifyIntervalTime = 0;
				}
			}
		}
	}
}

void UNeonAIHatredComponent::BroadcastCurrentTarget(AActor* TargetActor)
{
	if (IsValid(TargetActor) && NeonAIController)
	{
		NeonAIController->BroadcastPerceptedTarget(TargetActor, true, TargetBroadcastDistance);
	}
}

TArray<FNeonAIResultTargetInfo> UNeonAIHatredComponent::GetPriorityHatredScoreTarget() const
{// todo
	TArray<FNeonAIResultTargetInfo> Result;
	return Result;
}

void UNeonAIHatredComponent::RegisterEnemyTypeAndDetectionRange(ENeonAIEnemyTargetType EnemyType, float TargetSelectDistance)
{
	EnemyTypeToDetectionDisSqrMap.Add(EnemyType, TargetSelectDistance* TargetSelectDistance);
}

void UNeonAIHatredComponent::ConfigVariableOverload()
{
	if (ConfigMaxTrackTimeOfTarget >= 0)
	{
		MaxTrackTimeOfTarget = ConfigMaxTrackTimeOfTarget;
	}
	if (ConfigTargetSelectDistanceLimit >= 0)
	{
		TargetSelectDistanceLimit = ConfigTargetSelectDistanceLimit;
	}
	if (ConfigTargetBroadcastDistance >= 0)
	{
		TargetBroadcastDistance = ConfigTargetBroadcastDistance;
	}
}

bool UNeonAIHatredComponent::IsInPotentialTargets(const AActor* TargetActor)
{
	return IsValid(TargetActor) && PotentialTargets.Contains(TargetActor);
}

bool UNeonAIHatredComponent::IsTargetRecognized(const AActor* TargetActor)
{
	if(TargetActor == nullptr)
		return false;

	if (FNeonAIHatredTargetInfo* HatredTargetInfo = PotentialTargets.Find(TargetActor))
	{
		return HatredTargetInfo->EnemyDetectionMode == ENeonAIEnemyDetectionMode::Recognized;
	}
	return false;
}

void UNeonAIHatredComponent::DebugHaredTarget(float DeltaTime)
{
#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
	for (auto It = PotentialTargets.CreateIterator(); It; ++It)
	{
		AActor* PerceivedActor = It.Key();
		FNeonAIHatredTargetInfo& AIHatredTargetInfo = It.Value();
		
		if (PerceivedActor)
		{
			if (AIHatredTargetInfo.EnemyDetectionMode == ENeonAIEnemyDetectionMode::Perceived)
			{
				DrawDebugSphere(GetWorld(), AIHatredTargetInfo.PerceivedTargetLocation, 40.0f, 24, FColor::Green, /*bool bPersistentLines = */false, /*float LifeTime = */-1.f, /*uint8 DepthPriority = */0, /*float Thickness = */0.f);
			}
			else if (AIHatredTargetInfo.EnemyDetectionMode == ENeonAIEnemyDetectionMode::Recognized)
			{
				DrawDebugSphere(GetWorld(), AIHatredTargetInfo.PerceivedTargetLocation, 40.0f, 24, FColor::Red, /*bool bPersistentLines = */false, /*float LifeTime = */-1.f, /*uint8 DepthPriority = */0, /*float Thickness = */0.f);
			}
		}
	}
#endif
}

#pragma region ["Hatred|Bucket"]

void UNeonAIHatredComponent::InitializeHatredBuckets()
{
	if (bHatredBucketInitialized)
		return;
	if (const UNeonAIHatredConfig* HatredConfig = TryGetHatredConfig())
	{
		HatredBuckets.Reset(ENeonAIHatredBucketType::Max);
		HatredBuckets.AddDefaulted(ENeonAIHatredBucketType::Max);
		SenseIDToHatredTagMap.Reset();
		for (int i = 0; i < ENeonAIHatredBucketType::Max; ++i)
		{
			HatredBuckets[i].Initialize(this, static_cast<ENeonAIHatredBucketType>(i));
		}

		// ensureAlwaysMsgf(HatredConfig->IsInitialized(), TEXT("HatredConfig is not initialized"));
		if (!HatredConfig->IsInitialized())
		{
			UNeonAIHatredConfig* MutableHatredConfig = const_cast<UNeonAIHatredConfig*>(HatredConfig);
			MutableHatredConfig->InitializeHatredConfig();
		}
		SenseIDToHatredTagMap = HatredConfig->GetHatredTagObserveMap();
		bHatredBucketInitialized = true;
		
		HatredTagToConfigIndexMap.Reset();
		for (int i = 0; i < HatredConfig->HatredCalculateInfoWrappers.Num(); ++i)
		{
			const auto& InfoWrapper = HatredConfig->HatredCalculateInfoWrappers[i];
			const auto& Info = InfoWrapper.HatredCalculateInfo;
			if (InfoWrapper.bEnable && IsValid(Info) && Info->HatredTag.IsValid())
			{
				HatredTagToConfigIndexMap.Add(Info->HatredTag, i);
			}
		}
		
		for (auto HatredFilter : HatredConfig->HatredTargetFilters)
		{
			if (HatredFilter)
			{
				UNeonAIHatredTargetFilterBase* DuplicatedObject = DuplicateObject(HatredFilter, this);
				RuntimeHatredTargetFilters.Add(DuplicatedObject);
			}
		}
	}
}

void UNeonAIHatredComponent::TickHatredBuckets(const float DeltaTime)
{
	TRACE_CPUPROFILER_EVENT_SCOPE(TEXT("NeonAI.TickHatredBuckets"));
	TickHatredTargetFilters(DeltaTime);
	
	for (FNeonAIHatredBucket& HatredBucket : HatredBuckets)
	{
		if (HatredBucket.IsValidBucket())
		{
			HatredBucket.Tick(DeltaTime);
		}
	}

	TryUpdateHighestHatredScoreInstanceInBuckets();

	if (LastTargetLostInfo.IsValid())
	{
		LastTargetLostInfo.ValidTime -= DeltaTime;
		if (LastTargetLostInfo.ValidTime <= 0)
		{
			LastTargetLostInfo.Reset();
		}
	}
}

void UNeonAIHatredComponent::ProcessPerceptionUpdateInfo(const FActorPerceptionUpdateInfo& UpdateInfo)
{
	const FAISenseID SenseID = UpdateInfo.Stimulus.Type;
	if (UpdateInfo.Target.IsValid() && SenseIDToHatredTagMap.Contains(SenseID))
	{
		// 过滤掉无效的默认声音感知信息
		if (SenseID == UAISense::GetSenseID(UAISense_Hearing::StaticClass()))
		{
			if (UpdateInfo.Stimulus.Tag == NAME_None)
			{
				return;
			}
		}
		if (UpdateInfo.Stimulus.WasSuccessfullySensed())
		{
			if (SenseID == UAISense::GetSenseID(UAISense_Team::StaticClass()))
			{
				LastHatredBucketBroadcastTimeStamp = GetWorld()->GetTimeSeconds();
			}
		}
		// 感知信息带有修改标记
		if (UpdateInfo.Stimulus.StimulusModifyTag != NAME_None)
		{
			if (LastHighestHatredTargetRuntimeData.IsValid() &&
				LastHighestHatredTargetRuntimeData.TargetActor == UpdateInfo.Target)
			{
				bForceTryGetNewHighestHatredScoreInstance = true;
			}
		}

		bool bSpecifySenseStimulus = UpdateInfo.Stimulus.Tag != NAME_None;
		for (auto& [HatredTag, ObserveStimulusTags] : SenseIDToHatredTagMap[SenseID])
		{
			if (HatredTag.IsValid())
			{
				// 监测特定通道Tag or 全通道Tag
				if ((bSpecifySenseStimulus && ObserveStimulusTags.HasTag(FGameplayTag::RequestGameplayTag(UpdateInfo.Stimulus.Tag)))
					|| ObserveStimulusTags.HasTag(UNeonAISettings::Get().StimulusObserveAllTag))
				if (const UNeonAIHatredCalculateInfo* Info = GetHatredCalculateInfo(HatredTag))
				{
					if (Info->IsTargetActorMatch(UpdateInfo.Target.Get()) && IsPerceptionUpdateInfoValid(UpdateInfo))
					{
						OnReceiveHatredTagPerceptionUpdateInfo(HatredTag, UpdateInfo);
					}
				}
			}
		}
	}
}

void UNeonAIHatredComponent::OnReceiveHatredTagPerceptionUpdateInfo(const FGameplayTag& HatredTag,
	const FActorPerceptionUpdateInfo& UpdateInfo)
{
	if (HatredTag.IsValid())
	{
		FNeonAIHatredScoreInstance* Instance = GetOrCreateHatredScoreInstance(HatredTag, UpdateInfo.Target.Get());
		if (ensureMsgf(Instance, TEXT("HatredTag is invalid!")))
		{
			Instance->OnPerceptionInfoUpdate(UpdateInfo);
		}
	}
}

void UNeonAIHatredComponent::OnReceivedHatredBucketPerceivedEvent(const FGameplayTag& EventTag,
	const FNeonAIHatredPerceivedEventData& HatredEventData) const
{
	if (EventTag.IsValid())
	{
		if (OnHatredPerceivedEvent.IsBound())
		{
			OnHatredPerceivedEvent.Broadcast(EventTag, HatredEventData);
		}
		if (OnHatredPerceivedDynamicEvent.IsBound())
		{
			OnHatredPerceivedDynamicEvent.Broadcast(EventTag, HatredEventData);
		}
	}
}

void UNeonAIHatredComponent::OnReceivedHatredBucketBroadcastScorePerceivedEvent(const FGameplayTag& EventTag,
	const FNeonAIHatredPerceivedEventData& BroadcastEventData) const
{
	if (EventTag.IsValid())
	{
		if (HatredConfigPtr && HatredConfigPtr->BroadcastTriggerTags.HasTag(EventTag))
		{
			if (LastHatredBucketBroadcastTimeStamp == 0.f || GetWorld()->GetTimeSeconds() - LastHatredBucketBroadcastTimeStamp >= UNeonAISettings::Get().BroadcastLimitTime)
			{
				float BroadcastDistance = HatredConfigPtr ? HatredConfigPtr->BroadcastDistance : TargetBroadcastDistance;
				ReportHatredBroadcastEvent(GetWorld(), BroadcastEventData.TargetActor.Get(), BroadcastEventData.TargetLocation, BroadcastDistance, 0.f, BroadcastEventData.HatredScore);
			}
		}
	}
}

const UNeonAIHatredConfig* UNeonAIHatredComponent::TryGetHatredConfig() const
{
	if (IsValid(HatredConfigPtr.Get()))
	{
		return HatredConfigPtr.Get();
	}
	return nullptr;
}

bool UNeonAIHatredComponent::IsHatredBucketValid() const
{
	return IsValid(HatredConfigPtr.Get()) && !HatredBuckets.IsEmpty();
}

const FAIStimulus* UNeonAIHatredComponent::GetTargetSenseStimulus(AActor* TargetActor, const FAISenseID& SenseID) const
{
	if (IsValid(TargetActor) && SenseID.IsValid() && RecordPerceptionComp)
	{
		if (auto* ActorInfo = RecordPerceptionComp->GetActorInfo(*TargetActor))
		{
			if (ActorInfo->LastSensedStimuli.Num() > SenseID)
			{
				return &ActorInfo->LastSensedStimuli[SenseID];
			}
			else
			{
				// should not enter this branch
				check(false);
			}
		}
	}
	return nullptr;
}

const FNeonAIDamageTargetInfo* UNeonAIHatredComponent::GetDamageTargetInfo(const AActor* TargetActor) const
{
	if (!IsValid(TargetActor))
	{
		return nullptr;
	}
	
	return CachePerceptedDamageActors.Find(TargetActor);
}

// TODO: 添加一个排外型的查询接口
bool UNeonAIHatredComponent::WasHatredTagTargetAnyStimulusSuccessfullySensed(const FGameplayTag& HatredTag,
	const AActor* TargetActor) const
{
	// 不接受有TargetActor为空的情况
	if (IsValid(TargetActor))
	{
		if (auto* ActorInfo = RecordPerceptionComp->GetActorInfo(*TargetActor))
		{
			for (auto& Stimulus : ActorInfo->LastSensedStimuli)
			{
				if (SenseIDToHatredTagMap.Contains(Stimulus.Type) && SenseIDToHatredTagMap[Stimulus.Type].Contains(HatredTag))
				{
					const FGameplayTagContainer& ObserveStimulusTags = SenseIDToHatredTagMap[Stimulus.Type][HatredTag];

					// 只查询观测的信息通道
					if ((Stimulus.Tag != NAME_None && ObserveStimulusTags.HasTag(FGameplayTag::RequestGameplayTag(Stimulus.Tag)))
						|| ObserveStimulusTags.HasTag(UNeonAISettings::Get().StimulusObserveAllTag))
					{
						if (Stimulus.WasSuccessfullySensed())
						{
							return true;
						}
					}
				}
			}
		}
	}
	return false;
}

float UNeonAIHatredComponent::GetTargetHighestHatredScoreWithSenseID(const AActor* TargetActor,
                                                                     const FAISenseID& SenseID, const bool bCheckOverPerceived, const bool bCheckOverIdentify, const bool bReturnFirstValid) const
{
	if (IsValid(TargetActor) && SenseID.IsValid())
	{
		if (SenseIDToHatredTagMap.Contains(SenseID))
		{
			FGameplayTagContainer MatchHatredTags;
			for (const auto& [HatredTag, _] : SenseIDToHatredTagMap[SenseID])
			{
				if (HatredTag.IsValid())
				{
					MatchHatredTags.AddTag(HatredTag);
				}
			}
			float HighestHatredScore = 0.f;
			for (const auto& HatredBucket : HatredBuckets)
			{
				if (const auto* HatredScoreInstance = HatredBucket.GetTargetHighestHatredScoreInstanceWithTag(TargetActor, MatchHatredTags, bCheckOverPerceived, bCheckOverIdentify))
				{
					if (bReturnFirstValid)
					{
						return HatredScoreInstance->HatredScore;
					}
					else if (HatredScoreInstance->HatredScore > HighestHatredScore)
					{
						HighestHatredScore = HatredScoreInstance->HatredScore;
					}
				}
			}
			return HighestHatredScore;
		}
		else
		{
			ensureMsgf(false, TEXT("SenseID is invalid!"));
		}
	}
	return 0.f;
}

float UNeonAIHatredComponent::GetTargetHighestHatredScore(const AActor* TargetActor, const bool bCheckOverPerceived,
	const bool bCheckOverIdentify, const bool bReturnFirstValid) const
{
	if (IsValid(TargetActor))
	{
		float HighestHatredScore = 0.f;
		for (const auto& HatredBucket : HatredBuckets)
		{
			if (const auto* HatredScoreInstance = HatredBucket.GetTargetHighestHatredScoreInstance(TargetActor, bCheckOverPerceived, bCheckOverIdentify))
			{
				if (bReturnFirstValid)
				{
					return HatredScoreInstance->HatredScore;
				}
				else if (HatredScoreInstance->HatredScore > HighestHatredScore)
				{
					HighestHatredScore = HatredScoreInstance->HatredScore;
				}
			}
		}
		return HighestHatredScore;
	}
	return 0.f;
}


void UNeonAIHatredComponent::DebugHatredBuckets() const
{
#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
	if (!UE::NeonAI::bDebugHatredComponentBucket)
	{
		return;
	}

	FString DebugInfo = (LocalPawn ? LocalPawn->GetName() : GetOwner()->GetName()) + TEXT(" \n");
	if (ANeonAICharacter* NeonAICharacter = Cast<ANeonAICharacter>(LocalPawn))
	{
		DebugInfo += FString::Printf(TEXT("AI Behaviour Type: %s \n"), *NeonAICharacter->GetCurrentBehaviorStateTag().ToString());
	}

	for (const FNeonAIHatredBucket& HatredBucket : HatredBuckets)
	{
		if (!HatredBucket.IsValidBucket())
		{
			continue;
		}

		DebugInfo += FString::Printf(TEXT("Bucket Type: %d\n"), static_cast<int32>(HatredBucket.Type));

		DebugInfo += HatredBucket.GetDebugString();
	}

	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(-1, 0.f, FColor::Green, DebugInfo);
	}
#endif
}

void UNeonAIHatredComponent::ReportHatredBroadcastEvent(UObject* WorldContextObject, AActor* TargetActor,
	FVector LastKnowLocation, float BroadcastRange, float InformationAge, float Strength) const
{
	if (UAIPerceptionSystem* PerceptionSystem = UAIPerceptionSystem::GetCurrent(WorldContextObject))
	{
		if (Strength <= 0.f)
		{
			NEON_UE_LOG(this, LogNeonAIHatred, Warning, TEXT("%s UNeonAIHatredComponent::ReportHatredBroadcastEvent: BroadcastHatredScore is invalid! TargetActor: %s"), *GetOwner()->GetName(), TargetActor ? *TargetActor->GetName() : TEXT("nullptr"));
			return;
		}
		FAITeamStimulusEvent TeamEvent = FAITeamStimulusEvent(LocalPawn, TargetActor, LastKnowLocation, BroadcastRange, InformationAge, Strength);
		PerceptionSystem->OnEvent(TeamEvent);
	}
}

TArray<AActor*> UNeonAIHatredComponent::GetAllIdentifiedActors() const
{
	TArray<AActor*> AllIdentifiedActors;
	for (const auto& HatredBucket : HatredBuckets)
	{
		TArray<AActor*> IdentifiedActors = HatredBucket.GetValidHatredActors();
		AllIdentifiedActors.Append(IdentifiedActors);
	}
	return AllIdentifiedActors;
}

bool UNeonAIHatredComponent::IsActorIdentified(const AActor* TargetActor) const
{
	if (IsValid(TargetActor))
	{
		// 检测是否是当前目标，加速查找
		if (LastHighestHatredTargetRuntimeData.IsValid() && LastHighestHatredTargetRuntimeData.TargetActor == TargetActor)
		{
			return true;
		}
		for (const auto& HatredBucket : HatredBuckets)
		{
			if (HatredBucket.IsActorBeingHatred(TargetActor))
			{
				return true;
			}
		}
	}
	return false;
}

bool UNeonAIHatredComponent::IsActorValidHatredTarget(const AActor* TargetActor,
                                                      const ENeonAIEnemyDetectionMode ValidMode, const FGameplayTag& HatredTag) const
{
	if (IsValid(TargetActor))
	{
		// 检测是否是当前目标，加速查找
		if (!HatredTag.IsValid() && LastHighestHatredTargetRuntimeData.IsValid() && LastHighestHatredTargetRuntimeData.TargetActor == TargetActor)
		{
			return true;
		}
		for (const auto& HatredBucket : HatredBuckets)
		{
			if (HatredBucket.IsActorBeingHatred(TargetActor, HatredTag, ValidMode))
			{
				return true;
			}
		}
	}
	return false;
}

bool UNeonAIHatredComponent::IsHatredTagHasValidTarget(const FGameplayTag& HatredTag, const ENeonAIEnemyDetectionMode ValidMode) const
{
	if (HatredTag.IsValid())
	{
		ENeonAIHatredBucketType HatredType = GetHatredBucketType(HatredTag);
		if (HatredType != ENeonAIHatredBucketType::Max)
		{
			return HatredBuckets[HatredType].HasValidHatredActor(HatredTag, ValidMode);
		}
	}
	return false;
}

TArray<AActor*> UNeonAIHatredComponent::GetTargetActorsByHatredTag(const FGameplayTag& HatredTag, const ENeonAIEnemyDetectionMode ValidMode) const
{
	TArray<AActor*> IdentifiedActors;
	if (HatredTag.IsValid())
	{
		ENeonAIHatredBucketType HatredType = GetHatredBucketType(HatredTag);
		if (HatredType != ENeonAIHatredBucketType::Max)
		{
			IdentifiedActors = HatredBuckets[HatredType].GetValidHatredActors(HatredTag, ValidMode);
		}
	}
	return IdentifiedActors;
}

void UNeonAIHatredComponent::SetHatredBucketConfig(UNeonAIHatredConfig* InHatredConfig)
{
	if (InHatredConfig && InHatredConfig != HatredConfigPtr)
	{
		NEON_UE_LOG(this, LogNeonAIHatred, Display, TEXT("%s UNeonAIHatredComponent::SetHatredBucketConfig %s"), *GetOwner()->GetName(), *GetNameSafe(InHatredConfig));
		HatredConfigPtr = InHatredConfig;
		// 如果游戏已经开始了，那么重新加载仇恨桶，否则等待游戏开始时自动初始化
		if (HasBegunPlay())
		{
			CleanUpHatredBuckets();
			InitializeHatredBuckets();
		}
	}
}

bool UNeonAIHatredComponent::IsActorPassHatredTargetFilter(const FNeonAIHatredTargetCandidateInfo& CandidateInfo) const
{
	// 检查全局过滤
	if (const UNeonAIManager* AIManager = UNeonAIManager::Get(this))
	{
		if (!AIManager->IsActorPassHatredTargetFilter(CandidateInfo))
		{
			return false;
		}
	}
	
	// 检查实例过滤
	if (HasHatredTargetFilters())
	{
		for (const auto& Filter : RuntimeHatredTargetFilters)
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

void UNeonAIHatredComponent::TickHatredTargetFilters_Implementation(const float DeltaTime)
{
	TArray<int> InvalidFilterIndexes;
	for (int32 Index = 0; Index < RuntimeHatredTargetFilters.Num(); Index++)
	{
		if (IsValid(RuntimeHatredTargetFilters[Index]))
		{
			RuntimeHatredTargetFilters[Index]->Tick(DeltaTime);
			if (!RuntimeHatredTargetFilters[Index]->IsValidFilter())
			{
				InvalidFilterIndexes.Add(Index);
			}
		}
	}
	for (int i = InvalidFilterIndexes.Num() - 1; i >= 0; i--)
	{
		RuntimeHatredTargetFilters.RemoveAtSwap(InvalidFilterIndexes[i]);
	}
}

void UNeonAIHatredComponent::AddHatredTargetFilter(UNeonAIHatredTargetFilterBase* Filter)
{
	if (IsValid(Filter))
	{
		RuntimeHatredTargetFilters.Add(Filter);
	}
}

void UNeonAIHatredComponent::BlockAllHatredTargetSelection(float BlockTime)
{
	UNeonAIHatredTargetFilterBase* BlockAllFilter = NewObject<UNeonAIHatredTargetFilter_BlockAll>(GetTransientPackage(), UNeonAIHatredTargetFilter_BlockAll::StaticClass());
	BlockAllFilter->SetValidTime(BlockTime);
	AddHatredTargetFilter(BlockAllFilter);
}

void UNeonAIHatredComponent::UnblockAllHatredTargetSelection()
{
	for (auto It = RuntimeHatredTargetFilters.CreateIterator(); It; ++It)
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

FNeonAIHatredScoreInstance* UNeonAIHatredComponent::GetOrCreateHatredScoreInstance(const FGameplayTag& HatredTag,
                                                                                   AActor* TargetActor, const bool bCanCreate)
{
	ENeonAIHatredBucketType BucketType = GetHatredBucketType(HatredTag);
	if (HatredBuckets.Num() > BucketType)
	{
		return HatredBuckets[BucketType].GetOrCreateHatredScoreInstance(HatredTag, TargetActor, bCanCreate);
	}
	else
	{
		FString ActorDebugMsg = TargetActor ? TargetActor->GetName() : TEXT("nullptr");
		NEON_UE_LOG(this, LogNeonAIHatred, Error, TEXT("%s UNeonAIHatredComponent::GetOrCreateHatredScoreInstance bucket type is invalid! HatredTag: %s, Actor Msg: %s"), *GetOwner()->GetName(), *HatredTag.ToString(), *ActorDebugMsg);
	}
	return nullptr;
}

bool UNeonAIHatredComponent::RemoveHatredScoreInstance(const FGameplayTag& HatredTag, AActor* TargetActor)
{
	ENeonAIHatredBucketType BucketType = GetHatredBucketType(HatredTag);
	if (HatredBuckets.Num() > BucketType)
	{
		return HatredBuckets[BucketType].RemoveHatredScoreInstance(HatredTag, TargetActor);
	}
	else
	{
		FString ActorDebugMsg = TargetActor ? TargetActor->GetName() : TEXT("nullptr");
		NEON_UE_LOG(this, LogNeonAIHatred, Error, TEXT("%s UNeonAIHatredComponent::RemoveHatredScoreInstance bucket type is invalid! HatredTag: %s, Actor Msg: %s"), *GetOwner()->GetName(), *HatredTag.ToString(), *ActorDebugMsg);
	}
	return false;
}

void UNeonAIHatredComponent::CleanUpHatredBuckets()
{
	if (bHatredBucketInitialized)
	{
		bHatredBucketInitialized = false;

		// 仇恨清空时，通知所有仇恨感知的Actor相关信息
		TSet<AActor*> AllHatredTargetActors;
		for (const auto& HatredBucket : HatredBuckets)
		{
			AllHatredTargetActors.Append(HatredBucket.CollectAllActorInBucket());
		}
		for (AActor* HatredTargetActor : AllHatredTargetActors)
		{
			if (UNeonAIInteractionTargetComponent* AIInteractionTargetComponent = UE::NeonAI::GetInteractionTargetComponent(HatredTargetActor))
			{
				AIInteractionTargetComponent->NotifyPerceptionFinished(GetLocalPawn());
			}
		}
		
		if (!HatredBuckets.IsEmpty())
		{
			NEON_UE_LOG(this, LogNeonAIHatred, Display, TEXT("%s UNeonAIHatredComponent::CleanUpHatredBuckets"), *GetOwner()->GetName());
			HatredBuckets.Empty();
		}

		// 仇恨清空时，通知最高仇恨目标Actor仇恨信息
		if (LastHighestHatredTargetRuntimeData.IsValid())
		{
			if (UNeonAIInteractionTargetComponent* AIInteractionTargetComponent = UE::NeonAI::GetInteractionTargetComponent(LastHighestHatredTargetRuntimeData.TargetActor.Get()))
			{
				AIInteractionTargetComponent->NotifyHatred(GetLocalPawn(), false);
			}
		}
		LastHighestHatredTargetRuntimeData.Reset();
		SenseIDToHatredTagMap.Empty();
		LastTargetLostInfo.Reset();
		RuntimeHatredTargetFilters.Empty();

		if (UWorld* World = GetWorld())
		{
			for (TPair<TObjectPtr<AActor>, FNeonAIDamageTargetInfo> TargetInfo : CachePerceptedDamageActors)
			{
				World->GetTimerManager().ClearTimer(TargetInfo.Value.ClearAccumDamage_TimerHandle);
			}
		}
		CachePerceptedDamageActors.Empty();

	}
}

ENeonAIHatredBucketType UNeonAIHatredComponent::GetHatredBucketType(const FGameplayTag& HatredTag) const
{
	if (const UNeonAIHatredCalculateInfo* CalculateInfo = GetHatredCalculateInfo(HatredTag))
	{
		return CalculateInfo->BuckType;
	}
	return ENeonAIHatredBucketType::Max;
}

const UNeonAIHatredCalculateInfo* UNeonAIHatredComponent::GetHatredCalculateInfo(const FGameplayTag& HatredTag) const
{
	if (HatredTag.IsValid())
	{
		if (const UNeonAIHatredConfig* HatredConfig = TryGetHatredConfig())
		{
			if (HatredTagToConfigIndexMap.Contains(HatredTag))
			{
				const int32 ConfigIndex = HatredTagToConfigIndexMap[HatredTag];
				if (ConfigIndex < HatredConfig->HatredCalculateInfoWrappers.Num())
				{
					const auto& InfoWrapper = HatredConfig->HatredCalculateInfoWrappers[ConfigIndex];
					return InfoWrapper.HatredCalculateInfo;
				}
			}
			
			for (auto InfoWrapper : HatredConfig->HatredCalculateInfoWrappers)
			{
				if (InfoWrapper.bEnable && IsValid(InfoWrapper.HatredCalculateInfo) && InfoWrapper.HatredCalculateInfo->HatredTag == HatredTag)
				{
					return InfoWrapper.HatredCalculateInfo;
				}
			}
		}
	}
	return nullptr;
}

const FNeonAIHatredTargetRuntimeData& UNeonAIHatredComponent::GetHighestHatredTargetRuntimeData() const
{
	return LastHighestHatredTargetRuntimeData;
}

bool UNeonAIHatredComponent::TryUpdateHighestHatredScoreInstanceInBuckets()
{
	const float CurrentTime = GetWorld()->TimeSeconds;
	FNeonAIHatredScoreInstance* NewHighestHatredScoreInstance = nullptr;
	for (FNeonAIHatredBucket& HatredBucket : HatredBuckets)
	{
		if (!HatredBucket.IsValidBucket())
		{
			continue;
		}

		NewHighestHatredScoreInstance = HatredBucket.GetCachedHighestHatredScoreInstance();
		if (NewHighestHatredScoreInstance)
		{
			break;
		}
	}

	// Locate the previous score instance if it is still alive.
	FNeonAIHatredScoreInstance* OldHatredScoreInstance = LastHighestHatredTargetRuntimeData.IsValid() ?
		GetOrCreateHatredScoreInstance(LastHighestHatredTargetRuntimeData.HatredTag, LastHighestHatredTargetRuntimeData.TargetActor.Get(), false) : nullptr;

	const bool bHadPreviousTarget = LastHighestHatredTargetRuntimeData.IsValid();
	const bool bHasNewTarget = NewHighestHatredScoreInstance != nullptr;
	const bool bChangedInstance = OldHatredScoreInstance != NewHighestHatredScoreInstance;

	if (bChangedInstance)
	{
		const FNeonAIHatredTargetRuntimeData CacheOldTargetRuntimeData = LastHighestHatredTargetRuntimeData;

		// Clear old highest mark and record loss info when the previous instance vanishes.
		if (OldHatredScoreInstance)
		{
			OldHatredScoreInstance->SetIsHighestScoreTarget(false);
		}

		if (bHadPreviousTarget)
		{
			LastTargetLostInfo.Reset();
			LastTargetLostInfo.TargetData = LastHighestHatredTargetRuntimeData;
			LastTargetLostInfo.ValidTime = UNeonAIBehaviorSettings::Get()->TargetLostInfoStoreTime;
			LastTargetLostInfo.TargetLostType = (OldHatredScoreInstance && OldHatredScoreInstance->WasAnySenseBlocked()) ?
				ENeonAIHatredTargetLostType::SenseBlocked : ENeonAIHatredTargetLostType::Natural;
		}

		if (bHasNewTarget)
		{
			NewHighestHatredScoreInstance->SetIsHighestScoreTarget(true);
		}

		LastHighestHatredTargetRuntimeData.UpdateFrom(this, NewHighestHatredScoreInstance);
		LastHatredTargetChooseTimeStamp = CurrentTime;

		const bool bActorChanged = CacheOldTargetRuntimeData.TargetActor != LastHighestHatredTargetRuntimeData.TargetActor;
		if (bActorChanged)
		{
			OnHighestHatredTargetActorChange(CacheOldTargetRuntimeData, LastHighestHatredTargetRuntimeData);
		}

		if (OnHatredTargetChangeEvent.IsBound())
		{
			OnHatredTargetChangeEvent.Broadcast(CacheOldTargetRuntimeData, LastHighestHatredTargetRuntimeData);
		}
	}
	// 仇恨目标未变，仅更新仇恨信息
	else if (NewHighestHatredScoreInstance)
	{
		LastHighestHatredTargetRuntimeData.UpdateFrom(this, NewHighestHatredScoreInstance);
	}
	// No new target and previous instance is gone; clear runtime data so listeners can observe loss.
	else if (bHadPreviousTarget)
	{
		const FNeonAIHatredTargetRuntimeData CacheOldTargetRuntimeData = LastHighestHatredTargetRuntimeData;
		LastTargetLostInfo.Reset();
		LastTargetLostInfo.TargetData = LastHighestHatredTargetRuntimeData;
		LastTargetLostInfo.ValidTime = UNeonAIBehaviorSettings::Get()->TargetLostInfoStoreTime;
		LastTargetLostInfo.TargetLostType = ENeonAIHatredTargetLostType::Natural;

		LastHighestHatredTargetRuntimeData.Reset();
		LastHatredTargetChooseTimeStamp = CurrentTime;

		if (OnHatredTargetChangeEvent.IsBound())
		{
			OnHatredTargetChangeEvent.Broadcast(CacheOldTargetRuntimeData, LastHighestHatredTargetRuntimeData);
		}
	}

#if ENABLE_VISUAL_LOG
	UE_VLOG_BOX(GetLocalPawn(), LogNeonAI, Log, FBox(LastHighestHatredTargetRuntimeData.TargetLocation - FVector(20.f), LastHighestHatredTargetRuntimeData.TargetLocation + FVector(20.f)), FColor::Yellow, TEXT("Highest Hatred Target Location"));
#endif 
	
	bForceTryGetNewHighestHatredScoreInstance = false;
	return true;
}

void UNeonAIHatredComponent::OnHighestHatredTargetActorChange(const FNeonAIHatredTargetRuntimeData& OldHatredTargetData, const FNeonAIHatredTargetRuntimeData& NewHatredTargetData)
{
	NEON_UE_LOG(this, LogNeonAIHatred, Log, TEXT("%s hatred target actor change, old: %s, new: %s"), *GetNameSafe(GetLocalPawn()),
		*GetNameSafe(OldHatredTargetData.TargetActor.Get()), *GetNameSafe(NewHatredTargetData.TargetActor.Get()));

	if (UNeonAIInteractionTargetComponent* InteractionComp = UE::NeonAI::GetInteractionTargetComponent(OldHatredTargetData.TargetActor.Get()))
	{
		InteractionComp->NotifyHatred(GetLocalPawn(), false);
	}

	if (UNeonAIInteractionTargetComponent* InteractionComp = UE::NeonAI::GetInteractionTargetComponent(NewHatredTargetData.TargetActor.Get()))
	{
		InteractionComp->NotifyHatred(GetLocalPawn(), true);
	}
}

bool UNeonAIHatredComponent::IsPerceptionUpdateInfoValid(const FActorPerceptionUpdateInfo& UpdateInfo)
{
	if (LocalPawn == nullptr) InitLocalPawn();

	if (INeonDamageHandlerInterface* DamageHandlerInterface = Cast<INeonDamageHandlerInterface>(UpdateInfo.Target.Get()))
	{
		// 过滤死亡目标
		if (!DamageHandlerInterface->IsAlive())
		{
			return false;
		}
	}

	if (const ANeonCharacterBase* CharacterBase = Cast<ANeonCharacterBase>(UpdateInfo.Target.Get()))
	{
		// 过滤倒地状态
		if (CharacterBase->IsDowned())
		{
			return false;
		}
	}
	
	return UNeonAIBlueprintLibrary::IsHostile(LocalPawn, UpdateInfo.Target.Get());
}
#pragma endregion

#pragma region [ActorPool]
void UNeonAIHatredComponent::PrepareForGame(const ENeonPoolingRequestType PoolingRequestType)
{
	check(PoolingRequestType == ENeonPoolingRequestType::Authority);
	InitializeHatredBuckets();
}

void UNeonAIHatredComponent::PrepareForPooling(const ENeonPoolingRequestType PoolingRequestType)
{
	check(PoolingRequestType == ENeonPoolingRequestType::Authority);
	CleanUpHatredBuckets();
}
#pragma endregion
