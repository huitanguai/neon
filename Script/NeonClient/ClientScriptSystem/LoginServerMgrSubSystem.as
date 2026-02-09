struct FServerDataLocal
{
    FTabItemData TabItemData;
    TArray<FTabItemData> SubItemDataArr;
}

struct FSearchResult
{
    int32 TabIndex;

    int32 SubIndex;
}

enum EServerTabType
{
    None,  //最近
    Public,//公共
    Designer,//策划
    Test,//测试
    Other //其它
}

struct FLocalLoginData
{
    TArray<FServiceData> ServerData;
}

class UMySaveGame : USaveGame
{
    UPROPERTY()
    TArray<FServiceData> ServerData;
}

struct FLoginLocalData
{
    UPROPERTY()
    TArray<FServiceData> ServerData;
}

event void FOnServerDataReadyEvent();
//登录服务器列表数据管理类
class ULoginServerMgrSubSystem: UScriptSystemBase
{
    TMap<EServerTabType, FServerDataLocal> ServerTypeMap;//本地分类-本地数据
    TMap<FString, FServiceData> ServerIdMap;//服务器名--服务器数据

    TArray<FSearchItemData> SearchServerDataArr;

    private FServiceData ConnectingServerData;
    FOnServerDataReadyEvent ServerDataReadyEvent;
    
    UFUNCTION(BlueprintOverride)
	private void OnPostInit()
	{
		Log("ULoginServerMgrSubSystem, OnInit");
	}

	UFUNCTION(BlueprintOverride)
	private void OnPreDestroy()
	{
		Log("ULoginServerMgrSubSystem, OnShutdown");
	}


    TArray<FServiceData> GetOriginServerData() 
    { 
        UNeonDiscoverServerManager SeverManager = UNeonDiscoverServerManager::Get();

        return SeverManager.GetServersData();
    }

    //构造服务器本地数据
    TArray<FServerDataLocal>  ConstructServerData()    
    { 
        ServerTypeMap.Empty();
        ServerIdMap.Empty();
        
        TArray<FServerDataLocal> ServerDataLocalArr;
        //最近缓存数据                
        FLocalLoginData LocalLoginData = GetLocalLoginData();
        TArray<FServiceData> RecentArr = LocalLoginData.ServerData;
        if (RecentArr.Num() > 0)
        {
            _PreCreateTabData(EServerTabType::None);
            for(auto Tmp : RecentArr)
            {
                bool bIsValid = _CheckRecentDataValid(Tmp.ServerId);

                if (bIsValid)  _PreCreateSubTabData(EServerTabType::None, Tmp);
                    
                if(!bIsValid) LocalLoginData.ServerData.Remove(Tmp);
            }
        }
        SaveLocalLoginData(LocalLoginData);
        
        //实际数据
        TArray<FServiceData> M_ServersData = GetOriginServerData();
        for(auto Tmp : M_ServersData)
        {
            ServerIdMap.Add(Tmp.ServerId, Tmp);
            _PreCreateTabData(EServerTabType(Tmp.ServerType));
            _PreCreateSubTabData(EServerTabType(Tmp.ServerType), Tmp);
        }

        ServerTypeMap.GetValues(ServerDataLocalArr);
        _SortLocalServerList(ServerDataLocalArr);

        return ServerDataLocalArr;
    }

    //最近缓存是否合法
    private bool _CheckRecentDataValid(FString RecentServerId)
    {
        bool bIsValid = false;
        TArray<FServiceData> M_ServersData = GetOriginServerData();
        for(auto ServerData : M_ServersData)
        {
            if(RecentServerId == ServerData.ServerId)
            {
                bIsValid = true;
                break;
            }
        }

        return bIsValid;
    }

    //与创建服务器类型
    private void _PreCreateTabData(EServerTabType TabType)
    {
        if(!ServerTypeMap.Contains(TabType))
        {
            FServerDataLocal TmpServerData = FServerDataLocal();
            TmpServerData.TabItemData.Index = int(TabType);
            TmpServerData.TabItemData.TabItemName = GetServerName(TabType);
            ServerTypeMap.Add(TabType, TmpServerData);
        }
    }

