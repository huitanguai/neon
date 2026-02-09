
enum EPlayerSettlementResult
{
    WIN,    //胜利
    FAILED, //失败
    QUITMIDWAY, //中途退出
    NORESULT, //中途断线后重进
}

/**玩家背包数据 */
struct FPlayerDSBagData
{
    TArray<FDsItemExportData> ItemList;
    FString PlayerName = "";
    FPlayerDSBagData(TArray<FDsItemExportData> InItemList, FString InPlayName)
    {   
        ItemList = InItemList;
        PlayerName = InPlayName;
    }
}

/**玩家结算数据 */
struct FPlayerDSSettlementData
{
    UPROPERTY()
	EPlayerSettlementResult Result;  // 对决结果
    UPROPERTY()
	int64 StartTime; // 对局开始时间
    UPROPERTY()
	int64 EndTime;   // 对决结束时间
    UPROPERTY()	
	int32 Obtain;	 // 收获
    UPROPERTY()
	int32 Benefit;	 // 盈亏
    UPROPERTY()
	ETaskEnGradeType Level = ETaskEnGradeType::D;	 // 评级
}

/**任务结算管理类 */
class UTaskSettlementMgr : UScriptGameInstanceSubsystem
{

	private TSet<EItemDetailType> _TargetBulletType;
    private TSet<EItemDetailType> _TargetWeaponType;
	private TSet<EItemDetailType> _TargetCureHpType;
	private TSet<EItemDetailType> _TargetBasicSupplyType;
	private TSet<EItemDetailType> _TargetBagType;

    const int32 FreeResurrectItemID = 50501102; //赠送的复活券(不参与价值计算和带出)

    TMap<int64, FPlayerDSSettlementData> SettlementDataList;//结束数据列表
    FGameplayMessageListenerHandle Handle;

    UFUNCTION(BlueprintOverride)
    void Initialize()
    {
        bool bIsDSEnv = System::IsDedicatedServer();
        Log(f"UTaskSettlementMgr Initialize bIsDSEnv:{bIsDSEnv}");
        //子弹
        _TargetBulletType.Add(EItemDetailType::Small_Weapon_Bullet);
		_TargetBulletType.Add(EItemDetailType::Heavy_Weapon_Bullet);
        //武器
        _TargetWeaponType.Add(EItemDetailType::Small_Weapon);
		_TargetWeaponType.Add(EItemDetailType::Heavy_Weapon);
        //物资
        _TargetBasicSupplyType.Add(EItemDetailType::Basic_Supply);
        //背包其它(道具，药品，投掷武器)
        _TargetBagType.Add(EItemDetailType::Tactics_Supply);
        _TargetBagType.Add(EItemDetailType::Basic_CureHp);
        _TargetBagType.Add(EItemDetailType::Throwable_Weapon);

        SettlementDataList.Empty();
        Handle = UGameplayMessageSubsystem::Get().RegisterListener(GameplayTags::Event_Player_Offline,this,n"OnPlayerOffline",FLyraVerbMessage());
    }

    UFUNCTION(BlueprintOverride)
    void Deinitialize()
    {
        Log("UTaskSettlementMgr Deinitialize");
        UGameplayMessageSubsystem GPMSubSystem = UGameplayMessageSubsystem::Get();
        if(IsValid(GPMSubSystem))
        {
            UGameplayMessageSubsystem::Get().UnregisterListener(Handle);
        }
    }

    /**获取所有玩家状态 */
    private TArray<TObjectPtr<APlayerState>> _GetAllPlayerState()
    {
        TArray<TObjectPtr<APlayerState>> PlayerArray;
        AGameStateBase GameState = Gameplay::GetGameState();
        if(GameState != nullptr)
        {
            PlayerArray = GameState.PlayerArray;
        }
        return PlayerArray;
    }

