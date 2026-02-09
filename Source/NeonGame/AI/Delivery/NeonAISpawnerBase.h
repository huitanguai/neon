#pragma once

#include "Engine/DataAsset.h"
#include "Subsystems/WorldSubsystem.h"
#include "NeonAISpawnerBase.generated.h"

UCLASS(Abstract)
class UNeonAISpawnerSubsystemBase : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual TStatId GetStatId() const override;

	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;
};

UCLASS(Abstract, EditInlineNew)
class UNeonAISpawnerFilterBase : public UObject
{
	GENERATED_BODY()

public:
	virtual bool ModifySpawner(const UNeonAISpawnerSubsystemBase* SpawnerSubsystem, int32 ViewerIndex, UNeonAISpawnerBase* Spawner) const PURE_VIRTUAL(, return false;)
};

UCLASS(Abstract, Blueprintable)
class UNeonAISpawnerBase : public UDataAsset
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintImplementableEvent)
	void BP_OnPostLoad();

	UFUNCTION(BlueprintImplementableEvent)
	void BP_Initialize(UNeonAISpawnerSubsystemBase* SpawnerSubsystem);
	virtual void Initialize(UNeonAISpawnerSubsystemBase* SpawnerSubsystem);

	UFUNCTION(BlueprintImplementableEvent)
	void BP_Reset();
	virtual void Reset();
	
	void Tick(const float DeltaTime);
	UFUNCTION(BlueprintImplementableEvent)
	void BP_Tick(const float DeltaTime);
	
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	bool ShouldGenerateLocation() const;
	virtual bool ShouldGenerateLocation_Implementation() const;

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	bool ShouldProcessSpawning() const;
	virtual bool ShouldProcessSpawning_Implementation() const;
	
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	bool GenerateLocation_Sync(float DeltaTime);
	virtual bool GenerateLocation_Sync_Implementation(const float DeltaTime) PURE_VIRTUAL(, return false;)

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	bool GenerateLocation_Async();
	virtual bool GenerateLocation_Async_Implementation() PURE_VIRTUAL(, return false;)

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	void ProcessSpawning(float DeltaTime);
	virtual void ProcessSpawning_Implementation(const float DeltaTime) PURE_VIRTUAL(, )
	
	FORCEINLINE uint64 GetGenerateLocationFrame() const { return GenerateLocationFrame; }
	FORCEINLINE void SetFilter(UNeonAISpawnerFilterBase* InFilter) { Filter = InFilter; }

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	bool IsActive() const;
	virtual bool IsActive_Implementation() const;
	
#if WITH_EDITOR
	virtual void PostLoad() override;

	UFUNCTION(BlueprintImplementableEvent)
	void K2_OnPostEditChangeProperty(const FName& PropertyName, const FName& MemberPropertyName);

	virtual void PostEditChangeProperty(struct FPropertyChangedEvent& PropertyChangedEvent) override;
#endif
	
public:
	UPROPERTY(Transient, BlueprintReadOnly)
	TObjectPtr<const UNeonAISpawnerSubsystemBase> CachedSpawnerSubsystem;
	
protected:
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Instanced, Category="Default")
	TObjectPtr<UNeonAISpawnerFilterBase> Filter;
	
	uint64 GenerateLocationFrame = 0;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite)
	bool bActive = true;
};