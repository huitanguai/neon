
class URoomTeamMemberItem : UWndBase
{
    UCanvasPanel FrameSelf;
    UCanvasPanel FrameNull;
    UCanvasPanel FrameContent;
    UButton BtnPreparation;
    UButton BtnReady;
    UCommonTextBlock TxtReady;
    UCommonTextBlock TxtPreparation;
    URoomMemberDetailInfo WBP_Room_ReadinessInfo_Item;
    UImage ImgIconLeader;
    UImage ImgRole;

	UWidgetAnimation AnimButtonLoop;

    private UNeonRoomMgrSubSystem RoomMgr;
    private UNeonCombatPrePackSubsystem PrePackMgr = nullptr;
    private UNeonEquipmentSubsystem EquipMgr = nullptr;
    private UShopDataSystem ShopDataSys = nullptr;

    private URoomMemberInfoObject RoomMemberInfo;
    private URoomInfoObject RoomInfo;

    private bool bHasPlayer = false;                //位置是否有玩家
    private bool bIsLocalPlayerMember = false;      //是否为本地玩家
    private bool bIsRoomOwner = false;              //本地玩家是否房主
    private bool bIsRoomOwnerMember = false;        //成员是否房主
    private bool bIsPlaying = false;                //是否有人已经进入游戏
    private int32 MemberStatus = 0;                 //0:未准备; 1:装备中; 2:已准备

    private ERoomStatus RoomStatus = ERoomStatus::None;
    private FLinearColor NormalColor = FLinearColor::White;
    private FLinearColor HoveredColor = FLinearColor::White;
    private FLinearColor PressedColor = FLinearColor::White;
        
    FLinearColor BtnDisableColor;
    FLinearColor TextHoverColor;
    FLinearColor TextUnhoverColor;
    FLinearColor TextGrayColor;

    private const FName _DELAY_CHECK_AUTO_EQUIP_RESULT = n"_DelayToCheckAutoEquipFinished";

    UFUNCTION(BlueprintOverride)
    void OnCreated()
    {
        auto ClientSysMgr = UNeonClientSysMgr::Get();
        RoomMgr = ClientSysMgr.NeonRoomMgrSys;
        if(!IsValid(RoomMgr))
        {
            Log("[Room] URoomTeamMemberItem::Construct RoomMgr Is InValid");
            return;
        }

        EquipMgr = ClientSysMgr.NeonEquipmentSys;
        if (!IsValid(EquipMgr))
        {
            Log("NeonEquipment_TakeBullet::Construct EquipMgr is null");
            return;
        }

        PrePackMgr = ClientSysMgr.NeonCombatPrePackSys;
        if(!IsValid(PrePackMgr))
        {
            Log("NeonEquipment_TakeBullet::Construct PrePackMgr is null");
            return;
        }

        ShopDataSys = ClientSysMgr.ShopDataSys;

        FrameContent = Cast<UCanvasPanel>(UMGWidget.FindChildWidget(n"FrameContent"));
        FrameNull = Cast<UCanvasPanel>(UMGWidget.FindChildWidget(n"FrameNull"));
        FrameSelf = Cast<UCanvasPanel>(UMGWidget.FindChildWidget(n"FrameSelf"));
        BtnPreparation = Cast<UButton>(UMGWidget.FindChildWidget(n"BtnPreparation"));
        BtnReady = Cast<UButton>(UMGWidget.FindChildWidget(n"BtnReady"));
        TxtReady = Cast<UCommonTextBlock>(UMGWidget.FindChildWidget(n"TxtReady"));
        TxtPreparation = Cast<UCommonTextBlock>(UMGWidget.FindChildWidget(n"TxtPreparation"));
        WBP_Room_ReadinessInfo_Item = Cast<URoomMemberDetailInfo>(UMGWidget.FindChildWidget(n"WBP_Room_ReadinessInfo_Item"));
        ImgIconLeader = Cast<UImage>(UMGWidget.FindChildWidget(n"ImgIconLeader"));
        ImgRole = Cast<UImage>(UMGWidget.FindChildWidget(n"ImgRole"));

        AnimButtonLoop = UMGWidget.GetAnimationByName(n"AnimButtonLoop");

    }

