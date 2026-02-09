// event void FRoleSkillButtonClicked(URoleSkillButton InBtn);

class URecordSubItem : UUserWidget
{
    // UPROPERTY(BindWidget)
    // private UButton BtnItem;

    // UPROPERTY(BindWidget)
    // UCommonActivatableWidgetSwitcher SwitcherBg;

    // UPROPERTY(BindWidget)
    // private UImage ImgIcon;

    // UPROPERTY(BindWidget)
    // private ULoopScrollBox ListLevel;;

    // private FTableCfg_Talent Talent;
    // private UTalentDataSystem TalentDataSys = nullptr;

    // UFUNCTION(BlueprintOverride)
    // void Construct()
    // {
    //     if (BtnItem.IsValid_())
    //     {
    //         BtnItem.OnClicked.AddUFunction(this, n"OnBtnItemClicked");
    //         BtnItem.OnHovered.AddUFunction(this,n"HandleButtonHovered");
    //         BtnItem.OnUnhovered.AddUFunction(this,n"HandleButtonUnhovered");
    //     }
    //     if (ListLevel.IsValid_())
    //     {
    //         ViewUtil::BindLoopScrollBox(ListLevel, this, n"UpdateListItem");
    //     } 
    //     TalentDataSys = UNeonClientSysMgr::Get().TalentDataSys;
    //     if (!IsValid(TalentDataSys))
	// 	{
	// 		Log("UNeonShopItemWidget::Construct TalentDataSys is null");
    //         return;
	// 	}

    //     if (IsValid(TalentDataSys))
    //     {
    //         TalentDataSys.UpgradeTalentDataEvent.AddUFunction(this, n"OnTalentDataChanged");
    //     }

    // }

    // UFUNCTION(BlueprintOverride)
    // void Destruct()
    // {
    //     if (BtnItem.IsValid_())
    //     {
    //         BtnItem.OnClicked.Unbind(this, n"OnBtnItemClicked");
    //         BtnItem.OnHovered.Unbind(this, n"HandleButtonHovered");
    //         BtnItem.OnUnhovered.Unbind(this, n"HandleButtonUnhovered");
    //     }
    //     if (ListLevel.IsValid_())
    //     {
    //         ViewUtil::UnbindLoopScrollBox(ListLevel, this, n"UpdateListItem");
    //     }
    //     if (IsValid(TalentDataSys))
    //     {
    //         TalentDataSys.UpgradeTalentDataEvent.Unbind(this, n"OnTalentDataChanged");
    //     }
    // }

    // UFUNCTION()
    // void OnTalentDataChanged()
    // {
    //     ListLevel.RefreshAllItems();
    // }

    // // 更新列表项
    // UFUNCTION()
    // void UpdateListItem(UWidget InItem, int32 InIndex)
    // {
    //     auto TalentLevel = Cast<UTalentLevel>(InItem);
    //     if(TalentLevel.IsValid_())
    //     {
            
    //         FTalentInfo TalentInfo;
	// 		if (TalentDataSys.TalentId2TalentInfo.Find(Talent.TalentId, TalentInfo))
    //         {
    //             if (InIndex < TalentInfo.TalentLevel)
    //             {
    //                 TalentLevel.SetState(1);
    //             }
    //             else
    //             {
    //                 TalentLevel.SetState(0);
    //             }
    //         }
    //     }
    // }

    // UFUNCTION()
    // void HandleButtonHovered()
    // {
    //     SwitcherBg.SetActiveWidgetIndex(1);

    //     FUnlockItemHoverTipsFrameData HoverTipData;
    //     bool bHasUnlockData = false;
    //     if (!bHasUnlockData)
    //     {
    //         HoverTipData.CustomTitle = FText::FromString(Talent.TalentName);
    //         HoverTipData.CustomDesc = Talent.TalentDesc;
    //         FTalentInfo TalentInfo;
    //         FText Text;
    //         FItemUnlockDetailsData ItemDetail;
    //         ItemDetail.DetailsType = EItemUnlockDetailsType::None;
	// 		if (TalentDataSys.TalentId2TalentInfo.Find(Talent.TalentId, TalentInfo) && TalentInfo.TalentLevel <Talent.UseItem.Num())
    //         {
    //             for (auto& UseItem : Talent.UseItem[TalentInfo.TalentLevel].Items)
    //             {
             
