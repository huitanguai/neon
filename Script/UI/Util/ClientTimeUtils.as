namespace ClientTimeUtils
{
    // 获取当前的服务器World时间，即游戏开始后的计时时间，从0开始。
    float GetCurServerWorldTime()
    {
        // todo: 服务器向客户端同步时间
        auto CurWorld = Gameplay::GetGameInstance().GetWorld();
        auto Gs = CurWorld.GetGameState();
        if(Gs != nullptr)
        {
            return Gs.GetServerWorldTimeSeconds();
        }
        return CurWorld.GetRealTimeSeconds();
    }
}