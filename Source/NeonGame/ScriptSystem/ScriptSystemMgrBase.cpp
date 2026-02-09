#include "ScriptSystemMgrBase.h"
#include "ScriptSystem/ScriptSystemBase.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/GameInstance.h"
#include "Engine/AssetManager.h"
#include "DataRegistrySubsystem.h"
#include "TimerManager.h"
#include "Engine/World.h"
#include "Misc/PackageName.h"
#include "Misc/CoreDelegates.h"
#include "GameDelegates.h"
#include "NeonSystems/NeonGameInstSubSystemBase/NeonGameInstSubsystemBase.h"

#define LOCTEXT_NAMESPACE "ScriptSystemMgr"

UScriptSystemMgrBase::UScriptSystemMgrBase(const FObjectInitializer& Initializer) 
	: Super(), 
	FTickableGameObject(IsTemplate() ? ETickableTickType::Never : ETickableTickType::NewObject)
{
	_AllCreatedSubSystems.Reserve(1000);
	_Type2Sys.Reserve(1000);
	
	// 自行决定何时可以tick。
	SetTickableTickType(ETickableTickType::Conditional);
}

bool UScriptSystemMgrBase::IsStarted() const
{
	return _bIsMgrSystemStarted;
}

bool UScriptSystemMgrBase::IsDestroyed() const
{
	return bIsDestroyed;
}

void UScriptSystemMgrBase::RegisterAndInitSubScriptSystem(const FName& SystemName, UScriptSystemBase* SubScriptSystem, EScriptSysType eSystemType)
{
	if (SystemName.IsNone())
	{
		UE_LOG(LogTemp, Error, TEXT("异常:UScriptSystemMgrBase::RegisterAndInitSubScriptSystem(), System名称为空"));
		return;
	}
	if (!IsValid(SubScriptSystem) || !SubScriptSystem->IsValidLowLevel())
	{
		UE_LOG(LogTemp, Error, TEXT("异常:UScriptSystemMgrBase::RegisterAndInitSubScriptSystem(), System：%s状态异常!"), *(SystemName.ToString()));
		return;
	}
	if (!_bCanCreateSubSystem)
	{
		UE_LOG(LogTemp, Error, TEXT("异常:UScriptSystemMgrBase::RegisterAndInitSubScriptSystem(Name:'%s')只能在MgrSystemStart()回调流程中才能调用，禁止在其他时机动态创建SubSystem!"), *(SystemName.ToString()));
		return;
	}
	
	if (_AllCreatedSubSystems.Contains(SubScriptSystem))
	{
		UE_LOG(LogTemp, Error, TEXT("异常:UScriptSystemMgrBase::RegisterAndInitSubScriptSystem(Name:'%s'), SubSystem已经注册过了，不能重复注册!"), *(SystemName.ToString()));
		return;
	}
	
	SubScriptSystem->_RequestInit(this, SystemName, eSystemType, _AllCreatedSubSystems.Num(), IsClientSystemMgr());
	check(SystemName == SubScriptSystem->GetSystemName());
	_AllCreatedSubSystems.Add(SubScriptSystem);
	if (eSystemType != EScriptSysType::eNone)
	{
		ensureAlwaysMsgf(!_Type2Sys.Contains(eSystemType), TEXT("错误:禁止为类型'%s'绑定多个system！"), *UEnum::GetValueAsString(eSystemType));
		_Type2Sys.Add(eSystemType, SubScriptSystem);
	}

	NativeOnRegisterScriptSystem(SubScriptSystem);
	
	//UE_LOG(LogTemp, Log, TEXT("UScriptSystemMgrBase::RegisterAndInitSubScriptSystem, SysName:%s, ClsName:%s"), *(SubScriptSystem->ToString()), *(SubScriptSystem->GetClass()->GetName()));
	return;
}

