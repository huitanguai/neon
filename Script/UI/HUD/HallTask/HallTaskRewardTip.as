struct FHallTaskRewardTipData
{   
    TArray<FHallTaskRewardItem> TaskRewardList;
}

UCLASS()
class UHallTaskRewardTip:UWndBase
{

    UButton BtnPack;

    ULoopScrollBox LoopScrollBox;

    UCanvasPanel ContentPanel;

    TArray<UBackpackItemEntry> AwardList;

    TArray<FGameplayMessageListenerHandle> HandleList;

    UFUNCTION(BlueprintOverride)
    protected void OnCreated()
    {
        BtnPack = Cast<UButton>(UMGWidget.FindChildWidget(n"BtnConfirm"));
        ContentPanel = Cast<UCanvasPanel>(UMGWidget.FindChildWidget(n"ContentPanel"));
        LoopScrollBox = Cast<ULoopScrollBox>(UMGWidget.FindChildWidget(n"ListRewards"));

    }

    UFUNCTION(BlueprintOverride)
    void OnShow()
    {
        InitEvent();
        auto ThisWndData = Cast<UHallTaskRewardTipWndData>(WndData);
        if(ThisWndData != nullptr)
        {
            SetData(ThisWndData.HoverTipData.TaskRewardList);
        }
         TaskUtil::BindKey(this,n"InputkeyFuc");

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
        BtnPack.OnClicked.Unbind(this,n"CloseTip");
        LoopScrollBox.SetItemCount(0);
        LoopScrollBox.OnRefreshItemByStep.Unbind(this, FName("Updatetem"));
        TaskUtil::UnBindKey(this,n"InputkeyFuc");
        
    }

     UFUNCTION()
    void InputkeyFuc(FKey InKey, EInputEvent InInputEvent)
    {
        if (InKey != EKeys::LeftMouseButton && InKey != EKeys::MouseX && InKey != EKeys::MouseY)
        {
            ViewUtil::HideWnd(n"HallTaskRewardTip");
        }
    }


    UFUNCTION()
    void Updatetem(UWidget Widget, int32 Index)
    {
        UAwardItem Item = Cast<UAwardItem>(Widget);
        if(Item != nullptr)
        {
            Item.SetData(AwardList[Index]);
        }
    }

    UFUNCTION(BlueprintOverride)
    void OnPreDestroy()
    {
        
    }

    void InitEvent()
    {
        LoopScrollBox.OnRefreshItemByStep.AddUFunction(this, FName("Updatetem"));
        LoopScrollBox.bDelayLoad = false;
        HandleList.Add(UGameplayMessageSubsystem::Get().RegisterListener(GameplayTags::Event_MouseEvent_MouseDown,this,n"OnEventMouseDown",FPointerEventParam()));
        BtnPack.OnClicked.AddUFunction(this,n"CloseTip");

    }


    UFUNCTION()
    void OnEventMouseDown(FGameplayTag GameTag, FPointerEventParam MouseInfo)
    {
        bool bInWidget = BagUtil::TouchInWidget(ContentPanel,MouseInfo.PointerEvent);
        if(!bInWidget)
        {
            ViewUtil::HideWnd(n"HallTaskRewardTip");
        }
    }

    void SetData(TArray<FHallTaskRewardItem> M_TaskRewardList)
    {
        AwardList.Empty();
        for(auto Value : M_TaskRewardList)
        {
            UBackpackItemEntry ItemEntry = NewObject(this,UBackpackItemEntry);
            ItemEntry.SetItemID(Value.CfgID);
            ItemEntry.SetItemNum(Value.Count);
            AwardList.Add(ItemEntry);
        }
        LoopScrollBox.SetItemCount(AwardList.Num());
    }

    UFUNCTION()
    void CloseTip()
    {
        ViewUtil::HideWnd(n"HallTaskRewardTip");
    }

}