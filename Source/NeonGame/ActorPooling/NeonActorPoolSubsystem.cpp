#include "NeonActorPoolSubsystem.h"

#include "NeonActorPoolInterface.h"
#include "NeonActorPoolSettings.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "Tools/NeonBlueprintFunctionLibrary.h"

namespace UE::Neon::ActorPool
{
	static int32 NeonUsePool = 0;
	FAutoConsoleVariableRef CVarNeonUsePool(
		TEXT("Neon.UsePool"),
		NeonUsePool,
		TEXT("Whether to use pool.\n")
		TEXT("0: Disable, 1: Enable"),
		ECVF_Default);

	static int32 NeonUsePoolToSpawnNpc = 1;
	FAutoConsoleVariableRef CVarNeonUsePoolToSpawnNpc(
		TEXT("Neon.UsePoolToSpawnNpc"),
		NeonUsePoolToSpawnNpc ,
		TEXT("Whether to use pool to spawn npc in ds or standalone.\n")
		TEXT("0: Disable, 1: Enable"),
		ECVF_Default);

	static int32 NeonEnablePreAllocateNpcInPool = 1;
	FAutoConsoleVariableRef CVarNeonPreAllocateNpcInPool(
		TEXT("Neon.PreAllocateNpcInPool"),
		NeonEnablePreAllocateNpcInPool,
		TEXT("Whether to preallocate npcs in pool.\n")
		TEXT("0: Disable, 1: Enable"),
		ECVF_Default);
}

void FNeonActorPool::AddToFreePool(AActor* Element)
{
	INeonActorPoolInterface* PoolInterface = Cast<INeonActorPoolInterface>(Element);
	check(PoolInterface);
	PoolInterface->SetElementStatus(ENeonActorPoolElementStatus::Free);

	check(FreePool.Contains(Element) == false);
	FreePool.Add(Element);
}

void FNeonActorPool::RemoveFromFreePool(AActor* Element)
{
	const INeonActorPoolInterface* PoolInterface = Cast<INeonActorPoolInterface>(Element);
	check(PoolInterface);
	check(PoolInterface->GetElementStatus() == ENeonActorPoolElementStatus::Free);
	check(FreePool.Contains(Element) == true);
	FreePool.Remove(Element);
}

void FNeonActorPool::AddToPendingPool(FNeonActorPoolPendingPickInfo Element)
{
	INeonActorPoolInterface* PoolInterface = Cast<INeonActorPoolInterface>(Element.PendingPickActor);
	check(PoolInterface);
	PoolInterface->SetElementStatus(ENeonActorPoolElementStatus::Pending);
	
	check(!PendingPool.Contains(Element));
	PendingPool.Add(Element);
}

void FNeonActorPool::RemoveFromPendingPool(FNeonActorPoolPendingPickInfo Element)
{
	const INeonActorPoolInterface* PoolInterface = Cast<INeonActorPoolInterface>(Element.PendingPickActor);
	check(PoolInterface);
	check(PoolInterface->GetElementStatus() == ENeonActorPoolElementStatus::Pending);
	check(PendingPool.Contains(Element));
	PendingPool.Remove(Element);
}

void FNeonActorPool::AddToBusyPool(AActor* Element)
{
	INeonActorPoolInterface* PoolInterface = Cast<INeonActorPoolInterface>(Element);
	check(PoolInterface);
	check(PoolInterface->GetElementStatus() != ENeonActorPoolElementStatus::Busy);
	PoolInterface->SetElementStatus(ENeonActorPoolElementStatus::Busy);

	auto FindPredicateFunc = [&Element](const FNeonActorPoolBusyInfo& InElement){return InElement.Actor == Element;};
	check(BusyPool.ContainsByPredicate(FindPredicateFunc) == false);
	
	static int32 AllocatedBusyIndex = 1;
	BusyPool.Add({Element,AllocatedBusyIndex++});
}

