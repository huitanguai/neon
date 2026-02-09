// Fill out your copyright notice in the Description page of Project Settings.


#include "AbilitySystem/Abilities/Hero/Hero1002/NeonScanComponent.h"

#include "AkGameplayStatics.h"
#include "DrawDebugHelpers.h"
#include "LyraLogChannels.h"
#include "NeonScanData.h"
#include "NeonScanLibrary.h"
#include "NiagaraFunctionLibrary.h"
#include "AbilitySystem/NeonAbilitySystemBlueprintLibrary.h"
#include "Character/LyraCharacter.h"
#include "Engine/OverlapResult.h"
#include "Engine/SkeletalMesh.h"
#include "Equipment/Projectile/NeonProjectileBase.h"
#include "Equipment/Projectile/Fragments/ProjectileFragment_Message.h"
#include "Tools/NeonBlueprintFunctionLibrary.h"
#include "Tools/NeonDamageManagerSubsystem.h"
#include "UI/IndicatorSystem/IndicatorDescriptor.h"
#include "UI/IndicatorSystem/LyraIndicatorManagerComponent.h"

/*
NeonScanComponent: Suggestions for improvement (non-functional notes)

1) Unify screen-space checks
   - Prefer using CheckInsideScreenArea(...) exclusively. The legacy helpers
     CheckInsideShrinkBox(...) and CheckInsideCircle(...) each fetch the
     PlayerController internally and duplicate projection logic. Consider:
       • Deprecating the legacy helpers or making them private wrappers that
         delegate to CheckInsideScreenArea with a provided controller/viewport.
       • Passing APlayerController* consistently from callers to avoid repeated
         UGameplayStatics::GetPlayerController calls.

2) Avoid repeated allocations/calls
   - Reserve capacity for temporary arrays (e.g., TopKDistances, OutTopK) when
     the expected count is known (CandidateK or TargetActors.Num()).
   - Cache collision/trace query params for occlusion checks if called often.

3) Selection performance
   - When only TopK is needed, avoid full sorts. Consider Algo::IntroSort only
     after an Algo::NthElement-like partition (UE has Algo::NthElement).
     Alternatively, maintain a small max-heap of size K during iteration.

4) Const-correctness and purity
   - Mark methods that don’t modify state as const (e.g., IsTargetBlocked,
     FilterOccludedTargets if feasible, though they currently mutate arrays).
   - Consider making FScanContext a USTRUCT(BlueprintType) if it needs to be
     configured/inspected in Blueprints. If kept as a plain struct, keep it
     in the header with clear documentation (already good).

5) API clarity and naming
   - FilterScanResults constructs a FScanContext internally with Circle shape,
     while FilterShrinkRadiusResults uses Box. Consider a single public method
     that accepts an explicit FScanContext to reduce duplication and hidden
     assumptions. Keep the convenience wrappers if heavily used by BP.

6) Reliability and edge cases
   - Early-out when AbilityConfig is null in all public methods. Most places
     already guard, but unifying the pattern improves safety.
   - Ensure occlusion checks skip targets with invalid components or when the
     owner lacks a valid pawn/controller.

7) Minor polish
   - Use local lambdas with captures sparingly; extract to small private methods
     if they become large (readability, debug-ability).
   - Add explicit comments around big-monster prioritization for future tuning
     (tie-breakers, distance thresholds).
*/


UNeonScanComponent::UNeonScanComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	SetIsReplicatedByDefault(true);
	// 最后再更新niagara
	PrimaryComponentTick.TickGroup = TG_PostUpdateWork;
}

bool UNeonScanComponent::IsNotDedicatedServer()
{
	if (GetNetMode() == NM_DedicatedServer)
	{
		return false;
	}
	return true;
}

void UNeonScanComponent::FilterScanResults(TArray<AActor*>& OutTopK, TSet<AActor*>& OutFullValidTargets,
                                           const TArray<AActor*>& TargetActors)
{
	FScanContext Ctx;
	Ctx.Shape = ETargetScreenShape::Circle;
	Ctx.Ratio = ScanCircleShrinkRatio;
	Ctx.TopK = AbilityConfig->ScanConfig.MaxLockedTargets;
	Ctx.CandidateK = AbilityConfig->CandidateK;
	Ctx.bPrioritizeBigMonster = true;

	FilterScan_Internal(Ctx, TargetActors, OutTopK, &OutFullValidTargets, true);
}

