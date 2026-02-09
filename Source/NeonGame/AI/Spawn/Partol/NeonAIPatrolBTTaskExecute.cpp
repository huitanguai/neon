// Copyright 2024 Alukard. All Rights Reserved.

#include "NeonAIPatrolBTTaskExecute.h"
#include "GameFramework/Pawn.h"
#include "AIController.h"
#include "Navigation/PathFollowingComponent.h"
#include "Engine/World.h"
#include "DrawDebugHelpers.h"
#include "AI/NeonAILog.h"
#include "FlexPatrol/Public/FlexPatrolSubsystem.h"
#include "FlexPatrol/Public/FlexPatrolAction.h"
#include "NavFilters/NavigationQueryFilter.h"


static TAutoConsoleVariable<bool> CNeonVarDrawDebugGoal(
	TEXT("NeonPatrol.DrawDebugGoal"),
	false,
	TEXT("Enables Goal drawing for debugging purposes.\n")
	TEXT("0: Disable Goal drawing\n")
	TEXT("1: Enable Goal drawing"),
	ECVF_Default
);

// Sets default values for this component's properties
UScriptNeonAIPatrolBTTaskExecute::UScriptNeonAIPatrolBTTaskExecute()
{
	// Set this component to be initialized when the game starts, and to be ticked every frame.  You can turn these features
	// off to improve performance if you don't need them.
	//PrimaryComponentTick.bCanEverTick = true;
	bNotifyTick = true;
	// ...
}

void UScriptNeonAIPatrolBTTaskExecute::TogglePatrolMovement(bool bEnable)
{
	if (bActiveRoaming != bEnable)
	{
		bActiveRoaming = bEnable;
		if (!bActiveRoaming)
		{
			DestroyActions(); // abort current actions
			SelectedZone.Reset();
			GoalPath.Empty();
		}
	}
}

bool UScriptNeonAIPatrolBTTaskExecute::IsPatrolActive() const
{
	return bActiveRoaming && OwnerPawn && OwnerController && FlexPatrolSubsystem;
}

void UScriptNeonAIPatrolBTTaskExecute::SetTargetZone(class AFlexPatrolZone* Zone)
{
	if (!OwnerPawn || !GetWorld()) return;

	const FVector CurrentLocation = OwnerPawn->GetActorLocation();
	bool bFindClosestGoal = false;

	// abort current actions
	DestroyActions(); 
	GoalPath.Empty();

	if (Zone)
	{		
		// Initialize Zone
		FVector TargetLocation = FVector::ZeroVector;
		AFlexPatrolZone* CurentZone = SelectedZone.Get();
		if (CurentZone != Zone)
		{
			NextZoneWaitTime = GetWorld()->GetTimeSeconds() + Zone->GetNextZoneWaitTime();
			if (bDefaultFindClosestPoint)
			{
				TargetLocation = Zone->FindClosestPoint(OwnerPawn->GetActorLocation());
			}
			else
			{
				TargetLocation = Zone->FindRandomPoint();
			}
		}
		else
		{
			TargetLocation = Zone->FindRandomPoint();
		}
		GoalPath.Add(TargetLocation);
		Zone->GetInstancedActions(InstanceNavigationActions, InstanceZoneActions);
	}

	SelectedZone = Zone;
}

//+++
void UScriptNeonAIPatrolBTTaskExecute::SetFirstZone(class AFlexPatrolZone* NewFirstZone)
{
	this->FirstZone = NewFirstZone;
}

AFlexPatrolZone* UScriptNeonAIPatrolBTTaskExecute::GetFirstZone() const
{
	return this->FirstZone;
}
//---

void UScriptNeonAIPatrolBTTaskExecute::OnRegister(UBehaviorTreeComponent& OwnerComp)
{
	//Super::OnRegister();

	if (GetWorld() && GetWorld()->IsGameWorld())
	{
		FlexPatrolSubsystem = UFlexPatrolSubsystem::GetFlexPatrolSubsystem(this);
		OwnerController = Cast<AAIController>(OwnerComp.GetOwner());
		if (OwnerController)
		{
			OwnerPawn = Cast<APawn>(OwnerController->GetPawn());
			OwnerPawn->ReceiveControllerChangedDelegate.AddDynamic(this, &UScriptNeonAIPatrolBTTaskExecute::OnControllerChanged);
		}

		WaitForMessage(OwnerComp, "StopPatrol");
	}
}

