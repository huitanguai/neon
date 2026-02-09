event void FRoleDataChangedEvent();

struct FRoleInfo
{
    int32 HeroID = -1;  // 角色ID
    TArray<int32> OwnedSkillIDs;   // 拥有的可替换Q技能ID列表
    int32 EquippedSkillID = -1;    // 已装备的Q技能ID
}

// 角色/技能数据管理子系统（聚合查询 + 事件）
class UNeonRoleDataSubsystem : UScriptSystemBase
{
    private TArray<FRoleInfo> OwnedRoleInfoList; // 已拥有角色信息列表
    private int32 CurSelectedHeroID = -1; // 当前选择的英雄ID
    private TArray<int32> CachedUnlockedRoleIDs; // 已解锁角色ID缓存（用于检测新解锁）
    private bool bUnlockedCacheInitialized = false; // 解锁缓存是否已初始化

    FRoleDataChangedEvent RoleDataChangedEvent; // 角色数据发生变化时的事件

    UFUNCTION(BlueprintOverride)
    void OnPreDestroy()
    {
        OwnedRoleInfoList.Empty();
        CurSelectedHeroID = -1;
        CachedUnlockedRoleIDs.Empty();
        bUnlockedCacheInitialized = false;
    }

    // 【登录时】将服务器上纪录的HeroCfgID同步到sys。
    void SetInitHeroCfgID(int32 InitHeroCfgID)
    {
        TArray<int32> AllRoleIDs = GetAllRoleIDsFromConfig();
        if (AllRoleIDs.Num() <= 0)
        {
            CurSelectedHeroID = -1;
            return;
        }

        if (InitHeroCfgID > 0 && AllRoleIDs.Contains(InitHeroCfgID))
        {
            CurSelectedHeroID = InitHeroCfgID;
        }
        else
        {
            CurSelectedHeroID = AllRoleIDs[0];
        }
    }

    // 从服务器刷新角色数据
    private void RefreshRoleDataFromServer()
    {
        RequestRoleMsg();
    }

    // 获取当前选中的英雄ID
    int32 GetSelectedHeroID() const
    {
        if (CurSelectedHeroID > 0)
        {
            return CurSelectedHeroID;
        }
        return OwnedRoleInfoList.Num() > 0 ? OwnedRoleInfoList[0].HeroID : -1;
    }

    // 从配置表中获取所有可用角色ID
    private TArray<int32> GetAllRoleIDsFromConfig() const
    {
        TArray<int32> RoleIDs;
        UDTAccessSystem DTMgr = UDTAccessSystem::Get();
        if (DTMgr == nullptr)
        {
            return RoleIDs;
        }

        TArray<FName> AllRowNames = DTMgr.GetAllRowNames(DTConfigUtil::BasicSetupTableName);
        for (int32 i = 0; i < AllRowNames.Num(); ++i)
        {
            FTableCfg_BasicSetup BasicSetup;
            DTMgr.FindRow(DTConfigUtil::BasicSetupTableName, AllRowNames[i], BasicSetup);
            if (BasicSetup.AllowType == EItemDetailType::Basic_Character)
            {
                RoleIDs.Add(BasicSetup.ID);
            }
        }

        return RoleIDs;
    }

    // 获取当前选中的英雄已装备的Q技能ID
    int32 GetEquippedQSkillID() const
    {
        return GetEquippedQSkillID(GetSelectedHeroID());
    }

    // 获取指定角色已装备的Q技能ID
    int32 GetEquippedQSkillID(int32 HeroID) const
    {
        int32 Index = FindRoleSkillDataIndex(HeroID);
        if (Index >= 0)
        {
            return OwnedRoleInfoList[Index].EquippedSkillID;
        }
        return -1;
    }

    // 获取已装备Q技能，若未装备则返回配置中的第一个可替换技能作为默认值
    int32 GetEquippedOrDefaultQSkillID(int32 HeroID) const
    {
        int32 EquippedID = GetEquippedQSkillID(HeroID);
        if (EquippedID > 0)
        {
            return EquippedID;
        }

        FNeonHeroConfig HeroCfg = DTConfigUtil::GetHeroConfigByID(HeroID);
        return HeroCfg.ReplaceableSkillIDs.Num() > 0 ? HeroCfg.ReplaceableSkillIDs[0] : -1;
    }

