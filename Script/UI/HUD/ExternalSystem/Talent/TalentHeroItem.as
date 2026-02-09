
class UTalentHeroItem : UUserWidget
{

    UPROPERTY(BindWidget)
    private UPanelWidget FrameLock01;

    UPROPERTY(BindWidget)
    private UPanelWidget FrameLock02;

    UPROPERTY(BindWidget)
    private UImage ImgIconSkill01;

    UPROPERTY(BindWidget)
    private UImage ImgIconSkill02;

    UPROPERTY(BindWidget)
    private UButton BtnSkill01;

    UPROPERTY(BindWidget)
    private UButton BtnSkill02;

    private FTableCfg_Talent Talent1;

    private FTableCfg_Talent Talent2;

    private UTalentDataSystem TalentDataSys = nullptr;

    UFUNCTION(BlueprintOverride)
    void Construct()
    {
        if (BtnSkill01.IsValid_())
        {
            BtnSkill01.OnClicked.AddUFunction(this, n"OnSkill01BtnClicked");
            BtnSkill01.OnHovered.AddUFunction(this, n"OnBtnSkill01Hovered");
            BtnSkill01.OnUnhovered.AddUFunction(this, n"OnBtnSkill01UnHovered");
        }
        if (BtnSkill02.IsValid_())
        {
            BtnSkill02.OnClicked.AddUFunction(this, n"OnSkill02BtnClicked");
            BtnSkill02.OnHovered.AddUFunction(this, n"OnBtnSkill02Hovered");
            BtnSkill02.OnUnhovered.AddUFunction(this, n"OnBtnSkill02UnHovered");
        }
        TalentDataSys = UNeonClientSysMgr::Get().TalentDataSys;
    }

    UFUNCTION()
    void OnBtnSkill01Hovered()
    {
        FUnlockItemHoverTipsFrameData HoverTipData;
        bool bHasUnlockData = false;
        if (!bHasUnlockData)
        {
            HoverTipData.CustomTitle = FText::FromString(Talent1.TalentName);
            HoverTipData.CustomDesc = Talent1.TalentDesc;
            FItemUnlockDetailsData ItemDetail;
            FText Text;
            FTalentInfo TalentInfo;
            ItemDetail.DetailsType = EItemUnlockDetailsType::None;
            TalentDataSys.TalentId2TalentInfo.Find(Talent1.TalentId, TalentInfo);
            if (TalentInfo.TalentLevel < Talent1.UseItem.Num())
            {
                ItemDetail.DetailsType = EItemUnlockDetailsType::Currency;
                for (auto& UseItem : Talent1.UseItem[TalentInfo.TalentLevel].Items)
                {
                    FTableCfg_Item ItemCfg = FTableCfg_Item();
                    Neon::GetFItemConfigByItemID( UseItem.PropID, ItemCfg);

                    FText PropNumberText = FText::AsNumber(UseItem.PropNumber, FNumberFormattingOptions());
                    FText NameText = ItemCfg.Name; 
                    if (Text.IsEmpty())
                    {
                        Text = FText::Format(FText::FromString("{0}X{1}"), NameText, PropNumberText);
                    }
                    else
                    {
                        FText PropData = FText::Format(FText::FromString("{0}X{1}"), NameText, PropNumberText);
                        Text = FText::Format(FText::FromString("{0}/{1}"), Text, PropData); 
                    }
                }

            }
            ItemDetail.DetailsTitle  = Text;
            HoverTipData.ItemUnlockDetailsArr.Add(ItemDetail);
        }

        ClientGameUitls::ShowCommonHoverTipsFrame(HoverTipData);
    }


    UFUNCTION()
    void OnBtnSkill01UnHovered()
    {
        ClientGameUitls::HideCommonHoverTipsFrame();
    }

    UFUNCTION()
    void OnBtnSkill02Hovered()
    {
        FUnlockItemHoverTipsFrameData HoverTipData;
        bool bHasUnlockData = false;
        
        if (!bHasUnlockData)
        {
            HoverTipData.CustomTitle = FText::FromString(Talent2.TalentName);
            HoverTipData.CustomDesc = Talent2.TalentDesc;
            FItemUnlockDetailsData ItemDetail;
            FText Text;
            FTalentInfo TalentInfo;
            ItemDetail.DetailsType = EItemUnlockDetailsType::None;
            TalentDataSys.TalentId2TalentInfo.Find(Talent2.TalentId, TalentInfo);
            if (TalentInfo.TalentLevel < Talent1.UseItem.Num())
            {
                ItemDetail.DetailsType = EItemUnlockDetailsType::Currency;
                for (auto& UseItem : Talent2.UseItem[TalentInfo.TalentLevel].Items)
                {
                    
                    FTableCfg_Item ItemCfg = FTableCfg_Item();
                    Neon::GetFItemConfigByItemID( UseItem.PropID, ItemCfg);

                    FText PropNumberText = FText::AsNumber(UseItem.PropNumber, FNumberFormattingOptions());
                    FText NameText = ItemCfg.Name; 
                    if (Text.IsEmpty())
                    {
                        Text = FText::Format(FText::FromString("{0}X{1}"), NameText, PropNumberText);
                    }
                    else
                    {
                        FText PropData = FText::Format(FText::FromString("{0}X{1}"), NameText, PropNumberText);
                        Text = FText::Format(FText::FromString("{0}/{1}"), Text, PropData); 
                    }
                }
            }
            ItemDetail.DetailsTitle  = Text;
            HoverTipData.ItemUnlockDetailsArr.Add(ItemDetail);
        }
        ClientGameUitls::ShowCommonHoverTipsFrame(HoverTipData);
    }

