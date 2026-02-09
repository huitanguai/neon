#pragma once

#include "StateTreeSchema.h"
#include "StateTreeTypes.h"
#include "AI/Character/NeonAICharacter.h"
#include "Templates/SubclassOf.h"
#include "NeonAIStateManageSchema.generated.h"

class UStateTree;
struct FStateTreeExecutionContext;
class UNeonAIStateManageComponent;

UENUM()
enum class ENeonAIStateManageSchemaScheduledTickPolicy : uint8
{
	Default,
	Allowed,
	Denied,
};

UCLASS()
class UNeonAIStateManageSchema : public UStateTreeSchema
{
	GENERATED_BODY()

public:
	UNeonAIStateManageSchema();

	UClass* GetContextActorClass() const { return ContextActorClass; }

	static bool SetContextRequirements(UNeonAIStateManageComponent& StateManageComponent, FStateTreeExecutionContext& Context, bool bLogErrors = false);
	static bool CollectExternalData(const FStateTreeExecutionContext& Context, const UStateTree* StateTree, TArrayView<const FStateTreeExternalDataDesc> Descs, TArrayView<FStateTreeDataView> OutDataViews);

protected:
	virtual bool IsStructAllowed(const UScriptStruct* InScriptStruct) const override;
	virtual bool IsClassAllowed(const UClass* InScriptStruct) const override;
	virtual bool IsExternalItemAllowed(const UStruct& InStruct) const override;
	virtual bool IsScheduledTickAllowed() const override;

	/** Helper class to set the context data on the ExecutionContext */
	struct FContextDataSetter
	{
	public:
		FContextDataSetter(TNotNull<const UNeonAIStateManageComponent*> InStateManageComponent, FStateTreeExecutionContext& Context);

		TNotNull<const UNeonAIStateManageComponent*> GetComponent() const
		{
			return StateManageComponent;
		}
		TNotNull<const UStateTree*> GetStateTree() const;
		TNotNull<const UNeonAIStateManageSchema*> GetSchema() const;

		bool SetContextDataByName(FName Name, FStateTreeDataView DataView);

	private:
		TNotNull<const UNeonAIStateManageComponent*> StateManageComponent;
		FStateTreeExecutionContext& ExecutionContext;
	};

	virtual void SetContextData(FContextDataSetter& ContextDataSetter, bool bLogErrors) const;

	virtual TConstArrayView<FStateTreeExternalDataDesc> GetContextDataDescs() const override;

	virtual void PostLoad() override;

#if WITH_EDITOR
	virtual void PostEditChangeChainProperty(FPropertyChangedChainEvent& PropertyChangedEvent) override;
#endif // WITH_EDITOR

	const FStateTreeExternalDataDesc& GetContextActorDataDesc() const { return ContextDataDescs[0]; }
	FStateTreeExternalDataDesc& GetContextActorDataDesc() { return ContextDataDescs[0]; }
	
	UPROPERTY(EditAnywhere, Category="Defaults", NoClear)
	TSubclassOf<AActor> ContextActorClass = ANeonAICharacter::StaticClass();

	UPROPERTY(EditAnywhere, Category="Defaults")
	ENeonAIStateManageSchemaScheduledTickPolicy ScheduledTickPolicy = ENeonAIStateManageSchemaScheduledTickPolicy::Default;
	
	UPROPERTY()
	TArray<FStateTreeExternalDataDesc> ContextDataDescs;
};
