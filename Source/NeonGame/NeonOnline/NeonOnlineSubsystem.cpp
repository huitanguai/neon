
#include "NeonOnlineSubsystem.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "LibeventRuntime/Public/LuaBuff.h"
#include "SocketSubsystem.h"
#include "Interfaces/IPv4/IPv4Address.h"
#include "Interfaces/IPv4/IPv4Endpoint.h"
#include "ScriptSystem/NeonClientScriptSystemMgr.h"
#include "ProtobufMesg/ProtoCpp/login.pb.h"
#include "ProtobufMesg/ProtoCpp/msg_id.pb.h"
#include "NeonGame/Tools/NeonBlueprintFunctionLibrary.h"
#include "NeonSystems/NeonPacketHandler/NeonPacketManager.h"
#include "neon_client.h"
#include "NeonSystems/PbHelper/PbHelperSubsystem.h"

DEFINE_LOG_CATEGORY_STATIC(ClientConnectSys, Log, All)

static bool bShowPbMesgLog = true;
#if !UE_BUILD_SHIPPING
FAutoConsoleVariableRef CVarShowPbMesgLog(
	TEXT("PbHelper.ShowPbMesgLog"),
	bShowPbMesgLog,
	TEXT("Show detail log when send or receive a protobuf message"));
#endif

FHeartbeatWorker::FHeartbeatWorker(UNeonOnlineSubsystem *OnlineSubsystem):StopTaskCounter(0)
{
	check(IsValid(OnlineSubsystem));
	_ClientOnlineSysPtr = OnlineSubsystem;
	
	_Thread.Reset(FRunnableThread::Create(this, TEXT("ClientHeartbeatWork"), 128*1024, TPri_Highest));
}

FHeartbeatWorker::~FHeartbeatWorker()
{
	StopTaskCounter.Increment();
	// if (_Thread.IsValid())
	// {
	// 	_Thread->WaitForCompletion();
	// }
	_Thread.Reset();
}

void FHeartbeatWorker::_OnTickToSendMsg()
{
	if (_ClientOnlineSysPtr.IsValid())
	{
		// 注意：这里是非主线程环境。
		_ClientOnlineSysPtr->SendHeartbeatMsgToGameServer();
	}
	else
	{
		StopTaskCounter.Increment();
	}
}

void FHeartbeatWorker::Stop()
{
	StopTaskCounter.Increment();
}

uint32 FHeartbeatWorker::Run()
{
	const float IntervalSeconds = 5.0f;
	
	FPlatformProcess::Sleep(0.5f); // 初始先sleep一下，避免和主线程的立即发送冲突。

	while (StopTaskCounter.GetValue() == 0)
	{
		_OnTickToSendMsg();

		// 睡眠 5 秒
		FPlatformProcess::Sleep(IntervalSeconds);
	}

	return 0;
}


UNeonOnlineSubsystem::UNeonOnlineSubsystem(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	m_session_id = 0;
	m_connect_id = 0;
	m_connect_ip = FString();
	m_connect_port = 0;
}


void UNeonOnlineSubsystem::OnNativeInited()
{
	Super::OnNativeInited();
	
	_CachedPbHelperSys = UPbHelperSubsystem::Get(GetGameInstance());
	ensureAlwaysMsgf(_CachedPbHelperSys != nullptr, TEXT("异常:PbHelperSys应该在此Sys之前完成初始化!"));
}

void UNeonOnlineSubsystem::OnNativeDestroy()
{
	_HeartbeatWorker.Reset(); // 释放线程。
	
	CloseTcpConnect();
	
	_CachedPbHelperSys = nullptr;
	Super::OnNativeDestroy();
}

UNeonOnlineSubsystem* UNeonOnlineSubsystem::Get(const UObject* WorldContextObject)
{
	if (UNeonClientScriptSystemMgr* ClientSystemMgr = UNeonClientScriptSystemMgr::Get(WorldContextObject))
	{
		return ClientSystemMgr->GetNativeOnlineSubSys();
	}
	return nullptr;
}

void UNeonOnlineSubsystem::NeonTick(float DeltaTime)
{
	if (IsDestroyed()) return;

	NEON_SDK::neon_poll_once();
}

void UNeonOnlineSubsystem::SendHeartbeatMsgToGameServer()
{
	if (IsDestroyed()) return;
	if (IsConnected2GameServer())
	{
		// 心跳包暂时是空的，
		PBMsg::C2SHeartbeatMsg HeartbeatMsg;
	
		uint32 MesgID = PBMsg::MsgId::MSG_ID_C2SHeartbeatMsg;
		SendProtobufMessage(MesgID, &HeartbeatMsg);
	}
}

