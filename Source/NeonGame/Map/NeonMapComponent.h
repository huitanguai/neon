#pragma once

#include "CoreMinimal.h"
#include "NeonMapDataStruct.h"
#include "Components/GameStateComponent.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Net/UnrealNetwork.h"
#include "RHITypes.h"
#include "Containers/RingBuffer.h"
#include "NeonMapComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnMapActorBeScanned, FGuid, ActorGuid);

UCLASS(Blueprintable)
class NEONGAME_API UNeonMapComponent : public UGameStateComponent
{
	GENERATED_BODY()
public:
	static constexpr int32 UpdateCellCountOnce = 128;
	static constexpr float ExploreTime = 0.5f; //过渡时间
	
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly)
	int32 FogLayerResolution;

	UNeonMapComponent(const FObjectInitializer& ObjectInitializer);

	virtual void GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const override;

	UFUNCTION(BlueprintCallable)
	TMap<FGuid, FNeonMapTaskSubjectData> GetMapTaskSubjectDatas();
	
	UFUNCTION(BlueprintCallable)
	ENeonMapSubjectState GetMapTaskSubjectStateByGuid(FGuid TaskGuid);

	UFUNCTION(BlueprintCallable,BlueprintImplementableEvent)
	void PerformScanFromScanner(const AActor* Scanner);
	
	UPROPERTY(BlueprintAssignable)
	FOnMapActorBeScanned OnActorBeScannedDelegete;
	
	UFUNCTION(BlueprintCallable)
	void MarkTaskSubjectDataDirtyInternal(const int32& Index);

	UFUNCTION(BlueprintCallable)
	void MarkTaskSubjectArrayDirtyInternal();
	
	UFUNCTION(BlueprintCallable)
	void MarkExploredCellDirtyInternal(const int32& Index);

	UFUNCTION(BlueprintCallable)
	void MarkTaskExploredCellArrayDirtyInternal();

	UPROPERTY(Transient,Replicated,BlueprintReadWrite)
	FNeonMapTaskSubjectDataList TaskSubjectDatas;
	
	UPROPERTY(Transient,Replicated,BlueprintReadWrite)
	FNeonMapExploredCellList ExploredCells;
	
	UPROPERTY(Transient, BlueprintReadOnly)
	TObjectPtr<UTexture2D> SourceTexture;
	
	UFUNCTION(BlueprintCallable)
	virtual void UpdateLayer(float DeltaSeconds);
	
	UFUNCTION(BlueprintImplementableEvent)
	void UpdateAgents(float DeltaSeconds);
	
	UFUNCTION(BlueprintCallable)
	void DrawVisionCircle(const FVector2D & Center, int32 Radius);
	
	UFUNCTION(BlueprintCallable)
	bool IsGridExplored(int32 CellIndex);
	
	void SetGridExplored(int32 CellIndex);
protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	
	void UpdateBuffers(float DeltaSeconds);
	
private:	
	virtual void InitInternalBuffers();
	virtual void CleanupInternalBuffers();
	
	void Plot4Points(const FVector2D & Center, int32 X, int32 Y);
	void DrawHorizontalLine(int32 x0, int32 y0, int32 x1);
	void UpdateTextureFromBuffer(UTexture2D* DestinationTexture, uint8* SrcBuffer, int32 SrcBufferLength, FUpdateTextureRegion2D& UpdateTextureRegion);
	
	TRingBuffer<int32> UpdatedIndexes;
	TRingBuffer<int32> NewExploredCells;
	
	// int UpdateGridCount;
	int32 SourceBufferLength;
	uint8* SourceBuffer;
	FUpdateTextureRegion2D SourceUpdateRegion;
};
