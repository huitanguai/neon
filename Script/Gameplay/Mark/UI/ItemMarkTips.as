struct FMarkColorCfg
{   
    FString ImageColor;
    FString TxtColor;

    FMarkColorCfg(FString InImageColor, FString InTxtColor)
    {
        ImageColor = InImageColor;
        TxtColor = InTxtColor;
    }
}

class UItemMarkTips : UItemMarkBase
{
    UPROPERTY(BindWidget)
    UCommonTextBlock TxtDistance;
    UPROPERTY(BindWidget)
    UCanvasPanel FrameMember;
    UPROPERTY(BindWidget)
    UCommonTextBlock TxtTips;
    UPROPERTY(BindWidget)
    UCanvasPanel FrameTips;
    UPROPERTY(BindWidgetAnim,Transient)
    UWidgetAnimation AnimIn;
    UPROPERTY(BindWidgetAnim,Transient)
    UWidgetAnimation AnimRespond;
    UPROPERTY(BindWidget)
    UCanvasPanel FrameDecoDot;//响应点
    UPROPERTY(BindWidget)
    UImage ImgIcon;//标记Icon
    UPROPERTY(BindWidget)
    UCommonTextBlock TxtName;
    UPROPERTY(BindWidget)
    UCanvasPanel ContentPanel;//透明度修改
    

    TMap<int64, int32> Index2PlayerUIDDic;
    const int32 MaxTeamMateCount = 3;
    TArray<UImage> ImgMemberArr;//队友颜色
    TMap<FString, FMarkColorCfg> Icon2ColorDic;
    TArray<FString> ItemWheelIconArr;
    private TSet<FString> _PlayerColorIconType;

    UFUNCTION(BlueprintOverride)
    void Construct()
    {
        Log("UItemMarkTips Construct");
        PlayAnimIn();
        _SetDefaultUI();
        Index2PlayerUIDDic.Empty();

        Icon2ColorDic.Add("T_Mark_Default", FMarkColorCfg("TextHoverColor","TextHoverColor"));//单击默认
        Icon2ColorDic.Add("T_Mark_Fire", FMarkColorCfg("WarningColor","WarningColor"));//双击集火
        Icon2ColorDic.Add("T_Mark_Goods", FMarkColorCfg("TextHoverColor","TextHoverColor"));//单击拾取物
        Icon2ColorDic.Add("T_Mark_Threat", FMarkColorCfg("WarningColor","WarningColor")); //双击威胁
        Icon2ColorDic.Add("T_Mark_Weapon", FMarkColorCfg("TextHoverColor","TextHoverColor"));//单击武器物品

        Icon2ColorDic.Add("T_Mark_Leave", FMarkColorCfg("TextHoverColor","TextHoverColor"));//轮盘1离开这里
        Icon2ColorDic.Add("T_Mark_Mobile", FMarkColorCfg("TextHoverColor","TextHoverColor"));//轮盘2到这里来
        Icon2ColorDic.Add("T_Mark_Help", FMarkColorCfg("TextHoverColor","TextHoverColor"));//轮盘3需要支援
        Icon2ColorDic.Add("T_Mark_Materials", FMarkColorCfg("TextHoverColor","TextHoverColor"));//轮盘4需要补给
        Icon2ColorDic.Add("T_Mark_Aim", FMarkColorCfg("TextHoverColor","TextHoverColor"));//轮盘5攻击这里

        ItemWheelIconArr.Add("T_Mark_Leave");
        ItemWheelIconArr.Add("T_Mark_Mobile");
        ItemWheelIconArr.Add("T_Mark_Help");
        ItemWheelIconArr.Add("T_Mark_Materials");
        ItemWheelIconArr.Add("T_Mark_Aim");

        _PlayerColorIconType.Add("T_Mark_Default");
        _PlayerColorIconType.Add("T_Mark_Leave");
        _PlayerColorIconType.Add("T_Mark_Mobile");
        _PlayerColorIconType.Add("T_Mark_Help");
        _PlayerColorIconType.Add("T_Mark_Materials");
        _PlayerColorIconType.Add("T_Mark_Aim");
    }

