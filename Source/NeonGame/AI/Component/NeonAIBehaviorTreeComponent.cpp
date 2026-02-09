#include "NeonAIBehaviorTreeComponent.h"

#include "AIController.h"
#include "AI/NeonAIBlueprintLibrary.h"
#include "AI/NeonAILog.h"
#include "AI/Behavior/NeonAIBehaviorSettings.h"
#include "AI/Character/NeonAICharacter.h"
#include "AI/Data/NeonAIPawnDataAsset.h"
#include "Base/Character/NeonCharacterBase.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "Components/CapsuleComponent.h"
#include "Tools/NeonLogSetting.h"

void UNeonAIBehaviorTreeComponent::StartLogic()
{
	if (!IsOwnerPawnAlive())
	{
		NEON_UE_LOG(this, LogNeonAIBehavior, Error, TEXT("StartLogic Failed, AIController's pawn is not alive, %hs"), __FUNCTION__);
		return;
	}

	Super::StartLogic();
}

EAILogicResuming::Type UNeonAIBehaviorTreeComponent::ResumeLogic(const FString& Reason)
{
	if (!IsOwnerPawnAlive())
	{
		NEON_UE_LOG(this, LogNeonAIBehavior, Error, TEXT("ResumeLogic Failed, AIController's pawn is not alive, %hs"), __FUNCTION__);
		return EAILogicResuming::Type::RestartedInstead;
	}

	return Super::ResumeLogic(Reason);
}

void UNeonAIBehaviorTreeComponent::InitializeComponent()
{
	Super::InitializeComponent();
	if (AAIController* AIController = GetAIOwner())
	{
		AIController->OnPossessedPawnChanged.AddDynamic(this, &UNeonAIBehaviorTreeComponent::OnOwnerPossessedPawnChanged);
	}
}

void UNeonAIBehaviorTreeComponent::UninitializeComponent()
{
	Super::UninitializeComponent();
	if (AAIController* AIController = GetAIOwner())
	{
		AIController->OnPossessedPawnChanged.RemoveDynamic(this, &UNeonAIBehaviorTreeComponent::OnOwnerPossessedPawnChanged);
	}
}

void UNeonAIBehaviorTreeComponent::TickComponent(float DeltaTime, enum ELevelTick TickType,
                                                 FActorComponentTickFunction* ThisTickFunction)
{
	if (IsRunning())
	{
		UpdateBlackboard(DeltaTime);
	}

	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
}

void UNeonAIBehaviorTreeComponent::PrepareForGame(const ENeonPoolingRequestType PoolingRequestType)
{
	NeonPool_ResetTickFromCDO(this, true);
}

void UNeonAIBehaviorTreeComponent::PrepareForPooling(const ENeonPoolingRequestType PoolingRequestType)
{
	if (IsRunning() || IsPaused())
	{
		StopLogic(TEXT("Pooling"));
	}
	SetComponentTickEnabled(false);
}

void UNeonAIBehaviorTreeComponent::UpdateBlackboardTargetInfo_Implementation()
{
	UObject* TargetActorObject = BlackboardComp->GetValueAsObject(UNeonAIBehaviorSettings::Get()->TargetKeyName);
	if (!TargetActorObject) return;
	AActor* TargetActor = Cast<AActor>(TargetActorObject);
	ensure(TargetActor);
	
	if (ANeonAICharacter* AICharacter =	Cast<ANeonAICharacter>(ControlledPawn))
	{
		const UNeonAIPawnData* PawnData = AICharacter->GetAIPawnData();
		const ENeonAIDistanceCalculateMethod DistanceMethod = PawnData ? PawnData->DefaultBehaviorDistanceCalculateMethod : ENeonAIDistanceCalculateMethod::Default;
		const float DistanceToTarget = UNeonAIBlueprintLibrary::CalculateDistanceToAICharacter(AICharacter, TargetActor, DistanceMethod);
		BlackboardComp->SetValueAsFloat(UNeonAIBehaviorSettings::Get()->DistanceToTargetKeyName, DistanceToTarget);
	}
}

void UNeonAIBehaviorTreeComponent::OnOwnerPossessedPawnChanged(APawn* OldPawn, APawn* NewPawn)
{
	ControlledPawn = NewPawn;
}

void UNeonAIBehaviorTreeComponent::UpdateBlackboard_Implementation(const float DeltaTime)
{
	if (ControlledPawn && BlackboardComp)
	{
		UpdateBlackboardTargetInfo();
	}
}

bool UNeonAIBehaviorTreeComponent::IsOwnerPawnAlive_Implementation() const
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
