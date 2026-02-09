#pragma once

#include "GameplayTagsManager.h"
#include "AI/NeonAICommon.h"
#include "AI/NeonAIConfigAsset.h"
#include "UObject/WeakObjectPtrTemplates.h"
#include "NeonAICharacterConfigDataTable.generated.h"

class UDataTable;

// 行命名以Tag的形式，例如Monster.MB.Test，行中的Tag一列会自动同步设置为行命名
USTRUCT(BlueprintType, DisplayName = "AI角色配置总表行结构")
struct NEONGAME_API FNeonAICharacterConfigTableRow : public FGameplayTagTableRow
{
	GENERATED_BODY()

	FNeonAICharacterConfigTableRow()
	{
		HatredConfigID.RegistryType = FDataRegistryType(TEXT("AIHatredConfig"));
		PerceptionConfigID.RegistryType = FDataRegistryType(TEXT("AIPerceptionConfig"));
	}
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (DisplayPriority = "0"))
	int32 ID = INDEX_NONE;

	// 正式名称
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FName Name = TEXT("");

	// 配置资产
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ShowInnerProperties))
	TSoftObjectPtr<UNeonAIConfigAsset> AIConfigAsset;

	// 仇恨配置ID
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FDataRegistryId HatredConfigID;

	// 感知配置ID
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FDataRegistryId PerceptionConfigID;
	
	// 图标
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	TSoftObjectPtr<UTexture2D> Icon;

	// 容量
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ClampMin = 0, UIMin = 0))
	int32 Capacity = 1;

	// LyraHealthSet.MaxHealth
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Attributes")
	float MaxHealth = 100.f;

	// LyraCombatSet.BaseDamage
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Attributes")
	float BaseDamage = 10.f;

	// 种族
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	FName Race = NAME_None;

	// 体型，从AIConfigAsset中提取而来，只读，需要在AIConfigAsset中PawnData中修改
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	ENeonMonsterSizeType Size = ENeonMonsterSizeType::Tiny;

	// 体型倍率修正
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Scale", meta = (ClampMin = "0.0", UIMin = "0.0"))
	float ScaleMultiplierMin = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Scale", meta = (ClampMin = "0.0", UIMin = "0.0"))
	float ScaleMultiplierMax = 1.0f;

	// 缓存信息
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	TSoftClassPtr<APawn> PawnClass;

#if WITH_EDITORONLY_DATA
	// 所属数据表，仅用于编辑器校验
	TWeakObjectPtr<const UDataTable> CachedDataTable;
#endif

	virtual void OnPostDataImport(const UDataTable* InDataTable, const FName InRowName, TArray<FString>& OutCollectedImportProblems) override;

	virtual void OnDataTableChanged(const UDataTable* InDataTable, const FName InRowName) override;

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override;
#endif

	void UpdateInfo(const UDataTable* DataTable, FName RowName);

	void UpdateInfoFormConfig();

	FNeonAICharacterConfigTableRow& operator=(FNeonAICharacterConfigTableRow const& Other) = default;
	bool operator==(FNeonAICharacterConfigTableRow const& Other) const = default;
	bool operator!=(FNeonAICharacterConfigTableRow const& Other) const = default;
};
