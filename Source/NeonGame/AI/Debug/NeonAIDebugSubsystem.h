#pragma once

#include "NeonAIDebugImGui.h"
#include "NeonAIDebugTypes.h"
#include "NeonAIGameplayDebuggerReplicator.h"
#include "Subsystems/WorldSubsystem.h"
#include "NeonAIDebugSubsystem.generated.h"

class UIndicatorDescriptor;
class AGameModeBase;

UCLASS(config = NeonAI, defaultconfig)
class UNeonAIDebugSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	
	virtual void Deinitialize() override;
	
	virtual void Tick(float DeltaTime) override;
	
	virtual TStatId GetStatId() const override;
	
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;

public:
	void DrawDebugImGui();
	
	void DrawMainImGui();

	void DrawSelectedActor();

	void DrawAllActorsOfClass();

	// Actors panel with left list and right details
	void DrawActorsPanel();

	// Refresh cached actor list for current class
	void RefreshActorList();

	// Draw a single actor row in the left list
	void DrawActorListItem(int32 Index, TWeakObjectPtr<AActor> Actor);

	// Sort actor list based on current sort key
	void SortActorList();

	// Draw right side tabs for a single actor
	void DrawActorRightTabs(AActor* Actor);

	static void HelpMarker(const FString& Desc);

	void SetDebugActor(AActor* Actor);

	void DrawDebugActorData(AActor* Actor);

	void GetAllActorsOfClass(TSubclassOf<AActor> Class, TArray<AActor*>& OutActors) const;

	static UClass* GetDebugActorClass(const FString& ClassName);

	void CollectDSActorDataInfo(AActor* InActor, FString& OutData);

	void SetClientGameplayDebuggerReplicator(ANeonAIGameplayDebuggerReplicator* Replicator);

	void OnReceiveDSActorInfo(const FString& ActorName, const FString& DataInfo, int32 SectionIndex, int32 TotalSections);

protected:
	UNeonDebugImGuiBase* FindOrCreateDebugger(TSubclassOf<AActor> ActorClass);

	void SetSelectedActor(AActor* InActor);

	bool AddDebugIndicatorToActor(AActor* Actor);

	bool RemoveDebugIndicatorFromActor(AActor* Actor);

private:
	void TickSelectActor();

	void BeginSelectActor();

	void EndSelectActor();

	// Helper: set current selection from current view-hit actor
	void SelectFromViewHit();

	void HandlePlayerLogin(AGameModeBase* GameMode, APlayerController* PlayerController);

	void HandlePlayerLogout(AGameModeBase* GameMode, AController* Controller);

protected:
	UPROPERTY(EditAnywhere, config)
	TEnumAsByte<ECollisionChannel> SelectActorChannel = ECC_Pawn;

private:
	// Current selected actor from list/explicit selection
	TWeakObjectPtr<AActor> CachedSelectedActor = nullptr;
	
	TMap<TObjectKey<AActor>, TWeakObjectPtr<UIndicatorDescriptor>> DebugIndicatorMap;

	// Current actor under view picking (raycast result)
	TWeakObjectPtr<AActor> ViewHitActor = nullptr;

	TWeakObjectPtr<AActor> CachedDebugActor = nullptr;
	
	bool bIsSelectingActor = false;
	
	char DebugActorClassName[1024] = "NeonAICharacter";

	// UI state
	bool bShowAllActorsDetails = false;
	char ActorSearchFilter[256] = "";
	int32 SelectedActorIndex = INDEX_NONE;
	float LeftPaneWidth = 260.0f;

	// Cached list of actors for current class
	TArray<TWeakObjectPtr<AActor>> CachedActorsOfClass;

	enum class EActorSortKey : uint8
	{
		Name,
		Distance,
		LocalRole,
		RemoteRole
	};

	EActorSortKey CurrentSortKey = EActorSortKey::Name;
	bool bSortAscending = true;

	// Persisted layout/config
	UPROPERTY(EditAnywhere, config)
	float SavedLeftPaneWidth = 260.0f;

	UPROPERTY(EditAnywhere, config)
	bool SavedShowAllActorsDetails = false;

	UPROPERTY(EditAnywhere, config)
	FString SavedDebugActorClassName = TEXT("NeonAICharacter");

	void LoadLayoutConfig();
	void SaveLayoutConfig();

	// Utility: check if actor name passes filter
	bool PassesFilter(TWeakObjectPtr<AActor> Actor) const;

	UPROPERTY(Transient)
	TArray<FNeonAIDebugActorClassConfig> ActorClassDebuggerArray;

	UPROPERTY(Transient)
	TMap<TSubclassOf<UNeonDebugImGuiBase>, TObjectPtr<UNeonDebugImGuiBase>> DebuggerMap;

	UPROPERTY(Transient)
	TArray<TObjectPtr<ANeonAIGameplayDebuggerReplicator>> GameplayDebuggerReplicators;

	UPROPERTY(Transient)
	TObjectPtr<ANeonAIGameplayDebuggerReplicator> ClientGameplayDebuggerReplicator = nullptr;

	UPROPERTY(Transient)
	FString CachedDsDebugActorName = TEXT("");

	TArray<TArray<FString>> DsActorInfo;
	TArray<FString> ReceivedRawBuffer;

};
