

class UNeonInteractDeviceSubsystemAS : UNeonInteractDeviceSubsystem
{
	//当前默认一个玩家同时只占用一台
	private TMap<int64, TWeakObjectPtr<AInteractDeviceTriggerBase_AS>> PlayerInteractDic; //{ PlayerUID -> Device }

	UFUNCTION(BlueprintOverride)
	void OnPreDestroy()
	{
		
	}

	UFUNCTION(BlueprintOverride)
	void OnPostInit()
	{
		
	}

	/** 各种原因退出 */
	// UFUNCTION(BlueprintOverride)
	// void OnPlayerQuitMatchHandle_Server(ALyraPlayerController InPlayerController, int Reason)
	// {
	// 	FName Name = GetName();
	// 	UWorld World = GetWorld();
	// 	if(!IsValid(World))
	// 	{
	// 		return;
	// 	}
	// 	ENetMode NetMode = World.GetNetMode();
	// 	if(IsValid(InPlayerController))
	// 	{
	// 		EndPlayerInteractAndClearOccupationInfo(InPlayerController);
	// 		UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"{Name}::OnPlayerQuitMatchHandle_Server Player QuitMatch Net:{NetMode}");
	// 	}
	// 	else
	// 		UE_LOG(n"LogNeonInteract", ELogVerbosity::Error, f"{Name}::OnPlayerQuitMatchHandle_Server LyraPC Cast fail Net:{NetMode}");
	// }

