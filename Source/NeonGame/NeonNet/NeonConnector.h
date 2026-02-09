#pragma once

#include "CoreMinimal.h"
#include "Tickable.h"
#include "Delegates/DelegateCombinations.h"
#include "LibeventRuntime/Public/net.h"
#include "LibeventRuntime/Public/LuaBuff.h"

#include "NeonConnector.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnNeonConnectorEventDelegate, int, ErrorCode, const FString&, Reason);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnNeonConnectorReceivedEventDelegate, const TArray<uint8>&, HeadDatas, const TArray<uint8>&, BodyDatas);

UCLASS()
class NEONGAME_API UNeonConnector : public UObject, public iconnection_event_handler, public FTickableGameObject
{
	GENERATED_BODY()

public:
	UNeonConnector();

	UFUNCTION(BlueprintCallable)
	bool Init(FString InConnectorName, int InSessionID);
	
	UFUNCTION(BlueprintCallable)
	bool ConnectServer(const FString& Ip, int32 port);
	bool RealConnectServer();
	UFUNCTION(BlueprintCallable)
	bool ReConnectServer(const FString& Ip, int32 port);

	UFUNCTION(BlueprintCallable)
	bool SendData(int cmd, const TArray<uint8>& Datas);
	bool SendData(int cmd, const std::string& body);
	void SetConnId(int conn_id);
	int GetConnId();

	UFUNCTION(BlueprintCallable)
	void Close();
	void FullClose();
	UFUNCTION(BlueprintCallable)
	bool IsConnected();
	UFUNCTION(BlueprintCallable)
	void SetConnected(bool b);
	UFUNCTION(BlueprintCallable)
	bool IsPendingConnect();
	UFUNCTION(BlueprintCallable)
	FString GetRemoteAddr();
	

	const FString& GetConnectorName() const;

	// FTickableGameObject
	virtual void Tick(float DeltaTime) override; // 每帧执行的逻辑
	virtual ETickableTickType GetTickableTickType() const override { return ETickableTickType::Conditional; }
	virtual bool IsTickable() const override { return  m_connection_ptr != nullptr; }
	virtual TStatId GetStatId() const override
	{
		RETURN_QUICK_DECLARE_CYCLE_STAT(NeonConnector, STATGROUP_Tickables);
	}
	
	// iconnection_event_handler
	void on_accept(unsigned short listen_port, iconnection* conn, iconnection_event_handler** handler);
	void on_connected(iconnection* conn);
	void on_recv(iconnection* conn, const void* data, int data_len);
	void on_disconnected(iconnection* conn, short reason);
	/**
	@brief			: 网络错误事件
	@param conn		: 连接对象指针
	@param reason	: 错误码
	*/
	void on_error(iconnection* conn, short reason);

private:
	void handle_recv_input(iconnection* conn, net_head* head, char* body, int len);
	void handle_recv_error(int reason);


public:
	UPROPERTY(BlueprintAssignable)
	FOnNeonConnectorEventDelegate OnConnectEvent;

	UPROPERTY(BlueprintAssignable)
	FOnNeonConnectorEventDelegate OnDisConnectEvent;

	UPROPERTY(BlueprintAssignable)
	FOnNeonConnectorEventDelegate OnErrorEvent;

	UPROPERTY(BlueprintAssignable)
	FOnNeonConnectorEventDelegate OnRecvErrorEvent;

	UPROPERTY(BlueprintAssignable)
	FOnNeonConnectorReceivedEventDelegate OnReceivedEvent;

	UPROPERTY(BlueprintReadWrite)
	FString ConnectorName;
private:
	bool bPendingConnect;
	bool bIsConnected;
	char m_protobuf[READ_DATA_LEN];
	int m_session_id;
	int m_conn_id;
	bool bInitiativeConnection;

	FString m_Ip;
	int32 m_port;

	iconnection* m_connection_ptr;
	iconnection* m_last_connection_ptr;
	char m_send_buff[READ_DATA_LEN * 4];

	char m_tmp_recv_data[READ_DATA_LEN];
	int m_tmp_recv_data_len;
};