    UFUNCTION(BlueprintOverride)
    void OnShow()
    {
        RoomMgr.NotifyModifyRoomEvent.AddUFunction(this, n"OnNotifyModifueResponse");
        RoomMgr.RoomStartEvent.AddUFunction(this, n"OnRoomStartResponse");

        BtnReady.OnHovered.AddUFunction(this, n"OnBtnReadyHovered");
        BtnReady.OnUnhovered.AddUFunction(this, n"OnBtnReadyUnhovered");
        BtnReady.OnClicked.AddUFunction(this, n"OnReadyClick");
        BtnPreparation.OnClicked.AddUFunction(this, n"OpenEquipPanelWnd");
        BtnPreparation.OnHovered.AddUFunction(this, n"OnBtnPreparationHovered");
        BtnPreparation.OnUnhovered.AddUFunction(this, n"OnBtnPreparationUnhovered");

        EquipMgr.LocalSlotChangedEvent.AddUFunction(this, n"UpdateBtnReady");
        EquipMgr.SlotEquipEvent.AddUFunction(this, n"UpdateBtnReady");

        NormalColor = BtnReady.WidgetStyle.Normal.TintColor.SpecifiedColor;
        HoveredColor = BtnReady.WidgetStyle.Hovered.TintColor.SpecifiedColor;
        PressedColor = BtnReady.WidgetStyle.Pressed.TintColor.SpecifiedColor;

        BtnDisableColor = DTConfigUtil::GetLinearColorByName(n"ButtonDisableColor");
        TextHoverColor = DTConfigUtil::GetLinearColorByName(n"TextHoverColor");
        TextUnhoverColor = DTConfigUtil::GetLinearColorByName(n"TextUnHoverColor");
        TextGrayColor = DTConfigUtil::GetLinearColorByName(n"TextGrayColor");
    }

    UFUNCTION(BlueprintOverride)
    void OnHide()
    {
        RoomMgr.NotifyModifyRoomEvent.Unbind(this, n"OnNotifyModifueResponse");
        RoomMgr.RoomStartEvent.Unbind(this, n"OnRoomStartResponse");
        
        BtnReady.OnClicked.Unbind(this, n"OnReadyClick");
        BtnPreparation.OnClicked.Unbind(this, n"OpenEquipPanelWnd");

        EquipMgr.LocalSlotChangedEvent.Unbind(this, n"UpdateBtnReady");
        EquipMgr.SlotEquipEvent.Unbind(this, n"UpdateBtnReady");

        GetOrCreateTickContainer().UnRegisterTick(_DELAY_CHECK_AUTO_EQUIP_RESULT);

        UnlockBtnReady();
        System::ClearTimer(this, "UnlockBtnReady");
    }

    void SetData(URoomInfoObject InRoomInfo, URoomMemberInfoObject InRoomMemberInfo)
    {
        RoomInfo = InRoomInfo;
        RoomMemberInfo = InRoomMemberInfo;

        if(!IsValid(RoomInfo))
        {
            ViewUtil::SetActive(FrameNull, true);
            ViewUtil::SetActive(FrameContent, false);
            return;
        }

        int32 Status = RoomInfo.GetStatus();
        bHasPlayer = RoomMgr.HasPlayer(RoomMemberInfo);
        bIsLocalPlayerMember = RoomMgr.IsLocalPlayerMember(RoomMemberInfo);
        bIsRoomOwner = RoomMgr.IsRoomOwner(RoomInfo);
        bIsRoomOwnerMember = RoomMgr.IsRoomOwnerMember(RoomInfo, RoomMemberInfo);
        bIsPlaying = Status == 2 || Status == 4;
        MemberStatus = bHasPlayer ? InRoomMemberInfo.GetReadyStatus() : 0;
        
        ViewUtil::SetActive(FrameNull, !bHasPlayer);
        ViewUtil::SetActive(FrameContent, bHasPlayer);
        ViewUtil::SetActive(FrameSelf, bIsLocalPlayerMember);
        ViewUtil::SetActive(ImgIconLeader, bIsRoomOwnerMember);

        if(bHasPlayer)
        {
            FText ReadyText = NeonL10N::GetCodeText("Room_NotReady");
            FText PreparationText = NeonL10N::GetCodeText("Room_Preparation");
            if(bIsPlaying)
                ReadyText = NeonL10N::GetCodeText("Room_Join");
            else if(bIsRoomOwner)
                ReadyText = NeonL10N::GetCodeText("Room_StartGame");
            else if(MemberStatus == 2)
                ReadyText = NeonL10N::GetCodeText("Room_Ready");

            if(MemberStatus == 1)
                PreparationText = NeonL10N::GetCodeText("Room_InPrepare");

            TxtReady.SetText(ReadyText);
            TxtPreparation.SetText(PreparationText);

            WBP_Room_ReadinessInfo_Item.SetData(RoomInfo, InRoomMemberInfo);

            FTableCfg_Item ItemCfg = FTableCfg_Item();
            Neon::GetFItemConfigByItemID(RoomMemberInfo.GetCharacterConfigID(), ItemCfg);
            WidgetFunc::SetImageBrushByUIResID(ImgRole, ItemCfg.SmallIcon, true);

            UpdateBtnReady();

            PlayUIAnimation(n"AnimButtonLoop", 0, EUMGSequencePlayMode::Forward);
        }
    }

