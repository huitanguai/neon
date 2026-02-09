

#include "NeonGSDKSubsystem.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/StreamableManager.h"
#include "GameFramework/GameplayMessageSubsystem.h"
#include "GameFramework/PlayerController.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "UObject/SoftObjectPath.h"
#include "Blueprint/UserWidget.h"
#include "Kismet/GameplayStatics.h"
#include "NeonSystems/NeonLogin/NeonLoginSubsystem.h"
#include "BpFuncLibrary/NeonMisc/NeonMiscFunctionLibrary.h"
#include "Tools/NeonBlueprintFunctionLibrary.h"
#include "ScriptSystem/NeonClientScriptSystemMgr.h"
#include "Json.h"
#include "HAL/PlatformFileManager.h"
#include "Kismet/KismetStringLibrary.h"
#include "Modules/ModuleManager.h"

#if !UE_SERVER && PLATFORM_WINDOWS
#include "Widgets/SWindow.h"
#include "Windows/WindowsWindow.h"
#include "IBaseService.h"
#include "ISecurityService.h"
#include "IGPMService.h"
#include "ITrackService.h"
#include "IAccountService.h"
#include "IAccountService_Base.h"
#include "json.hpp"
#include "ILocationService.h"
#include "IRealNameService.h"
#include "IPrivacyService.h"
#include "gsdkcn.h"
#endif


DEFINE_LOG_CATEGORY_STATIC(NeonGSDK, Log, All)

/*static*/ UNeonGSDKSubsystem* UNeonGSDKSubsystem::Get(const UObject* WorldContextObject)
{
    auto GameInst = UGameplayStatics::GetGameInstance(WorldContextObject);
    if (!IsValid(GameInst) || GameInst->GetWorldContext() == nullptr) return nullptr;
    return GameInst->GetSubsystem<UNeonGSDKSubsystem>();
}

void UNeonGSDKSubsystem::NativeOnGameInstanceInit(FSubsystemCollectionBase& Collection)
{
    Super::NativeOnGameInstanceInit(Collection);
    
#if !UE_SERVER && PLATFORM_WINDOWS  // 在DS与Linux平台禁用
    FgsdkcnModule& GsdkCNModule = FModuleManager::LoadModuleChecked<FgsdkcnModule>("gsdkcn");
    GsdkCNModule.LoadGsdkDll(GetGameInstance());
#endif
    
}


void UNeonGSDKSubsystem::NativeOnPreWorldBeginPlay(UWorld* CurWorld)
{
#if !UE_SERVER && PLATFORM_WINDOWS  // 在DS与Linux平台禁用
    if (bIsInitedGsdkService && _bEnableLogScenePerformance)
    {
        FString LevelName = CurWorld->GetName();
        GSDKGPMService()->LogSceneStart(TCHAR_TO_UTF8(*LevelName));
        
        GSDKGPMService()->LogSceneLoaded(); //todo: 在合适的时机纪录loading所花的时间。
    }
#endif
}

void UNeonGSDKSubsystem::NativeOnPostWorldEndPlay(UWorld* PendingRemoveWorld)
{
#if !UE_SERVER && PLATFORM_WINDOWS  // 在DS与Linux平台禁用
    if (bIsInitedGsdkService && _bEnableLogScenePerformance)
    {
        GSDKGPMService()->LogSceneEnd(); // 保底兼容：先结束上一个统计。
    }
#endif
}

void UNeonGSDKSubsystem::NativeOnScriptSystemMgrShutdown()
{
	Super::NativeOnScriptSystemMgrShutdown();

#if !UE_SERVER && PLATFORM_WINDOWS  // 在DS与Linux平台禁用
    GetGameInstance()->GetTimerManager().ClearTimer(_Tick2CheckGraphicLevel);
    GetGameInstance()->GetTimerManager().ClearTimer(_Tick2NotifyGsdkInitFinish);

    FCoreDelegates::OnEndFrame.RemoveAll(this);
    // 系统结束时补一个SceneEnd
    if(bIsInitedGsdkService && _bEnableLogScenePerformance)
    {
        GSDKGPMService()->LogSceneEnd();
    }
    _bIsDestroyed = true; // 系统还未销毁，但是不应该继续对外提供功能了。
#endif
}

