#include "NeonAIBTService_FindAttackPosition.h"

#include "AIController.h"
#include "ConvexVolume.h"
#include "AI/NeonAIBlueprintLibrary.h"
#include "AI/NeonAICommon.h"
#include "AI/NeonAILog.h"
#include "AI/Actor/NeonAIMoveTargetInterface.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "BehaviorTree/Blackboard/BlackboardKeyType_Vector.h"
#include "Engine/HitResult.h"
#include "GameFramework/Actor.h"
#include "VisualLogger/VisualLogger.h"
#include "Tools/NeonLogSetting.h"

UNeonAIBTService_FindAttackPosition::UNeonAIBTService_FindAttackPosition()
{
	bNotifyBecomeRelevant = true;
	bNotifyCeaseRelevant = true;
	
	TargetToAttack.AddObjectFilter(this, GET_MEMBER_NAME_CHECKED(UNeonAIBTService_FindAttackPosition, TargetToAttack), AActor::StaticClass());
	OutPosition.AddVectorFilter(this, GET_MEMBER_NAME_CHECKED(UNeonAIBTService_FindAttackPosition, OutPosition));
	TraceCollisionChannel = ECollisionChannel::ECC_Visibility;
	bTraceCollision = true;
	EscapeFrustumDistance = 700.f;
	DistanceThresholdToBackward = 300.f;
	BackwardDistance = 500.f;
	RandomMoveDistance = 200.f;
	OverrideFOV = 30.f;
	ZThreshold = 125.f;
	bBackwardWhenTooClose = true;
	bRandomChooseEscapeDirection = false;
	bDebug = false;
	//bUseAngleDetection = false;
	//AcceptableAngle = 10.f;
}

void UNeonAIBTService_FindAttackPosition::InitializeFromAsset(UBehaviorTree& Asset)
{
	Super::InitializeFromAsset(Asset);
	if (const auto BBAsset = GetBlackboardAsset())
	{
		TargetToAttack.ResolveSelectedKey(*BBAsset);
		OutPosition.ResolveSelectedKey(*BBAsset);
	}
}

