#include "NeonAIBTService_CalcSelfFutureLocation.h"

#include "AIController.h"
#include "NavigationSystem.h"
#include "AI/NeonAIBlueprintLibrary.h"
#include "AI/NeonAILog.h"
#include "AI/Actor/NeonAIMoveTargetInterface.h"
#include "AI/Character/NeonAICharacter.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "Curves/CurveFloat.h"
#include "GameFramework/Actor.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Tools/NeonLogSetting.h"
#include "VisualLogger/VisualLogger.h"

UNeonAIBTService_CalcSelfFutureLocation::UNeonAIBTService_CalcSelfFutureLocation()
{
	bNotifyTick = true;
	// bNotifyBecomeRelevant = true;
	// bNotifyCeaseRelevant = true;
	bCanReturnInvalidLocation = true;
	bCheckPositionNavigable = true;
	bUsePlayerControllerDirection = true;
	Interval = 0.3f;
	RandomDeviation = 0.0f;
	TargetActorKey.AddObjectFilter(this, GET_MEMBER_NAME_CHECKED(UNeonAIBTService_CalcSelfFutureLocation, TargetActorKey), AActor::StaticClass());
	FutureLocationKey.AddVectorFilter(this, GET_MEMBER_NAME_CHECKED(UNeonAIBTService_CalcSelfFutureLocation, FutureLocationKey));
}

void UNeonAIBTService_CalcSelfFutureLocation::InitializeFromAsset(UBehaviorTree& Asset)
{
	Super::InitializeFromAsset(Asset);
	if (const auto BBAsset = GetBlackboardAsset())
	{
		TargetActorKey.ResolveSelectedKey(*BBAsset);
		FutureLocationKey.ResolveSelectedKey(*BBAsset);
	}
}

void UNeonAIBTService_CalcSelfFutureLocation::TickNode(UBehaviorTreeComponent& OwnerComp,
	uint8* NodeMemory, float DeltaSeconds)
{
	Super::TickNode(OwnerComp, NodeMemory, DeltaSeconds);
	CalcFutureLocation(OwnerComp, NodeMemory, DeltaSeconds);
}

void UNeonAIBTService_CalcSelfFutureLocation::OnBecomeRelevant(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	Super::OnBecomeRelevant(OwnerComp, NodeMemory);
}

void UNeonAIBTService_CalcSelfFutureLocation::OnCeaseRelevant(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	Super::OnCeaseRelevant(OwnerComp, NodeMemory);
	// FNeonAIBTCalcSelfFutureLocationMemory* MyMemory = CastInstanceNodeMemory<FNeonAIBTCalcSelfFutureLocationMemory>(NodeMemory);
	// MyMemory->Reset();
}

uint16 UNeonAIBTService_CalcSelfFutureLocation::GetInstanceMemorySize() const
{
	return sizeof(FNeonAIBTCalcSelfFutureLocationMemory);
}

void UNeonAIBTService_CalcSelfFutureLocation::InitializeMemory(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory,
	EBTMemoryInit::Type InitType) const
{
	InitializeNodeMemory<FNeonAIBTCalcSelfFutureLocationMemory>(NodeMemory, InitType);
}

void UNeonAIBTService_CalcSelfFutureLocation::CleanupMemory(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory,
	EBTMemoryClear::Type CleanupType) const
{
	CleanupNodeMemory<FNeonAIBTCalcSelfFutureLocationMemory>(NodeMemory, CleanupType);
}


