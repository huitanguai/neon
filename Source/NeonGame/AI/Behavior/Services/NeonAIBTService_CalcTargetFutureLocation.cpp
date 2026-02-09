#include "NeonAIBTService_CalcTargetFutureLocation.h"

#include "AIController.h"
#include "NavigationSystem.h"
#include "AI/NeonAIBlueprintLibrary.h"
#include "AI/NeonAILog.h"
#include "AI/Actor/NeonAIMoveTargetInterface.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Navigation/PathFollowingComponent.h"
#include "Tools/NeonLogSetting.h"
#include "VisualLogger/VisualLogger.h"

UNeonAIBTService_ClacTargetFutureLocation::UNeonAIBTService_ClacTargetFutureLocation()
{
	// bNotifyBecomeRelevant = true;
	// bNotifyCeaseRelevant = true;
	bNotifyTick = true;
	//bCreateNodeInstance = true;
	Interval = 0.5f;
	RandomDeviation = 0.f;
	bCheckPositionNavigable = true;
	bUsePlayerControllerDirection = true;
	//bPredictInterceptPoint = false;
	RequestUpdateStrategy = static_cast<uint8>(
		ENeonAIBTCalcTargetFutureLocation_RequestUpdateStrategy::ClosestPoint |
		ENeonAIBTCalcTargetFutureLocation_RequestUpdateStrategy::FixDistance |
		ENeonAIBTCalcTargetFutureLocation_RequestUpdateStrategy::OutOfFrustum
	);

	TargetActorKey.AddObjectFilter(this, GET_MEMBER_NAME_CHECKED(UNeonAIBTService_ClacTargetFutureLocation, TargetActorKey), AActor::StaticClass());
	FutureLocation.AddVectorFilter(this, GET_MEMBER_NAME_CHECKED(UNeonAIBTService_ClacTargetFutureLocation, FutureLocation));
}

void UNeonAIBTService_ClacTargetFutureLocation::InitializeFromAsset(UBehaviorTree& Asset)
{
	Super::InitializeFromAsset(Asset);
	if (const auto BBAsset = GetBlackboardAsset())
	{
		TargetActorKey.ResolveSelectedKey(*BBAsset);
		FutureLocation.ResolveSelectedKey(*BBAsset);
	}
}

void UNeonAIBTService_ClacTargetFutureLocation::OnBecomeRelevant(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	Super::OnBecomeRelevant(OwnerComp, NodeMemory);
}

void UNeonAIBTService_ClacTargetFutureLocation::OnCeaseRelevant(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	Super::OnCeaseRelevant(OwnerComp, NodeMemory);
	// if (FNeonAIBTService_CalcTargetFutureLocationMemory* MyMemory = CastInstanceNodeMemory<FNeonAIBTService_CalcTargetFutureLocationMemory>(NodeMemory))
	// {
	// 	MyMemory->Reset();
	// }
}