    private FWholeGameCountData _GetPlayerCountData(int64 PlayerUID)
    {
        ALyraGameState GS = Cast<ALyraGameState>(Gameplay::GetGameState());
        if(!IsValid(GS))
        {
            return FWholeGameCountData();
        }

         return GS.GetPlayerCountData(PlayerUID);
    }

// #region 设置玩家结算数据

    //结算结果:中途退出
    UFUNCTION()
    void OnPlayerOffline(FGameplayTag GameTag, FLyraVerbMessage Message)
    {
        bool bIsDSEnv = System::IsDedicatedServer();
        Log(f"UTaskSettlementMgr OnPlayerOffline IsDSEnv: {bIsDSEnv}");

        ALyraCharacter LyraCharacter = Cast<ALyraCharacter>(Message.Instigator);
        if (!IsValid(LyraCharacter)) return;
        ALyraPlayerState LPS = LyraCharacter.GetLyraPlayerState();
        if (!IsValid(LPS)) return;

        ALyraGameState GS = Cast<ALyraGameState>(Gameplay::GetGameState());
        if(!IsValid(GS))
        {
            return;
        }

        int64 PlayerUID = LPS.GetPlayerUID();
        FString PlayerName = LPS.GetPlayerName();
        FWholeGameCountData PlayerCountData= GS.GetPlayerCountData(PlayerUID);
        Log(f"UTaskSettlementMgr OnPlayerOffline PlayerUID:{PlayerUID} PlayerName:{PlayerName} bOffline:{PlayerCountData.bOffline}");
        if(PlayerUID <=0)
        {
            return;
        }

        if(SettlementDataList.Contains(PlayerUID))
        {
            SettlementDataList[PlayerUID].Result = PlayerCountData.bOffline ? EPlayerSettlementResult::QUITMIDWAY : EPlayerSettlementResult::NORESULT; 
        }
        else
        {
            FPlayerDSSettlementData SettlementData;
            SettlementData.Result = PlayerCountData.bOffline ? EPlayerSettlementResult::QUITMIDWAY : EPlayerSettlementResult::NORESULT;
            SettlementDataList.Add(PlayerUID, SettlementData);
        }
    }

    //获取本局门票花费
    private int32 _GetTicketCost()
    {
        if(UNeonDsSysMgr::Get().DsLogicSubSys == nullptr) return 0;
        auto RoomInfo = UNeonDsSysMgr::Get().DsLogicSubSys.GetRoomInfo();
        if(RoomInfo == nullptr)
			return 0;
		int32 CurMapId = RoomInfo.GetMapId();
		int32 CurDifficulty = RoomInfo.GetDifficulty();
		int32 MapPlayCfgID = MapPlayUtils::GetMapPlayCfgID(CurMapId, CurDifficulty);
		int32 TicketCost = UNeonDsSysMgr::Get().DsLogicSubSys.GetTableCfg_GameModeDifficulty(MapPlayCfgID).TicketValue;
		Log(f"UTaskSettlementMgr GetCurRoomTicketCost PlayCfgId:{MapPlayCfgID} TicketCost:{TicketCost}");
		return TicketCost;
    }

