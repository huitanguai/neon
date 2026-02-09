#include "NeonAIBTTask_RandLoc.h"

#include "AIController.h"
#include "NavigationData.h"
#include "AI/NavigationSystemBase.h"
#include "AI/Character/NeonAICharacter.h"
#include "AI/OverloadCapability/NeonAIOverloadCapabilityLibrary.h"
#include "AI/Territory/NeonAISubTerritoryConfigInstance.h"
#include "AI/Territory/NeonAITerritorySubsystem.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "BehaviorTree/Blackboard/BlackboardKeyType_Vector.h"
#include "AI/Territory/NeonAITerritoryActor.h"

UNeonAIBTTask_RandLoc::UNeonAIBTTask_RandLoc()
{
	bNotifyTick = false;
	Input.AddVectorFilter(this, GET_MEMBER_NAME_CHECKED(UNeonAIBTTask_RandLoc, Input));
	Output.AddVectorFilter(this, GET_MEMBER_NAME_CHECKED(UNeonAIBTTask_RandLoc, Output));
}

void UNeonAIBTTask_RandLoc::InitializeFromAsset(UBehaviorTree& Asset)
{
	Super::InitializeFromAsset(Asset);
	if (const auto BBAsset = GetBlackboardAsset())
    {
    	Input.ResolveSelectedKey(*BBAsset);
    	Output.ResolveSelectedKey(*BBAsset);
    }
}

EBTNodeResult::Type UNeonAIBTTask_RandLoc::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	UBlackboardComponent* BlackboardComp = OwnerComp.GetBlackboardComponent();
	if (BlackboardComp == nullptr)
	{
		return EBTNodeResult::Failed;
	}

	FVector Origin = BlackboardComp->GetValue<UBlackboardKeyType_Vector>(Input.GetSelectedKeyID());
	FNavLocation NavLocation;
	bool Succ = false;

	FSharedConstNavQueryFilter NavQueryFilter = NULL;

	float RandomRange = Range;
	
	// 获取领地范围
	do
	{
		if (OwnerComp.GetAIOwner() == nullptr)
		{
			break;
		}
		
		ANeonAICharacter* AICharacter = Cast<ANeonAICharacter>(OwnerComp.GetAIOwner()->GetPawn());
		
		if (AICharacter == nullptr)
		{
			break;
		}
		
		if (!AICharacter->GetTerritoryID().IsValid())
		{
			break;
		}
		
		// 是否归属于领地怪物
		if (!UNeonAIOverloadCapabilityLibrary::CanUseOverloadCapability(
			AICharacter, 
			FGameplayTag::RequestGameplayTag(UE::NeonAIAffiliationTag::Affiliation_TerritoryMonsterTag)))
		{
			break;
		}
		
		if (UNeonAITerritorySubsystem* TerritorySubsystem = UNeonAITerritorySubsystem::Get(this))
		{
			const FNeonAITerritoryConfig& TerritoryConfig = TerritorySubsystem->FindTerritoryConfig(AICharacter->GetTerritoryID());
			
			// 获取领地范围
			if (const UNeonAISubTerritoryConfigInstance* ConfigInstance = TerritoryConfig.GetFirstConfigInstance())
			{
				RandomRange = ConfigInstance->GetTerritoryRange();
				
				if (ANeonAITerritoryActor* TerritoryActor = TerritorySubsystem->FindTerritoryActor(AICharacter->GetTerritoryID()))
				{
					Origin = TerritoryActor->GetActorLocation();
				}
			}
		}
	}
	while (false);
	
	if (GetWorld())
	{
		if (UNavigationSystemBase* NavSys = GetWorld()->GetNavigationSystem())
		{
			if (ANavigationData* NavData = Cast<ANavigationData>(NavSys->GetMainNavData()))
			{
				for (int i = 0 ; i < 5; i++)
				{
					if (NavData->GetRandomReachablePointInRadius(Origin, RandomRange, NavLocation, NavQueryFilter, NULL))
					{
						Succ = true;
						break;
					}
				}
			}
		}
	}

	if (Succ)
	{
		BlackboardComp->SetValue<UBlackboardKeyType_Vector>(Output.GetSelectedKeyID(), NavLocation.Location);
		return EBTNodeResult::Succeeded;
	}
	
	return EBTNodeResult::Failed;
}
