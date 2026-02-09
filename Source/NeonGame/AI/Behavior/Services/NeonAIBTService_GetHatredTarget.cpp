#include "NeonAIBTService_GetHatredTarget.h"

#include "AIController.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "BehaviorTree/Blackboard/BlackboardKeyType_Enum.h"
#include "BehaviorTree/Blackboard/BlackboardKeyType_Object.h"
#include "BehaviorTree/Blackboard/BlackboardKeyType_Vector.h"
#include "GameFramework/GameplayMessageSubsystem.h"

#include "AI/NeonAILog.h"
#include "AI/NeonAICommon.h"
#include "AI/Character/NeonAIController.h"
#include "AI/Component/NeonAIHatredComponent.h"
#include "AI/Character/NeonAICharacter.h"
#include "Tools/NeonLogSetting.h"

UNeonAIBTService_GetHatredTarget::UNeonAIBTService_GetHatredTarget()
{
	bNotifyTick = true;
	//bCreateNodeInstance = true;
	bNotifyBecomeRelevant = true;
	bNotifyCeaseRelevant = true;
	//bCallTickOnSearchStart = true; // 特定情况下可以打开此开关

	Interval = 0.1f;
	RandomDeviation = 0.f;

	OutputTargetActor.AddObjectFilter(this, GET_MEMBER_NAME_CHECKED(UNeonAIBTService_GetHatredTarget, OutputTargetActor), AActor::StaticClass());
	OutputTargetLocation.AddVectorFilter(this, GET_MEMBER_NAME_CHECKED(UNeonAIBTService_GetHatredTarget, OutputTargetLocation));
}

void UNeonAIBTService_GetHatredTarget::InitializeFromAsset(UBehaviorTree& Asset)
{
	Super::InitializeFromAsset(Asset);
	if (const auto BBAsset = GetBlackboardAsset())
	{
		OutputTargetActor.ResolveSelectedKey(*BBAsset);
		OutputTargetLocation.ResolveSelectedKey(*BBAsset);
	}
}

void UNeonAIBTService_GetHatredTarget::TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory,
	float DeltaSeconds)
{
	Super::TickNode(OwnerComp, NodeMemory, DeltaSeconds);
	ANeonAIController* AIController = Cast<ANeonAIController>(OwnerComp.GetOwner());
	UBlackboardComponent* BB = OwnerComp.GetBlackboardComponent();
	if (!AIController || !BB)
	{
		NEON_UE_LOG(this, LogNeonAIBehavior, Error, TEXT("NeonAI [%s] GetHatredTarget Failed Controller or BB is null"), *AIController->GetName());
		return;
	}
	UNeonAIHatredComponent* AIHatredComponent = AIController->GetAIHatredComponent();
	if (!AIHatredComponent)
	{
		NEON_UE_LOG(this, LogNeonAIBehavior, Error, TEXT("NeonAI [%s] GetHatredTarget Failed, AIHatredComponent is null"), *AIController->GetName());
		return;
	}
	ANeonAICharacter* AICharacter = Cast<ANeonAICharacter>(AIController->GetPawn());
	if (!AICharacter)
	{
		NEON_UE_LOG(this, LogNeonAIBehavior, Error, TEXT("NeonAI [%s] GetHatredTarget Failed, AICharacter is null"), *AIController->GetName());
		return;
	}

	FNeonAIResultTargetInfo ResultTargetInfo = AIHatredComponent->GetHighestHatredScoreTarget();

	// 获取枚举值
	//uint8 EnemyDetectionMode = (uint8)ResultTargetInfo.EnemyDetectionMode;
	// 设置值到黑板键

	//uint8 CurrentBehaviorTypeValue = BB->GetValue<UBlackboardKeyType_Enum>(OutputBehaviorType.GetSelectedKeyID());
	//ENeonAIBehaviorType CurrentBehaviorType = static_cast<ENeonAIBehaviorType>(CurrentBehaviorTypeValue);

	if (ResultTargetInfo.EnemyDetectionMode == ENeonAIEnemyDetectionMode::Recognized)
	{// 识别状态下，只赋值位置，不设置目标对象
		BB->SetValue<UBlackboardKeyType_Object>(OutputTargetActor.GetSelectedKeyID(), ResultTargetInfo.TargetActor);
		BB->SetValue<UBlackboardKeyType_Vector>(OutputTargetLocation.GetSelectedKeyID(), ResultTargetInfo.TargetLocation);
	}
	else if (ResultTargetInfo.EnemyDetectionMode == ENeonAIEnemyDetectionMode::Perceived)
	{
		BB->SetValue<UBlackboardKeyType_Object>(OutputTargetActor.GetSelectedKeyID(), nullptr);
		BB->SetValue<UBlackboardKeyType_Vector>(OutputTargetLocation.GetSelectedKeyID(), ResultTargetInfo.TargetLocation);
	}
	else
	{
		BB->SetValue<UBlackboardKeyType_Object>(OutputTargetActor.GetSelectedKeyID(), nullptr);
		BB->ClearValue(OutputTargetLocation.SelectedKeyName);
	}
}

void UNeonAIBTService_GetHatredTarget::OnBecomeRelevant(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	Super::OnBecomeRelevant(OwnerComp, NodeMemory);
}

void UNeonAIBTService_GetHatredTarget::OnCeaseRelevant(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	Super::OnCeaseRelevant(OwnerComp, NodeMemory);
}