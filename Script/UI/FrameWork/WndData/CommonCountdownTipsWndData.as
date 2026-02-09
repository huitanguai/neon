// CommonCountdownTips对应的Data存储类
class UCommonCountdownTipsWndData : UWndData
{
    FText TipsText;
    float DuringTimeSec;

    UFUNCTION(BlueprintOverride)
    private void OnCreated()
    {
        Log("UCommonCountdownTipsWndData.OnCreated");
    }

    UFUNCTION(BlueprintOverride)
    private void OnBindToWnd(UWndBase NewOwnerWnd)
    {
        Log(f"UCommonCountdownTipsWndData.OnPostBindToWnd, Wnd:{NewOwnerWnd.WndLogTag}");
    }

    UFUNCTION(BlueprintOverride)
    private void OnUnBindFromWnd(UWndBase OldOwnerWnd)
    {
        Log(f"UCommonCountdownTipsWndData.OnPreUnBindFromWnd, Wnd:{OldOwnerWnd.WndLogTag}");
    }

    UFUNCTION(BlueprintOverride)
    private void OnPreDestroy()
    {
        Log("UCommonCountdownTipsWndData.OnPreDestroy");
    }


}