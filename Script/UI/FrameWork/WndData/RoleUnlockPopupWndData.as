class URoleUnlockPopupWndData : UWndData
{
    // 当前显示的角色ID
    int32 CurrentRoleID = -1;

    // 待显示队列
    TArray<int32> RoleIDQueue;

    // 入队：如果当前为空则直接作为当前显示，否则进入队列
    void EnqueueRole(int32 RoleID)
    {
        if (RoleID <= 0) return;
        if (CurrentRoleID <= 0)
        {
            CurrentRoleID = RoleID;
            return;
        }

        if (!RoleIDQueue.Contains(RoleID))
        {
            RoleIDQueue.Add(RoleID);
        }
    }

    // 取出下一项作为当前显示，返回是否成功
    bool TryDequeueNext()
    {
        if (RoleIDQueue.Num() <= 0)
        {
            CurrentRoleID = -1;
            return false;
        }

        CurrentRoleID = RoleIDQueue[0];
        RoleIDQueue.RemoveAt(0);
        return true;
    }

    // 清空队列
    void Reset()
    {
        CurrentRoleID = -1;
        RoleIDQueue.Empty();
    }
}