    private void LockBtnReady()
    {
        BtnReady.SetIsEnabled(false);
        System::SetTimer(this, "UnlockBtnReady", 60.f, false);  //包的GameServer如果60秒没响应，大概率有问题
    }

    UFUNCTION()
    private void UnlockBtnReady()
    {
        BtnReady.SetIsEnabled(true);
        System::ClearTimer(this, "UnlockBtnReady");
    }
    
    UFUNCTION()
    void OnReadyClick()
    {
        if(LocalPlayerInfoUtil::IsPlayerBankruptcy())
        {
            // return;
        }
        RoomStatus = RoomMgr.IsRoomCanStart(RoomInfo);
        if(RoomStatus != ERoomStatus::NotEquipmentEnough) //装备不足拦截
        {
            if(bIsRoomOwner)  //房主
            {
                if(RoomStatus == ERoomStatus::NotAllReady)
                    ClientGameUitls::ShowCommonTips(NeonL10N::GetCodeText("NotAllReadyText"));
                else if(RoomStatus == ERoomStatus::NotMoneyEnough)
                    ClientGameUitls::ShowCommonTips(NeonL10N::GetCodeText("NotEnoughMoneyTipText"));
                else if(RoomStatus == ERoomStatus::CanStart)    //有人没准备拦截
                {
                    UC2SRoomStartMsgObject Data = Cast<UC2SRoomStartMsgObject>(NewObject(this, UC2SRoomStartMsgObject));
                    RoomMgr.RequestC2SRoomStartMsg(Data);

                    LockBtnReady();
                }
            }
            else
            {
                //中途加入十月版本先不用
                // if(bIsPlaying)  //是否有人已经进入游戏
                // {
                //     UC2SOpenGameMidwayMsgObject Data = Cast<UC2SOpenGameMidwayMsgObject>(NewObject(this, UC2SOpenGameMidwayMsgObject));
                //     RoomMgr.RequestC2SOpenGameMidwayMsg(Data);
                // }
                // else
                if(RoomStatus == ERoomStatus::NotMoneyEnough)
                    ClientGameUitls::ShowCommonTips(NeonL10N::GetCodeText("NotEnoughMoneyTipText"));
                else if(MemberStatus == 0 || MemberStatus == 2)
                {
                    UC2SRoomReadyMsgObject Data = Cast<UC2SRoomReadyMsgObject>(NewObject(this, UC2SRoomReadyMsgObject));
                    Data.SetReadyStatus(MemberStatus == 0 ? 2 : 0);
                    RoomMgr.RequestC2SRoomReadyMsg(Data);
                }
                
            }
        }
        else
        {
            // ClientGameUitls::ShowCommonTips(NeonL10N::GetCodeText("NotEquipmentEnoughTipText"));

            // 提示装备不足，是否自动装备
            FMsgBoxData ConfirmAutoEquip;
            ConfirmAutoEquip.BtnNum = 2;
            ConfirmAutoEquip.MsgStr = NeonL10N::GetCodeText("Equipment_DecideAutoEquip"); // 携带道具数量不满足要求，是否执行自动装配流程?
            ConfirmAutoEquip.ListenerObject = this;
            ConfirmAutoEquip.OnlyOneType = "DecideAutoEquip";
            ConfirmAutoEquip.Btn1Str = NeonL10N::GetCodeText("BtnDesc_StartEquipManually");
            ConfirmAutoEquip.Btn1Fuc = n"OpenEquipPanelWnd";
            ConfirmAutoEquip.Btn2Str = NeonL10N::GetCodeText("BtnDesc_StartEquipAuto");
            ConfirmAutoEquip.Btn2Fuc = n"_OnConfirmDoAutoEquip";
            ConfirmAutoEquip.bUseBlur = true;

            BagUtil::ShowMsgBox(ConfirmAutoEquip);
        }

        Log(f"URoomTeamMemberItem OnReadyClick RoomStatus={RoomStatus}");
    }