void UNeonScanComponent::FilterShrinkRadiusResults(TArray<AActor*>& OutTopK, const TArray<AActor*>& TargetActors, bool bNormalScanActivated)
{
	int32 TopKVal;
	if (CurrentShrinkRatio <= AbilityConfig->HomingConfig.MinScanRatio)
		TopKVal = 1;
	else
		TopKVal = AbilityConfig->HomingConfig.NumProjectiles;

	FScanContext Ctx;
	Ctx.Shape = ETargetScreenShape::Box;
	Ctx.Ratio = CurrentShrinkRatio;
	Ctx.TopK = TopKVal;
	Ctx.CandidateK = AbilityConfig->CandidateK;
	Ctx.bPrioritizeBigMonster = bNormalScanActivated;

	FilterScan_Internal(Ctx, TargetActors, OutTopK, nullptr, true);
}

void UNeonScanComponent::FilterScan_Internal(const FScanContext& Ctx, const TArray<AActor*>& TargetActors,
                                             TArray<AActor*>& OutTopK, TSet<AActor*>* OutFullValidTargets, bool bDoOcclusionCheck)
{
	auto PC = UGameplayStatics::GetPlayerController(this, 0);
	if (!IsValid(PC) || !AbilityConfig) return;

	// 获取视口数据
	int32 ViewportX, ViewportY;
	PC->GetViewportSize(ViewportX, ViewportY);
	FVector2D ScreenCenter(ViewportX * 0.5f, ViewportY * 0.5f);

	TArray<FTargetDistance> TopKDistances;
	// TODO Refactor
	IterateAndFilterTargets(
		TopKDistances,
		OutFullValidTargets,
		TargetActors,
		[this, OutFullValidTargets, &Ctx, ViewportX, ViewportY, PC, ScreenCenter](AActor* Target, float& OutDistance)
		{
			if (!IsValid(PC))
				return false;

			if (Ctx.bPrioritizeBigMonster)
			{
				if (AbilityConfig->TargetDataMap.Contains(Target->GetClass()))
				{
					// 合法的周围所有的大怪
					if (OutFullValidTargets) 
					{
						OutFullValidTargets->Add(Target);
					}
				}
				else
				{
					return false;
				}
			}

			// 阵营判断
			const FGenericTeamId TargetTeamId = UNeonAbilitySystemBlueprintLibrary::GetTeamIDFromActor(Target);
			const FGenericTeamId OwningTeamId = UNeonAbilitySystemBlueprintLibrary::GetTeamIDFromActor(GetOwner());
			if (OwningTeamId == TargetTeamId)
			{
				return false;
			}
			
			return UNeonScanLibrary::CheckInsideScreenArea(Target->GetActorLocation(), OutDistance, Ctx.Shape,	PC,
				ScreenCenter, ViewportX, ViewportY, Ctx.Ratio);
		}
		);

	// 是否只锁大怪？
	if (!Ctx.bPrioritizeBigMonster)
	{
		TArray<FTargetDistance> BigMonsters, SmallMonsters;
		for (const auto& TD : TopKDistances)
		{
			if (ANeonAICharacter* NeonAI = Cast<ANeonAICharacter>(TD.Target))
			{
				if (AbilityConfig->TargetDataMap.Contains(NeonAI->GetClass()))
					BigMonsters.Add(TD);
				else
					SmallMonsters.Add(TD);
			}
		}
		if (BigMonsters.Num() == 0) BigMonsters = MoveTemp(SmallMonsters);
		TopKDistances = MoveTemp(BigMonsters);
	}

	ProcessCandidateTargets(TopKDistances, Ctx.TopK, Ctx.CandidateK, bDoOcclusionCheck, PC);

	OutTopK.Reserve(TopKDistances.Num());
	for (const auto& TD : TopKDistances)
	{
		OutTopK.Add(TD.Target);
	}
}

void UNeonScanComponent::ProcessCandidateTargets(TArray<FTargetDistance>& OutTargetDistances,
                                                 int32 TopK, int32 CandidateK, bool bDoOcclusionCheck, APlayerController* PC)
{
	// 多取候选
	TArray<FTargetDistance> CandidateTargets;
	UNeonBlueprintFunctionLibrary::GetTopN(OutTargetDistances, TopK + CandidateK, CandidateTargets);

	// 遮挡检测
	if (bDoOcclusionCheck && PC)
	{
		FVector CameraLocation;
		FRotator CameraRotation;
		PC->GetPlayerViewPoint(CameraLocation, CameraRotation);
		UNeonScanLibrary::FilterOccludedTargets(CandidateTargets, CameraLocation, ECC_Visibility, GetOwner());
	}

	// 最终TopK
	UNeonBlueprintFunctionLibrary::GetTopN(CandidateTargets, TopK, OutTargetDistances);
}