FString UNeonGSDKSubsystem::GetDeviceID() const
{
#if !UE_SERVER && PLATFORM_WINDOWS  // 在DS与Linux平台禁用
    if (bIsInitedGsdkService)
    {
        return FString(UTF8_TO_TCHAR(GSDKBaseService()->GetDeviceID()));
    }
#endif
    return FString("");
}

FString UNeonGSDKSubsystem::GetAppID() const
{
#if !UE_SERVER && PLATFORM_WINDOWS  // 在DS与Linux平台禁用
    if (bIsInitedGsdkService)
    {
        return FString(UTF8_TO_TCHAR(GSDKBaseService()->GetAppID()));
    }
#endif
    return FString("");
}

FString UNeonGSDKSubsystem::GetInstallID() const
{
#if !UE_SERVER && PLATFORM_WINDOWS  // 在DS与Linux平台禁用
    if (bIsInitedGsdkService)
    {
        return FString(UTF8_TO_TCHAR(GSDKBaseService()->GetInstallID()));
    }
#endif
    return FString("");
}

FString UNeonGSDKSubsystem::GetSdkVersion() const
{
#if !UE_SERVER && PLATFORM_WINDOWS  // 在DS与Linux平台禁用
    if (bIsInitedGsdkService)
    {
        return FString(UTF8_TO_TCHAR(GSDKBaseService()->GetGSDKVersion()));
    }
#endif
    return FString("");
}

void UNeonGSDKSubsystem::WriteTrackEvent(const FString& EventName, const TMap<FString, FString>& EventData)
{
#if !UE_SERVER && PLATFORM_WINDOWS  // 在DS与Linux平台禁用
    if (bIsInitedGsdkService)
    {
        TSharedPtr<FJsonObject> JsonEventData = MakeShareable(new FJsonObject);
        for (auto &Kvp: EventData)
        {
            JsonEventData->SetStringField(Kvp.Key, Kvp.Value);
        }

        FString StrEventData;
        TSharedRef<TJsonWriter<>> Writer = TJsonWriterFactory<>::Create(&StrEventData);
        FJsonSerializer::Serialize(JsonEventData.ToSharedRef(), Writer);
        
        GSDKTrackService()->TrackEvent(TCHAR_TO_UTF8(*EventName), TCHAR_TO_UTF8(*StrEventData));
    }
    else
    {
        UE_LOG(NeonGSDK, Warning, TEXT("[%hs] Gsdk Service尚未初始化, 无法上报TrackEvent:%s"), __FUNCTION__, *EventName);
    }
#endif
}

void UNeonGSDKSubsystem::WriteTrackEventRaw(const FString& EventName, const FString& EventData)
{
#if !UE_SERVER && PLATFORM_WINDOWS  // 在DS与Linux平台禁用
    if (bIsInitedGsdkService)
    {
        GSDKTrackService()->TrackEvent(TCHAR_TO_UTF8(*EventName), TCHAR_TO_UTF8(*EventData));
    }
    else
    {
        UE_LOG(NeonGSDK, Warning, TEXT("[%hs] Gsdk Service尚未初始化, 无法上报TrackEvent:%s"), __FUNCTION__, *EventName);
    }
#endif
}

void UNeonGSDKSubsystem::UploadCustomFile(const FString& FileAbsPath)
{
#if !UE_SERVER && PLATFORM_WINDOWS  // 在DS与Linux平台禁用
    if (bIsInitedGsdkService)
    {
        IPlatformFile& PlatformFile = FPlatformFileManager::Get().GetPlatformFile();
        if (PlatformFile.FileExists(*FileAbsPath))
        {
            FString QueryDeviceID = GetDeviceID();
            GSDKGPMService()->UploadCustomFile(TCHAR_TO_UTF8(*FileAbsPath), [FileAbsPath, QueryDeviceID](const GSDKCPP::Result& GsdkResult)
            {
                // 注意：这里不是gamethread!!!
                // 注意：这里不是gamethread!!!
                // 注意：这里不是gamethread!!!
                if (!GsdkResult.Error != 0)
                {
                    auto JsonResult = GSDKCPP::ConvertResultToJson(GsdkResult);
                    std::string JsonStr = JsonResult.dump(4);
                    UE_LOG(NeonGSDK, Error, TEXT("[%hs] 文件:%s上传失败, Mesg:%s!"), __FUNCTION__, *FileAbsPath, *FString(UTF8_TO_TCHAR(JsonStr.c_str())));
                }
                else
                {
                    UE_LOG(NeonGSDK, Log, TEXT("[%hs] 文件:%s上传成功, DeviceID:%s!"), __FUNCTION__, *FileAbsPath, *QueryDeviceID);
                }
            });
        }
        else
        {
            UE_LOG(NeonGSDK, Error, TEXT("[%hs] 文件:%s不存在，无法上传!"), __FUNCTION__, *FileAbsPath);
        }
    }
    else
    {
        UE_LOG(NeonGSDK, Warning, TEXT("[%hs] Gsdk Service尚未初始化, 无法UploadCustomFile:%s"), __FUNCTION__, *FileAbsPath);
    }
    
#endif
}

