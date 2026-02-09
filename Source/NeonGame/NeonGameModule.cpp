// Copyright Epic Games, Inc. All Rights Reserved.

#include "NeonGameModule.h"

#include "GameplayDebugger/NeonGameplayDebugger.h"
#include "GameplayTagsManager.h"
#include "GameplayTagsModule.h"
#include "GameplayTagsSettings.h"
#include "AI/NeonAISettings.h"
#include "Engine/DataTable.h"
#include "UObject/Package.h"

#if WITH_EDITOR
#include "AssetRegistry/AssetData.h"
#include "AssetRegistry/AssetRegistryModule.h"
#endif

void FNeonGameModule::StartupModule()
{
#if WITH_GAMEPLAY_DEBUGGER
	FNeonGameplayDebugger::InitializeGameplayDebugger();
#endif

	IGameplayTagsModule::Get(); // ensure module is loaded
	LastChanceHandle = UGameplayTagsManager::OnLastChanceToAddNativeTags().AddRaw(this, &FNeonGameModule::RegisterNeonTagTables);
}

void FNeonGameModule::ShutdownModule()
{
#if WITH_GAMEPLAY_DEBUGGER
	FNeonGameplayDebugger::ShutdownGameplayDebugger();
#endif

	if (LastChanceHandle.IsValid())
	{
		UGameplayTagsManager::OnLastChanceToAddNativeTags().Remove(LastChanceHandle);
		LastChanceHandle.Reset();
	}

#if WITH_EDITOR
	#if WITH_EDITORONLY_DATA
	ClearTagTableChangeDelegates();
	#endif
#endif
}

IMPLEMENT_PRIMARY_GAME_MODULE(FNeonGameModule, NeonGame, "NeonGame");

void FNeonGameModule::RegisterNeonTagTables()
{
	if (!ContainsNeonGameplayTagTable())
	{
		return;
	}

	UGameplayTagsManager& TagsManager = UGameplayTagsManager::Get();
	AppendNeonTagTables(TagsManager);
}

bool FNeonGameModule::RebuildTagTreeIfNeeded()
{
	if (!ContainsNeonGameplayTagTable())
	{
		return false;
	}

	UGameplayTagsManager& TagsManager = UGameplayTagsManager::Get();
	TagsManager.DestroyGameplayTagTree();
	TagsManager.LoadGameplayTagTables(false);
	TagsManager.ConstructGameplayTagTree();
	AppendNeonTagTables(TagsManager);
	return true;
}

#if WITH_EDITOR
#if WITH_EDITORONLY_DATA
FNeonGameModule::FTagTableSignature FNeonGameModule::BuildTagTableSignature(const UDataTable* DataTable) const
{
	FTagTableSignature Signature;
	if (!DataTable)
	{
		return Signature;
	}

	const UScriptStruct* RowStruct = DataTable->GetRowStruct();
	if (!RowStruct || !RowStruct->IsChildOf(FGameplayTagTableRow::StaticStruct()))
	{
		return Signature;
	}

	TArray<FName> TagNames;
	TagNames.Reserve(DataTable->GetRowMap().Num());

	for (const TPair<FName, uint8*>& RowPair : DataTable->GetRowMap())
	{
		const FGameplayTagTableRow* TagRow = reinterpret_cast<const FGameplayTagTableRow*>(RowPair.Value);
		if (TagRow)
		{
			TagNames.Add(TagRow->Tag);
		}
	}

	TagNames.Sort([](const FName& A, const FName& B)
	{
		return A.LexicalLess(B);
	});

	uint32 Hash = 0;
	for (const FName& TagName : TagNames)
	{
		Hash = HashCombine(Hash, GetTypeHash(TagName));
	}

	Signature.Hash = Hash;
	Signature.Count = TagNames.Num();
	return Signature;
}

void FNeonGameModule::BindTagTableChangeDelegate(UDataTable* DataTable)
{
	if (!DataTable)
	{
		return;
	}

	const FSoftObjectPath TablePath(DataTable);
	if (!TablePath.IsValid())
	{
		return;
	}

	if (const FTagTableChangeBinding* ExistingBinding = TagTableChangeBindings.Find(TablePath))
	{
		if (ExistingBinding->DataTable.IsValid())
		{
			return;
		}

		TagTableChangeBindings.Remove(TablePath);
	}

	FTagTableChangeBinding& Binding = TagTableChangeBindings.Add(TablePath);
	Binding.DataTable = DataTable;
	Binding.DelegateHandle = DataTable->OnDataTableChanged().AddLambda([this, WeakTable = TWeakObjectPtr<UDataTable>(DataTable)]()
	{
		OnTagTableModified(WeakTable.Get());
	});
	TagTableSignatures.Add(TablePath, BuildTagTableSignature(DataTable));
}

