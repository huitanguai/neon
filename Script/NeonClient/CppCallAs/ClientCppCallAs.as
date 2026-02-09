// Override c++类UClientCppCallAs中的蓝图函数，用于实现在C++中调用as函数的功能
class UScriptClientCppCallAs : UClientCppCallAs
{
    UFUNCTION(BlueprintOverride)
    private void ZYTestInClient()
    {
        Log("UScriptClientCppCallAs:ZYTestInClient()");
    }

    UFUNCTION(BlueprintOverride)
    private void ShowReconnectTips(float DuringTimeSec)
    {
        auto TipText = NeonL10N::GetCodeText("ReconnectCountDown");
        ClientGameUitls::ShowCommmonCountdownTips(TipText, DuringTimeSec);
    }

    UFUNCTION(BlueprintOverride)
    private void OnRepTaskLineIDFromServer(int32 InitTaskLineID)
    {
        Log(f"UScriptClientCppCallAs.OnRepTaskLineIDFromServer, TaskLineID:{InitTaskLineID}");

        UScriptNeonUIManagerSubsystem::Get().OnReceiveInitTaskLineID(InitTaskLineID);

        UNeonUIMgr::Get().OnReceiveInitTaskLineID(InitTaskLineID);
    }

    UFUNCTION(BlueprintOverride)
    private void OnRepPlayerSkillDataFromServer()
    {
        auto NamedWnd = ViewUtil::GetWnd(GameMainWndName::ShooterHUD);
        if(IsValid(NamedWnd))
        {
            auto ShooterHUD = Cast<UShooterHUD>(NamedWnd);
            ShooterHUD.OnReceiveSkillInfoFromServer();
        }
    }
}