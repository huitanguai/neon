#include "NeonSquadStateTreeSchema.h"

#include "AI/Squad/NeonSquadController.h"
#include "AI/Squad/StateTree/NeonSquadStateTreeNodes.h"
#include "StateTreeExecutionContext.h"
#include "StateTreeEvaluatorBase.h"
#include "StateTreeConsiderationBase.h"
#include "StateTreePropertyFunctionBase.h"
#include "StateTreeTaskBase.h"
#include "StateTreeConditionBase.h"
#include "Tools/NeonLogSetting.h"

namespace UE::NeonSquad::Private
{
	static FLazyName Name_SquadController = "SquadController";
}

UNeonSquadStateTreeSchema::UNeonSquadStateTreeSchema()
	: ContextObjectClass(UNeonSquadController::StaticClass())
	, ContextDataDescs({ { UE::NeonSquad::Private::Name_SquadController, UNeonSquadController::StaticClass(), FGuid(0x5C3C0BDA, 0x2E0449D5, 0x9A89147F, 0xAC9A2E5F) } })
{
}

bool UNeonSquadStateTreeSchema::SetContextRequirements(UObject& Owner, FStateTreeExecutionContext& Context, bool bLogErrors)
{
	if (!Context.IsValid())
	{
		return false;
	}

	FContextDataSetter ContextDataSetter(&Owner, Context);
	ContextDataSetter.GetSchema()->SetContextData(ContextDataSetter, bLogErrors);

	const bool bResult = Context.AreContextDataViewsValid();
	if (!bResult && bLogErrors)
	{
		UE_VLOG(&Owner, LogNeonSquad, Error, TEXT("%s: Missing external data requirements. StateTree will not update."), ANSI_TO_TCHAR(__FUNCTION__));
	}

	return bResult;
}

bool UNeonSquadStateTreeSchema::CollectExternalData(const FStateTreeExecutionContext& Context, const UStateTree* StateTree,
	TArrayView<const FStateTreeExternalDataDesc> ExternalDataDescs, TArrayView<FStateTreeDataView> OutDataViews)
{
	checkf(ExternalDataDescs.Num() == OutDataViews.Num(), TEXT("The execution context failed to fill OutDataViews with empty values."));

	UObject* Owner = Context.GetOwner();
	if (!Owner)
	{
		UE_VLOG(Context.GetOwner(), LogNeonSquad, Error, TEXT("%hs: External data owner is invalid ('%s' using StateTree '%s')."),
			__FUNCTION__, *GetNameSafe(Context.GetOwner()), *GetFullNameSafe(StateTree));
		return false;
	}

	const UWorld* World = Context.GetWorld();
	int32 IssuesFoundCounter = 0;
	for (int32 Index = 0; Index < ExternalDataDescs.Num(); Index++)
	{
		const FStateTreeExternalDataDesc& ItemDesc = ExternalDataDescs[Index];
		if (ItemDesc.Struct != nullptr)
		{
			if (ItemDesc.Struct->IsChildOf(UWorldSubsystem::StaticClass()))
			{
				UWorldSubsystem* Subsystem = World ? World->GetSubsystemBase(Cast<UClass>(const_cast<UStruct*>(ItemDesc.Struct.Get()))) : nullptr;
				OutDataViews[Index] = FStateTreeDataView(Subsystem);
				UE_CVLOG(Subsystem == nullptr, Context.GetOwner(), LogNeonSquad, Error, TEXT("StateTree %s: Could not find required subsystem %s"), *GetNameSafe(StateTree), *GetNameSafe(ItemDesc.Struct));
				IssuesFoundCounter += Subsystem != nullptr ? 0 : 1;
			}
			else if (ItemDesc.Struct->IsChildOf(UActorComponent::StaticClass()))
			{
				AActor* OwnerActor = Cast<AActor>(Owner);
				UActorComponent* Component = OwnerActor ? OwnerActor->FindComponentByClass(Cast<UClass>(const_cast<UStruct*>(ItemDesc.Struct.Get()))) : nullptr;
				OutDataViews[Index] = FStateTreeDataView(Component);
				UE_CVLOG(Component == nullptr, Context.GetOwner(), LogNeonSquad, Error, TEXT("StateTree %s: Could not find required component %s"), *GetNameSafe(StateTree), *GetNameSafe(ItemDesc.Struct));
				IssuesFoundCounter += Component != nullptr ? 0 : 1;
			}
			else if (ItemDesc.Struct->IsChildOf(AActor::StaticClass()))
			{
				AActor* OwnerActor = Cast<AActor>(Owner);
				OutDataViews[Index] = FStateTreeDataView(OwnerActor);
				UE_CVLOG(OwnerActor == nullptr, Context.GetOwner(), LogNeonSquad, Error, TEXT("StateTree %s: Could not find required actor %s"), *GetNameSafe(StateTree), *GetNameSafe(ItemDesc.Struct));
				IssuesFoundCounter += OwnerActor != nullptr ? 0 : 1;
			}
			else if (ItemDesc.Struct->IsChildOf(UObject::StaticClass()))
			{
				OutDataViews[Index] = FStateTreeDataView(Owner);
			}
		}
	}

	return IssuesFoundCounter == 0;
}

