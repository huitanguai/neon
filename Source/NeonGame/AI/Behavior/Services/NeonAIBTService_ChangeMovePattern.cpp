#include "NeonAIBTService_ChangeMovePattern.h"

#include "AIController.h"
#include "AI/NeonAILog.h"
#include "AI/Anim/NeonAIAnimSettings.h"
#include "AI/Character/NeonAICharacter.h"
#include "AI/Component/NeonAICharacterMovementComponent.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/Character.h"
#include "RootMotion/VMM_AnimInstance.h"
#include "Tools/NeonLogSetting.h"

UNeonAIBTService_ChangeMovePattern::UNeonAIBTService_ChangeMovePattern()
{
	//bCreateNodeInstance = true;
	bNotifyBecomeRelevant = true;
	bNotifyCeaseRelevant = true;
	//bNotifyOnSearch = true;
	bNotifyTick = false;

	bResetToPreviousMovePattern = true;
	MovePatternKey.AddNameFilter(this, GET_MEMBER_NAME_CHECKED(UNeonAIBTService_ChangeMovePattern, MovePatternKey));
}

void UNeonAIBTService_ChangeMovePattern::InitializeFromAsset(UBehaviorTree& Asset)
{
	Super::InitializeFromAsset(Asset);
	if (const UBlackboardData* BBAsset = GetBlackboardAsset())
	{
		MovePatternKey.ResolveSelectedKey(*BBAsset);
	}
    else
    {
		MovePatternKey.InvalidateResolvedKey();
	}
}

void UNeonAIBTService_ChangeMovePattern::OnBecomeRelevant(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	if (const AAIController* Controller = OwnerComp.GetAIOwner())
	{
		if (ANeonAICharacter* MyCharacter = Cast<ANeonAICharacter>(Controller->GetPawn()))
		{
			if (bResetToPreviousMovePattern)
			{
				FNeonAIBTService_ChangeMovePatternMemory* Mymemory = CastInstanceNodeMemory<FNeonAIBTService_ChangeMovePatternMemory>(NodeMemory);
				if (bModifyMovePattern)
				{
					if (const UNeonAICharacterMovementComponent* MovementComponent = Cast<UNeonAICharacterMovementComponent>(MyCharacter->GetMovementComponent()))
					{
						Mymemory->LastMovementPattern = MovementComponent->GetMovementPatternPresetName();
					}
				}
				else
				{
					Mymemory->LastGait = MyCharacter->GetCurrentGaitGameplayTag();
					Mymemory->LastPosture = MyCharacter->GetCurrentStanceGameplayTag();
					Mymemory->LastRotationMode = MyCharacter->GetCurrentRotationModeGameplayTag();
				}
			}

			if (bModifyMovePattern)
			{
				if (UNeonAICharacterMovementComponent* MovementComponent = Cast<UNeonAICharacterMovementComponent>(MyCharacter->GetMovementComponent()))
				{
					FName MovePatternPresetName = NAME_None;
					if (bUseMovementPatternKey)
					{
						if (UBlackboardComponent* BBComp = OwnerComp.GetBlackboardComponent())
						{
							if (!MovePatternKey.IsNone())
							{
								MovePatternPresetName = BBComp->GetValueAsName(MovePatternKey.SelectedKeyName);
							}
						}
					}
					else
					{
						MovePatternPresetName = MovePattern;
					}
					
					MovementComponent->UpdateMovementPattern(MovePatternPresetName);
				}
			}
			else
			{
#if WITH_EDITOR
				if (UNeonAICharacterMovementComponent* MovementComponent = Cast<UNeonAICharacterMovementComponent>(MyCharacter->GetMovementComponent()))
				{
					FString TargetPattern = UNeonAIAnimSettings::CreateStanceGaitCombination(PostureTag.IsValid() ? PostureTag : MyCharacter->GetCurrentStanceGameplayTag(), GaitTag.IsValid() ? GaitTag : MyCharacter->GetCurrentGaitGameplayTag());
					if (!MovementComponent->IsMovementPatternPresetValid(FName(*TargetPattern)))
					{
						NEON_UE_LOG(this, LogNeonAIBehavior, Error, TEXT("%hs, %s, Gait pattern %s is not valid"), __FUNCTION__, *MyCharacter->GetName(), *TargetPattern);
						GEngine->AddOnScreenDebugMessage(-1, 5.f, FColor::Red, FString::Printf(TEXT("%s, Gait pattern %s is not valid"), *MyCharacter->GetAITag().ToString(), *TargetPattern));
					}
				}
#endif
				MyCharacter->SetStance4GameplayTag(PostureTag);
				MyCharacter->SetGait4GameplayTag(GaitTag);
			}
		}
	}
}

void UNeonAIBTService_ChangeMovePattern::OnCeaseRelevant(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	Super::OnCeaseRelevant(OwnerComp, NodeMemory);

	if (bResetToPreviousMovePattern)
	{
		if (FNeonAIBTService_ChangeMovePatternMemory* MyMemory = CastInstanceNodeMemory<FNeonAIBTService_ChangeMovePatternMemory>(NodeMemory))
		{
			if (const AAIController* Controller = OwnerComp.GetAIOwner())
			{
				if (ANeonAICharacter* MyCharacter = Cast<ANeonAICharacter>(Controller->GetCharacter()))
				{
					if (bModifyMovePattern)
					{
						if (UNeonAICharacterMovementComponent* MovementComponent = Cast<UNeonAICharacterMovementComponent>(MyCharacter->GetCharacterMovement()))
						{
							MovementComponent->UpdateMovementPattern(MyMemory->LastMovementPattern);
						}
					}
					else
					{
						MyCharacter->SetGait4GameplayTag(MyMemory->LastGait);
						MyCharacter->SetStance4GameplayTag(MyMemory->LastPosture);
					}
				}
			}
			MyMemory->Reset();
		}
	}
}

uint16 UNeonAIBTService_ChangeMovePattern::GetInstanceMemorySize() const
{
	return sizeof(FNeonAIBTService_ChangeMovePatternMemory);
}

void UNeonAIBTService_ChangeMovePattern::InitializeMemory(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory,
	EBTMemoryInit::Type InitType) const
{
	InitializeNodeMemory<FNeonAIBTService_ChangeMovePatternMemory>(NodeMemory, InitType);
}

void UNeonAIBTService_ChangeMovePattern::CleanupMemory(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory,
	EBTMemoryClear::Type CleanupType) const
{
	CleanupNodeMemory<FNeonAIBTService_ChangeMovePatternMemory>(NodeMemory, CleanupType);
}
