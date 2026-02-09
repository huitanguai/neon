class UBagSettlementPanel : UWndBase
{
    private UCommonTextBlock TxtRevenueQuantity;//个人对局总价值
    private UCommonTextBlock TxtValueQuantity;//个人背包价值
    private UCommonTextBlock TxtCommonValue;//个人分赃收益
    private UCommonTextBlock TxtTeamValueQuantity;//团队总收益
    private ULoopAutoSizeScrollBox LoopScroll_PersonalList;//个人背包数据
    private UButton BtnNextStep;
    private UWidgetAnimation AnimStart;
    private UCanvasPanel ContentPanel;
    private USizeBox SBox_Goods;
    private int64 LocalPlayerUID = 0;

    TArray<UBagSettlementItem> SharedItemArr;//团队共享背包数据
    const int32 MaxPlayerNum = 4;
    TArray<uint32> ActionEventBindingList;
    TArray<UBackpackItemEntry> PersonItemList;//个人背包临时数据
    float32 DelayNextTime = 5.0; //TODO 根据动画时间调整 

    UFUNCTION(BlueprintOverride)
    void OnCreated()
    {
       TxtRevenueQuantity = Cast<UCommonTextBlock>(UMGWidget.FindChildWidget(n"TxtRevenueQuantity"));
       TxtValueQuantity = Cast<UCommonTextBlock>(UMGWidget.FindChildWidget(n"TxtValueQuantity"));
       TxtCommonValue = Cast<UCommonTextBlock>(UMGWidget.FindChildWidget(n"TxtCommonValue"));
       TxtTeamValueQuantity = Cast<UCommonTextBlock>(UMGWidget.FindChildWidget(n"TxtTeamValueQuantity"));
       LoopScroll_PersonalList = Cast<ULoopAutoSizeScrollBox>(UMGWidget.FindChildWidget(n"LoopScroll_PersonalList"));
       BtnNextStep = Cast<UButton>(UMGWidget.FindChildWidget(n"BtnNextStep"));
       ContentPanel = Cast<UCanvasPanel>(UMGWidget.FindChildWidget(n"ContentPanel"));
       SBox_Goods = Cast<USizeBox>(UMGWidget.FindChildWidget(n"SBox_Goods"));

       for(int32 i = 0; i < MaxPlayerNum; i++)
        {
            UBagSettlementItem WBPMember = Cast<UBagSettlementItem>(UMGWidget.FindChildWidget(FName(f"WBPSettlement_0{i+1}")));
            if(WBPMember !=nullptr)
            {
                SharedItemArr.Add(WBPMember);
            }
        }

        AnimStart = UMGWidget.GetAnimationByName(n"AnimStart");

        UMGWidget.bIsFocusable = false;

        System::SetTimerByName(this, n"DelayRegisterEvent", DelayNextTime, false);
    }

    UFUNCTION(BlueprintOverride)
    void OnShow()
    {
        LoopScroll_PersonalList.OnRefreshItemByStep.AddUFunction(this, n"UpdatePersonBagItem");

        ContentPanel.SetRenderOpacity(1.f);
        PlayUIAnimation(n"AnimStart", 1, EUMGSequencePlayMode::Forward, 0, 5.f);

        LocalPlayerUID = BagUtil::GetMyPlayerUID();
        
        _SetPersonGetValue();
        _SetPersonBagValue();
        _SetPersonSharedValue();
        _SetTeamSharedValue();
        _SetItemCount();
        _SetSharedList();
    }

    UFUNCTION(BlueprintOverride)
    void OnHide()
    {
        ViewUtil::UnbindBtnClick(BtnNextStep, this, n"OnBtnNextStepClick");
        LoopScroll_PersonalList.OnRefreshItemByStep.Unbind(this, n"UpdatePersonBagItem");
        PlayUIAnimation(n"AnimOut", 1, EUMGSequencePlayMode::Reverse, 5.f);
    }

    UFUNCTION()
    void DelayRegisterEvent()
    {
        RegisterUIInputActionByTag(GameplayTags::UI_Action_SPACE);
        ViewUtil::BindBtnClick(BtnNextStep, this, n"OnBtnNextStepClick");
    }

    //选择排序
    void BagItemselectSort(TArray<UBackpackItemEntry> & ItemEntryList)
    {
        int32 size = ItemEntryList.Num();
        for(int32 i = 0; i < size - 1; ++i)
        {
            int32 MaxIndex = i;
            for(int32 j = i + 1; j < size; ++j)
            {
                if(ItemEntryList[MaxIndex].GetEntryItemSellPrice() < ItemEntryList[j].GetEntryItemSellPrice())
                {
                    MaxIndex = j;
                }
            }

            if( MaxIndex != i)
            {
                ItemEntryList.Swap(MaxIndex, i);
            }
        }
    }

    //个人总收益
    private void _SetPersonGetValue()
    {
        int32 Value = BagUtil::GetCurRoundTotalValue(LocalPlayerUID, EGameOverReson::WIN);
        TxtRevenueQuantity.SetText(StringUtil::FormatInt(Value));
    }
    //个人背包收益
    private void _SetPersonBagValue()
    {
        int32 Value = BagUtil::GetPersonalBagBringOutValue(LocalPlayerUID, EGameOverReson::WIN);
        TxtValueQuantity.SetText(StringUtil::FormatInt(Value));
    }
    //个人分赃收益
    private void _SetPersonSharedValue()
    {
        int32 Value = BagUtil::GetSharedBagPersonValue(LocalPlayerUID, EGameOverReson::WIN);
        TxtCommonValue.SetText(StringUtil::FormatInt(Value));
    }
    //团队总收益
    private void _SetTeamSharedValue()
    {
        int32 Value = BagUtil::GetBagTotalValue(EItemSourceType::Type_SharedBag);
        TxtTeamValueQuantity.SetText(StringUtil::FormatInt(Value));
    }

    private void _SetItemCount()
    {
        UBackpackComponent BackpackComponent = BagUtil::GetBackpackComponentByPlayerUID(LocalPlayerUID);
        if(BackpackComponent != nullptr)
        {
            BackpackComponent.Bags[EItemSourceType::Type_Bag].BagMap.GetValues(PersonItemList);
            BagItemselectSort(PersonItemList);
            LoopScroll_PersonalList.SetItemCount(PersonItemList.Num());

            bool bShowPersonList = PersonItemList.Num() > 0;
            ViewUtil::SetActive(SBox_Goods, bShowPersonList);
        }
    }

    private void _SetSharedList()
    {
       TArray<ALyraPlayerState> LPSArr = BagUtil::GetAllSortLyraPlayerState();
        for(int32 i = 0; i < MaxPlayerNum; i++)
        {
            //是否主动退出
            if(LPSArr.IsValidIndex(i) && !LPSArr[i].IsQuitMatchOnServer())
            {
                ViewUtil::SetActive(SharedItemArr[i], true);
                SharedItemArr[i].SetData(i, LPSArr[i].GetPlayerUID());
            }
            else
            {
                ViewUtil::SetActive(SharedItemArr[i], false);
                SharedItemArr[i].SetData(i, 0);
            }
        } 
    }

    UFUNCTION()
    void UpdatePersonBagItem(UWidget Item, int32 Index)
    {
        UBagItem BagItem = Cast<UBagItem>(Item);
        if(BagItem != nullptr)
        {
            if(PersonItemList.IsValidIndex(Index))
            {
                int32 ItemID = PersonItemList[Index].GetItemID();
                Log(f"UBagSettlementPanel UpdatePersonBagItem PlayerUID:{LocalPlayerUID} ItemId:{ItemID}");
                BagItem.SetData(PersonItemList[Index], Index, -1, EItemFromtype::TYPE_BAG,0,0);
            }
            else
            {
                Log(f"UBagSettlementPanel UpdatePersonBagItem PlayerUID:{LocalPlayerUID} Index:{Index} Is Empty!");
                BagItem.SetData(nullptr, Index, -1, EItemFromtype::TYPE_BAG, 0,0);
            }
        }
    }

    UFUNCTION()
    void OnBtnNextStepClick()
    {
        Log("UBagSettlementPanel OnBtnNextStepClick");
        Hide();
        ViewUtil::ShowWnd(GameMainWndName::Task_FinishCountUI);
    }

    UFUNCTION(BlueprintOverride)
    void OnReceiveInputActionWithTag(FGameplayTag InputTag)
    {
        Log(f"{this} OnReceiveInputAction, Tag:{InputTag.ToString()}");
        if(InputTag == GameplayTags::UI_Action_SPACE)
        {
            OnBtnNextStepClick();
        }    
    }
}