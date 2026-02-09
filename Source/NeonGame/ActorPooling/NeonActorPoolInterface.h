#pragma once
#include "NeonActorPoolTypes.h"
#include "UObject/Interface.h"
#include "Components/ActorComponent.h"

#include "NeonActorPoolInterface.generated.h"


#define DO_PREPARE_FOR_POOLING(Object, PoolingRequestType)\
if (INeonObjectPoolInterface* CastedObject = Cast<INeonObjectPoolInterface>(Object))\
{\
if (INeonObjectPoolInterface::Execute_CanBePooled(Object))\
{\
CastedObject->PrepareForPooling(PoolingRequestType);\
INeonObjectPoolInterface::Execute_ReceivePrepareForPooling(Object, PoolingRequestType);\
}\
else\
{\
UE_LOG(LogTemp, Warning, TEXT("%s can't be pooled for pooling"), *GetNameSafe(Object))\
}\
}\

#define DO_PREPARE_FOR_GAME(Object, PoolingRequestType)\
if (INeonObjectPoolInterface* CastedObject = Cast<INeonObjectPoolInterface>(Object))\
{\
if (INeonObjectPoolInterface::Execute_CanBePooled(Object))\
{\
CastedObject->PrepareForGame(PoolingRequestType);\
INeonObjectPoolInterface::Execute_ReceivePrepareForGame(Object, PoolingRequestType);\
}\
else\
{\
UE_LOG(LogTemp, Warning, TEXT("%s can't be unpooled for game"), *GetNameSafe(Object))\
}\
}\

UENUM()
enum ENeonPoolingRequestType
{
	Authority,
	Simulate
};

UINTERFACE()
class UNeonObjectPoolInterface : public UInterface
{
	GENERATED_BODY()
};

class INeonObjectPoolInterface
{
	GENERATED_BODY()

public:

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category="Neon|Actor Pooling")
	bool CanBePooled();
	virtual bool CanBePooled_Implementation();

	//UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category="Neon|Actor Pooling")
	virtual void PrepareForPooling(const ENeonPoolingRequestType PoolingRequestType = ENeonPoolingRequestType::Authority) PURE_VIRTUAL(INeonObjectPoolInterface::PrepareForPooling,);

	//UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category="Neon|Actor Pooling")
	virtual void PrepareForGame(const ENeonPoolingRequestType PoolingRequestType = ENeonPoolingRequestType::Authority) PURE_VIRTUAL(INeonObjectPoolInterface::PrepareForGame,);

	UFUNCTION(BlueprintImplementableEvent)
	void ReceivePrepareForPooling(const ENeonPoolingRequestType PoolingRequestType = ENeonPoolingRequestType::Authority);
	
	UFUNCTION(BlueprintImplementableEvent)
	void ReceivePrepareForGame(const ENeonPoolingRequestType PoolingRequestType = ENeonPoolingRequestType::Authority);
};


UINTERFACE(BlueprintType, meta = (CannotImplementInterfaceInBlueprint))
class UNeonActorPoolInterface : public UInterface
{
	GENERATED_BODY()
};

class INeonActorPoolInterface
{
	GENERATED_BODY()

public:
	virtual bool ShouldManagedByPool() const;
	virtual void SetManagedByPool(bool bInIsManagedByPool);
	
	UFUNCTION(BlueprintCallable)
	virtual bool IsPoolObject() const;
	UFUNCTION(BlueprintCallable)
	virtual bool IsManagedByPool() const;
	
	virtual void OnPickFromPool(const ENeonPoolingRequestType PoolingRequestType = ENeonPoolingRequestType::Authority);
	virtual void OnPreReturnToPool(const ENeonPoolingRequestType PoolingRequestType = ENeonPoolingRequestType::Authority);
	virtual void OnPostReturnToPool(const ENeonPoolingRequestType PoolingRequestType = ENeonPoolingRequestType::Authority);
	
	virtual void SetElementStatus(const ENeonActorPoolElementStatus InElementStatus){ ElementStatus = InElementStatus;}
	ENeonActorPoolElementStatus GetElementStatus() const {return ElementStatus;}

	uint32 GetBusyVersion() const {return BusyVersion;}

	void Lock(const FString & InLocker);
	void UnLock(const FString& InLocker);
	FString & GetLocker(){return Locker;}

	static const uint32 INVALID_VERSION;
	
	DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FNeonActorPooledDelegate, AActor*, PooledActor, ENeonPoolingRequestType, PoolingRequestType);

	UFUNCTION(BlueprintCallable)
	virtual void BindOnActorPooled(UObject* Object, FName FunctionName);

	UFUNCTION(BlueprintCallable)
	virtual void UnbindOnActorPooled(UObject* Object, FName FunctionName);
	
	UFUNCTION(BlueprintCallable)
	virtual void BindOnActorUnpooled(UObject* Object, FName FunctionName);

	UFUNCTION(BlueprintCallable)
	virtual void UnbindOnActorUnpooled(UObject* Object, FName FunctionName);

	FNeonActorPooledDelegate& GetOnActorPooledDelegate() { return OnActorPooled; }
	FNeonActorPooledDelegate& GetOnActorUnpooledDelegate() { return OnActorUnpooled; }
	
protected:
	FNeonActorPooledDelegate OnActorPooled;
	FNeonActorPooledDelegate OnActorUnpooled;
	
	uint32 BusyVersion = 0;
	ENeonActorPoolElementStatus ElementStatus = ENeonActorPoolElementStatus::Busy;
	bool bIsManagedByPool = false;
	FString Locker;
};

inline void NeonPool_ResetTickFromCDO(UActorComponent* Component, bool bApplyTickEnabled = true)
{
	if (!Component)
	{
		return;
	}

	const UActorComponent* DefaultComp = Cast<UActorComponent>(Component->GetArchetype());
	if (!DefaultComp)
	{
		return;
	}

	Component->SetComponentTickInterval(DefaultComp->PrimaryComponentTick.TickInterval);
	Component->SetTickGroup(DefaultComp->PrimaryComponentTick.TickGroup);
	if (bApplyTickEnabled)
	{
		Component->SetComponentTickEnabled(DefaultComp->PrimaryComponentTick.bStartWithTickEnabled);
	}
}