    // 检查角色是否已解锁
    bool IsRoleUnlocked(int32 RoleID) const
    {
        if (RoleID <= 0) return false;
        return FindRoleSkillDataIndex(RoleID) >= 0;
    }

    // ===== 解锁条件接口（预留服务器对接） =====
    // 角色解锁条件校验（当前本地默认通过）
    bool CanUnlockRole(int32 RoleID, FText& OutFailReason) const
    {
        OutFailReason = FText();
        if (RoleID <= 0)
        {
            OutFailReason = FText::FromString("Invalid RoleID");
            return false;
        }

        // TODO: 服务器校验/规则校验
        // 例如：等级、任务、道具/货币等
        return true;
    }

    // 技能解锁条件校验（当前本地默认通过）
    bool CanUnlockSkill(int32 HeroID, int32 SkillID, FText& OutFailReason) const
    {
        OutFailReason = FText();
        if (HeroID <= 0 || SkillID <= 0)
        {
            OutFailReason = FText::FromString("Invalid HeroID or SkillID");
            return false;
        }

        // TODO: 服务器校验/规则校验
        // 例如：前置技能、角色解锁状态、关卡进度等
        return true;
    }

    // 角色解锁条件展示数据（用于悬停提示/UI）
    bool GetRoleUnlockConditionData(int32 RoleID, FUnlockItemHoverTipsFrameData& OutData) const
    {
        if (RoleID <= 0) return false;

        FTableCfg_Item ItemCfg = DTConfigUtil::GetItemCfgByID(RoleID);
        if (ItemCfg.ID <= 0) return false;

        OutData.CustomTitle = ItemCfg.Name;
        OutData.CustomDesc = NeonL10N::GetCodeText("RoleUnlockTips");
        OutData.ItemUnlockDetailsArr.Empty();

        // TODO: 服务器返回的解锁条件明细
        FItemUnlockDetailsData ItemDetail;
        ItemDetail.DetailsType = EItemUnlockDetailsType::Currency;
        ItemDetail.DetailsTitle = FText::AsNumber(ItemCfg.BaseCoinValue, FNumberFormattingOptions());
        OutData.ItemUnlockDetailsArr.Add(ItemDetail);

        return true;
    }

    // 技能解锁条件展示数据（用于悬停提示/UI）
    bool GetSkillUnlockConditionData(int32 HeroID, int32 SkillID, FUnlockItemHoverTipsFrameData& OutData) const
    {
        if (HeroID <= 0 || SkillID <= 0) return false;

        FTableCfg_Item ItemCfg = DTConfigUtil::GetItemCfgByID(SkillID);
        if (ItemCfg.ID <= 0) return false;

        OutData.CustomTitle = ItemCfg.Name;
        OutData.CustomDesc = NeonL10N::GetCodeText("RoleUnlockTips");
        OutData.ItemUnlockDetailsArr.Empty();

        // TODO: 服务器返回的解锁条件明细
        FItemUnlockDetailsData ItemDetail;
        ItemDetail.DetailsType = EItemUnlockDetailsType::Currency;
        ItemDetail.DetailsTitle = FText::AsNumber(ItemCfg.BaseCoinValue, FNumberFormattingOptions());
        OutData.ItemUnlockDetailsArr.Add(ItemDetail);

        return true;
    }

    // 获取已解锁角色列表（返回副本）
    TArray<int32> GetUnlockedRoleIDs() const
    {
        TArray<int32> Result;
        Result.Reserve(OwnedRoleInfoList.Num());

        for (auto RoleInfo : OwnedRoleInfoList)
        {
            if (RoleInfo.HeroID > 0)
            {
                Result.Add(RoleInfo.HeroID);
            }
        }
        return Result;
    }