void UNeonGSDKSubsystem::_OnReceiveInitResult(bool bInitSucc)
{
#if !UE_SERVER && PLATFORM_WINDOWS  // 在DS与Linux平台禁用
    check(IsInGameThread());
    
    if (_bIsDestroyed) return;
    bIsInitedGsdkService = bInitSucc;

    if (bInitSucc)
    {
        //gsdk 沙箱服务（内网测试用)
        GSDKBaseService()->SetSandbox(true); // todo: 线上，必须为关闭状态。
        bool bIsSandboxEnable = GSDKBaseService()->IsSandboxEnable();

        //gsdk debug模式: 输出native sdk侧的log，方便调试gsdk。
        GSDKBaseService()->SetDebug(true); // todo:线上，必须关闭debug模式。
        bool bIsDebug = GSDKBaseService()->IsDebugEnable();

        // gsdk boe（线下测试环境)
        GSDKBaseService()->SetBOE(true);
        bool bIsBOE = GSDKBaseService()->IsBOEEnable();

        _LogGpuInfo();

        // 设置崩溃上报的过滤标识。
        bool bIsPackagedEnv = UNeonMiscFunctionLibrary::IsPackagedEnv();
        auto GameVersionInfo = UNeonBlueprintFunctionLibrary::GetGameVersionInfo();
        if (GameVersionInfo.IsDataValid)
        {
            FString BrunchName = GameVersionInfo.GameBranch;
            GSDKGPMService()->AddCustomFilter(TCHAR_TO_UTF8(TEXT("分支")), TCHAR_TO_UTF8(*BrunchName)); //NT, gpm网站显示中文，不需要本地化支持
            if (bIsPackagedEnv)
            {
                GSDKGPMService()->AddCustomFilter(TCHAR_TO_UTF8(TEXT("环境")), TCHAR_TO_UTF8(TEXT("包体环境"))); //NT, gpm网站显示中文，不需要本地化支持

                FString BuildType = GameVersionInfo.BuildType;
                GSDKGPMService()->AddCustomFilter(TCHAR_TO_UTF8(TEXT("build_type")), TCHAR_TO_UTF8(*BuildType)); //dev/test/shipping
            }
            else
            {
                GSDKGPMService()->AddCustomFilter(TCHAR_TO_UTF8(TEXT("环境")), TCHAR_TO_UTF8(TEXT("开发环境"))); ///NT, gpm网站显示中文，不需要本地化支持
            }
        }
        else
        {
            UE_LOG(NeonGSDK, Error, TEXT("UNeonBlueprintFunctionLibrary::GetGameVersionInfo(), Data is invalid!!!"));
        }

        // LogScene
        if (_bEnableLogScenePerformance)
        {
            FString LevelName = UGameplayStatics::GetCurrentLevelName(GetGameInstance(),true);
            GSDKGPMService()->LogSceneStart(TCHAR_TO_UTF8(*LevelName));
        }
        // LogFrame
        if (_bEnableLogFramePerformance)
        {
            FCoreDelegates::OnEndFrame.AddUObject(this, &UNeonGSDKSubsystem::_OnEndFrame);
        }

        UE_LOG(NeonGSDK, Log, TEXT("GSDK Init Success, DeviceID:%s, AppID:%s, InstallID:%s, SdkVersion:%s, IsDebugMode:%d, IsInSandBox:%d, IsBOE:%d"), *GetDeviceID(), *GetAppID(), *GetInstallID(), *GetSdkVersion(), bIsDebug, bIsSandboxEnable, bIsBOE);
    }

    // 回调as。
    // 实测发现：由于gsdk执行时机过早，在引擎PostLoad立即回调as脚本会导致引擎报错，因此做一下延迟。
    if (!FUObjectThreadContext::Get().IsRoutingPostLoad)
    {
        BP_OnFinishInitGSDKService(bIsInitedGsdkService); // call to as script
    }
    else
    {
        TWeakObjectPtr<UNeonGSDKSubsystem> WeakThis = this;
        GetGameInstance()->GetTimerManager().SetTimer(_Tick2NotifyGsdkInitFinish, [WeakThis]() 
        {
            if (!WeakThis.IsValid() || WeakThis->_bIsDestroyed) return;

            if (FUObjectThreadContext::Get().IsRoutingPostLoad)
            {
                WeakThis->GetGameInstance()->GetTimerManager().ClearTimer(WeakThis->_Tick2NotifyGsdkInitFinish);
                WeakThis->BP_OnFinishInitGSDKService(WeakThis->bIsInitedGsdkService); // call to as script
            }
            }, 0.5f, true
        );
    }

    
#endif
}