void UNeonAIBTService_CalcSelfFutureLocation::CalcFutureLocation(UBehaviorTreeComponent& OwnerComp,
                                                                 uint8* NodeMemory, float DeltaSeconds) const
{
	AAIController* Controller = OwnerComp.GetAIOwner();
	if (!Controller)
	{
		return;
	}
	APawn* MyPawn = Controller->GetPawn();
	if (!MyPawn)
	{
		return;
	}
	FNeonAIBTCalcSelfFutureLocationMemory* MyMemory = CastInstanceNodeMemory<FNeonAIBTCalcSelfFutureLocationMemory>(NodeMemory);
	if (UBlackboardComponent* MyBlackboard = OwnerComp.GetBlackboardComponent())
	{
		if (AActor* Target = Cast<AActor>(MyBlackboard->GetValueAsObject(TargetActorKey.SelectedKeyName)))
		{
			// 如果是INeonAIMoveTargetInterface直接返回MoveTargetLocation
			INeonAIMoveTargetInterface* MoveTargetInterface = Cast<INeonAIMoveTargetInterface>(Target);
			if (MoveTargetInterface)
			{
				MyBlackboard->SetValueAsVector(FutureLocationKey.SelectedKeyName, MoveTargetInterface->GetMoveTargetDestinationForActor(MyPawn));
				return;
			}
			
			const FVector TargetLocation = Target->GetActorLocation();
			const FVector TargetDirection = bUsePlayerControllerDirection ? UNeonAIBlueprintLibrary::TryGetTargetControllerDirection(Target) : Target->GetActorForwardVector();
			const FVector MyLocation = MyPawn->GetActorLocation();
			const FVector ToTargetDir = (TargetLocation - MyLocation).GetSafeNormal2D();
			const bool bCheckZThresholdRes = FMath::Abs(TargetLocation.Z - MyLocation.Z) <= ZThreshold;
			if (bCheckZThresholdRes && !ToTargetDir.IsNearlyZero())
			{
				FVector TargetVelocity = Target->GetVelocity();
				float TargetXYSpeed = TargetVelocity.Size2D();

				// 检测Target是否真实移动了
				if (FAISystem::IsValidLocation(MyMemory->LastTargetLocation))
				{
					FVector TargetMoveVectorInTwoUpdate = TargetLocation - MyMemory->LastTargetLocation;
					if (TargetMoveVectorInTwoUpdate.IsNearlyZero(TargetMoveRangeAsStill))
					{
						TargetXYSpeed = 0.f;
					}
				}
				
				if (TargetXYSpeed >= TargetSpeedAsStill)
				{
					FQuat RightQuat = FQuat(FVector::UpVector, FMath::DegreesToRadians(90.f));
					FQuat LeftQuat = FQuat(FVector::UpVector, FMath::DegreesToRadians(-90.f));
					FVector ToTargetRight = RightQuat.RotateVector(ToTargetDir);
					FVector ToTargetLeft = LeftQuat.RotateVector(ToTargetDir);

					FVector TargetVelocityNormal = TargetVelocity.GetSafeNormal2D();
					float RightDot = FVector::DotProduct(TargetVelocityNormal, ToTargetRight);
					float LeftDot = FVector::DotProduct(TargetVelocityNormal, ToTargetLeft);
					float RightVelocityAngle = FMath::RadiansToDegrees(FMath::Acos(RightDot));
					float LeftVelocityAngle = FMath::RadiansToDegrees(FMath::Acos(LeftDot));

					// AI视角下目标移动的左右方向
					const bool bTargetMoveLeft = LeftVelocityAngle <= TargetLateralCheckAngle;
					const bool bTargetMoveRight = RightVelocityAngle <= TargetLateralCheckAngle;

					bool bConeCheck = true;
					float RandomConeCheckAngle = FMath::Clamp(TargetConeCheckAngle + FMath::RandRange(-TargetConeCheckAngleDeviation, TargetConeCheckAngleDeviation), 0, 90.f);
					if (bTargetMoveRight)
					{
						FVector TargetLeftConeDir = FQuat(FVector::UpVector, FMath::DegreesToRadians(-RandomConeCheckAngle)).RotateVector(TargetDirection);
						if (UNeonAIBlueprintLibrary::IsPointOnLeftSide3D(TargetLocation, TargetLocation + TargetLeftConeDir * 100.f, MyLocation, FVector::UpVector) > 0.f)
						{
							bConeCheck = false;
						}
					}
					else if (bTargetMoveLeft)
					{
						FVector TargetRightConeDir = FQuat(FVector::UpVector, FMath::DegreesToRadians(RandomConeCheckAngle)).RotateVector(TargetDirection);
						float Test = UNeonAIBlueprintLibrary::IsPointOnLeftSide3D(TargetLocation, TargetLocation + TargetRightConeDir * 100.f, MyLocation, FVector::UpVector);
						if (Test < 0.f)
						{
							bConeCheck = false;
						}
					}

#if ENABLE_VISUAL_LOG
					if (bDebug)
					{
						const UObject* LogOwner = OwnerComp.GetOwner();
						UE_VLOG_SEGMENT(LogOwner, LogNeonAI, VeryVerbose, MyLocation, TargetLocation, FColor::White, TEXT("ToTarget"));
						UE_VLOG_SEGMENT(LogOwner, LogNeonAI, VeryVerbose, TargetLocation, TargetLocation + 100.f * ToTargetLeft, FColor::Blue, TEXT("TargetLeft"));
						UE_VLOG_SEGMENT(LogOwner, LogNeonAI, VeryVerbose, TargetLocation, TargetLocation + 100.f * ToTargetRight, FColor::Yellow, TEXT("TargetRight"));
						UE_VLOG_SEGMENT(LogOwner, LogNeonAI, VeryVerbose, TargetLocation, TargetLocation + 100.f * TargetVelocityNormal, FColor::Orange, TEXT("TargetVelocity"));
						UE_VLOG(LogOwner, LogNeonAI, VeryVerbose, TEXT("ConeCheck Angle=%.1f Devi=%.1f Lateral=%.1f"),
							TargetConeCheckAngle, TargetConeCheckAngleDeviation, TargetLateralCheckAngle);
					}
#endif
					
					if (bConeCheck && (bTargetMoveLeft || bTargetMoveRight))
					{
						
						
						float MoveSpeed = TargetXYSpeed;
						// if (UCharacterMovementComponent* CharacterMovementComponent = Cast<UCharacterMovementComponent>(MyPawn->GetMovementComponent()))
						// {
						// 	MoveSpeed = CharacterMovementComponent->MaxWalkSpeed;
						// }
						FVector MyVelocityNormal = TargetVelocityNormal;

						float ForwardDeviationAngle = ForwardAngleWhenLateralMove;
						if (ForwardAngleWhenLateralMoveCurve)
						{
							ForwardDeviationAngle = ForwardAngleWhenLateralMoveCurve->GetFloatValue(FVector::Dist2D(MyLocation, TargetLocation));
						}

						// 向右偏移一下速度方向
						if (bTargetMoveLeft)
						{
							FQuat VelocityRightForwardQuat = FQuat(FVector::UpVector, FMath::DegreesToRadians(ForwardDeviationAngle));
							MyVelocityNormal = VelocityRightForwardQuat.RotateVector(TargetVelocityNormal);
						}
						else
						{
							FQuat VelocityLeftForwardQuat = FQuat(FVector::UpVector, FMath::DegreesToRadians(-ForwardDeviationAngle));
							MyVelocityNormal = VelocityLeftForwardQuat.RotateVector(TargetVelocityNormal);
						}

						float MoveTime = PredictTime + FMath::RandRange(-PredictTimeDeviation, PredictTimeDeviation);
						FVector FutureLocation = MoveTime * MyVelocityNormal * MoveSpeed + MyLocation;
						MyBlackboard->SetValueAsVector(FutureLocationKey.SelectedKeyName, FutureLocation);

						if (bCheckPositionNavigable)
						{
							if (UNavigationSystemV1* NavSys = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld()))
							{
								FNavLocation NavLocation;
								if (!NavSys->ProjectPointToNavigation(FutureLocation, NavLocation, INVALID_NAVEXTENT, &Controller->GetNavAgentPropertiesRef()))
								{
									FutureLocation = TargetLocation;
								}
								else
								{
									FutureLocation = NavLocation.Location;
								}
							}
						}
#if ENABLE_VISUAL_LOG
						if (bDebug)
						{
							const UObject* LogOwner = OwnerComp.GetOwner();
							UE_VLOG_LOCATION(LogOwner, LogNeonAI, Verbose, MyLocation, 20.0f, FColor::Emerald, TEXT("SelfLocation"));
							UE_VLOG_LOCATION(LogOwner, LogNeonAI, Verbose, FutureLocation, 20.0f, FColor::Green, TEXT("FutureLocation"));
							UE_VLOG(LogOwner, LogNeonAI, Verbose, TEXT("PredictTime=%.2f Speed=%.1f"), PredictTime, TargetXYSpeed);
						}
#endif
						MyMemory->LastTargetLocation = TargetLocation;
						return;
					}
				}
			}
			if (bCanReturnInvalidLocation)
			{
				MyBlackboard->SetValueAsVector(FutureLocationKey.SelectedKeyName, FAISystem::InvalidLocation);
			}
			else
			{
				MyBlackboard->SetValueAsVector(FutureLocationKey.SelectedKeyName, TargetLocation);
			}
			MyMemory->LastTargetLocation = TargetLocation;
		}
	}
}
