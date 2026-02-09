#pragma once

#include "AI/Data/NeonAICharacterConfigDataTable.h"
#include "AI/Data/NeonAIDifficultyConfigDataTable.h"
#include "AI/Data/DataTable/NeonAILevelConfigDataTable.h"
#include "AI/NeonAICommon.h"
#include "AI/Spawn/NeonAISpawnDefines.h"
#include "AI/StateManage/NeonAIStateDefine.h"
#include "Subsystems/WorldSubsystem.h"
#include "NeonAIManager.generated.h"

struct FNeonAIHatredTargetCandidateInfo;
class UNeonAIHatredTargetFilterBase;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FNeonAIManagerCharacterEvent, ANeonCharacterBase*, Character);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FNeonAIManagerCharacterWithTypeInfoEvent, ANeonCharacterBase*, Character, FGameplayTag, Type, int32, TypeId);

// AI管理系统
UCLASS(Config = NeonAI, DefaultConfig)
class UNeonAIManager : public UTickableWorldSubsystem
{
	GENERATED_BODY()

protected:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	
public:
	static const UNeonAIManager* Get(const UObject* WorldContextObject);
	
	static UNeonAIManager* GetMutable(UObject* WorldContextObject);

#pragma region Config

public:
	// 获取角色配置表行
	UFUNCTION(BlueprintCallable)
	bool GetCharacterConfigTableRow(const FGameplayTag& AssetTag, FNeonAICharacterConfigTableRow& OutConfigRow) const;

	const FNeonAICharacterConfigTableRow* TryGetCharacterConfigTableRow(const FGameplayTag& AssetTag) const;

	UFUNCTION(BlueprintCallable)
	ENeonMonsterSizeType GetMonsterSizeByTag(const FGameplayTag& Tag) const;

	// 获取当前游戏难度配置表行
	UFUNCTION(BlueprintCallable, meta = (WorldContext = "WorldContextObject"))
	bool GetDifficultyConfigTableRow(FNeonAIDifficultyConfigTableRow& OutConfigRow) const;

	// 获取难度配置表行ByName
	UFUNCTION(BlueprintCallable)
	bool GetDifficultyConfigTableRowByName(const FName DifficultyName, FNeonAIDifficultyConfigTableRow& OutConfigRow) const;

	// 获取难度配置表行ByDifficultyLevel
	UFUNCTION(BlueprintCallable)
	bool GetDifficultyConfigTableRowByDifficultyLevel(const EGameDifficultyLevel DifficultyName, FNeonAIDifficultyConfigTableRow& OutConfigRow) const;

	UFUNCTION(BlueprintCallable)
	bool GetLevelConfigTableRow(FNeonAILevelConfigTableRow& OutConfigRow) const;

	UFUNCTION(BlueprintCallable)
	int32 GetDifficultConfigDefaultMonsterLevel() const;

	UFUNCTION(BlueprintCallable)
	const UNeonAIInvasionEventConfigAsset* GetInvasionEventConfigAsset() const { return InvasionEventConfigAsset; }

	UFUNCTION(BlueprintCallable)
	const UNeonAIInitialDeployConfigDataAsset* GetInitialDeployConfigAsset() const { return InitialDeployConfig; }
	
	// 获取初始部署配置表行ByTag
	UFUNCTION(BlueprintCallable)
	bool GetInitialDeployEntryByTag(const FGameplayTag& Tag, FNeonAIInitialDeployEntry& OutConfigRow);

	// 获取行为描述标签
	UFUNCTION(BlueprintCallable)
	FGameplayTag GetBehaviorDescriptionTag(const FNeonAIBehaviorStateDescription& BehaviorDescription) const;

	// 获取行为状态描述
	UFUNCTION(BlueprintCallable)
	FNeonAIBehaviorStateDescription GetBehaviorStateDescription(const FGameplayTag& Tag) const;

protected:
	void InitializeConfigAsset();
	
	void LoadLevelConfigAsset(const FNeonAILevelConfigTableRow& ConfigRow, bool bAsync);
	
	void OnLevelConfigAssetLoaded(FNeonAILevelConfigTableRow ConfigRow);

	// 初始化行为状态描述映射
	void InitializeBehaviorDescriptionMap();
	
protected:
	UPROPERTY(Transient, BlueprintReadOnly)
	TObjectPtr<const UNeonAIInvasionEventConfigAsset> InvasionEventConfigAsset;
	
	UPROPERTY(Transient, BlueprintReadOnly)
	TObjectPtr<const UNeonAIInitialDeployConfigDataAsset> InitialDeployConfig;
	
	UPROPERTY(Transient, BlueprintReadOnly)
	TMap<FGameplayTag, FNeonAIInitialDeployEntry> CachedInitialDeployEntries;

	UPROPERTY(Transient, BlueprintReadOnly)
	TMap<FNeonAIBehaviorStateDescription, FGameplayTag> BehaviorDescriptionMap;

	uint8 bInitialDeployConfigCached : 1 = false;
	
#pragma endregion

#pragma region AI Character Manage

public:
	// 注册AI角色到AI管理器
	bool RegisterToAIManager(ANeonAICharacter* AICharacter);
	// 从AI管理器注销AI角色
	bool UnregisterFromAIManager(ANeonAICharacter* AICharacter);
	// 客户端同步AIHandle后刷新映射（不分配Handle）
	void RefreshHandleMappingFromCharacter(ANeonAICharacter* AICharacter);