void UScriptSystemMgrBase::RequestRegisterAllScriptSystem()
{
	if (IsDestroyed())
	{
		UE_LOG(LogTemp, Error, TEXT("UScriptSystemMgrBase::RequestRegisterAllScriptSystem, SystemMgr已经销毁，不应该调用此接口!"));
		return;
	}
	
	UE_LOG(LogTemp, Log, TEXT("UScriptSystemMgrBase::RequestRegisterAllScriptSystem, start"));
	
	_bCanCreateSubSystem = true;
	BP_OnRequestRegisterAllScriptSystem();
	_bCanCreateSubSystem = false;
	
	// 子系统依次注册后，再将全部的子系统回调一次，解决项目中的环形依赖的问题。
	for (auto& ScriptSys : _AllCreatedSubSystems)
	{
		ScriptSys->_OnAllScriptSysInit();
	}
	
	UE_LOG(LogTemp, Log, TEXT("UScriptSystemMgrBase::RequestRegisterAllScriptSystem, end, CurSysCount:%d, TypedSysCount:%d"), _AllCreatedSubSystems.Num(), _Type2Sys.Num());
}

void UScriptSystemMgrBase::RequestDestroyAllScriptSystem()
{
	UE_LOG(LogTemp, Log, TEXT("UScriptSystemMgrBase::RequestDestroyAllScriptSystem, start, CurSysCount:%d, TypedSysCount:%d"), _AllCreatedSubSystems.Num(), _Type2Sys.Num());
	
	// 【自动】逆序销毁全部的SubSystem.
	while (_AllCreatedSubSystems.Num() > 0)
	{
		TObjectPtr<UScriptSystemBase> PendingDelSys = _AllCreatedSubSystems.Pop(EAllowShrinking::No); // 逆序
		EScriptSysType eSysType = PendingDelSys->GetSystemType();
		if (eSysType != EScriptSysType::eNone)
		{
			_Type2Sys.Remove(eSysType);
		}
		
		NativeOnUnregisterScriptSystem(PendingDelSys);
		PendingDelSys->_RequestDestroy();
		
		//UE_LOG(LogTemp, Log, TEXT("UScriptSystemMgrBase::UnRegAndDestroySubScriptSystem, SysName:%s, ClsName:%s"), *(PendingDelSys->ToString()), *(PendingDelSys->GetClass()->GetName()));
	}
	_AllCreatedSubSystems.Reset();
	
	// 回调as类
	BP_OnRequestDestroyAllScriptSystem();
	
	UE_LOG(LogTemp, Log, TEXT("UScriptSystemMgrBase::RequestDestroyAllScriptSystem, end."));
}

void UScriptSystemMgrBase::_OnPreExit()
{
	UE_LOG(LogTemp, Log, TEXT("UScriptSystemMgrBase::_OnPreExit"));
	InternalRequestShutdownSystemMgr();
}

void UScriptSystemMgrBase::_OnEnginePreExit()
{
	UE_LOG(LogTemp, Log, TEXT("UScriptSystemMgrBase::_OnEnginePreExit"));
	InternalRequestShutdownSystemMgr();
}

void UScriptSystemMgrBase::_OnApplicationPreTerminate()
{
	UE_LOG(LogTemp, Log, TEXT("UScriptSystemMgrBase::_OnApplicationPreTerminate"));
	if (IsInGameThread())
	{
		InternalRequestShutdownSystemMgr();
	}
}

void UScriptSystemMgrBase::_OnGameExit()
{
	UE_LOG(LogTemp, Log, TEXT("UScriptSystemMgrBase::_OnGameExit"));
	InternalRequestShutdownSystemMgr();
}

void UScriptSystemMgrBase::_OnNewWorldIsCreated(const UWorld::FActorsInitializedParams& Params)
{
	// 第一个world创建上做system start。
	if (!IsDestroyed() && !IsStarted())
	{
		_StartSystemMgr(const_cast<UWorld*>(Params.World));
	}
	
	// 监听每一个World的BeginPlay/EndPlay。
	Params.World->OnWorldPreBeginPlay.AddUObject(this, &UScriptSystemMgrBase::_OnWorldPreBeginPlay);
	Params.World->GetOnBeginPlayEvent().AddUObject(this, &UScriptSystemMgrBase::_OnWorldPlayStatusChanged);
}

