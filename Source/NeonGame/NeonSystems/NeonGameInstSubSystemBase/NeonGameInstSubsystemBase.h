#pragma once
#include "CoreMinimal.h"
#include "Tickable.h"
#include "UObject/Class.h"
#include "Engine/World.h"
#include "Engine/GameInstance.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "NeonGameInstSubsystemBase.generated.h"

UCLASS(NotBlueprintable, Abstract, NotPlaceable, Transient, Meta = (NoBlueprintsOfChildren))
class NEONGAME_API UNeonGameInstSubsystemBase : public UGameInstanceSubsystem, public FTickableGameObject
{
	GENERATED_BODY()
	
public:
	UNeonGameInstSubsystemBase(const FObjectInitializer& Initializer);
	
protected:
	virtual bool NativeShouldCreateSystem(UObject* Outer) const; // 子类需要重载此函数。
	virtual void NativeOnGameInstanceInit(FSubsystemCollectionBase& Collection) {}
	virtual void NativeOnScriptSystemMgrStart(UWorld* StartFromWorld) {}
	virtual void NativeOnPreWorldBeginPlay(UWorld* CurWorld) {}
	virtual void NativeOnPostWorldEndPlay(UWorld* PendingRemoveWorld) {}
	virtual void NativeOnScriptSystemMgrShutdown() {};
	virtual void NativeOnTicked(float DeltaTime) {}; 
	virtual void NativeOnGameInstanceDeinit() {}

public:
	// 业务层通过此接口动态开启/关闭此GameInstance的tick机制。 默认为false.
	UFUNCTION(BlueprintCallable)
	void SetIsTickable(bool bIsTickable) { _bCanBeTick = bIsTickable; }
	
	void HandleOnPreWorldBeginPlayEvent(UWorld *CurWorld);
	
	void HandleOnPostWorldEndPlayEvent(UWorld* PendingRemoveWorld);
	
	void HandleOnScriptSystemMgrStartEvent(UWorld* StartFromWorld);
	
	void HandleOnScriptSystemMgrShutdownEvent();

private:
	bool _bInitialized = false;
	bool _bCanBeTick = false;
	
public:
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override final
	{
		if (IsUnreachable() || !Super::ShouldCreateSubsystem(Outer))
			return false;

		return NativeShouldCreateSystem(Outer);
	}

	virtual void Initialize(FSubsystemCollectionBase& Collection) override final
	{
		Super::Initialize(Collection);
		
		if (!IsUnreachable())
		{
			_bInitialized = true;
			NativeOnGameInstanceInit(Collection);
			BP_OnGameInstanceInit();
		}
	}

	virtual void Deinitialize() override final
	{
		if (!IsUnreachable() && _bInitialized)
		{
			BP_OnGameInstanceDeInit();
			NativeOnGameInstanceDeinit();
			_bInitialized = false;
		}
		
		Super::Deinitialize();
	}
	
	UFUNCTION(BlueprintPure, Category = "Game Instance Subsystem")
	UGameInstance* BP_GetGameInstance() const
	{
		return GetGameInstance();
	}

	// FTickableGameObject implementation Begin
	virtual UWorld* GetTickableGameObjectWorld() const override
	{
		return nullptr;
	}

	virtual ETickableTickType GetTickableTickType() const override final
	{
		return IsTemplate() ? ETickableTickType::Never : ETickableTickType::Conditional; // 由IsTickable动态决定是否tick。 
	}
	
	virtual bool IsTickable() const override final
	{
		return _bInitialized && _bCanBeTick;
	}
	
	virtual void Tick(float DeltaTime) override final
	{
		if (!IsUnreachable() && _bInitialized)
		{
			NativeOnTicked(DeltaTime);
			BP_OnTick(DeltaTime);
		}
	}
	
	virtual TStatId GetStatId() const override 
	{
		return GetStatID();
	}
	// FTickableGameObject implementation End
	
protected:
	UFUNCTION(BlueprintImplementableEvent)
	void BP_OnGameInstanceInit();
	
	UFUNCTION(BlueprintImplementableEvent)
	void BP_OnSystemStart(UWorld* StartFromWorld);
	
	UFUNCTION(BlueprintImplementableEvent)
	void BP_OnPreWorldBeginPlay(UWorld* CurWorld);
	
	UFUNCTION(BlueprintImplementableEvent)
	void BP_OnPostWorldEndPlay(UWorld* PendingRemoveWorld);
	
	UFUNCTION(BlueprintImplementableEvent)
	void BP_OnSystemShutdown();
	
	UFUNCTION(BlueprintImplementableEvent)
	void BP_OnGameInstanceDeInit();

	UFUNCTION(BlueprintImplementableEvent)
	void BP_OnTick(float DeltaTime);
};

// 客户端用到的通用的GameInstanceSubSystem的基类。客户端上面的业务系统（as或者c++）可以从此类继承完成对应逻辑。
// 注意：如果有c++继承此类且还有as继承c++，那么c++中的子类的UClass必须带有“Abstract"这个关键字！！！
UCLASS(NotBlueprintable, Abstract, NotPlaceable, Transient, Meta = (NoBlueprintsOfChildren))
class NEONGAME_API UNeonGameInstanceSubsystemBase_ClientAndDs : public UNeonGameInstSubsystemBase
{
	GENERATED_BODY()
	
protected:
	virtual bool NativeShouldCreateSystem(UObject* Outer) const override
	{
		return true;
	}
};

// 客户端用到的通用的GameInstanceSubSystem的基类。客户端上面的业务系统（as或者c++）可以从此类继承完成对应逻辑。
// 注意：如果有c++继承此类且还有as继承c++，那么c++中的子类的UClass必须带有“Abstract"这个关键字！！！
UCLASS(NotBlueprintable, Abstract, NotPlaceable, Transient, Meta = (NoBlueprintsOfChildren))
class NEONGAME_API UNeonGameInstanceSubsystemBase_Client : public UNeonGameInstSubsystemBase
{
	GENERATED_BODY()
	
protected:
	virtual bool NativeShouldCreateSystem(UObject* Outer) const override
	{
		return !CastChecked<UGameInstance>(Outer)->IsDedicatedServerInstance();
	}
};

// DedicatedServer上用到的通用的GameInstanceSubSystem的基类。Ds上面的业务系统（as或者c++）可以从此类继承完成对应逻辑。
// 注意：如果有c++继承此类且还有as继承c++，那么c++中的子类的UClass必须带有“Abstract"这个关键字！！！
UCLASS(NotBlueprintable, Abstract, NotPlaceable, Transient, Meta = (NoBlueprintsOfChildren))
class NEONGAME_API UNeonDsGameInstanceSubsystemBase_Ds : public UNeonGameInstSubsystemBase
{
	GENERATED_BODY()
	
protected:
	virtual bool NativeShouldCreateSystem(UObject* Outer) const override
	{
		return CastChecked<UGameInstance>(Outer)->IsDedicatedServerInstance();
	}
};

