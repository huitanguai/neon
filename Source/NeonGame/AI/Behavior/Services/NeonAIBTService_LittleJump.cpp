// NeonAIBTService_LittleJump.cpp
#include "NeonAIBTService_LittleJump.h"
#include "AIController.h"
#include "AI/NeonAILog.h"
#include "GameFramework/Character.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "BehaviorTree/Blackboard/BlackboardKeyType_Vector.h"
#include "AI/Character/NeonAICharacter.h"
#include "AI/Component/NeonAICharacterMovementComponent.h"
#include "Curves/CurveFloat.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PawnMovementComponent.h"
#include "Navigation/PathFollowingComponent.h"
#include "Tools/NeonLogSetting.h"
#include "VisualLogger/VisualLogger.h"

ENeonAIMoveDirection CalcJumpDirection(const FTransform& StartTransform, const FTransform& EndTransform)
{
    const FVector StartForwardVector = StartTransform.GetRotation().GetForwardVector();
    const FVector StartRightVector = StartTransform.GetRotation().GetRightVector();
    FVector JumpDirection = (EndTransform.GetLocation() - StartTransform.GetLocation()).GetSafeNormal2D();
    const float DotForward = FVector::DotProduct(JumpDirection, StartForwardVector);
    const float DotRight = FVector::DotProduct(JumpDirection, StartRightVector);
    
    ENeonAIMoveDirection Direction;
    if (FMath::Abs(DotForward) > FMath::Abs(DotRight))
    {
        Direction = (DotForward >= 0) ? ENeonAIMoveDirection::Forward : ENeonAIMoveDirection::Backward;
    }
    else
    {
        Direction = (DotRight >= 0) ? ENeonAIMoveDirection::Right : ENeonAIMoveDirection::Left;
    }
    return Direction;
}

UNeonAIBTService_LittleJump::UNeonAIBTService_LittleJump()
{
    bNotifyBecomeRelevant = true;
    bNotifyCeaseRelevant = true;
    bNotifyTick = true;
    //bCreateNodeInstance = true;
    Interval = 3.f;
    bTickIntervals = true;

    JumpTargetActor.AddObjectFilter(this, GET_MEMBER_NAME_CHECKED(UNeonAIBTService_LittleJump, JumpTargetActor), AActor::StaticClass());
    JumpTargetLocation.AddVectorFilter(this, GET_MEMBER_NAME_CHECKED(UNeonAIBTService_LittleJump, JumpTargetLocation));
    JumpProbability = 0.5f;
    JumpVelocity = 800.f;
    JumpDistance = 800.f;
    DistanceDeviation = 50.f;
    MontageTimeExtensionFactor = 1.15f;
    FirstPerformJumpDelayTime = 1.f;
    DebugTime = 3.f;
    bUseReliableMontage = true;
    bDisableFocusWhenJump = false;
    bDebug = false;
    JumpDataArray.AddDefaulted_GetRef().Direction = ENeonAIMoveDirection::Forward;
    //JumpMontages.AddDefaulted_GetRef().Direction = ENeonAIMoveDirection::Backward;
    JumpDataArray.AddDefaulted_GetRef().Direction = ENeonAIMoveDirection::Left;
    JumpDataArray.AddDefaulted_GetRef().Direction = ENeonAIMoveDirection::Right;
}

void UNeonAIBTService_LittleJump::InitializeFromAsset(UBehaviorTree& Asset)
{
    Super::InitializeFromAsset(Asset);
    if (const UBlackboardData* BBAsset = GetBlackboardAsset())
    {
        JumpTargetLocation.ResolveSelectedKey(*BBAsset);
        JumpTargetActor.ResolveSelectedKey(*BBAsset);
    }
}

void UNeonAIBTService_LittleJump::OnBecomeRelevant(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
    Super::OnBecomeRelevant(OwnerComp, NodeMemory);
    FNeonAIBTService_LittleJumpMemory* MyMemory = CastInstanceNodeMemory<FNeonAIBTService_LittleJumpMemory>(NodeMemory);
    MyMemory->bIsJumping = false;
    MyMemory->bChangedFocusState = false;
    if (FirstPerformJumpDelayTime > 0.f)
    {
        SetNextTickTime(NodeMemory, FirstPerformJumpDelayTime);
    }
    else
    {
        ProbabilityPerformJump(OwnerComp, NodeMemory);
    }
}

void UNeonAIBTService_LittleJump::OnCeaseRelevant(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
    Super::OnCeaseRelevant(OwnerComp, NodeMemory);
}