    //结算结果:正常结算
    private void _SetPlayerSettlementResult(EGameOverReson Reason, TaskStateTreeType::FSTTaskCountData TaskCountData)
    {
        EPlayerSettlementResult Result = EPlayerSettlementResult::NORESULT;
        if(Reason == EGameOverReson::WIN)
        {
            Result = EPlayerSettlementResult::WIN;
        }
        else
        {
            Result = EPlayerSettlementResult::FAILED;
        }

        //评级
        UTaskTableMgr TableMgr = UTaskTableMgr::Get();
        FTaskScoreTitle TaskScoreTitle = TableMgr.GetTaskScoreTitleByKey(TaskCountData.TaskScore);
        ETaskEnGradeType Level = TaskScoreTitle.GradeType;

        int64 StartTime = TaskCountData.GamePullUpTimeStamp;
        int64 EndTime = TaskCountData.GameSettlementTimeStamp;

        TArray<TObjectPtr<APlayerState>> PlayerArray = _GetAllPlayerState();
        for(auto PlayState : PlayerArray)
        {
            ALyraPlayerState LyraPlayerState = Cast<ALyraPlayerState>(PlayState.Get());
            int64 PlayerUID = LyraPlayerState.GetPlayerUID();

            if(!LyraPlayerState.IsABot())
            {
                int32 Obtain = BagUtil::GetCurRoundTotalValue(PlayerUID, Reason);//带出总价值
                int32 Benefit = Obtain - BagUtil::GetPrimaryBackpackListValue(PlayerUID) - _GetTicketCost(); //盈亏 = 带出总价值 - 带入价值 - 门票钱
                
                if(SettlementDataList.Contains(PlayerUID))
                {
                    SettlementDataList[PlayerUID].Obtain = Obtain;  //收益
                    SettlementDataList[PlayerUID].Benefit = Benefit;//盈亏
                    SettlementDataList[PlayerUID].StartTime = StartTime;//开始时间戳
                    SettlementDataList[PlayerUID].EndTime = EndTime;//结算时间戳
                    if(SettlementDataList[PlayerUID].Result != EPlayerSettlementResult::QUITMIDWAY)//中途退出则不修改结算结果
                    {
                        
                        SettlementDataList[PlayerUID].Result = Result;
                        SettlementDataList[PlayerUID].Level = Level;    //评级
                    }
                }
                else
                {
                    FPlayerDSSettlementData SettlementData;
                    SettlementData.Obtain = Obtain;
                    SettlementData.Benefit = Benefit;
                    SettlementData.Level = Level;
                    SettlementData.Result = Result;
                    SettlementData.StartTime = StartTime;
                    SettlementData.EndTime = EndTime;
                    SettlementDataList.Add(PlayerUID, SettlementData);
                }
            }
        }
    }    
// #endreigon 设置玩家结算数据


// #region 玩家物品数据带出局外

    /**获取DS端所有玩家背包数据 */
    private TMap<int64, FPlayerDSBagData> _GetDSPlayerBagData(EGameOverReson Reason)
    {
        TMap<int64, FPlayerDSBagData> PlayerBagItemList;
        TArray<TObjectPtr<APlayerState>> PlayerArray = _GetAllPlayerState();
        for(auto PlayState : PlayerArray)
        {
            ALyraPlayerState LyraPlayerState = Cast<ALyraPlayerState>(PlayState.Get());
            UBackpackComponent BackpackComponent = BagUtil::GetBackpackComponent(LyraPlayerState);
            int64 PlayerUID = LyraPlayerState.GetPlayerUID();

            //是否主动退出
            bool bAbandonMatch = false;
            if(UNeonDsSysMgr::Get().DsLogicSubSys != nullptr) 
            {
                bAbandonMatch = UNeonDsSysMgr::Get().DsLogicSubSys.IsAbandonMatch(PlayerUID);
            }
           
            if(BackpackComponent != nullptr && !bAbandonMatch)
            {
                TArray<FDsItemExportData> ItemList;
                BackpackComponent.GetFinalBackpackList(PlayerUID,ItemList, Reason);
                FString PlayerName = LyraPlayerState.GetPlayerName();
                FPlayerDSBagData BagData = FPlayerDSBagData(ItemList, PlayerName);
                PlayerBagItemList.Add(PlayerUID, BagData);

                // log
                Log(f"_GetDSPlayerBagData PlayerUID: {PlayerUID} PlayerName:{PlayerName} PlayerCountData:{PlayerUID}");
                for(auto& Kvp:ItemList)
                {
                    Log(f"_GetDSPlayerBagData PlayerUID:{PlayerUID} PlayerName:{PlayerName} CarryOutItem, CfgID:{Kvp.ItemCfgID}, Num:{Kvp.ItemNum} CurDarity:{Kvp.CurDuraitity}");
                }
            }
        }
        
        return PlayerBagItemList;
    }

