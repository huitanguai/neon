struct FTaxRateData
{
    int32 ReachValue;
    float32 TaxRate;
    FTaxRateData(int32 InReachValue, float32 InTaxRate)
    {
        ReachValue = InReachValue;
        TaxRate = InTaxRate;
    } 
}

class UBagSharedDetailsPanel : UWndBase
{
    //UI层
    private UCommonTextBlock TxtTitle;
    private UProgressBar BarValue;//集体价值进度
    private UCommonTextBlock TxtValue;//集体价值数量
    private UUMGExtUserWidget BtnBack;
    private UUMGExtUserWidget BtnClose;
    private UButton BtnBack01;//返回
    private UButton BtnClose01;//关闭

    //数据层
    TArray<FGameplayMessageListenerHandle> HandleList;
    TArray<UBagShareDetailsItem> SharedItemArr;//背包实例
    TArray<UBagShareDetailsTaxItem> TaxLabelArr;//税率
    TArray<FTaxRateData> TaxRateDataArr;

    const int32 MaxPlayerNum = 4;
    const int32 MaxTaxRateNum = 3;

    UFUNCTION(BlueprintOverride)
    private void OnCreated()
    {
        TxtTitle = Cast<UCommonTextBlock>(UMGWidget.FindChildWidget(n"TxtTitle"));
        BarValue = Cast<UProgressBar>(UMGWidget.FindChildWidget(n"BarValue"));
        TxtValue = Cast<UCommonTextBlock>(UMGWidget.FindChildWidget(n"TxtValue"));

        for(int32 i = 0; i < MaxPlayerNum; i++)
        {
            UBagShareDetailsItem WBPMember = Cast<UBagShareDetailsItem>(UMGWidget.FindChildWidget(FName(f"WBPMember0{i+1}")));
            if(WBPMember !=nullptr)
            {
                SharedItemArr.Add(WBPMember);
            }
        }
       
        for(int32 i = 0; i< MaxTaxRateNum; i++)
        {
            UBagShareDetailsTaxItem TaxLabel = Cast<UBagShareDetailsTaxItem>(UMGWidget.FindChildWidget(FName(f"WBPTaxationLabel0{i+1}")));
            if(TaxLabel !=nullptr)
            {
                TaxLabelArr.Add(TaxLabel);
            }
        }

        BtnBack01 = Cast<UButton>(UMGWidget.FindChildWidget(n"BtnBack01"));
        BtnClose01 = Cast<UButton>(UMGWidget.FindChildWidget(n"BtnClose01"));

        // Cast<UButton>(BtnBack.FindChildWidget(n"BtnOperate")).OnClicked.AddUFunction(this, n"OnBtnBack");
        // Cast<UButton>(BtnClose.FindChildWidget(n"BtnOperate")).OnClicked.AddUFunction(this, n"OnBtnClose");
    }

    UFUNCTION(BlueprintOverride)
    void OnShow()
    {
        FGameplayMessageListenerHandle Handle1 = UGameplayMessageSubsystem::Get().RegisterListener(GameplayTags::MessageTag_Backpack_ItemChanged,this,n"OnItemChanged",FBackpackItemChangeMessage());
        HandleList.Add(Handle1);

        FTaxRateData ItemData1(20000, -1.f);
        TaxRateDataArr.Add(ItemData1);
        FTaxRateData ItemData2(40000, -2.f);
        TaxRateDataArr.Add(ItemData2);
        FTaxRateData ItemData3(60000, -3.f);
        TaxRateDataArr.Add(ItemData3);

        BtnBack01.OnClicked.AddUFunction(this, n"OnBtnBack");
        BtnClose01.OnClicked.AddUFunction(this, n"OnBtnClose");

        _SetTxtTitle();
        _SetSharedValue();
        _SetSharedData();
        _SetTaxLableData();
        _SetBarValue();

        UMGWidget.ActivateWidget();

         const UNeonItemGlobalGameSetting ItemGlobalGameSetting = UNeonItemGlobalGameSetting.GetDefaultObject();
        if(nullptr == ItemGlobalGameSetting)
        {
            Log(f"UBagSharedDetailsPanel::ActiveBoxContainInteractingAbility ItemGlobalGameSetting Is Null!!!!");
            return;
        }
        Neon::TryActiveInteract(Gameplay::GetPlayerCharacter(0), ItemGlobalGameSetting.TriggerTag_Interacting_Base, EInteractType::None, -1, -1, 0);
    }

