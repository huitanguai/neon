#include "NeonClientScriptSystemMgr.h"
#include "Engine/GameInstance.h"
#include "Kismet/GameplayStatics.h"
#include "NeonOnline/NeonOnlineSubsystem.h"
#include "NeonSystems/NeonGSDK/NeonGSDKSubsystem.h"
#include "UMGExtCore/UIMgrSystem.h"
#include "Engine/GameViewportClient.h"
#include "Runtime/Engine/Public/ContentStreaming.h"
#include "Runtime/Core/Public/Misc/OutputDeviceMemory.h"
#include "Runtime/Core/Public/Serialization/MemoryWriter.h"
#include "Runtime/Engine/Classes/Engine/Engine.h"
#include "NeonSystems/NeonLogin/NeonLoginSubsystem.h"
#include "NeonSystems/PbHelper/PbHelperSubsystem.h"

#if WITH_EDITOR
#include "Editor.h"
#endif
#define DUMP_MEM_FILE 1

DECLARE_CYCLE_STAT(TEXT("ClientScriptMgr_Tick"), STAT_ClientScriptMgr_Tick, STATGROUP_Game);
DECLARE_CYCLE_STAT(TEXT("Neon_DumpMemoryInfo"), STAT_Neon_DumpMemoryInfo, STATGROUP_Game);

UNeonClientScriptSystemMgr::UNeonClientScriptSystemMgr(const FObjectInitializer& Initializer) : Super(Initializer)
{
	
}

bool UNeonClientScriptSystemMgr::IsClientSystemMgr() const
{
	// 这是一个客户端的System Mgr
	return true;
}

void UNeonClientScriptSystemMgr::Tick(float DeltaTime)
{
	SCOPE_CYCLE_COUNTER(STAT_ClientScriptMgr_Tick);
	
	// tick所有的sub script system!
	Super::Tick(DeltaTime);

	if (NativeOnlineSubSys != nullptr)
	{
		NativeOnlineSubSys->NeonTick(DeltaTime);
	}

	if(bEnableMemoryInfoTick)
	{
		DumpMemoryInfoTick(DeltaTime);
	}
}

void UNeonClientScriptSystemMgr::NativeOnGameInstanceInit()
{
	Super::NativeOnGameInstanceInit();
	
	ensureAlwaysMsgf(CppCallAsProxy != nullptr, TEXT("异常：客户端CppCallAsProxy对象未创建，游戏将无法正常运行"));
	
	CppCallAsProxy->ZYTestInClient(); // 测试用
}

void UNeonClientScriptSystemMgr::NativeOnStartScriptSystemMgr()
{
	Super::NativeOnStartScriptSystemMgr();

	// 注册回调监听游戏结束时机。
	auto GameViewportClient = GetGameInstance()->GetGameViewportClient();
	GameViewportClient->OnCloseRequested().AddUObject(this, &UNeonClientScriptSystemMgr::_OnGameViewportClose);

#if WITH_EDITOR
	if (GIsEditor)
	{
		FEditorDelegates::PrePIEEnded.AddUObject(this, &UNeonClientScriptSystemMgr::_OnPrePIEEnded);
	}
#endif

#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
	bEnableMemoryInfoTick = true;
#endif

}

void UNeonClientScriptSystemMgr::NativeOnShutdownScriptSystemMgr()
{
	Super::NativeOnShutdownScriptSystemMgr();

	auto UIMgrSys = UUIMgrSystem::GetInst(GetGameInstance());
	if (IsValid(UIMgrSys))
	{
		UIMgrSys->ShutdownUISystem();
	}

	auto GameViewportClient = GetGameInstance()->GetGameViewportClient();
	if (IsValid(GameViewportClient))
	{
		GameViewportClient->OnCloseRequested().RemoveAll(this);
	}

#if WITH_EDITOR
	if (GIsEditor)
	{
		FEditorDelegates::PrePIEEnded.RemoveAll(this);
	}
#endif

	bEnableMemoryInfoTick = false;
}

void UNeonClientScriptSystemMgr::NativeOnRegisterScriptSystem(UScriptSystemBase* ScriptSys)
{
	Super::NativeOnRegisterScriptSystem(ScriptSys);
	
	auto eSysTepe = ScriptSys->GetSystemType();
	if (eSysTepe == EScriptSysType::eNone) return;
	
	switch (eSysTepe)
	{
	case EScriptSysType::eNone:
		break;
	case EScriptSysType::eLoginSys:
		check(NativeLoginSys == nullptr); // ScriptType重复绑定?
		NativeLoginSys = Cast<UNeonLoginSubsystem>(ScriptSys);
		check(NativeLoginSys != nullptr);
		break;
	case EScriptSysType::eClientOnlineSys:
		check(NativeOnlineSubSys == nullptr);
		NativeOnlineSubSys = Cast<UNeonOnlineSubsystem>(ScriptSys);
		check(NativeOnlineSubSys != nullptr);
		break;
	case EScriptSysType::ePbHelperSys:
		check(NativePbHelperSys == nullptr);
		NativePbHelperSys = Cast<UPbHelperSubsystem>(ScriptSys);
		check(NativePbHelperSys != nullptr);
		break;
	case EScriptSysType::e3DModelShowSys:
		check(Native3DModelShowSys == nullptr);
		Native3DModelShowSys = Cast<UNeon3DModelShowSubSystem>(ScriptSys);
		check(Native3DModelShowSys != nullptr);
		
	default:break;
	}
}