    // 获取所有角色ID并排序（已解锁在前，同状态按RankId升序）
    TArray<int32> GetSortedAllRoleIDs() const
    {
        TArray<int32> AllRoleIDs = GetAllRoleIDsFromConfig();

        if (AllRoleIDs.Num() <= 1)
        {
            return AllRoleIDs;
        }

        // 冒泡排序
        for (int32 i = 0; i < AllRoleIDs.Num() - 1; ++i)
        {
            for (int32 j = 0; j < AllRoleIDs.Num() - 1 - i; ++j)
            {
                int32 A = AllRoleIDs[j];
                int32 B = AllRoleIDs[j + 1];

                bool bAUnlocked = IsRoleUnlocked(A);
                bool bBUnlocked = IsRoleUnlocked(B);

                bool bShouldSwap = false;
                if (bAUnlocked != bBUnlocked)
                {
                    // 未解锁放后面 (已解锁 bAUnlocked=true 应排在 bBUnlocked=false 前面)
                    // 如果 A 未解锁且 B 已解锁，则交换
                    bShouldSwap = (!bAUnlocked && bBUnlocked);
                }
                else
                {
                    FNeonHeroConfig CfgA = DTConfigUtil::GetHeroConfigByID(A);
                    FNeonHeroConfig CfgB = DTConfigUtil::GetHeroConfigByID(B);
                    bShouldSwap = (CfgA.RankId > CfgB.RankId);
                }

                if (bShouldSwap)
                {
                    AllRoleIDs[j] = B;
                    AllRoleIDs[j + 1] = A;
                }
            }
        }

        return AllRoleIDs;
    }

    // 处理新增解锁角色并弹窗提示
    private void HandleNewlyUnlockedRoles()
    {
        TArray<int32> CurrentUnlocked = GetUnlockedRoleIDs();
        if (!bUnlockedCacheInitialized)
        {
            CachedUnlockedRoleIDs = CurrentUnlocked;
            bUnlockedCacheInitialized = true;
            return;
        }

        URoleUnlockPopupWndData PopupWndData = Cast<URoleUnlockPopupWndData>(ViewUtil::GetOrCreateWndData(GameMainWndName::RoleUnlockPopup));
        bool bHasNew = false;

        for (auto RoleID : CurrentUnlocked)
        {
            if (RoleID > 0 && !CachedUnlockedRoleIDs.Contains(RoleID))
            {
                bHasNew = true;
                if (IsValid(PopupWndData))
                {
                    PopupWndData.EnqueueRole(RoleID);
                }
            }
        }

        CachedUnlockedRoleIDs = CurrentUnlocked;

        if (bHasNew)
        {
            ViewUtil::ShowWnd(GameMainWndName::RoleUnlockPopup);
        }
    }

    // 解锁角色（本地）
    bool UnlockRole(int32 RoleID)
    {
        if (RoleID <= 0) return false;
        bool bRoleInfoAdded = false;
        int32 Index = FindRoleSkillDataIndex(RoleID);
        if (Index < 0)
        {
            FNeonHeroConfig HeroCfg = DTConfigUtil::GetHeroConfigByID(RoleID);
            FRoleInfo RoleData;
            RoleData.HeroID = RoleID;
            int32 DefaultSkillID = HeroCfg.ReplaceableSkillIDs.Num() > 0 ? HeroCfg.ReplaceableSkillIDs[0] : -1;
            if (DefaultSkillID > 0)
            {
                RoleData.OwnedSkillIDs.Add(DefaultSkillID);
            }
            RoleData.EquippedSkillID = DefaultSkillID;
            OwnedRoleInfoList.Add(RoleData);
            bRoleInfoAdded = true;
        }

        if (bRoleInfoAdded)
        {
            HandleNewlyUnlockedRoles();
            NotifyRoleDataChanged();
        }

        return bRoleInfoAdded;
    }

    // ===== 测试接口 =====
    // 1. 解锁所有角色
    void DebugUnlockAllRoles()
    {
        System::ExecuteConsoleCommand("GameServerCheat UnlockAllRoles");
        NotifyRoleDataChanged();
    }

    // 2. 解锁所有角色技能（可替换Q技能）
    void DebugUnlockAllRoleSkills()
    {
        System::ExecuteConsoleCommand("GameServerCheat UnlockAllSkills");
        NotifyRoleDataChanged();
    }

    // 3. 所有角色（除当前默认角色）恢复至未获得状态
    void DebugResetRolesToUnownedExceptCurrent()
    {
        System::ExecuteConsoleCommand("GameServerCheat ResetRoles");
        NotifyRoleDataChanged();
    }
    // ===== 测试接口 =====