void FNeonActorPool::RemoveFromBusyPool(AActor* Element)
{
	const INeonActorPoolInterface* PoolInterface = Cast<INeonActorPoolInterface>(Element);
	check(PoolInterface);
	check(PoolInterface->GetElementStatus() == ENeonActorPoolElementStatus::Busy);

	auto FindPredicateFunc = [&Element](const FNeonActorPoolBusyInfo& InElement){return InElement.Actor == Element;};
	check(BusyPool.ContainsByPredicate(FindPredicateFunc) == true);
	BusyPool.RemoveAll(FindPredicateFunc);
}

TStatId UNeonActorPoolSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UNeonActorPoolSubsystem, STATGROUP_Tickables);
}

bool UNeonActorPoolSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	switch (WorldType)
	{
	case EWorldType::None:
		return false;
	case EWorldType::Game:
		return true;
	case EWorldType::Editor:
		return false;
	case EWorldType::PIE:
		return true;
	case EWorldType::EditorPreview:
		return false;
	case EWorldType::GamePreview:
		return true;
	case EWorldType::GameRPC:
		return true;
	case EWorldType::Inactive:
		return false;
	}
	
	return Super::DoesSupportWorldType(WorldType);
}

void UNeonActorPoolSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	InWorld.GetOnBeginPlayEvent().AddUObject(this, &ThisClass::OnWorldRealBeginPlay);
}

void UNeonActorPoolSubsystem::BeginDestroy()
{
	Super::BeginDestroy();

	if (GetWorld())
	{
		
		GetWorld()->OnWorldBeginPlay.RemoveAll(this);
		GetWorld()->GetOnBeginPlayEvent().RemoveAll(this);
	}

	if (GEngine)
	{
		GEngine->OnWorldDestroyed().RemoveAll(this);
	}

#if !UE_BUILD_SHIPPING
	PrintPoolInfo();
#endif

	for (auto MapIt = AllPools.CreateIterator(); MapIt; ++MapIt)
	{
		for (auto ArrayIt = MapIt.Value().PendingPool.CreateIterator(); ArrayIt; ++ArrayIt)
		{
			if(ArrayIt)
			{
				if(IsValid(ArrayIt->PendingPickActor))
				{
					INeonActorPoolInterface* PoolInterface = Cast<INeonActorPoolInterface>(ArrayIt->PendingPickActor);
					if (PoolInterface)
					{
						PoolInterface->SetManagedByPool(false);
					}
					ArrayIt->PendingPickActor->Destroy(true);
				}
			}
		}
		for (auto ArrayIt = MapIt.Value().FreePool.CreateIterator(); ArrayIt; ++ArrayIt)
		{
			if(IsValid(*ArrayIt))
			{
				INeonActorPoolInterface* PoolInterface = Cast<INeonActorPoolInterface>(*ArrayIt);
				if (PoolInterface)
				{
					PoolInterface->SetManagedByPool(false);
				}
				ArrayIt->Get()->Destroy();
			}
		}
		for (auto ArrayIt = MapIt.Value().BusyPool.CreateIterator(); ArrayIt; ++ArrayIt)
		{
			if(IsValid((*ArrayIt).Actor))
			{
				INeonActorPoolInterface* PoolInterface = Cast<INeonActorPoolInterface>((*ArrayIt).Actor);
				if (PoolInterface)
				{
					PoolInterface->SetManagedByPool(false);
				}
			}
		}
	}
	AllPools.Empty();
}

void UNeonActorPoolSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
}

void UNeonActorPoolSubsystem::Deinitialize()
{
	// BubbleInfoArray.Reset();
	// ClientHandleManager.Reset();

	Super::Deinitialize();

#if !UE_BUILD_SHIPPING
	PrintPoolInfo();
#endif
}