    UFUNCTION()
    void OnBtnSkill02UnHovered()
    {
        ClientGameUitls::HideCommonHoverTipsFrame();
    }

    UFUNCTION(BlueprintOverride)
    void Destruct()
    {
        ClientGameUitls::HideCommonHoverTipsFrame();
    }

    UFUNCTION()
    void OnSkill01BtnClicked()
    {
        FTalentInfo TalentInfo;
        TalentDataSys.TalentId2TalentInfo.Find(Talent1.TalentId, TalentInfo);
        if (TalentInfo.TalentState >= 1)
        {
            ViewUtil::ShowWndBack(GameMainWndName::TalentPopup, FOnFinishAsyncCreateAndShowGameMainWnd(this, n"OnFinishCreateTalentUnlockPopup"));
        }
    }

    UFUNCTION()
    void OnFinishCreateTalentUnlockPopup(UWndBase ConfirmWnd)
    {
        auto Popup = Cast<UTalentPopup>(ConfirmWnd);
        if (!IsValid(Popup)) return;

        FTalentPopupData PopupData;
        //PopupData.Currency = ""; // 占位
        PopupData.TitleText = FText::FromString(Talent1.TalentName);//NeonL10N::GetCodeText("TalentPopup");
        PopupData.TxtInfo =  Talent1.TalentDesc;
        PopupData.BtnEnterText = NeonL10N::GetCodeText("Common_Confirm");
        PopupData.BtnCancelText = NeonL10N::GetCodeText("Common_Back");

        Popup.SetData(PopupData, Talent1);
        //Popup.OnEnter.AddUFunction(this, n"OnConfirmUnlockSkill");
    }

    UFUNCTION()
    void OnSkill02BtnClicked()
    {
        FTalentInfo TalentInfo;
        TalentDataSys.TalentId2TalentInfo.Find(Talent1.TalentId, TalentInfo);
        if (TalentInfo.TalentState >= 1)
        {
            ViewUtil::ShowWndBack(GameMainWndName::TalentPopup, FOnFinishAsyncCreateAndShowGameMainWnd(this, n"OnFinishCreateTalentUnlockPopup2"));
        }
    }
    
    UFUNCTION()
    void OnFinishCreateTalentUnlockPopup2(UWndBase ConfirmWnd)
    {
        auto Popup = Cast<UTalentPopup>(ConfirmWnd);
        if (!IsValid(Popup)) return;

        FTalentPopupData PopupData;
        PopupData.TitleText = FText::FromString(Talent2.TalentName);//NeonL10N::GetCodeText("TalentPopup");
        PopupData.TxtInfo =  Talent2.TalentDesc;
        PopupData.BtnEnterText = NeonL10N::GetCodeText("Common_Confirm");
        PopupData.BtnCancelText = NeonL10N::GetCodeText("Common_Back");
        Popup.SetData(PopupData, Talent2);
    }

    void SetData(const FTableCfg_Talent& InTalent1, const FTableCfg_Talent& InTalent2)
    {
        Talent1 = InTalent1;
        Talent2 = InTalent2;
        if(ImgIconSkill01 != nullptr)
        {
            WidgetFunc::SetImageBrushByUIResID(ImgIconSkill01, InTalent1.TalentIcon, true);
        }
        if(ImgIconSkill02 != nullptr)
        {
            WidgetFunc::SetImageBrushByUIResID(ImgIconSkill02, InTalent2.TalentIcon, true);
        }
    }
    
    void SetState(bool Talent1State,bool Talent2State)
    {
        if(FrameLock01 != nullptr)
        {
            FrameLock01.SetVisibility(Talent1State ? ESlateVisibility::Collapsed : ESlateVisibility::Visible);
        }
        if(FrameLock02 != nullptr)
        {
            FrameLock02.SetVisibility(Talent2State ? ESlateVisibility::Collapsed : ESlateVisibility::Visible);
        }
    }
}