void UNeonGSDKSubsystem::_LogGpuInfo() const
{
#if !UE_SERVER && PLATFORM_WINDOWS  // 在DS与Linux平台禁用
    if (bIsInitedGsdkService)
    {
        UE_LOG(NeonGSDK, Log, TEXT("GPU: %s"), *GRHIAdapterName);
        UE_LOG(NeonGSDK, Log, TEXT("GPU Driver Version: %s"), *GRHIAdapterInternalDriverVersion);
        UE_LOG(NeonGSDK, Log, TEXT("GPU User Driver Version: %s"), *GRHIAdapterUserDriverVersion);
        UE_LOG(NeonGSDK, Log, TEXT("GPU Vendor ID: %d"), GRHIVendorId);
        UE_LOG(NeonGSDK, Log, TEXT("GPU Device ID: %d"), GRHIDeviceId);
        
    }
#endif
}

void UNeonGSDKSubsystem::_OnEndFrame()
{
#if !UE_SERVER && PLATFORM_WINDOWS  // 在DS与Linux平台禁用
    if (bIsInitedGsdkService && _bEnableLogFramePerformance && !_bIsDestroyed)
    {
        GSDKGPMService()->LogFrameEnd();
    }
#endif
}


void UNeonGSDKSubsystem::RequestInitGSDKService(const FString& AppVersion, bool bLogScenePerformance, bool bLogFramePerformance)
{
#if !UE_SERVER && PLATFORM_WINDOWS  // 在DS与Linux平台禁用
    
    check(!bIsInitedGsdkService); // 不允许重复进入
    if (_bIsDestroyed) return;

#if !UE_BUILD_SHIPPING
    #if WITH_EDITOR  // 内部测试用，关闭GP
        GSDKSecurityService()->DisableGP();
    #endif
#endif
    
    GSDKSecurityService()->DisableGP(); // 【20260115】临时: 强制关闭gp.dll的运行，因为gp.dll已经改名（为了避免影响rider调试!）

    _bEnableLogScenePerformance = bLogScenePerformance;
    _bEnableLogFramePerformance = bLogFramePerformance;

    UE_LOG(NeonGSDK, Log, TEXT("GSDK start init , AppVersion:%s"), *AppVersion);
    GSDKBaseService()->SetApplicationVersion(TCHAR_TO_ANSI(*AppVersion)); // init之前调用
    
    TWeakObjectPtr<UNeonGSDKSubsystem> WeakThis = this;
    GSDKBaseService()->Initialize([WeakThis](const GSDKCPP::Result& GsdkResult) {
        if (!WeakThis.IsValid() || WeakThis->_bIsDestroyed) return;

        bool bInitSucc = GsdkResult.Error == 0;
        if (!bInitSucc)
        {
            auto JsonResult = GSDKCPP::ConvertResultToJson(GsdkResult);
            std::string JsonStr = JsonResult.dump(4);
            UE_LOG(NeonGSDK, Error, TEXT("GSDK Init Fail, ErrorCode:%d, Mesg:%s"), GsdkResult.Error, *FString(UTF8_TO_TCHAR(JsonStr.c_str())));
        }
        
        AsyncTask(ENamedThreads::GameThread, [WeakThis, bInitSucc]() -> void {
            if (!WeakThis.IsValid() || WeakThis->_bIsDestroyed) return;
            WeakThis->_OnReceiveInitResult(bInitSucc);
        });
    });
#endif
}

