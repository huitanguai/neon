#include "NeonAISignificanceComponent.h"

#include "AI/NeonAICommon.h"
#include "AI/Character/NeonAICharacter.h"
#include "AI/Component/NeonAIHatredComponent.h"

UNeonAISignificanceComponent::UNeonAISignificanceComponent()
	: Super()
{
	SignificanceType = ENeonSignificanceType::Monster;
	ExcludedCommonSignificanceComponentClasses.Add(UBrainComponent::StaticClass());
	ExcludedCommonSignificanceComponentClasses.Add(UNeonAIHatredComponent::StaticClass());
}

float UNeonAISignificanceComponent::SignificanceFunction(USignificanceManager::FManagedObjectInfo* ObjectInfo,
	const FTransform& Viewpoint)
{
	// TODO: 如果最近收到伤害，提高重要度一段时间
	return Super::SignificanceFunction(ObjectInfo, Viewpoint);
}

void UNeonAISignificanceComponent::OptimizeTickSignificance(
	float TickInterval, float StrongTickInterval)
{
	Super::OptimizeTickSignificance(TickInterval, StrongTickInterval);

	if (UBrainComponent* BrainComponent = UE::NeonAI::GetBrainComponent(GetOwner()))
	{
		OptimizeBrainComponent(BrainComponent);
	}

	if (UNeonAIHatredComponent* HatredComponent = UE::NeonAI::GetHatredComponent(GetOwner()))
	{
		OptimizeHatredComponent(HatredComponent);
	}
}

void UNeonAISignificanceComponent::OptimizeComponentTick(UActorComponent* InSceneComponent, float InTickInterval, bool bApplyImmediately) const
{
	if (InSceneComponent)
	{
		if (bAllowStopTickOnHighInterval && InTickInterval >= PauseTickThreshold)
		{
			InSceneComponent->SetComponentTickEnabled(false);
		}
		else
		{
			if (bApplyImmediately)
			{
				SetComponentTickIntervalAndApplyImmediately(InSceneComponent, InTickInterval);
			}
			else
			{
				InSceneComponent->SetComponentTickInterval(InTickInterval);
			}
			InSceneComponent->SetComponentTickEnabled(true);
		}
	}
}

void UNeonAISignificanceComponent::OptimizeMovementComponent(ENeonSignificanceLevel SignificanceLevel) const
{
	Super::OptimizeMovementComponent(SignificanceLevel);
	// TODO 加入对避障逻辑的优化
}

bool UNeonAISignificanceComponent::IsOwnerStill() const
{
	if (const ANeonAICharacter* AICharacter = Cast<ANeonAICharacter>(GetOwner()))
	{
		if (!AICharacter->IsAlive())
		{
			return true;
		}
		return false;
	}
	// if (UBrainComponent* BrainComponent = UE::NeonAI::GetBrainComponent(GetOwner()))
	// {
	// 	//return BrainComponent->IsPaused() && Super::IsOwnerStill();
	// 	return false;
	// }
	return Super::IsOwnerStill();
}

void UNeonAISignificanceComponent::OptimizeBrainComponent(UBrainComponent* BrainComponent) const
{
	if (BrainComponent)
	{
		const int SignificanceLevel = static_cast<int>(GetComponentOwnerSignificanceLevel());
		const float BrainTickInterval = OptimizedBrainParameters[SignificanceLevel].TickInterval;
		if (BrainTickInterval >= 1.0f)
		{
			if (BrainComponent->IsRunning())
			{
				BrainComponent->PauseLogic(TEXT("Significance"));
				bHasPausedBrain = true;
			}
			BrainComponent->SetComponentTickEnabled(false);
		}
		else
		{
			if (ANeonAICharacter* AICharacter = Cast<ANeonAICharacter>(GetOwner()))
			{
				if (!AICharacter->IsAlive())
				{
					return;
				}
			}
			BrainComponent->SetComponentTickInterval(BrainTickInterval);
			BrainComponent->SetComponentTickEnabled(true);
			if (bHasPausedBrain)
			{
				BrainComponent->ResumeLogic(TEXT("Significance"));
			}
		}
	}
}

void UNeonAISignificanceComponent::OptimizeHatredComponent(UNeonAIHatredComponent* HatredComponent) const
{
	if (HatredComponent)
	{
		const int SignificanceLevel = static_cast<int>(GetComponentOwnerSignificanceLevel());
		const float TickInterval = OptimizedBrainParameters[SignificanceLevel].TickInterval;
		OptimizeComponentTick(HatredComponent, TickInterval);
	}
}
