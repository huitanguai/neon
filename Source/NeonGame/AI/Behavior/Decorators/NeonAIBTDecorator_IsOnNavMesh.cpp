#include "NeonAIBTDecorator_IsOnNavMesh.h"
#include "AIController.h"
#include "BehaviorTree/BehaviorTreeComponent.h"
#include "NavigationSystem.h"
#include "AI/Navigation/NeonNavigationBlueprintLibrary.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/MovementComponent.h"
#include "GameFramework/Pawn.h"
#include "Navigation/PathFollowingComponent.h"

UNeonAIBTDecorator_IsOnNavMesh::UNeonAIBTDecorator_IsOnNavMesh()
{
    NodeName = TEXT("Is On NavMesh");
    bTickIntervals = true;
    INIT_DECORATOR_NODE_NOTIFY_FLAGS();
}

void UNeonAIBTDecorator_IsOnNavMesh::PostLoad()
{
    Super::PostLoad();
    bNotifyTick = (FlowAbortMode != EBTFlowAbortMode::None);
}

bool UNeonAIBTDecorator_IsOnNavMesh::CalculateRawConditionValue(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) const
{
    AAIController* AIController = OwnerComp.GetAIOwner();
    if (!AIController || !AIController->GetPawn())
    {
        return false;
    }

    // 跳过处于导航链接的状态
    if (UPathFollowingComponent* PathFollowingComponent = AIController->GetPathFollowingComponent())
    {
        if (UNeonNavigationBlueprintLibrary::IsOnNavLink(PathFollowingComponent))
        {
            return false;
        }
    }

    if (bFilterFallingState)
    {
        if (APawn* Pawn = AIController->GetPawn())
        {
            if (UCharacterMovementComponent* CharacterMovementComponent = Cast<UCharacterMovementComponent>(Pawn->GetMovementComponent()))
            {
                if (CharacterMovementComponent->IsFalling())
                {
                    return true;
                }
            }
        }
    }
    
    UNavigationSystemV1* NavSys = FNavigationSystem::GetCurrent<UNavigationSystemV1>(AIController->GetWorld());
    if (!NavSys)
    {
        return false;
    }
    
    FNavLocation ProjectedLocation;
    return NavSys->ProjectPointToNavigation(AIController->GetPawn()->GetNavAgentLocation(), ProjectedLocation, INVALID_NAVEXTENT, &AIController->GetNavAgentPropertiesRef());
}

void UNeonAIBTDecorator_IsOnNavMesh::TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds)
{
    const bool bResult = CalculateRawConditionValue(OwnerComp, NodeMemory);
    if (FNeonAIBTDecorator_IsOnNavMeshMemory* MyMemory = CastInstanceNodeMemory<FNeonAIBTDecorator_IsOnNavMeshMemory>(NodeMemory))
    {
        
        if (MyMemory->bLastRawResult != bResult)
        {
            OwnerComp.RequestExecution(this);
        }
    }
    SetNextTickTime(NodeMemory, TickInterval);
}

void UNeonAIBTDecorator_IsOnNavMesh::OnBecomeRelevant(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
    Super::OnBecomeRelevant(OwnerComp, NodeMemory);
    SetNextTickTime(NodeMemory, TickInterval);
    if (FNeonAIBTDecorator_IsOnNavMeshMemory* MyMemory = CastInstanceNodeMemory<FNeonAIBTDecorator_IsOnNavMeshMemory>(NodeMemory))
    {
        MyMemory->bLastRawResult = CalculateRawConditionValue(OwnerComp, NodeMemory);
    }
}

void UNeonAIBTDecorator_IsOnNavMesh::InitializeMemory(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory,
    EBTMemoryInit::Type InitType) const
{
    InitializeNodeMemory<FNeonAIBTDecorator_IsOnNavMeshMemory>(NodeMemory, InitType);
}

void UNeonAIBTDecorator_IsOnNavMesh::CleanupMemory(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory,
    EBTMemoryClear::Type CleanupType) const
{
    CleanupNodeMemory<FNeonAIBTDecorator_IsOnNavMeshMemory>(NodeMemory, CleanupType);
}

uint16 UNeonAIBTDecorator_IsOnNavMesh::GetInstanceMemorySize() const
{
    return sizeof(FNeonAIBTDecorator_IsOnNavMeshMemory);
}