void UScriptNeonAIPatrolBTTaskExecute::OnUnregister(UBehaviorTreeComponent& OwnerComp)
{
	//Super::OnUnregister();

	if (OwnerPawn)
	{
		OwnerPawn->ReceiveControllerChangedDelegate.RemoveDynamic(this, &UScriptNeonAIPatrolBTTaskExecute::OnControllerChanged);
	}

	StopWaitingForMessages(OwnerComp);//lvzx增加清掉消息，可能被别的行为树切换打断，不会走FinishLatent内部清除，那就多调用一次好了
}

// Called when the game starts
//void UScriptNeonAIPatrolBTTaskExecute::BeginPlay()
EBTNodeResult::Type UScriptNeonAIPatrolBTTaskExecute::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	auto Result = Super::ExecuteTask(OwnerComp, NodeMemory);
	OnRegister(OwnerComp);

	bActiveRoaming = bActivateAtStart;

	// Initialize zone
	SetTargetZone(FirstZone);

	return Result;
}

EBTNodeResult::Type UScriptNeonAIPatrolBTTaskExecute::AbortTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	auto Result = Super::AbortTask(OwnerComp, NodeMemory);
	OnUnregister(OwnerComp);

	return Result;
}

void UScriptNeonAIPatrolBTTaskExecute::OnTaskFinished(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, EBTNodeResult::Type TaskResult)
{
	Super::OnTaskFinished(OwnerComp, NodeMemory, TaskResult);
	OnUnregister(OwnerComp);
}

void UScriptNeonAIPatrolBTTaskExecute::OnMessage(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, FName Message, int32 RequestID, bool bSuccess)
{
	Super::OnMessage(OwnerComp, NodeMemory, Message, RequestID, bSuccess);
	if (Message == "StopPatrol")
	{
		TogglePatrolMovement(false);
		FinishLatentTask(OwnerComp, EBTNodeResult::Succeeded);
	}
	else if (Message == "AbortPatrol")
	{
		TogglePatrolMovement(false);
		FinishLatentAbort(OwnerComp);
	}
}

// Called every frame
//void UScriptNeonAIPatrolBTTaskExecute::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
void UScriptNeonAIPatrolBTTaskExecute::TickTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds)
{
	//Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	Super::TickTask(OwnerComp, NodeMemory, DeltaSeconds);

	if (OwnerPawn && OwnerPawn->HasAuthority())
	{
		//if (!this->IsPatrolActive())
		//{
		//	this->FinishLatentTask(OwnerComp, EBTNodeResult::Succeeded);
		//	return;
		//}

		UpdatePatrolling();
		ProcessZoneActions();
		UpdateActionTick(DeltaSeconds);
		UpdateDebugging();
	}
}

