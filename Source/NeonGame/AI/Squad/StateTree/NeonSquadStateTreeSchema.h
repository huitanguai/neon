#pragma once

#include "StateTreeSchema.h"
#include "StateTreeTypes.h"
#include "Templates/SubclassOf.h"
#include "NeonSquadStateTreeSchema.generated.h"

class UStateTree;
struct FStateTreeExecutionContext;
class UNeonSquadController;

UCLASS()
class UNeonSquadStateTreeSchema : public UStateTreeSchema
{
	GENERATED_BODY()

public:
	UNeonSquadStateTreeSchema();

	static bool SetContextRequirements(UObject& Owner, FStateTreeExecutionContext& Context, bool bLogErrors = false);
	static bool CollectExternalData(const FStateTreeExecutionContext& Context, const UStateTree* StateTree, TArrayView<const FStateTreeExternalDataDesc> Descs, TArrayView<FStateTreeDataView> OutDataViews);

protected:
	virtual bool IsStructAllowed(const UScriptStruct* InScriptStruct) const override;
	virtual bool IsClassAllowed(const UClass* InScriptStruct) const override;
	virtual bool IsExternalItemAllowed(const UStruct& InStruct) const override;

	struct FContextDataSetter
	{
	public:
		FContextDataSetter(TNotNull<UObject*> InOwner, FStateTreeExecutionContext& Context);

		TNotNull<UObject*> GetOwner() const { return Owner; }
		TNotNull<const UStateTree*> GetStateTree() const;
		TNotNull<const UNeonSquadStateTreeSchema*> GetSchema() const;
		bool SetContextDataByName(FName Name, FStateTreeDataView DataView);

	private:
		TNotNull<UObject*> Owner;
		FStateTreeExecutionContext& ExecutionContext;
	};

	virtual void SetContextData(FContextDataSetter& ContextDataSetter, bool bLogErrors) const;
	virtual TConstArrayView<FStateTreeExternalDataDesc> GetContextDataDescs() const override;

	virtual void PostLoad() override;

#if WITH_EDITOR
	virtual void PostEditChangeChainProperty(FPropertyChangedChainEvent& PropertyChangedEvent) override;
#endif

	const FStateTreeExternalDataDesc& GetContextDataDesc() const { return ContextDataDescs[0]; }
	FStateTreeExternalDataDesc& GetContextDataDesc() { return ContextDataDescs[0]; }

	UPROPERTY(EditAnywhere, Category = "Defaults", NoClear)
	TSubclassOf<UObject> ContextObjectClass = nullptr;

	UPROPERTY()
	TArray<FStateTreeExternalDataDesc> ContextDataDescs;
};
