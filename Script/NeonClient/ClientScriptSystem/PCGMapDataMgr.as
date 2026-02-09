enum EPcgMapPakFileDownloadState 
{
    // ps: 数值和pb协议对应，请勿调整枚举数值。
	eNeon,
	eDownloadStart = 1,
	eDownloading = 2,
    eDownloadSucc = 3,
	eDownloadFailed = 4,
	eMountFailed = 5,
	eMountSucc = 6,
}

delegate void FOnPcgMapPakFileDownloadAndMountEvent(FString url, EPcgMapPakFileDownloadState eCurState);

// 用于管理pcg地图数据的下载，本地存储等逻辑。
class UPCGMapDataMgr : UScriptSystemBase
{
	private FHadesDownloadTaskData _CurTask;
	private UNeonHadesDownloaderSubsystem _HadesDownloader = nullptr;
	private TMap<FString, FString> _CachedUrl2SaveDirPath;
	private FOnPcgMapPakFileDownloadAndMountEvent _Callback;
	private FDateTime _DownloadStartTime;

	UFUNCTION(BlueprintOverride)
	private void OnPostInit()
	{
		_HadesDownloader = UNeonHadesDownloaderSubsystem::Get();
		check(IsValid(_HadesDownloader));

		_HadesDownloader.HadesTgrpDownloadProcess.AddUFunction(this, n"_OnUpdateTgrpDownloadProgress");
		_HadesDownloader.HadesTgrpDownloadComplete.AddUFunction(this, n"_OnTgrpDownloadCompelete");
	}

	UFUNCTION(BlueprintOverride)
	private void OnPreDestroy()
	{
		_CancelCurDownloadTask();

		if (IsValid(_HadesDownloader))
		{
			_HadesDownloader.HadesDownloadProcess.UnbindObject(this);
			_HadesDownloader.HadesTgrpDownloadProcess.UnbindObject(this);
			_HadesDownloader.HadesTgrpDownloadComplete.UnbindObject(this);
		}
		_HadesDownloader = nullptr;
	}

	void LoadCachedDataOnPlayerLogin()
	{
		// 从Local save中加载缓存数据：要做一遍效验确保数据合法性。
		auto LocalDataSys = UNeonLocalDataMgrSubSystem::Get();
		if (IsValid(LocalDataSys))
		{
			
			FNeonLocalRoleData PlayerSavedData;
			if (LocalDataSys.GetLocalRoleBaseData(PlayerSavedData))
			{
				bool bHasInvalidData = false;
				for (const auto& Kvp : PlayerSavedData.PCGMapUrl2DownloadFolderPath)
				{
					bool bIsRecordValid = false;
					auto SavedDirPath = Kvp.GetValue();
					if (FPaths::DirectoryExists(SavedDirPath))
					{
						if (PCGMapUtils::FindPakFilesInFolder(SavedDirPath).Num() > 0)
						{
							Log(f"UPCGMapDataMgr._LoadCachedData, find a valid cache record:{Kvp.GetKey()}, {SavedDirPath}");
							_CachedUrl2SaveDirPath.Add(Kvp.GetKey(), SavedDirPath);
							bIsRecordValid = true;
						}
						else
						{
							PCGMapUtils::DeleteFolder(SavedDirPath);
						}
					}
					bHasInvalidData = bHasInvalidData || bIsRecordValid;
				}

				if(bHasInvalidData)
				{
					_SaveCachedData();
				}
			}
		}
	}

	FString GetCachedDownloadFolderPathByUrl(FString DownloadUrl)
	{
		FString CahedDownloadFilePath;
		if (_CachedUrl2SaveDirPath.Find(DownloadUrl, CahedDownloadFilePath))
		{
			return CahedDownloadFilePath;
		}

		return FString();
	}

