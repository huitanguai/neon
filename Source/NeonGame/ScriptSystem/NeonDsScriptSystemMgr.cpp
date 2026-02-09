
#include "NeonDsScriptSystemMgr.h"
#include "Engine/GameInstance.h"
#include "Kismet/GameplayStatics.h"
#include "NeonDsLogic/NeonDsLogicSubsystem.h"
#include "NeonSystems/NeonInteractDevice/NeonInteractDeviceSubsystem.h"
#include "NeonSystems/PbHelper/PbHelperSubsystem.h"

#if WITH_EDITOR
#include "Editor.h"
#endif

DECLARE_CYCLE_STAT(TEXT("ClientScriptMgr_Tick"), STAT_DSScriptMgr_Tick, STATGROUP_Game);

UNeonDsScriptSystemMgr::UNeonDsScriptSystemMgr(const FObjectInitializer& Initializer) : Super(Initializer)
{
	
}

bool UNeonDsScriptSystemMgr::IsClientSystemMgr() const
{
	// 这是一个ds上的mgr
	return false;
}
void UNeonDsScriptSystemMgr::Tick(float DeltaTime)
{
	SCOPE_CYCLE_COUNTER(STAT_DSScriptMgr_Tick);
	if (NativeDsLogicsys != nullptr)
	{
		NativeDsLogicsys->NeonTick(DeltaTime);
	}
	Super::Tick(DeltaTime);
}

void UNeonDsScriptSystemMgr::NativeOnGameInstanceInit()
{
	Super::NativeOnGameInstanceInit();
	
	ensureAlwaysMsgf(CppCallAsProxy != nullptr, TEXT("异常：ds服务器上CppCallAsProxy对象未创建，游戏将无法正常运行"));
	
	CppCallAsProxy->ZYTestInDs(); // 测试用
}

void UNeonDsScriptSystemMgr::NativeOnStartScriptSystemMgr()
{
	Super::NativeOnStartScriptSystemMgr();

#if WITH_EDITOR
	if (GIsEditor)
	{
		FEditorDelegates::PrePIEEnded.AddUObject(this, &UNeonDsScriptSystemMgr::_OnPrePIEEnded);
	}
#endif
}

void UNeonDsScriptSystemMgr::NativeOnShutdownScriptSystemMgr()
{
	Super::NativeOnShutdownScriptSystemMgr();

#if WITH_EDITOR
	if (GIsEditor)
	{
		FEditorDelegates::PrePIEEnded.RemoveAll(this);
	}
#endif
}

void UNeonDsScriptSystemMgr::NativeOnRegisterScriptSystem(UScriptSystemBase* ScriptSys)
{
	Super::NativeOnRegisterScriptSystem(ScriptSys);
	
	auto eSysTepe = ScriptSys->GetSystemType();
	if (eSysTepe == EScriptSysType::eNone) return;
	
	switch (eSysTepe)
	{
	case EScriptSysType::eDsLogicSys:
		check(NativeDsLogicsys == nullptr); // ScriptType重复绑定?
		NativeDsLogicsys = Cast<UNeonDsLogicSubsystem>(ScriptSys);
		check(NativeDsLogicsys != nullptr);
		break;
	case EScriptSysType::eInteractDeviceSys:
		check(NativeInteractDevicesys == nullptr);
		NativeInteractDevicesys = Cast<UNeonInteractDeviceSubsystem>(ScriptSys);
		check(NativeInteractDevicesys != nullptr);
		break;
	case EScriptSysType::ePbHelperSys:
		check(NativePbHelperSys == nullptr);
		NativePbHelperSys = Cast<UPbHelperSubsystem>(ScriptSys);
		check(NativePbHelperSys != nullptr);
		break;
	default:
		break;
	}
	
}

void UNeonDsScriptSystemMgr::NativeOnUnregisterScriptSystem(UScriptSystemBase* ScriptSys)
{
	Super::NativeOnUnregisterScriptSystem(ScriptSys);
	
	auto eSysTepe = ScriptSys->GetSystemType();
	if (eSysTepe == EScriptSysType::eNone) return;
	
	switch (eSysTepe)
	{
	case EScriptSysType::eDsLogicSys:
		NativeDsLogicsys = nullptr;
		break;
	case EScriptSysType::eInteractDeviceSys:
		NativeInteractDevicesys = nullptr;
		break;
	case EScriptSysType::ePbHelperSys:
		NativePbHelperSys = nullptr;
		break;
	default:
		break;
	}
	
}

void UNeonDsScriptSystemMgr::_OnPrePIEEnded(const bool bIsSimulation)
{
	UE_LOG(LogTemp, Log, TEXT("UNeonDsScriptSystemMgr::_OnPrePIEEnded()"));
	InternalRequestShutdownSystemMgr();
}

UNeonDsScriptSystemMgr* UNeonDsScriptSystemMgr::Get(const UObject* WorldContextObject)
{
	auto GameInst = UGameplayStatics::GetGameInstance(WorldContextObject);
	if (!IsValid(GameInst) || GameInst->GetWorldContext() == nullptr) return nullptr;
	return GameInst->GetSubsystem<UNeonDsScriptSystemMgr>();
}

