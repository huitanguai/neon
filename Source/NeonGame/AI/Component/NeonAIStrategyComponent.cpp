#include "AI/Component/NeonAIStrategyComponent.h"

#include "BehaviorTree/BlackboardComponent.h"
#include "BehaviorTree/Blackboard/BlackboardKeyType_Enum.h"
#include "BehaviorTree/Blackboard/BlackboardKeyType_Object.h"
#include "BehaviorTree/Blackboard/BlackboardKeyType_Vector.h"
#include "BehaviorTree/Blackboard/BlackboardKeyType_Float.h"

#include "AI//NeonAICommon.h"
#include "AI/Character/NeonAIController.h"
#include "AI//NeonAILog.h"
#include "Tools/NeonLogSetting.h"

UNeonAIStrategyComponent::UNeonAIStrategyComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicated(false);
	bWantsInitializeComponent = true;
}

void UNeonAIStrategyComponent::BeginPlay()
{
	Super::BeginPlay();
}

void UNeonAIStrategyComponent::UninitializeComponent()
{
	Super::UninitializeComponent();
}

void UNeonAIStrategyComponent::OnRegister()
{
	Super::OnRegister();

	NeonAIController = Cast<AAIController>(GetOwner());
	
	auto XCont = Cast<ANeonAIController>(GetOwner());
	if (XCont && XCont->GetAIStrategyComponent() == nullptr)
	{
		XCont->SetAIStrategyComponent(*this);
	}
}

void UNeonAIStrategyComponent::Init()
{
	if (IsNetMode(NM_Client))
	{
	    return;
    }
	InitBlackboard();
}

void UNeonAIStrategyComponent::InitBlackboard()
{
	if (BBComponent)
	{
		return;
	}
	AAIController* OwnerController =Cast<AAIController>(GetOwner());
	if (OwnerController)
	{
		BBComponent = OwnerController->GetBlackboardComponent();
		if (!BBComponent)
		{
			check(false);
			return;
		}
		
		StrategyKey = BBComponent->GetKeyID(StrategyKeyName);
		if (StrategyKey == FBlackboard::InvalidKey)
		{
			NEON_UE_LOG(this, LogNeonAIBehavior, Error, TEXT("AIStrategyComponent, can't find blackcoard key %s"), *StrategyKeyName.ToString());
			check(false);
		}
		EnemyTargetKey = BBComponent->GetKeyID(EnemyTargetKeyName);
		if (EnemyTargetKey == FBlackboard::InvalidKey)
		{
			NEON_UE_LOG(this, LogNeonAIBehavior, Error, TEXT("AIStrategyComponent, can't find blackcoard key %s"), *EnemyTargetKeyName.ToString());
			check(false);
		}
		EnemyTargetLocationKey = BBComponent->GetKeyID(EnemyTargetLocationKeyName);
		if (EnemyTargetLocationKey == FBlackboard::InvalidKey)
		{
			check(false);
			NEON_UE_LOG(this, LogNeonAIBehavior, Error, TEXT("AIStrategyComponent, can't find blackcoard key %s"), *EnemyTargetLocationKeyName.ToString());
		}
	}
}

void UNeonAIStrategyComponent::ClearBlackboard()
{
	if (BBComponent)
	{
		//BBComponent->ClearValue(StrategyKey);
		BBComponent->ClearValue(EnemyTargetKey);
		BBComponent->ClearValue(EnemyTargetLocationKey);
	}
}