    // 检查技能是否已拥有（当前选中英雄）
    bool IsSkillOwned(int32 SkillID) const
    {
        return IsSkillOwned(GetSelectedHeroID(), SkillID);
    }

    // 检查指定英雄是否已拥有某技能
    bool IsSkillOwned(int32 HeroID, int32 SkillID) const
    {
        if (SkillID <= 0 || HeroID <= 0) return false;
        int32 Index = FindRoleSkillDataIndex(HeroID);
        if (Index >= 0)
        {
            return OwnedRoleInfoList[Index].OwnedSkillIDs.Contains(SkillID);
        }
        return false;
    }

    // 获取指定英雄已拥有的Q技能列表
    TArray<int32> GetOwnedQSkillIDs(int32 HeroID) const
    {
        int32 Index = FindRoleSkillDataIndex(HeroID);
        return Index >= 0 ? OwnedRoleInfoList[Index].OwnedSkillIDs : TArray<int32>();
    }

    // 设置拥有的Q技能列表（去重 + 校验），并保证已装备技能有效
    void SetOwnedQSkillIDs(int32 HeroID, const TArray<int32>& SkillIDs, bool bBroadcast = true)
    {
        if (HeroID <= 0) return;
        int32 Index = GetOrAddRoleSkillDataIndex(HeroID);
        OwnedRoleInfoList[Index].OwnedSkillIDs.Empty();
        for (auto SkillID : SkillIDs)
        {
            if (SkillID > 0 && !OwnedRoleInfoList[Index].OwnedSkillIDs.Contains(SkillID))
            {
                OwnedRoleInfoList[Index].OwnedSkillIDs.Add(SkillID);
            }
        }

        int32 EquippedID = OwnedRoleInfoList[Index].EquippedSkillID;
        if (EquippedID <= 0 || !OwnedRoleInfoList[Index].OwnedSkillIDs.Contains(EquippedID))
        {
            OwnedRoleInfoList[Index].EquippedSkillID = SkillIDs.Num() > 0 ? SkillIDs[0] : -1;
        }

        if (bBroadcast)
        {
            NotifyRoleDataChanged();
        }
    }

    // 添加单个Q技能到拥有列表
    bool AddOwnedQSkill(int32 HeroID, int32 SkillID, bool bBroadcast = true)
    {
        if (HeroID <= 0 || SkillID <= 0) return false;
        int32 Index = GetOrAddRoleSkillDataIndex(HeroID);
        if (!OwnedRoleInfoList[Index].OwnedSkillIDs.Contains(SkillID))
        {
            OwnedRoleInfoList[Index].OwnedSkillIDs.Add(SkillID);
            if (OwnedRoleInfoList[Index].EquippedSkillID <= 0)
            {
                OwnedRoleInfoList[Index].EquippedSkillID = SkillID;
            }
            if (bBroadcast)
            {
                NotifyRoleDataChanged();
            }
            return true;
        }
        return false;
    }

    // 装备Q技能（必须已拥有）- 通过服务器协议
    bool EquipSkill(int32 HeroID, int32 SkillID)
    {
        if (HeroID <= 0 || SkillID <= 0) return false;
        if (!IsSkillOwned(HeroID, SkillID)) return false;
        RequestRoleSkillMsg(HeroID, SkillID);
        return true;
    }

    private void ApplyEquipSkillLocal(int32 HeroID, int32 SkillID)
    {
        int32 Index = GetOrAddRoleSkillDataIndex(HeroID);
        OwnedRoleInfoList[Index].EquippedSkillID = SkillID;
    }

    private void NotifyRoleDataChanged(bool bRefresh = true)
    {
        if (bRefresh)
        {
            RefreshRoleDataFromServer();
        }
        RoleDataChangedEvent.Broadcast();
    }

    // 在本地列表中查找角色索引
    private int32 FindRoleSkillDataIndex(int32 HeroID) const
    {
        for (int32 i = 0; i < OwnedRoleInfoList.Num(); ++i)
        {
            if (OwnedRoleInfoList[i].HeroID == HeroID)
            {
                return i;
            }
        }
        return -1;
    }