void UNeonGSDKSubsystem::RequestGraphicLevelInfo()
{
#if !UE_SERVER && PLATFORM_WINDOWS  // 在DS与Linux平台禁用
    if (!bIsInitedGsdkService || _bIsDestroyed) return;
    
    if (_CachedGraphicLevel > 0)
    {
        BP_OnFinishRequestGraphicLevelInfo(_CachedGraphicLevel, true);
        return;
    }

    if (_Tick2CheckGraphicLevel.IsValid())
    {
        //已经有请求了，继续等待。
        return;
    }
    
    TWeakObjectPtr<UNeonGSDKSubsystem> WeakThis = this;
    GetGameInstance()->GetTimerManager().SetTimer(_Tick2CheckGraphicLevel, [WeakThis]() {
        if (!WeakThis.IsValid() || WeakThis->_bIsDestroyed) return;

        int Level = GSDKGPMService()->GraphicLevel();
        if (Level <= 0)
        {
            // gsdk服务无响应/返回值异常，继续等待
        }
        else
        {
            UE_LOG(NeonGSDK, Log, TEXT("OnFinishRequestGraphicLevelInfo, GraphicLevel:%d"), Level);
            WeakThis->_CachedGraphicLevel = Level;
            WeakThis->GetGameInstance()->GetTimerManager().ClearTimer(WeakThis->_Tick2CheckGraphicLevel);
            WeakThis->BP_OnFinishRequestGraphicLevelInfo(Level, Level > 0);
        }
    }, 0.1f, true);
#endif
}

