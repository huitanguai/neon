// 封装游戏常用的接口
namespace ClientGameUitls
{
    int32 GetMoneyCount(EMoneyType eType)
    {
        return UNeonClientSysMgr::Get().NeonCharDataSys.GetPlayerMoney(eType);
    }

    // 获取金币的图标ID。
    FName GetMoneyIconResID(EMoneyType eType)
    {
        if(eType == EMoneyType::Common)
        {   
            FTableCfg_Item MoneyCfg;
            if(UDTAccessSystem::Get().FindRow(DTConfigUtil::ItemTableName, DTConfigUtil::CommonMoneyRowName, MoneyCfg))
            {
                return MoneyCfg.SmallIcon;
            }
        }

        return NAME_None;
    }

    void ShowCommonTips(const FText& TipsText)
    {
        auto WndMgr = UNeonClientSysMgr::Get().GameMainWndMgr;
        // 1，把数据暂存到数据对象上
        auto CreatedWndData = WndMgr.GetOrCreateWndData(GameMainWndName::CommonTips);
        auto WndData = Cast<UCommonTipWndData>(CreatedWndData);
        WndData.CommonTipText = TipsText;
        // 2，异步创建并显示UI
        auto CommonTipWnd = Cast<UNeonCommonTipsPanel_Lv3>(WndMgr.GetWnd(GameMainWndName::CommonTips));
        if(CommonTipWnd != nullptr)
        {
            CommonTipWnd.Show();
            CommonTipWnd.ShowTips(TipsText);
        }
        else
        {
            WndMgr.ShowWndAsync(GameMainWndName::CommonTips);
        }
    }

    void ShowErrorCodeTip(int32 InErrorCode)
    {
        FString Key = "Mesg_ErrorCode_" + InErrorCode;
        FText Text = NeonL10N::GetCodeText(Key);
        Log(f"ShowErrorCodeTip ErrorCode: {InErrorCode}, Text: {Text.ToString()}");
        ClientGameUitls::ShowCommonTips(Text);
    }

    void ShowCommmonCountdownTips(const FText& TipsText, float DuringTimeSec)
    {
        auto WndMgr = UNeonClientSysMgr::Get().GameMainWndMgr;
        // 1，把数据暂存到数据对象上
        auto CreatedWndData = WndMgr.GetOrCreateWndData(GameMainWndName::CommontCountdownTips);
        auto WndData = Cast<UCommonCountdownTipsWndData>(CreatedWndData);
        WndData.TipsText = TipsText;
        WndData.DuringTimeSec = DuringTimeSec;
        // 2，异步创建并显示UI
        auto CommonTipWnd = Cast<UNeonCommontCountdownTipsWidget>(WndMgr.GetWnd(GameMainWndName::CommontCountdownTips));
        if(CommonTipWnd != nullptr)
        {
            CommonTipWnd.Show();
            CommonTipWnd.StartCountdown(TipsText, DuringTimeSec);
        }
        else
        {
            WndMgr.ShowWndAsync(GameMainWndName::CommontCountdownTips);
        }
    }

    void SetMoneyIconBrush(UImage MoneyIcon, EMoneyType eMoneyType)
    {
        if(!IsValid(MoneyIcon)) return;
        
        if(eMoneyType == EMoneyType::Common)
        {
            auto ItemCfg = DTConfigUtil::GetItemCfg(DTConfigUtil::CommonMoneyRowName);
            WidgetFunc::SetImageBrushByUIResID(MoneyIcon, ItemCfg.SmallIcon);
        }
        else
        {
            check(false); // 暂时不支持其他的货币类型
        }
    }

    int32 GetItemOwnCountInTotalByCfgID(int32 ItemCfgID)
    {
        auto ItemCfg = DTConfigUtil::GetItemCfgByID(ItemCfgID);
        if(ItemCfg.ID == 0)
        {
            Error(f"ClientGameUtils.GetItemOwnCountInTotalByCfgID, invalid itemCfgID:{ItemCfgID}");
            return 0;
        }
        auto ClientSysMgr = UNeonClientSysMgr::Get();
        
		auto CurHoldCount = 0;
		if(ItemCfg.CanBePutInWareHouse)
		{
			auto DepotDataSys = ClientSysMgr.NeonDepotSys;
			return ClientSysMgr.NeonDepotSys.GetDepotItemNumByCfgId(ItemCfgID);
		}
        else if(ItemCfg.DetailType == EItemDetailType::Ultimate_Skill) // 战略大招不在仓库中
        {
            return ClientSysMgr.NeonUltimateSys.HasUltimateSkill(ItemCfgID) ? 1 : 0;
        }
        else if(ItemCfg.DetailType == EItemDetailType::Basic_Character) // 角色不在仓库中
        {
            return ClientSysMgr.NeonCharDataSys.HasOwnedRole(ItemCfgID) ? 1 : 0;
        }
		else
		{
			Error(f"异常:ClientGameUtils.GetItemOwnCountInTotalByCfgID, 暂时未处理的特殊商品类型,ItemCfgID:{ItemCfgID}, ItemDetailType:{ItemCfg.DetailType}");
		}

        return 0;
    }

