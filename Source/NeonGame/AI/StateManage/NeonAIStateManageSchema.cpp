#include "NeonAIStateManageSchema.h"
#include "NeonAIStateManageComponent.h"
#include "StateTreeConditionBase.h"
#include "StateTreeConsiderationBase.h"
#include "StateTreeEvaluatorBase.h"
#include "StateTreeExecutionContext.h"
#include "StateTreeExecutionTypes.h"
#include "StateTreePropertyFunctionBase.h"
#include "StateTreeTaskBase.h"
#include "AI/NeonAILog.h"
#include "Tools/NeonLogSetting.h"
#include "VisualLogger/VisualLogger.h"

namespace UE::NeonAI::Private
{
	static FLazyName Name_NeonAICharacter = "NeonAICharacter";

	FAutoConsoleVariable CVarDefaultStateManageScheduledTickAllowed(
		TEXT("Neon.AI.StateManagement.DefaultStateManageScheduledTickAllowed"),
		true,
		TEXT("Default scheduled tick policy for state manage schemas.")
	);
}

UNeonAIStateManageSchema::UNeonAIStateManageSchema()
	: ContextActorClass(ANeonAICharacter::StaticClass())
	, ContextDataDescs({{ UE::NeonAI::Private::Name_NeonAICharacter, ANeonAICharacter::StaticClass(), FGuid(0x3BE9ACC2, 0x194846AF, 0xB22AD228, 0x19CFD9F4) }})
{
	
}

bool UNeonAIStateManageSchema::SetContextRequirements(UNeonAIStateManageComponent& StateManageComponent,
                                                      FStateTreeExecutionContext& Context, bool bLogErrors)
{
	if (!Context.IsValid())
	{
		return false;
	}

	FContextDataSetter ContextDataSetter = FContextDataSetter(&StateManageComponent, Context);
	ContextDataSetter.GetSchema()->SetContextData(ContextDataSetter, bLogErrors);

	bool bResult = Context.AreContextDataViewsValid();
	if (!bResult && bLogErrors)
	{
		UE_VLOG(StateManageComponent.GetOwner(), LogNeonAI, Error, TEXT("%s: Missing external data requirements. StateTree will not update."), ANSI_TO_TCHAR(__FUNCTION__));
	}

	return bResult;
}

