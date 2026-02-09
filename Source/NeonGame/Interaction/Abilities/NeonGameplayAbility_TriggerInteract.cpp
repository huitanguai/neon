
#include "NeonGameplayAbility_TriggerInteract.h"
#include "Engine/World.h"
#include "Player/LyraPlayerController.h"
#include "TimerManager.h"
#include "Interaction/Common/NeonInteractionManager.h"
#include "Interaction/Component/NeonInteractionComponent.h"
#include "Interaction/Component/NeonInteractorCtrlComp.h"
#include "GameFramework/Pawn.h"
#include "Kismet/KismetMathLibrary.h"
#include "DrawDebugHelpers.h"
#include "LyraLogChannels.h"
#include "AbilitySystem/GE/NeonGameplayEffect_Cooldown.h"
#include "Tools/NeonLogSetting.h"


UNeonGameplayAbility_TriggerInteract::UNeonGameplayAbility_TriggerInteract(const FObjectInitializer& ObjectInitializer): Super(ObjectInitializer)
{
	NetSecurityPolicy = EGameplayAbilityNetSecurityPolicy::ServerOnlyTermination;
}

void UNeonGameplayAbility_TriggerInteract::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);

	if (!IsActive())
	{
		return;
	}
	
	ExecuteTrigger();
}

void UNeonGameplayAbility_TriggerInteract::ApplyCooldown(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo) const
{
	if (HasAuthorityOrPredictionKey(ActorInfo, &ActivationInfo))
	{
		// 通过GESpec使技能冷却
		FGameplayEffectSpecHandle CooldownSpecHandle = MakeOutgoingGameplayEffectSpec(Handle, ActorInfo, ActivationInfo, UNeonGameplayEffect_Cooldown::StaticClass(), 1.f);
		if (CooldownSpecHandle.IsValid())
		{
			CooldownSpecHandle.Data->SetStackCount(1);
			CooldownSpecHandle.Data->DynamicGrantedTags.AppendTags(GetCooldownTags() == nullptr ? FGameplayTagContainer() : *GetCooldownTags());
			CooldownSpecHandle.Data->AppendDynamicAssetTags(GetCooldownTags() == nullptr ? FGameplayTagContainer() : *GetCooldownTags());
			CooldownSpecHandle.Data->SetDuration(CooldownDuration, true);
			
			ApplyGameplayEffectSpecToOwner(Handle, ActorInfo, ActivationInfo, CooldownSpecHandle);
		}
	}
}

const FGameplayTagContainer* UNeonGameplayAbility_TriggerInteract::GetCooldownTags() const
{
	return &GetAssetTags();
}
void UNeonGameplayAbility_TriggerInteract::ExecuteTrigger()
{
	auto InteractorCtrlComp = UNeonInteractorCtrlComp::FindInteractorCtrlComp(GetLyraPlayerControllerFromActorInfo());
	if (InteractorCtrlComp == nullptr)
	{
		K2_EndAbility();
		return;
	}
	
	// 判定是否正在交互
	if (UNeonInteractionComponent* InteractionComponent = InteractorCtrlComp->GetCurrInteractionComp())
	{
		if (InteractionComponent->HandleInteractionInput())
		{
			K2_EndAbility();
			return;
		}
	}
	
	TArray<FTriggerInteractionInfos> TriggerInteractions;
	if (!GetTriggerInteractionComps(TriggerInteractions))
	{
		NEON_UE_LOG(this, LogNeonInteract, Log, TEXT("%hs, Find InteractionComp failed. NetMode=%i"), __FUNCTION__, GetWorld()->GetNetMode());
		K2_EndAbility();
		return;
	}
	
	if (TriggerInteractions.IsEmpty())
	{
		NEON_UE_LOG(this, LogNeonInteract, Log, TEXT("%hs, TriggerInteractions is Empty. NetMode=%i"), __FUNCTION__, GetWorld()->GetNetMode());
		K2_EndAbility();
		return;
	}
	
	// CommitAbility失败, 则不执行交互触发逻辑
	if (!CommitAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo))
	{
		NEON_UE_LOG(this, LogNeonInteract, Log, TEXT("%hs, CommitAbility failed. NetMode=%i"), __FUNCTION__, GetWorld()->GetNetMode());
		K2_EndAbility();
		return;
	}
	
	for (auto& TriggerInteraction : TriggerInteractions)
	{
		if (TriggerInteraction.bActive)
		{
			NEON_UE_LOG(this, LogNeonInteract, Log, TEXT("%hs, Activate interacting. NetMode=%i"), __FUNCTION__, GetWorld()->GetNetMode());
			InteractorCtrlComp->TryToActivateInteract(TriggerInteraction.InteractionComponent, TriggerInteraction.InteractionId, nullptr);
		}
	}
	
	K2_EndAbility();
}