    /**局内物品带出局外 */
    private void _RequestC2SDSNtySettlementMsg(EGameOverReson Reason)
    {
        bool bIsDSEnv = System::IsDedicatedServer();
        Log(f"RequestC2SDSNtySettlementMsg IsDSEnv: {bIsDSEnv} Reason:{Reason}");
        if(!bIsDSEnv) return;

        if(UNeonDsSysMgr::Get() != nullptr && UNeonDsSysMgr::Get().DsLogicSubSys !=nullptr)
        {
            UNeonDsSysMgr::Get().DsLogicSubSys.SendMsgNtySettlement(_GetDSPlayerBagData(Reason), SettlementDataList); 
        }

        SettlementDataList.Empty();
    }

// #endregion 玩家物品数据带出局外

// #region 玩家收获价值计算
    /**产出规则 */
    private int32 CalculateOutputNum(EItemDetailType InItemDetailType, int32 CurCount, int32 PrimaryCount, bool bSameWeapon)
    {
                
        Log(f"CalculateOutputNum DetailType:{InItemDetailType} CurCount:{CurCount} PrimaryCount:{PrimaryCount} IsNew:{!bSameWeapon}");
        //子弹
        if(_TargetBulletType.Contains(InItemDetailType))
        {
            // if(CurCount > PrimaryCount)
            // {
            //     return CurCount - PrimaryCount;
            // }

            return 0;
        }
        //武器
        if(_TargetWeaponType.Contains(InItemDetailType) && !bSameWeapon)
        {
            return CurCount;
        }
        //物资
        if(_TargetBasicSupplyType.Contains(InItemDetailType))
        {
            return CurCount;
        }
        //背包
        if(_TargetBagType.Contains(InItemDetailType))
        {
            if(CurCount > PrimaryCount)
            {
                return CurCount - PrimaryCount;
            }
        }

        return 0;
    }

    //获取背包总数量映射
    private TMap<int32, int32> _GetBagItemListDic(TArray<FDsItemExportData> InBackpackList)
    {
        TMap<int32, int32> TmpDic;
        for(auto ItemData : InBackpackList)
        {
            int32 ItemID = ItemData.ItemCfgID;
            int32 CurCount = ItemData.ItemNum;
            // int32 CurDuraitity = ItemData.CurDuraitity;
            FTableCfg_Item ItemCfg = DTConfigUtil::GetItemCfgByID(ItemID);

            //子弹
            if(_TargetBulletType.Contains(ItemCfg.DetailType))
            {
                // if(TmpDic.Contains(ItemID))
                // {
                //     TmpDic[ItemID] += CurCount * CurDuraitity;
                // }
                // else
                // {
                //     TmpDic.Add(ItemID, CurCount * CurDuraitity);
                // }
            }
            else
            {
                if(TmpDic.Contains(ItemID))
                {
                    TmpDic[ItemID] += CurCount;
                }
                else
                {
                    TmpDic.Add(ItemID, CurCount);
                }
            }
        }

        return TmpDic;
    }