void UNeonGSDKSubsystem::ReqestGsdkAccountLogin()
{
#if !UE_SERVER && PLATFORM_WINDOWS  // 在DS与Linux平台禁用
    if (!bIsInitedGsdkService || _bIsDestroyed) return;
    
    // 处理登录账号窗口 View，后面登录的时候打开页面需要
    if (GEngine != nullptr && GEngine->GameViewport != nullptr && GEngine->GameViewport->GetWindow().IsValid())
    {
        const TSharedPtr<FGenericWindow> NativeWindow = GEngine->GameViewport->GetWindow()->GetNativeWindow();
#if PLATFORM_WINDOWS || PLATFORM_MAC
#if PLATFORM_WINDOWS
        const auto Window = static_cast<FWindowsWindow*>(NativeWindow.Get());
        const auto HWnd = Window->GetHWnd();
#else
        const auto Window = static_cast<FMacWindow*>(NativeWindow.Get());
        const auto HWnd = Window->GetOSWindowHandle();
#endif
        UE_LOG(LogTemp, Display, TEXT("UChannelAgent::RefreshNativeWindowHandle, HWND == %lld"), reinterpret_cast<int64_t>(HWnd));
        GSDKBaseService()->SetWindowHWND(HWnd);
#endif
    }
    
    TWeakObjectPtr<UNeonGSDKSubsystem> WeakThis = this;
    GSDKCPP::LoginCallBack loginCallback = [WeakThis](const GSDKCPP::Result& GsdkResult, const GSDKCPP::AccountInfo& Info) {
        if (!WeakThis.IsValid() || WeakThis->_bIsDestroyed) return;

        // 把gsdk中定义的AccountInfo重新定义一个结构出来，并把数值copy出来。
        FNeonUserAccountInfo UserAccInfo;
        UserAccInfo.AccountType = (int32)Info.AccountType;
        UserAccInfo.AccountUUID = FString(Info.OpenID.c_str());
        UserAccInfo.AccessToken = FString(Info.Token.c_str());
        UserAccInfo.IsGuest = Info.IsGuest;
        UserAccInfo.CancelLogoff = Info.CancelLogoff;
        UserAccInfo.LoginTime = FString(UTF8_TO_TCHAR(Info.LoginTime.c_str()));
        UserAccInfo.NickName = FString(UTF8_TO_TCHAR(Info.NickName.c_str()));
        UserAccInfo.EncryptedNickname = FString(UTF8_TO_TCHAR(Info.EncryptedNickname.c_str()));
        UserAccInfo.AvatarUrl = FString(UTF8_TO_TCHAR(Info.AvatarUrl.c_str()));
        UserAccInfo.EternalAvatar = FString(UTF8_TO_TCHAR(Info.EternalAvatar.c_str()));
        UserAccInfo.DeleteAccountStatus = Info.DeleteAccountStatus;

        // data
        TSharedPtr<FJsonObject> AccountJsonObject = MakeShareable(new FJsonObject);
        AccountJsonObject->SetNumberField("userType", UserAccInfo.AccountType);
        AccountJsonObject->SetNumberField("DeleteAccountStatus", UserAccInfo.DeleteAccountStatus);
        AccountJsonObject->SetStringField("accessToken", UserAccInfo.AccessToken);
        AccountJsonObject->SetStringField("openID", UserAccInfo.AccountUUID);
        AccountJsonObject->SetStringField("userId", FString(Info.UserID.c_str()));
        AccountJsonObject->SetStringField("LoginTime", UserAccInfo.LoginTime);
        AccountJsonObject->SetStringField("NickName", UserAccInfo.NickName);
        AccountJsonObject->SetStringField("EncryptedNickname", UserAccInfo.EncryptedNickname);
        AccountJsonObject->SetStringField("AvatarUrl", UserAccInfo.AvatarUrl);
        AccountJsonObject->SetStringField("EternalAvatar", UserAccInfo.EternalAvatar);
        AccountJsonObject->SetBoolField("isGuest", UserAccInfo.IsGuest);

        FString AccountData;
        TSharedRef<TJsonWriter<>> Writer = TJsonWriterFactory<>::Create(&AccountData);
        TSharedPtr<FJsonObject> LoginJsonObject = MakeShareable(new FJsonObject);
        LoginJsonObject->SetObjectField("data", AccountJsonObject);
        FJsonSerializer::Serialize(LoginJsonObject.ToSharedRef(), Writer);
        
        int32 ErrorCode = GsdkResult.Error;
        if (ErrorCode != 0)
        {
            auto GsdkErrorObject = GSDKCPP::ConvertResultToJson(GsdkResult);
            FString ErrorMesg = FString(UTF8_TO_TCHAR(GsdkErrorObject.dump(4).c_str()));
            
            UE_LOG(NeonGSDK, Error, TEXT("Gsdk account login failed, errorCode:%d, AccountData:%s, ErrorMesg:%s"), ErrorCode, *AccountData, *ErrorMesg);
            return;
        }
        else
        {
            UE_LOG(NeonGSDK, Log, TEXT("Gsdk account login succ, errorCode:%d, AccountData:%s"), ErrorCode, *AccountData);
            AsyncTask(ENamedThreads::GameThread, [WeakThis, UserAccInfo]() {
                if (!WeakThis.IsValid() || WeakThis->_bIsDestroyed) return;
                
                WeakThis->_UserAccInfo = UserAccInfo;
                WeakThis->RealNameAuthWithUI();
            });
        }
    };

    GSDKCPP::AccountPanelClosed closeCallback = [WeakThis]() {
        if (!WeakThis.IsValid() || WeakThis->_bIsDestroyed) return;
        
        AsyncTask(ENamedThreads::GameThread, [WeakThis]() {
            if (!WeakThis.IsValid() || WeakThis->_bIsDestroyed) return;
            UE_LOG(NeonGSDK, Log, TEXT("GSDK LoginWithUI closed"));
            WeakThis->BP_OnUserCloseLoginWnd();
        });
    };

    GSDKCPP::LoginWithUI loginInfo;
    GSDKAccountService()->Login(loginInfo, loginCallback, closeCallback);
#endif
}