void UNeonActorPoolSubsystem::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	TickAsyncPreAllocateClass();	

	for (TMap<TObjectPtr<UClass>, FNeonActorPool>::TIterator PoolIt = AllPools.CreateIterator(); PoolIt; ++PoolIt)
	{
		TArray<FNeonActorPoolPendingPickInfo>& TargetPendingPool = PoolIt.Value().PendingPool;
		if(TargetPendingPool.Num() > 0)
		{
			for(int32 PPIIndex = TargetPendingPool.Num() - 1;PPIIndex >= 0;PPIIndex--)
			{
				FNeonActorPoolPendingPickInfo& TargetInfo = TargetPendingPool[PPIIndex];
				if(TargetInfo.PendingPickActor != nullptr)
				{
					//Count it
					TargetInfo.RemainingTick--;
					if(TargetInfo.RemainingTick == 0)
					{
						//Time to Return to FreePool
						{
							AActor* TargetPendingPickObject = TargetInfo.PendingPickActor;
							FNeonActorPool& TargetPool = PoolIt.Value();
							const INeonActorPoolInterface* PoolInterfaceToCheck = Cast<INeonActorPoolInterface>(TargetPendingPickObject);
							
							if(PoolInterfaceToCheck->GetElementStatus() != ENeonActorPoolElementStatus::Pending)
							{
								UE_LOG(LogNeonActorPool, Error, TEXT("class: %s, Name: %s | not in PendingPool"),*TargetPool.PoolClass->GetName(), *TargetPendingPickObject->GetName());								
							}
							
							TargetPool.RemoveFromPendingPool(TargetInfo);
							TargetPool.AddToFreePool(TargetPendingPickObject);
							
							if(PoolInterfaceToCheck->GetElementStatus() != ENeonActorPoolElementStatus::Free)
							{
								UE_LOG(LogNeonActorPool, Error, TEXT("class: %s, Name: %s | unable to Return to FreePool"),*TargetPool.PoolClass->GetName(), *TargetPendingPickObject->GetName());							
							}
						}
					}
				}
				else
				{
					//Remove stale one
					FNeonActorPool& TargetPool = PoolIt.Value();
					--TargetPool.AllocatedNum;
					TargetPendingPool.RemoveAt(PPIIndex);
				}
			}
		}
	}	
}

void UNeonActorPoolSubsystem::OnWorldRealBeginPlay(bool bBeginPlay)
{
	if (bBeginPlay && GetWorld()->GetNetMode() != NM_Client)
	{
		const UNeonActorPoolSettings* Settings = GetDefault<UNeonActorPoolSettings>();
		PreAllocationInfos = Settings->PreAllocationInfos;
		PreAllocateObjects();
	}
}

UNeonActorPoolSubsystem* UNeonActorPoolSubsystem::Get(const UObject* ContextObject)
{
	if (ContextObject)
	{
		if (const UWorld* World = ContextObject->GetWorld())
		{
			return World->GetSubsystem<UNeonActorPoolSubsystem>();
		}
	}
	return nullptr;
}

AActor* UNeonActorPoolSubsystem::PickActorFromPool(UClass* PoolClass, const FTransform& ActorTransform)
{
	check(PoolClass);

	return PickActorFromPool(PoolClass, ActorTransform, nullptr);
}

AActor* UNeonActorPoolSubsystem::PickActorFromPool(UClass* PoolClass, const FTransform& ActorTransform,
	const struct FActorSpawnParameters* SpawnParameters)
{
	check(PoolClass);

	const INeonActorPoolInterface* PoolInterface = Cast<INeonActorPoolInterface>(PoolClass->GetDefaultObject());
	if(!PoolInterface || !PoolInterface->ShouldManagedByPool())
	{
	
		return nullptr;
	}
	
	UObject* newElement = InternalPickFromPool(PoolClass, nullptr, &ActorTransform, SpawnParameters);
	AActor* newActor = Cast<AActor>(newElement);
	//check(newActor);

	// if (auto World = GetWorld())
	// {
	// 	World->AddNetworkActor(newActor);
	// }

	return newActor;
}