bool UNeonOnlineSubsystem::StartConnectToGameServer(const FString& InAddr, const int32 InPort)
{
	// Generate IPv4 address
	FIPv4Address IPAddr;
	if (!FIPv4Address::Parse(InAddr, IPAddr))
	{
		UE_LOG(ClientConnectSys, Error, TEXT("%hs, couldn't parse the address: %s"), __FUNCTION__, *InAddr);
		return false;
	}
	
	// Generate internet address
	TSharedPtr<FInternetAddr> _NewGameServerIpAddr = ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM)->CreateInternetAddr().ToSharedPtr();
	_NewGameServerIpAddr->SetIp(IPAddr.Value);
	_NewGameServerIpAddr->SetPort(InPort);

	if(!_NewGameServerIpAddr->IsValid() || !_NewGameServerIpAddr->IsPortValid(InPort))
	{
		UE_LOG(ClientConnectSys, Error, TEXT("%hs, invalid ip:%s or port:%d"), __FUNCTION__, *InAddr, InPort);
		return false;
	}
	
	CloseTcpConnect(); // 先关闭现有链接
	
	m_connect_id = 0;
	m_session_id = NEON_SDK::neon_client_init();
	m_connect_ip = InAddr.TrimStartAndEnd();
	m_connect_port = InPort;

	UE_LOG(ClientConnectSys, Log, TEXT("%hs, m_session_id: %d, IpAddr:%s:%d"), __FUNCTION__, m_session_id, *m_connect_ip, m_connect_port);

	NEON_SDK::NeonNetEventCallback cb;
	cb.on_connected = [this](uint32_t conn_id) {
		OnConnected(conn_id);
	};
	cb.on_connect_fail = [this](uint32_t conn_id, int errcode) {
		OnConnectFail(conn_id, errcode);
	};
	cb.on_recv = [this](uint32_t conn_id, uint32_t cmd, const char* data, uint32_t len) {
		OnMessage(conn_id, cmd, data, len);
	};
	cb.on_close = [this](uint32_t conn_id) {
		OnClose(conn_id);
	};

	NEON_SDK::neon_register_net_callback(cb, m_session_id);
	
	return NEON_SDK::neon_new_tcp_connect(TCHAR_TO_UTF8(*InAddr), InPort, m_session_id) != 0;
}

bool UNeonOnlineSubsystem::IsConnected2GameServer() const
{
	return m_connect_id != 0;
}

bool UNeonOnlineSubsystem::IsConnectedTo(const FString& InAddr, const int32 InPort) const
{
	if (IsConnected2GameServer())
	{
		return m_connect_ip == InAddr.TrimStartAndEnd() && m_connect_port == InPort;
	}
	
	return false;
}

void UNeonOnlineSubsystem::CloseTcpConnect()
{
	if (m_session_id != 0)
	{
		UE_LOG(ClientConnectSys, Log, TEXT("%hs, m_session_id: %d, IpAddr:%s:%d"), __FUNCTION__, m_session_id, *m_connect_ip, m_connect_port);
		NEON_SDK::neon_close_connect(m_session_id, true);	// 关闭连接不回调，避免回调时对象已不存在
	}
	m_session_id = 0;
	m_connect_id = 0;
	m_connect_ip = FString();
	m_connect_port = 0;
}

bool UNeonOnlineSubsystem::SendProtobufMessage(const uint32 PbMsgID, const google::protobuf::Message* const Mesg)
{
	FScopeLock SenderLock(&CriticalSection_Sender);
	
	if (PbMsgID == 0 || Mesg == nullptr)
	{
		UE_LOG(ClientConnectSys, Warning, TEXT("[%hs]参数异常, PbMsgID:%d, Mesg is null:%d"), __FUNCTION__, PbMsgID, Mesg == nullptr ? 1 : 0);
		return false;
	}

	if (IsDestroyed())
	{
#if !UE_BUILD_SHIPPING && !UE_BUILD_TEST
		auto MsgString = UNeonBlueprintFunctionLibrary::MsgToString(Mesg);
		UE_LOG(ClientConnectSys, Error, TEXT("[%hs]异常, ConnectSys已经销毁，业务逻辑还在调用接口尝试发包. MesgID = %d, Type = %s, Mesg = %s"), __FUNCTION__, PbMsgID, *FString(Mesg->GetTypeName().data()), *MsgString);
#endif
		return false;
	}

	bool bRet = false;
	if (m_connect_id != 0)
	{
		uint32_t msg_len = 0;
		std::string msg_data;
		if (Mesg != nullptr)
		{
			msg_len = Mesg->ByteSizeLong();
			msg_data = Mesg->SerializeAsString();
		}
		bRet = NEON_SDK::neon_send_to_server(m_connect_id, PbMsgID, (const char *)msg_data.c_str(), msg_len);
	}
	
	if (bRet)
	{
		// 调试用
#if !UE_BUILD_SHIPPING && !UE_BUILD_TEST
		if (bShowPbMesgLog && PbMsgID != PBMsg::MsgId::MSG_ID_C2SHeartbeatMsg)
		{
			auto MsgString = UNeonBlueprintFunctionLibrary::MsgToString(Mesg);
			UE_LOG(ClientConnectSys, Log, TEXT("[Send][ProtobufMessage] MesgID = %d, Type = %s, Mesg = %s"), PbMsgID, *FString(Mesg->GetTypeName().data()), *MsgString);
		}
#endif
	}
	else
	{
		auto MsgString = UNeonBlueprintFunctionLibrary::MsgToString(Mesg);
		UE_LOG(ClientConnectSys, Error, TEXT("[%hs]发包失败(当前网络连接状态:%d). MesgID = %d, Type = %s, Mesg = %s"), __FUNCTION__, IsConnected2GameServer(), PbMsgID, *FString(Mesg->GetTypeName().data()), *MsgString);
	}
	
	return bRet;
}