void UNeonScanComponent::BeginPlay()
{
	if (AbilityConfig)
	{
		AbilityConfig->bIsTargetDataMapInitialized = false;
		AbilityConfig->InitTargetDataFromDataTable();
		ScanCircleShrinkRatio = AbilityConfig->ScanConfig.ScanCircleShrinkRatio;
	}
	
	Super::BeginPlay();
}

void UNeonScanComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	ClearAllIndicators();
	Super::EndPlay(EndPlayReason);
}
#pragma region WeakScan
void UNeonScanComponent::AddWeakScanWidget()
{
	if (const APawn* PawnOwner = Cast<APawn>(GetOwner()))
	{
		if (!PawnOwner->IsLocallyControlled())
		{
			return;
		}
		
		APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
		ALyraPlayerController* LyraPC = Cast<ALyraPlayerController>(PC);

		ULyraIndicatorManagerComponent* Manager = ULyraIndicatorManagerComponent::GetComponent(LyraPC);
		if (!Manager) return;
	}
}
#pragma endregion
#pragma region Connect
TArray<AActor*> UNeonScanComponent::InitTargetEnemies(FVector AimLocation)
{
	MarkedEnemies.Empty();
	HitCounterMap.Empty();
	
	TArray<FOverlapResult> OutResults;
	FCollisionObjectQueryParams ObjectParams; 
	for (auto CollisionChannel: AbilityConfig->ObjectType)
	{
		ObjectParams.AddObjectTypesToQuery(CollisionChannel);
	}
	FCollisionQueryParams QueryParams;
	if (IsValid(GetOwner())) QueryParams.AddIgnoredActor(GetOwner());

	FVector DirToCharacter = (GetOwner()->GetActorLocation() - AimLocation).GetSafeNormal();
	FRotator LookRot = DirToCharacter.Rotation();
	LookRot.Pitch = 0.f;
	LookRot.Yaw -= 45.f;
	FVector HalfExtent = FVector(AbilityConfig->ConductConfig.SkillRadius);
	
	GetWorld()->OverlapMultiByObjectType(OutResults, AimLocation, LookRot.Quaternion(), ObjectParams,
	 FCollisionShape::MakeBox(HalfExtent), QueryParams);

#if WITH_EDITOR
	if (AbilityConfig->ConductConfig.bDebug)
	{
		DrawDebugBox(GetWorld(), AimLocation, HalfExtent, LookRot.Quaternion(), FColor::Red, false, 5.f);
	}
#endif
	
	TArray<AActor*> TargetActors;
	for (const auto& Result : OutResults)
	{
		auto AICharacter = Cast<ANeonAICharacter>(Result.GetActor());
		if (AICharacter->IsAlive() && AICharacter->GetRoleType() == ERoleType::Monster)
		{
			TargetActors.Add(AICharacter);
		}
	}

	TotalHitCount = TargetActors.Num();
	CurrentHitCount = 0;

	return TargetActors;
}

void UNeonScanComponent::ConductDamage(AActor* SourceEnemy, float Radius)
{
	if (!IsValid(SourceEnemy) || !MarkedEnemies.Contains(SourceEnemy))
	{
		return;
	}

	auto AICharacter = Cast<ANeonAICharacter>(SourceEnemy);
	if (!AICharacter)
	{
		return;
		/*if (!AICharacter->IsAlive())
		{
			MarkedEnemies.Remove(SourceEnemy);
			return;
		}*/
	}
	
	const FVector SourceLoc = SourceEnemy->GetActorLocation();

	TArray<AActor*> Neighbors = UNeonScanLibrary::GetActorsInRadiusSorted(MarkedEnemies, SourceEnemy, Radius);
	
	// 服务器先行，同时从MarkedEnemies移除
	RemoveMarkedTarget(AICharacter);
	TriggerMarkExplosion(SourceEnemy);

	// 获取范围内（未被移除的）邻居
	for (AActor* Neighbor : Neighbors)
	{
		if (MarkedEnemies.Contains(Neighbor))
		{
			if (auto Character = Cast<ANeonAICharacter>(Neighbor))
			{
				if (!Character->IsAlive())
				{
					MarkedEnemies.Remove(Neighbor);
					continue;
				}
			}
			
			float Distance = FVector::Dist(Neighbor->GetActorLocation(), SourceLoc);
			float NewDelay = Distance / AbilityConfig->ConductConfig.ConductionSpeed;

			// TODO
			if (FTimerHandle* ExistingHandle = PendingConductions.Find(Neighbor))
			{
				float Remaining = GetWorld()->GetTimerManager().GetTimerRemaining(*ExistingHandle);

				if (Remaining <= NewDelay)
					continue; // 原来更快，忽略

				// 原来的更慢 → 替换
				GetWorld()->GetTimerManager().ClearTimer(*ExistingHandle);
				PendingConductions.Remove(Neighbor);
			}

			// 设置延迟定时器
			FTimerHandle Handle;
			FTimerDelegate Delegate;
			Delegate.BindUFunction(this, FName("ConductDamage"), Neighbor, Radius);
			
			GetWorld()->GetTimerManager().SetTimer(Handle, Delegate, NewDelay, false);
			PendingConductions.Add(Neighbor, Handle);
		}
	}
}

