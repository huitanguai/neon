UCLASS()
class UHallTaskDetailTip:UWndBase
{

    ULoopScrollBox LoopScrollBox;
    UCommonTextBlock TxtTitle;
    UCommonTextBlock TxtInfo;
    UCanvasPanel ContentPanel;

    UTaskData TaskData;

    TArray<FGameplayMessageListenerHandle> HandleList;

    TArray<UBackpackItemEntry> AwardList;

    UFUNCTION(BlueprintOverride)
    protected void OnCreated()
    {
        LoopScrollBox = Cast<ULoopScrollBox>(UMGWidget.FindChildWidget(n"ListRewards"));
        TxtTitle = Cast<UCommonTextBlock>(UMGWidget.FindChildWidget(n"TxtTitle"));
        TxtInfo = Cast<UCommonTextBlock>(UMGWidget.FindChildWidget(n"TxtInfo"));
        ContentPanel = Cast<UCanvasPanel>(UMGWidget.FindChildWidget(n"ContentPanel"));
    }

    UFUNCTION(BlueprintOverride)
    void OnShow()
    {
        InitEvent();
        LoopScrollBox.OnRefreshItemByStep.AddUFunction(this, FName("Updatetem"));
        LoopScrollBox.bDelayLoad = false;
        auto ThisWndData = Cast<UHallTaskDetailTipWndData>(WndData);
        if(ThisWndData != nullptr)
        {
            SetData(ThisWndData.TaskData);
        }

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

        LoopScrollBox.SetItemCount(0);
        LoopScrollBox.OnRefreshItemByStep.Unbind(this, FName("Updatetem"));
        
    }

    UFUNCTION(BlueprintOverride)
    void OnPreDestroy()
    {
        
    }

    void InitEvent()
    {
        

    }

    void SetData(UTaskData M_TaskData)
    {
        TaskData = M_TaskData;
        TxtTitle.SetText(TaskData.GetTaskName());
        TxtInfo.SetText(TaskData.GetTaskDesc());
        
        AwardList.Empty();
        TArray<FHallTaskRewardItem> HallTaskAwardList = TaskData.GetHallTaskAwardItem();

        for(auto Value : HallTaskAwardList)
        {
            UBackpackItemEntry ItemEntry = NewObject(this,UBackpackItemEntry);
            ItemEntry.SetItemID(Value.CfgID);
            ItemEntry.SetItemNum(Value.Count);
            AwardList.Add(ItemEntry);
        }

        LoopScrollBox.SetItemCount(AwardList.Num());

    }

    UFUNCTION()
    void Updatetem(UWidget Widget, int32 Index)
    {
        UHallTaskAwardItem Item = Cast<UHallTaskAwardItem>(Widget);
        if(Item != nullptr)
        {
            Item.SetData(Index,AwardList[Index]);
        }
    }

    UFUNCTION()
    void CloseTip()
    {
        ViewUtil::HideWnd(n"HallTaskDetailTip");
    }

    void SetPosition(FVector2D NewPosition)
    {
         ViewUtil::SetPosition(ContentPanel,NewPosition);
    }

}

struct FHallTaskDetailTipData
{   
    UTaskData TaskData;
}

// UUserWidget Widget = WidgetBlueprint::CreateWidget(ItemClass, TaskUtil::GetPlayerController());
// UItemSlot Item = Cast<UItemSlot>(Widget);
// Item.SetData(ItemEntry);