    // 获取角色索引；不存在则创建
    private int32 GetOrAddRoleSkillDataIndex(int32 HeroID)
    {
        int32 Index = FindRoleSkillDataIndex(HeroID);
        if (Index >= 0)
        {
            return Index;
        }

        FRoleInfo RoleData;
        RoleData.HeroID = HeroID;
        OwnedRoleInfoList.Add(RoleData);
        return OwnedRoleInfoList.Num() - 1;
    }

//#region 协议

    // 向服务器请求已拥有角色列表
    void RequestRoleMsg()
    {
        UCSQueryCharacterListReqObject ReqObj = Cast<UCSQueryCharacterListReqObject>(NewObject(this, UCSQueryCharacterListReqObject));
        ClientGameUitls::SendPbMesgToGameServer(ReqObj);
    }

    // 收到服务器返回的角色列表消息
    void OnReceiveRolesMsg(UCSQueryCharacterListRspObject InMsgObj)
    {
        if(InMsgObj.GetErrorCode() != UProtoErrorCode::Success())
        {
            ClientGameUitls::ShowErrorCodeTip(InMsgObj.GetErrorCode());
            return;
        }

        // 处理接收到的角色数据
        ProcessReceivedRoleData(InMsgObj);
        // 处理新增解锁角色的弹窗提示
        HandleNewlyUnlockedRoles();

        // 如果没有当前选中角色，默认选中列表第一个
        if (CurSelectedHeroID <= 0 && OwnedRoleInfoList.Num() > 0)
        {
            CurSelectedHeroID = OwnedRoleInfoList[0].HeroID;
        }

        // 广播数据变更事件
        RoleDataChangedEvent.Broadcast();
    }

    // 解析并同步来自服务器的角色列表数据
    private void ProcessReceivedRoleData(UCSQueryCharacterListRspObject InMsgObj)
    {
        TArray<FRoleInfo> NewRoleInfoList;
        TMap<int32, int32> RoleIDToIndex;

        int32 Size = InMsgObj.SizeCharacterInfoList();
        NewRoleInfoList.Reserve(Size);

        for(int32 i = 0; i < Size; i++)
        {
            UCharacterInfoObject CharInfoObj = InMsgObj.GetCharacterInfoList(i);
            if (!IsValid(CharInfoObj))
            {
                continue;
            }

            // 解析单个角色信息
            FRoleInfo RoleData = ParseRoleInfoFromMessage(CharInfoObj);
            if (RoleData.HeroID <= 0)
            {
                continue;
            }

            int32 Index = -1;
            if (RoleIDToIndex.Find(RoleData.HeroID, Index))
            {
                // 如果已存在该角色（合并数据）
                MergeRoleInfo(NewRoleInfoList[Index], RoleData);
            }
            else
            {
                // 添加新角色
                NewRoleInfoList.Add(RoleData);
                RoleIDToIndex.Add(RoleData.HeroID, NewRoleInfoList.Num() - 1);
            }
        }

        // 校验并修复数据一致性（如确保装备技能在拥有列表中）
        for (int32 i = 0; i < NewRoleInfoList.Num(); ++i)
        {
            ValidateAndFixRoleData(NewRoleInfoList[i]);
        }

        OwnedRoleInfoList = NewRoleInfoList;
    }

    // 从消息对象解析角色信息
    private FRoleInfo ParseRoleInfoFromMessage(UCharacterInfoObject CharInfoObj)
    {
        FRoleInfo RoleData;
        RoleData.HeroID = CharInfoObj.GetCharacterId();

        int32 SkillNum = CharInfoObj.SizeSkillIdList();
        for (int32 j = 0; j < SkillNum; ++j)
        {
            int32 SkillID = CharInfoObj.GetSkillIdList(j);
            if (SkillID > 0 && !RoleData.OwnedSkillIDs.Contains(SkillID))
            {
                RoleData.OwnedSkillIDs.Add(SkillID);
            }
        }

        int32 EquippedID = CharInfoObj.GetEquipedSkillId();
        // 若没有装备技能且有拥有技能，默认装备第一个
        if (EquippedID <= 0 && RoleData.OwnedSkillIDs.Num() > 0)
        {
            EquippedID = RoleData.OwnedSkillIDs[0];
        }
        RoleData.EquippedSkillID = EquippedID;

        return RoleData;
    }