    UFUNCTION()
    void UpdateBtnReady()
    {
        RoomStatus = RoomMgr.IsRoomCanStart(RoomInfo);
        bool bIsEnable = RoomStatus == ERoomStatus::CanStart;
        //BtnReady.SetIsEnabled(bIsEnable);
        FButtonStyle ButtonStyle = BtnReady.WidgetStyle;
        ButtonStyle.Normal.TintColor = bIsEnable ? NormalColor : BtnDisableColor;    
        ButtonStyle.Hovered.TintColor = bIsEnable ? HoveredColor : BtnDisableColor;
        ButtonStyle.Pressed.TintColor = bIsEnable ? PressedColor : BtnDisableColor;
        BtnReady.SetStyle(ButtonStyle);

        UnlockBtnReady();
    }

    UFUNCTION()
    void OpenEquipPanelWnd()
    {
        if(!bIsRoomOwner && MemberStatus == 2) //不是房主 且 已准备 打不开装备选择
        {
            return;
        }

        ViewUtil::HideWnd(GameMainWndName::RoomTeam);
        ViewUtil::ShowWnd(GameMainWndName::EquipmentPanel);
        EquipMgr.ClearLocalSlotItemList();
    }

    UFUNCTION()
    private void _OnConfirmDoAutoEquip()
    {
        Log("_OnConfirmDoAutoEquip");

        auto NeonShoppingCartSys = UNeonClientSysMgr::Get().NeonShoppingCartSys;
        NeonShoppingCartSys.ClearCart(EQuipmentInCartFrom::All); // 简单起见：先清空购物车。

        if(!EquipMgr.HasEquipmentEnough())
        {
            EquipMgr.TryDoAutoEquip();
        }
        if(!PrePackMgr.HasEquipmentEnough())
        {
            PrePackMgr.TryDoAutoFillPrePack();
        }

        
        TArray<FCommonPopupItemData> ItemArr = NeonShoppingCartSys.GetOrderList();
        if (!ItemArr.IsEmpty()) // 有购买订单则走批量购买流程
        {
            FCommonPopupItemListPopupCfg TitleData;
            TitleData.TxtCancel = NeonL10N::GetCodeText("Cancel");
            TitleData.TxtConfirm = NeonL10N::GetCodeText("ConfirmBuy");

            FFShowCommonPopupItemListEventData OnEnterData;
            OnEnterData.Obj = this;
            OnEnterData.FuncName = n"_OnConfirmBuyAllItemsToFinishAutoEquip";
            FFShowCommonPopupItemListEventData OnCancelData;
            OnCancelData.Obj = this;
            OnCancelData.FuncName = n"_OnCancelBuyAllItemsToFinishAutoEquip";

            FShowCommonPopupItemListData ShowData;
            ShowData.TitleData = TitleData;
            ShowData.ItemList = ItemArr;
            ShowData.OnEnter = OnEnterData;
            ShowData.OnCancel = OnCancelData;

            ViewUtil::ShowCommonPopupItemList(ShowData);
        }
        else // 没有购买需求。
        {
            ClientGameUitls::ShowCommonTips(NeonL10N::GetCodeText("Mesg_AutoEquip_Succ")); // 一键配装完成。
        }
    }

    UFUNCTION()
    private void _OnConfirmBuyAllItemsToFinishAutoEquip()
    {
        Log("_OnConfirmBuyAllItemsToFinishAutoEquip");

        // 检查货币是否足够
        auto ShoppingCarSys = UNeonClientSysMgr::Get().NeonShoppingCartSys;
        auto TotalMoneyCost = ShoppingCarSys.GetTotalCartValue();
        auto CurMoneyHaveCount = ClientGameUitls::GetMoneyCount(EMoneyType::Common);
        if(TotalMoneyCost > CurMoneyHaveCount)
        {
            ClientGameUitls::ShowCommonTips(NeonL10N::GetCodeText("MoneyNotEnough"));
        }
        else
        {
            ViewUtil::HideWnd(GameMainWndName::CommonPopupItemList);

            // 延迟一帧检查购买后是否满足装备需求。
            GetOrCreateTickContainer().RegisterOnceTick(_DELAY_CHECK_AUTO_EQUIP_RESULT, 0.1, FOnCommonTickFired(this, n"_DelayToCheckAutoEquipFinished"));

            // 提交购物车购买行为。
            ShopDataSys.RequestC2SShopBatchItemPurchaseMsg(); 
        }
    }

