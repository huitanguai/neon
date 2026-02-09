#include "NeonAIBTService_ChangeGait.h"
#include "AI/NeonAILog.h"
#include "AI/Anim/NeonAIAnimSettings.h"
#include "AI/Character/NeonAICharacter.h"
#include "AI/Component/NeonAICharacterMovementComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "RootMotion/VMM_AnimInstance.h"
#include "Tools/NeonLogSetting.h"

UNeonAIBTService_ChangeGait::UNeonAIBTService_ChangeGait()
{
	//bCreateNodeInstance = true;
	bNotifyBecomeRelevant = true;
	bNotifyCeaseRelevant = true;
	bNotifyTick = false;
}

void UNeonAIBTService_ChangeGait::OnBecomeRelevant(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	if (!GaitTag.IsValid())
	{
		return;
	}
	if (const AAIController* Controller = OwnerComp.GetAIOwner())
	{
		if (ANeonAICharacter* MyCharacter = Cast<ANeonAICharacter>(Controller->GetPawn()))
		{
			FNeonAIBTService_ChangeGaitMemory* MyMemory = CastInstanceNodeMemory<FNeonAIBTService_ChangeGaitMemory>(NodeMemory);
			if (MyMemory)
			{
				MyMemory->LastGait = MyCharacter->GetCurrentGaitGameplayTag();
			}

#if WITH_EDITOR
			if (UNeonAICharacterMovementComponent* MovementComponent = Cast<UNeonAICharacterMovementComponent>(MyCharacter->GetMovementComponent()))
			{
				FString TargetPattern = UNeonAIAnimSettings::CreateStanceGaitCombination(MyCharacter->GetCurrentStanceGameplayTag(), GaitTag);
				if (!MovementComponent->IsMovementPatternPresetValid(FName(*TargetPattern)))
				{
					NEON_UE_LOG(this, LogNeonAIBehavior, Error, TEXT("%hs, %s, Gait pattern %s is not valid"), __FUNCTION__, *MyCharacter->GetName(), *TargetPattern);
					GEngine->AddOnScreenDebugMessage(-1, 5.f, FColor::Red, FString::Printf(TEXT("%s, Gait pattern %s is not valid"), *MyCharacter->GetAITag().ToString(), *TargetPattern));
				}
			}
#endif
			MyCharacter->SetGait4GameplayTag(GaitTag);
		}
	}
}

void UNeonAIBTService_ChangeGait::OnCeaseRelevant(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	if (!GaitTag.IsValid())
	{
		return;
	}
	if (const AAIController* Controller = OwnerComp.GetAIOwner())
	{
		if (ANeonAICharacter* MyCharacter = Cast<ANeonAICharacter>(Controller->GetPawn()))
		{
			FNeonAIBTService_ChangeGaitMemory* MyMemory = CastInstanceNodeMemory<FNeonAIBTService_ChangeGaitMemory>(NodeMemory);
			if (MyMemory)
			{
				if (bResetOnCease)
				{
					MyCharacter->SetGait4GameplayTag(MyMemory->LastGait);
				}
				MyMemory->Reset();
			}
		}
	}
}

uint16 UNeonAIBTService_ChangeGait::GetInstanceMemorySize() const
{
	return sizeof(FNeonAIBTService_ChangeGaitMemory);
}

void UNeonAIBTService_ChangeGait::InitializeMemory(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory,
	EBTMemoryInit::Type InitType) const
{
	InitializeNodeMemory<FNeonAIBTService_ChangeGaitMemory>(NodeMemory, InitType);
}

void UNeonAIBTService_ChangeGait::CleanupMemory(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory,
	EBTMemoryClear::Type CleanupType) const
{
	CleanupNodeMemory<FNeonAIBTService_ChangeGaitMemory>(NodeMemory, CleanupType);
}