static TSet<UPTRINT> ReturningToPoolRecord;
struct FScopedRecursionReturnToPool
{
	FScopedRecursionReturnToPool(UPTRINT InElement) : Element(InElement)
	{
		ReturningToPoolRecord.Add(Element);
	}
	~FScopedRecursionReturnToPool()
	{
		ReturningToPoolRecord.Remove(Element);
	}

protected:
	UPTRINT Element = 0;
};

bool UNeonActorPoolSubsystem::ReturnToPool(AActor* Element, bool bForce)
{
	if (!ensure(Element))
	{
		return false;
	}
	check(IsValid(Element));
	INeonActorPoolInterface* PoolInterface = Cast<INeonActorPoolInterface>(Element);
	if (!PoolInterface)
	{
		UE_LOG(LogNeonActorPool,Warning,TEXT("NeonActorPoolSubsystem::ReturnToPool:{'%s' can't return to pool due to no 'INeonPoolInterface'}"),*GetNameSafe(Element));
		return false;
	}

	if (PoolInterface->IsManagedByPool() == false)
	{
		//this obj doesn't use pool
		UE_LOG(LogNeonActorPool,Warning,TEXT("NeonActorPoolSubsystem::ReturnToPool:{'%s' can't return to pool due to not managed by pool.}"),*GetNameSafe(Element));
		return false;
	}

	if (!PoolInterface->GetLocker().IsEmpty() && !Element->GetWorld()->bIsTearingDown)
	{
		//this obj is locked by other
		
		FString ScriptCaller = TEXT("None");
		UE_LOG(LogNeonActorPool, Error, TEXT("UNeonActorPoolSubsystem::ReturnToPool: has locked.Possible script caller:'%s'"), *ScriptCaller);
		ensureMsgf(0, TEXT("NeonActorPoolSubsystem::ReturnToPool:{'%s' can't return to pool due has locked by %s.}"), *GetNameSafe(Element),*PoolInterface->GetLocker());
		return false;
		
	}

	UClass* ElementClass = Element->GetClass();
	FNeonActorPool* ClassPool = AllPools.Find(ElementClass);
	check(ClassPool);
	if (!ensure(ClassPool))
	{
		return false;
	}

    UPTRINT Key = reinterpret_cast<UPTRINT>(Element);
    if (ReturningToPoolRecord.Contains(Key))
    {
        UE_LOG(LogNeonActorPool, Warning, TEXT("NeonActorPoolSubsystem::ReturnToPool:{'%s' try call return to pool recursively.}"), *GetNameSafe(Element));
        return true;
    }
    FScopedRecursionReturnToPool _(Key);

	//Potential risk here hitting these logs
	const ENeonActorPoolElementStatus ElementStatus = PoolInterface->GetElementStatus();
	switch (ElementStatus)
	{
	case ENeonActorPoolElementStatus::Free:
		{
            if (!Element->GetWorld()->bIsTearingDown)
            {           	
			    FString ScriptCaller = TEXT("None");

                UE_LOG(LogNeonActorPool, Error, TEXT("UNeonActorPoolSubsystem::ReturnToPool: class: %s, Name: %s is already in free pool.Possible script caller:'%s'"), *ElementClass->GetName(), *Element->GetName(),*ScriptCaller);
                //ensureMsgf(false, TEXT("UNeonActorPoolSubsystem::ReturnToPool: class: %s, Name: %s is already in free pool.Possible script caller:'%s'"), *ElementClass->GetName(), *Element->GetName(),*ScriptCaller);
                
            }
			return true;
		}
	case ENeonActorPoolElementStatus::Pending:
		{
            if (!Element->GetWorld()->bIsTearingDown)
            {            	
			    FString ScriptCaller = TEXT("None");

                UE_LOG(LogNeonActorPool, Error, TEXT("UNeonActorPoolSubsystem::ReturnToPool: class: %s, Name: %s is already in pending pool.Possible script caller:'%s'"), *ElementClass->GetName(), *Element->GetName(),*ScriptCaller);
                //ensureMsgf(false, TEXT("UNeonActorPoolSubsystem::ReturnToPool: class: %s, Name: %s is already in pending pool.Possible script caller:'%s'"), *ElementClass->GetName(), *Element->GetName(),*ScriptCaller);
                
            }
			return true;
		}
	default:
		;
	}

	// const int32 TicksToWait = PoolInterface->TicksShouldWaitBeforePick();
	const int32 TicksToWait = 0;
	PoolInterface->OnPreReturnToPool();
	ClassPool->RemoveFromBusyPool(Element);
	PoolInterface->OnPostReturnToPool();

	//Reset Primitive Property
	// if (UPrimitiveComponent* AsPrimitiveComponent = Cast<UPrimitiveComponent>(Element))
	// {
	// 	AsPrimitiveComponent->bIgnoreStreamingManagerUpdate = true;
	// 	AsPrimitiveComponent->bOwnerNoSee = false;
	// 	AsPrimitiveComponent->bOnlyOwnerSee = false;
	// }

	//Pending return for FreePool
	//ClassPool may be invalid.re-find class pool.
	ClassPool = AllPools.Find(ElementClass);
	checkf(ClassPool,TEXT("ClassPool not Found:{ElementClass:'%s'}"),*GetNameSafe(ElementClass));
	if (!ensure(ClassPool))
	{
		return false;
	}
	if (TicksToWait > 0)
	{
		//This is a pending for FreePool
		FNeonActorPoolPendingPickInfo PendingPickInfo;
		PendingPickInfo.PendingPickActor = Element;
		PendingPickInfo.RemainingTick = TicksToWait;
		ClassPool->AddToPendingPool(PendingPickInfo);
		check(PoolInterface->GetElementStatus() == ENeonActorPoolElementStatus::Pending);
		UE_LOG(LogNeonActorPool, Verbose, TEXT("UNeonActorPoolSubsystem::ReturnToPool: pending %d Ticks for returning to FreePool of class: %s"), TicksToWait, *ElementClass->GetName());
	}
	else
	{
		ClassPool->AddToFreePool(Element);
		check(PoolInterface->GetElementStatus() == ENeonActorPoolElementStatus::Free);
		UE_LOG(LogNeonActorPool, Verbose, TEXT("UNeonActorPoolSubsystem::ReturnToPool: %d element in FreePool for class: %s"), ClassPool ? ClassPool->FreePool.Num() : 1, *ElementClass->GetName());
	}

	// ignore this operation when world destroyed.
	if (Element->GetWorld()->bIsTearingDown)
	{
		return true;
	}

	// if(Element->GetOuter())
	// {
	// 	Element->Rename(nullptr, nullptr,REN_DoNotDirty | REN_DontCreateRedirectors | REN_NonTransactional | REN_ForceNoResetLoaders);
	// }
	return true;
}