void UNeonScanComponent::ActivateConnect(FGameplayTag ProjectileMessageTag)
{
	bIsVoiceLinePlayed = false;
	if (bIsConnected)
	{
		DeactivateConnect();
	}
	
	auto Character = Cast<ACharacter>(GetOwner());
	if (!IsValid(Character)) return;

	if (ProjectileMessageTag.IsValid())
	{
		UGameplayMessageSubsystem& MessageSubsystem = UGameplayMessageSubsystem::Get(this);
		ProjectileMessageHandle = MessageSubsystem.RegisterListener(ProjectileMessageTag, this, &ThisClass::OnReceiveConnectProjectileMessage);
	}

	// 只有服务器监听伤害信息
	if (GetOwnerRole() == ROLE_Authority)
	{
		if (UNeonDamageManagerSubsystem* DamageManagerSubsystem = UNeonDamageManagerSubsystem::Get(this))
		{
			DamageManagerSubsystem->OnDamageApplied.AddUniqueDynamic(this, &ThisClass::OnDamageAppliedCallback);
		}
	}

	bIsConnected = true;
}

void UNeonScanComponent::DeactivateConnect()
{
	ProjectileMessageHandle.Unregister();
	
	if (GetOwnerRole() == ROLE_Authority)
	{
		if (UNeonDamageManagerSubsystem* DamageManagerSubsystem = UNeonDamageManagerSubsystem::Get(this))
		{
			DamageManagerSubsystem->OnDamageApplied.RemoveDynamic(this, &ThisClass::OnDamageAppliedCallback);
		}
	}

	for (auto& Pair : ConnectTimerMap)
	{
		if (Pair.Value.IsValid())
		{
			GetWorld()->GetTimerManager().ClearTimer(Pair.Value);
		}
	}

	ClearAllIndicators();

	bIsConnected = false;
}

TArray<AActor*> UNeonScanComponent::GetMarkedEnemiesInRadius(AActor* Center, float Radius) const
{
	TArray<AActor*> Result;
	Result.Reserve(MarkedEnemies.Num() / 2);
	
	if (!Center) return Result;
	float RadiusSq = Radius * Radius;
	const FVector CenterLoc = Center->GetActorLocation();
	
	for (AActor* Enemy : MarkedEnemies)
	{
		if (!IsValid(Enemy) || Enemy == Center) continue;
		if (auto Character = Cast<ANeonCharacterBase>(Enemy))
		{
			if (!Character->IsAlive()) continue;
			float DistSq = FVector::DistSquared(Enemy->GetActorLocation(), CenterLoc);
			if (DistSq <= RadiusSq)
			{
				Result.Add(Enemy);
			}
		}
	}

	// 按距离从近到远排序
	Result.Sort([Center](const AActor& A, const AActor& B)
	{
		return FVector::Dist(A.GetActorLocation(), Center->GetActorLocation()) <
			   FVector::Dist(B.GetActorLocation(), Center->GetActorLocation());
	});

	return Result;
}


void UNeonScanComponent::IntersectMarkedEnemies(const TArray<AActor*>& InArray, TArray<AActor*>& Result)
{
	Result = InArray.FilterByPredicate([this](AActor* Actor)
	{
		return MarkedEnemies.Contains(Actor);
	});
}

