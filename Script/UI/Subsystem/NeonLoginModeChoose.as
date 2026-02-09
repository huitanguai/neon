class UNeonLoginModeChoose : UScriptGameInstanceSubsystem
{

    private int32 LoginMode = 1;
    private FString Ip = "10.119.39.165";
    private int32 Port = 12300;

    UFUNCTION(BlueprintOverride)
    private void Initialize()
    {
        Log(f"UNeonLoginModeChoose Initialize");
        if (FParse::Value(FCommandLine::Get(), "LoginMode=", LoginMode) &&
			FParse::Value(FCommandLine::Get(), "GameSvrIp=", Ip) &&
			FParse::Value(FCommandLine::Get(), "GameSvrPort=", Port))
		{
			Log(f"UNeonLoginModeChoose::Initialize, get command line, LoginMode={LoginMode}, GameSvrIp={Ip}, GameSvrPort={Port}");
		}
		else
		{
			Log(f"UNeonLoginModeChoose::Initialize, get command line not full, so exit");
			return;
		}
    }

    UFUNCTION(BlueprintOverride)
    private void Deinitialize()
    {
        Log(f"UNeonLoginModeChoose Initialize");
    }

    void AutoLoginToGameServer()
    {
        FString ServerIp = Ip;
        int32 ServerPort = Port;
        // LoadJsonConfig(LoginMode, Ip, Port);
        Log(f"UNeonLoginModeChoose::AutoLoginToGameServer, get command line, LoginMode={LoginMode}, GameSvrIp={Ip}, GameSvrPort={Port}");
        if (LoginMode == 1)
        {
            ViewUtil::ShowWnd(GameMainWndName::LoginChooseServer);
        }
        else
        {
            auto ConnectSubSystem = UNeonClientSysMgr::Get().NetConnectSys;
            ConnectSubSystem.ConnectToGameServer(ServerIp, ServerPort);
        }
    }
}