void UScriptNeonAIPatrolBTTaskExecute::UpdatePatrolling()
{
	if (!IsPatrolActive() || bIsExecutingZoneActions || !GetOrFindZone() || GoalPath.IsEmpty()) return;

	UPathFollowingComponent* PathFollowingComponent = OwnerController->GetPathFollowingComponent();
	if (!PathFollowingComponent) return;
	
	const auto PathFollowingStatus = PathFollowingComponent->GetStatus();
	// Move and update actions
	const FVector TargetLocation = GoalPath.Last();
	const FVector CurrentTargetLocation = PathFollowingComponent->GetPath() ? PathFollowingComponent->GetPathDestination() : LastPathTargetLocation;
	const FVector2D CurrentTargetLocation2D = FVector2D( CurrentTargetLocation);
	const FVector2D TargetLocation2D = FVector2D(TargetLocation.X, TargetLocation.Y);
	if (PathFollowingStatus == EPathFollowingStatus::Idle || CurrentTargetLocation == FVector::ZeroVector ||  FVector2D::DistSquared(CurrentTargetLocation2D, TargetLocation2D) >= FMath::Square(25.f))
	{
		EPathFollowingRequestResult::Type RequestResult = EPathFollowingRequestResult::Type::Failed;
		// 寻路结束且上次存在路径目标点则认为已经到达目标点
		if (PathFollowingStatus == EPathFollowingStatus::Idle && LastPathTargetLocation != FVector::ZeroVector)
		{
			RequestResult = EPathFollowingRequestResult::Type::AlreadyAtGoal;
			LastPathTargetLocation = FVector::ZeroVector;
		}
		else
		{
			RequestResult = OwnerController->MoveToLocation(TargetLocation, AcceptanceRadius, bReachTestIncludeAgentRadius, bUsePathfinding, true, true, NavFilterClass, false);
		}
		
		PathFollowingComponent->SetStopMovementOnFinish(bShouldStopOnMovementFinish);
		switch (RequestResult)
		{
		case EPathFollowingRequestResult::Failed:
			GoalPath.Pop();
			break;

		case EPathFollowingRequestResult::AlreadyAtGoal:
			GoalPath.Pop();
			if (GoalPath.IsEmpty())
			{
				FinishNavigationActions();
				ExecuteZoneActions();
			}
			break;

		case EPathFollowingRequestResult::RequestSuccessful:
			ExecuteNavigationActions();
			if (HasZoneActionNeedExecuteInStillState())
			{
				PathFollowingComponent->SetStopMovementOnFinish(true);
			}
			LastPathTargetLocation = PathFollowingComponent->GetPathDestination();
			break;
		}
	}
}

bool UScriptNeonAIPatrolBTTaskExecute::GetOrFindZone()
{
	const FVector CurrentLocation = OwnerPawn->GetActorLocation();
	const float CurrentTime = GetWorld()->GetTimeSeconds();
	AFlexPatrolZone* CurrentZone = SelectedZone.Get();

	if (!CurrentZone)
	{
		CurrentZone = FlexPatrolSubsystem->GetWeightedZone(SeachParams, nullptr, CurrentLocation);
		SetTargetZone(CurrentZone);
		return CurrentZone != nullptr;
	}

	if (GoalPath.IsEmpty())
	{
		if (CurrentTime >= NextZoneWaitTime)
		{
			AFlexPatrolZone* NextZone = CurrentZone->GetNextZone(NextZoneDirection);
			if (!NextZone)
			{
				NextZone = FlexPatrolSubsystem->GetWeightedZone(SeachParams, CurrentZone, CurrentLocation);
			}

			CurrentZone = NextZone;
		}

		SetTargetZone(CurrentZone);
	}

	return CurrentZone != nullptr;
}

void UScriptNeonAIPatrolBTTaskExecute::ExecuteNavigationActions()
{
	AFlexPatrolZone* Zone = SelectedZone.Get();
	for (UFlexPatrolNavigationAction* Action : InstanceNavigationActions)
	{
		if (Action)
		{
			Action->ExecuteAction(OwnerController, OwnerPawn, Zone);
		}
	}
}

void UScriptNeonAIPatrolBTTaskExecute::FinishNavigationActions()
{
	AFlexPatrolZone* Zone = SelectedZone.Get();
	for (UFlexPatrolNavigationAction* Action : InstanceNavigationActions)
	{
		if (Action)
		{
			if (Action->IsActionExecuting())
			{
				Action->FinishAction(OwnerController, OwnerPawn, Zone);
			}

			Action->MarkAsGarbage();
		}
	}
	InstanceNavigationActions.Empty();
}

void UScriptNeonAIPatrolBTTaskExecute::ExecuteZoneActions()
{
	if (!InstanceZoneActions.IsEmpty())
	{
		bIsExecutingZoneActions = true;
	}
}

void UScriptNeonAIPatrolBTTaskExecute::UpdateActionTick(float DeltaTime)
{
	// Navigation
	for (UFlexPatrolNavigationAction* Action : InstanceNavigationActions)
	{
		if (Action && Action->IsActionExecuting())
		{
			Action->OnTickAction(DeltaTime);
		}
	}

	// Zone
	for (UFlexPatrolZoneAction* Action : InstanceZoneActions)
	{
		if (Action && Action->IsActionExecuting())
		{
			Action->OnTickAction(DeltaTime);
		}
	}
}