    // 合并两个相同角色的信息
    private void MergeRoleInfo(FRoleInfo& Target, const FRoleInfo& Source)
    {
        for (int32 SkillID : Source.OwnedSkillIDs)
        {
            if (SkillID > 0 && !Target.OwnedSkillIDs.Contains(SkillID))
            {
                Target.OwnedSkillIDs.Add(SkillID);
            }
        }

        if (Source.EquippedSkillID > 0)
        {
            Target.EquippedSkillID = Source.EquippedSkillID;
        }
    }

    // 校验并修复角色数据一致性
    private void ValidateAndFixRoleData(FRoleInfo& RoleData)
    {
        int32 EquippedID = RoleData.EquippedSkillID;
        // 确保已装备的技能在拥有列表中
        if (EquippedID > 0 && !RoleData.OwnedSkillIDs.Contains(EquippedID))
        {
            RoleData.OwnedSkillIDs.Add(EquippedID);
        }
        // 若未装备技能但有拥有技能，自动装备第一个
        if (RoleData.EquippedSkillID <= 0 && RoleData.OwnedSkillIDs.Num() > 0)
        {
            RoleData.EquippedSkillID = RoleData.OwnedSkillIDs[0];
        }
    }

    // 向服务器请求装备指定英雄的技能
    void RequestRoleSkillMsg(int32 HeroID, int32 SkillID)
    {
        if (HeroID <= 0 || SkillID <= 0) return;
        if (!IsSkillOwned(HeroID, SkillID)) return;

        UCSEquipCharacterSkillReqObject ReqObj = Cast<UCSEquipCharacterSkillReqObject>(NewObject(this, UCSEquipCharacterSkillReqObject));
        ReqObj.SetCharacterId(HeroID);
        ReqObj.SetSkillId(SkillID);
        ClientGameUitls::SendPbMesgToGameServer(ReqObj);
    }

    // 收到服务器返回的装备技能结果
    void OnReceiveRoleSkillMsg(UCSEquipCharacterSkillRspObject InMsgObj)
    {
        if(InMsgObj.GetErrorCode() != UProtoErrorCode::Success())
        {
            ClientGameUitls::ShowErrorCodeTip(InMsgObj.GetErrorCode());
            return;
        }

        int32 CharacterId = InMsgObj.GetCharacterId();
        int32 SkillId = InMsgObj.GetSkillId();
        // 本地更新装备状态
        ApplyEquipSkillLocal(CharacterId, SkillId);
        // 角色/技能数据变化后从服务器刷新完整列表，确保同步
        NotifyRoleDataChanged(false);
    }

    // 请求选择指定角色
    void RequestSelectHeroByCfgID(int32 TargetHeroCfgID)
    {
        if (TargetHeroCfgID <= 0) return;
        if (TargetHeroCfgID == CurSelectedHeroID) return;

        TArray<int32> AllRoleIDs = GetAllRoleIDsFromConfig();
        if (!AllRoleIDs.Contains(TargetHeroCfgID)) return;

        Log(f"UNeonRoleDataSubsystem, RequestSelectHeroByCfgID, HeroCfgID:{TargetHeroCfgID}");
        UC2SCharacterSelectMsgObject MsgObj = NewObject(nullptr, UC2SCharacterSelectMsgObject);
        MsgObj.SetCharacterConfigID(TargetHeroCfgID);
        ClientGameUitls::SendPbMesgToGameServer(MsgObj);
    }

    // 收到服务器返回的角色选择结果
    void OnReceiveS2CCharacterSelectMsg(US2CCharacterSelectMsgObject InMsgObj)
    {
        int32 ErrorCode = InMsgObj.GetErrorCode();
        Log(f"UNeonRoleDataSubsystem, OnReceiveS2CCharacterSelectMsg, errorCode:{ErrorCode}");
        if (ErrorCode != UProtoErrorCode::Success())
        {
            return;
        }

        int32 NewHeroID = InMsgObj.GetCharacterConfigID();
        if (NewHeroID <= 0) return;

        if (NewHeroID != CurSelectedHeroID)
        {
            CurSelectedHeroID = NewHeroID;
            NotifyRoleDataChanged(false);
        }
    }
//#endregion

} 