	private void _SaveCachedData()
	{
		// 把sys中更新后的数据回写到local save中。
		auto LocalDataSys = UNeonLocalDataMgrSubSystem::Get();
		if (IsValid(LocalDataSys))
		{
			FNeonLocalRoleData PlayerSavedData;
			if (LocalDataSys.GetLocalRoleBaseData(PlayerSavedData))
			{
				PlayerSavedData.PCGMapUrl2DownloadFolderPath.Empty();
				for (const auto& Kvp : _CachedUrl2SaveDirPath)
				{
					auto SavedDirPath = Kvp.GetValue();
					if (FPaths::DirectoryExists(SavedDirPath))
					{
						PlayerSavedData.PCGMapUrl2DownloadFolderPath.Add(Kvp.GetKey(), SavedDirPath);
					}
				}
			}
			LocalDataSys.SaveLocalRoleBaseData(PlayerSavedData);
		}
	}

	UFUNCTION()
	private void _OnUpdateTgrpDownloadProgress(FString DownloadUrl, int64 CurDownloadBytes, int64 TotalBytes)
	{
		if (DownloadUrl == _CurTask.DownloadUrl)
		{
			Log(f"PCGMapDataMgr.DownloadUrl，更新进度， url:{DownloadUrl}, CurByteCount:{CurDownloadBytes}, TotalBytes:{TotalBytes}, 进度:{100.0f* CurDownloadBytes/TotalBytes}%");

			// todo:通知房间服务器。
			_Callback.ExecuteIfBound(DownloadUrl, EPcgMapPakFileDownloadState::eDownloading);
		}
		else
		{
			Warning(f"未关注的下载进度更新行为, url:{DownloadUrl}, CurByteCount:{CurDownloadBytes}, TotalBytes:{TotalBytes}");
		}
	}

	UFUNCTION()
	private void _OnTgrpDownloadCompelete(FString DownloadUrl, bool bIsSucc)
	{
		auto CostTime = FTimespan(FDateTime::Now().GetTicks() - _DownloadStartTime.GetTicks()).GetTotalSeconds();
		if (DownloadUrl == _CurTask.DownloadUrl)
		{
			if (!bIsSucc)
			{
				Warning(f"PCGMapDataMgr.DownloadUrl, 下载失败， url:{DownloadUrl}, costTime:{CostTime} sec");
				_CancelCurDownloadTask();
				return;
			}
			else
			{
				Log(f"PCGMapDataMgr.DownloadUrl，下载完成， url:{DownloadUrl}, AbsSavedDir:{_CurTask.AbsSaveFolderPath} costTime:{CostTime} sec");
				// 把回调先转移出去。
				auto NotifyCallback = _Callback;
				_Callback = FOnPcgMapPakFileDownloadAndMountEvent(); // 立即重置回调。
                auto SavedDirPath = _CurTask.EngineSaveFolderPath;
                _CurTask = FHadesDownloadTaskData(); // 重置数据。

				// 通知房间服务器。
				auto bMountSucc = _TryMountPakFileInDir(SavedDirPath);
				if (bMountSucc)
				{
					_CachedUrl2SaveDirPath.Add(DownloadUrl, SavedDirPath);
					_SaveCachedData(); // 立即存储一次。
					NotifyCallback.ExecuteIfBound(DownloadUrl, EPcgMapPakFileDownloadState::eMountSucc);
				}
				else
				{
					NotifyCallback.ExecuteIfBound(DownloadUrl, EPcgMapPakFileDownloadState::eMountFailed);
				}
			}
		}
		else
		{
			Warning(f"未关注的下载行为, url:{DownloadUrl}, bIsSucc:{bIsSucc}");
		}
	}

	private bool _TryMountPakFileInDir(FString DownloadFolderPath)
	{
		if (!FPaths::DirectoryExists(DownloadFolderPath))
		{
			Error(f"_TryMountPakFileInDir， 异常:目录:{DownloadFolderPath}不存在!");
			return false;
		}

		auto AllPakFilePaths = PCGMapUtils::FindPakFilesInFolder(DownloadFolderPath);
		if (AllPakFilePaths.Num() == 0)
		{
			Error(f"_TryMountPakFileInDir， 异常:目录:{DownloadFolderPath}下面找不到任何的pak文件");
			return false;
		}

		// bool bMountSucc = true;
		for (const auto& PakFilePath : AllPakFilePaths)
		{
			auto bMountSucc = PCGMapUtils::MountPakFile(PakFilePath, 9999, FPaths::ProjectContentDir());
			if (!bMountSucc)
			{
				Error(f"_TryMountPakFileInDir，异常:无法加载pcg地图pak文件:{PakFilePath}");
				return false;
			}
		}

		return true;
	}

