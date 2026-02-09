class UGMSubTabBtn : UNeonCommonUserWidgetBase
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
    FSubTabInfo PramData;

    FGameplayMessageListenerHandle EventSelectItemHandle;

    UFUNCTION(BlueprintOverride)
    void Construct()
    {
        tabBtn.OnClicked.AddUFunction(this, FName("SelectItem"));
        EventSelectItemHandle = UGameplayMessageSubsystem::Get().RegisterListener( GameplayTags::Event_GM_SubTabBtn_SelectItem, this, n"EventSelectItem", FEventSelectSubItemParam());

    }

    UFUNCTION(BlueprintOverride)
    void Destruct()
    {
        tabBtn.OnClicked.Unbind(this, FName("SelectItem"));
        UGameplayMessageSubsystem::Get().UnregisterListener(EventSelectItemHandle);
    }

    UFUNCTION()
    void SetData(int32 InIndex, int32 InSelectIndex, FSubTabInfo InSubTabInfo)
    {
        Index = InIndex;
        SelectIndex = InSelectIndex;
        PramData = InSubTabInfo;
        tabName.SetText(FText::FromString(PramData.TabName));
        ShowEventSelectItem();
    }

    UFUNCTION()
    void SelectItem()
    {
        FEventSelectSubItemParam Param;
        Param.InSubIndex = Index;
        UGameplayMessageSubsystem::Get().BroadcastMessage(GameplayTags::Event_GM_SubTabBtn_SelectItem, Param);
    }

    UFUNCTION()
    void EventSelectItem(FGameplayTag ActualTag, FEventSelectSubItemParam InParam)
    {
        SelectIndex = InParam.InSubIndex;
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