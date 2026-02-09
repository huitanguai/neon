#pragma once

#include "CoreMinimal.h"
#include "Engine/CompositeDataTable.h"
#include "NeonAIBasePOIActor.h"
#include "AI/Spawn/NeonAISpawnDefines.h"
#include "Tools/NeonBlueprintFunctionLibrary.h"
#include "NeonAIProcessPOIActor.generated.h"

class ANeonAISpawnPoint;
class ANeonAISpawnArea;
class ANeonAISpawnTroop;
class INeonAISpawnFeedInterface;
class INeonAISpawnableInterface;
class UNeonAISpawnableInterface;
class UNeonAIPOIActorComponent;
class UNeonAIFlexPatrolComponent;


UCLASS(Blueprintable, HideDropdown, DefaultToInstanced, EditInlineNew)
class UNeonAIProcessModifierFunction : public UObject
{
	GENERATED_BODY()
public:
	UFUNCTION(BlueprintCallable, BlueprintImplementableEvent)
	float ReturnModifierFunction(float PlayerCount = 0);
};

USTRUCT(BlueprintType)
struct FNeonAIProcessModifier : public FTableRowBase
{
	GENERATED_BODY()
public:

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TObjectPtr<UNeonAIProcessModifierFunction> Modifier;
};



UCLASS(Blueprintable, Abstract, MinimalAPI, config = NeonAI, defaultconfig)
class UNeonAIProcessPOI : public UPrimaryDataAsset
{
	GENERATED_BODY()

#if WITH_EDITORONLY_DATA
private:
	FDelegateHandle DelegateHandle;

#endif //WITH_EDITORONLY_DATA

public:
	UNeonAIProcessPOI();
	~UNeonAIProcessPOI() override;

private:


public:
	UFUNCTION(BlueprintCallable, Category = "Spawn")
	virtual UNeonAIProcessPOI* GetDuplicated(UObject* Outer);

	virtual void PostLoad() override;

	//UFUNCTION(BlueprintImplementableEvent)
	//float ReturnModifierFunction(int32 Index = 0, int32 Modifier = 0);

#if WITH_EDITOR

public:

	void OpenAssetCheckAssets(UObject* OpenObject);

	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "Spawn"/*, meta = (WorldContext = "WorldContextObject")*/)
	void K2_CheckAssets();

	void CheckAssets();

	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;


#endif //WITH_EDITOR
};

UCLASS(BlueprintType, ClassGroup = AI, config = NeonAI)
class NEONGAME_API ANeonAIProcessPOIActor : public ANeonAIBasePOIActor
{
	GENERATED_BODY()

public:

	UPROPERTY(Transient, BlueprintReadWrite)
	mutable TArray<TScriptInterface<UNeonAISpawnableInterface>> AllSpawnables;
	

private:

	UPROPERTY(Transient)
	FGameplayTagContainer AllReferenceSpawnableTags;

#if WITH_EDITORONLY_DATA

	UPROPERTY(Transient)
	mutable TArray<TWeakObjectPtr<AActor>> CurrentSpawnables;

#endif // WITH_EDITORONLY_DATA

	//int32 TotalCapacityNow;
	//float DelayTimeNow;
	
	friend class ANeonAISpawnPoint;
	friend class ANeonAISpawnArea;
	friend class ANeonAISpawnTroop;
public:	
	// Sets default values for this actor's properties
	ANeonAIProcessPOIActor();

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

	virtual void PostLoad() override;

public:
	// Called every frame
	virtual void Tick(float DeltaTime) override;

	//UFUNCTION(BlueprintCallable, Category = "Spawn", meta = (WorldContext = "WorldContextObject"))
	virtual bool IsActive_Implementation() const override;

	//UFUNCTION(BlueprintCallable, Category = "Spawn", meta = (WorldContext = "WorldContextObject"))
	virtual void SetActive_Implementation(bool bActive) override;

	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "Spawn")
	void SetFlowActive(const FName& FlowName, bool bNewActive);

	//UFUNCTION(BlueprintCallable, Category = "Spawn")
	void CommonSpawnFeedDoUpdateFeedingCapacity(const TArray<AActor*>& Spawnables);

	UFUNCTION(BlueprintCallable, Category = "Spawn")
	void CommonSpawnFeedDoUpdateFeedingCapacity(AActor* LocalSpawnableValue);
	//UFUNCTION(BlueprintImplementableEvent)
	//void GetModifierFunction(int32 Index);
protected:
	//UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "Spawn")
	//void SetActiveInternal(bool bActive);

private:

	//不应该把玩家数量缓存起来, 每次获取的时候都要重新计算
	int32 GetModifierPlayerCount(const TArray<TObjectPtr<AActor>>& CurrentSpawnables, float SpawnWithPlayDistance);

	UFUNCTION(BlueprintCallable, Category = "Spawn")
	int32 K2_GetModifierPlayerCount(const TArray<AActor*>& InCurrentSpawnables, float SpawnWithPlayDistance);
	
	//TMap<TObjectPtr<ACharacter>, TTuple<const FNeonAIProcessEntryTableRow*, const FNeonAIProcessMonsterGroupTableRow*, int32>> DeadTotalCapacity;
	//bool TestUpdateTotalCapacity(const FNeonAIProcessEntryTableRow& LocalEntry, const FNeonAIProcessMonsterGroupTableRow& LocalMonsterGroup, const FNeonAIProcessMonster& LocalMonster, bool bUpdateValue);

	//UFUNCTION()
	//void OnSpawnedAIDeadUpdateTotalCapacity(ACharacter* Character);

	//UFUNCTION()
	//virtual void OnAICharacterDestroy(AActor* DestroyedActor);

	//#if WITH_EDITORONLY_DATA

	UFUNCTION(BlueprintCallable, CallInEditor, Category = "EditorSpawn")
	virtual void SelectReferenceActors();

	//#endif // WITH_EDITORONLY_DATA

private:

	friend class UNeonAIProcessPOI;

	//+++ 重置有关操作
	////--- 重置有关操作


	////

public:
	virtual void OnCallDealTrackableRequestSupport(UNeonAIPOIActorComponent* POIActorComponent) override;

#if WITH_EDITOR

public:
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, CallInEditor, Category = "Spawn"/*, meta = (WorldContext = "WorldContextObject")*/)
	FGameplayTagContainer K2_CheckAssets(bool IsPostLoad);

	virtual void CheckAssets(bool IsPostLoad = false);

	virtual void OnConstruction(const FTransform& Transform) override;

	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;

	virtual void PushSelectionToProxies() override;

	virtual void DrawReferenceActorsDebugLine();

#endif //WITH_EDITOR

};
