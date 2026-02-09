#pragma once

#include "CoreMinimal.h"
#include "CoreUObject.h"
#include "Containers/Ticker.h"
#include "HAL/CriticalSection.h"
#include "google/protobuf/message.h"
#include "ScriptSystem/ScriptSystemBase.h"
#include "NeonOnlineSubsystem.generated.h"

class UPbHelperSubsystem;
class UNeonOnlineSubsystem;

// 在多线程中发心跳包
class FHeartbeatWorker : public FRunnable
{
public:
	FHeartbeatWorker(UNeonOnlineSubsystem *OnlineSubsystem);
	virtual ~FHeartbeatWorker() override;
	
	
	
	// 请求停止线程
	virtual void Stop() override;

	// 等待线程结束并释放
	void EnsureCompletion()
	{
		// Stop();
		// if (Thread)
		// {
		// 	Thread->WaitForCompletion();
		// 	delete Thread;
		// 	Thread = nullptr;
		// }
	}
	//~ End FRunnable interface

	/** FRunnable 接口实现 **/

	// 线程主函数
	virtual uint32 Run() override;

private:
	void _OnTickToSendMsg();
	
	TWeakObjectPtr<UNeonOnlineSubsystem> _ClientOnlineSysPtr;
	
	// 停止计数器
	FThreadSafeCounter StopTaskCounter;

	// 实际运行的线程指针
	TUniquePtr<FRunnableThread> _Thread;
};

// 客户端上负责网络连接相关业务逻辑子系统, 用于处理Client <-> GameServer之间的tcp网络连接和数据收发逻辑。
UCLASS(Config = Game, transient, BlueprintType, Blueprintable, Abstract)
class NEONGAME_API UNeonOnlineSubsystem : public UScriptSystemBase
{
	GENERATED_BODY()

public:
	UNeonOnlineSubsystem(const FObjectInitializer& ObjectInitializer);
	
	static UNeonOnlineSubsystem* Get(const UObject* WorldContextObject);
	
	void NeonTick(float DeltaTime);
	
	void SendHeartbeatMsgToGameServer();

	// 以ReConnect的方式链接指定服务器。如果已经有一条连接，那么会断开现有的连接并尝试新建链接。
	UFUNCTION(BlueprintCallable,BlueprintCosmetic)
	bool StartConnectToGameServer(const FString& InAddr, const int32 InPort);
	
	// 查询当前是否连接到了GameServer
	UFUNCTION(BlueprintCallable,BlueprintCosmetic)
	bool IsConnected2GameServer() const;
	
	// 判定当前是否连接了指定的ip和端口
	UFUNCTION(BlueprintCallable,BlueprintCosmetic)
	bool IsConnectedTo(const FString& InAddr, const int32 InPort) const;
	
	UFUNCTION(BlueprintCallable,BlueprintCosmetic)
	FString GetCurConnectIp() const { return IsConnected2GameServer() ? m_connect_ip : FString(); }
	
	UFUNCTION(BlueprintCallable,BlueprintCosmetic)
	int32 GetCurConnectPort() const { return IsConnected2GameServer() ? m_connect_port : 0; }
	
	// 强制断开网络连接。 注意：强制断开现有连接不会有OnDisconnect回调。
	UFUNCTION(BlueprintCallable,BlueprintCosmetic)
	void CloseTcpConnect();
	
	// 向GameServer服务器发送一个protobuf message。
	// 1, 无阻塞；
	// 2，通常情况下都会成功，不会丢包（即使短时间断线）。
	// 3，极端情况：长时间掉线，数据无法send一直累积，导致数据缓冲区满，则新来的message会被丢弃，函数返回false。
	bool SendProtobufMessage(const uint32 PbMsgID, const google::protobuf::Message* const Mesg);
	
	// 向GameServer服务器发送一个封装过的pb message
	UFUNCTION(BlueprintCallable)
	bool SendProtobufWrapperMessage(UBaseProtobufMsgObject* Mesg);
	
	// 建立链接成功
	void OnConnected(uint32_t conn_id);
	
	// 建立链接失败。
	void OnConnectFail(uint32_t conn_id, int errcode);
	
	// 链接断开
	void OnClose(uint32_t conn_id);
	
	void OnMessage(uint32_t conn_id, uint32_t cmd, const char* data, uint32_t len);
private:
	uint32_t		m_session_id;
	uint32_t		m_connect_id;
	FString			m_connect_ip;
	int32           m_connect_port;
	
	FCriticalSection CriticalSection_Sender;
	TUniquePtr<FHeartbeatWorker> _HeartbeatWorker;
protected:
	virtual void OnNativeInited() override;
	virtual void OnNativeDestroy() override;
	
	UPROPERTY(Transient)
	TObjectPtr<UPbHelperSubsystem> _CachedPbHelperSys = nullptr;
	
	// 建立连接成功
	UFUNCTION(BlueprintImplementableEvent)
	void BP_OnConnectSucc();
	
	// 建立连接失败
	UFUNCTION(BlueprintImplementableEvent)
	void BP_OnConnectFail(int ErrorCode);
	
	// 现有的链接断开
	UFUNCTION(BlueprintImplementableEvent)
	void BP_OnDisConnect(int ErrorCode);
};