    private void _PreCreateSubTabData(EServerTabType TabType, FServiceData ServiceData)
    {
        if(ServerTypeMap.Contains(TabType))
        {
            FTabItemData SubItemData = FTabItemData();
            SubItemData.TabItemName = FText::FromString(ServiceData.ServerId);
            SubItemData.Index = ServerTypeMap[TabType].SubItemDataArr.Num();
            ServerTypeMap[TabType].SubItemDataArr.Add(SubItemData);
        }
        
    }

    //排序
    private void _SortLocalServerList(TArray<FServerDataLocal>& ServerData)
    {
        int32 Size = ServerData.Num();
        for(int32 i = 0; i < Size - 1; ++i)
        {
            int MaxIndex = i;
            for(int32 j = i + 1; j < Size; ++j)
            {
                if(ServerData[MaxIndex].TabItemData.Index > ServerData[j].TabItemData.Index)
                {
                    MaxIndex = j;
                }
            }

            if( MaxIndex != i)
            {
                ServerData.Swap(MaxIndex, i);
            }
        }
    }


    FServiceData GetServiceData(FString ServerId)
    {
        if(ServerIdMap.Num() == 0)
        {
            ConstructServerData();
        }

        if(!ServerIdMap.Contains(ServerId))
        {
            Error(f"ServerIdMap did not contain: {ServerId}");
        }

        return ServerIdMap[ServerId];
    } 

    //模糊搜索
    TArray<FSearchItemData> GetIndexByServerId(FText InputSearch)
    {
        SearchServerDataArr.Empty();
        TArray<FServiceData> M_ServersData = GetOriginServerData();
        for(auto ServerData : M_ServersData)
        {
            // ServerItem.TabItemName
            FString A =  ServerData.ServerId;
            int32 Pos = A.Find(InputSearch.ToString());
            if(Pos != -1)
            {
                FSearchItemData ItemData = FSearchItemData();
                ItemData.TabItemName = FText::FromString(A);
                ItemData.Index = SearchServerDataArr.Num();
                ItemData.bIsSelected = false;
                SearchServerDataArr.Add(ItemData);
            }       
        }

        return SearchServerDataArr;
    }

    FSearchResult GetSearchIndex(FSearchItemData ItemData, TArray<FServerDataLocal> ServerDataLocalArr)
    {
        int32 TabIndex = -1;
        int32 SubTabIndex = -1;
        bool bFindFirst = false;
        for(auto ServerData : ServerDataLocalArr)
        {   
            if (bFindFirst)
                break;
            for(auto SubItemData: ServerData.SubItemDataArr)
            {
                if(SubItemData.TabItemName.ToString() == ItemData.TabItemName.ToString())
                {
                    TabIndex = ServerData.TabItemData.Index;
                    SubTabIndex = SubItemData.Index;
                    bFindFirst = true;
                    break;
                }
            }                
        }

        FSearchResult Result = FSearchResult();
        Result.TabIndex = TabIndex;
        Result.SubIndex = SubTabIndex;

        return Result;
    }
    
    FText GetServerName(EServerTabType Type)
    {
        FText ServerName = FText::FromString("");
        switch(Type)
        {
            case EServerTabType::None:
                ServerName = NeonL10N::GetCodeText("Recently");
                 break;
            case EServerTabType::Public:
                ServerName = NeonL10N::GetCodeText("Public");
                break;
            case EServerTabType::Designer:
                ServerName = NeonL10N::GetCodeText("Designer");
                break;
            case EServerTabType::Test:
                ServerName = NeonL10N::GetCodeText("Test");
                break;
            case EServerTabType::Other:
                ServerName = NeonL10N::GetCodeText("Other");
                break;
            default:
                break;  
        }

        return ServerName;
    }