bool UNeonAIStateManageSchema::CollectExternalData(const FStateTreeExecutionContext& Context,
	const UStateTree* StateTree, TArrayView<const FStateTreeExternalDataDesc> ExternalDataDescs,
	TArrayView<FStateTreeDataView> OutDataViews)
{
	checkf(ExternalDataDescs.Num() == OutDataViews.Num(), TEXT("The execution context failed to fill OutDataViews with empty values."));

	const UWorld* World = Context.GetWorld();
	if (World == nullptr)
	{
		UE_VLOG(Context.GetOwner(), LogNeonAI, Error, TEXT("%hs: External data can't find the world ('%s' using StateTree '%s')."),
			__FUNCTION__, *GetNameSafe(Context.GetOwner()), *GetFullNameSafe(Context.GetStateTree()));
		return false;
	}

	AActor* Owner = Cast<AActor>(Context.GetOwner());
	if (!Owner)
	{
		UE_VLOG(Context.GetOwner(), LogNeonAI, Error, TEXT("%hs: The external data owner is invalid ('%s' using StateTree '%s')."),
			__FUNCTION__, *GetNameSafe(Context.GetOwner()), *GetFullNameSafe(Context.GetStateTree()));
		return false;
	}

	int32 IssuesFoundCounter = 0;
	ANeonAICharacter* AIOwner = Cast<ANeonAICharacter>(Owner);
	for (int32 Index = 0; Index < ExternalDataDescs.Num(); Index++)
	{
		const FStateTreeExternalDataDesc& ItemDesc = ExternalDataDescs[Index];
		if (ItemDesc.Struct != nullptr)
		{
			if (ItemDesc.Struct->IsChildOf(UWorldSubsystem::StaticClass()))
			{
				UWorldSubsystem* Subsystem = World->GetSubsystemBase(Cast<UClass>(const_cast<UStruct*>(ItemDesc.Struct.Get())));
				OutDataViews[Index] = FStateTreeDataView(Subsystem);
				UE_CVLOG(Subsystem == nullptr, Context.GetOwner(), LogNeonAI, Error, TEXT("StateTree %s: Could not find required subsystem %s"), *GetNameSafe(Context.GetStateTree()), *GetNameSafe(ItemDesc.Struct));
				IssuesFoundCounter += Subsystem != nullptr ? 0 : 1;
			}
			else if (ItemDesc.Struct->IsChildOf(UActorComponent::StaticClass()))
			{
				UActorComponent* Component = Owner->FindComponentByClass(Cast<UClass>(const_cast<UStruct*>(ItemDesc.Struct.Get())));
				OutDataViews[Index] = FStateTreeDataView(Component);
				UE_CVLOG(Component == nullptr, Context.GetOwner(), LogNeonAI, Error, TEXT("StateTree %s: Could not find required component %s"), *GetNameSafe(Context.GetStateTree()), *GetNameSafe(ItemDesc.Struct));
				IssuesFoundCounter += Component != nullptr ? 0 : 1;
			}
			else if (ItemDesc.Struct->IsChildOf(APawn::StaticClass()))
			{
				APawn* OwnerPawn = (AIOwner != nullptr) ? AIOwner : Cast<APawn>(Owner);
				UE_CVLOG(OwnerPawn == nullptr, Context.GetOwner(), LogNeonAI, Error, TEXT("StateTree %s: Could not find required pawn %s"), *GetNameSafe(Context.GetStateTree()), *GetNameSafe(ItemDesc.Struct));
				OutDataViews[Index] = FStateTreeDataView(OwnerPawn);
				IssuesFoundCounter += OwnerPawn != nullptr ? 0 : 1;
			}
			else if (ItemDesc.Struct->IsChildOf(AAIController::StaticClass()))
			{
				AAIController* OwnerController = (AIOwner != nullptr) ? Cast<AAIController>(AIOwner->GetController()) : nullptr;
				UE_CVLOG(OwnerController == nullptr, Context.GetOwner(), LogNeonAI, Error, TEXT("StateTree %s: Could not find required controller %s"), *GetNameSafe(Context.GetStateTree()), *GetNameSafe(ItemDesc.Struct));
				OutDataViews[Index] = FStateTreeDataView(OwnerController);
				IssuesFoundCounter += OwnerController != nullptr ? 0 : 1;
			}
			else if (ItemDesc.Struct->IsChildOf(AActor::StaticClass()))
			{
				AActor* OwnerActor = Owner;
				UE_CVLOG(OwnerActor == nullptr, Context.GetOwner(), LogNeonAI, Error, TEXT("StateTree %s: Could not find required actor %s"), *GetNameSafe(Context.GetStateTree()), *GetNameSafe(ItemDesc.Struct));
				OutDataViews[Index] = FStateTreeDataView(OwnerActor);
				IssuesFoundCounter += OwnerActor != nullptr ? 0 : 1;
			}
		}
	}

	return IssuesFoundCounter == 0;
}

bool UNeonAIStateManageSchema::IsStructAllowed(const UScriptStruct* InScriptStruct) const
{
	return InScriptStruct->IsChildOf(FStateTreeConditionCommonBase::StaticStruct())
	|| InScriptStruct->IsChildOf(FStateTreeEvaluatorCommonBase::StaticStruct())
	|| InScriptStruct->IsChildOf(FStateTreeTaskCommonBase::StaticStruct())
	|| InScriptStruct->IsChildOf(FStateTreeConsiderationCommonBase::StaticStruct())
	|| InScriptStruct->IsChildOf(FStateTreePropertyFunctionCommonBase::StaticStruct());
}

bool UNeonAIStateManageSchema::IsClassAllowed(const UClass* InScriptStruct) const
{
	return IsChildOfBlueprintBase(InScriptStruct);
}

bool UNeonAIStateManageSchema::IsExternalItemAllowed(const UStruct& InStruct) const
{
	return InStruct.IsChildOf(AActor::StaticClass())
			|| InStruct.IsChildOf(UActorComponent::StaticClass())
			|| InStruct.IsChildOf(UWorldSubsystem::StaticClass());
}

