#include "NeonConnector.h"
#include "LibeventRuntime/Public/baseapi.h"
#include "Engine/GameInstance.h"
#include "Tools/NeonLogSetting.h"

UNeonConnector::UNeonConnector()
{
	m_connection_ptr = 0;
	m_conn_id = 0;
	m_tmp_recv_data_len = 0;
	bIsConnected = false;
	bPendingConnect = false;
	bInitiativeConnection = false;
}

bool UNeonConnector::Init(FString InConnectorName, int InSessionID)
{
	m_session_id = InSessionID;
	m_connection_ptr = create_tcp_client_ex(this);
	ConnectorName = InConnectorName;
	return true;
}

bool UNeonConnector::ConnectServer(const FString& Ip, int32 port)
{
	m_Ip = Ip;
	m_port = port;

	bInitiativeConnection = true;
	return true;
}

bool UNeonConnector::RealConnectServer()
{
	if (bInitiativeConnection && !m_Ip.IsEmpty() && nullptr == m_connection_ptr)
	{
		bInitiativeConnection = false;
		bPendingConnect = true;
		m_connection_ptr = create_tcp_client_ex(this);
		const char* ip_str = TCHAR_TO_UTF8((*m_Ip));
		bool bRet = m_connection_ptr->connect(ip_str, m_port);
		if (!bRet)
		{
			bPendingConnect = false;
		}
		return bRet;
	}
	return false;
}

bool UNeonConnector::ReConnectServer(const FString& Ip, int32 port)
{
	FullClose();

	return ConnectServer(Ip, port);
}

void UNeonConnector::Close()
{
	SetConnected(false);
	if (nullptr != m_connection_ptr)
	{
		m_connection_ptr->closesocket();
		m_last_connection_ptr = m_connection_ptr;
	}
	m_connection_ptr = nullptr;
}

void UNeonConnector::FullClose()
{
	SetConnected(false);
	if (nullptr != m_last_connection_ptr)
	{
		m_last_connection_ptr->release2newclient();
	}
	m_last_connection_ptr = nullptr;
	m_connection_ptr = nullptr;
}

bool UNeonConnector::IsConnected()
{
	return bIsConnected;
}

void UNeonConnector::SetConnected(bool b)
{
	bIsConnected = b;
}

bool UNeonConnector::IsPendingConnect()
{
	return bPendingConnect;
}

FString UNeonConnector::GetRemoteAddr()
{
	if (nullptr != m_connection_ptr)
	{
		const char** ip = nullptr;
		unsigned short port = 0;
		// 注意: 此函数使用时要注意查看API的意思
		m_connection_ptr->get_remote_addr(ip, port);

		if (nullptr != ip && nullptr != *ip)
		{
			return FString::Printf(TEXT("%s:%d"), ANSI_TO_TCHAR((*ip)), port);
		}
	}
	return FString(TEXT("None"));
}

bool UNeonConnector::SendData(int cmd, const TArray<uint8>& Datas)
{
	if (Datas.Num() + sizeof(net_head) > sizeof(m_send_buff))
	{
		return false;
	}
	net_head* head_ptr = (net_head*)m_send_buff;
	head_ptr->cmd = cmd;
	head_ptr->len = Datas.Num();

	memcpy(head_ptr + 1, Datas.GetData(), Datas.Num());
	if (nullptr != m_connection_ptr)
	{
		return m_connection_ptr->send_data(m_send_buff, sizeof(net_head) + Datas.Num());
	}
	return true;
}

bool UNeonConnector::SendData(int cmd, const std::string& body)
{
	if (body.size() + sizeof(net_head) > sizeof(m_send_buff))
	{
		return false;
	}
	net_head* head_ptr = (net_head*)m_send_buff;
	head_ptr->cmd = cmd;
	head_ptr->len = body.size();
	memcpy(head_ptr + 1, body.c_str(), body.size());
	if (nullptr != m_connection_ptr)
	{
		return m_connection_ptr->send_data(m_send_buff, sizeof(net_head) + body.size());
	}
	return false;
}

void UNeonConnector::SetConnId(int conn_id)
{
	m_conn_id = conn_id;
}

int UNeonConnector::GetConnId()
{
	return m_conn_id;
}


const FString& UNeonConnector::GetConnectorName() const
{
	return ConnectorName;
}

void UNeonConnector::Tick(float DeltaTime)
{
	RealConnectServer();

	if ((bPendingConnect || bIsConnected) && nullptr != m_connection_ptr)
	{
		dispatch_events_once(m_connection_ptr);
	}
}

void UNeonConnector::on_accept(unsigned short listen_port, iconnection* conn, iconnection_event_handler** handler)
{

}

void UNeonConnector::on_connected(iconnection* conn)
{
	if (m_connection_ptr == conn)
	{
		NEON_UE_LOG(this, LogLyra, Log, TEXT("%s connect success!"), *ConnectorName);
		bPendingConnect = false;
		bIsConnected = true;
		OnConnectEvent.Broadcast(0, TEXT("success"));
	}
}

