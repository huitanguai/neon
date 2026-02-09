#include "NeonAIStateTreeComponent.h"

#include "AIController.h"
#include "AI/NeonAILog.h"
#include "Base/Character/NeonCharacterBase.h"
#include "Tools/NeonLogSetting.h"

UNeonAIStateTreeComponent::UNeonAIStateTreeComponent()
{
}

void UNeonAIStateTreeComponent::InitializeComponent()
{
	Super::InitializeComponent();
}

void UNeonAIStateTreeComponent::UninitializeComponent()
{
	Super::UninitializeComponent();
}

void UNeonAIStateTreeComponent::BeginPlay()
{
	Super::BeginPlay();
}

void UNeonAIStateTreeComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Super::EndPlay(EndPlayReason);
}

void UNeonAIStateTreeComponent::StartLogic()
{
	if (!IsOwnerPawnAlive())
	{
		NEON_UE_LOG(this, LogNeonAIStateTree, Error, TEXT("StartLogic Failed, AIController's pawn is not alive, %hs"), __FUNCTION__);
		return;
	}
	Super::StartLogic();
}

EAILogicResuming::Type UNeonAIStateTreeComponent::ResumeLogic(const FString& Reason)
{
	if (!IsOwnerPawnAlive())
	{
		NEON_UE_LOG(this, LogNeonAIStateTree, Error, TEXT("ResumeLogic Failed, AIController's pawn is not alive, %hs"), __FUNCTION__);
		return EAILogicResuming::Type::RestartedInstead;
	}
	
	return Super::ResumeLogic(Reason);
}

bool UNeonAIStateTreeComponent::IsOwnerPawnAlive_Implementation() const
{
	if (AAIController* AIController = GetAIOwner())
	{
		if (ANeonCharacterBase* Character = Cast<ANeonCharacterBase>(AIController->GetPawn()))
		{
			return Character->IsAlive();
		}
		return true;
	}

	return false;
}