void FNeonGameModule::OnTagTableModified(const UDataTable* InDataTable)
{
	const UNeonAISettings* Settings = GetDefault<UNeonAISettings>();
	if (!Settings || !InDataTable)
	{
		return;
	}

	if (!IsNeonGameplayTagTable(InDataTable))
	{
		return;
	}

	const FSoftObjectPath TablePath(InDataTable);
	if (!TagTableChangeBindings.Contains(TablePath))
	{
		return;
	}

	const FTagTableSignature NewSignature = BuildTagTableSignature(InDataTable);
	FTagTableSignature* CachedSignature = TagTableSignatures.Find(TablePath);
	const bool bSignatureChanged = !CachedSignature
		|| CachedSignature->Hash != NewSignature.Hash
		|| CachedSignature->Count != NewSignature.Count;

	if (CachedSignature)
	{
		*CachedSignature = NewSignature;
	}
	else
	{
		TagTableSignatures.Add(TablePath, NewSignature);
	}

	if (bSignatureChanged)
	{
		RebuildTagTreeIfNeeded();
	}
}

void FNeonGameModule::ClearTagTableChangeDelegates()
{
	for (auto& Pair : TagTableChangeBindings)
	{
		if (Pair.Value.DataTable.IsValid())
		{
			Pair.Value.DataTable->OnDataTableChanged().Remove(Pair.Value.DelegateHandle);
		}
	}

	TagTableChangeBindings.Empty();
	TagTableSignatures.Empty();
}
#endif
#endif

bool FNeonGameModule::IsNeonGameplayTagTable(const UDataTable* DataTable) const
{
	if (!DataTable)
	{
		return false;
	}

	const UScriptStruct* RowStruct = DataTable->GetRowStruct();
	if (!RowStruct || !RowStruct->IsChildOf(FGameplayTagTableRow::StaticStruct()))
	{
		return false;
	}

	const UPackage* Package = RowStruct->GetOutermost();
	return Package && Package->GetName().StartsWith(TEXT("/Script/NeonGame"));
}

void FNeonGameModule::AppendNeonTagTables(UGameplayTagsManager& TagsManager)
{
	TArray<FSoftObjectPath> GameplayTagTables;
	
	if (const UNeonAISettings* Settings = GetDefault<UNeonAISettings>())
	{
		GameplayTagTables.Append(Settings->GameplayTagTables);
	}

	if (GameplayTagTables.IsEmpty())
	{
		return;
	}

	for (const FSoftObjectPath& TablePath : GameplayTagTables)
	{
		if (!TablePath.IsValid())
		{
			continue;
		}

		const UDataTable* DataTable = Cast<UDataTable>(TablePath.ResolveObject());
		if (!DataTable)
		{
			DataTable = Cast<UDataTable>(TablePath.TryLoad());
		}

		if (!IsNeonGameplayTagTable(DataTable))
		{
			continue;
		}

		UDataTable* MutableTable = const_cast<UDataTable*>(DataTable);
#if WITH_EDITOR && WITH_EDITORONLY_DATA
		BindTagTableChangeDelegate(MutableTable);
#endif
		TagsManager.AddTransientTagDataTable(MutableTable);
	}
}

bool FNeonGameModule::ContainsNeonGameplayTagTable() const
{
	TArray<FSoftObjectPath> GameplayTagTables;
    	
	if (const UNeonAISettings* Settings = GetDefault<UNeonAISettings>())
	{
		GameplayTagTables.Append(Settings->GameplayTagTables);
	}

	for (const FSoftObjectPath& TablePath : GameplayTagTables)
	{
		if (!TablePath.IsValid())
		{
			continue;
		}

		const UDataTable* DataTable = Cast<UDataTable>(TablePath.ResolveObject());
		if (!DataTable)
		{
			DataTable = Cast<UDataTable>(TablePath.TryLoad());
		}

		if (IsNeonGameplayTagTable(DataTable))
		{
			return true;
		}
	}

	return false;
}
