class UGMTabBtn : UNeonCommonUserWidgetBase
{
    UPROPERTY(BindWidget)
    UButton tabBtn;

    UPROPERTY(BindWidget)
    URichTextBox tabName;

    UPROPERTY(BindWidget)
    UImage selectClip;

    UPROPERTY()
    int32 Index;
    UPROPERTY()
    int32 SelectIndex;
    UPROPERTY()
    FTabInfo PramData;

    FGameplayMessageListenerHandle EventSelectItemHandle;

    UFUNCTION(BlueprintOverride)
    void Construct()
    {
        tabBtn.OnClicked.AddUFunction(this, FName("SelectItem"));
        EventSelectItemHandle = UGameplayMessageSubsystem::Get().RegisterListener(GameplayTags::Event_GM_TabBtn_SelectItem, this, n"EventSelectItem", FEventSelectItemParam());
    }

    UFUNCTION(BlueprintOverride)
    void Destruct()
    {
        tabBtn.OnClicked.Unbind(this, FName("SelectItem"));
        UGameplayMessageSubsystem::Get().UnregisterListener(EventSelectItemHandle);
    }

    UFUNCTION()
    void SetData(int32 InIndex, int32 InSelectIndex, FTabInfo InTabInfo)
    {
        Index = InIndex;
        SelectIndex = InSelectIndex;
        PramData = InTabInfo;
        tabName.SetText(FText::FromString(PramData.TabName));
        ShowEventSelectItem();
    }

    UFUNCTION()
    void SelectItem()
    {
        FEventSelectItemParam Param;
        Param.InIndex = Index;
        UGameplayMessageSubsystem::Get().BroadcastMessage(GameplayTags::Event_GM_TabBtn_SelectItem, Param);
    }

    UFUNCTION()
    void EventSelectItem(FGameplayTag ActualTag, FEventSelectItemParam InParam)
    {
        SelectIndex = InParam.InIndex;
        ShowEventSelectItem();
    }

    UFUNCTION()
    void ShowEventSelectItem()
    {
        if(Index == SelectIndex)
            selectClip.SetVisibility(ESlateVisibility::SelfHitTestInvisible);
        else
            selectClip.SetVisibility(ESlateVisibility::Collapsed);
    }
}