void UNeonGSDKSubsystem::RequestGsdkAccountLogOut()
{
#if !UE_SERVER && PLATFORM_WINDOWS  // 在DS与Linux平台禁用
    if (!bIsInitedGsdkService) return;

    FString GSDKLogString = TEXT("GSDK Start Logout...");
    TWeakObjectPtr<UNeonGSDKSubsystem> WeakThis = this;
    GSDKCPP::LogoutCallback logoutCallback = [WeakThis](const GSDKCPP::Result& GsdkResult){
        if (!WeakThis.IsValid()) return;
        
        auto JsonObj= GSDKCPP::ConvertResultToJson(GsdkResult);
        FString ResultStr = FString(UTF8_TO_TCHAR(JsonObj.dump(4).c_str()));
        
        UE_LOG(NeonGSDK, Log, TEXT("Gsdk FinishLogout, IsSucc:%d, Mesg:%s"), GsdkResult.Error==0, *ResultStr);
    };
    GSDKAccountService()->Logout(logoutCallback, true);
#endif
}

void UNeonGSDKSubsystem::ShowUserCenter()
{
    // todo: 有需求再开发
}

void UNeonGSDKSubsystem::ReportUserInfoToSdk(const int64 PlayerUUID, const FString &ServerID, int32 SdkAccountType)
{
#if !UE_SERVER && PLATFORM_WINDOWS  // 在DS与Linux平台禁用
    if (!bIsInitedGsdkService || _bIsDestroyed) return;
    
    auto *RoleId = TCHAR_TO_UTF8(*UKismetStringLibrary::Conv_Int64ToString(PlayerUUID));
    GSDKSecurityService()->ReportUserInfo(RoleId, TCHAR_TO_UTF8(*ServerID), GSDKCPP::AccountType(SdkAccountType));
#endif
}

void UNeonGSDKSubsystem::FetchLocationInfoByIp()
{
#if !UE_SERVER && PLATFORM_WINDOWS  // 在DS与Linux平台禁用
    if (!bIsInitedGsdkService || _bIsDestroyed) return;
    
    TWeakObjectPtr<UNeonGSDKSubsystem> WeakThis = this;
    GSDKCPP::FetchLocationInfoCallBack fetchBack = [WeakThis](const GSDKCPP::Result& result,const GSDKCPP::LocationInfo& locationInfo) ->void
    {
            if (!WeakThis.IsValid() || WeakThis->_bIsDestroyed) return;
            
            GSDKCPP::LocationInfo _locationInfo = locationInfo;
            json j;
            _locationInfo.to_json(j, _locationInfo);
            std::string jsonString = j.dump(4);

            json resultJson = GSDKCPP::ConvertResultToJson(result);
            std::string resultStr = resultJson.dump(4);

            FString LocationInfoJson = UTF8_TO_TCHAR(jsonString.c_str());

            // 4. 关键：在GameThread中广播委托（避免线程安全问题）
            AsyncTask(ENamedThreads::GameThread, [WeakThis, LocationInfoJson]() 
            {
                // 再次检查对象有效性（主线程中二次确认）
                if (!WeakThis.IsValid() || WeakThis->_bIsDestroyed) return;
                
                // 5. 广播多播委托，传递地理位置JSON数据
                WeakThis->OnFetchLocationInfoCompleted.Broadcast(LocationInfoJson);
            });
        };
    GSDKLocationService()->FetchLocationInfoByIp(fetchBack);
#endif
}