bool UNeonAIStateManageSchema::IsScheduledTickAllowed() const
{
	switch (ScheduledTickPolicy)
	{
	case ENeonAIStateManageSchemaScheduledTickPolicy::Default:
	default:
		return UE::NeonAI::Private::CVarDefaultStateManageScheduledTickAllowed->GetBool();
	case ENeonAIStateManageSchemaScheduledTickPolicy::Denied:
		return false;
	case ENeonAIStateManageSchemaScheduledTickPolicy::Allowed:
		return true;
	}
}

UNeonAIStateManageSchema::FContextDataSetter::FContextDataSetter(
	TNotNull<const UNeonAIStateManageComponent*> InStateManageComponent, FStateTreeExecutionContext& Context)
	: StateManageComponent(InStateManageComponent)
	, ExecutionContext(Context)
{
}

TNotNull<const UStateTree*> UNeonAIStateManageSchema::FContextDataSetter::GetStateTree() const
{
	return ExecutionContext.GetStateTree();
}

TNotNull<const UNeonAIStateManageSchema*> UNeonAIStateManageSchema::FContextDataSetter::GetSchema() const
{
	return Cast<UNeonAIStateManageSchema>(ExecutionContext.GetStateTree()->GetSchema());
}

bool UNeonAIStateManageSchema::FContextDataSetter::SetContextDataByName(FName Name, FStateTreeDataView DataView)
{
	return ExecutionContext.IsValid() ? ExecutionContext.SetContextDataByName(Name, DataView) : false;
}

void UNeonAIStateManageSchema::SetContextData(FContextDataSetter& ContextDataSetter, bool bLogErrors) const
{
	AActor* ContextActor = nullptr;
	const UNeonAIStateManageSchema* Schema = ContextDataSetter.GetSchema();
	if (Schema)
	{
		AActor* OwnerActor = ContextDataSetter.GetComponent()->GetOwner();
		if (OwnerActor && OwnerActor->IsA(Schema->ContextActorClass))
		{
			ContextActor = OwnerActor;
		}
		if (!ContextActor && bLogErrors)
		{
			UE_VLOG(ContextDataSetter.GetComponent()->GetOwner(), LogNeonAI, Error, TEXT("%s: Could not find context actor of type %s. StateTree will not update."), ANSI_TO_TCHAR(__FUNCTION__), *GetNameSafe(Schema->GetContextActorClass()));
		}
	}
	else if (bLogErrors)
	{
		UE_VLOG(ContextDataSetter.GetComponent()->GetOwner(), LogNeonAI, Error, TEXT("%s: Expected StateTree asset to contain StateTreeComponentSchema. StateTree will not update."), ANSI_TO_TCHAR(__FUNCTION__));
	}

	const FName AICharacterName = UE::NeonAI::Private::Name_NeonAICharacter;
	ContextDataSetter.SetContextDataByName(AICharacterName, FStateTreeDataView(ContextActor));
}

TConstArrayView<FStateTreeExternalDataDesc> UNeonAIStateManageSchema::GetContextDataDescs() const
{
	return ContextDataDescs;
}

void UNeonAIStateManageSchema::PostLoad()
{
	Super::PostLoad();
	GetContextActorDataDesc().Struct = ContextActorClass.Get() ? ContextActorClass.Get() : AActor::StaticClass();
}

#if WITH_EDITOR
void UNeonAIStateManageSchema::PostEditChangeChainProperty(FPropertyChangedChainEvent& PropertyChangedEvent)
{
	Super::PostEditChangeChainProperty(PropertyChangedEvent);

	FProperty* Property = PropertyChangedEvent.Property;

	if (Property)
	{
		if (Property->GetOwnerClass() == UNeonAIStateManageSchema::StaticClass()
			&& Property->GetFName() == GET_MEMBER_NAME_CHECKED(UNeonAIStateManageSchema, ContextActorClass))
		{
			GetContextActorDataDesc().Struct = ContextActorClass.Get() ? ContextActorClass.Get() : AActor::StaticClass();
		}
	}
}
#endif