void UNeonScanComponent::SetIndicator(ANeonCharacterBase* Target, ULyraIndicatorManagerComponent* Manager, USceneComponent* TargetComp, FName RandomBoneName)
{
	for (int32 i = 0; i < AbilityConfig->ConductConfig.IndicatorNumber; i++)
	{
		UIndicatorDescriptor* Indicator = NewObject<UIndicatorDescriptor>(Manager);
		Indicator->SetSceneComponent(TargetComp);
		Indicator->SetComponentSocketName(RandomBoneName);
		Indicator->SetIndicatorClass(AbilityConfig->ConductConfig.IndicatorWidgetClass);
	
		float Radius = AbilityConfig->ConductConfig.IndicatorRadius; // 配置半径
		float u = FMath::FRand();
		float r = Radius * FMath::Pow(u, 1.0f/3.0f);
		FVector dir = FMath::VRand();

		Indicator->SetWorldPositionOffset(dir * r);

		Manager->AddIndicator(Indicator);
		IndicatorMap.FindOrAdd(Target).Add(Indicator);
	}
}

void UNeonScanComponent::AddIndicator(ANeonCharacterBase* Target)
{
	if (const APawn* PawnOwner = Cast<APawn>(GetOwner()))
	{
		if (!PawnOwner->IsLocallyControlled())
		{
			return;
		}
		
		APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
		ALyraPlayerController* LyraPC = Cast<ALyraPlayerController>(PC);
		
		if (AbilityConfig->ConductConfig.IndicatorWidgetClass.IsNull())
		{
			return;
		}
		
		ULyraIndicatorManagerComponent* Manager = ULyraIndicatorManagerComponent::GetComponent(LyraPC);
		if (!Target || !Manager) return;

		TArray<FName> BoneNamesToExclude = AbilityConfig->ConductConfig.BoneNames;
		USkeletalMeshComponent* MeshComp = Target->GetMesh();
		if (MeshComp && MeshComp->GetSkeletalMeshAsset())
		{
			const FReferenceSkeleton& RefSkeleton = MeshComp->GetSkeletalMeshAsset()->GetRefSkeleton();
			TArray<FName> BonePool;
			for (int32 BoneIndex = 0; BoneIndex < RefSkeleton.GetNum(); ++BoneIndex)
			{
				FName BoneName = RefSkeleton.GetBoneName(BoneIndex);

				// 如果该骨骼不在排除列表，则加入可选池
				if (!BoneNamesToExclude.Contains(BoneName))
				{
					BonePool.Add(BoneName);
				}
			}
			BonePool.Sort([](const FName&, const FName&){ return FMath::RandBool(); });

			int32 Count = FMath::Min(AbilityConfig->ConductConfig.RandomIndicatorNumber, BonePool.Num());

			for (int32 i = 0; i < Count; i++)
			{
				SetIndicator(Target, Manager, MeshComp, BonePool[i]);
			}
		}
		
		for (const auto& Name : AbilityConfig->ConductConfig.BoneNames)
		{
			if (MeshComp)
			{
				SetIndicator(Target, Manager, MeshComp, Name);
			}
			else
			{
				SetIndicator(Target, Manager, Target->GetRootComponent(), Name);
			}
		}
		
	}
}

void UNeonScanComponent::ClientSyncMarkedEnemies_Implementation(const TArray<AActor*>& Enemies)
{
	// TODO Difference
	TSet<AActor*> ServerSet(Enemies);

	for (AActor* Enemy : ServerSet)
	{
		if (!MarkedEnemies.Contains(Enemy))
		{
			// 新增：加入本地集合，并添加UI
			MarkedEnemies.Add(Enemy);
			AddIndicator(Cast<ANeonCharacterBase>(Enemy));
		}
	}
	
	TArray<AActor*> ToRemove;
	for (AActor* Enemy : MarkedEnemies)
	{
		if (!ServerSet.Contains(Enemy))
		{
			ToRemove.Add(Enemy);
		}
	}

	
	for (AActor* Enemy : ToRemove)
	{
		MarkedEnemies.Remove(Enemy);
		RemoveMarkedTarget(Cast<ANeonCharacterBase>(Enemy));
	}
}