void UNeonGSDKSubsystem::RealNameAuthWithUI()
{
#if !UE_SERVER && PLATFORM_WINDOWS  // 在DS与Linux平台禁用
    if (!bIsInitedGsdkService || _bIsDestroyed) return;
    
    TWeakObjectPtr<UNeonGSDKSubsystem> WeakThis = this;
    GSDKRealNameService()->FetchRealNameState([WeakThis](const GSDKCPP::Result& result, const GSDKCPP::RealNameState& s) -> void
        {
            if (!WeakThis.IsValid() || WeakThis->_bIsDestroyed) return;
        
            if (result.IsSuccess()) 
            {
                if (!s.IsVerified || s.NeedParentVerify)  // 开启实名制流程
                {
                    GSDKRealNameService()->RealNameAuthWithUI([WeakThis](const GSDKCPP::Result& result) 
                    {
                        if (!WeakThis.IsValid() || WeakThis->_bIsDestroyed) return;
                        
                        UE_LOG(NeonGSDK, Log, TEXT("UNeonGSDKSubsystem RealNameAuthWithUI(), result Error:%d"), result.Error);
                        if (result.Error == 0)
                        {
                            UE_LOG(NeonGSDK, Log, TEXT("UNeonGSDKSubsystem RealNameAuthWithUI()实名认证流程成功!!!"));
                            AsyncTask(ENamedThreads::GameThread, [WeakThis]() {
                                if (!WeakThis.IsValid() || WeakThis->_bIsDestroyed) return;
                                UNeonLoginSubsystem* LoginSys = UNeonLoginSubsystem::Get(WeakThis.Get());
                                if (LoginSys == nullptr) return;
                                auto DeviceID = WeakThis->GetDeviceID();
                                LoginSys->OnReceiveAccountInfoFromGSDK(WeakThis->_UserAccInfo, DeviceID);
                                });
                        }
                        else
                        {
                            json j_result = GSDKCPP::ConvertResultToJson(result);
                            std::string jsonString = j_result.dump(4);  // 保存到局部变量
                            FString ResultStr = FString(UTF8_TO_TCHAR(jsonString.c_str()));
                            
                            UE_LOG(NeonGSDK, Warning, TEXT("UNeonGSDKSubsystem RealNameAuthWithUI()实名认证流程中断, Code:%d, Mesg:%s!!!"), result.Error, *ResultStr);
                            // 实名制验证流程未成功，则强制登出账号，然后重走账号登录流程。
                            WeakThis->RequestGsdkAccountLogOut();
                            WeakThis->ReqestGsdkAccountLogin();
                        }

                    });
                }
                else // 不需要开启实名制验证流程，直接进入登录流程。
                {
                    // json j_result = GSDKCPP::ConvertResultToJson(result);
                    // std::string jsonString = j_result.dump(4);  // 保存到局部变量
                    //
                    // GSDKCPP::RealNameState _s = s;
                    // json j;
                    // _s.to_json(j, _s);
                    // std::string jsonString2 = j.dump(4);  // 保存到局部变量

                    AsyncTask(ENamedThreads::GameThread, [WeakThis]() {
                        if (!WeakThis.IsValid() || WeakThis->_bIsDestroyed) return;
                       UNeonLoginSubsystem* LoginSys = UNeonLoginSubsystem::Get(WeakThis.Get());
                       if (LoginSys == nullptr) return;
                       auto DeviceID = WeakThis->GetDeviceID();
                       LoginSys->OnReceiveAccountInfoFromGSDK(WeakThis->_UserAccInfo, DeviceID);
                   });
                }
            }
            else {
                json j_result = GSDKCPP::ConvertResultToJson(result);
                std::string jsonString = j_result.dump(4);  // 保存到局部变量

                GSDKCPP::RealNameState _s = s;
                json j;
                _s.to_json(j, _s);
                std::string jsonString2 = j.dump(4);  // 保存到局部变量
                
                FString ResultStr = FString(UTF8_TO_TCHAR(jsonString.c_str()));
                UE_LOG(NeonGSDK, Error, TEXT("UNeonGSDKSubsystem FetchRealNameState()失败, 无法获取账号的实名认证状态!!! result Error:%d , message:%s"), result.Error, *ResultStr);
                
                int32 ErrorCode = result.Error;
                AsyncTask(ENamedThreads::GameThread, [WeakThis, ErrorCode]() {
                    if (!WeakThis.IsValid() || WeakThis->_bIsDestroyed) return;
                    WeakThis->BP_OnFailedToFetchRealNameState(ErrorCode);
                    });
            }
        });
#endif
}

void UNeonGSDKSubsystem::ShowPrivacy(const FString& content)
{
#if !UE_SERVER && PLATFORM_WINDOWS  // 在DS与Linux平台禁用
    if (!bIsInitedGsdkService || _bIsDestroyed) return;
    
    TWeakObjectPtr<UNeonGSDKSubsystem> WeakThis = this;
    auto callback = [WeakThis](bool agree) {};
    
    if (content.IsEmpty()) 
    {
        GSDKPrivacyService()->ShowPrivacy(nullptr, callback);
    }
    else {
        GSDKPrivacyService()->ShowPrivacy(TCHAR_TO_UTF8(*content), callback);
    }
#endif
}