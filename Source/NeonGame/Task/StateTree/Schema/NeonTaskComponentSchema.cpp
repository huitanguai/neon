#include "NeonTaskComponentSchema.h"
#include "AIController.h"
#include "BrainComponent.h"
#include "NeonTaskContextActor.h"
#include "Engine/World.h"
#include "StateTreeConditionBase.h"
#include "StateTreeExecutionContext.h"
#include "VisualLogger/VisualLogger.h"


namespace UE::NeonTask::Private
{
	static FLazyName Name_Actor = "NeonTaskContextActor";
}

UNeonTaskComponentSchema::UNeonTaskComponentSchema()
{
	ContextActorClass = ANeonTaskContextActor::StaticClass();

	ContextDataDescs = {
		{
			UE::NeonTask::Private::Name_Actor, ANeonTaskContextActor::StaticClass(),
			FGuid(0x13C47874, 0x7CD54108, 0x914DA824, 0x55BA1E87)
		}
	};
}

void UNeonTaskComponentSchema::SetContextData(FContextDataSetter& ContextDataSetter, bool bLogErrors) const
{
	// Make sure the actor matches one required.
	AActor* ContextActor = nullptr;
	const UStateTreeComponentSchema* Schema = ContextDataSetter.GetSchema();
	if (Schema)
	{
		AAIController* AIOwner = ContextDataSetter.GetComponent()->GetAIOwner();
		if (AAIController* OwnerController = (AIOwner != nullptr)
			                                     ? AIOwner
			                                     : Cast<AAIController>(ContextDataSetter.GetComponent()->GetOwner()))
		{
			if (OwnerController && OwnerController->IsA(Schema->GetContextActorClass()))
			{
				ContextActor = OwnerController;
			}
		}
		if (ContextActor == nullptr)
		{
			if (AActor* OwnerActor = (AIOwner != nullptr)
				                         ? AIOwner->GetPawn()
				                         : ContextDataSetter.GetComponent()->GetOwner())
			{
				if (OwnerActor && OwnerActor->IsA(Schema->GetContextActorClass()))
				{
					ContextActor = OwnerActor;
				}
			}
		}
		if (ContextActor == nullptr && bLogErrors)
		{
			UE_VLOG(ContextDataSetter.GetComponent()->GetOwner(), LogStateTree, Error,
			        TEXT("%s: Could not find context actor of type %s. StateTree will not update."),
			        ANSI_TO_TCHAR(__FUNCTION__), *GetNameSafe(Schema->GetContextActorClass()));
		}
	}
	else if (bLogErrors)
	{
		UE_VLOG(ContextDataSetter.GetComponent()->GetOwner(), LogStateTree, Error,
		        TEXT("%s: Expected StateTree asset to contain StateTreeComponentSchema. StateTree will not update."),
		        ANSI_TO_TCHAR(__FUNCTION__));
	}

	const FName ActorName = UE::NeonTask::Private::Name_Actor;
	ContextDataSetter.SetContextDataByName(ActorName, FStateTreeDataView(ContextActor));
}

void UNeonTaskComponentSchema::PostLoad()
{
	Super::PostLoad();

	GetContextActorDataDesc().Struct = ContextActorClass.Get()
		                                   ? ContextActorClass.Get()
		                                   : ANeonTaskContextActor::StaticClass();
}

#if WITH_EDITOR
void UNeonTaskComponentSchema::PostEditChangeChainProperty(struct FPropertyChangedChainEvent& PropertyChangedEvent)
{
	Super::PostEditChangeChainProperty(PropertyChangedEvent);

	FProperty* Property = PropertyChangedEvent.Property;

	if (Property)
	{
		if (Property->GetOwnerClass() == UNeonTaskComponentSchema::StaticClass()
			&& Property->GetFName() == GET_MEMBER_NAME_CHECKED(UNeonTaskComponentSchema, ContextActorClass))
		{
			GetContextActorDataDesc().Struct = ContextActorClass.Get()
				                                   ? ContextActorClass.Get()
				                                   : ANeonTaskContextActor::StaticClass();
		}
	}
}
#endif
