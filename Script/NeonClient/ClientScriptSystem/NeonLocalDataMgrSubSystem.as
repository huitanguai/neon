/**
 * @file NeonLocalDataMgrSubSystem.as
 * 
 * LocalDataManager: 本地化存储
 * 根目录: Saved/SaveGameData/
 * - device/: 平台通用数据
 * - account: 账号数据，以账号名为目录名
 * - OtherData/: 其他数据目录
 *   - account.json: 账号基础数据
 *   - roles/<RoleID>/: 角色及角色相关模块目录，以角色uid为目录名
 *     - role_data.json: 角色基础数据
 *     - <DataType>.json: 角色相关模块数据文件
 */

// 存储本地设备基础数据（可添加对应数据类型）
struct FNeonLocalDeviceData
{
    FString SaveTime;
    FString RecentAccountName;  // 上一次登录的账号名
};

// 存储本地账号基础数据（可添加对应数据类型）
struct FNeonLocalAccountData
{
    int32 AccountID;
    FString SaveTime;
};

// 存储本地角色基础数据（具体模块内容需另外创建对应结构体）
struct FNeonLocalRoleData
{
    int64 RoleID;
    FString SaveTime;

    TMap<FString, FString> PCGMapUrl2DownloadFolderPath;
};


struct FSystemLoginSuccessParam
{
};

class UNeonLocalDataMgrSubSystem : UNeonLocalizedDataSubsystem
{
    FString RootDirectoryName = "SaveGameData";
    FString DeviceDirectoryName = "device";
    FString OtherDataDirectoryName = "OtherData";

    FString DeviceBaseFileName = "base_device_data.json";
    FString AccountBaseFileName = "base_account_data.json";
    FString RoleBaseFileName = "base_role_data.json";

    FString CacheRootDirectory;
    FString CacheDeviceDirectory;
    FString CacheAccountDirectory;
    FString CacheAccount;
    int64 CacheRoleID;

    FGameplayMessageListenerHandle LoginSuccessHandle;


    UFUNCTION(BlueprintOverride)
    private void OnAngelScriptInit()
    {
        Log("UNeonLocalDataMgrSubSystem, OnAngelScriptInit");
        RegisterListeners();
    }

    UFUNCTION(BlueprintOverride)
    private void OnAngelScriptDeInit()
    {
        Log("UNeonLocalDataMgrSubSystem, OnAngelScriptDeInit");

    }

    void RegisterListeners()
    {
        LoginSuccessHandle = UGameplayMessageSubsystem::Get().RegisterListener(GameplayTags::Event_System_LoginSuccess, this, n"HandleLoginSuccess", FSystemLoginSuccessParam());
    }

    void RemoveListeners()
    {
        UGameplayMessageSubsystem::Get().UnregisterListener(LoginSuccessHandle);
    }

    UFUNCTION()
    void HandleLoginSuccess(FGameplayTag GameTag, FSystemLoginSuccessParam Param)
    {
        CacheAccount = "";
        CacheRoleID = 0;
        auto LoginSys = UNeonClientSysMgr::Get().LoginSys;
        FString AccountID = LoginSys.GetAccountUUID();
		int64 LocalPlayerId = LoginSys.GetPlayerUUID();
        if (LocalPlayerId != 0 && !AccountID.IsEmpty())
        {
            Log(f"UNeonLocalDataMgrSubSystem, HandleLoginSuccess, LocalPlayerId: {LocalPlayerId}, AccountID: {AccountID}");
            CacheAccount = AccountID;
            CacheRoleID = LocalPlayerId;
        }
    }

    void SetAccountAndRoleID(FString InAccount, int64 InRoleID)
    {
        CacheAccount = InAccount;
        CacheRoleID = InRoleID;
        CacheAccountDirectory = "";
    }

    FString GetAccountID()
    {
        if(CacheAccount.IsEmpty())
        {
            auto LoginSys = UNeonClientSysMgr::Get().LoginSys;
            CacheAccount = IsValid(LoginSys) ? LoginSys.GetAccountUUID() : "";
            if(CacheAccount.IsEmpty())
            {
                Error("UNeonLocalDataMgrSubSystem, LoginSys.GetAccountUUID()  Empty 获取账号信息失败，请检查调用时机");
            }
        }
        return CacheAccount;
    }

    int64 GetRoleID()
    {
        if(CacheRoleID <= 0)
        {
            auto LoginSys = UNeonClientSysMgr::Get().LoginSys;
            CacheRoleID = IsValid(LoginSys) ? LoginSys.GetPlayerUUID() : 0;
            if(CacheRoleID <= 0)
            {
                CacheRoleID = 0;
                Log("UNeonLocalDataMgrSubSystem, LoginSys.GetPlayerUUID() = 0  获取账号信息失败，请检查调用时机");
            }
        }
        return CacheRoleID;
    }
    