	// 获取当前注册到AI管理器的AI角色数量
	UFUNCTION(BlueprintCallable)
	int32 GetRegisteredAICharacterCount() const;

	// 获取角色注册到AI管理器事件
	FNeonAIManagerCharacterEvent& GetCharacterRegisterToManagerEvent() { return OnCharacterRegisterToManager; }
	
	// 获取角色从AI管理器注销事件
	FNeonAIManagerCharacterEvent& GetCharacterUnregisterFromManagerEvent() { return OnCharacterUnregisterFromManager; }

	// 获取角色死亡事件
	FNeonAIManagerCharacterWithTypeInfoEvent& GetCharacterDeadEvent() { return CharacterDeadDelegate; }

protected:
	UFUNCTION()
	void OnCharacterBuffStatusChange(ANeonCharacterBase* BuffReceiver, FBuffStatusNotify Notify);

	UFUNCTION()
	void OnCharacterDead(ACharacter* Character);

	void OnCharacterEnabledStatusChanged(ANeonAICharacter* AICharacter, int32 OldStatus, int32 NewStatus);

	ENeonAIAbnormalState ConvertBuffTypeToAbnormalState(ENeonBuffType BuffType);

protected:
	UPROPERTY(BlueprintAssignable, BlueprintReadWrite)
	FNeonAIManagerCharacterEvent OnCharacterRegisterToManager;
	
	UPROPERTY(BlueprintAssignable, BlueprintReadWrite)
	FNeonAIManagerCharacterEvent OnCharacterUnregisterFromManager;

	UPROPERTY(BlueprintAssignable, BlueprintReadWrite)
	FNeonAIManagerCharacterWithTypeInfoEvent CharacterDeadDelegate;
	
	// AIHandle 管理
	TMap<TObjectKey<ANeonAICharacter>, FNeonAIHandle> AIHandleMap;
	TMap<FNeonAIHandle, TWeakObjectPtr<ANeonAICharacter>> AIHandleToCharacterMap;
	FNeonAIHandleManager AIHandleManager;

	TMap<TObjectKey<ANeonAICharacter>, int32> CachedAICharacterEnabledStatusMap;

#pragma endregion 

#pragma region AI Handle Grid

public:
	struct FNeonAIHandleGridEntry
	{
		FNeonAIHandle Handle;
		ENeonAISpawnType SpawnType = ENeonAISpawnType::Default;
		FVector Location = FVector::ZeroVector;
		float Radius = 0.f;
		FNeonAIHashGrid2D::FCellLocation CellLocation;
	};

	// 将Handle写入/更新到Grid
	void UpsertHandleGridEntry(const FNeonAIHandle& Handle, ENeonAISpawnType SpawnType, const FVector& Location, float Radius);
	// 从Grid移除Handle
	void RemoveHandleGridEntry(const FNeonAIHandle& Handle);
	// 查询Grid内的Handle
	void QueryHandlesInBounds(const FBox& Bounds, TArray<FNeonAIHandle>& OutHandles) const;

protected:
	TMap<FNeonAIHandle, FNeonAIHandleGridEntry> AIHandleGridEntries;
	FNeonAIHashGrid2D AIHandleGrid;

#pragma endregion

#pragma region AI Handle Assign

public:
	FNeonAIHandle AssignHandle(ANeonAICharacter* AICharacter);
	void ReleaseHandle(ANeonAICharacter* AICharacter);
	TWeakObjectPtr<ANeonAICharacter> FindCharacterByHandle(const FNeonAIHandle& Handle) const;
	
	UFUNCTION(BlueprintCallable)
	ANeonAICharacter* FindCharacterByHandle_AS(const FNeonAIHandle& Handle) const;

#pragma endregion

#pragma region Hatred

public:
	// 是否有仇恨目标筛选器
	UFUNCTION(BlueprintCallable, Category="Hatred|Bucket")
	bool HasHatredTargetFilters() const { return !GlobalHatredTargetFilters.IsEmpty(); }
	
	// 检查Actor是否通过仇恨目标筛选
	UFUNCTION(BlueprintCallable, Category="Hatred|Bucket")
	bool IsActorPassHatredTargetFilter(const FNeonAIHatredTargetCandidateInfo& CandidateInfo) const;
	
	UFUNCTION(BlueprintCallable, Category="Hatred|Bucket")
	void AddHatredTargetFilter(UNeonAIHatredTargetFilterBase* Filter);
	
	// 阻塞所有仇恨目标筛选
	UFUNCTION(BlueprintCallable, Category="Hatred|Bucket")
	void BlockAllHatredTargetSelection(float BlockTime = -1.f);

	// 解除所有仇恨目标筛选
	UFUNCTION(BlueprintCallable, Category="Hatred|Bucket")
	void UnblockAllHatredTargetSelection();
	
protected:	
	// 刷新仇恨目标筛选器
	UFUNCTION(BlueprintNativeEvent)
	void TickHatredTargetFilters(const float DeltaTime);
	
private:
	UPROPERTY(Transient)
	TArray<TObjectPtr<UNeonAIHatredTargetFilterBase>> GlobalHatredTargetFilters;
	
#pragma endregion

#pragma region Debug

public:
	void DrawImGui() const;

#pragma endregion 

};
