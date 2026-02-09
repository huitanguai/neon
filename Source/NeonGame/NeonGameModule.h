#pragma once

#include "Modules/ModuleManager.h"
#include "Delegates/Delegate.h"
#include "Containers/Map.h"
#include "UObject/SoftObjectPath.h"
#include "UObject/WeakObjectPtr.h"

struct FAssetData;
class UDataTable;

/**
 * FNeonGameModule
 */
class FNeonGameModule : public FDefaultGameModuleImpl
{
public:
	virtual void StartupModule() override;
	virtual void ShutdownModule() override;

private:
	void RegisterNeonTagTables();
	bool RebuildTagTreeIfNeeded();
	bool ContainsNeonGameplayTagTable() const;
	bool IsNeonGameplayTagTable(const class UDataTable* DataTable) const;
	void AppendNeonTagTables(class UGameplayTagsManager& TagsManager);

#if WITH_EDITOR
#if WITH_EDITORONLY_DATA
	void BindTagTableChangeDelegate(class UDataTable* DataTable);
	void OnTagTableModified(const UDataTable* InDataTable);
	void ClearTagTableChangeDelegates();
	struct FTagTableSignature
	{
		uint32 Hash = 0;
		int32 Count = 0;
	};

	FTagTableSignature BuildTagTableSignature(const UDataTable* DataTable) const;
	
	struct FTagTableChangeBinding
	{
		TWeakObjectPtr<UDataTable> DataTable;
		FDelegateHandle DelegateHandle;
	};
#endif
#endif

	FDelegateHandle LastChanceHandle;
#if WITH_EDITOR
	FDelegateHandle AssetUpdatedHandle;
	FDelegateHandle AssetAddedHandle;
#if WITH_EDITORONLY_DATA
	TMap<FSoftObjectPath, FTagTableChangeBinding> TagTableChangeBindings;
	TMap<FSoftObjectPath, FTagTableSignature> TagTableSignatures;
#endif
#endif
};
