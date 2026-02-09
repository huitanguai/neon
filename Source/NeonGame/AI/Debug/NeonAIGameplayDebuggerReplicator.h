#pragma once

#include "GameFramework/Actor.h"
#include "NeonAIGameplayDebuggerReplicator.generated.h"

UCLASS(NotBlueprintable, NotBlueprintType, NotPlaceable, NotEditInlineNew, HideDropdown, Transient)
class ANeonAIGameplayDebuggerReplicator : public AActor
{
	GENERATED_BODY()

	ANeonAIGameplayDebuggerReplicator();

protected:
	virtual void BeginPlay() override;

	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	virtual void TickActor(float DeltaTime, enum ELevelTick TickType, FActorTickFunction& ThisTickFunction) override;
	
	virtual UNetConnection* GetNetConnection() const override;

	virtual bool IsNetRelevantFor(const AActor* RealViewer, const AActor* ViewTarget, const FVector& SrcLocation) const override;

	virtual void GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const override;
	
public:
	UFUNCTION(Server, Reliable, WithValidation, meta = (CallInEditor = true), BlueprintCallable)
	void ServerSetDebugActor(AActor* InActor);

	virtual void SetDebugActor(AActor* InActor);

	void SetReplicatorOwner(APlayerController* InPlayerController);

	APlayerController* GetReplicatorOwner() const;

	virtual void CollectCategoryData(float DeltaTime, bool bForce = false);

protected:
	UFUNCTION(Client, Unreliable)
	void ClientDataPackPacket(const FString& ActorName, const FString& DSDataInfo, int32 SectionIndex, int32 TotalSectionNum);

	TArray<FString> SplitStringByLength(const FString& InputString, int32 Length);
	
	UFUNCTION()
	virtual void OnRep_OwnerPC();

	UFUNCTION()
	virtual void OnRep_DebugActor();

	UPROPERTY(Replicated, ReplicatedUsing = OnRep_OwnerPC)
	TObjectPtr<APlayerController> OwnerPC;

	UPROPERTY(Replicated, ReplicatedUsing = OnRep_DebugActor)
	TObjectPtr<AActor> DebugActor;

	uint8 bIsLocal : 1 = false;

	float NextCollectTime = 0.f;

	float CollectDataInterval = 0.2f;
};
