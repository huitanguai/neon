#pragma once
#include "Components/ActorComponent.h"
#include "Subsystems/WorldSubsystem.h"
#include "UObject/Interface.h"
#include "LocationActorSubsystem.generated.h"

UINTERFACE(BlueprintType)
class ULocationActorIdInterface : public UInterface
{
	GENERATED_BODY()
};

// 这个接口类是给 Actor 实现的
class ILocationActorIdInterface
{
	GENERATED_IINTERFACE_BODY()

public:
	/** 获取此 Actor 的唯一Id */
	virtual int32 GetActorLocationId() const = 0;

	virtual int64 GetActorLocationInstanceId() const;

	virtual void SetLocationId(int32 NewLocationId);

	virtual bool ResetLocationId(int32 NewLocationId);
};

UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class ULocationActorRegisterComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	// 在 BeginPlay 自动注册
	virtual void BeginPlay() override;

	// 在 EndPlay 自动卸载
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	int32 GetLocationId() const;

	int64 GetActorLocationInstanceId() const;

	bool ResetLocationId(int32 NewLocationId);

protected:
	/** 缓存 ActorId 以便释放时使用，并且内部处理好服务端修改情况 */
	UPROPERTY(ReplicatedUsing = OnRep_CachedActorId)
	int32 CachedActorId = INDEX_NONE;

	UFUNCTION()
	void OnRep_CachedActorId();

	UPROPERTY(Replicated)
	int64 ActorInstanceId = INDEX_NONE;

	virtual void GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const override;
};

UCLASS()
class ULocationActorSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()
	
public:
	ULocationActorSubsystem();

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	virtual void Deinitialize() override;
	
	bool RegisterLocationActor(int32 ActorId, AActor* LocationActor);

	bool UnregisterLocationActor(int32 ActorId, AActor* LocationActor);

	int32 GenerateUniqueRepID();

	UFUNCTION(BlueprintCallable)
	int32 GetActorLocationId(AActor* LocationActor);

	UFUNCTION(BlueprintCallable)
	TArray<AActor*> GetLocationActorsByActorId(int32 ActorId, UClass* FilterClass = nullptr);

	UFUNCTION(blueprintCallable)
	bool ReregisterLocationActor(int32 ActorId, AActor* LocationActor);

private:
	TMultiMap<int32, TWeakObjectPtr<AActor>> MultiLocationActorMap;

	UPROPERTY()
	TMap<TObjectPtr<AActor>, int32> ActorToLocationId;

	int32 ReplicationID = INDEX_NONE;
};