void UNeonActorPoolSubsystem::AsyncPreAllocateClass(int32 NumLimit, UClass* PoolClass)
{
	if(GetPoolClassNum(PoolClass) < NumLimit)
	{
		AsyncPreAllocClasses.Add(FNeonPreAllocClassInfo(PoolClass, NumLimit));	
	}
}

bool UNeonActorPoolSubsystem::IsInPreAllocation() const
{
	return bIsPreAllocating;
}

uint32 UNeonActorPoolSubsystem::GetObjectBusyVersion(const AActor* Element)
{
	if (!IsValid(Element))
	{
		return INeonActorPoolInterface::INVALID_VERSION;
	}

	const INeonActorPoolInterface* PoolInterface = Cast<INeonActorPoolInterface>(Element);
	if (!PoolInterface)
	{
		return INeonActorPoolInterface::INVALID_VERSION;
	}

	if (PoolInterface->IsManagedByPool() == false)
	{
		//this obj doesn't use pool
		return INeonActorPoolInterface::INVALID_VERSION;
	}

	const ENeonActorPoolElementStatus ElementStatus = PoolInterface->GetElementStatus();
	if (ElementStatus != ENeonActorPoolElementStatus::Busy)
	{
		return INeonActorPoolInterface::INVALID_VERSION;
	}
	return PoolInterface->GetBusyVersion();
}

