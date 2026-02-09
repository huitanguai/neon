event void FUltimateSkillListUpdateEvent();

class UNeonUltimateSubsystem : UScriptSystemBase
{

	FUltimateSkillListUpdateEvent UltimateSkillListUpdateEvent;

	/** 玩家拥有的战略技能ID列表 */
	private TArray<int32> UltimateSkillIDList;

	UFUNCTION(BlueprintOverride)
	void OnPostInit()
	{
		//读配置表，存取所有战略大招ID
		// UDTAccessSystem DTMgr = UDTAccessSystem::Get();
		// if(!IsValid(DTMgr))
		// {
		// 	Log("UNeonUltimateSubsystem::OnPostInit DTMgr Is InValid");
		// 	return;
		// }
		// TArray<FName> UltimateSkillRowNames = DTMgr.GetAllRowNames(n"UltimateSkillData");
		// for (auto& RowName : UltimateSkillRowNames)
		// {
		// 	FNeonUltimateSkillData UltimateSkillCfg;
		// 	DTMgr.FindRow(n"UltimateSkillData", RowName, UltimateSkillCfg);
		// 	if(!UltimateSkillIDList.Contains(UltimateSkillCfg.ID))
		// 	{
		// 		UltimateSkillIDList.Add(UltimateSkillCfg.ID);
		// 	}
		// }
	}

	UFUNCTION(BlueprintOverride)
	void OnPreDestroy()
	{
	}

	/** 获取战略技能ID列表 */
	const TArray<int32>& GetUltimateSkillIDList()
	{
		return UltimateSkillIDList;
	}

	void RequestUltimateList()
	{
		UCSStrategicSkillListReqObject ReqObject = NewObject(this, UCSStrategicSkillListReqObject);
        ClientGameUitls::SendPbMesgToGameServer(ReqObject);
	}

	/** 接收战略技能列表 */
	void OnReceiveUltimateList(UCSStrategicSkillListRspObject InMsgObj)
    {
		if(InMsgObj.Geterror_code() != UProtoErrorCode::Success())
        {
            ClientGameUitls::ShowErrorCodeTip(InMsgObj.Geterror_code());
            return;
        }

		int32 ListSize = InMsgObj.Sizeskill_list();
		if(ListSize <= 0) return;
		for(int32 i = 0; i < ListSize; i++)
		{
			AddUltimateSkill(InMsgObj.Getskill_list(i));
		}

		Log("战略大招技能接受完毕");
    }

	/** 战略技能解锁回包 */
	void OnReceiveUnlockUltimateSkill(UCSStrategicSkillUnlockRspObject InMsgObj)
    {
		if(InMsgObj.Geterror_code() != UProtoErrorCode::Success())
        {
            ClientGameUitls::ShowErrorCodeTip(InMsgObj.Geterror_code());
            return;
        }

		int32 ListSize = InMsgObj.Sizeskill_list();
		if(ListSize <= 0) return;
		for(int32 i = 0; i < ListSize; i++)
		{
			AddUltimateSkill(InMsgObj.Getskill_list(i));
		}

		UltimateSkillListUpdateEvent.Broadcast();
    }

	//战略技能列表更新通知
	void OnNtyUltimateListUpdateMsg(UCSStrategicSkillListNtfObject InMsgObj)
	{
		UltimateSkillIDList.Empty();
		int32 ListSize = InMsgObj.Sizeskill_list();
		if(ListSize <= 0) return;
		for(int32 i = 0; i < ListSize; i++)
		{
			AddUltimateSkill(InMsgObj.Getskill_list(i));
		}

		UltimateSkillListUpdateEvent.Broadcast();
	}

	void AddUltimateSkill(UStrategicSkillInfoObject InObj)
	{
		if(!IsValid(InObj)) return;
		int32 SkillID = InObj.Getskill_id();
		if(!UltimateSkillIDList.Contains(SkillID))
		{
			UltimateSkillIDList.Add(SkillID);
		}
	}

	bool HasUltimateSkill(int32 InSkillID)
	{
		return UltimateSkillIDList.Contains(InSkillID);
	}
}