bool UNeonOnlineSubsystem::SendProtobufWrapperMessage(UBaseProtobufMsgObject* Mesg)
{
	FScopeLock SenderLock(&CriticalSection_Sender);
	
	if (IsValid(Mesg) && Mesg->GetProtobufMessageID() > 0)
	{
		if (IsDestroyed())
		{
#if !UE_BUILD_SHIPPING && !UE_BUILD_TEST
			auto MsgString = UNeonBlueprintFunctionLibrary::MsgObjectToString(Mesg);
			UE_LOG(ClientConnectSys, Error, TEXT("[%hs]异常, ConnectSys已经销毁，业务逻辑还在调用接口尝试发包. MesgID = %d, Type = %s, Mesg = %s"), __FUNCTION__, Mesg->GetProtobufMessageID(), *FString(Mesg->GetProtobufMessage()->GetTypeName().data()), *MsgString);
#endif
			return false;
		}
		
		bool bRet = false;
		if (m_connect_id != 0)
		{
			auto buffer = Mesg->SerializeToTArray();
			bRet = NEON_SDK::neon_send_to_server(m_connect_id, Mesg->GetProtobufMessageID(), (const char *)buffer.GetData(), buffer.Num());
		}
		
		if (bRet)
		{
			// 调试用
#if !UE_BUILD_SHIPPING && !UE_BUILD_TEST
			if (bShowPbMesgLog && Mesg->GetProtobufMessageID() != PBMsg::MsgId::MSG_ID_C2SHeartbeatMsg)
			{
				auto MsgString = UNeonBlueprintFunctionLibrary::MsgObjectToString(Mesg);
				UE_LOG(ClientConnectSys, Log, TEXT("[Send][ProtobufMessage] MesgID = %d, Type = %s, Mesg = %s"), Mesg->GetProtobufMessageID(), *FString(Mesg->GetProtobufMessage()->GetTypeName().data()), *MsgString);
			}
#endif
		}
		else
		{
			auto MsgString = UNeonBlueprintFunctionLibrary::MsgObjectToString(Mesg);
			UE_LOG(ClientConnectSys, Error, TEXT("[%hs]发包失败(当前网络连接状态:%d). MesgID = %d, Type = %s, Mesg = %s"), __FUNCTION__, IsConnected2GameServer(), Mesg->GetProtobufMessageID(), *FString(Mesg->GetProtobufMessage()->GetTypeName().data()), *MsgString);
		}
		
		return bRet;
	}
	
	UE_LOG(ClientConnectSys, Error, TEXT("[%hs]参数异常, MesgID:%d, Mesg Is invalid:%d"), __FUNCTION__, Mesg->GetProtobufMessageID(), IsValid(Mesg)? 1: 0);
	return false;
}

void UNeonOnlineSubsystem::OnConnected(uint32_t conn_id)
{
	m_connect_id = conn_id;
	BP_OnConnectSucc();
	
	if (_HeartbeatWorker == nullptr)
	{
		_HeartbeatWorker = MakeUnique<FHeartbeatWorker>(this);
	}
	
	SendHeartbeatMsgToGameServer(); // 立即执行一次
}

void UNeonOnlineSubsystem::OnConnectFail(uint32_t conn_id, int errcode)
{
	CloseTcpConnect(); // 清理数据。
	
	BP_OnConnectFail(errcode);
}

void UNeonOnlineSubsystem::OnClose(uint32_t conn_id)
{
	CloseTcpConnect(); // 清理数据。
	
	BP_OnDisConnect(0);
}

void UNeonOnlineSubsystem::OnMessage(uint32_t conn_id, uint32_t cmd, const char* data, uint32_t len)
{
#if !UE_BUILD_SHIPPING && !UE_BUILD_TEST
	const bool bShowMesgLog = bShowPbMesgLog;
#else
	const bool bShowMesgLog = false;
#endif
	
	TArray<uint8> msg_data((uint8 *)data, len);
	UNeonPacketManager::OnMessage(_CachedPbHelperSys, cmd, msg_data, len, bShowMesgLog);
}