void UNeonAIBTService_LittleJump::TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds)
{
    Super::TickNode(OwnerComp, NodeMemory, DeltaSeconds);
    FNeonAIBTService_LittleJumpMemory* MyMemory = CastInstanceNodeMemory<FNeonAIBTService_LittleJumpMemory>(NodeMemory);
    
    if (AAIController* Controller = OwnerComp.GetAIOwner())
    {
        if (ACharacter* Character = Cast<ACharacter>(Controller->GetPawn()))
        {
            if (MyMemory->bIsJumping && !Character->GetMovementComponent()->IsFalling())
            {
                MyMemory->bIsJumping = false;
                if (MyMemory->bChangedFocusState)
                {
                    MyMemory->bChangedFocusState = false;
                    Character->bUseControllerRotationYaw = true;
                }
                //ScheduleNextTick(OwnerComp, NodeMemory); // Super方法中已调用
            }
            else if (MyMemory->bIsJumping == false)
            {
                ProbabilityPerformJump(OwnerComp, NodeMemory);
            }
        }
    }
}

uint16 UNeonAIBTService_LittleJump::GetInstanceMemorySize() const
{
    return sizeof(FNeonAIBTService_LittleJumpMemory);
}

void UNeonAIBTService_LittleJump::InitializeMemory(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, EBTMemoryInit::Type InitType) const
{
    FNeonAIBTService_LittleJumpMemory* MyMemory = CastInstanceNodeMemory<FNeonAIBTService_LittleJumpMemory>(NodeMemory);
    if (!ensure(MyMemory))
    {
        return;
    }
    
    MyMemory->StartTimeStamp = 0.f;
    MyMemory->bIsJumping = false;
}

void UNeonAIBTService_LittleJump::CleanupMemory(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, EBTMemoryClear::Type CleanupType) const
{
    FNeonAIBTService_LittleJumpMemory* MyMemory = CastInstanceNodeMemory<FNeonAIBTService_LittleJumpMemory>(NodeMemory);
    if (!ensure(MyMemory))
    {
        return;
    }
}

void UNeonAIBTService_LittleJump::ProbabilityPerformJump(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
     if (AAIController* Controller = OwnerComp.GetAIOwner())
     {
         if (ACharacter* Character = Cast<ACharacter>(Controller->GetPawn()))
         {
             if (UBlackboardComponent* Blackboard = OwnerComp.GetBlackboardComponent())
             {
                 if (AActor* TargetActor = Cast<AActor>(Blackboard->GetValueAsObject(JumpTargetActor.SelectedKeyName)))
                 {
                     if (!Character->GetMovementComponent()->IsMovingOnGround())
                     {
                         return;
                     }
                     FVector CurrentLocation = Character->GetActorLocation();
                     FVector TargetLocation = TargetActor->GetActorLocation();
                     ENeonAIMoveDirection JumpDirection = CalcJumpDirection(Character->GetActorTransform(), FTransform(TargetLocation));

                     float JumpProbabilityScale = 1.f;
                     for (auto& JumpData : JumpDataArray)
                     {
                         if (JumpData.Direction == JumpDirection)
                         {
                             JumpProbabilityScale = JumpData.ProbabilityScale;
                             break;
                         }
                     }
                     float Probability = JumpProbability;
                     if (JumpProbabilityCurve)
                     {
                         Probability = JumpProbabilityCurve->GetFloatValue(FVector::Dist2D(CurrentLocation, TargetLocation));
                     }
                     Probability = Probability * JumpProbabilityScale;
                     if (FMath::FRand() < Probability)
                     {
                         PerformJump(OwnerComp, NodeMemory);
                     }
                 }
                 
             }
         }
     }
}