    /**结算价值 */
    private int32 _GetSettlementValue(TArray<FDsItemExportData> InCurBackpackList, TArray<FDsItemExportData> InPrimaryBackpackList)
    {
        TMap<int32, int32> CurBackpackList = _GetBagItemListDic(InCurBackpackList);
        TMap<int32, int32> PrimaryBackpackList = _GetBagItemListDic(InPrimaryBackpackList);

        int32 TotalValue = 0;
        for(auto CurElem :  CurBackpackList)
        {
            int32 ItemID = CurElem.GetKey();
            int32 CurCount = CurElem.GetValue();
            //复活券不参与价值计算
            if(ItemID == FreeResurrectItemID)
                continue;
            FTableCfg_Item ItemCfg = DTConfigUtil::GetItemCfgByID(ItemID);
            Log(f"_GetSettlementValue ItemID:{ItemID} BaseCoinValue:{ItemCfg.BaseCoinValue}");
            if(PrimaryBackpackList.Contains(ItemID))
            {
                int32 PrimaryCount = PrimaryBackpackList[ItemID];
                //子弹类型
                if(_TargetBulletType.Contains(ItemCfg.DetailType))
                {
                    // if (ItemCfg.MaxDurability > 0)
                    // {
                    //     TotalValue += Math::CeilToInt(float32(ItemCfg.BaseCoinValue) * float32(CalculateOutputNum(ItemCfg.DetailType, CurCount, PrimaryCount, true)) / ItemCfg.MaxDurability);
                    // }

                    // if(ItemCfg.MaxDurability == 0) Error(f"_GetSettlementValue ItemID:{ItemID} MaxDurability:0");
                }
                else
                {
                    TotalValue += ItemCfg.BaseCoinValue * CalculateOutputNum(ItemCfg.DetailType, CurCount, PrimaryCount, true);
                }
            }
            else
            {
                if(_TargetBulletType.Contains(ItemCfg.DetailType))
                {
                    // if (ItemCfg.MaxDurability > 0)
                    // {
                    //     TotalValue += Math::CeilToInt(float32(ItemCfg.BaseCoinValue) * float32(CalculateOutputNum(ItemCfg.DetailType, CurCount, 0, true)) / ItemCfg.MaxDurability);
                    // }

                    // if(ItemCfg.MaxDurability == 0) Error(f"_GetSettlementValue ItemID:{ItemID} MaxDurability:0");
                }
                else
                {
                    TotalValue += ItemCfg.BaseCoinValue * CalculateOutputNum(ItemCfg.DetailType, CurCount, 0, false);
                }
            }
        }

        Log(f"_GetSettlementValue TotalValue:{TotalValue}");
        return TotalValue;
    }

    /**设置收获值 */
    void _SetPlayerStateGetValue(EGameOverReson Reason)
    {
        //任务失败或全部死亡不计算收获值
        if(Reason != EGameOverReson::WIN)
        {
            Log(f"SetPlayerStateGetValue Failed! Reason:{Reason}");
            return;
        }

        TArray<TObjectPtr<APlayerState>> PlayerArray = _GetAllPlayerState();
        for(auto PlayState : PlayerArray)
        {
            ALyraPlayerState LyraPlayerState = Cast<ALyraPlayerState>(PlayState.Get());
            UBackpackComponent BackpackComponent = BagUtil::GetBackpackComponent(LyraPlayerState);
            if(BackpackComponent != nullptr && !LyraPlayerState.IsABot())
            {
                //结算背包数据
                TArray<FDsItemExportData> CurBackpackList;
                BackpackComponent.GetCurBackpackList(CurBackpackList, Reason);
                //局内背包初始数据
                TArray<FDsItemExportData> PrimaryBackpackList;
                BackpackComponent.GetPrimaryBackpackList(PrimaryBackpackList);

                int32 TotalGetValue = _GetSettlementValue(CurBackpackList, PrimaryBackpackList);
                int64 PlayerUID = LyraPlayerState.GetPlayerUID();
                FString PlayerName = LyraPlayerState.GetPlayerName();
                Log(f"SetPlayerStateGetValue Reason:{Reason} PlayerUid:{PlayerUID} PlayerName:{PlayerName} GetValue:{TotalGetValue}");
                LyraPlayerState.CountWholeGameGetValue(TotalGetValue);
            }
        }
    }

// #endregion 玩家收获价值计算

    /**处理结算：收获 + 局内带出 */
    void HandlerDSTaskEnd(EGameOverReson Reason, TaskStateTreeType::FSTTaskCountData TaskCountData)
    {   
        _SetPlayerSettlementResult(Reason, TaskCountData);

        _SetPlayerStateGetValue(Reason);
        _RequestC2SDSNtySettlementMsg(Reason);

    }
}