#if !UE_BUILD_SHIPPING
bool UNeonActorPoolSubsystem::IsNetPoolOperational()
{
	return UE::Neon::ActorPool::NeonUsePool > 0;
}

void UNeonActorPoolSubsystem::PrintPoolInfo()
{
	UE_LOG(LogNeonActorPool, Log, TEXT("UNeonPoolSubsystem::PrintPoolInfo: Begin Print Pool Info. NetMode(%d)"), GetWorld() ? GetWorld()->GetNetMode() : -1);

	for (auto MapIt = AllPools.CreateIterator(); MapIt; ++MapIt)
	{
		FNeonActorPool& ClassPool = MapIt.Value();
		UE_LOG(LogNeonActorPool, Log, TEXT("UNeonPoolSubsystem::PrintPoolInfo: \tClass %s,\tTotal %d,\tFree %d,\tPending %d,\tUsing:%d"), 
			*ClassPool.PoolClass->GetName(), ClassPool.AllocatedNum, ClassPool.FreePool.Num(), ClassPool.PendingPool.Num(), ClassPool.BusyPool.Num());
		check(ClassPool.AllocatedNum >= ClassPool.FreePool.Num());
		ensure(ClassPool.AllocatedNum == ClassPool.FreePool.Num() + ClassPool.PendingPool.Num() + ClassPool.BusyPool.Num());
	}

	UE_LOG(LogNeonActorPool, Log, TEXT("UNeonPoolSubsystem::PrintPoolInfo: End Print Pool Info. NetMode(%d)"), GetWorld() ? GetWorld()->GetNetMode() : -1);
}

void UNeonActorPoolSubsystem::TestPreAllocateObjects(int32 InNumFactor)
{
	TGuardValue<int32_t> _(UE::Neon::ActorPool::NeonEnablePreAllocateNpcInPool,1);
	NumFactor = InNumFactor;
	PreAllocateObjects();
}
#endif

