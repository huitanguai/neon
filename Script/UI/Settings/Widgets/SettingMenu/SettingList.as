class USettingList : UUserWidget
{
    UPROPERTY(BindWidget)
    private UVerticalBox RootPanel; // 当list禁用时设置透明度为0.5

    UPROPERTY(BindWidget)
    private UCommonTextBlock TetTitle; // 设置选项标题 collection

    UPROPERTY(BindWidget)
    private ULoopAutoSizeScrollBox EntryList;

    UPROPERTY(Transient)
    private UDataObject_Collection CachedOwningCollection;

    UPROPERTY(Transient)
    private TArray<UDataObject_Base> CachedEntryDataArray;

    UFUNCTION(BlueprintOverride)
    void OnInitialized()
    {
        ViewUtil::BindLoopScrollBox(EntryList, this, n"OnRefreshEntryItem");
    }

    UFUNCTION(BlueprintOverride)
    void Construct()
    {
        
    }

    UFUNCTION(BlueprintOverride)
    void Destruct()
    {
        ViewUtil::UnbindLoopScrollBox(EntryList, this, n"OnRefreshEntryItem");
    }

    void SetData(UDataObject_Collection InCollection)
    {
        CachedOwningCollection = InCollection;

        if (CachedOwningCollection == nullptr)
        {
            EntryList.SetItemCount(0);
            return;
        }

        if (TetTitle != nullptr)
        {
            TetTitle.SetText(CachedOwningCollection.GetDisplayName());
        }

        CachedEntryDataArray.Empty();
        CollectEntryDataRecursively(CachedOwningCollection, CachedEntryDataArray);

        EntryList.SetItemCount(CachedEntryDataArray.Num());
        EntryList.RefreshAllItems();

        const bool bIsEditable = CachedOwningCollection.IsDataCurrentlyEditable();
        if (RootPanel != nullptr)
        {
            RootPanel.SetIsEnabled(bIsEditable);
            RootPanel.SetRenderOpacity(bIsEditable ? 1.0f : 0.5f);
        }
    }

    private void CollectEntryDataRecursively(UDataObject_Base ParentData, TArray<UDataObject_Base>& OutDataArray) const
    {
        if (ParentData == nullptr)
        {
            return;
        }

        const TArray<UDataObject_Base> ChildList = ParentData.GetAllChildListData();
        for (UDataObject_Base ChildData : ChildList)
        {
            if (ChildData == nullptr)
            {
                continue;
            }

            if (ChildData.HasAnyChildListData())
            {
                CollectEntryDataRecursively(ChildData, OutDataArray);
            }
            else
            {
                OutDataArray.Add(ChildData);
            }
        }
    }

    UFUNCTION()
    void OnRefreshEntryItem(UWidget Item, int32 Index)
    {
        USettingEntry EntryWidget = Cast<USettingEntry>(Item);
        if (EntryWidget == nullptr)
        {
            return;
        }

        if (!CachedEntryDataArray.IsValidIndex(Index))
        {
            return;
        }

        EntryWidget.SetData(CachedEntryDataArray[Index]);
    }
}