void UNeonClientScriptSystemMgr::NativeOnUnregisterScriptSystem(UScriptSystemBase* ScriptSys)
{
	Super::NativeOnUnregisterScriptSystem(ScriptSys);
	
	auto eSysTepe = ScriptSys->GetSystemType();
	if (eSysTepe == EScriptSysType::eNone) return;

	switch (eSysTepe)
	{
	case EScriptSysType::eNone:
		break;
	case EScriptSysType::eLoginSys:
		NativeLoginSys = nullptr;
		break;
	case EScriptSysType::eClientOnlineSys:
		NativeOnlineSubSys = nullptr;
		break;
	case EScriptSysType::ePbHelperSys:
		NativePbHelperSys = nullptr;
		break;
	case EScriptSysType::e3DModelShowSys:
		Native3DModelShowSys = nullptr;
		break;
	default: 
		break;
	}
}

void UNeonClientScriptSystemMgr::_OnGameViewportClose(FViewport* InViewport)
{
	UE_LOG(LogTemp, Log, TEXT("UNeonClientScriptSystemMgr::_OnGameViewportClose()"));
	InternalRequestShutdownSystemMgr();
}

void UNeonClientScriptSystemMgr::_OnPrePIEEnded(const bool bIsSimulation)
{
	UE_LOG(LogTemp, Log, TEXT("UNeonClientScriptSystemMgr::_OnPrePIEEnded()"));
	InternalRequestShutdownSystemMgr();
}

UNeonClientScriptSystemMgr* UNeonClientScriptSystemMgr::Get(const UObject* WorldContextObject)
{
	auto GameInst = UGameplayStatics::GetGameInstance(WorldContextObject);
	if (!IsValid(GameInst) || GameInst->GetWorldContext() == nullptr) return nullptr;
	return GameInst->GetSubsystem<UNeonClientScriptSystemMgr>();
}

void UNeonClientScriptSystemMgr::DumpMemoryInfoTick(float DeltaTime)
{
	StreamingPoolCheckCurrent += DeltaTime;
	StreamingPoolCheckDumpCurrent += DeltaTime;
	if (StreamingPoolCheckCurrent > StreamingPoolCheckTimeGap)
	{
		StreamingPoolCheckCurrent = 0;
		if (IStreamingManager::Get().GetRenderAssetStreamingManagerPtr() == nullptr)
		{
			return;
		}
		// bytes
		int64 MemOver = IStreamingManager::Get().GetTextureStreamingManager().GetMemoryOverBudget();
		bool bShouldDumpTextureMemory = MemOver > 1024 && StreamingPoolCheckDumpCurrent > StreamingPoolCheckDumpTimeGap;
		// 超了缓存池
		if (bShouldDumpTextureMemory)
		{
			StreamingPoolCheckDumpCurrent = 0;
			DumpMemoryInfo();
		}
	}
}

void UNeonClientScriptSystemMgr::DumpMemoryInfo()
{
#if 0// Upgrade UE5.7 TODO: fixme Crash!
	SCOPE_CYCLE_COUNTER(STAT_Neon_DumpMemoryInfo);
	
	UE_LOG(LogTemp, Log, TEXT("UNeonClientScriptSystemMgr::DumpMemoryInfo start"));
	const int32 PreserveSize = 128 * 1024;
	const int32 BufferSize = 512 * 1024;
	const bool bSuppressEventTag = true;

#if DUMP_MEM_FILE // using file
	FString OutputFilePath = FPaths::Combine(*FPaths::ProjectSavedDir(), FString::Printf(TEXT("TextureMemory_%s.txt"), *FDateTime::Now().ToString()));
	OutputFilePath = FPaths::ConvertRelativePathToFull(OutputFilePath);
	FOutputDeviceFile DeviceOutput{ *OutputFilePath };
#else
	FOutputDeviceMemory DeviceOutput(PreserveSize, BufferSize, bSuppressEventTag);
#endif

	GEngine->Exec(NULL, TEXT("rhi.DumpMemory"), DeviceOutput);
	GEngine->Exec(NULL, TEXT("rhi.DumpResourceMemory"), DeviceOutput);
	GEngine->Exec(NULL, TEXT("ListTextures"), DeviceOutput);
	// GEngine->Exec(NULL, TEXT("ListTextures STREAMING"), DeviceOutput);
	// GEngine->Exec(NULL, TEXT("listtextures uncompressed"), DeviceOutput);

#if DUMP_MEM_FILE
	DeviceOutput.Flush();
	DeviceOutput.TearDown();
	
	// 利用gsdk上传文件
	NativeGsdkSys->UploadCustomFile(OutputFilePath);

#else
	TArray<uint8> Buffer;
	FMemoryWriter MemoryWriter(Buffer);
	DeviceOutput.Dump(MemoryWriter);

	if (static_cast<ANSICHAR>(Buffer.Last()) != '\0')
	{
		Buffer.Add('\0');
	}
	FString ConsoleCommandsDump(reinterpret_cast<ANSICHAR*>(Buffer.GetData()));
	if (IsValid(NativeGsdkSys))
	{
		ConsoleCommandsDump = TEXT("AAAAAAAAAAAAAAAAAAAA");
		auto DataLen = ConsoleCommandsDump.Len();
		TMap<FString, FString> EventData;
		EventData.Add(TEXT("data"), ConsoleCommandsDump);
		EventData.Add(TEXT("DeviceID"), NativeGsdkSys->GetDeviceID());
		//NativeGsdkSys->WriteTrackEvent(TEXT("NeonDumpMemoryInfo"), EventData);
	}

	/*TArray<FString> CommandList;
	ConsoleCommandsDump.ParseIntoArrayLines(CommandList);

	for (auto& LogInfo : CommandList)
	{
		UE_LOG(LogTemp, Log, TEXT("%s"), *LogInfo)
	}*/

#endif

	


	UE_LOG(LogTemp, Log, TEXT("UNeonClientScriptSystemMgr::DumpMemoryInfo finish"));
#endif
}