	private void _CancelCurDownloadTask()
	{
		if (_CurTask.TaskID != 0)
		{
			Warning(f"PCGMapDataMgr.CancelCurDownloadTask, TaskID:{_CurTask.TaskID}, DownloadUrl:{_CurTask.DownloadUrl}, RelPath:{_CurTask.RelativeSaveFolderPath}, AbsPath:{_CurTask.AbsSaveFolderPath}");

			auto DownloadUrl = _CurTask.DownloadUrl;
			// 把回调先转移出去。
			auto NotifyCallback = _Callback;
			_Callback = FOnPcgMapPakFileDownloadAndMountEvent(); // 立即重置回调。

			if (IsValid(_HadesDownloader))
			{
				_HadesDownloader.Cancel(_CurTask.TaskID, true);
			}
			PCGMapUtils::DeleteFolder(_CurTask.EngineSaveFolderPath); // 删除下载用到的文件夹
			_CurTask = FHadesDownloadTaskData();										// 重置数据。

			NotifyCallback.ExecuteIfBound(DownloadUrl, EPcgMapPakFileDownloadState::eDownloadFailed);
		}
	}

	void RequestDownloadPCGMap(FString DownloadUrl, FOnPcgMapPakFileDownloadAndMountEvent Callback)
	{
		if (_CurTask.TaskID != 0)
		{
			Warning(f"PCGMapDataMgr.RequestDownloadPCGMap, 暂时不支持并发下载!");
			_CancelCurDownloadTask();
		}

		// 先查找缓存
		FString CahedDownloadFilePath;
		if (_CachedUrl2SaveDirPath.Find(DownloadUrl, CahedDownloadFilePath))
		{
			auto bMountSucc = _TryMountPakFileInDir(CahedDownloadFilePath);
			if (bMountSucc)
			{
				Log(f"PCGMapDataMgr.RequestDownloadPCGMap, 本地缓存有效，无需启动下载，直接返回！");
				Callback.ExecuteIfBound(DownloadUrl, EPcgMapPakFileDownloadState::eMountSucc);
				return;
			}
			else
			{
				PCGMapUtils::DeleteFolder(CahedDownloadFilePath); // pak无法挂载成功的目录，立即删除
			}
		}

		_Callback = Callback;

		// auto X = FPaths::GetCleanFilename(DownloadUrl);
		FString TimeNow = FDateTime::Now().ToString("%Y%m%d_%H%M%S");
		_CurTask = _HadesDownloader.Download(DownloadUrl, "PCGMaps-AsOne_" + TimeNow);
		if (_CurTask.TaskID == 0)
		{
			Error(f"PCGMapDataMgr.RequestDownloadPCGMap() 下载PCG地图流程启动失败， url:{DownloadUrl}");
			_CurTask = FHadesDownloadTaskData(); // 重置数据。
			_Callback = FOnPcgMapPakFileDownloadAndMountEvent();
			Callback.ExecuteIfBound(DownloadUrl, EPcgMapPakFileDownloadState::eDownloadFailed);
		}
		else
		{
			_DownloadStartTime = FDateTime::Now();
			Callback.ExecuteIfBound(DownloadUrl, EPcgMapPakFileDownloadState::eDownloadStart);
			Log(f"PCGMapDataMgr.RequestDownloadPCGMap()，下载PCG地图流程启动成功, taskID:{_CurTask.TaskID}, url:{_CurTask.DownloadUrl}, SavePath:{_CurTask.AbsSaveFolderPath}");
		}
	}
}