    bool SendPbMesgToGameServer(UBaseProtobufMsgObject Mesg)
    {
        auto ConnectSys = UNeonClientSysMgr::Get().NetConnectSys;
        return ConnectSys.SendProtobufWrapperMessage(Mesg);
    }

    void ShowCommonHoverTips(FCommonHoverTipData HoverTipData)
    {
        auto WndMgr = UNeonClientSysMgr::Get().GameMainWndMgr;
        // 1, 数据暂存
        auto CreatedWndData = WndMgr.GetOrCreateWndData(GameMainWndName::CommonHoverTip);
        auto WndData = Cast<UHoverTipWndData>(CreatedWndData);
        WndData.HoverTipData = HoverTipData;
        // 2，异步创建UI

        auto HoverTipWnd = Cast<UCommonHoverTips>(WndMgr.GetWnd(GameMainWndName::CommonHoverTip));
        if(HoverTipWnd != nullptr)
        {
            HoverTipWnd.Show();
            HoverTipWnd.SetData(HoverTipData);
        }
        else
        {
            WndMgr.ShowWndAsync(GameMainWndName::CommonHoverTip);
        }
    }

    void HideCommonHoverTips()
    {
        ViewUtil::HideWnd(GameMainWndName::CommonHoverTip);
    }

    //ShowCommonHoverTips的新接口
    void ShowCommonHoverTipsFrame(FItemHoverTipsFrameData HoverTipData)
    {
        auto WndMgr = UNeonClientSysMgr::Get().GameMainWndMgr;
        // 1, 数据暂存
        auto CreatedWndData = WndMgr.GetOrCreateWndData(GameMainWndName::CommonHoverTipsFrame);
        auto WndData = Cast<UHoverTipsFrameWndData>(CreatedWndData);
        WndData.HoverTipsFrameData= HoverTipData;
        WndData.bUseCustomHoverTipsFrameData = false;
        // 2，异步创建UI

        auto HoverTipWnd = Cast<UCommonHoverTipsFrame>(WndMgr.GetWnd(GameMainWndName::CommonHoverTipsFrame));
        if(HoverTipWnd != nullptr)
        {
            HoverTipWnd.Show();
            HoverTipWnd.SetData(HoverTipData);
        }
        else
        {
            WndMgr.ShowWndAsync(GameMainWndName::CommonHoverTipsFrame);
        }
    }

    // ShowCommonHoverTipsFrame 的自定义标题/内容接口
    void ShowCommonHoverTipsFrame(FUnlockItemHoverTipsFrameData HoverTipData)
    {
        auto WndMgr = UNeonClientSysMgr::Get().GameMainWndMgr;
        // 1, 数据暂存
        auto CreatedWndData = WndMgr.GetOrCreateWndData(GameMainWndName::CommonHoverTipsFrame);
        auto WndData = Cast<UHoverTipsFrameWndData>(CreatedWndData);
        WndData.CustomHoverTipsFrameData = HoverTipData;
        WndData.bUseCustomHoverTipsFrameData = true;
        // 2，异步创建UI

        auto HoverTipWnd = Cast<UCommonHoverTipsFrame>(WndMgr.GetWnd(GameMainWndName::CommonHoverTipsFrame));
        if(HoverTipWnd != nullptr)
        {
            HoverTipWnd.Show();
            HoverTipWnd.SetData(HoverTipData);
        }
        else
        {
            WndMgr.ShowWndAsync(GameMainWndName::CommonHoverTipsFrame);
        }
    }

    void HideCommonHoverTipsFrame()
    {
        ViewUtil::HideWnd(GameMainWndName::CommonHoverTipsFrame);
    }

    void ShowCommonInputPopup(const FCommonInputPopupData& InputPopupData)
    {
        auto WndMgr = UNeonClientSysMgr::Get().GameMainWndMgr;
        // 1, 数据暂存
        auto CreatedWndData = WndMgr.GetOrCreateWndData(GameMainWndName::CommonInputPopup);
        auto WndData = Cast<UCommonInputPopupWndData>(CreatedWndData);
        WndData.InputPopupData= InputPopupData;
        // 2，异步创建UI

        auto InputPopupWnd = Cast<UCommonInputPopup>(WndMgr.GetWnd(GameMainWndName::CommonInputPopup));
        if(InputPopupWnd != nullptr)
        {
            InputPopupWnd.Show();
            InputPopupWnd.SetData(InputPopupData);
        }
        else
        {
            WndMgr.ShowWndAsync(GameMainWndName::CommonInputPopup);
        }
    }

}