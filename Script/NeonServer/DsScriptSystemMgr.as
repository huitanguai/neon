// neon项目， DedicatedServer上用到的所有的ScriptSystem的管理器
class UNeonDsSysMgr : UNeonDsScriptSystemMgr
{
	UFUNCTION(BlueprintOverride)
	private void OnGameInstanceInit()
	{
		// ds的GameInstance启动时的回调，首帧，此时场景资源等大部分资源都尚未就绪!
		Log("UNeonDsSysMgr::OnGameInstanceInit()");

		CppCallAsProxy = NewObject(this, UScriptDsCppCallAs);

		auto DTLoadSys = UDTAccessSystem::Get();
        DTLoadSys.InitLoadAllData(FSoftObjectPath("/Game/Gameplay/DataTable/DT_AllData.DT_AllData"));

		// 根据输入参数，引擎启动时立即挂载动态的pcg地图对应的pcg文件
		FString DynPakFolderPath;
		if(FParse::Value(FCommandLine::Get(), "PakFolderPath=", DynPakFolderPath))
		{
			DynPakFolderPath = DynPakFolderPath.TrimStartAndEnd();
			if(!DynPakFolderPath.StartsWith("null", ESearchCase::IgnoreCase)) // "null"表示空。
			{
				_MountDynamicePakFileInFolder(DynPakFolderPath);
			}
		}
	}

	UFUNCTION(BlueprintOverride)
	private void OnScriptSystemMgrStart(const UWorld StartFromWorld)
	{
        Log(f"UNeonDsSysMgr::OnScriptSystemMgrStart(), InitWorld:{StartFromWorld.GetPathName()}");

		RequestRegisterAllScriptSystem();
	}

	UFUNCTION(BlueprintOverride)
    private void OnPreWorldBeginPlay(UWorld NewMapWorld) // 切换场景且WorldPreBeginPlay时走到此处。
    {
        Log(f"UNeonDsSysMgr::OnPreWorldBeginPlay, NewWorld:{NewMapWorld.GetPathName()}");
    }

	UFUNCTION(BlueprintOverride)
    private void OnPostWorldEndPlay(UWorld PendingRemoveWorld)
    {
        Log(f"UNeonDsSysMgr::OnPostWorldEndPlay, OldWorld:{PendingRemoveWorld.GetName()}");
    }

	UFUNCTION(BlueprintOverride)
	private void OnRequestRegisterAllScriptSystem()
	{
		// 注意SubScriptSystem之间的顺序，顺序创建，逆序销毁!!!
		auto PbMesgDispatchHelper = NewObject(this, UNeonPbMesgHandleSubSystem);
        RegisterAndInitSubScriptSystem(n"PbMesgDispatchHelper", PbMesgDispatchHelper, EScriptSysType::ePbHelperSys);

        DsLogicSubSys = NewObject(this, UNeonDsLogicSubsystemAS);
        RegisterAndInitSubScriptSystem(n"DsLogicSubSystem", DsLogicSubSys, EScriptSysType::eDsLogicSys);

		InteractDeviceSubSys = NewObject(this, UNeonInteractDeviceSubsystemAS);
        RegisterAndInitSubScriptSystem(n"InteractDeviceSubSystem", InteractDeviceSubSys, EScriptSysType::eInteractDeviceSys);
	}

	UFUNCTION(BlueprintOverride)
	private void OnRequestDestroyAllScriptSystem()
	{
		DsLogicSubSys = nullptr;
		InteractDeviceSubSys = nullptr;
	}

	UFUNCTION(BlueprintOverride)
	private void OnScriptSystemMgrShutdown()
	{
		Log("UNeonDsSysMgr::OnScriptSystemMgrShutdown()");
	}

    UPROPERTY(Transient)
    UNeonDsLogicSubsystemAS DsLogicSubSys = nullptr;

	UPROPERTY(Transient)
	UNeonInteractDeviceSubsystemAS InteractDeviceSubSys = nullptr;

	private void _MountDynamicePakFileInFolder(FString FolderPath)
	{
		if(FPaths::DirectoryExists(FolderPath))
		{
			TArray<FString> PakFilesPath = PCGMapUtils::FindPakFilesInFolder(FolderPath);
			for(const auto& PakPath : PakFilesPath)
			{
				auto bMountSucc = PCGMapUtils::MountPakFile(PakPath, 999, FPaths::ProjectContentDir());
				if(!bMountSucc)
				{
					Error(f"DsScriptSystemMgr._MountDynamicePakFileInFolder(), 异常:无法加载Pak文件:{PakPath}");
					// todo: 强制ds进程退出.
				}
				else
				{
					Log(f"DsScriptSystemMgr._MountDynamicePakFileInFolder(), 成功挂载pak文件:{PakPath}");
				}
			}
		}
		else
		{
			Error(f"DsScriptSystemMgr._MountDynamicePakFileInFolder(), 参数错误：文件夹'{FolderPath}'不存在，无法执行pak文件加载的功能!");
		}
	}
}