    UFUNCTION(BlueprintOverride)
    void Destruct()
    {
        Log("UItemMarkTips Destruct");
        ReverseAnim();
        ImgMemberArr.Empty();
        Index2PlayerUIDDic.Empty();
        Icon2ColorDic.Empty();
        ItemWheelIconArr.Empty();
    }

private void _SetIconStyleByMarkData(FPlayerMarkData InMarkData)
{
    FString UIResID = "T_Mark_Default";
    EMarkActor ActorType = InMarkData.ActorType;
    EMarkInput InputType = InMarkData.InputType;
    int32 SelectIndex = InMarkData.SelectIndex;
    //单击
    if(InputType == EMarkInput::MMBClick)
    {
        if(ActorType == EMarkActor::Weapon)
        {
            UIResID = "T_Mark_Weapon";
        }
        else if(InMarkData.ActorType == EMarkActor::Pickable || 
                    InMarkData.ActorType == EMarkActor::Ammo || 
                    InMarkData.ActorType == EMarkActor::Weapon || 
                    InMarkData.ActorType == EMarkActor::Medical || 
                    InMarkData.ActorType == EMarkActor::Valueable || 
                    InMarkData.ActorType == EMarkActor::Supplies ||
                    InMarkData.ActorType == EMarkActor::Box)
        {
            UIResID = "T_Mark_Goods";
        }
        else if(ActorType == EMarkActor::Enemy)
        {
            UIResID = "T_Mark_Threat";
        }
    }
    //双击
    else if(InputType == EMarkInput::MMBDoubleClick)
    {
        if(ActorType == EMarkActor::Enemy)
        {
            UIResID = "T_Mark_Fire";
        }
        else
        {
            UIResID = "T_Mark_Threat";
        }
    }
    else if(InputType == EMarkInput::MMBLongPressed)
    {
        if(ItemWheelIconArr.IsValidIndex(SelectIndex))
        {
            UIResID = ItemWheelIconArr[SelectIndex];
        }
    }
    
    WidgetFunc::SetImageBrushByUIResID(ImgIcon, FName(UIResID));
    if(Icon2ColorDic.Contains(UIResID))
    {
        FString ImageColorKey = Icon2ColorDic[UIResID].ImageColor;
        FString TxtColorKey = Icon2ColorDic[UIResID].TxtColor;
        ImgIcon.SetColorAndOpacity(DTConfigUtil::GetLinearColorByName(FName(ImageColorKey)));
        TxtName.SetColorAndOpacity(DTConfigUtil::GetLinearColorByName(FName(TxtColorKey)));
    }

    //显示玩家颜色的情况
    if(_PlayerColorIconType.Contains(UIResID))
    {
        int64 OwnerPlayerUID = InMarkData.PlayerUID;
        ALyraPlayerState LPlayerState = MarkUtil::GetPlayerStateByPlayerUID(OwnerPlayerUID);
        ImgIcon.SetColorAndOpacity(LPlayerState.GetPlayerNameColor());
    }
}

void SetPlayerMarkData(FPlayerMarkData InMarkData) override
{
    Super::SetPlayerMarkData(InMarkData);

    int64 OwnerPlayerUID = InMarkData.PlayerUID;
    ALyraPlayerState LPlayerState = MarkUtil::GetPlayerStateByPlayerUID(OwnerPlayerUID);
    if(!IsValid(LPlayerState)) return;

    //设置标记样式：Icon + 颜色
    _SetIconStyleByMarkData(InMarkData);

    //标记物品名称
    bool bShowName = InMarkData.ItemName.IsEmpty();
    ViewUtil::SetActive(TxtName, !bShowName);
    TxtName.SetText(FText::FromString(InMarkData.ItemName));

    bool bIsLocalPlayer = MarkUtil::IsLocalPlayer(OwnerPlayerUID, GetWorld());
    Log(f"UItemMarkTips SetOwnerPlayerUID bIsLocalPlayer:{bIsLocalPlayer} InPlayerUID:{OwnerPlayerUID}");
    ViewUtil::SetActive(FrameTips, false);
    
    ViewUtil::SetActive(FrameDecoDot, false);
}

void SetItemTipUI(bool bShowTip, bool bChangeAlpha=false) override
{
    Super::SetItemTipUI(bShowTip, bChangeAlpha);

    ViewUtil::SetActive(FrameTips, bShowTip);
    if(bShowTip)
    {
        bool bIsLocalPlayer = MarkUtil::IsLocalPlayer(GetPlayerMarkData().PlayerUID, GetWorld());
        if(bIsLocalPlayer)
        {
            TxtTips.SetText(NeonL10N::GetCodeText("Cancel"));
        }
        else
        {
            TxtTips.SetText(NeonL10N::GetCodeText("Response"));
        }
    }

    //修改肩射透明度
    ContentPanel.SetRenderOpacity(bChangeAlpha ? 0.5f : 1.f);
}

//# region 动画状态
    void ReverseAnim() override
    {
        Super::ReverseAnim();
        PlayAnimation(AnimRespond, 0.01f, 1.f, EUMGSequencePlayMode::Reverse, 5.f);
        PlayAnimation(AnimIn, 0.01f, 1.f, EUMGSequencePlayMode::Reverse, 5.f);
    }