    UFUNCTION()
    private void _OnCancelBuyAllItemsToFinishAutoEquip()
    {
        Log("_OnCancelBuyAllItemsToFinishAutoEquip");
        ViewUtil::HideWnd(GameMainWndName::CommonPopupItemList);

        UNeonClientSysMgr::Get().NeonShoppingCartSys.ClearCart();
    }

    UFUNCTION()
    private void _DelayToCheckAutoEquipFinished(float32 DeltaTimeSec)
    {
        if(EquipMgr.HasEquipmentEnough() && PrePackMgr.HasEquipmentEnough())
        {
            ClientGameUitls::ShowCommonTips(NeonL10N::GetCodeText("Mesg_AutoEquip_Succ")); // 一键配装完成。
        }	
    }


    UFUNCTION()
    void OnBtnPreparationHovered()
    {
        TxtPreparation.SetColorAndOpacity(TextHoverColor);
        Log(f"URoomTeamMemberItem OnBtnPreparationHovered Set PreparationTextHoverColor={TextHoverColor.ToString()}");
    }

    UFUNCTION()
    void OnBtnPreparationUnhovered()
    {
        TxtPreparation.SetColorAndOpacity(TextUnhoverColor);
        Log(f"URoomTeamMemberItem OnBtnPreparationUnhovered Set PreparationTextUnhoverColor={TextUnhoverColor.ToString()}");
    }

    UFUNCTION()
    void OnNotifyModifueResponse(URoomInfoObject InInfo)
    {
        SetData(InInfo, RoomMemberInfo);
    }

    UFUNCTION()
    void OnRoomStartResponse(int32 InErrorCode)
    {
        if(InErrorCode != UProtoErrorCode::Success())
        {
            UnlockBtnReady();
            return;
        }
    }

    UFUNCTION()
    void OnBtnReadyHovered()
    {
        if(LocalPlayerInfoUtil::IsPlayerBankruptcy())
        {
            //return;
        }
        RoomStatus = RoomMgr.IsRoomCanStart(RoomInfo);
        if(RoomStatus != ERoomStatus::CanStart)
        {
            bool bShowHoverTip = true;
            FText TipContent;
            if(RoomStatus == ERoomStatus::NotEquipmentEnough)
            {
                TipContent = NeonL10N::GetCodeText("NotEquipmentEnoughText");
            }
            else if(RoomStatus == ERoomStatus::NotAllReady)
            {
                TipContent = NeonL10N::GetCodeText("NotAllReadyText");
                bShowHoverTip = bIsRoomOwner;
            }
            else
            {
                TipContent = NeonL10N::GetCodeText("Room_NotStart");
                bShowHoverTip = bIsRoomOwner;
            }
            
            if(bShowHoverTip)
            {
                FCommonHoverTipData TipData;
                TipData.TxtContent = TipContent;
                ClientGameUitls::ShowCommonHoverTips(TipData);
            }
        }

        RoomStatus = RoomMgr.IsRoomCanStart(RoomInfo);
        bool bIsEnable = RoomStatus == ERoomStatus::CanStart;
        TxtReady.SetColorAndOpacity(bIsEnable ? TextHoverColor : TextGrayColor);
        Log(f"URoomTeamMemberItem OnBtnReadyHovered Set ReadyTextHoverColor={TextHoverColor.ToString()}");
    }

    UFUNCTION()
    void OnBtnReadyUnhovered()
    {
        Log("URoomTeamMemberItem OnBtnUnHovered");
        ClientGameUitls::HideCommonHoverTips();

        RoomStatus = RoomMgr.IsRoomCanStart(RoomInfo);
        bool bIsEnable = RoomStatus == ERoomStatus::CanStart;
        TxtReady.SetColorAndOpacity(bIsEnable ? TextUnhoverColor : TextGrayColor);
        Log(f"URoomTeamMemberItem OnBtnReadyUnhovered Set ReadyTextUnhoverColor={TextUnhoverColor.ToString()}");
    }

    
}