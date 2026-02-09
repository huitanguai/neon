// 服务数据结构定义（与API响应匹配）\
USTRUCT()
struct FServiceCheck
{
    UPROPERTY()
    FString Name;
    UPROPERTY()
    FString Status;
    UPROPERTY()
    FString Output;
};

USTRUCT()
struct FServiceData
{
    UPROPERTY()
    int32 ServerType;
    UPROPERTY()
    FString ServerId;
    UPROPERTY()
    FString ServerName;
    UPROPERTY()
    FString Address;
    UPROPERTY()
    int32 Port;
    UPROPERTY()
    TArray<FString> Tags;
    UPROPERTY()
    TArray<FServiceCheck> Checks;
};


struct FServicesResponse
{
    bool success;
    TArray<FServiceData> servers;
};  

// 服务发现管理器
class UNeonDiscoverServerManager : UNeonHttpGameSystem
{
    private TArray<FServiceData> m_ServersData;

    // 构造函数
    UFUNCTION(BlueprintOverride)
    private void OnInit()
    {
    }

    // 发起服务发现请求
    void DiscoverServices()
    {
        Log("DiscoverServer, send  DiscoverServices");
        FString host = "http://10.70.174.231:12209";
        //FString host = "http://10.119.39.165:12309";  //CE服(正式对外环境)
        FString api = "/consul/get-servers";
        FString url = host + api;
        SendGetRequest(url);
    }

    // HTTP响应处理回调
    UFUNCTION(BlueprintOverride)
    void OnHttpResponseGameReceived(bool bSuccess, const FString& responseString, int32 statusCode)
    {
        Log("DiscoverServer, OnHttpResponseGameReceived");
        // 首先检查请求是否成功
        if (!bSuccess || statusCode != 200)
        {
            Log("DiscoverServer, HTTP请求失败");
            return;
        }
        Log("DiscoverServer, 1");   
        // 检查响应字符串是否为空
        if (responseString.IsEmpty())
        {
            Log("DiscoverServer, 响应字符串为空");
            return;
        }   
        Log("DiscoverServer, 2, responseString = " + responseString);
        FServicesResponse ServicesResponseData;
        
        bool converRes = FJsonObjectConverter::JsonObjectStringToUStruct(responseString,ServicesResponseData);
        Log("DiscoverServer, 3, converRes = " + converRes); 
        for (const auto& service : ServicesResponseData.servers)    
        { 
            Log("DiscoverServer, Type:" + service.ServerType + " ID:" + service.ServerId + " Address: " + service.Address + " Port: " + service.Port);
        }
        Log("DiscoverServer, end");

        m_ServersData = ServicesResponseData.servers;
        auto ClientSysMgr =  UNeonClientSysMgr::Get();
        Log("DiscoverServer, ClientSysMgr==11");
        if(ClientSysMgr !=nullptr)
        {
            Log("DiscoverServer, ClientSysMgr==22");
            if(ClientSysMgr.NeonLoginServerSys !=nullptr)
            {
                Log("DiscoverServer, ClientSysMgr.NeonLoginServerSys==33");
                ClientSysMgr.NeonLoginServerSys.ServerDataReadyEvent.Broadcast();
            }
        }
    }

    const TArray<FServiceData>& GetServersData() const
    {
        return m_ServersData;
    }
};