AActor* UNeonActorPoolSubsystem::InternalPickFromPool(UClass* PoolClass, UObject* Outer,
	FTransform const* UserTransformPtr, const FActorSpawnParameters* SpawnParameters)
{
	check(PoolClass);
	if (!PoolClass)
	{
		return nullptr;
	}
	// ignore this operation when world destroyed.
	if (GetWorld()->bIsTearingDown)
	{
		return nullptr;
	}
	// ignore this operation when Outer world destroyed.
	if (IsValid(Outer) && Outer->GetWorld()->bIsTearingDown)
	{
		return nullptr;
	}
	//for don't use pool
	if (UE::Neon::ActorPool::NeonUsePool == 0)
	{
		return nullptr;
	}

	//get pool
	FNeonActorPool* ClassPool = AllPools.Find(PoolClass);
	if (!ClassPool)
	{
		//create a pool
		ClassPool = &AllPools.Add(PoolClass, FNeonActorPool());
		ClassPool->PoolClass = PoolClass;
	}

	//check pool
	for(int32 i= ClassPool->FreePool.Num()-1; i>=0; --i)
	{
		if(!IsValid(ClassPool->FreePool[i]))
		{
			ClassPool->FreePool.RemoveAtSwap(i);
			--ClassPool->AllocatedNum;
		}
	}
	
	//allocate it if it doesn't has exist in free pool
	if(ClassPool->FreePool.Num() == 0)
	{
		InternalAllocateObjInFreePool(PoolClass, Outer, UserTransformPtr, SpawnParameters, SpawnParameters ? SpawnParameters->bDeferConstruction : false);
	}
	//hack: class pool will be point a invalid memeory.
	// InternalAllocateObjInFreePool will re-enter 'InternalPickFromPool' and add a new class pool.
	// result in memory reallocate in AllPools.
	// so re-find class pool.
	ClassPool = AllPools.Find(PoolClass);
	check(ClassPool->FreePool.Num() > 0);
	if(ClassPool->FreePool.Num() == 0 )
	{
		return nullptr;
	}
	
	AActor* Element = ClassPool->FreePool[ClassPool->FreePool.Num() - 1];
	check(IsValid(Element));
	INeonActorPoolInterface* PoolInterface = Cast<INeonActorPoolInterface>(Element);
	if (!ensure(PoolInterface))
	{
		return nullptr;
	}

	check(PoolInterface->GetElementStatus() == ENeonActorPoolElementStatus::Free);
	ClassPool->RemoveFromFreePool(Element);
	ClassPool->AddToBusyPool(Element);
	if (Outer && Outer != Element->GetOuter())
	{
		Element->Rename(nullptr, Outer,REN_DoNotDirty | REN_DontCreateRedirectors | REN_NonTransactional | REN_ForceNoResetLoaders);
	}

	if (AActor* Actor = Cast<AActor>(Element))
	{
		if (USceneComponent* RootComponent = Actor->GetRootComponent())
		{
			RootComponent->Mobility = EComponentMobility::Movable;
		}
		if (!SpawnParameters->bDeferConstruction && !Actor->HasActorBegunPlay() && !Actor->IsActorInitialized())
		{
			Actor->FinishSpawning(UserTransformPtr ? *UserTransformPtr : FTransform::Identity,false);
		}
		//set actor's transform
		else if (UserTransformPtr)
		{
			Actor->SetActorTransform(*UserTransformPtr, false, nullptr, ETeleportType::TeleportPhysics);
			if (SpawnParameters)
			{
                //Actor->ExchangeNetRoles(SpawnParameters->IsRemoteOwned());
				// if (SpawnParameters->IsRemoteOwned())
				// {
				// 	Actor->SetRole(ROLE_SimulatedProxy);
				// }
				// //Role设置
				// else if (SpawnParameters->Owner && SpawnParameters->Owner->HasAuthority())
				// {
				// 	Actor->SetRole(ROLE_Authority);
				// }
				
				//set owner and instigator
				Actor->SetOwner(SpawnParameters->Owner);
				Actor->SetInstigator(SpawnParameters->Instigator);
			}
		}
	}
	
	SCOPED_NAMED_EVENT_FSTRING(FString::Printf(TEXT("OnPickFromPool %s"), *GetNameSafe(PoolClass)), FColor::White);
	PoolInterface->OnPickFromPool();
	check(PoolInterface->GetElementStatus() == ENeonActorPoolElementStatus::Busy);

	UE_LOG(LogNeonActorPool, Verbose, TEXT("UNeonPoolSubsystem::PickFromPool: %d element in pool for class: %s"), ClassPool ? ClassPool->FreePool.Num() : 0, *PoolClass->GetName());
	return Element;
}

AActor* UNeonActorPoolSubsystem::InternalAllocateObjInFreePool(UClass* PoolClass, UObject* Outer,
	FTransform const* UserTransformPtr, const FActorSpawnParameters* SpawnParameters, const bool bDeferConstruction)
{
	AActor* Element = InternalGenerateObjByClass(PoolClass, Outer, UserTransformPtr, SpawnParameters,bDeferConstruction);
	InternalAddAllocatedObjIntoFreePool(PoolClass, Element, bDeferConstruction);
	return Element;
}