void UNeonConnector::on_recv(iconnection* conn, const void* data, int data_len)
{
	if (m_connection_ptr != conn)
	{
		return;
	}
	const int NeonConnector_HEAD_LEN = sizeof(net_head);
	if (data && data_len > 0)
	{
		while (data_len > 0)
		{
			if (m_tmp_recv_data_len + data_len >= NeonConnector_HEAD_LEN)
			{
				char* handle_data = m_tmp_recv_data;
				int handle_data_len = 0; // 要处理的数据长度

				int recv_data_len = data_len < (READ_DATA_LEN - m_tmp_recv_data_len) ? data_len : (READ_DATA_LEN - m_tmp_recv_data_len);
				if (m_tmp_recv_data_len > 0)
				{
					handle_data_len += m_tmp_recv_data_len;
					memcpy(handle_data + m_tmp_recv_data_len, data, recv_data_len);
					handle_data_len += recv_data_len;
					m_tmp_recv_data_len = 0;
				}
				else
				{
					memcpy(handle_data, data, recv_data_len);
					handle_data_len += recv_data_len;
				}

				// 总的data数据减少了once_recv_data_len
				data_len -= recv_data_len;

				int error_code = 0;
				char* head_data = (char*)handle_data;
				int complete_handle_data_len = 0;// 完成处理的数据长度
				char* body_data = 0;
				while (handle_data_len >= NeonConnector_HEAD_LEN)
				{
					// 处理head
					net_head* head_pkt = (net_head*)head_data;
					int body_len = (int)head_pkt->len;
					if (body_len < 0)
					{
						printf("UNeonConnector::on_recv bug  body_len < 0, body_len = %d......!", body_len);
						error_code = 4;
						break;
					}
					if (body_len > (int)(READ_DATA_LEN - NeonConnector_HEAD_LEN))
					{
						error_code = 1;
					}
					if (handle_data_len - NeonConnector_HEAD_LEN >= body_len)
					{
						body_data = head_data + NeonConnector_HEAD_LEN;
						// 是一个完成的包, 处理这个包
						handle_recv_input(conn, head_pkt, body_data, head_pkt->len);

						int offset_len = NeonConnector_HEAD_LEN + body_len;
						handle_data_len = handle_data_len - offset_len;
						complete_handle_data_len += offset_len;
						head_data += offset_len;
					}
					else
					{
						break;
					}
				}

				if (error_code != 0)
				{
					// 如果解包错误, 断开连接?
					printf("UNeonConnector::on_recv unpack error %d! \n", error_code);
					handle_recv_error(error_code);
					return;
				}
				int tmp_recv_data_len = handle_data_len;
				if (tmp_recv_data_len < 0)
				{
					// tmp_recv_data_len < 0, 要严查
					printf("UNeonConnector::on_recv bug......! \n");
					handle_recv_error(0);
					return;
				}
				if (tmp_recv_data_len > 0)
				{
					// 记录还剩余的缓冲区大小
					m_tmp_recv_data_len = tmp_recv_data_len;
					// 记录还剩余的缓冲区, 下次解包时使用
					// 如果已经处理了部分数据, 需要移动数据, 因为是重叠内存, 所以需要memmove
					if (complete_handle_data_len > 0)
					{
						memmove(m_tmp_recv_data, handle_data + complete_handle_data_len, tmp_recv_data_len);
					}
				}
			}
			else
			{
				// 还没有达到一个包头的长度, m_tmp_recv_data_len + data_len < HEAD_LEN
				memcpy(m_tmp_recv_data + m_tmp_recv_data_len, data, data_len);
				// 记录还剩余的缓冲区大小
				m_tmp_recv_data_len = m_tmp_recv_data_len + data_len;

				data_len = 0;
			}
		}
	}
}

void UNeonConnector::on_disconnected(iconnection* conn, short reason)
{
	// TODO
	NEON_UE_LOG(this, LogLyra, Log, TEXT("%s disconnected!"), *ConnectorName);

	OnDisConnectEvent.Broadcast(reason, TEXT("disconnected"));
}

void UNeonConnector::on_error(iconnection* conn, short reason)
{
	// TODO
	NEON_UE_LOG(this, LogLyra, Log, TEXT("%s error!, reason:%d"), *ConnectorName, reason);

	OnErrorEvent.Broadcast(reason, TEXT("error"));
}

void UNeonConnector::handle_recv_input(iconnection* conn, net_head* head, char* body, int len)
{
	// TODO
	if (nullptr != m_connection_ptr && OnReceivedEvent.IsBound())
	{
		TArray<uint8> HeadDatas((uint8*)head, sizeof(net_head));
		TArray<uint8> BodyDatas((uint8*)body, len);
		OnReceivedEvent.Broadcast(HeadDatas, BodyDatas);
	}
}

void UNeonConnector::handle_recv_error(int reason)
{
	// TODO
	NEON_UE_LOG(this, LogLyra, Log, TEXT("%s recv_error!, reason:%d"), *ConnectorName, reason);

	OnRecvErrorEvent.Broadcast(reason, TEXT("recv_error"));
}