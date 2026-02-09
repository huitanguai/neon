// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "NeonHadesDownloaderSubsystem.generated.h"

struct FHadesTgrpResCheckEndInfo;
struct FHadesTgrpResCheckProgressInfo;
struct FHadesTgrpResCheckStartInfo;
struct FHadesTgrpBatchEndInfo;
struct FHadesTgrpBatchProgressInfo;
struct FHadesTgrpBatchStartInfo;
struct FHadesTgrpInitFailInfo;
struct FHadesTgrpInitSuccInfo;
struct FHadesTgrpInitProgressInfo;
struct FHadesDownloadMultiInfo;
struct FHadesDownloadInfo;

UENUM()
enum class ENeonHadesTgrpState : uint8
{
	Initializing,
	InitSucceed,
	InitFailed,
	Checking,
	CheckSucceed,
	CheckFailed,
	Downloading,
	DownloadSucceed,
	DownloadFailed,
	Finished,
	Canceling,
	Canceled,
	Error,
	Count
};

UENUM()
enum class ENeonHadesTgrpResState : uint8
{
	Waiting,
	Ready,
};

// 下载进度回调
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FNeonHadesDownloadProcessCallbackDelegate, const FString&, gameLevel, float, process);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FNeonHadesTgrpDownloadProcessCallbackDelegate, const FString&, Url, int64, CurDownloadBytes, int64, TotalBytesToDownload);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FNeonHadesTgrpDownloadComplete, const FString&, Url, bool, bSuccess);

USTRUCT()
struct FNeonTgrpTaskData
{
	GENERATED_BODY()
	UPROPERTY()
	FString Url;

	UPROPERTY()
	FString SavePath;

	UPROPERTY()
	ENeonHadesTgrpState State = ENeonHadesTgrpState::Initializing;
	
	UPROPERTY()
	FDateTime AddedTimeStamp;

	UPROPERTY()
	TMap<int, ENeonHadesTgrpResState> ResProgressMap;
};

USTRUCT(Blueprintable)
struct FHadesDownloadTaskData
{
	GENERATED_BODY()
	
	UPROPERTY(BlueprintReadOnly)
	int32 TaskID = 0;
	
	UPROPERTY(BlueprintReadOnly)
	FString DownloadUrl;
	
	UPROPERTY(BlueprintReadOnly)
	FString RelativeSaveFolderPath;
	
	UPROPERTY(BlueprintReadOnly)
	FString EngineSaveFolderPath;
	
	UPROPERTY(BlueprintReadOnly)
	FString AbsSaveFolderPath;
};

/**
 * 
 */
UCLASS()
class NEONGAME_API UNeonHadesDownloaderSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:

	// ~public script interface {{{
	UFUNCTION(BlueprintCallable, BlueprintCosmetic)
	bool InitializeReal(const FString& AppId, const FString& AppChannel, const FString& DeviceId, int ServerRegion, bool HasGSDK);
	
	UFUNCTION(BlueprintCallable, BlueprintCosmetic)
	FHadesDownloadTaskData Download(const FString& Url, const FString& RelativeSaveFolderPath);
	
	UFUNCTION(BlueprintCallable, BlueprintCosmetic)
	void Cancel(int TaskId, bool DeleteFile);
	// ~public script interface }}}
	
	UFUNCTION(BlueprintCallable, BlueprintCosmetic)
	bool IsInitialized() const
	{
		return bInitialized;
	}
	
	void BindingHadesCallbacks();
	
protected:
	UPROPERTY(BlueprintReadOnly, ScriptReadOnly, meta=(AllowPrivateAccess=true))
	bool bInitialized = false;

	// Tgrpid -> TgrpTask
	UPROPERTY()
	TMap<uint32, FNeonTgrpTaskData> TgrpTasks;
	
	UPROPERTY(Transient, BlueprintAssignable)
	FNeonHadesDownloadProcessCallbackDelegate HadesDownloadProcess;

	UPROPERTY(Transient, BlueprintAssignable)
	FNeonHadesTgrpDownloadProcessCallbackDelegate HadesTgrpDownloadProcess;
	
	UPROPERTY(Transient, BlueprintAssignable)
	FNeonHadesTgrpDownloadComplete HadesTgrpDownloadComplete;

