class UPickContainWndData : UWndData
{   
    TArray<FBoxSpawnItemData> SpawnItemIDList;
    ANeonBoxContain BoxContain;
    bool IsFirst = false;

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
}