void UNeonScanComponent::RemoveMarkedTarget(ACharacter* Target)
{
	if (Target)
	{
		auto Character = Cast<ACharacter>(GetOwner());
		if (!IsValid(Character)) return;

		// 更新集合
		MarkedEnemies.Remove(Target);

		// 去掉Timer
		if (FTimerHandle* Handle = ConnectTimerMap.Find(Target))
		{
			GetWorld()->GetTimerManager().ClearTimer(*Handle);
		}
		ConnectTimerMap.Remove(Target);

		// 本地去除UI
		if (auto DebugOwner = GetOwner())
		{
			if (auto DebugCharacter = Cast<ACharacter>(DebugOwner))
			{
				if (!DebugCharacter->IsLocallyControlled()) return;
				
				if (auto AICharacter = Cast<ANeonCharacterBase>(Target))
				{
					AICharacter->OnCharacterDeath.RemoveDynamic(this, &UNeonScanComponent::RemoveMarkedTarget);
				}

				if (auto Indicators = IndicatorMap.Find(Target))
				{
					for (const auto& Indicator : *Indicators)
					{
						if (Indicator.IsValid())
						{
							Indicator->UnregisterIndicator();
						}
					}
				}
				IndicatorMap.Remove(Target);
			}
		}

		if (MarkedEnemies.IsEmpty())
		{
			DeactivateConnect();
		}
	}
}

void UNeonScanComponent::CheckHitCount()
{
	if (!IsNotDedicatedServer())
	{
		CurrentHitCount += 1;
		if (CurrentHitCount == TotalHitCount)
		{
			ClientSyncMarkedEnemies(MarkedEnemies.Array());
		}
	}
}

void UNeonScanComponent::OnReceiveConnectProjectileMessage(FGameplayTag Channel, const FNeonProjectileMessage& InMessage)
{
	if (InMessage.Projectile && InMessage.Projectile->GetOwner() && InMessage.Projectile->GetOwner() == GetOwner())
	{
		ANeonAICharacter* HitCharacter = Cast<ANeonAICharacter>(InMessage.Hit.GetActor());
		if (!IsValid(HitCharacter))
		{
			CheckHitCount();
			return;
		}

		// 本地增加UI，并且定时销毁，但是在服务器的MarkedEnemies也需要销毁。
		auto Character = Cast<ACharacter>(GetOwner());
		if (!IsValid(Character))
		{
			CheckHitCount();
			return;
		}
		
		if (!bIsVoiceLinePlayed)
		{
			UAkGameplayStatics::PostEvent(
				AbilityConfig->Voice_ConnectHit,
				Character,
				0,
				FOnAkPostEventCallback()
			);
			bIsVoiceLinePlayed = true;
		}

		// TODO这里准备新UI
		if (Cast<ACharacter>(GetOwner())->IsLocallyControlled())
		{
			AddIndicator(HitCharacter);
		}

		// 服务器客户端都要绑定
		HitCharacter->OnCharacterDeath.AddUniqueDynamic(this, &UNeonScanComponent::RemoveMarkedTarget);
		
		// 服务器应该不要
		FTimerHandle TimerHandle;
		FTimerDelegate TimerDel;
		TWeakObjectPtr<UNeonScanComponent> WeakThis = this;
		TWeakObjectPtr<ACharacter> Target = HitCharacter;
		TimerDel.BindLambda([WeakThis, Target]()
		{
			if (WeakThis.IsValid() && Target.IsValid())
			{
				WeakThis->RemoveMarkedTarget(Target.Get());
			}
		});

		GetWorld()->GetTimerManager().SetTimer(TimerHandle, TimerDel,
			AbilityConfig->ConductConfig.ConductDuration, false);

		ConnectTimerMap.Add(HitCharacter, TimerHandle);

		// 双端共享数据！所以这里也需要一个TimerMap，如果不同步数据的话。
		MarkedEnemies.Add(HitCharacter);

		CheckHitCount();
	}
}

void UNeonScanComponent::OnDamageAppliedCallback(AActor* Target, const FNeonDamageContext& DamageContext,
	const FNeonDamageResult& DamageResult)
{
	if (GetOwner() != DamageContext.Instigator)
	{
		return;
	}
	
	auto Character = Cast<ANeonAICharacter>(Target);
	if (!Character)
	{
		return;
	}

	// 开始传导
	if (DamageContext.DamageTypeTag.IsValid())
	{
		if (MarkedEnemies.Contains(Target))
		{
			ConductDamage(Target, AbilityConfig->ConductConfig.ConductionRadius);
		}
	}
	
}

void UNeonScanComponent::OnCharacterDeathStart()
{
	ClearAllIndicators();
	CharacterDeathStart();
}

void UNeonScanComponent::ClearAllIndicators()
{
	for (const auto& Pair : IndicatorMap)
	{
		for (const auto& Indicator : Pair.Value)
		{
			if (Indicator.IsValid())
			{
				Indicator->UnregisterIndicator();
			}
		}
	}
	IndicatorMap.Empty();
}

#pragma endregion