protected:
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	// 加载版本信息
	void LoadPatchInfo();

	// 下载版本信息回调
	void OnLoadPatchInfo(const FHadesDownloadInfo& Info);
	void OnDownLoadPatchFile(const FHadesDownloadInfo& Info);
	void OnDownLoadPatchFiles(const FHadesDownloadInfo& Info);
	void OnLoadPatchInfoProgress(const FHadesDownloadMultiInfo& Info);
	
	// DECLARE_DELEGATE_TwoParams(FHadesEventCallbackDelegate, const FString &, const FString &);
	void OnHadesEvent(const FString &EventName, const FString &EventData) const;

	// struct FHadesTgrpInitProgressInfo
	// {
	// 	int tgrpId;
	// 	long curBytes;
	// 	long totalBytes;
	// };
	//
	void OnHadesTgrpInitProgress(const FHadesTgrpInitProgressInfo& Info);
	
	// DECLARE_DELEGATE_OneParam(FHadesTgrpInitFailDelegate, const FHadesTgrpInitFailInfo&);
	// struct FHadesTgrpInitSuccInfo
	// {
	// 	int tgrpId;
	// 	TArray<int> addResIds;
	// 	TArray<int> modResIds;
	// 	TArray<int> delResIds;
	// };
	void OnTgrpInitSucceed(const FHadesTgrpInitSuccInfo& Info);
	
	// struct FHadesTgrpInitFailInfo
	// {
	// 	int tgrpId;
	// 	int errorCode;
	// 	FString errorMsg;
	// };
	void OnTgrpInitFailed(const FHadesTgrpInitFailInfo& Info);

	// struct FHadesTgrpBatchStartInfo
	// {
	// 	int tgrpId;
	// 	int batchId;
	// 	long curBytes;
	// 	long totalBytes;
	// 	TArray<int> downloadResIds;
	// 	TArray<int> succResIds;
	// };
	void OnTgrpBatchStart(const FHadesTgrpBatchStartInfo& Info);

	// struct FHadesTgrpBatchProgressInfo
	// {
	// 	int tgrpId;
	// 	int batchId;
	// 	long curBytes;
	// 	long totalBytes;
	// 	double speed;
	// 	long curTime;
	// 	TArray<int> succResIds;
	// };
	void OnTgrpBatchProgressInfo(const FHadesTgrpBatchProgressInfo& Info);

	// struct FHadesTgrpBatchEndInfo
	// {
	// 	int tgrpId;
	// 	int batchId;
	// 	TArray<int> succResIds;
	// 	TArray<int> unfinishResIds;
	// 	int errCode;
	// 	FString errorMsg;
	// };
	void OnTgrpBatchEnd(const FHadesTgrpBatchEndInfo& Info);
	// struct FHadesTgrpResCheckStartInfo
	// {
	// 	int tgrpId;
	// 	int batchId;
	// };
	void OnTgrpResCheckStart(const FHadesTgrpResCheckStartInfo& Info);
	// struct FHadesTgrpResCheckProgressInfo
	// {
	// 	int tgrpId;
	// 	int batchId;
	// 	long curBytes;
	// 	long totalBytes;
	// 	long curTime;
	// };
	void OnTgrpResCheckProgress(const FHadesTgrpResCheckProgressInfo& Info);
	// struct FHadesTgrpResCheckEndInfo
	// {
	// 	int tgrpId;
	// 	int batchId;
	// 	TArray<int> correctResIds;
	// 	TArray<int> incorrectResIds;
	// };
	void OnTgrpResCheckEnd(const FHadesTgrpResCheckEndInfo& Info);
};