void UScriptNeonAIPatrolBTTaskExecute::ProcessZoneActions()
{
	if (!bIsExecutingZoneActions || InstanceZoneActions.IsEmpty()) return;

	while (InstanceZoneActions.Num() > 0)
	{
		UFlexPatrolZoneAction* CurrentAction = InstanceZoneActions[0];

		if (CurrentAction)
		{
			if (!CurrentAction->IsActionExecuting() && !CurrentAction->IsActionFinished())
			{
				CurrentAction->ExecuteAction(OwnerController, OwnerPawn, SelectedZone.Get());
			}

			if (CurrentAction->IsActionFinished())
			{
				CurrentAction->MarkAsGarbage();
				InstanceZoneActions.RemoveAt(0);
			}
			else
			{
				break;
			}
		}
		else
		{
			InstanceZoneActions.RemoveAt(0);
		}
	}

	if (InstanceZoneActions.IsEmpty())
	{
		bIsExecutingZoneActions = false;
	}
}

void UScriptNeonAIPatrolBTTaskExecute::DestroyActions()
{
	AFlexPatrolZone* Zone = SelectedZone.Get();
	for (UFlexPatrolNavigationAction* Action : InstanceNavigationActions)
	{
		if (Action)
		{
			if (Action->IsActionExecuting())
			{
				Action->AbortAction(OwnerController, OwnerPawn, Zone);
			}

			Action->MarkAsGarbage();
		}
	}

	for (UFlexPatrolZoneAction* Action : InstanceZoneActions)
	{
		if (Action)
		{
			if (Action->IsActionExecuting())
			{
				Action->AbortAction(OwnerController, OwnerPawn, Zone);
			}

			Action->MarkAsGarbage();
		}
	}

	InstanceNavigationActions.Empty();
	InstanceZoneActions.Empty();
	bIsExecutingZoneActions = false;
}

bool UScriptNeonAIPatrolBTTaskExecute::HasZoneActionNeedExecuteInStillState() const
{
	for (UFlexPatrolZoneAction* Action : InstanceZoneActions)
	{
		if (Action && Action->bShouldStopMovementOnExecute)
		{
			return true;
		}
	}

	return false;
}

void UScriptNeonAIPatrolBTTaskExecute::OnControllerChanged(APawn* Pawn, AController* OldController, AController* NewController)
{
	if (Pawn == OwnerPawn)
	{
		OwnerController = Cast<AAIController>(NewController);
	}
}

void UScriptNeonAIPatrolBTTaskExecute::UpdateDebugging()
{
#if !(UE_BUILD_TEST || UE_BUILD_SHIPPING)
	// Draw current goal
	if (CNeonVarDrawDebugGoal.GetValueOnGameThread() == 1)
	{
		if (!GoalPath.IsEmpty() && OwnerPawn)
		{
			const FVector CurrentTarget = GoalPath.Last();
			DrawDebugSphere(GetWorld(), CurrentTarget, 32.f, 12, FColor::Red, false, -1.f, 1, 2);

			const FVector Offset = ((CurrentTarget - OwnerPawn->GetActorLocation()).GetSafeNormal() * 50.f) + FVector(0.0, 0.0, 5.0);

			FVector LaneStartLocation = OwnerPawn->GetActorLocation() + Offset;
			FVector LaneEndLocation = CurrentTarget - Offset;

			// Draw the arrow in the direction towards the target point
			DrawDebugDirectionalArrow(GetWorld(), LaneStartLocation, LaneEndLocation, 5000.f, FColor::Blue, false, -1.f, 0, 5.f);

			if (GoalPath.Num() > 1)
			{
				for (int32 i = 0; i < GoalPath.Num() -1; i++)
				{
					DrawDebugSphere(GetWorld(), GoalPath[i], 32.f, 12, FColor::Green, false, -1.f, 1, 2);
				}
			}
		}
	}
#endif
}