    //                 FTableCfg_Item ItemCfg = FTableCfg_Item(); 
    //                 Neon::GetFItemConfigByItemID( UseItem.PropID, ItemCfg);
    //                 //ItemDetail.DetailsType = ItemCfg.DetailType;// EItemUnlockDetailsType::Currency;
    //                 ItemDetail.DetailsType = EItemUnlockDetailsType::Currency;
    //                 FText PropNumberText = FText::AsNumber(UseItem.PropNumber, FNumberFormattingOptions());
    //                 FText NameText = ItemCfg.Name; 
    //                 if (Text.IsEmpty())
    //                 {
    //                     Text = FText::Format(FText::FromString("{0}X{1}"), NameText, PropNumberText);
    //                 }
    //                 else
    //                 {
    //                     FText PropData = FText::Format(FText::FromString("{0}X{1}"), NameText, PropNumberText);
    //                     Text = FText::Format(FText::FromString("{0}/{1}"), Text, PropData); 
    //                 }
    //             }
               
    //         }
    //         ItemDetail.DetailsTitle  = Text;
    //         HoverTipData.ItemUnlockDetailsArr.Add(ItemDetail);
    //         ClientGameUitls::ShowCommonHoverTipsFrame(HoverTipData);

    //     }
        
    // }

    // UFUNCTION()
    // void HandleButtonUnhovered()
    // {
    //     SwitcherBg.SetActiveWidgetIndex(0);
    //     ClientGameUitls::HideCommonHoverTipsFrame();
    // }

    // UFUNCTION()
    // private void OnBtnItemClicked()
    // {
    //     ViewUtil::ShowWndBack(GameMainWndName::TalentPopup, FOnFinishAsyncCreateAndShowGameMainWnd(this, n"OnFinishCreateTalentUnlockPopup"));
    // }


    // UFUNCTION()
    // void OnFinishCreateTalentUnlockPopup(UWndBase ConfirmWnd)
    // {
    //     auto Popup = Cast<UTalentPopup>(ConfirmWnd);
    //     if (!IsValid(Popup)) return;

    //     FTalentPopupData PopupData;
    //     //PopupData.Currency = ""; // 占位
    //     // PopupData.Value = DTConfigUtil::GetItemCfgByID(PendingUnlockSkillID).BaseCoinValue;
    //     PopupData.TitleText = FText::FromString(Talent.TalentName);//NeonL10N::GetCodeText("TalentPopup");
    //     PopupData.TxtInfo =  Talent.TalentDesc;
    //     PopupData.BtnEnterText = NeonL10N::GetCodeText("Common_Confirm");
    //     PopupData.BtnCancelText = NeonL10N::GetCodeText("Common_Back");

    //     Popup.SetData(PopupData, Talent);
    //     //Popup.OnEnter.AddUFunction(this, n"OnConfirmUnlockSkill");
    // }

    // void SetData(const FTableCfg_Talent& InTalent)
    // {
    //     if(ImgIcon != nullptr)
    //     {
    //         WidgetFunc::SetImageBrushByUIResID(ImgIcon, InTalent.TalentIcon, true);
    //     }
    //     ListLevel.SetItemCount(InTalent.TelentMaxLv);
    //     ListLevel.RefreshAllItems();
    //     Talent = InTalent;
    // }


    // UFUNCTION(BlueprintOverride)
    // void OnReceiveInputActionWithTag(FGameplayTag InputTag)
    // {
    //     if (InputTag == GameplayTags::InputTag_Interact_Device_F)
    //     {
    //         OnBtnItemClicked();
    //     }
    // }
}