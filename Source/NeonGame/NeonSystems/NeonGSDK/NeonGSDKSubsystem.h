
#pragma once

#include "CoreMinimal.h"
#include "Containers/Ticker.h"
#include "UnrealClient.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "TimerManager.h"
#include "Engine/TimerHandle.h"
#include "NeonSystems/NeonGameInstSubSystemBase/NeonGameInstSubsystemBase.h"
#include "ScriptSystem/ScriptSystemBase.h"
#include "NeonSystems/NeonLogin/NeonLoginSubsystem.h"
#include "NeonGSDKSubsystem.generated.h"


// 1. 定义自定义动态多播委托（承载地理位置JSON数据）
// 委托参数：const FString& - 地理位置JSON字符串（对应locationInfoData）
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnFetchLocationInfoCompleted, const FString&, LocationInfoJson);

class FSubsystemCollectionBase;

UCLASS(NotBlueprintable, Abstract, NotPlaceable, Transient, Meta = (NoBlueprintsOfChildren))
class NEONGAME_API UNeonGSDKSubsystem : public UNeonGameInstanceSubsystemBase_Client
{
	GENERATED_BODY()
public:
	static UNeonGSDKSubsystem* Get(const UObject* WorldContextObject);

	// 2. 定义公开的多播委托变量，供外部注册监听（BlueprintAssignable支持蓝图绑定）
	UPROPERTY(BlueprintAssignable, Category = "Neon|GSDK|Location")
	FOnFetchLocationInfoCompleted OnFetchLocationInfoCompleted;

	UFUNCTION(BlueprintCallable, BlueprintCosmetic)
	void FetchLocationInfoByIp();


	//UFUNCTION(BlueprintCallable, BlueprintCosmetic)
	//void SetAntiAddictionStatusCallback();

	UFUNCTION(BlueprintCallable, BlueprintCosmetic)
	void RealNameAuthWithUI();

	UFUNCTION(BlueprintCallable, BlueprintCosmetic)
	void ShowPrivacy(const FString& content);


protected:
	virtual void NativeOnGameInstanceInit(FSubsystemCollectionBase& Collection) override;
	virtual void NativeOnPreWorldBeginPlay(UWorld* CurWorld) override;
	virtual void NativeOnPostWorldEndPlay(UWorld* PendingRemoveWorld) override;
	virtual void NativeOnScriptSystemMgrShutdown() override;

private:
	// 从业务逻辑的角度上来说GsdkSys是否能够正常工作。
	bool _bIsDestroyed = false;
	
	bool _bEnableLogScenePerformance = false;
	bool _bEnableLogFramePerformance = false;

	FNeonUserAccountInfo _UserAccInfo;
	
	void _OnReceiveInitResult(bool bInitSucc);

	void _LogGpuInfo() const;
	
	void _OnEndFrame();

public:
	UFUNCTION(BlueprintCallable, BlueprintCosmetic)
	void RequestInitGSDKService(const FString &AppVersion, bool bLogScenePerformance, bool bLogFramePerformance);
	
	UFUNCTION(BlueprintCallable, BlueprintCosmetic)
	FString GetDeviceID() const;

	UFUNCTION(BlueprintCallable, BlueprintCosmetic)
	FString GetAppID() const;

	UFUNCTION(BlueprintCallable, BlueprintCosmetic)
	FString GetInstallID() const;

	UFUNCTION(BlueprintCallable, BlueprintCosmetic)
	FString GetSdkVersion() const;

	UFUNCTION(BlueprintCallable, BlueprintCosmetic)
	void WriteTrackEvent(const FString& EventName, const TMap<FString, FString>& EventData);
	
	UFUNCTION(BlueprintCallable, BlueprintCosmetic)
	void WriteTrackEventRaw(const FString& EventName, const FString& EventData);
	
	UFUNCTION(BlueprintCallable, BlueprintCosmetic)
	void UploadCustomFile(const FString& FileAbsPath);

protected:
	UPROPERTY(Transient, BlueprintReadOnly, ScriptReadOnly, meta = (AllowPrivateAccess = "true"))
	bool bIsInitedGsdkService = false;

	UFUNCTION(BlueprintImplementableEvent)
	void BP_OnFinishInitGSDKService(bool bInitSuccess);

	UFUNCTION(BlueprintImplementableEvent)
	void BP_OnUserCloseLoginWnd();
	
	UFUNCTION(BlueprintImplementableEvent)
	void BP_OnFailedToFetchRealNameState(int32 ErrorCode);

private:
	FTimerHandle _Tick2NotifyGsdkInitFinish;

#pragma region 图形分级信息
private:
	int32 _CachedGraphicLevel = 0; // 0 代表未分级，需要向gsdk请求分级信息。正确的分级信息结果为1~4.
	FTimerHandle _Tick2CheckGraphicLevel;

public:
	// 请求图形分级信息，异步。
	UFUNCTION(BlueprintCallable)
	void RequestGraphicLevelInfo();

protected:
	UFUNCTION(BlueprintImplementableEvent)
	void BP_OnFinishRequestGraphicLevelInfo(int32 GraphicLevel, bool bIsDataValid);
#pragma endregion

#pragma region 账号相关接口
public:
	// 请求登录。如果已经登录过则没有登录ui直接返回，否则会弹出sdk内置的登录ui。
	UFUNCTION(BlueprintCallable)
	void ReqestGsdkAccountLogin();

	// 账号登出并清理本地缓存信息，下次登录时需要重新验证账号，不能利用缓存信息快捷登录。
	UFUNCTION(BlueprintCallable)
	void RequestGsdkAccountLogOut();

	UFUNCTION(BlueprintCallable)
	void ShowUserCenter();
	
	void ReportUserInfoToSdk(const int64 PlayerUUID, const FString &ServerID, int32 SdkAccountType);
#pragma endregion
};