void UScriptSystemMgrBase::_StartSystemMgr(UWorld* StartFromWorld)
{
	if (bIsDestroyed) return;
	
	if (IsValid(StartFromWorld))
	{
		// 监听引擎的多种退出时机，确保ScriptSystemMgr能尽可能早的执行shutdown!
		FCoreDelegates::OnPreExit.AddUObject(this, &UScriptSystemMgrBase::_OnPreExit);
		FCoreDelegates::OnEnginePreExit.AddUObject(this, &UScriptSystemMgrBase::_OnEnginePreExit);
		FCoreDelegates::GetApplicationWillTerminateDelegate().AddUObject(this, &UScriptSystemMgrBase::_OnApplicationPreTerminate);
		FGameDelegates::Get().GetExitCommandDelegate().AddUObject(this, &UScriptSystemMgrBase::_OnGameExit);
		
		GetGameInstance()->ForEachSubsystem<UNeonGameInstSubsystemBase>([StartFromWorld](UNeonGameInstSubsystemBase* NeonSubSystem)->void
		{
			NeonSubSystem->HandleOnScriptSystemMgrStartEvent(StartFromWorld);
		});
	
		BP_OnScriptSystemMgrStart(StartFromWorld);
	
		// 等script system注册完成后再回调子类
		NativeOnStartScriptSystemMgr();
		
		_bIsMgrSystemStarted = true;
	}
	else
	{
		UE_LOG(LogTemp, Error, TEXT("%s::_StartSystemMgr(), invalid start world!!!"), *(GetClass()->GetName()));
	}
}

void UScriptSystemMgrBase::_OnWorldPreBeginPlay()
{
	if (IsDestroyed()) return;
	
	UWorld* CurWorld = GetGameInstance()->GetWorld();
	if (IsValid(CurWorld))
	{
		CurWorld->OnWorldPreBeginPlay.RemoveAll(this);
		
		UE_LOG(LogTemp, Log, TEXT("%s::_OnWorldPreBeginPlay(), world:%s!!!"), *(GetClass()->GetName()), *(CurWorld->GetName()));
		
		// 通知其他的NeonGameInstanceSubSystem。
		GetGameInstance()->ForEachSubsystem<UNeonGameInstSubsystemBase>([CurWorld](UNeonGameInstSubsystemBase* NeonSubSystem)->void
		{
			NeonSubSystem->HandleOnPreWorldBeginPlayEvent(CurWorld);
		});
		
		// 先通知sys mgr
		BP_OnPreWorldBeginPlay(CurWorld);
		
		// 再通知Sub system
		for (auto& ScriptSys : _AllCreatedSubSystems)
		{
			ScriptSys->NativeOnPreWorldBeginPlay(CurWorld);
			ScriptSys->BP_OnPreWorldBeginPlay(CurWorld);
		}

		_bIsWorldInPlaying = true;
	}
}

void UScriptSystemMgrBase::_OnWorldPlayStatusChanged(bool bIsBeginNotEndPlay)
{
	if (bIsBeginNotEndPlay) // 此时其实是World.OnBeginPlay
	{
		// World.OnBeginPlay(true)是begin play
	}
	else 
	{
		// World.OnBeginPlay(false)是EndPlay.
		UWorld* PendingDeleteWorld = GetGameInstance()->GetWorld();
		if (IsValid(PendingDeleteWorld) && _bIsWorldInPlaying)
		{
			_bIsWorldInPlaying = false;

			PendingDeleteWorld->GetOnBeginPlayEvent().RemoveAll(this);
			
			// 通知其他的NeonGameInstanceSubSystem。
			GetGameInstance()->ForEachSubsystem<UNeonGameInstSubsystemBase>([PendingDeleteWorld](UNeonGameInstSubsystemBase* NeonSubSystem)->void
			{
				NeonSubSystem->HandleOnPostWorldEndPlayEvent(PendingDeleteWorld);
			});
			
			// 先通知SystemMgr
			BP_OnPostWorldEndPlay(PendingDeleteWorld);
		
			// 再通知Sub system
			for (auto& ScriptSys : _AllCreatedSubSystems)
			{
				ScriptSys->NativeOnPostWorldEndPlay(PendingDeleteWorld);
				ScriptSys->BP_OnPostWorldEndPlay(PendingDeleteWorld);
			}
		}
	}
}