void UNeonAIBTService_LittleJump::PerformJump(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
    FNeonAIBTService_LittleJumpMemory* MyMemory = CastInstanceNodeMemory<FNeonAIBTService_LittleJumpMemory>(NodeMemory);
    
    if (AAIController* Controller = OwnerComp.GetAIOwner())
    {
        if (ACharacter* Character = Cast<ACharacter>(Controller->GetPawn()))
        {
            if (UBlackboardComponent* Blackboard = OwnerComp.GetBlackboardComponent())
            {
                if (!Character->GetMovementComponent()->IsMovingOnGround())
                {
                    ScheduleNextTick(OwnerComp, NodeMemory);
                    return;
                }
                const FVector TargetLocation = Blackboard->GetValueAsVector(JumpTargetLocation.SelectedKeyName);
                const FVector CurrentLocation = Character->GetActorLocation();
                
                // Calculate jump direction
                FVector Delta = TargetLocation - CurrentLocation;
                FVector JumpDirection = Delta.GetSafeNormal2D();
                
                // Add random deviation to jump distance
                float FinalJumpDistance = JumpDistance + FMath::RandRange(-DistanceDeviation, DistanceDeviation);

                const float AcceptRadius = Character->GetSimpleCollisionRadius();
                // 控制跳跃距离
                // 1.距离玩家过近时，不能跳跃到玩家身上
                // 2.距离玩家过近时，适当出现一些前后反复移动？
                FinalJumpDistance = FMath::Clamp(FinalJumpDistance, 0, FinalJumpDistance - AcceptRadius);

                if (Delta.Size2D() < FinalJumpDistance)
                {
                    if (!bCanJumpOutOfTarget)
                    {
                        ScheduleNextTick(OwnerComp, NodeMemory);
                        return;
                    }
                }
                
                // Calculate launch velocity
                FVector LaunchVelocity = JumpDirection * JumpVelocity;
                float JumpTime = 0.f;
                if (!FMath::IsNearlyZero(LaunchVelocity.Size2D()))
                {
                    JumpTime = FinalJumpDistance / LaunchVelocity.Size2D();
                }
                
                if (FinalJumpDistance <= 0.f || JumpTime <= 0.f)
                {
                    ScheduleNextTick(OwnerComp, NodeMemory);
                    return;
                }
                
                float GravityZ = GetWorld()->GetGravityZ();
                if (UCharacterMovementComponent* MovementComponent = Character->GetCharacterMovement())
                {
                    GravityZ = MovementComponent->GetGravityZ();
                }
                LaunchVelocity.Z = -JumpTime / 2 * GravityZ;
                
                // Determine jump direction for montage selection
                const float DotForward = FVector::DotProduct(JumpDirection, Character->GetActorForwardVector());
                const float DotRight = FVector::DotProduct(JumpDirection, Character->GetActorRightVector());

                FColor DebugColor = FColor::Red;
                ENeonAIMoveDirection Direction;
                if (FMath::Abs(DotForward) > FMath::Abs(DotRight))
                {
                    Direction = (DotForward >= 0) ? ENeonAIMoveDirection::Forward : ENeonAIMoveDirection::Backward;
                    DebugColor = (DotForward >= 0) ? FColor::Red : FColor::Green;
                }
                else
                {
                    Direction = (DotRight >= 0) ? ENeonAIMoveDirection::Right : ENeonAIMoveDirection::Left;
                    DebugColor = (DotRight >= 0) ? FColor::Blue : FColor::Yellow;
                }
                
                // Play jump montage
                if (UAnimMontage* Montage = SelectMontage(Direction))
                {
                    if (ANeonAICharacter* NeonAICharacter = Cast<ANeonAICharacter>(Character))
                    {
                        float PlayRate = Montage->GetPlayLength() / (JumpTime * MontageTimeExtensionFactor);
                        if (bUseReliableMontage)
                        {
                            NeonAICharacter->BroadcastPlayAnimMontage_Reliable(false, Montage, PlayRate, NAME_None, bPlayMontageOnServer);
                        }
                        else
                        {
                            NeonAICharacter->BroadcastPlayAnimMontage(false, Montage, PlayRate, NAME_None, bPlayMontageOnServer);
                        }
                    }
                }
                
                // Launch character
                Character->LaunchCharacter(LaunchVelocity, true, true);
                MyMemory->bIsJumping = true;
                if (bDisableFocusWhenJump)
                {
                    if (UNeonAICharacterMovementComponent* NeonAICharacterMovementComponent = Cast<UNeonAICharacterMovementComponent>(Character->GetMovementComponent()))
                    {
                        if (!NeonAICharacterMovementComponent->bUseVirtualRootMotion)
                        {
                            MyMemory->bChangedFocusState = true;
                        }
                    }
                    else
                    {
                        MyMemory->bChangedFocusState = true;
                    }
                }
                SetNextTickTime(NodeMemory, JumpTime);

#if ENABLE_VISUAL_LOG
				if (bDebug)
				{
					const UObject* LogOwner = OwnerComp.GetOwner();
					const FVector ExpectedLanding = CurrentLocation + JumpDirection * FinalJumpDistance;
					UE_VLOG_SEGMENT(LogOwner, LogNeonAI, Verbose, CurrentLocation, CurrentLocation + LaunchVelocity, DebugColor, TEXT("JumpVelocity"));
					UE_VLOG_LOCATION(LogOwner, LogNeonAI, Verbose, ExpectedLanding, 20.f, DebugColor, TEXT("JumpLanding"));
					UE_VLOG(LogOwner, LogNeonAI, Verbose, TEXT("Jump Dist=%.1f Time=%.2f Dir=%d"), FinalJumpDistance, JumpTime, static_cast<int32>(Direction));
				}
#endif
            }
        }
    }
}

UAnimMontage* UNeonAIBTService_LittleJump::SelectMontage(ENeonAIMoveDirection Direction) const
{
    const FNeonAILittleJumpData* MontageData = JumpDataArray.FindByPredicate([Direction](const FNeonAILittleJumpData& Data) {
        return Data.Direction == Direction;
    });
    
    if (MontageData && MontageData->Montages.Num() > 0)
    {
        const int32 RandomIndex = FMath::RandRange(0, MontageData->Montages.Num() - 1);
        return MontageData->Montages[RandomIndex];
    }
    
    return nullptr;
}