AActor* UNeonActorPoolSubsystem::InternalGenerateObjByClass(UClass* PoolClass, UObject* Outer,
	FTransform const* UserTransformPtr, const FActorSpawnParameters* SpawnParameters,
	const bool bDeferConstruction) const
{
	//generate a new element
	UWorld* WorldFromOuter = IsValid(Outer) ? Outer->GetWorld() : GetWorld();
	
	AActor * newElement = nullptr;
	if (WorldFromOuter)
	{
		const AActor* ActorCDO = Cast<AActor>(PoolClass->GetDefaultObject()); 
		if (ActorCDO)
		{
			
			//actor
			FActorSpawnParameters SpawnInfo;

			if(!SpawnParameters)
			{
				InternalInitParamForSpawnActor(SpawnInfo);
			}
			else
			{
				SpawnInfo = *SpawnParameters;
			}			
			SpawnInfo.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			SpawnInfo.bDeferConstruction = bDeferConstruction;

			// if(ActorCDO->GetIsReplicated())
			// {
			// 	if (GetWorld()->IsNetMode(NM_Client))
			// 	{
			// 		//Local也会主动创建网络对象, 这种情况不设置RemoteOwned
			// 		bool bIgnoreSetRemoteOwned = false;
			// 		if (!SpawnInfo.Owner ||
			// 			(SpawnInfo.Owner->HasAuthority() || SpawnInfo.Owner->GetLocalRole() == ROLE_None))
			// 		{
			// 			bIgnoreSetRemoteOwned = true;
			// 		}
			// 	}
			// }
			
			newElement = WorldFromOuter->SpawnActor(PoolClass, UserTransformPtr ? UserTransformPtr : &FTransform::Identity, SpawnInfo);
		}
		else
		{
			//obj
			UObject* UsedOuter = Outer?Outer:WorldFromOuter;
			ensureAlwaysMsgf(false, TEXT("Doesn't support spawn obj by class %s"), *GetNameSafe(PoolClass));
			newElement = nullptr;
		}
	}
	return newElement;
}

void UNeonActorPoolSubsystem::InternalAddAllocatedObjIntoFreePool(UClass* PoolClass, AActor* Element,
                                                                  bool bDeferConstruction)
{
	check(IsValid(Element));
	INeonActorPoolInterface* PoolInterface = Cast<INeonActorPoolInterface>(Element);
	check(PoolInterface);
	if (!ensure(PoolInterface))
	{
		return;
	}

	//add to free pool
	FNeonActorPool* ClassPool = AllPools.Find(PoolClass);
	if (!ClassPool)
	{
		//create a pool
		ClassPool = &AllPools.Add(PoolClass, FNeonActorPool());
		ClassPool->PoolClass = PoolClass;
	}
	PoolInterface->SetManagedByPool(true);

	if (!bDeferConstruction)
	{
		PoolInterface->OnPreReturnToPool();
	}
	
	ClassPool->AddToFreePool(Element);
	++ClassPool->AllocatedNum;

	if (!bDeferConstruction)
	{
		PoolInterface->OnPostReturnToPool();
	}
	
	UE_LOG(LogNeonActorPool, Verbose, TEXT("UNeonActorPoolSubsystem::InternalAllocateObjInFreePool: create a new element %p for class: %s"), Element, *PoolClass->GetName());
}

void UNeonActorPoolSubsystem::PreAllocateObjects()
{
	
}

void UNeonActorPoolSubsystem::InternalInitParamForSpawnActor(struct FActorSpawnParameters& Param) const
{
	Param.bNoFail = true;
	Param.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
}

int32 UNeonActorPoolSubsystem::GetPoolClassNum(UClass* PoolClass)
{
	//get num to allocate
	FNeonActorPool* ClassPool = AllPools.Find(PoolClass);
	if (!ClassPool)
	{
		if (ensureMsgf(PoolClass,TEXT("PoolClass is invalid.!")))
		{
			//create a pool
			ClassPool = &AllPools.Add(PoolClass, FNeonActorPool());
			ClassPool->PoolClass = PoolClass;
		}
	}

	return ClassPool->AllocatedNum;
}

void UNeonActorPoolSubsystem::TickAsyncPreAllocateClass()
{
	
}


