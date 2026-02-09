#pragma once

#include "CoreMinimal.h"
#include "ScriptSystemBase.h"
#include "Containers/Ticker.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Engine/AssetManager.h"
#include "TimerManager.h"
#include "Engine/StreamableManager.h"
#include "Tickable.h"
#include "Engine/EngineTypes.h"
#include "Engine/EngineBaseTypes.h"
#include "Engine/World.h"
#include "ScriptSystem/ScriptSystemDefine.h"


#include "ScriptSystemMgrBase.generated.h"


class FSubsystemCollectionBase;
class UScriptSystemBase;
class UWorld;

// 管理所有的ScriptSystemBase对象，client和ds的共同基类，用于管理多个ScriptSystemBase对象。
UCLASS(Abstract, Transient, BlueprintType, NotPlaceable)
class NEONGAME_API UScriptSystemMgrBase : public UGameInstanceSubsystem, public FTickableGameObject
{
	GENERATED_BODY()

public:
	UScriptSystemMgrBase(const FObjectInitializer& Initializer);

	// 标记引擎启动到此Mgr开始运作之前的状态。
	bool IsStarted() const;
	
	bool IsDestroyed() const;
	virtual bool IsClientSystemMgr() const;
	
#pragma region GameInstanceSubsystem接口
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void Deinitialize() override;
#pragma endregion

#pragma region Tick
	virtual void Tick(float DeltaTimeSec) override;
	virtual bool IsTickable() const override;
	virtual TStatId GetStatId() const override;
#pragma endregion

	FSimpleMulticastDelegate OnScriptSystemMgrShutdown; // 对外的delegate，方便其他系统监听到SystemMgr的shutdown事件。
protected:
	// 让C++子类可以被调用到。
	virtual void NativeOnGameInstanceInit() {}
	virtual void NativeOnStartScriptSystemMgr() {}
	virtual void NativeOnRegisterScriptSystem(UScriptSystemBase *ScriptSys) {}
	virtual void NativeOnUnregisterScriptSystem(UScriptSystemBase *ScriptSys) {}
	virtual void NativeOnShutdownScriptSystemMgr() {}
	virtual void NativeOnGameInstanceDeInit() {}
	
	UFUNCTION(BlueprintImplementableEvent)
	void BP_OnGameInstanceInit();
	
	// ScriptSystemMgr启动时的回调【只会调用一次】。
	// 回调的执行时机：World::OnWorldInitializedActors.
	// 注意此时：1，World中的Actor已经完成了创建（但是还没有Actor.BeginPlay). [客户端] LocalPlayer及GameViewportClient都已经创建及初始化完毕，但是此时还没有PlayerController!
	// 2，此步骤执行后才会创建PlayerController，[客户端：然后是UI系统初始化完成]，然后是WorldSubSystem.OnWorldBeginPlay()，然后是BP_OnWorldPreBeginPlay()，然后是Actor.BeginPlay
	UFUNCTION(BlueprintImplementableEvent)
	void BP_OnScriptSystemMgrStart(const UWorld* StartFromWorld);
	
	// OnRequestRegisterAllScriptSystem回调中需要完全部的SubSystem的创建。按序创建，注意SubSystem之间的依赖关系。【游戏中会出现多次调用的情况】
	UFUNCTION(BlueprintImplementableEvent)
	void BP_OnRequestRegisterAllScriptSystem();
	
	// 完成初始化或者转场景后World BeginPlay时会调用此处。注意: 1，Actor.BeginPlay()在此流程之后。2，游戏中会多次调用到此处。
	UFUNCTION(BlueprintImplementableEvent)
	void BP_OnPreWorldBeginPlay(UWorld* CurWorld);
	
	// 退出游戏或者转场景前会调用到此处。注意：1，Actor.EndPlay()及WorldSubSystem.OnWorldEndPlay()流程均在此回调之前发生，PlayerController也已经销毁了。2, GameInstance->GetWorld()能够获取到当前World。 3，游戏中会多次调用到此处。
	UFUNCTION(BlueprintImplementableEvent)
	void BP_OnPostWorldEndPlay(UWorld* PendingRemoveWorld);
	
