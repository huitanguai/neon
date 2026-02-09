#include "NeonAIBTService_SetFocus.h"

#include "AI/NeonAILog.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "BehaviorTree/Blackboard/BlackboardKeyType_Vector.h"
#include "Tools/NeonLogSetting.h"

UNeonAIBTService_SetFocus::UNeonAIBTService_SetFocus()
{
	NodeName = "SetFocus";
	bNotifyBecomeRelevant = true;
	bNotifyCeaseRelevant = true;
	bNotifyTick = false;
	FocusPriority = ENeonAIFocusPriority::Gameplay;
}

void UNeonAIBTService_SetFocus::InitializeFromAsset(UBehaviorTree& Asset)
{
	Super::InitializeFromAsset(Asset);
	if (const auto BBAsset = GetBlackboardAsset())
	{
		FocusTargetKey.ResolveSelectedKey(*BBAsset);
	}
}

void UNeonAIBTService_SetFocus::OnBecomeRelevant(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	if (FNeonAIBTService_SetFocusMemory* MyMemory = CastInstanceNodeMemory<FNeonAIBTService_SetFocusMemory>(NodeMemory))
	{
		MyMemory->Reset();
		if (UBlackboardComponent* BBComponent = OwnerComp.GetBlackboardComponent())
		{
			if (AAIController* MyController = OwnerComp.GetAIOwner())
			{
				AActor* FocusTargetActor = Cast<AActor>(BBComponent->GetValueAsObject(FocusTargetKey.SelectedKeyName));
				FVector FocusTargetPoint = BBComponent->GetValueAsVector(FocusTargetKey.SelectedKeyName);
				if (IsValid(FocusTargetActor) || FocusTargetPoint != FAISystem::InvalidLocation)
				{
					uint8 Priority = static_cast<uint8>(FocusPriority);
					if (AActor* CachedFocusActor = MyController->GetFocusActorForPriority(Priority))
					{
						MyMemory->bHasCachedFocus = true;
						MyMemory->CachedFocusActor = CachedFocusActor;
					}
					else
					{
						FVector CachedFocusPoint = MyController->GetFocalPointForPriority(Priority);
						if (CachedFocusPoint != FAISystem::InvalidLocation)
						{
							MyMemory->bHasCachedFocus = true;
							MyMemory->CachedFocusLocation = CachedFocusPoint;
						}
					}

					if (IsValid(FocusTargetActor))
					{
						MyController->SetFocus(FocusTargetActor, Priority);
					}
					else if (FocusTargetPoint != FAISystem::InvalidLocation)
					{
						MyController->SetFocalPoint(FocusTargetPoint, Priority);
						
						if (bObserveFocalPoint)
						{
							MyMemory->BBObserverDelegateHandle = BBComponent->RegisterObserver(FocusTargetKey.GetSelectedKeyID(), this, FOnBlackboardChangeNotification::CreateUObject(this, &UNeonAIBTService_SetFocus::OnBlackboardValueChange));
						}
					}
					
					if (bUpdateControllerLocationImmediately)
					{
						MyController->UpdateControlRotation(0.f, false);
					}
				}
			}
		}
	}
}

void UNeonAIBTService_SetFocus::OnCeaseRelevant(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	if (FNeonAIBTService_SetFocusMemory* MyMemory = CastInstanceNodeMemory<FNeonAIBTService_SetFocusMemory>(NodeMemory))
	{
		if (AAIController* MyController = OwnerComp.GetAIOwner())
		{
			uint8 Priority = static_cast<uint8>(FocusPriority);
			MyController->ClearFocus(Priority);
			
			if (UBlackboardComponent* BBComponent = OwnerComp.GetBlackboardComponent())
			{
				if (MyMemory->BBObserverDelegateHandle.IsValid())
				{
					BBComponent->UnregisterObserver(FocusTargetKey.GetSelectedKeyID(), MyMemory->BBObserverDelegateHandle);
				}
			}
			
			if (MyMemory->bHasCachedFocus)
			{
				if (MyMemory->CachedFocusActor.IsValid())
				{
					MyController->SetFocus(MyMemory->CachedFocusActor.Get(), Priority);
				}
				else if (MyMemory->CachedFocusLocation != FAISystem::InvalidLocation)
				{
					MyController->SetFocalPoint(MyMemory->CachedFocusLocation, Priority);
				}
			}
		}
	}
}

uint16 UNeonAIBTService_SetFocus::GetInstanceMemorySize() const
{
	return sizeof(FNeonAIBTService_SetFocusMemory);
}

void UNeonAIBTService_SetFocus::InitializeMemory(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory,
	EBTMemoryInit::Type InitType) const
{
	InitializeNodeMemory<FNeonAIBTService_SetFocusMemory>(NodeMemory, InitType);
}

void UNeonAIBTService_SetFocus::CleanupMemory(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory,
	EBTMemoryClear::Type CleanupType) const
{
	CleanupNodeMemory<FNeonAIBTService_SetFocusMemory>(NodeMemory, CleanupType);
}

EBlackboardNotificationResult UNeonAIBTService_SetFocus::OnBlackboardValueChange(const UBlackboardComponent& Blackboard,
	FBlackboard::FKey ChangedKeyID)
{
	UBehaviorTreeComponent* BehaviorComp = Cast<UBehaviorTreeComponent>(Blackboard.GetBrainComponent());
	if (BehaviorComp == nullptr)
	{
		return EBlackboardNotificationResult::RemoveObserver;
	}

	AAIController* MyController = BehaviorComp->GetAIOwner();
	uint8* RawMemory = BehaviorComp->GetNodeMemory(this, BehaviorComp->FindInstanceContainingNode(this));
	FNeonAIBTService_SetFocusMemory* MyMemory = CastInstanceNodeMemory<FNeonAIBTService_SetFocusMemory>(RawMemory);
	if (MyController == nullptr || MyMemory == nullptr)
	{
		return EBlackboardNotificationResult::RemoveObserver;
	}

	if (FocusTargetKey.SelectedKeyType != UBlackboardKeyType_Vector::StaticClass())
	{
		return EBlackboardNotificationResult::RemoveObserver;
	}
	
	uint8 Priority = static_cast<uint8>(FocusPriority);
	const FVector NewFocalPoint = Blackboard.GetValueAsVector(FocusTargetKey.SelectedKeyName);
	MyController->SetFocalPoint(NewFocalPoint, Priority);
	NEON_UE_LOG(this, LogNeonAIBehavior, Log, TEXT("%s SetFocus to %s"), *FocusTargetKey.SelectedKeyName.ToString(), *NewFocalPoint.ToString());
	
	return EBlackboardNotificationResult::ContinueObserving;
}