bool UNeonSquadStateTreeSchema::IsStructAllowed(const UScriptStruct* InScriptStruct) const
{
	// Squad Schema 默认不做节点类型过滤，允许引擎与项目内所有 StateTree Struct 节点。
	return InScriptStruct != nullptr;
}

bool UNeonSquadStateTreeSchema::IsClassAllowed(const UClass* InScriptStruct) const
{
	// Squad Schema 默认不做类节点过滤，允许引擎与项目内所有 StateTree Class 节点。
	return InScriptStruct != nullptr;
}

bool UNeonSquadStateTreeSchema::IsExternalItemAllowed(const UStruct& InStruct) const
{
	return InStruct.IsChildOf(AActor::StaticClass())
		|| InStruct.IsChildOf(UActorComponent::StaticClass())
		|| InStruct.IsChildOf(UWorldSubsystem::StaticClass())
		|| InStruct.IsChildOf(UObject::StaticClass());
}

UNeonSquadStateTreeSchema::FContextDataSetter::FContextDataSetter(TNotNull<UObject*> InOwner, FStateTreeExecutionContext& Context)
	: Owner(InOwner)
	, ExecutionContext(Context)
{
}

TNotNull<const UStateTree*> UNeonSquadStateTreeSchema::FContextDataSetter::GetStateTree() const
{
	return ExecutionContext.GetStateTree();
}

TNotNull<const UNeonSquadStateTreeSchema*> UNeonSquadStateTreeSchema::FContextDataSetter::GetSchema() const
{
	return Cast<UNeonSquadStateTreeSchema>(ExecutionContext.GetStateTree()->GetSchema());
}

bool UNeonSquadStateTreeSchema::FContextDataSetter::SetContextDataByName(FName Name, FStateTreeDataView DataView)
{
	return ExecutionContext.IsValid() ? ExecutionContext.SetContextDataByName(Name, DataView) : false;
}

void UNeonSquadStateTreeSchema::SetContextData(FContextDataSetter& ContextDataSetter, bool bLogErrors) const
{
	UObject* Owner = ContextDataSetter.GetOwner();
	if (!Owner)
	{
		if (bLogErrors)
		{
			UE_VLOG(ContextDataSetter.GetOwner(), LogNeonSquad, Error, TEXT("%s: Could not find context owner for Squad StateTree."), ANSI_TO_TCHAR(__FUNCTION__));
		}
		return;
	}

	if (ContextObjectClass && Owner->IsA(ContextObjectClass))
	{
		ContextDataSetter.SetContextDataByName(UE::NeonSquad::Private::Name_SquadController, FStateTreeDataView(Owner));
	}
	else if (bLogErrors)
	{
		UE_VLOG(Owner, LogNeonSquad, Error, TEXT("%s: Owner is not of expected type %s."), ANSI_TO_TCHAR(__FUNCTION__), *GetNameSafe(ContextObjectClass));
	}
}

TConstArrayView<FStateTreeExternalDataDesc> UNeonSquadStateTreeSchema::GetContextDataDescs() const
{
	return ContextDataDescs;
}

void UNeonSquadStateTreeSchema::PostLoad()
{
	Super::PostLoad();
	GetContextDataDesc().Struct = ContextObjectClass.Get() ? ContextObjectClass.Get() : UObject::StaticClass();
}

#if WITH_EDITOR
void UNeonSquadStateTreeSchema::PostEditChangeChainProperty(FPropertyChangedChainEvent& PropertyChangedEvent)
{
	Super::PostEditChangeChainProperty(PropertyChangedEvent);

	FProperty* Property = PropertyChangedEvent.Property;
	if (Property && Property->GetOwnerClass() == UNeonSquadStateTreeSchema::StaticClass()
		&& Property->GetFName() == GET_MEMBER_NAME_CHECKED(UNeonSquadStateTreeSchema, ContextObjectClass))
	{
		GetContextDataDesc().Struct = ContextObjectClass.Get() ? ContextObjectClass.Get() : UObject::StaticClass();
	}
}
#endif
