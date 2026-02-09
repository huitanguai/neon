struct FTalentPopupData
{
    //FString Currency;
    int32 Value;

    FText TitleText;
    FText TxtInfo;

    FText BtnEnterText;
    FText BtnCancelText;
};


class UTalentPopup : UWndBase//UCommonVerifyPopup
{
    private UCommonTextBlock TxtName;
    private UCommonTextBlock TxtInfo;

    private UCommonBackBtn BtnCancel;
    private UCommonBackBtn BtnConfirm;

    private ULoopScrollBox ListUnlock;
    
    private FTableCfg_Talent Talent;

    private UCommonTextBlock TxtValue;

    private UTalentDataSystem TalentDataSys = nullptr;
    private UNeonDepotDataSubsystem NeonDepotSys = nullptr;

    private UCanvasPanel FramePay;

    UFUNCTION(BlueprintOverride)
    void OnCreated()
    {
        TxtName = Cast<UCommonTextBlock>(UMGWidget.FindChildWidget(n"TxtName"));
        TxtInfo = Cast<UCommonTextBlock>(UMGWidget.FindChildWidget(n"TxtInfo"));

        BtnCancel = Cast<UCommonBackBtn>(UMGWidget.FindChildWidget(n"BtnCancel"));
        BtnConfirm = Cast<UCommonBackBtn>(UMGWidget.FindChildWidget(n"BtnConfirm"));
        ListUnlock = Cast<ULoopScrollBox>(UMGWidget.FindChildWidget(n"ListUnlock"));
        TxtValue = Cast<UCommonTextBlock>(UMGWidget.FindChildWidget(n"TxtValue"));
        FramePay = Cast<UCanvasPanel>(UMGWidget.FindChildWidget(n"FramePay"));

        ViewUtil::BindBtnClick(BtnCancel, this, n"OnBtnBackClicked");
        ViewUtil::BindBtnClick(BtnConfirm, this, n"OnBtnConfirmClicked");
    }

    UFUNCTION(BlueprintOverride)
    void OnShow()
    {
        ViewUtil::BindLoopScrollBox(ListUnlock, this, n"OnListUnlockInfoRefreshItemByStep");
        TalentDataSys = UNeonClientSysMgr::Get().TalentDataSys;
        NeonDepotSys = UNeonClientSysMgr::Get().NeonDepotSys;
    }

    UFUNCTION(BlueprintOverride)
    void OnHide()
    {
        ViewUtil::UnbindLoopScrollBox(ListUnlock, this, n"OnListUnlockInfoRefreshItemByStep");
    }

    UFUNCTION()
    private void UpdateListUnlock()
    {
        if (ListUnlock != nullptr)
        {
            ListUnlock.SetItemCount(Talent.UnlockCondition.Num());
            if (Talent.UnlockCondition.Num() == 1)
            {
                if (Talent.UnlockCondition[0] == 0)
                {
                    ListUnlock.SetItemCount(0);
                }
            }
            ListUnlock.RefreshAllItems();
        }
    }

    UFUNCTION()
    private void OnListUnlockInfoRefreshItemByStep(UWidget Item, int32 Index)
    {
        UTalentUnlockItem TabItem = Cast<UTalentUnlockItem>(Item);
        if (!IsValid(TabItem))
        {
            return;
        }

     	for (auto& UnlockCondition : Talent.UnlockCondition)
        {
            auto Data = TalentDataSys.GetConditionIdByConditionDetailTableCfg(UnlockCondition);
            TabItem.SetData(Data);
        }
    }
    
    UFUNCTION()
    void OnBtnBackClicked()
    {
        Hide();
        ViewUtil::ShowWnd(GameMainWndName::Talent);
    }

    UFUNCTION()
    void OnBtnConfirmClicked()
    {
        Hide();
        ViewUtil::ShowWnd(GameMainWndName::Talent);
                FTalentInfo TalentInfo;
        TalentDataSys.TalentId2TalentInfo.Find(Talent.TalentId, TalentInfo);
        if (TalentInfo.TalentLevel <Talent.TelentMaxLv)
        {
            TalentDataSys.RequestUpgradeTalentFromServer(Talent.TalentId);
        }
        else
        {
            FText ActivationFailedText = NeonL10N::GetCodeText("TalentLevelMax");
            ClientGameUitls::ShowCommonTips(ActivationFailedText);
        } 
    }

    void SetData(const FTalentPopupData& InData,const FTableCfg_Talent& InTalent)
    {
        Talent = InTalent;
        TxtName.SetText(InData.TitleText);
        TxtInfo.SetText(InData.TxtInfo);
        BtnCancel.SetName(InData.BtnCancelText);
        BtnConfirm.SetName(InData.BtnEnterText);

        FText Text;
        FTalentInfo TalentInfo;
        TalentDataSys.TalentId2TalentInfo.Find(Talent.TalentId, TalentInfo);
        if (TalentInfo.TalentLevel < Talent.UseItem.Num())
        {
            for (auto& UseItem : Talent.UseItem[TalentInfo.TalentLevel].Items)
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
            auto WarningColor = DTConfigUtil::GetLinearColorByName(n"WarningColor");
            auto Blue = DTConfigUtil::GetLinearColorByName(n"Quality_Blue");  
  
            TxtValue.SetColorAndOpacity(TalentInfo.EnoughItemUpgrade == 1 ? Blue : WarningColor);
            FramePay.SetVisibility(ESlateVisibility::SelfHitTestInvisible);
        }
        else
        {
            FramePay.SetVisibility(ESlateVisibility::Collapsed);
        }
       
        TxtValue.SetText(Text);
        UpdateListUnlock();
    }
}