    UFUNCTION(BlueprintOverride)
    void OnHide()
    {
        UGameplayMessageSubsystem GPMSubSystem = UGameplayMessageSubsystem::Get();
        if(IsValid(GPMSubSystem))
        {
            for(auto KeyValue : HandleList)
            {
                UGameplayMessageSubsystem::Get().UnregisterListener(KeyValue);
            }
        }
        HandleList.Empty();

        BtnBack01.OnClicked.Unbind(this, n"OnBtnBack");
        BtnClose01.OnClicked.Unbind(this, n"OnBtnClose");

        const UNeonItemGlobalGameSetting ItemGlobalGameSetting = UNeonItemGlobalGameSetting.GetDefaultObject();
        if(nullptr == ItemGlobalGameSetting)
        {
            Log(f"UBagSharedDetailsPanel::CancelBoxContainInteractingAbility ItemGlobalGameSetting Is Null!!!!");
            return;
        }
        Neon::CancelAbilitiesByWithTag(Gameplay::GetPlayerCharacter(0), ItemGlobalGameSetting.Ability_Interacting_Base);
    }

    private void _SetTxtTitle()
    {
        FText TxtStr = NeonL10N::GetCodeText("TeamSharedBag");
        TxtTitle.SetText(TxtStr);
    }

    private void _SetSharedValue()
    {
        FText SharedValueTxt = StringUtil::FormatInt(BagUtil::GetBagTotalValue(EItemSourceType::Type_SharedBag));
        FText TotalSharedValue = StringUtil::FormatInt(6000);
        FText TxtStr = FText::FromString(f"{SharedValueTxt}/{TotalSharedValue}" );
        TxtValue.SetText(TxtStr);
    }

    private void _SetSharedData()
    {
        TArray<ALyraPlayerState> LPSArr = BagUtil::GetAllSortLyraPlayerState();
        for(int32 i = 0; i < MaxPlayerNum; i++)
        {
            if(LPSArr.IsValidIndex(i))
            {
                SharedItemArr[i].SetData(i, LPSArr[i].GetPlayerUID());
            }
            else
            {
                SharedItemArr[i].SetData(i, 0);
            }
        }
    }

    private void _SetTaxLableData()
    {
        int32 CurTotaValue = BagUtil::GetBagTotalValue(EItemSourceType::Type_SharedBag);
        for(int32 i = 0; i < MaxTaxRateNum; i++)
        {
           bool bHasReach = CurTotaValue > TaxRateDataArr[i].ReachValue;
           TaxLabelArr[i].SetData(bHasReach, TaxRateDataArr[i].TaxRate);
        }
    }

    private void _SetBarValue()
    {
        int32 CurTotalValue = BagUtil::GetBagTotalValue(EItemSourceType::Type_SharedBag);
        float MaxTotalValue = 6000;
        float Rate = CurTotalValue / MaxTotalValue;
        if(Rate > 1.f)
        {
            Rate = 1.f;
        }
        BarValue.SetPercent(Rate);
    }
    //背包数据变化
    UFUNCTION()
    void OnItemChanged(FGameplayTag GameTag, FBackpackItemChangeMessage ItemChangeMessage)
    {
        _SetSharedValue();
        _SetSharedData();
        _SetBarValue();
    }

    UFUNCTION()
    void OnBtnBack()
    {
        Log(f"UBagSharedDetailsPanel OnBtnBack");
        OnBtnClose();
        BagUtil::OpenBag();
    }

    UFUNCTION()
    void OnBtnClose()
    {
        Log("UBagSharedDetailsPanel OnBtnClose");
        if(ViewUtil::IsShowWnd(GameMainWndName::BagSharedDetailsPanel))
        {
            ViewUtil::HideWnd(GameMainWndName::BagSharedDetailsPanel);
        }
    }

}