void UNeonAIBTService_FindAttackPosition::OnBecomeRelevant(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	UBlackboardComponent* MyBlackboard = OwnerComp.GetBlackboardComponent();
	
	if (AAIController* Controller = OwnerComp.GetAIOwner())
	{
		if (APawn* ControlledPawn = Controller->GetPawn())
		{
			if (AActor* TargetActor = Cast<AActor>(MyBlackboard->GetValueAsObject(TargetToAttack.SelectedKeyName)))
			{
				// 如果是INeonAIMoveTargetInterface直接返回MoveTargetLocation
				INeonAIMoveTargetInterface* MoveTargetInterface = Cast<INeonAIMoveTargetInterface>(TargetActor);
				if (MoveTargetInterface)
				{
					MyBlackboard->SetValue<UBlackboardKeyType_Vector>(OutPosition.GetSelectedKeyID(), MoveTargetInterface->GetMoveTargetDestinationForActor(ControlledPawn));
					return;
				}
				
				FVector TargetLocation = TargetActor->GetActorLocation();
				FVector CurrentLocation = ControlledPawn->GetActorLocation();
				FColor DebugColor = FColor::Black;
				FString DebugMode = TEXT("Fallback");
				MyBlackboard->SetValue<UBlackboardKeyType_Vector>(OutPosition.GetSelectedKeyID(), CurrentLocation); //保底策略
				
				FVector MoveDirection = FVector::ZeroVector;
				FVector MoveLocation = FVector::ZeroVector;
				
				float DistanceToTarget = FVector::Dist2D(CurrentLocation, TargetLocation);
				float DistanceToTargetZ = FMath::Abs(CurrentLocation.Z - TargetLocation.Z);
				if (DistanceToTargetZ >= ZThreshold)
				{
					MoveLocation = TargetLocation;
					MyBlackboard->SetValue<UBlackboardKeyType_Vector>(OutPosition.GetSelectedKeyID(), MoveLocation);
					DebugMode = TEXT("ZThreshold");
				}
				else
				{
					if (DistanceToTarget <= DistanceThresholdToBackward && bBackwardWhenTooClose)
					{
						MoveDirection = (CurrentLocation - TargetLocation).GetSafeNormal();
						MoveLocation = CurrentLocation + MoveDirection * BackwardDistance;
						DebugColor = FColor::Yellow;
						DebugMode = TEXT("Backward");
					}
					else
					{
						
						FConvexVolume Frustum = UNeonAIBlueprintLibrary::CreateFrustumVolumeForActor(TargetActor, OverrideFOV);
						const bool bInFrustum = Frustum.IntersectPoint(CurrentLocation);
						if (bInFrustum)
						{
							MoveDirection = UNeonAIBlueprintLibrary::FindEscapeDirectionInFrustum(Frustum, CurrentLocation);
							MoveLocation = CurrentLocation + MoveDirection * EscapeFrustumDistance;
							DebugColor = FColor::Green;
							DebugMode = TEXT("EscapeFrustum");
						}
						else
						{
							MoveDirection = (TargetLocation - CurrentLocation).GetSafeNormal2D();
							MoveDirection = FVector::CrossProduct(FVector::UpVector, MoveDirection); // 右向量
							if (bRandomChooseEscapeDirection && FMath::RandBool())
							{
								MoveDirection *= -1; //左向量
							}
							MoveLocation = CurrentLocation + MoveDirection * RandomMoveDistance;
							DebugColor = FColor::Blue;
							DebugMode = TEXT("RandomLateral");
						}
					}
				}
				
				if (AdjustAttackPosition(ControlledPawn, TargetActor, MoveLocation))
				{
					MyBlackboard->SetValue<UBlackboardKeyType_Vector>(OutPosition.GetSelectedKeyID(), MoveLocation);
				}
				else
				{
					DebugColor = FColor::Red;
					DebugMode += TEXT("_AdjustFail");
				}

#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
				if (bDebug)
				{
#if ENABLE_VISUAL_LOG
					const UObject* LogOwner = OwnerComp.GetOwner();
					const FVector OutLocation = MyBlackboard->GetValue<UBlackboardKeyType_Vector>(OutPosition.GetSelectedKeyID());
					UE_VLOG_SEGMENT(LogOwner, LogNeonAI, Verbose, CurrentLocation, MoveLocation, DebugColor, TEXT("AttackMoveCandidate"));
					UE_VLOG_BOX(LogOwner, LogNeonAI, Verbose, FBox(OutLocation - FVector(20.f), OutLocation + FVector(20.f)), DebugColor, TEXT("AttackMoveResult"));
					UE_VLOG(LogOwner, LogNeonAI, Verbose, TEXT("AttackMove Mode=%s Dist2D=%.1f ZDelta=%.1f FOV=%.1f Trace=%s"),
						*DebugMode, DistanceToTarget, DistanceToTargetZ, OverrideFOV, bTraceCollision ? TEXT("On") : TEXT("Off"));
#endif
				}
#endif
			}
			else
			{
				NEON_UE_LOG(this, LogNeonAIBehavior, Warning, TEXT("UNeonAIBTService_FindAttackPosition::OnBecomeRelevant. TargetToAttack is not set!"));
			}
		}
		
	}
}

void UNeonAIBTService_FindAttackPosition::OnCeaseRelevant(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	Super::OnCeaseRelevant(OwnerComp, NodeMemory);
	
}

bool UNeonAIBTService_FindAttackPosition::AdjustAttackPosition(const AActor* CurrentActor, const AActor* TargetActor,
                                                               FVector& Position) const
{
	if (!CurrentActor || !TargetActor || CurrentActor == TargetActor)
	{
		return false;
	}

	if (bTraceCollision)
	{
		FVector CurrentPosition = CurrentActor->GetActorLocation();
		FVector TargetPosition = Position;
		if (UWorld* World = CurrentActor->GetWorld())
		{
			FHitResult HitResult;
			const bool bHit = World->LineTraceSingleByChannel(HitResult, CurrentPosition, TargetPosition
			, TraceCollisionChannel, FCollisionQueryParams(SCENE_QUERY_STAT(NAME_AIFindAttackPosition), true, CurrentActor));

			if (bHit)
			{
				Position = FMath::Lerp(CurrentPosition, TargetPosition, HitResult.Time);
			}
		}
	}
	
	return true;
}
