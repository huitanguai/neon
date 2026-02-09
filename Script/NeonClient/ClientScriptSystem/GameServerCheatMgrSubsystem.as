class UGameServerCheatMgrSubsystem : UGameServerCheatSubsystem
{
	UFUNCTION(BlueprintOverride)
	void OnPostInit()
	{
		APlayerController PC = HUDUtil::GetLocalPCByWorld(GetWorld());
		if(!IsValid(PC))
		{
			Warning("UGameServerCheatMgrSubsystem::OnPreDestroy PC is null");
			return;
		}

        UCheatManager CheatManager = PC.CheatManager;
        ULyraCheatManager LyraCheatManager = IsValid(CheatManager) ? Cast<ULyraCheatManager>(CheatManager) : nullptr;
		if(!IsValid(LyraCheatManager))
		{
			Warning("UGameServerCheatMgrSubsystem::OnPostInit LyraCheatManager is null");
			return;
		}

		LyraCheatManager.OnGameServerCheatDeleagte.AddUFunction(this, n"SendGameServerCheat");
	}

	UFUNCTION(BlueprintOverride)
	void OnPreDestroy()
	{
		Cmd2Comment.Empty();
		
		APlayerController PC = HUDUtil::GetLocalPCByWorld(GetWorld());
		if(!IsValid(PC))
		{
			Warning("UGameServerCheatMgrSubsystem::OnPreDestroy PC is null");
			return;
		}

		UCheatManager CheatManager = PC.CheatManager;
        ULyraCheatManager LyraCheatManager = IsValid(CheatManager) ? Cast<ULyraCheatManager>(CheatManager) : nullptr;
		if(!IsValid(LyraCheatManager))
		{
			Warning("UGameServerCheatMgrSubsystem::OnPreDestroy LyraCheatManager is null");
			return;
		}
		LyraCheatManager.OnGameServerCheatDeleagte.Unbind(this, n"SendGameServerCheat");
	}
	
	UFUNCTION()
	void SendGameServerCheat(FString InCmd, FString InArgs)
	{
		UC2SServerCheatMsgObject CheatMsg = Cast<UC2SServerCheatMsgObject>(NewObject(this, UC2SServerCheatMsgObject));
		CheatMsg.SetCmd(InCmd);
		CheatMsg.SetArgs(InArgs);
		ClientGameUitls::SendPbMesgToGameServer(CheatMsg);
		Log(f"GameServerCheat {InCmd} {InArgs}");
	}

	UFUNCTION(BlueprintOverride)
	void InitCmd2Comment()
	{
		//TODO：读表
		Cmd2Comment.Add("AddCoin", "AddCoin <CoinNum>");
		Cmd2Comment.Add("AddItem", "AddItem <ItemId> <ItemNum>");
		Cmd2Comment.Add("Task", "Task");
		Cmd2Comment.Add("AccountDelete", "AccountDelete");
		Cmd2Comment.Add("TaskGroup", "TaskGroup");
		Cmd2Comment.Add("SetItemDurability", "SetItemDurability <pos> <durability>");
		Cmd2Comment.Add("TaskGroup", "TaskGroup");
		Cmd2Comment.Add("CraftItem", "CraftItem <unlock/reset> <itemID>");
		Cmd2Comment.Add("UnlockAllTalent", "UnlockAllTalent");
		Cmd2Comment.Add("ActiveAllTalent", "ActiveAllTalent");
		Cmd2Comment.Add("ResetAllTalent", "ResetAllTalent");
	}

	UFUNCTION(BlueprintOverride)
	void GameServerCheat(FString Cmd, TArray<FString> InArgs)
	{
		if(!Cmd2Comment.Contains(Cmd))
		{
			Warning(f"GameServerCheat {Cmd} not found");
			//return;
		}

		if(InArgs.Num() <= 0)
		{
			Warning(f"GameServerCheat {Cmd} args error Num:{InArgs.Num()}");
			//return;
		}
		
		FString ArgsStr = InArgs.Num() > 0 ? InArgs[0] : "";
		for(int32 i = 1; i < InArgs.Num(); i++)
		{
			ArgsStr += " " + InArgs[i];
		}

		SendGameServerCheat(Cmd, ArgsStr);
	}
}