    /**
     * 获取本地数据根目录
     */
    UFUNCTION()
    FString GetLocalDataRootDirectory()
    {
        if (CacheRootDirectory.IsEmpty())
        {
            CacheRootDirectory = FString::Format("{0}/{1}",FPaths::ProjectSavedDir(), RootDirectoryName);
            EnsureDirectoryExists(CacheRootDirectory);
        }
        return CacheRootDirectory;
    }

    /**
     * 获取本地平台数据目录
     */
    UFUNCTION()
    FString GetDeviceDataDirectory()
    {
        if (CacheDeviceDirectory.IsEmpty())
        {
            CacheDeviceDirectory = FString::Format("{0}/{1}", GetLocalDataRootDirectory(), DeviceDirectoryName);
            EnsureDirectoryExists(CacheDeviceDirectory);
        }
        return CacheDeviceDirectory;
    }

    /**
     * 获取本地其他数据目录
     */
    UFUNCTION()
    FString GetOtherDataDirectory()
    {
        const FString OtherDataPath = FString::Format("{0}/{1}", GetLocalDataRootDirectory(), OtherDataDirectoryName);
        EnsureDirectoryExists(OtherDataPath);
        return OtherDataPath;
    }

    /**
     * 获取本地账号数据目录
     */
    UFUNCTION()
    FString GetLocalAccountDataDirectory(FString AccountID)
    {
        if( CacheAccountDirectory.IsEmpty())
        {
            CacheAccountDirectory = FString::Format("{0}/{1}", GetLocalDataRootDirectory(), AccountID);
            EnsureDirectoryExists(CacheAccountDirectory);
        }
        return CacheAccountDirectory;
    }

    /**
     * 获取本地角色数据目录
     */
    UFUNCTION()
    FString GetLocalRoleDataDirectory(FString AccountID, int64 RoleID)
    {
        const FString RolePath = FString::Format("{0}/{1}", GetLocalAccountDataDirectory(AccountID), RoleID);
        EnsureDirectoryExists(RolePath);
        return RolePath;
    }


    /**
     * 获取本地账号数据目录
     */
    UFUNCTION()
    FString GetLocalAccountDirectory()
    {
        FString AccountID = GetAccountID();
        if (!AccountID.IsEmpty())
        {
            return GetLocalAccountDataDirectory(AccountID);
        }
        return "";
    } 

    /**
     * 获取本地角色数据目录
     */
    UFUNCTION()
    FString GetLocalRoleDirectory()
    {
        int64 LocalPlayerId = GetRoleID();
        if (!CacheAccount.IsEmpty() && LocalPlayerId != 0)
        {
            return GetLocalRoleDataDirectory(CacheAccount, LocalPlayerId);
        }
        return "";
    }

    /**
     * 获取本地平台数据
     */
    UFUNCTION()
    bool LoadDeviceData(FNeonLocalDeviceData& OutData)
    {
        const FString FilePath = FString::Format("{0}/{1}", GetDeviceDataDirectory(), DeviceBaseFileName);
        FString JsonStr;
        bool bRead = FFileHelper::LoadFileToString(JsonStr, FilePath);
        if (bRead && !JsonStr.IsEmpty())
        {
            bool bSuccess = FJsonObjectConverter::JsonObjectStringToUStruct(JsonStr, OutData);
            if (bSuccess)
            {
                Log("UNeonLocalDataMgrSubSystem, LoadDeviceData, read success");
                return true;
            }
        }
        return false;
    }

    /**
     * 保存本地平台数据
     * @param InData 输入数据
     * @param DeviceFileName 设备数据文件名
     */
    UFUNCTION()
    bool SaveDeviceData(const FNeonLocalDeviceData& InData)
    {
        const FString FilePath = FString::Format("{0}/{1}", GetDeviceDataDirectory(), DeviceBaseFileName);
        FString JsonStr;
        if (FJsonObjectConverter::UStructToJsonObjectString(InData, JsonStr))
        {
            return WriteToJsonFile(FilePath, JsonStr);
        }
        return false;
    }

    /**
     * 获取当前账号基础数据
     */
    UFUNCTION()
    bool GetLocalAccountBaseData(FNeonLocalAccountData& OutData)
    {
        FString AccountID = GetAccountID();
        if (!AccountID.IsEmpty())
        {
            return LoadAccountData(AccountID, OutData);
        }
        return false;
    }

    /**
     * 保存当前账号基础数据
     */
    UFUNCTION()
    bool SaveLocalAccountBaseData(const FNeonLocalAccountData& InData)
    {
        FString AccountID = GetAccountID();
        if (!AccountID.IsEmpty())
        {
            return SaveAccountData(AccountID, InData);
        }
        return false;
    }