    /**初始动画 */
    void PlayAnimIn() override
    {   
        Super::PlayAnimIn();
        PlayAnimation(AnimIn, 0.01f, 1.f, EUMGSequencePlayMode::Forward, 3.f);
    }

    /**首次回应动画 */
    void PlayFirstResponAnim()
    {
        PlayAnimation(AnimRespond);
    }
//# endregion 动画状态

//# region 距离显示
    void SetItemDis(float InDis) override
    {
        Super::SetItemDis(InDis);

        int32 Mi = Math::FloorToInt(InDis);
        TxtDistance.SetText(FText::FromString("" + Mi + "m"));
    }
//# endregion 距离显示

//# region 队员响应
   private void _SetDefaultUI()
   {
      ViewUtil::SetActive(FrameMember, false);

      for(int32 i = 0; i < MaxTeamMateCount; i++)
      {
        auto ImgMember = Cast<UImage>(FindChildWidget(FName(FString::Format("ImgMamber0{0}", (i + 1)))));
        if(ImgMember !=nullptr) ImgMemberArr.Add(ImgMember);
      }

      for(auto ImgTmp : ImgMemberArr)
      {
        ViewUtil::SetActive(ImgTmp, false);
      }

      TxtTips.SetText(NeonL10N::GetCodeText("Cancel"));
   }

   //首个队友回应
   private void _SetFirstMemberRespond(int64 InPlayerUID, int32 InSelectIndex)
   {
        ViewUtil::SetActive(FrameDecoDot, true);
        ViewUtil::SetActive(FrameMember, true);
        PlayFirstResponAnim();
        _SetMemberRespondInternal(0, InPlayerUID, InSelectIndex);
   }
   
   //其他队友回应
   private void _SetOtherMemberRespond(int32 MemberIndex, int64 InPlayerUID, int32 InSelectIndex)
   {
        ViewUtil::SetActive(FrameDecoDot, true);
        ViewUtil::SetActive(FrameMember, true);
        _SetMemberRespondInternal(MemberIndex, InPlayerUID, InSelectIndex);
   }

   //设置成员回应颜色
   private void _SetMemberRespondInternal(int32 MemberIndex, int64 InPlayerUID, int32 InSelectIndex)
   {
        if(!ImgMemberArr.IsValidIndex(MemberIndex))
        {
            return;
        }

        ViewUtil::SetActive(ImgMemberArr[MemberIndex], true);

        //队友同意或拒绝
        FName UIResID = InSelectIndex == 0 ? FName("T_TeamMarkYes") : FName("T_TeamMarkNo");
        WidgetFunc::SetImageBrushByUIResID(ImgMemberArr[MemberIndex], UIResID);
        //队友颜色
        ALyraPlayerState LPlayerState = MarkUtil::GetPlayerStateByPlayerUID(InPlayerUID);
        if(!IsValid(LPlayerState)) return;
        FLinearColor PlayerColor = LPlayerState.GetPlayerNameColor();
        ImgMemberArr[MemberIndex].SetColorAndOpacity(PlayerColor);
   }
    
   //设置队员响应状态 
   void SetMemberRespond(int64 OwnedMarkPlayerUID, int64 RespondPlayerUID, int32 InSelectIndex) override
   {
        Super::SetMemberRespond(OwnedMarkPlayerUID, RespondPlayerUID, InSelectIndex);
    
        int64 OwnerPlayerUID = GetPlayerMarkData().PlayerUID;
        if(!Index2PlayerUIDDic.Contains(RespondPlayerUID))
        {
            int32 TmpIndex = Index2PlayerUIDDic.Num();
            Index2PlayerUIDDic.Add(RespondPlayerUID, TmpIndex);
        }

        int32 Index = Index2PlayerUIDDic.Num() - 1;
        
        Log(f"UItemMarkTips SetMemberRespond OwnerPlayerUID:{OwnerPlayerUID} RespondPlayerUID:{RespondPlayerUID} Index:{Index}");

        //只执行一次
        if(Index == 0) _SetFirstMemberRespond(RespondPlayerUID, InSelectIndex);

        //
        if(Index > 0) 
        {
            _SetOtherMemberRespond(Index2PlayerUIDDic[RespondPlayerUID], RespondPlayerUID, InSelectIndex);
        }
   }
//# endregion 队员响应

}