	/** 掉线，网络超时 */
	UFUNCTION(BlueprintOverride)
	void OnPlayerNetCleanupHandle_Server(AActor PlayerController)
	{
		FName Name = GetName();
		UWorld World = GetWorld();
		if(!IsValid(World))
		{
			return;
		}
		ENetMode NetMode = World.GetNetMode();
		ALyraPlayerController LyraPC = Cast<ALyraPlayerController>(PlayerController);
		if(IsValid(LyraPC))
		{
			EndPlayerInteractAndClearOccupationInfo(LyraPC);
			UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"{Name}::OnPlayerNetCleanupHandle_Server Player NetCleanup Net:{NetMode}");
		}
		else
			UE_LOG(n"LogNeonInteract", ELogVerbosity::Error, f"{Name}::OnPlayerNetCleanupHandle_Server LyraPC Cast fail Net:{NetMode}");
	}

	/** 重登 */
	UFUNCTION(BlueprintOverride)
	void OnPlayerReloginHandle_Server(AActor PlayerController)
	{
		FName Name = GetName();
		UWorld World = GetWorld();
		if(!IsValid(World))
		{
			return;
		}
		ENetMode NetMode = World.GetNetMode();
		ALyraPlayerController LyraPC = Cast<ALyraPlayerController>(PlayerController);
		if(IsValid(LyraPC))
		{
			EndPlayerInteractAndClearOccupationInfo(LyraPC);
			UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"{Name}::OnPlayerNetCleanupHandle_Server Player NetCleanup Net:{NetMode}");
		}
		else
			UE_LOG(n"LogNeonInteract", ELogVerbosity::Error, f"{Name}::OnPlayerNetCleanupHandle_Server LyraPC Cast fail Net:{NetMode}");
	}

	/** 状态改变 */
	UFUNCTION(BlueprintOverride)
	void OnPlayerOfflineChange(int64 InPlayerUID, bool InIsOffline)
	{
		if(!InIsOffline)
		{
			EndPlayerInteractAndClearOccupationInfoByUID(InPlayerUID);
		}
	}

	/** 结束玩家交互和清除占用信息 */
	private void EndPlayerInteractAndClearOccupationInfo(ALyraPlayerController InPlayerController)
	{
		FName Name = GetName();
		UWorld World = GetWorld();
		if(!IsValid(World))
		{
			UE_LOG(n"LogNeonInteract", ELogVerbosity::Error, f"{Name}::EndPlayerInteractAndClearOccupationInfo World Is Null");
			return;
		}
		ENetMode NetMode = World.GetNetMode();
		ALyraPlayerState PS = IsValid(InPlayerController) ? InPlayerController.GetLyraPlayerState() : nullptr;
		if(!IsValid(PS))
		{
			UE_LOG(n"LogNeonInteract", ELogVerbosity::Error, f"{Name}::EndPlayerInteractAndClearOccupationInfo PS Is Null Net:{NetMode}");
			return;
		}

		EndPlayerInteractAndClearOccupationInfoByUID(PS.GetPlayerUID());
	}

	private void EndPlayerInteractAndClearOccupationInfoByUID(int64 InPlayerUID)
	{
		FName Name = GetName();
		UWorld World = GetWorld();
		if(!IsValid(World))
		{
			UE_LOG(n"LogNeonInteract", ELogVerbosity::Error, f"{Name}::EndPlayerInteractAndClearOccupationInfo World Is Null");
			return;
		}
		if(!PlayerInteractDic.Contains(InPlayerUID))	//玩家是否有占用的设备
		{
			UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"{Name}::EndPlayerInteractAndClearOccupationInfo Player:{InPlayerUID} Not Occupation");
			return;
		}

		UInteractDeviceComponent_AS InteractComp = InteractDeviceUtil::GetDeviceComponentByPlayerUID(InPlayerUID);
		if(PlayerInteractDic[InPlayerUID].IsValid() && IsValid(InteractComp))
		{
			//InteractComp.TryEndInteract_Server(PlayerInteractDic[InPlayerUID].Get(), InPlayerUID);
			// Lijiale Modify: 切换到新的交互设备框架
			PlayerInteractDic[InPlayerUID].Get().TryToEndInteract();
		}
		PrintInteractOccupationInfo();
	}

	/** 玩家开始交互某设备 */
	bool OnPlayerStartInteractHandle_Server(int64 InPlayerUID, AInteractDeviceTriggerBase_AS InDevice)
	{
		FName Name = GetName();
		UWorld World = GetWorld();
		if(!IsValid(World))
		{
			return false;
		}
		ENetMode NetMode = World.GetNetMode();
		if(!IsValid(InDevice))
		{
			UE_LOG(n"LogNeonInteract", ELogVerbosity::Error, f"{Name}::OnPlayerStartInteractHandle_Server InDevice Is Null Net:{NetMode}");
			return false;
		}

		if(PlayerInteractDic.Contains(InPlayerUID))
		{
			FName DeviceName = PlayerInteractDic[InPlayerUID].IsValid() ? PlayerInteractDic[InPlayerUID].Get().GetName() : n"";
			UE_LOG(n"LogNeonInteract", ELogVerbosity::Error, f"{Name}::OnPlayerStartInteractHandle_Server Player:{InPlayerUID} Alread Interact Device:{DeviceName} Net:{NetMode}");
			return false;
		}

		PlayerInteractDic.Add(InPlayerUID, InDevice);
		FName DeviceName = InDevice.GetName();
		UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"{Name}::OnPlayerStartInteractHandle_Server Player:{InPlayerUID} Interact Device:{DeviceName} Net:{NetMode}");
		PrintInteractOccupationInfo();
		return true;
	}

	/** 玩家结束交互某设备 */
	bool OnPlayerEndInteractHandle_Server(int64 InPlayerUID)
	{
		FName Name = GetName();
		UWorld World = GetWorld();
		if(!IsValid(World))
		{
			return false;
		}
		ENetMode NetMode = World.GetNetMode();
		if(!PlayerInteractDic.Contains(InPlayerUID))
		{
			UE_LOG(n"LogNeonInteract", ELogVerbosity::Error, f"{Name}::OnPlayerEndInteractHandle_Server PlayerInteractDic Not Contains Player:{InPlayerUID} Net:{NetMode}");
			return false;
		}

		PlayerInteractDic.Remove(InPlayerUID);
		UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"{Name}::OnPlayerEndInteractHandle_Server Remove Player:{InPlayerUID} Occupation Net:{GetWorld().GetNetMode()}");
		PrintInteractOccupationInfo();
		return true;
	}
	
	void PrintInteractOccupationInfo()
	{
		FName Name = GetName();
		UWorld World = GetWorld();
		if(!IsValid(World))
		{
			return;
		}
		ENetMode NetMode = World.GetNetMode();
		UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"--------------------------------------Occupation Info Net:{NetMode}--------------------------------------");
		for(auto& Tmp : PlayerInteractDic)
		{
			FName DeviceName = Tmp.GetValue().IsValid() ? Tmp.GetValue().Get().GetName() : n"";
			UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"----------------------------Player:{Tmp.GetKey()} Device:{DeviceName} Net:{NetMode}----------------------------");
		}
		UE_LOG(n"LogNeonInteract", ELogVerbosity::Log, f"--------------------------------------Occupation Info Net:{NetMode}--------------------------------------");
	}

}


