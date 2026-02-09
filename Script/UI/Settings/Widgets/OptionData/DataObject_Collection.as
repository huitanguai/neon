class UDataObject_Collection : UDataObject_Base
{
    UPROPERTY(Transient)
    private TArray<UDataObject_Base> ChildListDataArray;  // 子数据对象数组

    void AddChildListData(UDataObject_Base InChildListData)
    {
        //Notify the child list data to init itself
        InChildListData.InitDataObject();

        //Set the child list data's parent to this
        InChildListData.SetParentData(this);

        ChildListDataArray.Add(InChildListData);
    }

    UFUNCTION(BlueprintOverride)
    TArray<UDataObject_Base> GetAllChildListData() const
    {
        return ChildListDataArray;
    }

    UFUNCTION(BlueprintOverride)
    bool HasAnyChildListData() const
    {
        return !ChildListDataArray.IsEmpty();
    }

}