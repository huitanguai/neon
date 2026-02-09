struct FShowCommonPopupItemListData
{
    FCommonPopupItemListPopupCfg TitleData;
    TArray<FCommonPopupItemData> ItemList;
    FFShowCommonPopupItemListEventData OnEnter;
    FFShowCommonPopupItemListEventData OnCancel;
}

struct FFShowCommonPopupItemListEventData
{
    UObject Obj;
    FName FuncName;
}


// CommonTip 对应的Data存储类
class UCommonPopupItemListData : UWndData
{
    private FShowCommonPopupItemListData ShowData;

    UFUNCTION(BlueprintOverride)
    private void OnCreated()
    {
        Log("UCommonTipWndData.OnCreated");
    }

    UFUNCTION(BlueprintOverride)
    private void OnBindToWnd(UWndBase NewOwnerWnd)
    {
        Log(f"UCommonTipWndData.OnPostBindToWnd, Wnd:{NewOwnerWnd.WndLogTag}");
    }

    UFUNCTION(BlueprintOverride)
    private void OnUnBindFromWnd(UWndBase OldOwnerWnd)
    {
        Log(f"UCommonTipWndData.OnPreUnBindFromWnd, Wnd:{OldOwnerWnd.WndLogTag}");
    }

    UFUNCTION(BlueprintOverride)
    private void OnPreDestroy()
    {
        Log("UCommonTipWndData.OnPreDestroy");
    }

    UFUNCTION()
    void SetShowData(FShowCommonPopupItemListData InShowData)
    {
        ShowData = InShowData;
    }

    UFUNCTION()
    FShowCommonPopupItemListData GetShowData()
    {
        return ShowData;
    }
}