bool UNeonGameplayAbility_TriggerInteract::GetTriggerInteractionComps_Implementation(TArray<FTriggerInteractionInfos>& TriggerInteractions)
{
	auto LyraPC = GetLyraPlayerControllerFromActorInfo();
	if (!LyraPC)
	{
		return false;
	}
	auto Pawn = LyraPC->GetPawn();
	if (!Pawn)
	{
		return false;
	}
	auto InteractorCtrlComp = UNeonInteractorCtrlComp::FindInteractorCtrlComp(GetLyraPlayerControllerFromActorInfo());
	if (!InteractorCtrlComp)
	{
		return false;
	}
	
	// 当前玩家位置
	FVector PawnLocation = Pawn->GetActorLocation();
	// 当前玩家Mesh朝向GetActorForwardVector() Todo:获取摄像机朝向可能会好一点
	FVector PawnForwardVector = Pawn->GetControlRotation().Vector();
	
#if !UE_BUILD_SHIPPING && !UE_BUILD_TEST
	if (UE::Neon::InteractionManager::CVar_EnableDebug.GetValueOnAnyThread())
	{
		DrawDebugCone(GetWorld(), PawnLocation, PawnForwardVector, 300.0f, 
			FMath::DegreesToRadians(SightConeAngle), FMath::DegreesToRadians(10.0f), 16, 
			FColor::Green, false, 5.0f);
	}
#endif
	
	// 视锥内部
	TArray<TWeakObjectPtr<UNeonInteractionComponent>> InteractionsInSightCone;
	// 视锥外部
	TArray<TWeakObjectPtr<UNeonInteractionComponent>> InteractionsNotInSightCone;
	// 交互组件的位置映射
	TMap<UNeonInteractionComponent*, FTransform> InteractionEntryTransformMap;
	
	// 获取当前玩家位置附近的交互组件
	for (auto InteractionComp : InteractorCtrlComp->GetOverlappingInteractionComps())
	{
		// 交互接入点
		FTransform InteractionEntryPoint;
		if (InteractionComp->GetInteractEntry(LyraPC, InteractionEntryPoint))
		{
			bool bNotInSightCone = false;
			InteractionEntryTransformMap.Add(InteractionComp, InteractionEntryPoint);
			// 距离差值
			FVector DiffLocation = InteractionEntryPoint.GetLocation() - PawnLocation;
			const auto& InteractionConfig = InteractionComp->GetInteractionConfig();
			if (!FMath::IsNearlyZero(InteractionConfig.LimitSightConeDistance))
			{
				float DistanceSquared2D = DiffLocation.SizeSquared2D();
				// 超出距离, 则无需判断锥形范围
				if (DistanceSquared2D > InteractionConfig.LimitSightConeDistance*InteractionConfig.LimitSightConeDistance)
				{
					InteractionsNotInSightCone.Add(InteractionComp);
					bNotInSightCone = true;
				}
			}
			
			// 在视锥范围内部
			if (!bNotInSightCone)
			{
				FVector Dir = DiffLocation.GetSafeNormal2D();
				float Dot = FVector::DotProduct(Dir, PawnForwardVector);
				if (UKismetMathLibrary::DegAcos(Dot) < SightConeAngle)
				{
					InteractionsInSightCone.Add(InteractionComp);
				}
				else
				{
					InteractionsNotInSightCone.Add(InteractionComp);
				}
			}
		}
	}
	
	// 优先锥形范围
	if (InteractionsInSightCone.Num() > 0)
	{
		const float InDistTolerance = DistTolerance;
		InteractionsInSightCone.Sort([InDistTolerance, PawnLocation, InteractionEntryTransformMap](const TWeakObjectPtr<UNeonInteractionComponent>& A, const TWeakObjectPtr<UNeonInteractionComponent>& B)
		{
			// 1. 计算距离的平方
			float DistSqA = (InteractionEntryTransformMap[A.Get()].GetLocation() - PawnLocation).SizeSquared();
			float DistSqB = (InteractionEntryTransformMap[B.Get()].GetLocation() - PawnLocation).SizeSquared();

			// 2. 距离相近阈值, 例如50cm以内, 我们认为距离是平等的，此时看优先级
			const float ToleranceSq = InDistTolerance * InDistTolerance;
			
			// 3. 检查距离差异是否在阈值范围内
			if (FMath::Abs(DistSqA-DistSqB) < ToleranceSq)
			{
				// 距离相近，按优先级排序（优先级高的在前）
				if (A->GetInteractionConfig().Priority != B->GetInteractionConfig().Priority)
				{
					return A->GetInteractionConfig().Priority > B->GetInteractionConfig().Priority;
				}
			}
			
			// 4. 距离差异较大或优先级相同时, 则按距离排序
			return DistSqA < DistSqB;
		});
	
		auto& TriggerInteraction = TriggerInteractions.AddDefaulted_GetRef();
		// 取第0个元素, 即优先级最高的交互组件
		TriggerInteraction.InteractionComponent = InteractionsInSightCone[0].Get();
		TriggerInteraction.bActive = true;
		
		// 绘制调试信息
		DrawDebugInSightCone(InteractionsInSightCone);
		
		return true;
	}
	else if (InteractionsNotInSightCone.Num() > 0)
	{
		InteractionsNotInSightCone.Sort([PawnLocation, InteractionEntryTransformMap](const TWeakObjectPtr<UNeonInteractionComponent>& A, const TWeakObjectPtr<UNeonInteractionComponent>& B)
		{
			if (A->GetInteractionConfig().Priority != B->GetInteractionConfig().Priority)
			{
				return A->GetInteractionConfig().Priority > B->GetInteractionConfig().Priority;
			}
			
			float DistanceA = (InteractionEntryTransformMap[A.Get()].GetLocation() - PawnLocation).SizeSquared();
			float DistanceB = (InteractionEntryTransformMap[B.Get()].GetLocation() - PawnLocation).SizeSquared();
			return DistanceA < DistanceB;
		});
	
		auto& TriggerInteraction = TriggerInteractions.AddDefaulted_GetRef();
		// 取第0个元素, 即优先级最高的交互组件
		TriggerInteraction.InteractionComponent = InteractionsNotInSightCone[0].Get();
		TriggerInteraction.bActive = true;
	
		return true;
	}

	return false;	
}

void UNeonGameplayAbility_TriggerInteract::DrawDebugInSightCone(TArray<TWeakObjectPtr<UNeonInteractionComponent>> InSightCones) const
{
#if !UE_BUILD_SHIPPING && !UE_BUILD_TEST
	if (UE::Neon::InteractionManager::CVar_EnableDebug.GetValueOnAnyThread())
	{
		for (int i = 0; i < InSightCones.Num(); i++)
		{
			auto InSightCone = InSightCones[i];
			if (InSightCone.IsValid())
			{
				FVector Location = InSightCone.Get()->GetOwnerInteractLocation();
				// 绘制交互物位置
				DrawDebugSphere(GetWorld(), Location, 80.0f, 16, FColor::Yellow, false, 10.0f);
				// 绘制交互物排序信息
				DrawDebugString(GetWorld(), Location + FVector(0, 0, 150), FString::Printf(TEXT("Interact Index: %d"), i+1), 
				nullptr, FColor::Yellow, 10.0f, false, 1.2f);
			}
		}
	}
#endif
}