	// 用于通知客户端已经完成对所有的ScriptSystem的清理工作。和BP_OnRequestRegisterAllScriptSystem成套使用。【游戏中会出现多次调用的情况】
	UFUNCTION(BlueprintImplementableEvent)
	void BP_OnRequestDestroyAllScriptSystem();
	
	// MgrSystem销毁之前的回调。 注意：所有的SubScriptSystem在此回调之前已经自动调用了销毁流程。
	UFUNCTION(BlueprintImplementableEvent)
	void BP_OnScriptSystemMgrShutdown();
	
	UFUNCTION(BlueprintImplementableEvent)
	void BP_OnGameInstanceDeInit();

public:
	// as脚本中向C++注册subsystem实例。subsystem定义在as，as限制对象生成只能是在as脚本中。
	// 注意：显示指定一个非None的SystemType时，可以在C++中根据此Type将system对象实例查找出来。
	UFUNCTION(BlueprintCallable)
	void RegisterAndInitSubScriptSystem(const FName& SystemName, UScriptSystemBase * SubScriptSystem, EScriptSysType eSystemType = EScriptSysType::eNone);
	
	// 根据类型查找指定的System
	template<typename TScriptSysType = UScriptSystemBase>
	TScriptSysType* GetScriptSysByType(EScriptSysType eSysType, bool bLogErrorIfFailed = true)
	{
		if (eSysType == EScriptSysType::eNone)
		{
			UE_LOG(LogTemp, Error, TEXT("GetScriptSysByType: eSysType is None"));
			return nullptr;
		}
		
		auto* SysPtr = _Type2Sys.Find(eSysType);
		if (SysPtr != nullptr)
		{
			if (TScriptSysType* RetType = Cast<TScriptSysType>(*SysPtr))
			{
				return RetType;
			}
			if (bLogErrorIfFailed)
			{
				UE_LOG(LogTemp, Error, TEXT("GetScriptSysByType查找成功但类型转换失败，type:%s， System类型:%s, 目标类型:%s"), *UEnum::GetValueAsString(eSysType), *((*SysPtr)->GetClass()->GetName()), *(TScriptSysType::StaticClass()->GetName()));
			}
			return nullptr;
		}
		
		if (bLogErrorIfFailed)
		{
			if (!IsStarted())
			{
				UE_LOG(LogTemp, Error, TEXT("GetScriptSysByType查找失败，SystemMgr尚未初始化完成，指定type:%s对应的ScriptSys或许尚未创建"), *UEnum::GetValueAsString(eSysType));
			}
			else if (IsDestroyed())
			{
				UE_LOG(LogTemp, Error, TEXT("GetScriptSysByType查找失败，SystemMgr已经销毁，指定type:%s对应的ScriptSys或许已经销毁了"), *UEnum::GetValueAsString(eSysType));
			}
			else
			{
				UE_LOG(LogTemp, Error, TEXT("GetScriptSysByType查找失败，指定type:%s对应的ScriptSys不存在(未创建)"), *UEnum::GetValueAsString(eSysType));
			}
		}
		
		return nullptr;
	}
	
protected:
	// 系统是否已经销毁。
	UPROPERTY(Transient, BlueprintReadOnly, ScriptReadOnly, meta = (AllowPrivateAccess = "true"))
	bool bIsDestroyed = false;
	
	UFUNCTION(BlueprintCallable)
	void RequestRegisterAllScriptSystem();
	
	UFUNCTION(BlueprintCallable)
	void RequestDestroyAllScriptSystem();

private:
	UPROPERTY(Transient)
	TArray<TObjectPtr<UScriptSystemBase>> _AllCreatedSubSystems;
	
	UPROPERTY(Transient)
	TMap<EScriptSysType, TObjectPtr<UScriptSystemBase>> _Type2Sys;

	void _OnPreExit();
	void _OnEnginePreExit();
	void _OnApplicationPreTerminate();
	void _OnGameExit();
	
	bool _bIsMgrSystemStarted = false;
	bool _bCanCreateSubSystem = false;
	bool _bIsWorldInPlaying = false;
	
	void _OnNewWorldIsCreated(const UWorld::FActorsInitializedParams& Params);
	void _StartSystemMgr(UWorld* StartFromWorld);
	void _OnWorldPreBeginPlay();
	void _OnWorldPlayStatusChanged(bool bIsBeginNotEndPlay);
protected:
	void InternalRequestShutdownSystemMgr();
};
