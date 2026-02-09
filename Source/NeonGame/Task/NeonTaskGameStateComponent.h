#pragma once

#include "CoreMinimal.h"
#include "Components/GameStateComponent.h"
#include "TaskStateTreeType.h"
#include "NeonTaskGameStateComponent.generated.h"

UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class NEONGAME_API UNeonTaskGameStateComponent : public UGameStateComponent
{
	GENERATED_BODY()

public:
	UNeonTaskGameStateComponent();

	virtual void BeginPlay() override;

	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UFUNCTION(BlueprintCallable)
	void MarkTaskDataDirtyInternal(const int32& Index);

	UFUNCTION(BlueprintCallable)
	void MarkTaskArrayDirtyInternal();

	UFUNCTION(BlueprintCallable)
	const TMap<int32, int32>& GetItemMap();

	UFUNCTION(BlueprintImplementableEvent)
	void OnServerDataPostAdd(const TArray<int32>& ChangedIndices, int32 FinalSize);
	UFUNCTION(BlueprintImplementableEvent)
	void OnServerDataPostChange(const TArray<int32>& ChangedIndices, int32 FinalSize);
	UFUNCTION(BlueprintImplementableEvent)
	void OnServerDataPostReplicated();

	// 仅MarkDirty后有效
	UFUNCTION(BlueprintCallable)
	int32 GetItemReplicationID(const int32& Index);

	// 仅MarkDirty后有效
	UFUNCTION(BlueprintCallable)
	int32 GetItemReplicationKey(const int32& Index);

	// 仅MarkDirty后有效
	UFUNCTION(BlueprintCallable)
	int32 GetArrayReplicationKey();

	UPROPERTY(BlueprintReadWrite, Replicated, Transient)
	FTaskServerDataArray ServerData;

	/*UPROPERTY(BlueprintReadWrite, Replicated, Transient)
	FTaskTargetServerDataArray ServerTargetData;*/

	/*UPROPERTY(BlueprintReadWrite, Transient)
	TArray<int32> ServerDataChangeIndices;

	UPROPERTY(BlueprintReadWrite, Transient)
	TArray<int32> ServerTargetDataChangeIndices;*/

	/*uint32 TaskLastDirtyRequestFrame = 0u;
	uint32 TargetLastDirtyRequestFrame = 0u;*/

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

private:
	FDelegateHandle TrySyncServerDataOnEndFrameTimerHandle;
};