bool UNeonAIBTService_ClacTargetFutureLocation::IsLateralMoveRequestUpdatePath(UBehaviorTreeComponent& OwnerComp,
	uint8* NodeMemory) const
{
	FNeonAIBTService_CalcTargetFutureLocationMemory* MyMemory = CastInstanceNodeMemory<FNeonAIBTService_CalcTargetFutureLocationMemory>(NodeMemory);
	// 保底逻辑
	if (!FAISystem::IsValidLocation(MyMemory->LastTargetLocation))
	{
		return true;
	}
	if (UBlackboardComponent* MyBlackboard = OwnerComp.GetBlackboardComponent())
	{
		if (AActor* Target = Cast<AActor>(MyBlackboard->GetValueAsObject(TargetActorKey.SelectedKeyName)))
		{
			if (AAIController* Controller = OwnerComp.GetAIOwner())
			{
				if (APawn* MyPawn = Controller->GetPawn())
				{
					const FVector TargetLocation = Target->GetActorLocation();
					FVector TargetDirection = bUsePlayerControllerDirection ? UNeonAIBlueprintLibrary::TryGetTargetControllerDirection(Target) : Target->GetActorForwardVector();
					const FVector MyLocation = MyPawn->GetActorLocation();
					const FVector MyDirection = MyPawn->GetActorForwardVector();
					const float ToTargetDist2D = FVector::Dist2D(TargetLocation, MyLocation);
					const FVector MoveLocation = MyBlackboard->GetValueAsVector(FutureLocation.SelectedKeyName);
					const ENeonAIBTCalcTargetFutureLocation_RequestUpdateStrategy Strategy = static_cast<ENeonAIBTCalcTargetFutureLocation_RequestUpdateStrategy>(RequestUpdateStrategy);
					if (EnumHasAllFlags(Strategy, ENeonAIBTCalcTargetFutureLocation_RequestUpdateStrategy::ClosestPoint))
					{
						FVector MoveDirection = (MoveLocation - MyLocation).GetSafeNormal2D();
						FVector ToClosestLocation = (MyMemory->ClosestLocation - MyLocation).GetSafeNormal2D();

						// 检测接近最近点
						if (UPathFollowingComponent* PathFollowingComponent = Controller->GetPathFollowingComponent())
						{
							if (PathFollowingComponent->HasReached(MoveLocation, EPathFollowingReachMode::OverlapAgent, FutureLocationAcceptanceRadius))
							{
								return true;
							}
						}
						// 检测超过最近点
						if (FVector::DotProduct(MoveDirection, ToClosestLocation) < 0.f)
						{
							return true;
						}
					}
					
					if (EnumHasAllFlags(Strategy, ENeonAIBTCalcTargetFutureLocation_RequestUpdateStrategy::FixDistance))
					{
						const float MyAlreadyMoveDist2D = FVector::Dist2D(MyLocation, MyMemory->StartLocation);
						float MoveDistanceThreshold = FixedRequestUpdateDistance;
						if (FixedRequestUpdateDistanceCurve)
						{
							MoveDistanceThreshold = FixedRequestUpdateDistanceCurve->GetFloatValue(ToTargetDist2D);
						}
						if (MyAlreadyMoveDist2D > MoveDistanceThreshold)
						{
							return true;
						}
					}

					if (EnumHasAllFlags(Strategy, ENeonAIBTCalcTargetFutureLocation_RequestUpdateStrategy::OutOfFrustum))
					{
						float CheckConeAngle = ConeAngle;
						if (IsValid(ConeAngleCurve))
						{
							CheckConeAngle = ConeAngleCurve->GetFloatValue(ToTargetDist2D);
						}
						
						if (!UNeonAIBlueprintLibrary::ConeCheck(TargetLocation, TargetDirection, MyLocation, CheckConeAngle, -1.f))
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

void UNeonAIBTService_ClacTargetFutureLocation::TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory,
	float DeltaSeconds)
{
	Super::TickNode(OwnerComp, NodeMemory, DeltaSeconds);
	FNeonAIBTService_CalcTargetFutureLocationMemory* MyMemory = CastInstanceNodeMemory<FNeonAIBTService_CalcTargetFutureLocationMemory>(NodeMemory);

	bool bUpdateFutureLocation = false;

	if (bKeepLastFutureLocationWhenTargetStill)
	{
		MyMemory->ForceUpdateTime -= DeltaSeconds;
		if (MyMemory->ForceUpdateTime <= 0.f)
		{
			bUpdateFutureLocation = true;
		}
		else
		{
			if (UBlackboardComponent* MyBlackboard = OwnerComp.GetBlackboardComponent())
			{
				if (AActor* Target = Cast<AActor>(MyBlackboard->GetValueAsObject(TargetActorKey.SelectedKeyName)))
				{
					FVector CurrentTargetLocation = Target->GetActorLocation();
					float TargetMoveDist = FVector::Dist2D(CurrentTargetLocation, MyMemory->LastTargetLocation);
					float TargetMoveDistAsStill = TargetMoveRangeAsStill;
					if (TargetMoveRangeAsStillCurve)
					{
						TargetMoveDistAsStill = TargetMoveRangeAsStillCurve->GetFloatValue(TargetMoveDist);
					}

					// 目标位置移动超过阈值
					if (TargetMoveDistAsStill > TargetMoveRangeAsStill)
					{
						bUpdateFutureLocation = true;
					}

					if (!bUpdateFutureLocation)
					{
						// 目标速度变化超过阈值
						FVector CurrentTargetVelocity = Target->GetVelocity();
						bool bTargetStill = CurrentTargetVelocity.Size2D() < TargetSpeedAsStill;
						bool bLastTargetStill = MyMemory->LastTargetVelocity.Size2D() < TargetSpeedAsStill;
						float VelocityChangeAngle = FMath::RadiansToDegrees(FMath::Acos(FVector::DotProduct(CurrentTargetVelocity.GetSafeNormal2D(), MyMemory->LastTargetVelocity.GetSafeNormal2D())));
						if (!bTargetStill)
						{
							if (bLastTargetStill || (VelocityChangeAngle > TargetVelocityChangeAngleAsStill))
							{
								bUpdateFutureLocation = true;
							}
						}
					}
					
					if (!bUpdateFutureLocation)
					{
						bUpdateFutureLocation = IsLateralMoveRequestUpdatePath(OwnerComp, NodeMemory);
					}
				}
			}
		}
	}
	else
	{
		bUpdateFutureLocation = true;
	}

	if (bUpdateFutureLocation)
	{
		CalcFutureLocation(OwnerComp, NodeMemory);
	}
}

uint16 UNeonAIBTService_ClacTargetFutureLocation::GetInstanceMemorySize() const
{
	return sizeof(FNeonAIBTService_CalcTargetFutureLocationMemory);
}

void UNeonAIBTService_ClacTargetFutureLocation::InitializeMemory(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory,
	EBTMemoryInit::Type InitType) const
{
	InitializeNodeMemory<FNeonAIBTService_CalcTargetFutureLocationMemory>(NodeMemory, InitType);
}

void UNeonAIBTService_ClacTargetFutureLocation::CleanupMemory(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory,
	EBTMemoryClear::Type CleanupType) const
{
	CleanupNodeMemory<FNeonAIBTService_CalcTargetFutureLocationMemory>(NodeMemory, CleanupType);
}

void UNeonAIBTService_ClacTargetFutureLocation::CalcFutureLocation(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) const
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
	if (UBlackboardComponent* MyBlackboard = OwnerComp.GetBlackboardComponent())
	{
		if (AActor* Target = Cast<AActor>(MyBlackboard->GetValueAsObject(TargetActorKey.SelectedKeyName)))
		{
			// 如果是INeonAIMoveTargetInterface直接返回MoveTargetLocation
			INeonAIMoveTargetInterface* MoveTargetInterface = Cast<INeonAIMoveTargetInterface>(Target);
			if (MoveTargetInterface)
			{
				MyBlackboard->SetValueAsVector(FutureLocation.SelectedKeyName, MoveTargetInterface->GetMoveTargetDestinationForActor(MyPawn));
				return;
			}
			
			const FVector TargetLocation = Target->GetActorLocation();
			const FVector TargetVelocity = Target->GetVelocity();
			const FVector PawnLocation = MyPawn->GetActorLocation();
			const FVector PawnDirection = MyPawn->GetActorForwardVector();
			
			FNeonAIBTService_CalcTargetFutureLocationMemory* MyMemory = CastInstanceNodeMemory<FNeonAIBTService_CalcTargetFutureLocationMemory>(NodeMemory);
			MyMemory->LastTargetLocation = TargetLocation;
			MyMemory->LastTargetVelocity = TargetVelocity;
			MyMemory->ForceUpdateTime = ForceUpdateInterval;
			MyMemory->StartLocation = PawnLocation;
			
			FVector ToTarget = TargetLocation - PawnLocation;
			if (FMath::Abs(ToTarget.Z) >= ZThreshold)
			{
				MyMemory->ClosestLocation = TargetLocation;
				MyBlackboard->SetValueAsVector(FutureLocation.SelectedKeyName, TargetLocation);
				return;
			}
			
			ToTarget.Z = 0;
			float ActualPredictTime = FMath::Max(PredictTime + FMath::FRandRange(-RandomDeviation, RandomDeviation), 0.f);
			FVector PredictionLocation;
			if (bConsiderSelfVelocity)
			{
				FVector MoveDir;
				FVector InterceptPoint;
				float InterceptTime = UNeonAIBlueprintLibrary::CalcVelocityDirectionToTargetPredictLocation(Cast<ACharacter>(MyPawn), Cast<ACharacter>(Target), false, MoveDir, InterceptPoint);
				if (InterceptTime == 0.f)
				{
					PredictionLocation = UNeonAIBlueprintLibrary::PredictTargetActorLocation(MyPawn, Target, ActualPredictTime);
				}
				else
				{
					PredictionLocation = InterceptPoint;
				}
			}
			else
			{
				PredictionLocation = UNeonAIBlueprintLibrary::PredictActorLocation(Target, ActualPredictTime, bPredictionZ, false);
			}

			// 怪物在玩家面前
			if (FVector::DotProduct(PawnDirection, ToTarget) > 0.f)
			{
				// 限制预测位置不能在AI身后
				FVector ToPrediction = PredictionLocation - PawnLocation;
				if (FVector::DotProduct(ToPrediction, PawnDirection) < 0.f)
				{
					PredictionLocation = TargetLocation;
				}
			}

			FVector ToFutureLocation = PredictionLocation - PawnLocation;
			ToFutureLocation.Z = 0;
			FVector ClosestLocation = PredictionLocation;
			if (!ToFutureLocation.IsNearlyZero())
			{
				float Dot = FVector::DotProduct(ToFutureLocation, ToTarget);
				float ClosestPointLocationInToFuture = Dot / ToFutureLocation.SquaredLength();
				if (ClosestPointLocationInToFuture >= ClosestPointValidPathRatio && ClosestPointLocationInToFuture <= 1.f)
				{
					ClosestLocation = PawnLocation + ClosestPointLocationInToFuture * ToFutureLocation;
				}
				else
				{
					ClosestLocation = PawnLocation + ClosestPointDefaultRatio * ToFutureLocation;
				}
			}

			if (bCheckPositionNavigable)
			{
				if (UNavigationSystemV1* NavSys = FNavigationSystem::GetCurrent<UNavigationSystemV1>(Controller))
				{
					FNavLocation NavLocation;
					//if (bProjectOutPosition)
					{
						// 目标点不可到达
						if (!NavSys->ProjectPointToNavigation(PredictionLocation, NavLocation, INVALID_NAVEXTENT, &Controller->GetNavAgentPropertiesRef()))
						{
							PredictionLocation = TargetLocation;
							if (ACharacter* TargetCharacter = Cast<ACharacter>(Target))
							{
								if (TargetCharacter->GetCharacterMovement()->IsFalling())
								{
									FHitResult Hit;
									FCollisionQueryParams Params;
									Params.AddIgnoredActor(TargetCharacter);
									const FVector StartLocation = TargetLocation;
									const FVector EndLocation = TargetLocation + (-FVector::UpVector * 2000.f);
									// DrawDebugLine(GetWorld(), StartLocation, EndLocation, FColor::Orange, false, 1.f);
									if (bool bHit = GetWorld()->LineTraceSingleByChannel(Hit, StartLocation, EndLocation, ECC_Visibility, Params))
									{
										PredictionLocation = Hit.Location;
									}
								}
							}
							ClosestLocation = PredictionLocation;
						}
						else
						{
							PredictionLocation = NavLocation.Location;
						}
					}
				}
			}
			MyMemory->ClosestLocation = ClosestLocation;
			MyBlackboard->SetValueAsVector(FutureLocation.SelectedKeyName, PredictionLocation);

#if ENABLE_VISUAL_LOG
			if (bDebug)
			{
				const UObject* LogOwner = OwnerComp.GetOwner();
				UE_VLOG_LOCATION(LogOwner, LogNeonAI, Verbose, PredictionLocation, 20.f, FColor::Green, TEXT("FutureLocation"));
				UE_VLOG_LOCATION(LogOwner, LogNeonAI, Verbose, PawnLocation, 20.f, FColor::Red, TEXT("CurrentLocation"));
				UE_VLOG_LOCATION(LogOwner, LogNeonAI, Verbose, ClosestLocation, 20.f, FColor::Blue, TEXT("ClosestLocation"));
				UE_VLOG_LOCATION(LogOwner, LogNeonAI, Verbose, TargetLocation, 20.f, FColor::Yellow, TEXT("TargetLocation"));
				UE_VLOG(LogOwner, LogNeonAI, Verbose, TEXT("UNeonAIBTService_ClacTargetFutureLocation TargetVelocity2D=%.2f PredictTime=%.2f ZThresh=%.1f KeepLast=%s"),
					TargetVelocity.Size2D(), PredictTime, ZThreshold, bKeepLastFutureLocationWhenTargetStill ? TEXT("On") : TEXT("Off"));
			}
#endif
		}
	}
}
