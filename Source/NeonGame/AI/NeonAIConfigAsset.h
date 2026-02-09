#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "GameplayTagsManager.h"
#include "Engine/DataAsset.h"
#include "Engine/DataTable.h"
#include "Condition/NeonAIInjuredCondition.h"
#include "NeonAIConfigAsset.generated.h"

class UNeonAIPawnData;
class UAnimMontage;
class UHitReactionDataAsset;
class ANeonAICharacter;
class AAIController;
class UNeonAIConfigAsset;

UCLASS(Abstract, EditInlineNew)
class NEONGAME_API UNeonAIPrimaryDataAsset : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	virtual FPrimaryAssetId GetPrimaryAssetId() const override
	{
		return FPrimaryAssetId("NeonAIPrimaryDataAsset", GetFName());
	}

	virtual void ApplyConfig(AActor* InActor) PURE_VIRTUAL(UNeonAIPrimaryDataAsset::ApplyConfig, return;);
};

USTRUCT(BlueprintType)
struct NEONGAME_API FNeonAIPrimaryDataAssetWrapper
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (ShowInnerProperties))
	TObjectPtr<UNeonAIPrimaryDataAsset> ConfigDataAsset;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	uint8 bEnable : 1 = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName Description = TEXT("Null Data Asset");

	FORCEINLINE bool operator==(const FNeonAIPrimaryDataAssetWrapper& Rhs) const
	{
		return ConfigDataAsset == Rhs.ConfigDataAsset && bEnable == Rhs.bEnable;
	}
};

// 同步给客户端的子配置集合（基底+覆盖）
USTRUCT()
struct NEONGAME_API FNeonAIConfigSyncData
{
	GENERATED_BODY()

	// 基底子配置列表（服务器已展开父链）
	UPROPERTY()
	TArray<TObjectPtr<UNeonAIPrimaryDataAsset>> ConfigDataAssets;

	// 覆盖子配置列表（在基底之后应用）
	UPROPERTY()
	TArray<TObjectPtr<UNeonAIPrimaryDataAsset>> OverrideConfigDataAssets;

	// 调试/查表辅助
	UPROPERTY()
	FGameplayTag SyncedAITag;

	UPROPERTY()
	int32 SyncedTypeID = 0;

	void Reset()
	{
		ConfigDataAssets.Reset();
		OverrideConfigDataAssets.Reset();
		SyncedAITag = FGameplayTag();
		SyncedTypeID = 0;
	}
};

USTRUCT(BlueprintType)
struct NEONGAME_API FNeonAIConfig
{
	GENERATED_BODY()

	friend class UNeonAIConfigAsset;
	
public:
	const UNeonAIConfigAsset* GetParentAsset() const { return Parent; }
	
	void SetParentAsset(const UNeonAIConfigAsset& InParent) { Parent = &InParent; }
	
	void SetOwner(UObject& InOwner) { ConfigOwner = &InOwner; }
	
	UObject* GetOwner() const { return ConfigOwner; }
	
	void GetCombinedConfigs(TArray<UNeonAIPrimaryDataAsset*>& OutCombinedConfigs) const;

	FORCEINLINE bool operator==(const FNeonAIConfig& Rhs) const
	{
		return Parent == Rhs.Parent && ConfigDataAssets == Rhs.ConfigDataAssets;
	}
	
	bool ContainsConfigDataAsset(const TSubclassOf<UNeonAIPrimaryDataAsset>& ConfigClass) const;

	UNeonAIPrimaryDataAsset* GetPrimaryDataAssetByClass(const TSubclassOf<UNeonAIPrimaryDataAsset>& InPrimaryDataAssetClass) const;

	bool AddConfigDataAsset(const TObjectPtr<UNeonAIPrimaryDataAsset> ConfigAsset, bool bEnable = true, bool bCanOverride = true);

	FString GetDebugString() const;
	
#if WITH_EDITORONLY_DATA
	UPROPERTY(VisibleAnywhere, Category="Config Data Asset")
	FString Description;
#endif

protected:
	// UPROPERTY(EditAnywhere, Category="Config Data Asset")
	// TArray<TObjectPtr<UNeonAIPrimaryDataAsset>> ConfigDataAssets;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta=(TitleProperty = "{Description} - Active({bEnable})"))
	TArray<FNeonAIPrimaryDataAssetWrapper> ConfigDataAssets;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Config Data Asset")
	uint8 bEnableParentConfig : 1 = false;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Parent Config Data Asset", meta = (EditCondition = "bEnableParentConfig", EditConditionHides))
	TObjectPtr<const UNeonAIConfigAsset> Parent = nullptr;
	
	UPROPERTY(transient, BlueprintReadWrite, NotReplicated)
	TObjectPtr<UObject> ConfigOwner = nullptr;

private:
	void GetCombinedConfigsInternal(TArray<UNeonAIPrimaryDataAsset*>& OutCombinedConfigs, TArray<const UObject*>& Visited) const;

	UNeonAIPrimaryDataAsset* FindPrimaryDataAssetByClass(const TSubclassOf<UNeonAIPrimaryDataAsset>& InPrimaryDataAssetClass, TArray<const UObject*>& Visited) const;

	uint8 bAICharacterConfig : 1 = true;
};

UCLASS(AutoCollapseCategories=("AI Config|Controller"), AutoExpandCategories=("AI Config|Character"))
class NEONGAME_API UNeonAIConfigAsset : public UDataAsset
{
	GENERATED_BODY()

public:
	UNeonAIConfigAsset();
	
	virtual void PostLoad() override;
	
	const FNeonAIConfig& GetConfig() const { return Config; }

	FNeonAIConfig& GetMutableConfig() { return Config; }

	const TSubclassOf<ANeonAICharacter>& GetCharacterClass() const { return CharacterClass; }

#if WITH_EDITOR
	UFUNCTION(CallInEditor, Category = "AI Config")
	void ValidateAIConfig();

	virtual void PostEditChangeProperty(struct FPropertyChangedEvent& PropertyChangedEvent) override;
#endif

	UPROPERTY(Category = "AI Config|Controller", EditAnywhere, BlueprintReadWrite)
	TSubclassOf<AAIController> ControllerClass = nullptr;

	UPROPERTY(Category = "AI Config|Controller", EditAnywhere, BlueprintReadWrite)
	FNeonAIConfig ControllerConfig;
	
	UPROPERTY(Category = "AI Config|Character", EditAnywhere, BlueprintReadWrite)
	TSubclassOf<ANeonAICharacter> CharacterClass = nullptr;
	
	UPROPERTY(Category = "AI Config|Character", EditAnywhere, BlueprintReadWrite, DisplayName="CharacterConfig")
	FNeonAIConfig Config;

	// 目前不支持动态修改配置项，只支持初始化时加载配置
	UPROPERTY(Category = "AI Config|Character", EditAnywhere, meta = (ShowInnerProperties))
	TObjectPtr<UHitReactionDataAsset> HitReactionConfig;
};

// Deprecated, 保留为了兼容旧版配置项
USTRUCT(BlueprintType)
struct NEONGAME_API FNeonAIGameplayConfigTableRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName Description;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FGameplayTag MonsterTag;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn", meta = (ShowInnerProperties))
	TObjectPtr<UNeonAIConfigAsset> AIConfigAsset;
};
