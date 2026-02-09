#include "NeonActorPoolInterface.h"

const uint32 INeonActorPoolInterface::INVALID_VERSION = 0;

bool INeonObjectPoolInterface::CanBePooled_Implementation()
{
	return true;
}

bool INeonActorPoolInterface::ShouldManagedByPool() const
{
	return true;
}

bool INeonActorPoolInterface::IsPoolObject() const
{
	return IsManagedByPool() && (GetElementStatus() != ENeonActorPoolElementStatus::Busy);
}

void INeonActorPoolInterface::SetManagedByPool(bool bInIsManagedByPool)
{
	bIsManagedByPool = bInIsManagedByPool;
}

bool INeonActorPoolInterface::IsManagedByPool() const
{
	return bIsManagedByPool;
}

void INeonActorPoolInterface::OnPickFromPool(const ENeonPoolingRequestType PoolingRequestType)
{
	static uint32 GBusyVersion = 1;
	BusyVersion = GBusyVersion++;
}

void INeonActorPoolInterface::OnPreReturnToPool(const ENeonPoolingRequestType PoolingRequestType)
{
	
}

void INeonActorPoolInterface::OnPostReturnToPool(const ENeonPoolingRequestType PoolingRequestType)
{
	BusyVersion = INVALID_VERSION;
}

void INeonActorPoolInterface::Lock(const FString& InLocker)
{
#if !UE_BUILD_SHIPPING
	if (!Locker.IsEmpty())
	{
		ensureMsgf(0,TEXT("Pool lock has locker %s"),*Locker);
	}
	Locker = InLocker;
#endif
}

void INeonActorPoolInterface::UnLock(const FString& InLocker)
{
#if !UE_BUILD_SHIPPING
	if (Locker.IsEmpty())
	{
		ensureMsgf(0, TEXT("Pool unlock has no locker"));
	}
	else if (Locker != InLocker)
	{
		ensureMsgf(0, TEXT("Pool unlock has diff locker %s %s"),*InLocker, *Locker);
	}
	Locker.Reset();
#endif
}

void INeonActorPoolInterface::BindOnActorPooled(UObject* Object, FName FunctionName)
{
	if (!Object) return;

	FScriptDelegate Delegate;
	Delegate.BindUFunction(Object, FunctionName);
	OnActorPooled.AddUnique(Delegate);
}

void INeonActorPoolInterface::UnbindOnActorPooled(UObject* Object, FName FunctionName)
{
	if (!Object) return;

	if (FunctionName == NAME_None)
	{
		OnActorPooled.RemoveAll(Object);
	}
	else
	{
		OnActorPooled.Remove(Object, FunctionName);
	}
}

void INeonActorPoolInterface::BindOnActorUnpooled(UObject* Object, FName FunctionName)
{
	if (!Object) return;

	FScriptDelegate Delegate;
	Delegate.BindUFunction(Object, FunctionName);
	OnActorUnpooled.AddUnique(Delegate);
}

void INeonActorPoolInterface::UnbindOnActorUnpooled(UObject* Object, FName FunctionName)
{
	if (!Object) return;

	if (FunctionName == NAME_None)
	{
		OnActorUnpooled.RemoveAll(Object);
	}
	else
	{
		OnActorUnpooled.Remove(Object, FunctionName);
	}
}