    //数据缓存
    void SaveRecentServerData(FServiceData ServiceData)
    {
        ConnectingServerData = ServiceData;
        FLocalLoginData LocalLoginData = GetLocalLoginData();
        
        Log(f"SaveRecentServerData2== {LocalLoginData.ServerData.Num()}");
        bool bHasSame = false;
        for(auto Tmp: LocalLoginData.ServerData)
        {
            if (Tmp.ServerId == ServiceData.ServerId) bHasSame = true;
        }
       
        if (!bHasSame)
        {
            LocalLoginData.ServerData.Add(ServiceData);
            Log(f"SaveRecentServerData3== {LocalLoginData.ServerData.Num()}");
            bool bIsSuccess = SaveLocalLoginData(LocalLoginData);
            Log(f"SaveRecentServerData Success:{bIsSuccess} ServerId:{ServiceData.ServerId}");
        }
    }

    FServiceData GetConnectingServerData()
    {
        return ConnectingServerData;
    }

    bool SaveServerData(UMySaveGame SaveObject)
    {
        bool bIsSuccess = Gameplay::SaveGameToSlot(SaveObject, FString("RecentServer"), 0);

        return bIsSuccess;
    }

    UMySaveGame LoadRecentServerData()
    {
        UMySaveGame SaveObject = Cast<UMySaveGame>(Gameplay::LoadGameFromSlot(FString("RecentServer"), 0)); 
       return SaveObject;
    }

    bool SaveLocalLoginData(FLocalLoginData InData)
    {
        UNeonLocalDataMgrSubSystem LocalDataMgr = UNeonLocalDataMgrSubSystem::Get();
        const FString FilePath = FString::Format("{0}/{1}", LocalDataMgr.GetOtherDataDirectory(), "RecentServer.json");
        FString JsonStr;
        if (FJsonObjectConverter::UStructToJsonObjectString(InData, JsonStr))
        {
            return LocalDataMgr.WriteToJsonFile(FilePath, JsonStr);
        }
        return false;
    }

    FLocalLoginData GetLocalLoginData()
    {
        FLocalLoginData LocalLoginData = FLocalLoginData();
        UNeonLocalDataMgrSubSystem LocalDataMgr = UNeonLocalDataMgrSubSystem::Get();
        const FString FilePath = FString::Format("{0}/{1}", LocalDataMgr.GetOtherDataDirectory(), "RecentServer.json");
        FString JsonStr;
        bool bRead = FFileHelper::LoadFileToString(JsonStr, FilePath);
        if (bRead && !JsonStr.IsEmpty())
        {
            bool bSuccess = FJsonObjectConverter::JsonObjectStringToUStruct(JsonStr, LocalLoginData);
            if (bSuccess)
            {
                Log("UNeonLocalDataMgrSubSystem, LoadDeviceData, read success");
            }
        }
        return LocalLoginData;
    }

    // 保存最近登录账号（设备级别数据，与当前账号无关）
    void SaveRecentAccount(FString Account)
    {
        UNeonLocalDataMgrSubSystem LocalDataMgr = UNeonLocalDataMgrSubSystem::Get();
        FNeonLocalDeviceData DeviceData;
        LocalDataMgr.LoadDeviceData(DeviceData);
        DeviceData.RecentAccountName = Account;
        bool bIsSuccess = LocalDataMgr.SaveDeviceData(DeviceData);
        Log(f"ULoginServerMgrSubSystem SaveRecentAccount Success:{bIsSuccess} Account:{Account}");
    }

    // 获取最近登录账号
    FString GetRecentAccount()
    {
        UNeonLocalDataMgrSubSystem LocalDataMgr = UNeonLocalDataMgrSubSystem::Get();
        FNeonLocalDeviceData DeviceData;
        if (LocalDataMgr.LoadDeviceData(DeviceData))
        {
            return DeviceData.RecentAccountName;
        }
        return "";
    }
}