void UScriptSystemMgrBase::InternalRequestShutdownSystemMgr()
{
	check(IsInGameThread());

	// 防重入
	if (bIsDestroyed) return;

	UE_LOG(LogTemp, Log, TEXT("%s::InternalRequestShutdownSystemMgr() start!"), *(GetClass()->GetName()));
	
	FWorldDelegates::OnWorldInitializedActors.RemoveAll(this);
	
	UWorld* CurWorld = GetGameInstance()->GetWorld();
	if (IsValid(CurWorld))
	{
		CurWorld->OnWorldPreBeginPlay.RemoveAll(this);
		CurWorld->GetOnBeginPlayEvent().RemoveAll(this);

		// 强行补一下WorldEndPlay的回调。
		if (_bIsWorldInPlaying)
		{
			_OnWorldPlayStatusChanged(false);
		}
	}

	// 注册转地图相关的回调
	FCoreUObjectDelegates::PreLoadMap.RemoveAll(this);
	FCoreUObjectDelegates::PostLoadMapWithWorld.RemoveAll(this);

	FCoreDelegates::OnPreExit.RemoveAll(this);
	FCoreDelegates::OnEnginePreExit.RemoveAll(this);
	FCoreDelegates::GetApplicationWillTerminateDelegate().RemoveAll(this);
	FGameDelegates::Get().GetExitCommandDelegate().RemoveAll(this);

	FWorldDelegates::OnWorldPreActorTick.RemoveAll(this);

	bIsDestroyed = true;
	
	// 回调子类及as脚本。
	NativeOnShutdownScriptSystemMgr();
	BP_OnScriptSystemMgrShutdown();
	
	// 保底：销毁所有的子system。
	RequestDestroyAllScriptSystem();
	
	// 通知NeonGameInst生命周期结束。
	GetGameInstance()->ForEachSubsystem<UNeonGameInstSubsystemBase>([](UNeonGameInstSubsystemBase* NeonSubSystem)->void
	{
		NeonSubSystem->HandleOnScriptSystemMgrShutdownEvent();
	});

	OnScriptSystemMgrShutdown.Broadcast(); // notify

	UE_LOG(LogTemp, Log, TEXT("%s::RequestShutdownSystemMgr() finish!"), *(GetClass()->GetName()));
}

bool UScriptSystemMgrBase::IsClientSystemMgr() const
{
	ensureAlwaysMsgf(false, TEXT("子类应该override此函数，用函数返回值标记此Mgr是客户端还是Ds!!!"));
	return false;
}

#pragma region GameInstanceSubsystem接口
void UScriptSystemMgrBase::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	
	BP_OnGameInstanceInit();

	NativeOnGameInstanceInit();

	FWorldDelegates::OnWorldInitializedActors.AddUObject(this, &UScriptSystemMgrBase::_OnNewWorldIsCreated);
}

void UScriptSystemMgrBase::Deinitialize()
{
	if (!IsDestroyed())
	{
		UE_LOG(LogTemp, Warning, TEXT("UScriptSystemMgrBase::Deinitialize()调用时，ScriptSystemMgr尚未shutdown, This:%s!"), *(GetName()));
		InternalRequestShutdownSystemMgr();
	}
	
	NativeOnGameInstanceDeInit();
	
	BP_OnGameInstanceDeInit();

	Super::Deinitialize();
}

bool UScriptSystemMgrBase::ShouldCreateSubsystem(UObject* Outer) const
{
	bool IsDsEnv = CastChecked<UGameInstance>(Outer)->IsDedicatedServerInstance();
	return IsClientSystemMgr() != IsDsEnv;
}
#pragma endregion

#pragma region Tick
void UScriptSystemMgrBase::Tick(float DeltaTimeSec)
{
	for (auto & SubSystem : _AllCreatedSubSystems)
	{
		if (SubSystem->IsTickable())
		{
			SubSystem->_OnTick(DeltaTimeSec);
		}
	}
}

bool UScriptSystemMgrBase::IsTickable() const
{
	return _bIsMgrSystemStarted && !bIsDestroyed;
}

TStatId UScriptSystemMgrBase::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UGameScritSystemMgr, STATGROUP_Tickables);
}

#pragma endregion

#undef LOCTEXT_NAMESPACE