    /**
     * 获取本地账号数据
     * @param AccountID 账号ID
     * @param OutData 输出数据
     */
    private bool LoadAccountData(FString AccountID, FNeonLocalAccountData& OutData)
    {
        const FString FilePath = FString::Format("{0}/{1}", GetLocalAccountDataDirectory(AccountID), AccountBaseFileName);
        FString JsonStr;
        bool bRead = FFileHelper::LoadFileToString(JsonStr, FilePath);
        if (bRead && !JsonStr.IsEmpty())
        {
            bool bSuccess = FJsonObjectConverter::JsonObjectStringToUStruct(JsonStr, OutData);
            if (bSuccess)
            {
                Log("UNeonLocalDataMgrSubSystem, LoadAccountData, read success");
                return true;
            }
        }
        return false;
    }

    /**
     * 保存本地账号数据
     * @param AccountID 账号ID
     * @param InData 输入数据
     * @param AccountFileName 账号数据文件名
     */
    private bool SaveAccountData(FString AccountID, const FNeonLocalAccountData& InData)
    {
        const FString FilePath = FString::Format("{0}/{1}", GetLocalAccountDataDirectory(AccountID), AccountBaseFileName);
        FString JsonStr;
        if (FJsonObjectConverter::UStructToJsonObjectString(InData, JsonStr))
        {
            return WriteToJsonFile(FilePath, JsonStr);
        }
        return false;
    }

    /**
     * 获取当前角色基础数据
     */
    UFUNCTION()
    bool GetLocalRoleBaseData(FNeonLocalRoleData& OutData)
    {
        FString AccountID = GetAccountID();
        int64 LocalPlayerId = GetRoleID();
        if (!AccountID.IsEmpty() && LocalPlayerId != 0)
        {
            return LoadRoleData(AccountID, LocalPlayerId, OutData);
        }
        return false;
    }

    /**
     * 保存当前角色基础数据
     */
    UFUNCTION()
    bool SaveLocalRoleBaseData(const FNeonLocalRoleData& InData)
    {
        FString AccountID = GetAccountID();
        int64 LocalPlayerId = GetRoleID();
        if (!AccountID.IsEmpty() && LocalPlayerId != 0)
        {
            return SaveRoleData(AccountID, LocalPlayerId, InData);
        }
        return false;
    }

    /**
     * 获取对应角色本地数据
     * @param AccountID 账号ID
     * @param RoleID 角色ID
     * @param OutData 输出数据
     * @param RoleFileName 角色数据文件名
     */
    private bool LoadRoleData(FString AccountID, int64 RoleID, FNeonLocalRoleData& OutData)
    {
        const FString FilePath = FString::Format("{0}/{1}", GetLocalRoleDataDirectory(AccountID, RoleID), RoleBaseFileName);
        FString JsonStr;
        bool bRead = FFileHelper::LoadFileToString(JsonStr, FilePath);
        if (bRead && !JsonStr.IsEmpty())
        {
            bool bSuccess = FJsonObjectConverter::JsonObjectStringToUStruct(JsonStr, OutData);
            if (bSuccess)
            {
                Log("UNeonLocalDataMgrSubSystem, LoadRoleData, read success");
                return true;
            }
        }
        return false;
    }

    /**
     * 保存本地角色数据
     * @param AccountID 账号ID
     * @param RoleID 角色ID
     * @param InData 输入数据（只保存基础数据，角色模块数据另外单加，如设置等）
     * @param RoleFileName 角色数据文件名
     */
    private bool SaveRoleData(FString AccountID, int64 RoleID, const FNeonLocalRoleData& InData)
    {
        const FString FilePath = FString::Format("{0}/{1}", GetLocalRoleDataDirectory(AccountID, RoleID), RoleBaseFileName);
        FString JsonStr;
        if (FJsonObjectConverter::UStructToJsonObjectString(InData, JsonStr))
        {
            return WriteToJsonFile(FilePath, JsonStr);
        }
        return false;
    }

    /**
     * 写入Json文件
     */
    UFUNCTION()
    bool WriteToJsonFile(const FString& FilePath, const FString& JsonStr)
    {
        bool bWrite = FFileHelper::SaveStringToFile(JsonStr, FilePath);
        if (bWrite)
        {
            Log(f"UNeonLocalDataMgrSubSystem, WriteToJsonFile, write success, FilePath: {FilePath}");
        }
        else
        {
            Error(f"UNeonLocalDataMgrSubSystem, WriteToJsonFile, write failed, FilePath: {FilePath}");
        }
        return bWrite;
    }
} 